# Hello Fairy: identificatie van de tweedraads pixelinterface

Onderzocht op 15 oktober 2026. V8 is als referentie behouden; tijdens dit prioriteitsonderzoek zijn geen firmware, voeding of bedrading aangepast en geen fysieke tests uitgevoerd.

## Uitkomst

**Er is nog geen overtuigende identificatie van de chip of een volledig gedocumenteerd overeenkomstig protocol.** De klassieke adresseerbare RGB-PLC-families van PowerMOS zijn de beste zoekrichting; P9874 en de 9-bits P9866-varianten verdienen voorrang. Dat is een onderbouwde shortlist, geen vaststelling dat Hello Fairy deze onderdelen gebruikt. Een fabrikantrelatie tussen Hello Fairy en PowerMOS is niet aangetoond.

Voor geen kandidaat heb ik de combinatie van exacte pulstijden, `00 01`, de markering van circa 38,8 µs en 400 opeenvolgende RGB-triplets bevestigd gevonden. De openbare fabrikantcatalogus is geen vervanging voor een programmeerdatasheet.

## 1. Opnieuw gemeten uit de oorspronkelijke bestanden

`meet_protocol.py` leest alle negen originele `.sr`-archieven rechtstreeks, controleert 12 MHz / één byte per sample, haalt D0-overgangen op en decodeert uitsluitend door twee markeringen begrensde pakketten. Resultaten, bestands-SHA256's en afzonderlijke pakketten staan in `meetresultaten.json`. De oudere `.npy`/`.npz`-analyses worden hiervoor niet gebruikt. Resolutie: 83,333 ns; dit zijn logic-analyzergrenzen, geen gemeten analoge spanningen.

| Origineel bestand | Volledige 400-tripletblokken | Kortere begrensde blokken: aantal triplets |
|---|---:|---|
| `test led gordijn rood 50.sr` | 41 | 281–284, 41 blokken |
| `test led gordijn blauw.sr` | 1 | Geen tweede compleet begrensd datablok |
| `399 blauw 1 rood.sr` | 32 | 255–262, 32 blokken |
| `399 blauw 1 laatste rood.sr` | 41 | 252–268, 41 blokken |
| `test led gordijn rood.sr` | 0 | 283 |
| `test led gordijn half rood.sr` | 0 | 309 |
| `test led gordijn kwart rood.sr` | 0 | 309 |
| `test led gordijn.sr` | 0 | 238 |
| `test led gordijn groen.sr` | 0 | Geen compleet begrensd datablok; opname eindigt in data |

In totaal **115 volledige blokken**, elk met 16 voorloopbits en 9.600 databits, dus 400 triplets. Alle gedecodeerde, begrensde datablokken hebben `00 01`. De betekenis daarvan is onbekend: een vast commando, startadres of combinatie van velden is nog mogelijk. Alleen de constante waarde rechtvaardigt de naam “voorloop”, niet een uitgewerkt headerformaat.

Typische medianen in de vier opnames met volledige blokken:

| Gedecodeerd symbool | D0 HIGH | Daaropvolgend D0 LOW | Totale periode |
|---|---:|---:|---:|
| 0 | 2,917 µs | 2,333 µs | 5,250 µs |
| 1 | 4,917 µs | 5,500 µs | 10,417 µs |
| Markering | — | 38,75–39,00 µs | Geen databit |

In begrensde pakketten liggen nulperioden tussen 5,083 en 5,333 µs en éénperioden tussen 10,333 en 10,500 µs. De grenswaarden zijn niet de toegestane chipmarges. HIGH en de daaropvolgende LOW classificeren daar steeds hetzelfde bit. Het model is dus **beide helften kort versus beide helften lang**, niet de gebruikelijke constante bitperiode met alleen een veranderende dutycycle. Over de gehele opnames zijn er twee uitzonderlijke paren buiten deze begrensde pakketten, bij opnamegrenzen; die zijn niet stilzwijgend als normale databits meegenomen.

Bij dit model zijn de triplets MSB-first en passen ze bij de opgenomen kleurpatronen: rood `(30,0,0)`, blauw `(0,0,30)`, de gemengde patronen `(31,0,0)` op index 0 respectievelijk 399 en verder `(0,0,31)`. V8's groene resultaat bij de rode replay blijft een onverklaarde praktijkafwijking. De bronbestandsnaam en byteposities bewijzen daarom nog geen universeel geldende RGB-kanaalinterpretatie in iedere ontvangerstoestand.

### Polariteit: de markering is geen bewezen uitschakelpuls

Volgens de vastgelegde meetopstelling was D0 aangesloten op de geschakelde drain/L1−, tegenover de massa van de controller. Dit aansluitpunt volgt uit de projectgeschiedenis, niet uit een kanaalnaam die het `.sr`-bestand zelfstandig bewijst.

