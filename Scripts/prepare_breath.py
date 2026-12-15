"""Verify the optional speech benchmark. Only --fetch accesses public, pinned development files."""
import argparse
import csv
from hashlib import sha256
from pathlib import Path
import re
import tarfile
import tempfile
from urllib.request import urlopen


ROOT = Path(__file__).resolve().parents[1]
AUDIO = 'csun22/LibriVoc-Dataset/5dac316c71470d0c2744f3ba4b9ebd96efe5e4ef'
BREATH = 'ydqmkkx/Respiro-en/70e01c60c2f582c41092730680f2894ab24d6467'
PHONES = 'unilight/LibriTTS-R-MFA/5e7a5eb8b7ae56503620347e8fd5216e40810356'
LABELS = {'dev': '9f785ff4bc78839ea18df2a66d20c6de2ed49019e3d85b2533553335a4df8f00',
          'test': 'b7804ab2067d2bc4a8e18faa18a9e43f31dae58881284119cca2b0246097e04d'}
PARTS = ('6a87fc9203c803237d79b128d450eb84ce265da3c9bb95dff9a35d30fab2a80a',
         '6f3a5f891e01722bf86605ffd07594568682ec0b9d53445ad48a595a8df21585',
         '7a7e86a1ad8fd29bb97ccbe1227c376ea03697412cde563fc202fecf2917d9b8',
         'eb70b8ce57a06b6af0065cb11c5c4a344e1f98a80ac71d3e5b725f83fb9b9760')


def verify(path, digest, maximum):
    if path.stat().st_size > maximum or sha256(path.read_bytes()).hexdigest() != digest:
        raise ValueError(f'File mismatch. Check the source of {path.name}')


def resource(path, url, expected, limit, fetch):
    if not path.exists():
        if not fetch:
            raise FileNotFoundError(f'Provide {path} or use --fetch on the development machine.')
        path.parent.mkdir(parents=True, exist_ok=True)
        with urlopen('https://raw.githubusercontent.com/' + url, timeout=100) as stream:
            data = stream.read(limit + 1)
        if len(data) > limit or sha256(data).hexdigest() != expected:
            raise ValueError('Rejected download of ' + path.name)
        with path.open('xb') as f:
            f.write(data)
    verify(path, expected, limit)


def prepare_phones(folder, missing, fetch):
    # The upstream compressed tar is split at fixed byte offsets. Never unpack
    # file names, links or modes from the archive into the local filesystem.
    with tempfile.TemporaryFile(dir=folder) as combined:
        for i, digest in enumerate(PARTS):
            name = 'lab.tar.gz-a' + chr(ord('a') + i)
            part = folder / name
            resource(part, f'{PHONES}/{name}', digest, 48_000_000, fetch)
            combined.write(part.read_bytes())
        combined.seek(0)
        with tarfile.open(fileobj=combined, mode='r|gz', bufsize=65536) as archive:
            for entry in archive:
                if entry.name not in missing:
                    continue
                path, expected = missing.pop(entry.name)
                if not entry.isfile() or not 1 <= entry.size <= 50000:
                    raise ValueError('Invalid alignment entry')
                data = archive.extractfile(entry).read(entry.size)
                if sha256(data).hexdigest() != expected:
                    raise ValueError('Alignment hash mismatch')
                with path.open('xb') as dest:
                    dest.write(data)
                if not missing:
                    return
    raise ValueError(f'{len(missing)} alignments missing')


def prepare(folder, fetch):
    index = ROOT / 'Tests' / 'breath-index.csv'
    verify(index, '36219949a478c90a7c359d87913cb3f7fc2439155641aa809682629eabd15b07', 80000)
    with index.open(encoding='ascii') as f:
        rows = list(csv.DictReader(f))
    for split, expected in LABELS.items():
        name = f'datasets/{split}-clean.csv'
        resource(folder / name, f'{BREATH}/{name}', expected, 100000, fetch)
    speakers = {'dev': set(), 'test': set()}
    missing = {}
    for row in rows:
        key, split = row['id'], row['split']
        if not re.fullmatch(r'\d+_\d+_\d+_\d+', key) or split not in speakers:
            raise ValueError('Invalid speech record')
        speaker, book = key.split('_')[:2]
        speakers[split].add(speaker)
        name = f'{split}-clean/{speaker}/{book}/{key}'
        resource(folder / 'audio' / (key + '.wav'), f'{AUDIO}/{name}.wav',
                 row['wav_sha256'], 2_000_000, fetch)
        phone = folder / 'phones' / (key + '.lab')
        if not phone.exists():
            missing[f'lab/phone/{name}.lab'] = phone, row['lab_sha256']
        else:
            verify(phone, row['lab_sha256'], 50000)
    if not speakers['dev'].isdisjoint(speakers['test']):
        raise ValueError('Speaker leakage between splits')
    if missing:
        (folder / 'phones').mkdir(parents=True, exist_ok=True)
        prepare_phones(folder, missing, fetch)
    print(f'{len(rows)} recordings and alignments verified. '
          f'{len(speakers["dev"])} development and {len(speakers["test"])} test speakers.')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('folder', type=Path)
    parser.add_argument('--fetch', action='store_true', help='Download missing development files only.')
    opt = parser.parse_args()
    prepare(opt.folder, opt.fetch)
