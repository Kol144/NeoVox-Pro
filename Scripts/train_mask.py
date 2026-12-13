"""Train the small causal Eco/Live mask from scratch, with no external service.
Use OPENBLAS_NUM_THREADS=1 for reproducibility. Only the emitted C++ header ships.
The two speech clips used for evaluation never enter the training batches.
"""
from pathlib import Path
import hashlib
import numpy as np
import scipy.signal as sg
from scipy.ndimage import uniform_filter1d
import soundfile as sf

ROOT=Path(__file__).resolve().parents[1]
rng=np.random.default_rng(74601)
SR=48000

def vocal(duration=1.6):
    n=round(SR*duration)
    t=np.arange(n)/SR
    pitch=rng.uniform(83,345)
    phase=2*np.pi*np.cumsum(pitch*(1+.015*np.sin(2*np.pi*5*t)
                                  +.13*np.sin(2*np.pi*rng.uniform(.8,2.4)*t)))/SR
    excitation=sg.sawtooth(phase,width=rng.uniform(.15,.43))+.05*rng.normal(size=n)
    y=np.zeros_like(t)
    for freq,width,scale in [(rng.uniform(280,920),100,1.),(rng.uniform(970,2400),170,.85),
                             (rng.uniform(2500,3500),220,.6),(4300,500,.27),(6200,850,.13)]:
        b,a=sg.iirpeak(freq,freq/width,fs=SR)
        y+=scale*sg.lfilter(b,a,excitation)
    breath=sg.lfilter([1,-.8],[1],rng.normal(size=n))
    y+=breath*.017*np.maximum(0,np.sin(2*np.pi*3*t))**12
    syllables=np.maximum(0,.35+np.sin(2*np.pi*rng.uniform(.7,3.8)*t))
    return y*syllables**.75

def rms(y): return np.sqrt(np.mean(y*y)+1e-14)
def noise(n):
    t=np.arange(n)/SR
    a=rng.uniform(-.45,.998)
    y=sg.lfilter([1],[1,-a],rng.normal(size=n))
    if rng.random()<.54:
        tone=rng.uniform(40,460)
        y+=rms(y)*rng.uniform(.1,2.0)*np.sin(2*np.pi*t*tone)
    if rng.random()<.35:
        y+=.5*sg.lfilter([1],[1,-.995],rng.standard_normal(n))
    if rng.random()<.55:
        y*=.62+.42*np.sin(2*np.pi*t*rng.uniform(.15,3))
    return y

def features(p,n,sr):
    # These equations also run in Source/Neural/FastMask.cpp.
    dt=n*.5/sr
    freq=np.arange(p.shape[1])*sr/n
    level=10*np.log10(1e-13+p)
    avg=10*np.log10(1e-13+p.mean(1,keepdims=True))
    peak=level.max(1,keepdims=True)
    mid=10*np.log10(1e-13+p[:,freq<=3800].mean(1,keepdims=True))
    bright=10*np.log10(1e-13+p[:,freq>5200].mean(1,keepdims=True))
    slow=level[0].copy()
    floor=slow.copy()
    delta=np.zeros_like(slow)
    track=np.empty((3,*p.shape))
    for k,d in enumerate(level):
        delta+= (1-np.exp(-dt/.1))*(np.abs(d-slow)-delta)
        slow+= (1-np.exp(-dt/.08))*(d-slow)
        floor=np.minimum(slow,floor+dt*6.5)
        track[:,k,:]=np.stack((slow,floor,delta),axis=0)
    slow,floor,delta=track
    narrow=uniform_filter1d(level,5,axis=1,mode='nearest')
    broad=uniform_filter1d(level,17,axis=1,mode='nearest')
    pitch=np.log2(1+freq/120.)/4.-1
    items=[(level+76)/33,(avg+73)/35,(level-avg)/18,(level-narrow)/10,(narrow-broad)/12,
           (level-slow)/12,(slow-floor)/22,(level-floor)/16,(peak-level)/32,
           (avg-level.mean(axis=1,keepdims=True))/20,(mid-bright)/22,delta/10,
           pitch[None,:],(slow-uniform_filter1d(slow,7,axis=1,mode='nearest'))/9,
           (mid-avg)/6,(level-np.vstack((level[:1],level[:-1])))/14]
    return np.clip(np.stack(np.broadcast_arrays(*items),axis=-1),-4,4).astype('f')

