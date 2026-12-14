"""Common deterministic test utilities. Not used by the plugin."""
from pathlib import Path
import subprocess

import numpy as np
import scipy.signal as sg
import soundfile as sf
from pystoi import stoi

ROOT=Path(__file__).resolve().parents[1]
MODULES=['DeClip','DeClick','DeHum','DeWind','Denoise','DeReverb','Isolation','DeBleed','DeBreath']
CONTROLS=['on','bypass','amount','wet','sensitivity','preserve','smooth','threshold','mode','frequency','harmonics','bandwidth','attack','release','duration']
GLOBAL=['bypass','mix','profile','order','match','trim']
PROFILES=['Eco','Balanced','Ultra','Live']

def key(name):
    if isinstance(name,int): return name
    if '.' in name:
        m,c=name.split('.')
        return 40+MODULES.index(m)*16+CONTROLS.index(c)
    return GLOBAL.index(name)

def render(program,x,sr=48000,block=256,ref=None,params=None,preset=None):
    n=len(x)
    ch=1 if x.ndim==1 else x.shape[1]
    tool=list(program) if isinstance(program,(list,tuple)) else [str(program)]
    aux=0 if ref is None else 1 if ref.ndim==1 else ref.shape[1]
    if aux>2: raise ValueError('At most two reference channels')
    command=tool+[str(sr),str(ch),str(block),str(aux)]
    if preset is not None:
        command.append('preset='+str(preset))
    for k,v in (params or {}).items():
        command.append(f'{key(k)}={v}')
    data=x if ref is None else np.column_stack((x,ref))
    p=subprocess.run(command,input=data.astype('<f4').tobytes(),check=True,stdout=subprocess.PIPE)
    y=np.frombuffer(p.stdout,dtype='<f4').astype(float)
    assert len(y)==n*ch and np.isfinite(y).all()
    return y.reshape(x.shape)

def read(stem,seconds=8,offset=0,sr=48000):
    x,fs=sf.read(ROOT/'Tests'/'Audio'/(stem+'.hq.ogg'),always_2d=True)
    clip=x[int(offset*fs):int((offset+seconds)*fs)]
    return sg.resample_poly(clip.mean(1),sr,fs)[:round(seconds*sr)]

def rms(x): return np.sqrt(np.mean(np.square(x))+1e-20)
def db(x): return 20*np.log10(np.maximum(1e-12,x))
def level(x,target=.06): return x*(target/rms(x))
def snr(x,y): return db(rms(x)/rms(x-y))
def sisdr(x,y):
    aligned=x*(np.sum(x*y)/(np.sum(x*x)+1e-24))
    return db(rms(aligned)/rms(y-aligned))

def scores(x,y,sr=48000):
    return float(snr(x,y)),float(sisdr(x,y)),float(stoi(x,y,sr))
def module(name,amount=100,**kv):
    settings={'Denoise.on':0,f'{name}.on':1,f'{name}.amount':amount}
    settings.update({f'{name}.{k}':v for k,v in kv.items()})
    return settings
