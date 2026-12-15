"""Deterministic audio scenes. No training examples appear in these fixtures."""
from audio_utils import *
SR=48000

def room_ir(rt60=.62,early=.29,tail=.65,seed=59):
    # Direct path at zero, distinct early reflections and a band-limited
    # diffuse field with the requested nominal 60 dB decay.
    rng=np.random.default_rng(seed)
    ir=np.zeros(round(SR*(rt60+.08)))
    ir[0]=1
    for delay,g in [(7,.42),(12.3,-.54),(17,.74),(22.4,.51),(31.3,-.25),(44.1,.19)]:
        ir[round(SR*delay/1000)]+=g*early
    t=np.arange(len(ir))/SR
    diffuse=sg.lfilter([1],[1,-.72],rng.standard_normal(len(ir)))
    diffuse*=np.minimum(1,np.maximum(0,(t-.018)/.011))*10**(-3*t/rt60)
    ir+=diffuse*(tail/np.linalg.norm(diffuse))
    return ir

def reverb(x,**kw):
    return sg.fftconvolve(x,room_ir(**kw))[:len(x)]

def accompaniment(name,seconds=6):
    stem,offset={'jazz':('Kevin_MacLeod_-_Vibe_Ace',11),'strings':('Strings',8)}[name]
    return level(read(stem,seconds,offset))

def singing(seconds=6,pitch=192):
    # A glottal source with an evolving formant envelope and vibrato.
    t=np.arange(round(SR*seconds))/SR
    notes=np.array([0,5,7,3,7,10,8,7,5,2])
    which=(t/.6).astype(int)%len(notes)
    f=pitch*2.**(notes[which]/12)*(1+.018*np.sin(2*np.pi*5.2*t))
    phase=np.cumsum(f)*2*np.pi/SR
    pulse=sg.sawtooth(phase,.37)
    v=sg.lfilter([1,-.88],[1],pulse)
    out=np.zeros_like(t)
    for i,formants in enumerate([(730,1090,2440),(480,1720,2630),(330,2220,3000)]):
        a=np.zeros_like(v)
        for k,r in enumerate(formants):
            b,c=sg.iirpeak(r,6+k*2,fs=SR)
            a+=sg.lfilter(b,c,v)*(.65**k)
        out+=a*np.clip(np.cos(2*np.pi*(t/1.8-i/3))+.35,0,1)
    out*=np.minimum(1,18*np.sin(np.pi*t/.6)**2)
    return level(out)

def test_room(program):
    for stem in ('198-209-0000','3436-172162-0000'):
        dry=np.pad(level(read(stem,5)),(0,SR))
        for rt in (.32,.65,1.05):
            wet=reverb(dry,rt60=rt)
            ans=render(program,wet,params=module('DeReverb',90,release=rt*1000))
            tail=slice(5*SR+2400,6*SR)
            delta=db(rms(wet[tail])/rms(ans[tail]))
            a,b=sisdr(dry,wet),sisdr(dry,ans)
            print(f'Room {stem} RT60={rt}s: tail {delta:.2f} dB, SI-SDR {a:.2f} -> {b:.2f}',flush=True)
            assert delta>1
            assert b>a-.4

def test_voice(program):
    for name in ('jazz','strings'):
        mus=accompaniment(name)
        for stem in ('198-209-0000','3436-172162-0000','singing'):
            dry=level(read(stem,6)) if stem!='singing' else singing()
            x=dry+mus
            for stereo in (False,True):
                mix=np.column_stack((x,dry-.65*mus)) if stereo else x
                target=np.column_stack((dry,dry)) if stereo else dry
                y=render(program,mix,params=module('Isolation',87))
                a,b=sisdr(target,mix),sisdr(target,y)
                print(f'Voice {stem} + {name} {"stereo" if stereo else "mono"}: SI-SDR {a:.2f} -> {b:.2f}',flush=True)
                # A weak speech posterior on sustained singing used to let
                # the stereo tracker lock on to the accompaniment instead.
                floor = 2 if stereo else 1
                assert b>a+floor, (stem,name,stereo,a,b)

if __name__=='__main__':
    import sys
    test_room(sys.argv[1])
    test_voice(sys.argv[1])
