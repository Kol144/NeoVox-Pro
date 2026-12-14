"""Evaluate a built binary and optionally emit aligned, common-gain WAV sets."""
import argparse
import csv
import json
from pathlib import Path

import numpy as np
from pystoi import stoi
import soundfile as sf

from audio_utils import render, rms, snr, sisdr
from material import SR, factory_cases, module_cases, environments, orders

SUITES = {'factory':factory_cases, 'modules':module_cases, 'noise':environments, 'orders':orders}


def write_set(folder, case, processed):
    tracks = {'01-Clean':case.clean, '02-Degraded':case.mix, '03-Processed':processed,
              '04-Difference':case.mix-processed}
    if case.reference is not None:
        tracks['05-Reference'] = case.reference
    peak = max(np.max(abs(a)) for a in tracks.values())
    scale = min(1., .98 / peak)
    folder.mkdir(parents=True, exist_ok=True)
    decoded = {}
    for key, data in tracks.items():
        path = folder / (key+'.wav')
        sf.write(path, data*scale, SR, subtype='PCM_24')
        audio, rate = sf.read(path)
        if rate != SR or audio.shape != data.shape or np.max(abs(audio-data*scale)) > 1.21e-7:
            raise RuntimeError(f'PCM integrity error in {path}')
        decoded[key] = audio
    residual = decoded['02-Degraded']-decoded['03-Processed']-decoded['04-Difference']
    if np.max(abs(residual)) > 2**-23:
        raise RuntimeError(f'WAV difference is not aligned in {folder}')
    return scale


def evaluate(case, suite, program, factory, dest, wav):
    path = factory/(case.preset+'.nvx') if case.preset else None
    if path and not path.is_file():
        raise FileNotFoundError(path)
    y = render(program, case.mix, block=0, ref=case.reference, params=case.params, preset=path)
    if rms(y-case.mix) < 1.e-7 or rms(y) < 1.e-6:
        raise RuntimeError('No useful output from '+case.name)
    before, after = sisdr(case.clean, case.mix), sisdr(case.clean, y)
    row = dict(suite=suite, case=case.name, preset=case.preset or '', source=case.source,
               defect=case.defect, channels=1 if y.ndim==1 else y.shape[1], samples=len(y),
               aux_channels=0 if case.reference is None else 1 if case.reference.ndim==1 else case.reference.shape[1],
               snr_in=snr(case.clean, case.mix), snr_out=snr(case.clean, y),
               sisdr_in=before,sisdr_out=after,delta_sisdr=after-before, peak_out=np.max(abs(y)),
               stoi_in='',stoi_out='',clean_snr='',common_wav_gain='',
               parameters=json.dumps(case.params or {},sort_keys=True))
    if case.speech:
        row['stoi_in'] = stoi(case.clean, case.mix, SR)
        row['stoi_out'] = stoi(case.clean, y, SR)
    if suite in ('factory','modules'):
        # Keep the reference connected to quantify undesired cancellation
        # of an unrelated clear vocal in the presence of the same sidechain.
        intact = render(program, case.clean, block=0, ref=case.reference, params=case.params, preset=path)
        row['clean_snr'] = snr(case.clean, intact)
        if wav:
            row['common_wav_gain'] = write_set(dest/'WAV'/suite/case.name, case, y)
    print(f'{suite:8s} {case.name:28s} {before:7.2f} -> {after:7.2f} dB SI-SDR', flush=True)
    return {k:f'{v:.7f}' if isinstance(v,(float,np.floating)) else v for k,v in row.items()}


def validate(rows):
    # Regression floors for these fixed clips. They are not estimated bounds
    # for new speakers, genres or acoustic environments.
    minimum={'factory': .5, 'modules': .2, 'noise': 4., 'orders': 1.}
    for r in rows:
        key=r['suite']+'/'+r['case']
        if not float(r['delta_sisdr']) > minimum[r['suite']]:
            raise RuntimeError(f'SI-SDR regression in {key}')
        if r['stoi_in'] and not float(r['stoi_out']) >= float(r['stoi_in'])-.005:
            raise RuntimeError(f'Speech intelligibility regression in {key}')
        if r['clean_snr'] and not float(r['clean_snr']) > 12:
            raise RuntimeError(f'Excessive error on clean input in {key}')
        if r['case'] in ('clip','DeClip') and not float(r['peak_out']) < 1:
            raise RuntimeError(f'Clipping after repair in {key}')
    print(f'{len(rows)} comparison cases passed the registered thresholds.')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--factory',type=Path,required=True)
    parser.add_argument('--out',type=Path,required=True)
    parser.add_argument('--wav',action='store_true')
    parser.add_argument('--suite',choices=['all',*SUITES],default='all')
    parser.add_argument('--program',nargs='+',required=True,
                        help='[Wine] neovox_vst_render <module>, or neovox_render')
    args = parser.parse_args()
    args.out.mkdir(parents=True,exist_ok=True)
    rows = []
    for label, generator in SUITES.items():
        if args.suite not in ('all',label):
            continue
        for case in generator():
            rows.append(evaluate(case,label,args.program,args.factory,args.out,args.wav))
    with (args.out/'metrics.csv').open('w',newline='',encoding='utf-8') as f:
        writer=csv.DictWriter(f, fieldnames=rows[0].keys(), lineterminator='\n')
        writer.writeheader()
        writer.writerows(rows)
    if args.suite in ('factory','all'):
        expected={p.stem for p in args.factory.glob('*.nvx')}
        checked={row['preset'] for row in rows if row['suite']=='factory'}
        if expected != checked or len(checked)!=16:
            raise RuntimeError('Factory coverage mismatch')
    validate(rows)


if __name__ == '__main__':
    main()
