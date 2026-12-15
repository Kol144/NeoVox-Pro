"""Verify the three archives and their relationship to the standalone installer, without running them."""
import argparse
import csv
from io import BytesIO
import json
import math
from collections import Counter
from pathlib import Path
import stat
import wave
from zipfile import ZipFile

from package import (BINARY, CID, MANIFEST, METADATA, MODEL_SHA, NOTICES, SETUP, VERIFICATION,
                     check_binary, check_preset, digest, manifest, read, require, safe)


def inspect(path):
    with ZipFile(path) as z:
        info = z.infolist()
        require(len(info) < 2000 and sum(i.file_size for i in info) < 256*1024*1024, "Unexpected archive size")
        require(all(safe(i.filename) and stat.S_ISREG(i.external_attr >> 16) for i in info), "Invalid entry")
        require(len({i.filename.casefold() for i in info}) == len(info), "Path collision")
        entries = {entry.filename:z.read(entry) for entry in info}
        checksum = entries.pop(MANIFEST)
        require(manifest(entries) == checksum, "Contents do not match checksums: "+path.name)
        return entries


def wav_pcm(data, frames, channels, name):
    with wave.open(BytesIO(data), "rb") as sound:
        require(sound.getframerate() == 48000 and sound.getsampwidth() == 3 and
                0 < frames == sound.getnframes() and 1 <= channels == sound.getnchannels() <= 2,
                "Invalid audio format or length: "+name)
        pcm = sound.readframes(frames)
        require(len(pcm) == frames*channels*3, "Incomplete audio: "+name)
        return pcm


def samples(pcm):
    for i in range(0, len(pcm), 3):
        yield int.from_bytes(pcm[i:i+3], "little", signed=True)


def check_audio(audio, rows):
    require(Counter(r["suite"] for r in rows) == {"factory":16, "modules":9, "noise":18, "orders":12},
            "Unexpected suite sizes")
    require(len({(r["suite"],r["case"]) for r in rows}) == len(rows), "Repeated audio case")
    expected = set()
    for r in rows:
        for column in ("sisdr_in","sisdr_out","delta_sisdr","peak_out"):
            require(math.isfinite(float(r[column])), "Non-finite measurement in "+r["case"])
        require(abs(float(r["sisdr_out"])-float(r["sisdr_in"])-float(r["delta_sisdr"])) < 2e-6,
                "Inconsistent SI-SDR in "+r["case"])
        if r["suite"] not in ("factory","modules"):
            continue
        tracks = ["01-Clean","02-Degraded","03-Processed","04-Difference"]
        if int(r["aux_channels"]):
            tracks.append("05-Reference")
        group = []
        for i, track in enumerate(tracks):
            name = f'WAV/{r["suite"]}/{r["case"]}/{track}.wav'
            expected.add(name)
            n = int(r["aux_channels" if i == 4 else "channels"])
            group.append(wav_pcm(audio[name], int(r["samples"]), n, name))
        require(group[1] != group[2], "No processing in "+r["case"])
        # PCM rounding may change the residual by one 24-bit unit.
        require(all(abs(x-y-d) <= 1 for x,y,d in zip(*(samples(p) for p in group[1:4]))),
                "Misaligned difference in "+r["case"])
    require({k for k in audio if k.endswith(".wav")} == expected and len(expected) == 105,
            "Unexpected set of WAV files")
    return len(expected)


def audit(folder):
    plugin, code, wav = ["NeoVox-Pro-"+suffix+".zip" for suffix in ("Windows-x64","Source","WAV")]
    names = (plugin, code, wav, SETUP)
    checksum = manifest({name:read(folder/name) for name in names})
    require(checksum == read(folder/MANIFEST), "Outer checksum mismatch")
    runtime, src, audio = (inspect(folder/name) for name in names[:3])
    setup = read(folder/SETUP)
    check_binary(setup, False)
    check_binary(runtime[BINARY], True)
    check_binary(runtime["Benchmark/neovox_benchmark.exe"], False)
    inventory = json.loads(runtime["Build.json"])
    require(inventory["plugin_sha256"] == digest(runtime[BINARY]), "Plugin checksum mismatch")
    require(inventory["installer_sha256"] == digest(setup), "Installer checksum mismatch")
    require(inventory["benchmark_sha256"] == digest(runtime["Benchmark/neovox_benchmark.exe"]), "Benchmark mismatch")
    require(runtime["Check-VST3.cmd"] == src["Packaging/Check-VST3.cmd"], "Wrong diagnostic script")
    require(set(inventory["verification_sha256"]) == set(VERIFICATION), "Incomplete diagnostic inventory")
    for name in VERIFICATION:
        tool = runtime["Verification/"+name]
        check_binary(tool, False)
        require(digest(tool) == inventory["verification_sha256"][name], "Tool mismatch: "+name)
    for item in (BINARY, METADATA, NOTICES):
        data = runtime[item]
        require(data in setup and digest(data).encode() in setup, "Different installer content: "+item)
    product = json.loads(runtime[METADATA])
    require(product["Classes"][0]["CID"] == CID and product["Version"] == inventory["version"], "Module identity")
    model = src["Models/dfn3.f32"]
    require(digest(model) == MODEL_SHA == inventory["embedded_model_sha256"] and model in runtime[BINARY],
            "Unexpected or absent embedded model")
    require(set(src["SOURCE_FILES.txt"].decode().splitlines()) == set(src)-{"SOURCE_FILES.txt"}, "Source inventory")
    for name in ("Tests/Audio/ATTRIBUTION.txt","ThirdParty/Licenses/CC-BY-3.0.txt","ThirdParty/Licenses/CC-BY-4.0.txt"):
        require(audio[name] == runtime[name] == src[name], "Missing audio attribution")
    for name in ("ThirdParty/Licenses/Steinberg-MIT.txt","ThirdParty/Licenses/DeepFilterNet-MIT.txt",
                 "Documentation/Manual-ES.md","Documentation/Manual-EN.md","Documentation/FinalReport.md",
                 "TEST_RESULTS.md","TASKS.md","PERFORMANCE.md"):
        require(runtime[name] == src[name] and len(src[name]) > 300, "Unexpected document: "+name)
    presets = [k for k in runtime if k.endswith(".nvx")]
    layouts = {tuple(check_preset(runtime[item])) for item in presets}
    require(len(layouts) == 1, 'Inconsistent factory parameters')
    rows = list(csv.DictReader(audio["metrics.csv"].decode().splitlines()))
    require(len(rows) == 55 and len(presets) == 16, "Coverage mismatch")
    require({Path(p).stem for p in presets} == {r["preset"] for r in rows if r["suite"]=="factory"},
            "Missing factory evaluation")
    for lang in ("ES","EN"):
        name = "Documentation/Manual-"+lang+".pdf"
        require(runtime[name] == src[name] and runtime[name].startswith(b"%PDF-")
                and runtime[name].rstrip().endswith(b"%%EOF"), "Invalid PDF: "+name)
    waves = check_audio(audio,rows)
    print(f"NeoVox Pro {inventory['version']}. Matched SHA-256 files, PE32+ x64 module, installer payloads, "
          f"{len(presets)} presets, {waves} WAV, {len(rows)} metric rows, notices and {len(src)-1} source files.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("folder", type=Path, nargs="?", default=Path("dist"))
    audit(parser.parse_args().folder)
