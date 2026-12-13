from scenes import *
import sys

def wind(n,seed=423):
    rng=np.random.default_rng(seed)
    t=np.arange(n)/SR
    burst=.1+.9*np.maximum(0,np.sin(2*np.pi*t*.67))**1.5
    noise=sg.sosfilt(sg.butter(3,95,btype='lowpass',fs=SR,output='sos'),rng.normal(size=n))
    return level(burst*noise,.075)

def hum(n,f,offset=0):
    t=np.arange(n)/SR
    phase=2*np.pi*f*t+offset
    return level(np.sin(phase)+.44*np.sin(phase*2)+.35*np.sin(phase*3)+.21*np.sin(phase*5),.03)

def clicks(x):
    y=x.copy()
    for i,k in enumerate(range(535,len(x)-500,2711)):
        width=[1,1,2,4,8,19][i%6]
        y[k:k+width]+=(1-2*(i%2))*.56
    return y

def breathed(x,sr=SR):
    rng=np.random.default_rng(411)
    gap=np.zeros(sr)
    probe=sg.sosfilt(sg.butter(2,[630,4500],fs=sr,btype='bandpass',output='sos'),rng.normal(size=sr))
    b=level(probe*np.hanning(sr),.008)
    half=len(x)//2
    return np.concatenate([x[:half],gap,x[half:]]),np.concatenate([x[:half],b,x[half:]])

def instrument(name,n):
    t=np.arange(n)/SR
    rng=np.random.default_rng(6724)
    if name=='drums':
        phase=t%.48
        hats=sg.lfilter([1,-.84],[1],rng.normal(size=n))*np.exp(-45*(t%.24))
        kick=np.sin(2*np.pi*(56*phase+3*np.sin(25*phase)))*np.exp(-17*phase)
        snare=rng.normal(size=n)*np.exp(-22*((t+.24)%.96))
        return level(.67*hats+2*kick+.8*snare,.048)
    if name=='guitar':
        a=t%.67
        y=np.zeros_like(t)
        for f in [146.83,220,293.66,349.23,440]:
            for i in [1,2,3,4,5,6,9,12]:
                y+=np.sin(2*np.pi*i*f*a+.12*rng.normal())*np.exp(-(2.5+.54*i)*a)/i**.81
        return level(y,.048)
    if name=='bass':
        f=np.array([73.41,55,65.41,61.74])[(t/.84).astype(int)%4]
        phase=np.cumsum(f*2*np.pi/SR)
        y=np.sin(phase)+.32*np.sin(2*phase)+.2*np.sin(3*phase)
        return level(y*(.12+np.exp(-3.2*(t%.84))),.048)
    return level(accompaniment(name),.048)[:n]

def main(program):
    for stem in ('198-209-0000','3436-172162-0000','singing'):
        x=level(read(stem,6)) if stem!='singing' else singing(6)
        print(stem,flush=True)
        for name,signal in [('DeWind',x+wind(len(x))),('DeClick',clicks(x)),
                            ('DeHum',x+hum(len(x),50)),('DeHum',x+hum(len(x),60))]:
            y=render(program,signal,params=module(name))
            intact=render(program,x,params=module(name))
            assert snr(x,y)>snr(x,signal)+5, name
            assert sisdr(x,intact)>18, name
            print(f' {name:9s} SNR {snr(x,signal):6.2f} -> {snr(x,y):6.2f}, clean SI-SDR {sisdr(x,intact):6.2f}',flush=True)
        for peak in (.68,.85):
            clean=x/np.max(abs(x))*.88
            z=clean.clip(-peak*.88,peak*.88)
            y=render(program,z,params=module('DeClip'))
            assert snr(clean,y)>snr(clean,z)+1, stem
            assert np.max(abs(y))<1.00001
            print(f' DeClip {peak:.2f} SNR {snr(clean,z):6.2f} -> {snr(clean,y):6.2f}, peak {np.max(abs(y)):.3f}',flush=True)
        dry,z=breathed(x)
        y=render(program,z,params=module('DeBreath'))
        idx=slice(len(x)//2,len(x)//2+SR)
        assert db(rms(z[idx])/rms(y[idx]))>6
        print(f' DeBreath attenuation {db(rms(z[idx])/rms(y[idx])):.2f}, clean SI-SDR {sisdr(x,render(program,x,params=module("DeBreath"))):.2f}',flush=True)
        for kind in ['drums','guitar','bass','jazz']:
            ref=instrument(kind,len(x))
            z=x+sg.lfilter([.9,.15,-.13],[1],np.roll(ref,30))
            y=render(program,z,params=module('DeBleed'))
            out=render(program,z,ref=ref,params=module('DeBleed'))
            assert sisdr(x,out)>sisdr(x,z)+6, kind
            assert sisdr(x,y)>sisdr(x,z)-.1, kind
            print(f' DeBleed {kind:7s} SI-SDR {sisdr(x,z):5.2f}, no ref {sisdr(x,y):5.2f}, with ref {sisdr(x,out):5.2f}',flush=True)
if __name__=='__main__': main(sys.argv[1])
