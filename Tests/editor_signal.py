"""Make the deterministic eight-second input for the native editor test host."""
from pathlib import Path
import sys
import numpy as np
from scipy import signal
from audio_utils import level, read


def material():
    voice = level(read("198-209-0000"))
    t = np.arange(len(voice)) / 48000
    # The test expects the advisor to suggest DeHum before a user clicks Apply.
    hum = .057 * np.sin(2*np.pi*60*t) + .018 * np.sin(2*np.pi*120*t)
    noise = signal.lfilter([1], [1, -.82], np.random.default_rng(907).standard_normal(len(t)))
    result = voice + hum + level(noise, .028)
    if len(result) != 8 * 48000 or np.max(np.abs(result)) >= 1:
        raise ValueError("Unexpected editor test signal")
    return result.astype("<f4")


if __name__ == "__main__":
    Path(sys.argv[1]).write_bytes(material().tobytes())
