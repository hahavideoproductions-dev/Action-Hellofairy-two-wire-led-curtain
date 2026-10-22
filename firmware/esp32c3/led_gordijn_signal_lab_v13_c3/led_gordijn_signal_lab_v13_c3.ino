/*
  Hello Fairy Signal Lab V13 - original replay plus experimental 400-pixel RGB patterns.
  Target: ESP32-C3 SuperMini, Arduino-ESP32 3.3.12.
  GPIO5 drives the MOSFET gate on the separately wired C3 controller.
  This sketch neither specifies a new supply voltage nor validates the wiring.

  Captures contain D0 = historical drain measurement. Gate is D0 XOR 1.
  Modes 0..3 preserve original replay. Mode 4 regenerates the exact original
  mode-2 pixel data. Modes 5..9 generate experimental RGB, maximum 31/channel.
  Full frame AND original 259-pixel prefix are updated together.
  Animations continue until another effect is selected or serial s is sent.
  Default: local AP initialized first, then heart. Reference modes remain serial-only.
*/
#include <Arduino.h>
#include <cstring>
#include "esp_arduino_version.h"
#include "esp_heap_caps.h"
#include "esp_system.h"
#include "driver/rmt_tx.h"
#include "driver/rmt_encoder.h"
#include "capture_data.h"
#include "replay_timing.h"
#include "pixel_patterns.h"
#include "pixel_protocol.h"
#include "compile_checks.h"
#include <WiFi.h>
#include "esp_wifi.h"
#include <WebServer.h>
#include "web_page.h"
#include "network_config.h"

#include "soc/soc_caps.h"
#if !defined(CONFIG_IDF_TARGET_ESP32C3)
#error "V13-C3 requires ESP32C3 Dev Module."
#endif
#if ESP_ARDUINO_VERSION < ESP_ARDUINO_VERSION_VAL(3, 3, 12)
#error "V13-C3 requires Arduino-ESP32 3.3.12 or newer; validated build uses 3.3.12."
#endif
static_assert(sizeof(rmt_symbol_word_t) == 4, "Unexpected RMT symbol layout");
static constexpr gpio_num_t OUTPUT_PIN = GPIO_NUM_5;
static constexpr uint32_t RMT_HZ = 40000000;
// C3 has two TX blocks of 48 symbols, no RMT DMA. Claim both for one TX.
// Ping-pong refill handles 48 symbols at a time; no frame/transaction splitting.
static constexpr size_t HW_SYMBOLS = 96;
static_assert(SOC_RMT_MEM_WORDS_PER_CHANNEL == 48, "Unexpected C3 RMT block size");
static_assert(SOC_RMT_TX_CANDIDATES_PER_GROUP == 2, "Unexpected C3 TX capacity");
#if !CONFIG_RMT_TX_ISR_HANDLER_IN_IRAM || !CONFIG_RMT_ENCODER_FUNC_IN_IRAM || !CONFIG_RMT_OBJ_CACHE_SAFE
#error "C3 streaming requires the tested cache-safe RMT driver and IRAM encoder configuration."
#endif
static constexpr int STOP_TIMEOUT_MS = 2000;
static constexpr uint32_t TEST_GAP_MS = 100;
static constexpr uint32_t TEST_GAP_TICKS = RMT_HZ / 1000 * TEST_GAP_MS;

struct ReplayState {
  uint16_t *runs = nullptr; // INTERNAL RAM; never read flash capture arrays in ISR
  uint16_t *spareRuns = nullptr; // main-loop-owned only after mux claim
  uint16_t *pendingRuns = nullptr; // immutable until ISR consumes at boundary
  uint32_t pendingGeneration = 0;
  uint32_t activeGeneration = 0;
  size_t runCount = 0;
  size_t cursor = 0;
  uint32_t phase = 0;
  uint32_t gapTicksRemaining = 0; // encoder-owned, internal RAM
  uint32_t gapRequested = 0; // mux-protected, at most one outstanding
  uint32_t gapsEncoded = 0; // mux-protected; NOT physical completion
  bool oneShot = false; // set before TX; immutable during TX
  portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
  uint32_t stopRequested = 0; // shared scalar fields protected by mux
  uint32_t cyclesEncoded = 0; // encoded ahead, NOT a physical completion counter
};
static ReplayState replay;
static rmt_channel_handle_t tx = nullptr;
static rmt_encoder_handle_t encoder = nullptr;
static size_t ramCapacity = 0;
static int selectedMode = 0;
static bool contextPolicy = true;
static bool transmitting = false;
static bool faulted = false;
static uint16_t *bufferA = nullptr, *bufferB = nullptr;
static Pixel pixels[PIXEL_COUNT]; // task-only RGB working buffer
static uint8_t patternLevel = 31;
static bool serpentine = false;
static bool patternDirty = false;
static uint32_t animationEpoch = 0;
static uint32_t lastQueuedStep = 0;
static uint32_t generationCounter = 0;
static uint32_t effectStepMs = 200;
static bool animationPaused = false;
static uint32_t pauseStarted = 0;
static bool webReady = false;
static WebServer web(80);
static void setupWeb();

