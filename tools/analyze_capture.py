"""Decode marker-bounded packets from the measured short/long wire format. Offline only."""
from pathlib import Path
import argparse
import collections
import hashlib
import json
import numpy as np
from signal_analysis import read_sr

ROOT = Path(__file__).resolve().parents[1]


def display_path(path):
    try:
        return Path(path).resolve().relative_to(ROOT).as_posix()
    except ValueError:
        return Path(path).name


def analyze_capture(path, bit=0, polarity='drain'):
    if not 0 <= bit <= 7:
        raise ValueError('Channel bit must be 0..7')
    path = Path(path)
    signal, hz, metadata = read_sr(path, bit)
    if len(signal) < 2:
        raise ValueError('Capture is too short')
    if polarity == 'gate':
        signal = signal ^ 1
    elif polarity != 'drain':
        raise ValueError('Polarity must be gate or drain')
    starts = np.r_[0, np.flatnonzero(signal[1:] != signal[:-1]) + 1]
    durations = np.diff(np.r_[starts, len(signal)])
    levels = signal[starts]
    samples_per_us = hz / 1e6
    threshold = (46 / 12) * samples_per_us
    markers = np.flatnonzero((levels == 0) & (durations > 20 * samples_per_us))
    packets = []
    bounded_indices = []
    for left, right in zip(markers, markers[1:]):
        indices = np.arange(left + 1, right - 1, 2)
        if len(indices) < 16:
            continue
        if not np.all(levels[indices] == 1) or not np.all(levels[indices + 1] == 0):
            raise ValueError('Unexpected run-level alignment')
        bits = (durations[indices] > threshold).astype(np.uint8)
        low_bits = (durations[indices + 1] > threshold).astype(np.uint8)
        payload = bits[16:]
        pixels = len(payload) // 24
        rgb = np.packbits(payload[:pixels * 24]).reshape(pixels, 3)
        bounded_indices.extend(indices.tolist())
        packets.append(dict(
            start_sample=int(starts[left]),
            duration_us=float((starts[right] - starts[left]) / samples_per_us),
            header=np.packbits(bits[:16]).tolist(), bits=len(bits), pixels=pixels,
            residual_bits=len(payload) % 24,
            high_low_bit_disagreements=int(np.count_nonzero(bits != low_bits)),
            rgb_sha256=hashlib.sha256(rgb.tobytes()).hexdigest(),
            top_rgb=[dict(rgb=list(color), count=count) for color, count in
                     collections.Counter(map(tuple, rgb.tolist())).most_common(6)],
            _payload=payload))
    full = [p for p in packets if p['pixels'] == 400 and p['residual_bits'] == 0]
    reference = full[0]['_payload'] if full else None
    for packet in packets:
        packet['matches_first_full_prefix'] = (None if reference is None or len(packet['_payload']) > len(reference)
                                               else bool(np.array_equal(packet['_payload'], reference[:len(packet['_payload'])])))
        del packet['_payload']
    pair_indices = np.asarray(bounded_indices, dtype=int)
    timing = {}
    if len(pair_indices):
        for value, name in [(False, 'zero'), (True, 'one')]:
            ix = pair_indices[(durations[pair_indices] > threshold) == value]
            if len(ix):
                timing[name] = {}
                for label, values in [('drain_high_us', durations[ix]),
                                      ('drain_low_us', durations[ix + 1]),
                                      ('period_us', durations[ix] + durations[ix + 1])]:
                    values = values / samples_per_us
                    timing[name][label] = dict(count=len(values), min=float(values.min()),
                                              median=float(np.median(values)), max=float(values.max()))
    return dict(file=display_path(path), sha256=hashlib.sha256(path.read_bytes()).hexdigest(),
                sample_rate_hz=hz, samples=len(signal), duration_s=len(signal) / hz,
                channel_bit=bit, measured_polarity=polarity, normalized_polarity='drain',
                edges=len(starts) - 1, marker_count=len(markers),
                status='decoded_packets' if packets else 'no_decodable_packets',
                complete_400_frames=len(full), bounded_packet_count=len(packets),
                bounded_high_low_disagreements=sum(p['high_low_bit_disagreements'] for p in packets),
                timing_scope='marker-bounded packets with at least 16 leading bits',
                timing=timing, packets=packets,
                note='No filtering; empty/no-signal output is not a timing pass. Prefix comparison uses first full frame, not a changing-image model.')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('capture', type=Path)
    parser.add_argument('--bit', type=int, default=0, choices=range(8))
    parser.add_argument('--polarity', choices=['drain', 'gate'], default='drain')
    parser.add_argument('--output', type=Path)
    args = parser.parse_args()
    result = analyze_capture(args.capture, args.bit, args.polarity)
    text = json.dumps(result, indent=2)
    if args.output:
        args.output.parent.mkdir(parents=True, exist_ok=True)
        args.output.write_text(text + '\n', encoding='utf-8', newline='\n')
    else:
        print(text)


if __name__ == '__main__':
    main()
