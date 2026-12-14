"""Held-out natural singing and measured-room regression tests (CC BY 4.0)."""
from hashlib import sha256
import sys
import numpy as np
from scipy import signal
import soundfile as sf

from audio_utils import ROOT, db, level, module, read, render, rms, sisdr, snr
from scenes import SR, accompaniment
from repairs import breathed, hum, instrument, wind


def recording(name, digest):
    path = ROOT / 'Tests' / 'Audio' / name
    if sha256(path.read_bytes()).hexdigest() != digest:
        raise ValueError(f'Unexpected audio fixture {path.name}')
    return sf.read(path)


def solo(seconds=6, offset=0):
    x, rate = recording('vocadito_1.wav', 'b509768315efad8120183b48e01d6090f1649d5bcc691241940dc7a100274ab8')
    data = x[round(rate * offset):round(rate * (offset + seconds))]
    output = signal.resample_poly(data, SR, rate)[:round(seconds * SR)]
    assert len(output) == round(seconds * SR)
    return level(output)


def measured_room(x):
    """Report reflections relative to the direct 2 ms of this same microphone.

    Apply both IRs in the measured 8 kHz domain. Interpolating the IR to
    48 kHz cannot recover any upper octaves. Preserve this distinction in tests.
    """
    ir, rate = recording('VOiCES-rm1.wav', '005ae0ed63c64887c7d3c7e3c774be89ce942c6e8aaf5f0b7a8871b47310a179')
    assert rate == 8000 and len(ir) == 2320
    peak = int(np.argmax(abs(ir)))
    near = ir[:peak + int(rate * .002)]
    source = signal.resample_poly(x, rate, SR)
    source = np.pad(source, (0, rate // 2))

    def apply(response):
        y = signal.fftconvolve(source, response)[peak:peak + len(source)]
        return signal.resample_poly(y, SR, rate)[:len(x) + SR // 2]

    direct = apply(near)
    scale = rms(x) / rms(direct[:len(x)])
    return direct * scale, apply(ir) * scale


def check(program):
    for name, dry in [('speech-A', read('198-209-0000', 5)), ('speech-B', read('3436-172162-0000', 5)),
                      ('solo', solo(5, 6))]:
        direct, room = measured_room(level(dry))
        out = render(program, room, block=0, params=module('DeReverb', 85, release=380))
        late = slice(len(dry) + int(.035 * SR), len(dry) + int(.235 * SR))
        change = db(rms(room[late]) / rms(out[late]))
        before, after = sisdr(direct, room), sisdr(direct, out)
        print(f'VOiCES room 1 {name} tail {change:.2f} dB, SI-SDR {before:.2f} -> {after:.2f}', flush=True)
        assert change > 1 and after > before

    for offset in (0, 10, 22):
        voice = solo(6, offset)
        for label, noise, stage in [
            ('white', level(np.random.default_rng(907).normal(size=len(voice))), 'Denoise'),
            ('jazz', accompaniment('jazz'), 'Isolation'), ('strings', accompaniment('strings'), 'Isolation'),
            ('gust', wind(len(voice)), 'DeWind'), ('mains', hum(len(voice), 50), 'DeHum'),
            ('spill', instrument('guitar', len(voice)), 'DeBleed')]:
            source = voice + noise
            ref = noise if stage == 'DeBleed' else None
            out = render(program, source, ref=ref, block=0, params=module(stage, 87))
            before, after = sisdr(voice, source), sisdr(voice, out)
            print(f'vocadito S1 @{offset:2}s {stage:10s} {label:8s} SI-SDR {before:6.2f} -> {after:6.2f}', flush=True)
            minimum = {'Denoise': 6, 'Isolation': 2, 'DeHum': 4, 'DeBleed': 4, 'DeWind': 4}
            assert after > before + minimum[stage]
        clean, with_breath = breathed(voice)
        out = render(program, with_breath, params=module('DeBreath'))
        idx = slice(len(voice)//2, len(voice)//2+SR)
        change = db(rms(with_breath[idx]) / rms(out[idx]))
        print(f'vocadito S1 @{offset:2}s DeBreath inserted breath {change:.2f} dB, clean retention '
              f'{snr(voice, render(program, voice, params=module("DeBreath"))):.2f} dB SNR', flush=True)
        assert change > 4


if __name__ == '__main__':
    check(sys.argv[1:])