static const Capture &sourceCapture() { return CAPTURES[selectedMode < 4 ? selectedMode : 2]; }

// A single transaction continues indefinitely. There is NO software delay or
// transaction EOF at a normal cycle boundary. End only at a cycle boundary
// after a stop request, or after one complete selected window in one-shot mode.
// RMT calls this both from task context and from the refill ISR.
static size_t IRAM_ATTR encodeReplay(const void *data, size_t dataSize,
    size_t symbolsWritten, size_t symbolsFree, rmt_symbol_word_t *symbols,
    bool *done, void *arg) {
  (void)data; (void)dataSize; (void)symbolsWritten;
  auto *st = static_cast<ReplayState *>(arg);
  *done = false;
  size_t used = 0;
  while (used < symbolsFree) {
    if (st->cursor == 0 && st->gapTicksRemaining == 0) {
      portENTER_CRITICAL_ISR(&st->mux);
      const bool finish = st->cyclesEncoded != 0 && (st->oneShot || st->stopRequested);
      if (!finish && st->cyclesEncoded != 0 && st->gapRequested && !st->gapTicksRemaining) {
        st->gapRequested = 0;
        st->gapTicksRemaining = TEST_GAP_TICKS;
        ++st->gapsEncoded;
      }
      if (!finish && st->pendingRuns) {
        uint16_t *old = st->runs;
        st->runs = st->pendingRuns;
        st->pendingRuns = nullptr;
        st->spareRuns = old;
        st->activeGeneration = st->pendingGeneration;
      }
      portEXIT_CRITICAL_ISR(&st->mux);
      if (finish) { *done = true; break; }
    }
    rmt_symbol_word_t symbol = {};
    if (st->gapTicksRemaining) {
      // Both halves LOW; split into even chunks so neither duration is zero.
      // 100 ms is exactly 1,200,000 source samples: modulo-3 phase unchanged.
      const uint32_t chunk = st->gapTicksRemaining > 65520u ? 65520u : st->gapTicksRemaining;
      symbol.duration0 = chunk / 2u;
      symbol.duration1 = chunk / 2u;
      symbol.level0 = 0;
      symbol.level1 = 0;
      symbols[used++] = symbol;
      st->gapTicksRemaining -= chunk;
      continue;
    }
    // Source runs alternate D0 LOW, HIGH. Thus gate levels are HIGH, LOW.
    symbol.duration0 = sampleRunToTicks(st->runs[st->cursor], st->phase);
    symbol.level0 = 1;
    symbol.duration1 = sampleRunToTicks(st->runs[st->cursor + 1], st->phase);
    symbol.level1 = 0;
    symbols[used++] = symbol;
    st->cursor += 2;
    if (st->cursor == st->runCount) {
      st->cursor = 0;
      // Saturate: do not turn a very long-running replay into a fresh start.
      portENTER_CRITICAL_ISR(&st->mux);
      if (st->cyclesEncoded != UINT32_MAX) ++st->cyclesEncoded;
      portEXIT_CRITICAL_ISR(&st->mux);
    }
  }
  return used;
}

