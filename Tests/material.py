"""Deterministic, attributed test material. No input is recorded by the plugin."""
from dataclasses import dataclass
from math import factorial
from typing import Optional

import numpy as np
from scipy import signal

from audio_utils import MODULES, level, module, read, rms
from scenes import SR, accompaniment, reverb
from repairs import breathed, clicks, hum, instrument, wind
from recordings import measured_room, solo


@dataclass
class Case:
    name: str
    source: str
    defect: str
    clean: np.ndarray
    mix: np.ndarray
    params: Optional[dict] = None
    preset: Optional[str] = None
    reference: Optional[np.ndarray] = None

    @property
    def speech(self):
        return self.source.startswith('speech') and self.clean.ndim == 1


def noise(kind, n, seed=1907):
    """These are noise surrogates, not field recordings."""
    rng = np.random.default_rng(seed)
    t = np.arange(n) / SR
    white = rng.normal(size=n)
    if kind == 'white':
        return level(white)
    if kind == 'pink':
        f = np.fft.rfftfreq(n, 1 / SR)
        return level(np.fft.irfft(np.fft.rfft(white) / np.sqrt(np.maximum(28, f)), n))
    if kind == 'variable':
        shape = .15 + .85 * np.sin(.63 + t * 1.7)**2
        y = signal.lfilter([1], [1, -.62], white)
        return level(shape * y + .14 * rng.normal(size=n) * np.sin(2*np.pi*t*3.1))
    if kind == 'fan':
        speed = 83 + 3*np.sin(2*np.pi*t*.35)
        phase = np.cumsum(speed) * (2*np.pi/SR)
        motor = np.sin(phase) + .38 * np.sin(phase * 2) + .16*np.sin(phase * 7)
        air = signal.sosfilt(signal.butter(2, 2150, fs=SR, output='sos'), white)
        return level(level(motor, .032) + level(air, .06) + .009*white)
    if kind == 'ac':
        blower = signal.sosfilt(signal.butter(2, [38, 740], fs=SR, btype='bandpass', output='sos'), white)
        return level(.14*white + blower + .09*np.sin(2*np.pi*119.5*t))
    if kind == 'traffic':
        sweep = 100 + 120*(1-np.tanh((t-1.6)*2.1))
        phase = np.cumsum(sweep) * (2*np.pi/SR)
        rolling = signal.lfilter([1], [1, -.952], white)
        return level(rolling*(.2+.65*np.exp(-2*(t-1.6)**2)) +
                     (np.sin(phase)+.63*np.sin(2*phase))*np.exp(-1.3*(t-1.55)**2) + .19*white)
    raise ValueError(kind)


def source(name, seconds=5):
    if name == 'solo':
        return solo(seconds, 9)
    return level(read({'speech-A':'198-209-0000','speech-B':'3436-172162-0000'}[name], seconds))


def spill(x, kind):
    ref = instrument(kind,len(x))
    # A short causal propagation path, with no wraparound.
    path = signal.lfilter([.9,.15,-.13], [1], ref)
    return x + np.pad(path[:-30], (30,0)), ref


def defects(x):
    y = reverb(x, rt60=.47, early=.17, tail=.43)
    y += .40*noise('variable', len(x)) + hum(len(x), 60) + .34*wind(len(x))
    return clicks(np.clip(y, -.26, .26))