def batches():
    speech,rate=sf.read(ROOT/'Tests/Training/5703-47212-0000.hq.ogg')
    speech=sg.resample_poly(speech,3,1)
    assert rate==16000
    xs,ys=[],[]
    for i in range(144):
        length=int(1.6*SR)
        start=rng.integers(len(speech)-length)
        s=speech[start:start+length] if i%2 else vocal()
        s=s/rms(s)*10**rng.uniform(-2.2,-.92)
        z=noise(len(s))
        z=z/rms(z)*rms(s)*10**(-rng.uniform(-7,28)/20)
        if i%11==0: z*=.001
        if i%13==0: s=np.zeros_like(s)
        n=384 if (i//2)%2 else 768
        window=np.sin(np.pi*.5*np.sin(np.pi*(np.arange(n)+.5)/n)**2)
        def spec(x):
            frames=np.lib.stride_tricks.sliding_window_view(np.pad(x,(n//2,0)),n)[::n//2]
            return np.fft.rfft(frames*window)/n
        a,b=spec(s),spec(z)
        feat=features(abs(a+b)**2,n,SR)
        target=np.sqrt(abs(a)**2/(abs(a)**2+abs(b)**2+1e-15))
        # Sample half of each minibatch from the most important voice region.
        rows=np.arange(len(a))[:,None]
        index=rng.integers(0,a.shape[1],size=(len(a),24))
        index[:,:12]//=5
        xs.append(feat[rows,index].reshape(-1,16))
        ys.append(target[rows,index].astype('f').reshape(-1,1))
    return np.concatenate(xs),np.concatenate(ys)

def train(x,y):
    # Two ReLU layers and a sigmoid, optimized by Adam on soft Wiener targets.
    def weight(a,b): return rng.normal(size=(a,b),scale=np.sqrt(1.5/a)).astype('f')
    params=[weight(16,24),np.zeros(24,'f'),weight(24,12),np.zeros(12,'f'),weight(12,1),np.zeros(1,'f')]
    w1,b1,w2,b2,w3,b3=params
    first=[np.zeros_like(p) for p in params]
    second=[np.zeros_like(p) for p in params]
    steps=0
    def infer(a):
        u=np.maximum(0,a@w1+b1)
        v=np.maximum(0,u@w2+b2)
        return u,v,1/(1+np.exp(np.clip(-v@w3-b3,-50,50)))
    nt=len(x)-50000
    print(len(x),'examples',sum(p.size for p in params),'parameters',flush=True)
    for epoch in range(20):
        order=rng.permutation(nt)
        for k in range(0,nt,2048):
            idx=order[k:k+2048]
            a=x[idx]
            u,v,pred=infer(a)
            e=(pred-y[idx])*(1+.55*y[idx])/len(a)
            g2=(e@w3.T)*(v>0)
            g1=(g2@w2.T)*(u>0)
            grad=[a.T@g1,g1.sum(0),u.T@g2,g2.sum(0),v.T@e,e.sum(0)]
            steps+=1
            lr=(.0028 if epoch<14 else .0008)*np.sqrt(1-.999**steps)/(1-.9**steps)
            for p,m,t,g in zip(params,first,second,grad):
                m*=.9
                m+=.1*g
                t*=.999
                t+=.001*g*g
                p-=lr*m/(np.sqrt(t)+1e-8)
        rmse=np.mean((infer(x[nt:])[-1]-y[nt:])**2)**.5
        print(f'epoch {epoch+1} validation RMSE {rmse:.5f}',flush=True)
    return params

def export(params):
    text=['// Generated from the documented training inputs by Scripts/train_mask.py.',
          '#pragma once','namespace nv::fastweights {']
    for name,p in zip(['w1','b1','w2','b2','w3','b3'],params):
        text.append(f'inline constexpr float {name}[]={{')
        flat=p.flatten()
        for i in range(0,len(flat),8):
            text.append('    '+','.join(f'{v:.9e}f' for v in flat[i:i+8])+',')
        text.append('};')
    text.append('}')
    header=ROOT/'Models/FastWeights.h'
    header.write_text('\n'.join(text)+'\n',encoding='utf-8',newline='\n')
    print('SHA256',hashlib.sha256(header.read_bytes()).hexdigest())

if __name__=='__main__':
    export(train(*batches()))
