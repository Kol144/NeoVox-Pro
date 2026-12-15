"""Compare aligned breathing evaluations by speaker and by annotated event."""
import argparse
import csv
from collections import Counter
import math
from pathlib import Path
from statistics import median


def read(path):
    with path.open(encoding='ascii') as f:
        rows = list(csv.DictReader(f))
    result = {}
    for row in rows:
        key = row['id']
        gains = [float(value) for value in row['event_db'].split()]
        if key in result or len(gains) != int(row['marks']) or not all(map(math.isfinite, gains)):
            raise ValueError(f'Bad or duplicated record {key}')
        result[key] = row, gains
    return result


def compare(before, after):
    a, b = read(before), read(after)
    if a.keys() != b.keys() or not a:
        raise ValueError('Different or missing utterances')
    stats, speakers = Counter(), Counter()
    fields = ['breath', 'other', 'speech', 'fricative']
    references, outputs = [], []
    for key, (r, old) in a.items():
        s, new = b[key]
        if any(r[k] != s[k] for k in ['seconds', 'marks'] + fields):
            raise ValueError(f'References differ for {key}')
        for k in fields:
            stats[k] += int(r[k])
            stats['before_' + k] += int(r[k + '_reduced'])
            stats['after_' + k] += int(s[k + '_reduced'])
        for x, y in zip(old, new):
            stats[('kept' if y >= 2 else 'lost') if x >= 2 else ('new' if y >= 2 else 'below')] += 1
        if new:
            speakers[key.split('_')[0]] += sum(new) - sum(old)
        references.extend(old)
        outputs.extend(new)
    print(f'{len(a)} utterances, {len(outputs)} marked intervals. Median dB '
          f'{median(references):.3f} -> {median(outputs):.3f}.')
    print(f'At 2 dB, {stats["kept"]} kept, {stats["new"]} new, '
          f'{stats["lost"]} lost, {stats["below"]} below both times.')
    print(f'{sum(v > 0 for v in speakers.values())}/{len(speakers)} readers with breaths '
          'had higher average attenuation within those intervals.')
    for k in fields:
        print(f'{k} frames reduced at least 1 dB: {stats["before_"+k]} -> '
              f'{stats["after_"+k]} of {stats[k]}')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('before', type=Path)
    parser.add_argument('after', type=Path)
    opt = parser.parse_args()
    compare(opt.before, opt.after)