def factory_cases():
    # Construction labels describe the mixture, not the genre of the singer.
    a,b,v = (source(n) for n in ('speech-A','speech-B','solo'))
    n = len(a)
    fan, pink = noise('fan',n), noise('pink',n)
    yield Case('clean','speech-A','fan',a,a+.47*fan,preset='Clean Vocals')
    studio = reverb(v,rt60=.34,early=.08,tail=.25)
    yield Case('studio','solo','short room, hiss and clicks',v,clicks(studio+.12*pink),preset='Studio Vocals')
    rock,guitar = spill(v,'guitar')
    yield Case('rock','solo','guitar spill and mains',v,rock+hum(n,50),preset='Rock Vocals',reference=guitar)
    metal,drums = spill(v,'drums')
    yield Case('metal','solo','drum spill and clicks',v,clicks(metal),preset='Metal Vocals',reference=drums)
    yield Case('podcast','speech-B','room, fan and clicks',b,clicks(reverb(b,tail=.4)+.48*fan),
               preset='Podcast Clean')
    yield Case('stream','speech-A','60 Hz and coloured noise',a,a+hum(n,60)+pink*.59,preset='Streaming Voice')
    yield Case('gaming','speech-B','fan, gusts and clicks',b,clicks(b+.65*fan+.35*wind(n)),preset='Gaming Microphone')
    yield Case('noisy','speech-A','room, variable noise',a,reverb(a,tail=.47)+noise('variable',n),preset='Noisy Room')
    yield Case('bedroom','speech-B','synthetic RT60 0.74 s',b,reverb(b,rt60=.74),preset='Bedroom DeReverb')
    live,bass = spill(v,'bass')
    yield Case('stage','solo','bass spill and wind',v,live+.51*wind(n),preset='Live Vocals',reference=bass)
    backing = np.column_stack((instrument('drums',n),instrument('guitar',n)))
    leak = signal.lfilter([.8,.14,-.095],[1],backing,axis=0)
    mic = np.column_stack((v,v))
    yield Case('bleed','solo','two references, stereo microphone',mic,mic + leak@np.array([[.66,.35],[.27,.83]]),
               preset='Instrument Bleed Removal',reference=backing)
    yield Case('wind','speech-A','turbulence',a,a+wind(n),preset='Wind Reduction')
    yield Case('hum','speech-B','50 Hz with harmonics',b,b+hum(n,50),preset='Electrical Hum Removal')
    signal_clean = v * .90/np.max(abs(v))
    yield Case('clip','solo','digital hard clip at 0.61',signal_clean,np.clip(signal_clean,-.61,.61),
               preset='Clipped Audio Repair')
    yield Case('natural','speech-A','low fan',a,a+.17*fan,preset='Natural Voice')
    yield Case('maximum','speech-B','room, gust, 60 Hz, noise, clips and clicks',b,defects(b),
               preset='Maximum Restoration')


def module_cases():
    a,b,v = (source(n) for n in ('speech-A','speech-B','solo'))
    n = len(a)
    yield Case('Denoise','speech-A','variable noise',a,a+noise('variable',n),module('Denoise',90))
    near,room = measured_room(b)
    yield Case('DeReverb','speech-B','VOiCES room 1, 8 kHz',near,room,module('DeReverb',85,release=380))
    yield Case('Isolation','solo','jazz accompaniment',v,v+accompaniment('jazz',5),module('Isolation',87))
    yield Case('DeWind','solo','turbulence',v,v+wind(n),module('DeWind',92))
    yield Case('DeHum','speech-A','60 Hz with harmonics',a,a+hum(n,60),module('DeHum'))
    yield Case('DeClick','speech-B','digital impulses',b,clicks(b),module('DeClick'))
    target,with_breath = breathed(v)
    yield Case('DeBreath','solo','simulated breath during gap',target,with_breath,module('DeBreath',80))
    guitar_mix,guitar = spill(a,'guitar')
    yield Case('DeBleed','speech-A','guitar spill',a,guitar_mix,module('DeBleed'),reference=guitar)
    original=b*.88/np.max(abs(b))
    yield Case('DeClip','speech-B','digital hard clip at 0.62',original,original.clip(-.62,.62),module('DeClip'))


def environments():
    for name in ('speech-A','speech-B','solo'):
        clean=source(name)
        for label in ('white','pink','variable','fan','ac','traffic'):
            x=clean+noise(label,len(clean))
            yield Case(name+'-'+label,name,label+' surrogate at 0 dB',clean,x,module('Denoise',94,preserve=25))


def permutation(names):
    remaining=MODULES.copy()
    result=0
    for name in names:
        result+=remaining.index(name)*factorial(len(remaining)-1)
        remaining.remove(name)
    return result


def orders():
    choices={'recommended':MODULES, 'reverse':MODULES[::-1],
             'neural-first':[MODULES[4]]+MODULES[:4]+MODULES[5:],
             'room-first':MODULES[:4]+[MODULES[5],MODULES[4]]+MODULES[6:]}
    for name in ('speech-A','speech-B','solo'):
        x=source(name)
        y=defects(x)
        for label,order in choices.items():
            yield Case(name+'-'+label,name,'multiple defects',x,y,{'order':permutation(order)},'Maximum Restoration')
