"""Compare two core builds with independently compensated delays and block sizes."""
from argparse import ArgumentParser

import numpy as np
from audio_utils import MODULES, render


def main():
    parser = ArgumentParser(description=__doc__)
    parser.add_argument('first')
    parser.add_argument('second')
    parser.add_argument('--tolerance',type=float,default=0.)
    args=parser.parse_args()
    rng=np.random.default_rng(11660)
    checked=0
    worst=0.
    combination={name+'.on':1 for name in MODULES}
    for rate in (44100,48000,88200,96000):
        for channels in (1,2):
            t=np.arange(rate//3)*2*np.pi/rate
            left=.12*np.sin(207*t)+.06*np.sin(411*t)+rng.normal(0,.026,len(t))
            source=left if channels==1 else np.column_stack((left,.81*left+rng.normal(0,.035,len(t))))
            refs=rng.normal(0,.02,(len(t),2))
            for profile in range(4):
                for settings in ({},combination):
                    options={**settings, 'profile':profile}
                    original=render(args.first,source,rate,0,refs,options)
                    revised=render(args.second,source,rate,173,refs,options)
                    delta=float(np.max(abs(original-revised)))
                    checked+=1
                    worst=max(worst,delta)
                    if delta>args.tolerance:
                        print(rate,channels,profile,'chain' if settings else 'Denoise',f'{delta:.8g}')
    print(f'{checked} aligned comparisons. Max |error| = {worst:.9g}',flush=True)
    if worst>args.tolerance:
        raise SystemExit(1)


if __name__ == '__main__':
    main()
