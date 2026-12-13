"""Development only. Compare clean-reference masks, never load Python in a DAW.
Usage: python Benchmarks/compare_models.py /path/to/bench-inputs
Layout and source revisions in MODEL_REGISTRY.md.
"""
import ctypes
from pathlib import Path
import sys
import time

import numpy as np
import onnxruntime as rt
from pystoi import stoi
import scipy.signal as sg
import soundfile as sf

ROOT = Path(__file__).resolve().parents[1]
def widths():
    c = 24.7 * 9.265
    edges = [0]
    for i in range(1, 33):
        edges.append(max(edges[-1] + 2, round(c * np.expm1(i / 32 * np.log1p(24000 / c)) / 50)))
    edges[-1] = 481
    return np.diff(edges)

def session(path):
    options = rt.SessionOptions()
    options.inter_op_num_threads = options.intra_op_num_threads = 1
    return rt.InferenceSession(str(path), options, providers=['CPUExecutionProvider'])

def extract_features(spec):
    bins = widths()
    p = abs(spec)**2
    er = 10 * np.log10(np.add.reduceat(p, np.cumsum(bins) - bins, axis=1) / bins + 1e-10)
    norm = np.linspace(-60, -90, 32)
    unit = np.linspace(.001, .0001, 96)
    narrow = spec[:, :96].copy()
    for i in range(len(spec)):
        norm = .99 * norm + .01 * er[i]
        er[i] = (er[i] - norm) / 40
        unit = .99 * unit + .01 * abs(narrow[i])
        narrow[i] /= np.sqrt(unit + 1e-20)
    return er[None, None].astype('f'), np.stack((narrow.real, narrow.imag))[None].astype('f')

def frames(x, n):
    h = n // 2
    return np.lib.stride_tricks.sliding_window_view(np.pad(x, (h, n)), n)[::h]

def overlap(x, window, size):
    h = len(window) // 2
    y = np.fft.irfft(x) * window
    return (y[:-1, h:] + y[1:, :h]).flatten()[:size]

def deepfilter(home, full):
    enc, erb, df = [session(home / 'dmodel/tmp/export' / (k + '.onnx'))
                    for k in ('enc', 'erb_dec', 'df_dec')]
    def run(x):
        w = np.sin(np.pi / 2 * np.sin(np.pi * (np.arange(960) + .5) / 960)**2)
        spec = np.fft.rfft(frames(x, 960) * w) / 960
        f1, f2 = extract_features(spec)
        e0, e1, e2, e3, emb, c0, _ = enc.run(None, dict(feat_erb=f1, feat_spec=f2))
        m = erb.run(None, dict(emb=emb, e0=e0, e1=e1, e2=e2, e3=e3))[0][0, 0]
        processed = spec.copy()
        processed[:-2] *= np.repeat(m[2:], widths(), axis=1)
        if full:
            c = df.run(None, dict(emb=emb, c0=c0))[0][0]
            filt = c[..., ::2] + 1j * c[..., 1::2]
            past = np.pad(spec[:, :96], ((4, 0), (0, 0)))
            delayed = np.lib.stride_tricks.sliding_window_view(past, 5, axis=0)
            processed[:-2, :96] = (delayed[2:] * filt[2:]).sum(-1)
        return overlap(processed * 960, w, len(x))
    return run

def gtcrn(home):
    model = session(home / 'gt/stream/onnx_models/gtcrn_simple.onnx')
    def run(x):
        w = np.sin(np.arange(512) * np.pi / 512)
        data = np.fft.rfft(frames(sg.resample_poly(x, 1, 3), 512) * w)
        caches = [np.zeros(t.shape, 'f') for t in model.get_inputs()[1:]]
        for k, s in enumerate(data):
            frame = np.stack((s.real, s.imag), axis=1).astype('f').reshape(1, 257, 1, 2)
            result, *caches = model.run(None, dict(mix=frame, conv_cache=caches[0],
                                                    tra_cache=caches[1], inter_cache=caches[2]))
            data[k] = result.copy().view('complex64').reshape(-1)
        return sg.resample_poly(overlap(data, w, (len(x)+2)//3), 3, 1)[:len(x)]
    return run

def rnnoise(home):
    lib = ctypes.CDLL(str(home / 'rn.so'))
    lib.rnnoise_create.restype = ctypes.c_void_p
    def run(x):
        state = ctypes.c_void_p(lib.rnnoise_create(None))
        samples = np.pad(x, (0, 960 - len(x)%480)).astype('f').reshape(-1, 480) * 32768
        y = np.zeros_like(samples)
        for a,b in zip(samples, y):
            lib.rnnoise_process_frame(state, ctypes.c_void_p(b.ctypes.data), ctypes.c_void_p(a.ctypes.data))
        lib.rnnoise_destroy(state)
        return y.flatten()[480:480+len(x)] / 32768
    return run

def metrics(x, y):
    target = np.dot(x,y) / np.dot(x,x) * x
    return (10 * np.log10(np.sum(target*target)/np.sum((target-y)**2)), stoi(x, y, 48000))

if __name__ == '__main__':
    home = Path(sys.argv[1]).absolute()
    models = dict(input=lambda x:x, RNNoise01=rnnoise(home), GTCRN=gtcrn(home),
                  DFN3_ERB=deepfilter(home,False), DFN3=deepfilter(home,True))
    print('recording,model,si_sdr_db,stoi,wall_rtf')
    for stem, offset in [('198-209-0000',0),('3436-172162-0000',0),('Karissa_Hobbs_-_Lets_Go_Fishin',38)]:
        clean, rate = sf.read(ROOT / 'Tests/Audio' / (stem + '.hq.ogg'), always_2d=True)
        clean = sg.resample_poly(clean[offset*rate:(offset+8)*rate].mean(axis=1), 48000, rate)
        clean *= .06 / np.std(clean)
        rng = np.random.default_rng(907)
        noise = sg.lfilter([1], [1,-.82], rng.standard_normal(clean.shape))
        x = clean + noise * (.06/np.std(noise))
        for name, run in models.items():
            t = time.perf_counter()
            y = run(x)
            elapsed = time.perf_counter() - t
            s, i = metrics(clean,y)
            print(f'{stem},{name},{s:.3f},{i:.4f},{elapsed*48000/len(x):.4f}', flush=True)
