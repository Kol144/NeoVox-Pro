"""Independent, optional breathing evaluation. Reads local data only. See SpeechEvaluation.md."""
import argparse
import csv
from hashlib import sha256
import json
from pathlib import Path
import re
import sys

import numpy as np
from scipy import signal
import soundfile as sf

from audio_utils import module, render, ROOT, db, rms, PROFILES

# Review the complete event, including its start and release. A separate 10 ms
# measure is deliberately sensitive to reductions inside otherwise clean words.
EVENT_DB = 2.
FRAME_DB = 1.
MIN_DB = -72.
FRICATIVES = {'S', 'SH', 'F', 'TH', 'HH'}
ANNOTATIONS = {
    'dev': '9f785ff4bc78839ea18df2a66d20c6de2ed49019e3d85b2533553335a4df8f00',
    'test': 'b7804ab2067d2bc4a8e18faa18a9e43f31dae58881284119cca2b0246097e04d'
}


def checked(path, expected, limit):
    if path.stat().st_size > limit or sha256(path.read_bytes()).hexdigest() != expected:
        raise ValueError(f'Unexpected file {path.name}')
    return path


def corpus(folder, split):
    labels = checked(folder / 'datasets' / f'{split}-clean.csv', ANNOTATIONS[split], 100000)
    with labels.open(encoding='ascii') as f:
        marks = {r['path']: json.loads(r['breath']) for r in csv.DictReader(f)}
    with (ROOT / 'Tests' / 'breath-index.csv').open(encoding='ascii') as f:
        rows = [r for r in csv.DictReader(f) if r['split'] == split]
    if len(rows) != {'dev': 282, 'test': 94}[split] or len({r['id'] for r in rows}) != len(rows):
        raise ValueError('Incomplete speech index')
    for row in rows:
        key = row['id']
        if not re.fullmatch(r'\d+_\d+_\d+_\d+', key):
            raise ValueError('Invalid utterance ID')
        path = checked(folder / 'audio' / (key + '.wav'), row['wav_sha256'], 2_000_000)
        phone = checked(folder / 'phones' / (key + '.lab'), row['lab_sha256'], 50_000)
        phones = []
        for line in phone.read_text(encoding='ascii').splitlines():
            a, b, label = line.split('\t')
            phones.append((float(a), float(b), label))
        x, fs = sf.read(path)
        if fs != 24000 or x.ndim != 1 or not np.isfinite(x).all():
            raise ValueError(f'Unexpected audio format {key}')
        duration = len(x) / fs
        if abs(phones[-1][1] - duration) > .06 or any(
                not 0 <= a < b <= duration + .01 for a, b in marks[key]):
            raise ValueError(f'Inconsistent reference duration {key}')
        yield key, x, fs, marks[key], phones


def reduction(x, y):
    return float(db(rms(x) / rms(y)))


def measure(x, y, fs, marks, phones):
    hop = fs // 100
    n = len(x) // hop
    times = (np.arange(n) + .5) * hop / fs
    levels = [10 * np.log10(np.mean(z[:n*hop].reshape(n, hop) ** 2, axis=1) + 1e-20)
              for z in (x, y)]
    drop = levels[0] - levels[1]
    active = levels[0] >= MIN_DB
    reduced = drop >= FRAME_DB
    target = np.zeros(n, bool)
    events = []
    for a, b in marks:
        start, stop = round(a * fs), round(b * fs)
        target |= (times >= a) & (times < b)
        events.append(reduction(x[start:stop], y[start:stop]))
    spoken, fricative = np.zeros(n, bool), np.zeros(n, bool)
    for a, b, ph in phones:
        if not ph:
            continue
        indices = slice(*np.searchsorted(times, (a, b)))
        spoken[indices] = True
        if ph in FRICATIVES:
            fricative[indices] = True
    stats = {'seconds': len(x)/fs, 'marks': len(marks), 'hits': sum(v >= EVENT_DB for v in events)}
    for name, mask in (('breath', target), ('other', ~target),
                       ('speech', spoken & ~target), ('fricative', fricative & ~target)):
        stats[name] = int(np.sum(active & mask))
        stats[name + '_reduced'] = int(np.sum(active & mask & reduced))
    return stats, events


def evaluate(opt):
    program = opt.program
    settings = module('DeBreath', opt.amount, sensitivity=opt.sensitivity)
    settings['profile'] = PROFILES.index(opt.profile)
    rows, values = [], []
    for key, x, fs, marks, phones in corpus(opt.corpus, opt.split):
        samples = signal.resample_poly(x, opt.rate, fs) * 10**(opt.gain/20)
        y = render(program, samples, opt.rate, block=0, params=settings)
        stats, events = measure(samples, y, opt.rate, marks, phones)
        values.extend(events)
        rows.append(dict(id=key, **stats, event_db=' '.join(f'{v:.5f}' for v in events)))
    if opt.csv:
        with opt.csv.open('w', encoding='ascii', newline='') as f:
            writer = csv.DictWriter(f, fieldnames=rows[0].keys(), lineterminator='\n')
            writer.writeheader()
            writer.writerows(rows)
    totals = {k: sum(row[k] for row in rows) for k in stats}
    speakers = {row['id'].split('_')[0] for row in rows}
    def pct(k):
        return round(100 * totals[k + '_reduced'] / max(1, totals[k]), 3)

    report = dict(split=opt.split, profile=opt.profile, rate=opt.rate, amount=opt.amount,
                  sensitivity=opt.sensitivity, gain_db=opt.gain, utterances=len(rows), speakers=len(speakers),
                  **totals, event_mean_db=round(float(np.mean(values)), 3),
                  event_median_db=round(float(np.median(values)), 3),
                  event_hit_pct=round(100*totals['hits']/len(values), 2),
                  breath_pct=pct('breath'), other_pct=pct('other'),
                  speech_pct=pct('speech'), fricative_pct=pct('fricative'))
    report['seconds'] = round(report['seconds'], 3)
    print(json.dumps(report, sort_keys=True))
    return report


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--corpus', type=Path, required=True)
    parser.add_argument('--split', choices=['dev', 'test'], default='dev')
    parser.add_argument('--profile', choices=PROFILES, default='Balanced')
    parser.add_argument('--amount', type=float, default=80.)
    parser.add_argument('--sensitivity', type=float, default=50.)
    parser.add_argument('--gain', type=float, default=0.)
    parser.add_argument('--rate', type=int, choices=[44100, 48000, 88200, 96000], default=48000)
    parser.add_argument('--csv', type=Path)
    parser.add_argument('--program', nargs='+', required=True)
    if not __debug__:
        sys.exit('Run tests with assertions enabled')
    evaluate(parser.parse_args())