// CRC of source sample-count bytes, little endian, matches zlib.crc32.
static uint32_t sourceCrc(const uint16_t *runs, size_t count) {
  uint32_t crc = 0xffffffffu;
  for (size_t i = 0; i < count; ++i) {
    for (unsigned shift = 0; shift <= 8; shift += 8) {
      crc ^= (runs[i] >> shift) & 0xffu;
      for (unsigned bit = 0; bit < 8; ++bit)
        crc = (crc >> 1) ^ ((crc & 1u) ? 0xedb88320u : 0u);
    }
  }
  return ~crc;
}
static void reportError(const char *where, esp_err_t e) {
  Serial.printf("ERROR %s: %s (%d). Output stopped; reset to retry.\n", where, esp_err_to_name(e), int(e));
  faulted = true;
}
static bool stopReplay() {
  if (!transmitting) return !faulted;
  portENTER_CRITICAL(&replay.mux);
  replay.stopRequested = 1;
  portEXIT_CRITICAL(&replay.mux);
  const esp_err_t e = rmt_tx_wait_all_done(tx, STOP_TIMEOUT_MS);
  if (e != ESP_OK) {
    // Emergency fallback can cut a frame; never describe it as a clean stop.
    rmt_disable(tx);
    digitalWrite(int(OUTPUT_PIN), LOW);
    transmitting = false;
    reportError("stop timeout / frame may be truncated", e);
    return false;
  }
  transmitting = false;
  return true;
}
static void status() {
  const Capture &c = sourceCapture();
  portENTER_CRITICAL(&replay.mux);
  const uint32_t count = replay.cyclesEncoded;
  const uint32_t gaps = replay.gapsEncoded;
  const uint32_t pending = replay.gapRequested;
  portEXIT_CRITICAL(&replay.mux);
  Serial.printf("V13 | mode=%d %s | %s | policy=%s | cycles ENCODED=%lu\n",
    selectedMode, PATTERN_NAMES[selectedMode], transmitting ? "RUNNING" : "STOPPED",
    contextPolicy ? "MEASURED_CONTEXT" : "FULL_FRAME_ONLY",
    static_cast<unsigned long>(count));
  Serial.printf("Gaps ENCODED=%lu pending=%lu | policy persists through r and mode digits\n", (unsigned long)gaps, (unsigned long)pending);
  portENTER_CRITICAL(&replay.mux);
  const uint32_t generation = replay.activeGeneration;
  const bool pendingPixels = replay.pendingRuns != nullptr;
  portEXIT_CRITICAL(&replay.mux);
  Serial.printf("RGB level=%u/31 | mapping=%s | generation ENCODED=%lu pending=%u | animation step=%lu%s\n",
    unsigned(patternLevel), "PHYSICAL columns right-to-left, top-to-bottom",
    (unsigned long)generation, unsigned(pendingPixels), (unsigned long)lastQueuedStep,
    animationPaused ? " PAUSED" : "");
  if (selectedMode == 1)
    Serial.println("BLUE LIMIT: complete frame captured; a full ~100 ms controller cycle was NOT captured.");
}
static bool startReplay(bool oneShot) {
  if (faulted || !stopReplay()) return false;
  const Capture &c = sourceCapture();
  // Full original context is the default. Frame-only is an explicitly selected
  // diagnostic policy, never an implicit removal of the measured short block.
  const bool generated = selectedMode >= 4;
  if (generated && !contextPolicy) {
    Serial.println("Generated RGB requires original context. Send c, then a mode digit.");
    return false;
  }
  replay.runs = bufferA;
  replay.spareRuns = bufferB;
  replay.pendingRuns = nullptr;
  replay.pendingGeneration = replay.activeGeneration = 0;
  generationCounter = 0;
  const size_t first = contextPolicy ? 0 : c.frameFirstRun;
  const size_t count = contextPolicy ? c.runCount : c.frameRunCount;
  if ((count & 1u) || count == 0 || count > ramCapacity) {
    reportError("capture size", ESP_ERR_INVALID_SIZE); return false;
  }
  if (generated) {
    buildPixels(pixels, unsigned(selectedMode), 0, patternLevel, serpentine);
    encodePixels(replay.runs, pixels);
  } else memcpy(replay.runs, c.runs + first, count * sizeof(uint16_t));
  // Validate the entire copied original window before any transmission.
  if (contextPolicy && (!generated || selectedMode == 4) && sourceCrc(replay.runs, count) != c.crc) {
    reportError("source CRC", ESP_FAIL); return false;
  }
  uint64_t totalSamples = 0;
  for (size_t i = 0; i < count; ++i) {
    // 40 MHz ticks must fit 15-bit nonzero RMT duration fields, every phase.
    uint32_t phase = 0;
    const uint16_t ticks = sampleRunToTicks(replay.runs[i], phase);
    if (ticks == 0 || ticks >= 32767) {
      reportError("duration range", ESP_ERR_INVALID_SIZE); return false;
    }
    totalSamples += replay.runs[i];
  }
  replay.runCount = count;
  replay.cursor = 0;
  replay.phase = 0;
  replay.gapTicksRemaining = 0;
  replay.oneShot = oneShot;
  portENTER_CRITICAL(&replay.mux);
  replay.stopRequested = 0;
  replay.gapRequested = 0;
  replay.gapsEncoded = 0;
  replay.cyclesEncoded = 0;
  portEXIT_CRITICAL(&replay.mux);
  esp_err_t e = rmt_encoder_reset(encoder);
  if (e != ESP_OK) { reportError("encoder reset", e); return false; }
  Serial.printf("START mode %d, %s, %u measured runs, %.6f ms/window, %s\n",
    selectedMode, contextPolicy ? "context" : "frame only", unsigned(count),
    double(totalSamples) / 12000.0, oneShot ? "ONE SHOT" : "CONTINUOUS");
  if (selectedMode == 1)
    Serial.println("Blue loop boundary is experimental: missing subsequent short-block context is not invented.");
  Serial.printf("SOURCE_CRC=%08lx cursor=0 phase=0 eot_gate=LOW\n", (unsigned long)sourceCrc(replay.runs, count));
  // Do not leave queued console output to be drained during steady-state TX.
  Serial.flush();
  rmt_transmit_config_t config = {};
  config.loop_count = 0; // software streaming in ONE encoder transaction, not HW loop
  config.flags.eot_level = 0; // gate LOW at stop; this is NOT an all-pixels-off command
  e = rmt_transmit(tx, encoder, replay.runs, count * sizeof(uint16_t), &config);
  if (e != ESP_OK) { reportError("rmt_transmit", e); return false; }
  transmitting = true;
  animationEpoch = millis();
  animationPaused = false;
  lastQueuedStep = 0;
  patternDirty = false;
  return true;
}
// b: same EOF/restart path as s/r, with >=100 ms idle after physical EOF.
// d: identical except for disable/enable while stopped. Neither is a power reset.
static void restartDiagnostic(bool reenable) {
  if (!transmitting || replay.oneShot) {
    Serial.println("Diagnostic requires a continuous replay. Send c then 2.");
    return;
  }
  if (!stopReplay()) return;
  if (reenable) {
    esp_err_t e = rmt_disable(tx);
    if (e != ESP_OK) { reportError("diagnostic disable", e); return; }
  }
  delay(TEST_GAP_MS);
  if (reenable) {
    esp_err_t e = rmt_enable(tx);
    if (e != ESP_OK) { reportError("diagnostic enable", e); return; }
  }
  Serial.printf("DIAG %c: restart after >=100 ms gate-LOW idle; capture actual gap.\n", reenable ? 'd' : 'b');
  startReplay(false);
}
static void requestGap() {
  if (!transmitting || replay.oneShot) {
    Serial.println("Diagnostic requires a continuous replay. Send c then 2.");
    return;
  }
  portENTER_CRITICAL(&replay.mux);
  replay.gapRequested = 1;
  portEXIT_CRITICAL(&replay.mux);
  Serial.println("g queued: one 100 ms gate-LOW gap at a window boundary, SAME RMT transaction.");
}
// Main-loop-only producer. Never write the active or queued pulse window.
// One pending window provides backpressure: slow encoding skips visual steps,
// never truncates or mixes a full frame and its shorter repeat prefix.
static bool queuePattern(uint32_t step) {
  uint16_t *spare = nullptr;
  portENTER_CRITICAL(&replay.mux);
  if (!replay.pendingRuns && replay.spareRuns) {
    spare = replay.spareRuns;
    replay.spareRuns = nullptr;
  }
  portEXIT_CRITICAL(&replay.mux);
  if (!spare) return false;
  buildPixels(pixels, unsigned(selectedMode), step, patternLevel, serpentine);
  encodePixels(spare,pixels); // task context: flash and RGB buffer are safe here
  portENTER_CRITICAL(&replay.mux);
  replay.pendingGeneration = ++generationCounter;
  replay.pendingRuns = spare;
  portEXIT_CRITICAL(&replay.mux);
  lastQueuedStep = step;
  patternDirty = false;
  return true;
}
static void updatePattern() {
  if (!transmitting || replay.oneShot || selectedMode < 4) return;
  const uint32_t now = animationPaused ? pauseStarted : millis();
  const uint32_t elapsed = now - animationEpoch;
  const uint32_t step = animatedPattern(selectedMode) ? elapsed / effectStepMs : 0;
  if (patternDirty || step != lastQueuedStep) queuePattern(step);
}
static void help() {
  Serial.println("\nHello Fairy Signal Lab V13-C3 | 115200 baud | GPIO5 | heart starts after WiFi initialization");
  Serial.println("0 full measured red (400 pixels) + original cycle context");
  Serial.println("1 full measured blue (400 pixels); incomplete controller-cycle evidence");
  Serial.println("2 original red pixel 0, 399 blue + original cycle context");
  Serial.println("3 original red pixel 399, 399 blue + original cycle context");
  Serial.println("4 generated control: exact original mode-2 bytes AND pulse window");
  Serial.println("5 RGB bands, 20 consecutive pixel addresses per band");
  Serial.println("6 centered red circle, confirmed physical matrix mapping");
  Serial.println("7 logical 20x20 RGB gradient, channels 0..31");
  Serial.println("8 continuous rainbow; 9 pulsing heart; more effects through web interface");
  Serial.println("m = legacy mapping toggle (physical effects ignore it); +/- = brightness 1..31");
  Serial.println("a = restart animation clock; p prints actual selected parameters");
  Serial.println("Mode 4 ignores brightness/mapping, preserving its exact control image.");
  Serial.println("Digits start replay using selected policy. Generated modes require c.");
  Serial.println("s = stop at window boundary; r = restart selected mode");
  Serial.println("c = STOP, select original context (default); then digit/r to start");
  Serial.println("f = STOP, select FULL FRAME ONLY diagnostic; then digit/r to start");
  Serial.println("o = one shot of selected mode/policy; p = status; ?/h = help");
  Serial.println("g = one 100 ms gate-LOW gap inside the SAME RMT transaction");
  Serial.println("b = boundary stop, >=100 ms idle, restart SAME enabled channel");
  Serial.println("d = as b, plus disable/enable stopped channel");
  Serial.println("c/f policy PERSISTS. Use c then 2 for the primary experiment.");
  Serial.println("V13 local WiFi access point; no supply/wiring change; no Bluetooth.");
  Serial.println("Generated cycle duration depends on bit content; no artificial 100 ms gap.");
  Serial.println("Stop leaves gate LOW; it does not guarantee that the LEDs turn off.");
}
void setup() {
  pinMode(int(OUTPUT_PIN), OUTPUT);
  digitalWrite(int(OUTPUT_PIN), LOW);
  Serial.begin(115200);
  delay(300);
  Serial.printf("Build %s %s | Arduino-ESP32 %s | ESP-IDF %s\n",
    __DATE__, __TIME__, ESP_ARDUINO_VERSION_STR, esp_get_idf_version());
  for (const Capture &c : CAPTURES) if (c.runCount > ramCapacity) ramCapacity = c.runCount;
  bufferA = static_cast<uint16_t *>(heap_caps_malloc(
    ramCapacity * sizeof(uint16_t), MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
  bufferB = static_cast<uint16_t *>(heap_caps_malloc(
    ramCapacity * sizeof(uint16_t), MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
  replay.runs = bufferA;
  replay.spareRuns = bufferB;
  if (!bufferA || !bufferB) { reportError("internal RAM allocation", ESP_ERR_NO_MEM); return; }
  rmt_tx_channel_config_t config = {};
  config.gpio_num = OUTPUT_PIN;
  config.clk_src = RMT_CLK_SRC_APB;
  config.resolution_hz = RMT_HZ; // APB 80 MHz / integer divider 2
  config.mem_block_symbols = HW_SYMBOLS;
  config.trans_queue_depth = 1;
  config.intr_priority = 3;
  esp_err_t e = rmt_new_tx_channel(&config, &tx);
  if (e != ESP_OK) { reportError("new RMT channel", e); return; }
  rmt_simple_encoder_config_t ec = {};
  ec.callback = encodeReplay;
  ec.arg = &replay;
  ec.min_chunk_size = 1;
  e = rmt_new_simple_encoder(&ec, &encoder);
  if (e != ESP_OK) { reportError("new RMT encoder", e); return; }
  e = rmt_enable(tx);
  if (e != ESP_OK) { reportError("rmt_enable", e); return; }
  Serial.printf("Internal replay RAM: %u bytes; RMT: %u symbols; clock: %lu Hz\n",
    unsigned(2 * ramCapacity * sizeof(uint16_t)), unsigned(HW_SYMBOLS),
    static_cast<unsigned long>(RMT_HZ));
  setupWeb(); // Radio/NVS initialization BEFORE the first RMT transaction.
  selectedMode=9; contextPolicy=true;
  startReplay(false);
  help();
}
void loop() {
  if (faulted) { if(webReady) web.handleClient(); delay(10); return; }
  if (transmitting && replay.oneShot) {
    const esp_err_t e = rmt_tx_wait_all_done(tx, 0);
    if (e == ESP_OK) { transmitting = false; Serial.println("ONE SHOT complete; gate LOW."); }
    else if (e != ESP_ERR_TIMEOUT) { stopReplay(); reportError("one-shot completion", e); }
  }
  while (Serial.available()) {
    const char c = char(Serial.read());
    if (c >= '0' && c <= '9') {
      // Stop before changing the mode whose data is used for a running replay.
      if (stopReplay()) { selectedMode = c - '0'; startReplay(false); }
    } else if (c == 's') {
      if (stopReplay()) Serial.println("STOPPED at selected window boundary; gate LOW.");
    } else if (c == 'g') requestGap();
    else if (c == 'b' || c == 'd') restartDiagnostic(c == 'd');
    else if (c == 'r') startReplay(false);
    else if (c == 'o') startReplay(true);
    else if (c == 'c' || c == 'f') {
      if (stopReplay()) { contextPolicy = c == 'c'; status(); }
    } else if (c == 'm') {
      serpentine = !serpentine; patternDirty = true; status();
    } else if (c == '+' || c == '-') {
      if (c == '+' && patternLevel < RGB_LIMIT) ++patternLevel;
      if (c == '-' && patternLevel > 1) --patternLevel;
      patternDirty = true; status();
    } else if (c == 'a') {
      animationEpoch = millis(); patternDirty = true;
      Serial.println("Animation clock restarted; TX not interrupted.");
    } else if (c == 'w') {
      int8_t power = 0;
      const esp_err_t powerError = esp_wifi_get_max_tx_power(&power);
      Serial.printf("WiFi TX power: %d quarter-dBm (%s)\n", int(power), esp_err_to_name(powerError));
      wifi_mode_t mode = WIFI_MODE_NULL;
      wifi_config_t ap = {};
      const esp_err_t modeError = esp_wifi_get_mode(&mode);
      const esp_err_t apError = esp_wifi_get_config(WIFI_IF_AP, &ap);
      Serial.printf("WiFi diagnostic: mode=%d (%s), webReady=%u, heap=%u, largest=%u\n",
        int(mode), esp_err_to_name(modeError), unsigned(webReady), ESP.getFreeHeap(),
        unsigned(heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT)));
      Serial.printf("AP config: %s, SSID=%.*s, hidden=%u, channel=%u, IP=%s, stations=%u\n",
        esp_err_to_name(apError), int(sizeof(ap.ap.ssid)), reinterpret_cast<const char *>(ap.ap.ssid),
        unsigned(ap.ap.ssid_hidden), unsigned(ap.ap.channel), WiFi.softAPIP().toString().c_str(),
        unsigned(WiFi.softAPgetStationNum()));
    } else if (c == 'p') status();
    else if (c == '?' || c == 'h') help();
  }
  if(webReady) web.handleClient();
  updatePattern();
  delay(1); // task yield only; the running RMT transaction is NOT paused
}


static bool parseNumber(const String &text,unsigned low,unsigned high,unsigned &value) {
 if(text.length()==0 || text.length()>5)return false;
 unsigned n=0;
 for(unsigned i=0;i<text.length();++i){char c=text[i];if(c<'0'||c>'9')return false;n=n*10+unsigned(c-'0');}
 if(n<low||n>high)return false;value=n;return true;
}
static void sendState() {
 portENTER_CRITICAL(&replay.mux);
 uint32_t generation=replay.activeGeneration,cycles=replay.cyclesEncoded;
 bool pending=replay.pendingRuns!=nullptr;
 portEXIT_CRITICAL(&replay.mux);
 String body="{\"version\":13,\"mode\":"+String(selectedMode)+",\"brightness\":"+String(patternLevel)+
  ",\"speed\":"+String(effectStepMs)+",\"paused\":"+(animationPaused?"true":"false")+
  ",\"running\":"+(transmitting?"true":"false")+",\"fault\":"+(faulted?"true":"false")+
  ",\"pending\":"+(pending?"true":"false")+",\"generation\":"+String(generation)+
  ",\"cycles\":"+String(cycles)+",\"heap\":"+String(ESP.getFreeHeap())+"}";
 web.sendHeader("Cache-Control","no-store");web.send(200,"application/json",body);
}
static void applyWebSettings() {
 unsigned mode=selectedMode,level=patternLevel,speed=effectStepMs,pause=animationPaused;
 if(!web.hasArg("mode")||!web.hasArg("brightness")||!web.hasArg("speed")||!web.hasArg("paused")||
    !parseNumber(web.arg("mode"),5,PATTERN_COUNT-1,mode)||
    !parseNumber(web.arg("brightness"),1,31,level)||!parseNumber(web.arg("speed"),100,1000,speed)||
    !parseNumber(web.arg("paused"),0,1,pause)) {web.send(400,"text/plain","Ongeldige instellingen");return;}
 if(faulted){web.send(503,"text/plain","Uitgangsfout; controleer serieel");return;}
 const bool changed=int(mode)!=selectedMode;
 if(!transmitting||!contextPolicy||selectedMode<4||replay.oneShot) {
  if(!stopReplay()){web.send(503,"text/plain","Stop mislukt");return;}
  contextPolicy=true;selectedMode=int(mode);patternLevel=level;effectStepMs=speed;
  if(!startReplay(false)){web.send(503,"text/plain","Start mislukt");return;}
 } else {
  // Keep the RMT transaction alive. Pending data is immutable and is consumed
  // at a complete context boundary; changes coalesce under buffer backpressure.
  selectedMode=int(mode);patternLevel=level;
  const uint32_t now=millis();
  if(changed || speed!=effectStepMs){animationEpoch=now;pauseStarted=now;}
  effectStepMs=speed;patternDirty=true;
 }
 if(bool(pause)!=animationPaused) {
  if(pause)pauseStarted=millis();
  else animationEpoch+=millis()-pauseStarted;
  animationPaused=bool(pause);
 }
 sendState();
}
static void setupWeb() {
 WiFi.persistent(false);
 if(!WiFi.mode(WIFI_AP)) {
  Serial.println("WiFi AP mode failed; serial control remains available.");return;
 }
 if(!WiFi.softAP(WIFI_SSID,WIFI_PASSWORD,6,false,2,false,WIFI_AUTH_WPA2_PSK)) {
  WiFi.softAPdisconnect(true);
  Serial.println("Secured WiFi AP failed; no open-network fallback.");return;
 }
 // Verify actual driver configuration before enabling HTTP. Never print the key.
 wifi_config_t verifiedAP = {};
 if(esp_wifi_get_config(WIFI_IF_AP,&verifiedAP)!=ESP_OK || verifiedAP.ap.authmode!=WIFI_AUTH_WPA2_PSK) {
  WiFi.softAPdisconnect(true);
  Serial.println("WiFi security verification failed; AP disabled.");return;
 }
 Serial.println("WiFi AP security: WPA2-PSK verified.");
 // C3 AP power: validated with connected phone and RMT streaming.
 Serial.printf("C3 AP low-power setting: %s\n", WiFi.setTxPower(WIFI_POWER_8_5dBm) ? "applied" : "FAILED");
 web.on("/",HTTP_GET,[](){web.sendHeader("Cache-Control","no-store");web.send_P(200,"text/html; charset=utf-8",WEB_PAGE);});
 web.on("/api/state",HTTP_GET,sendState);
 web.on("/api/set",HTTP_POST,applyWebSettings);
 web.onNotFound([](){web.send(404,"text/plain","Niet gevonden");});
 web.begin();webReady=true;
 Serial.printf("WiFi: %s | http://%s | free heap %u bytes\n",WIFI_SSID,WiFi.softAPIP().toString().c_str(),ESP.getFreeHeap());
}
