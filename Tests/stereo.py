"""Stereo speech, panning and linked-gain regression at 48 kHz."""
import sys
import numpy as np
from audio_utils import level, module, render, sisdr, snr
from material import SR, source, noise


def evaluate(program, enforce=True):
    cfg = dict(module("Denoise", 100, preserve=0, smooth=0), profile=2)
    for name in ("speech-A", "speech-B", "solo"):
        x = source(name, 4)
        n = len(x)
        t = np.arange(n) / SR
        pink = noise("pink", n)
        variable = noise("variable", n, 413)
        ones = np.ones(n)
        zero = np.zeros(n)
        # Interchannel diversity with no competing speakers.
        for scene, l, r, nl, nr in [
            ("single", zero, ones, zero, pink),
            ("center", ones, ones, pink, variable),
            ("lead-left", ones, .22*ones, variable, pink),
            ("slow-pan", np.cos(t), np.sin(t), pink, variable),
            ("hard-pan", (t % .16 < .08), (t % .16 >= .08), variable, pink),
            ("wide", ones, -ones, pink, variable),
        ]:
            target = np.column_stack((x*l, x*r))
            interference = level(np.column_stack((nl,nr)), np.sqrt(np.mean(target**2)))
            mixture = target + interference
            y = render(program, mixture, block=0, params=cfg)
            before, after = sisdr(target,mixture), sisdr(target,y)
            improvement = after-before
            print(f"{name},{scene},{before:.7f},{after:.7f},{improvement:.7f}",flush=True)
            if enforce:
                assert improvement > 7., (name,scene,improvement)
                if scene == "single":
                    ref = render(program, mixture[:,1], block=67, params=cfg)
                    assert not np.any(y[:,0])
                    assert snr(ref, y[:,1]) > 75, snr(ref, y[:,1])
    # Permuting L/R should simply permute the two processed signals.
    swapped = render(program,mixture[:,::-1],block=191,params=cfg)
    error = np.max(np.abs(swapped[:,::-1]-y))
    print(f"interchange,{error:.9g}",file=sys.stderr,flush=True)
    if enforce:
        assert error < 1.e-5


if __name__ == "__main__":
    print("source,scene,input_si_sdr,output_si_sdr,delta")
    evaluate(sys.argv[1])
