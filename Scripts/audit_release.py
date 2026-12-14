"""Verify the three archives and their relationship to the standalone installer, without running them."""
import argparse
import csv
from io import BytesIO
import json
from pathlib import Path
import stat
import wave
from zipfile import ZipFile

from package import (BINARY, CID, MANIFEST, METADATA, MODEL_SHA, NOTICES, SETUP,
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
    for item in presets:
        check_preset(runtime[item])
    rows = list(csv.DictReader(audio["metrics.csv"].decode().splitlines()))
    require(len(rows) == 55 and len(presets) == 16, "Coverage mismatch")
    require({Path(p).stem for p in presets} == {r["preset"] for r in rows if r["suite"]=="factory"},
            "Missing factory evaluation")
    waves = [k for k in audio if k.endswith(".wav")]
    require(len(waves) == 105, "Unexpected number of WAV files")
    for name in waves:
        with wave.open(BytesIO(audio[name])) as sound:
            count = sound.getnframes()
            require(sound.getframerate() == 48000 and sound.getsampwidth() == 3 and
                    sound.getnchannels() in (1,2) and count > 0 and
                    len(sound.readframes(count)) == count*sound.getnchannels()*3, "Incomplete audio: "+name)
    print(f"NeoVox Pro {inventory['version']}. Matched SHA-256 files, PE32+ x64 module, installer payloads, "
          f"{len(presets)} presets, {len(waves)} WAV, {len(rows)} metric rows, notices and {len(src)-1} source files.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("folder", type=Path, nargs="?", default=Path("dist"))
    audit(parser.parse_args().folder)
