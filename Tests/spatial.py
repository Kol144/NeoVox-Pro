"""Voice Isolation. Image of a single source and speech/music at different pan positions."""
import csv
import sys
import numpy as np
from scipy import signal
import soundfile as sf
from audio_utils import ROOT, db, level, module, render, rms, sisdr
from material import SR, source
from scenes import accompaniment


def music(stem, start, n):
    path = ROOT/"Tests"/"Audio"/(stem+".hq.ogg")
    with sf.SoundFile(path) as f:
        f.seek(start*f.samplerate)
        x = f.read(int(np.ceil(n*f.samplerate/SR))+1, always_2d=True)
        return level(signal.resample_poly(x, SR, f.samplerate)[:n])


def measure(program, checked=True, profile=1):
    settings = dict(module("Isolation", 87), profile=profile)
    out = csv.writer(sys.stdout, lineterminator="\n")
    out.writerow(("voice", "scene", "input_si_sdr", "output_si_sdr", "improvement_db", "orthogonal_db"))
    worst = -180.
    for name in ("speech-A", "speech-B", "solo"):
        x = source(name, 3)
        jazz = accompaniment("jazz", 3)
        # Angles are known only to the evaluator. No reference is passed.
        for pan, scene, angle in [
                ((1., 0.), "clean-left", None), ((0., 1.), "clean-right", None),
                ((1., .32), "clean-pan", None), ((1., -1.), "clean-inverted", None),
                ((1., 1.), "center", (1., -.65)), ((1., 0.), "separate", (0., 1.)),
                ((0., 1.), "right-over-center", (1., 1.)), ((1., .3), "nearby", (1., .85)),
                ((.4, 1.), "pan-over-left", (1., -.2)), ((1., -1.), "opposite", (1., 1.)),
                ((1., 1.), "jazz", "jazz"), ((1., 1.), "strings", "strings")]:
            target = level(x[:,None]*pan)
            if angle is None:
                mixed = target.copy()
            elif angle == "jazz":
                mixed = target + music("Kevin_MacLeod_-_Vibe_Ace", 20, len(x))
            elif angle == "strings":
                mixed = target + music("Strings", 11, len(x))
            else:
                mixed = target + level(jazz[:,None]*angle)
            y = render(program, mixed, block=0, params=settings)
            # Energy rotated into an orthogonal channel by the processing.
            cross = db(rms(y[:,0]*pan[1]-y[:,1]*pan[0])/rms(y[:,0]*pan[0]+y[:,1]*pan[1]))
            before = sisdr(target, mixed) if angle is not None else None
            after = sisdr(target, y)
            delta = after-before if before is not None else None
            out.writerow([name,scene]+["" if v is None else f"{v:.6f}" for v in (before,after,delta,cross)])
            sys.stdout.flush()
            if angle is None:
                worst = max(worst,cross)
                if checked:
                    assert cross < -85 and after > 8, (name,scene,cross,after)
            elif checked:
                lower = {"center":9,"separate":7,"right-over-center":4,"nearby":3,"pan-over-left":7,
                         "opposite":2,"jazz":4,"strings":3}
                assert delta>lower[scene], (name,scene,delta)
    # Between channel switches a completely silent side must stay silent.
    t = np.arange(len(x))/SR
    pos = (t//.3 % 2).astype(int)
    target = np.column_stack((x*(1-pos),x*pos))
    y = render(program,target,block=127,params=settings)
    compare = (t%.3>.035) & (t%.3<.265)
    leak = float(np.max(np.abs(y[compare,1-pos[compare]])))
    print(f"Maximum off-axis level on clean sources {worst:.2f} dB, silent side peak {leak:.8f}",file=sys.stderr)
    if checked:
        assert leak < 2.e-5


if __name__ == "__main__":
    measure(sys.argv[1])