Bij de bestaande low-side N-MOSFET geldt: GPIO/gate HIGH → MOSFET geleidt → drain LOW → grotere spanning over de leds. De 38,8 µs **LOW op D0** wordt dus **HIGH op de gate**, en bij een stabiele L+ een hoog voedingsniveau over de leds. Het is onjuist deze markering zonder meer gelijk te stellen aan “38,8 µs voeding uit” of een WS2812-reset.

Een `.sr` bevat digitale drempeloverschrijdingen, geen informatie over restspanning, stijgtijd, overshoot of voedingsbehoud binnen de pixel. Daardoor is niet bewezen of de ontvanger twee niet-nul spanningsniveaus ziet, of tijdens lage voeding op interne capaciteit doorgaat.

## 2. Shortlist: architectuur en protocol afzonderlijk beoordeeld

De volgende productspecificaties komen uit de [PowerMOS-productcatalogus](https://powermos.com.tw/en/products). De waardering is een kwalitatieve rangorde op basis van de beschikbare gegevens, geen berekende kans.

| Kandidaat | Gepubliceerde eigenschap | Beoordeling tegenover onze metingen |
|---|---|---|
| **P9874** | Parallelle RGB-PLC; programmeerbaar 9-bits adres | Beste architectuurkandidaat voor 400 pixels. Exacte timing/header onbekend. Identificatievertrouwen: middelmatig als zoekrichting, laag als specifiek chipnummer. |
| **P9866, 9-bits varianten** | RGB-PLC, 512 adressen | Eveneens passend bereik. Exact protocol niet bevestigd. Zelfde vertrouwensniveau. |
| **P9871** | RGB-koperdraad; tweelaags adres, 18-bit laserfuse plus 8-bit polyfuse | Architectuur passend; 8-bits logische adreslaag verklaart 400 unieke pixels niet vanzelf. Tweede laag kan relevant zijn, maar transportbetekenis ontbreekt. Vertrouwen laag tot middelmatig. |
| **P9867** | RGB, vast tweedelig 10-bits adres (6+4), ook groepsfuncties | Adresstructuur interessant, maar vaste/groepsvarianten bewijzen geen 400 onafhankelijke posities. Exacte framevorm onbekend. Vertrouwen laag. |
| **P9875 / P9868** | RGBW; respectievelijk programmeerbaar 9-bit / vast tweedelig 10-bit | Vier kanalen passen minder direct bij 24-bittriplets. Een 24-bitcompatibiliteitsmodus is niet aangetoond. Vertrouwen laag. |
| **P9831/32/35** | Snellere PLC, beide pulslevels onafhankelijk gedecodeerd | Minder directe coderingsmatch: onze HIGH/LOW-paren dragen steeds dezelfde classificatie. Niet uitsluiten op architectuur alleen. Vertrouwen laag. |
| **P9165** | Enkel MOSFET, laag niveau 0 V, intern voedingsbehoud; 8-bit adres | Hardwareconcept passend; vlakke 8-bitadressering onvoldoende voor 400. Vertrouwen laag. |

De [fabrikantselectie voor gordijnen](https://powermos.com.tw/en/solutions) noemt onder meer P9866 en P9874. Dat ondersteunt de toepassingsgeschiktheid, maar identificeert ons product niet. De [technologiegeschiedenis](https://powermos.com.tw/en/technology) beschrijft adresprogrammering tijdens productie/assemblage en de uitbreiding naar 9-bitadressen. Vooraf geprogrammeerde pixels zijn dus een normale verklaring voor deze architectuur; adresuitgifte bij elke inschakeling is niet noodzakelijk.

## 3. Concrete vergelijking met documentatie en patenten

| Primaire bron | Gedocumenteerde codering/timing | Vergelijking met Hello Fairy |
|---|---|---|
| [PowerMOS-calculator](https://powermos.com.tw/en/calculator), geïndexeerde standaardselectie P9864S | `T0L 3 µs`, detectie 3 V | Eén nominale parameter, geen compleet protocol. Dicht bij D0 HIGH ≈2,917 µs als die overeenkomt met het lage differentiële voedingsniveau. D0 LOW ≈2,333 µs is een ander fysiek level. Zonder schema/definitie geen exacte match; de actuele browserweergave toonde dit veld niet. |
| [PowerMOS CN113873717A](https://patents.google.com/patent/CN113873717A/zh), openbare Chinese claimtekst | Zowel HIGH- als LOW-pulsbreedte kan zelfstandig data dragen; verhouding A:2A | De verhouding lijkt op onze korte/lange symbolen, maar zelfstandig elk level decoderen is iets anders dan één bit per HIGH+LOW-paar. Geen bevestiging van absolute 5,2/10,4 µs, 38,8 µs of `00 01`. Alleen de geïndexeerde claimtekst was toegankelijk; geen volledig gelezen datasheet. |
| [Chinalc CN106211433A](https://patents.google.com/patent/CN106211433A/zh), beschrijving bij figuur 4 | 1 = 7 µs HIGH +3,5 µs LOW; 0 = omgekeerde volgorde; reset LOW >50 µs; 8-bitcontrole +4×8-bitdata; 4-bitadres | Beide bits totaal 10,5 µs, tegenover onze 5,25/10,417 µs. Header, kanaalaantal, reset en adresbereik verschillen. **Dit gepubliceerde formaat valt af**, ondanks dezelfde PLC-architectuur. Geen bewijs dat alle latere chips van deze fabrikant zo werken. |
| [Semisilicon US9380662B1](https://patents.google.com/patent/US9380662B1/en) | Voedingslijn met schakelaar en signaalgeneratie; serie/parallelle LED-drivers | Goede architectuurreferentie, geen teruggevonden exact timingschema dat ons frame identificeert. Geen commercieel typenummer aangetoond. |
| [Semisilicon US9930734B2](https://patents.google.com/patent/US9930734B2/en) | Adresgeheugen; adres programmeren via de twee contacten na vervaardiging | Onderbouwt niet-vluchtige pixeladressen. Geen bewijs van onze kleurframes, 400-pixelmodus of startup-commando. |
| [Shanghai Xinhong CN108650751A](https://patents.google.com/patent/CN108650751A/zh) | Tweedraads RGB met voedings-/massamodulatie; tijd tussen onderbrekingen bepaalt codes; uitvoeringen met 6/7/8/12-bitfuncties | Hardwaregelijkenis, maar geen gedocumenteerde 400×24-bitstream of passende absolute timing. Lage prioriteit; geen chipnummer bewezen. |

De naam Power-Line Carrier geeft hier het transport over voedingsdraden aan. Een aparte sinusvormige RF-draaggolf is niet vereist. Ook “192–208 kHz” is geen vaste baudrate-identificatie: 5,25 µs correspondeert met circa 190,5 k symbolen/s, 10,417 µs met circa 96 k symbolen/s. Onze code heeft variabele symboolduur.

Een bijzonder aandachtspunt bij het nieuwe PowerMOS-patent: als elk level zelfstandig een bit was, zouden onze sterk gecorreleerde HIGH/LOW-paren twee identieke bits opleveren. Dat zou de huidige woordindeling verdubbelen. De huidige 24-bitinterpretatie past juist bij de afzonderlijke rode/blauwe triplets en de 400 posities. De overeenkomst A:2A alleen is dus onvoldoende om het nieuwere protocol te kiezen.

## 4. Wat zeggen de korte blokken?

In alle **114** kortere begrensde blokken van de drie lange opnames is de volledige payload bit voor bit gelijk aan de prefix van het bijbehorende volledige frame. Ze hebben dezelfde `00 01`, nul resterende bits buiten gehele triplets en wisselen af met volledige blokken. Het zijn geen door het einde van het opnamebestand afgesneden blokken: de volgende markering is daadwerkelijk opgenomen.

Volledig-naar-volledig, gemeten tussen markerstarts:

| Opname | Minimum | Mediaan | Maximum |
|---|---:|---:|---:|
| Rood 50 | 99,768 ms | 99,985 ms | 100,230 ms |
| Eerste rood | 99,640 ms | 99,985 ms | 100,500 ms |
| Laatste rood | 98,931 ms | 100,011 ms | 101,212 ms |

**Meest zuinige hypothese:** de controller begint een tweede kopie en herstart rond een circa 100-ms-planningsgrens. Kleurafhankelijke bitduur laat dan een verschillend aantal triplets in het resterende tijdvenster passen. Dat past beter bij de gemeten prefixes dan een onbewezen apart adresprogrammeercommando.

Niet bewezen: of het een bewuste deelupdate, tijdvulling, ontvangervereiste of softwarematige afbreking van de originele controller is. De hoofdzakelijk uniforme kleuren beperken het onderscheidend vermogen; het rode pixelletje op index 0 blijft in zijn korte prefix aanwezig en index 399 valt buiten de korte blokken. Alleen zo'n prefixvergelijking bewijst nog geen latchgedrag. De blokken voorlopig behouden is daarom verantwoord.

## 5. Adressering en initialisatie

Bij een gedeelde tweedraads parallelbus zien ontvangers hetzelfde signaal; om verschillende posities te tonen is een lokaal onderscheid nodig, bijvoorbeeld opgeslagen adressen. De PowerMOS- en Semisiliconbronnen laten zien hoe zulke adressen vooraf of tijdens assemblage geschreven kunnen worden. Een 9-bits indexruimte kan 400 pixels bevatten; een enkele 8-bits ruimte niet. Groeps-/tweedelige adressering kan dit veranderen, maar moet worden gedocumenteerd.

Voor ons gordijn zijn chipgeheugen en adresuitgifte **niet rechtstreeks gemeten**. De bestaande opnames bevatten geen bewezen volledige cold-startinitialisatie. `00 01` zou bijvoorbeeld een beginadres kunnen zijn, maar dat is nog geen gevonden specificatie. Er is evenmin bewijs voor een apart adresveld per RGB-triplet of een grens na elke twintig pixels.

Een signaalstop kan een vluchtige decoder/latch of voedingsbuffer beïnvloeden zonder niet-vluchtige adressen te veranderen. Dat is een relevante hypothese voor het V8-herstartprobleem; de patentarchitectuur bewijst niet dat dit bij ons de oorzaak is.

## 6. Open source en beschikbaarheidsgrenzen

Het [Hello Fairy BLE-project](https://github.com/nzrutman/hello_fairy_ble) beschrijft opdrachten aan de originele controller, zoals een `AA`-prefix met kleur/effectcommando's. Dit is de app/controllerlaag; ik heb daar geen decoder of timingdriver voor onze voedingslijn gevonden. Android-appanalyse kan typenummers, apparaatprofielen en firmware-updatebestanden opleveren, maar app-RGB-commando's hoeven niets over de pulslaag te zeggen. Er is momenteel geen APK of originele-controllerfirmware geïdentificeerd die de ontbrekende PLC-specificatie ontsluit.

[Tim's eigen tweedraads kerstlichtonderzoek](https://cpldcpu.com/2022/01/23/controlling-rgb-leds-with-only-the-powerlines-anatomy-of-a-christmas-light-string/) bevat een werkende driver, maar gebruikt pulstelling, circa 31-µs-halven en zes zones in plaats van onze binaire RGB-bytegegevens. Architectuurverwant, protocolongelijk. [APA102](https://github.com/electricimp/APA102) gebruikt twee signaaldraden naast voeding; “two-wire” daarvan identificeert geen PLC-pixel.

In de onderzochte openbare projecten is geen kant-en-klare, aantoonbaar passende Hello Fairy PLC-driver gevonden. Dat is geen uitspraak dat er nergens een bestaat. De PowerMOS-productpagina verwijst voor uitgebreidere technische documentatie naar een aanvraagformulier; zo'n formulier is niet ingediend en er is niemand benaderd. De calculator is een dimensioneringshulpmiddel, geen bindende timingspecificatie. Enkele patentpagina's waren alleen via geïndexeerde tekst beschikbaar of helemaal niet opvraagbaar (onder meer US11152972B1); daaraan zijn geen verzonnen detailwaarden ontleend.

## 7. Verder zonder chipidentificatie

Een eigen driver blijft haalbaar zonder een typenummer te kennen, mits hij de gemeten interface implementeert:

1. Eerst een capture van de werkelijke V8-gate en drain bij eerste start versus `s`/`r` vergelijken met exact dezelfde originele broncyclus. Ook vastleggen of een volledige stroomonderbreking de eerste resultaten terugbrengt. Geen voeding/bedrading wijzigen op basis van een kandidaatdatasheet.
2. De huidige replay met originele markeringen, voorloop, payload, guard en korte blokken als referentie houden. Cumulatieve tijdafronding voorkomen. Stop/idle/start pas wijzigen nadat de elektrische verschillen zichtbaar zijn.
3. Vervolgens steeds één onbekende isoleren: continu versus onderbroken, context versus volledig frame, en pas daarna de betekenis van header of deelblok. Geen onbekende “adres branden”-commando's uit patenten toepassen.
4. Na reproduceerbare replay één oorspronkelijke pixelpositie wijzigen met dezelfde gemeten symboolcodering; kanaalvolgorde en fysieke 20×20-mapping onafhankelijk bevestigen. Dit is een later experiment, nog geen in deze opdracht ontwikkelde firmware.
5. Daarna een RGB-buffer van 1.200 bytes naar de bevestigde bitstream encoderen en pas dan integratie met WLED beoordelen. De renderlaag kan losstaan van de PLC-uitgang; een bestaand WS2812-uitgangsprofiel is niet aangetoond passend.

De meest waardevolle ontbrekende fabrikantdocumentatie is niet een extra productfolder, maar een transmit-timingdiagram met levelreferentie, de betekenis van `00 01`, adres-/startupformaat, latch/resetvoorwaarden en gedrag bij voortijdig afgebroken RGB-data. Daarmee kan de shortlist werkelijk worden bevestigd of verworpen.
