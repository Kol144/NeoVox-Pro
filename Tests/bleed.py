"""Instrument and microphone spill with and without a separate reference."""
import csv
import sys
import numpy as np
from scipy import signal
from audio_utils import level, module, render, sisdr, snr
from material import SR, source
from repairs import instrument


def check(program, enforce=True, profile=1):
    out = csv.writer(sys.stdout,lineterminator="\n")
    out.writerow(("voice","source","clean_snr","input_si_sdr","blind_change","reference_change"))
    cfg = dict(module("DeBleed",100),profile=profile)
    for name in ("speech-A","speech-B","solo"):
        x = source(name,4)
        clean = render(program,x,block=193,params=cfg)
        intact = snr(x,clean)
        for kind in ("drums","guitar","bass","jazz","other-mic"):
            if kind=="other-mic":
                ref=level(source("speech-B" if name=="speech-A" else "speech-A",4),.048)
            else:
                ref=instrument(kind,len(x))
            # Independent path of the instrument in the main microphone.
            leak=signal.lfilter([.9,.15,-.13],[1],ref)
            z=x+np.pad(leak[:-30],(30,0))
            blind=render(program,z,block=0,params=cfg)
            linked=render(program,z,block=67,ref=ref,params=cfg)
            before=sisdr(x,z)
            no_ref,with_ref=sisdr(x,blind)-before,sisdr(x,linked)-before
            out.writerow([name,kind]+[f"{v:.6f}" for v in (intact,before,no_ref,with_ref)])
            sys.stdout.flush()
            if enforce:
                assert intact>20, (name,intact)
                assert with_ref>6, (name,kind,with_ref)
                if kind!="other-mic":
                    assert no_ref>1.5, (name,kind,no_ref)


if __name__ == "__main__":
    check(sys.argv[1])
