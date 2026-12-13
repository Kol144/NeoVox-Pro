from audio_utils import *
import sys

def main(program):
    for stem in ['198-209-0000','3436-172162-0000']:
        clean=level(read(stem))
        noise=level(sg.lfilter([1],[1,-.82],np.random.default_rng(907).standard_normal(len(clean))))
        x=clean+noise
        print(stem, 'input', scores(clean,x),flush=True)
        for q,mode in enumerate(PROFILES):
            config=module('Denoise',100,preserve=0,smooth=0)
            config['profile']=q
            y=render(program,x,block=0,params=config)
            a,b,c=scores(clean,y)
            print(f'{stem} {mode}: SNR {a:.3f}, SI-SDR {b:.3f}, STOI {c:.4f}',flush=True)
            assert b>1.0, f'SI-SDR too low: {stem} {mode}'
            if q in (1,2): assert b>6 and c>0.78
if __name__=='__main__':main(sys.argv[1])
