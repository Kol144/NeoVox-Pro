"""Assemble and verify self-contained NeoVox Pro distributions using only the standard library."""
import argparse
import csv
from hashlib import sha256
import json
import math
from pathlib import Path, PurePosixPath
import struct
import subprocess
import wave
from zipfile import ZipFile, ZipInfo, ZIP_DEFLATED
import zlib

ROOT = Path(__file__).resolve().parents[1]
BUNDLE = "NeoVox Pro.vst3"
BINARY = BUNDLE + "/Contents/x86_64-win/NeoVox Pro.vst3"
METADATA = BUNDLE + "/Contents/Resources/moduleinfo.json"
NOTICES = BUNDLE + "/Contents/Resources/ThirdPartyNotices.txt"
SETUP = "NeoVox-Pro-Setup-x64.exe"
MANIFEST = "SHA256SUMS.txt"
MODEL_SHA = "ea48a93a6522b940d5568b565af78d4922d1ba64ff4e30194d04532d0ea76f9e"
CID = "5FA9E812CC714507BA9BCE6173B8C30D"
ROOT_DOCS = ("README.md", "PROJECT_STATE.md", "ARCHITECTURE.md", "TEST_RESULTS.md", "PERFORMANCE.md",
             "KNOWN_ISSUES.md", "TASKS.md", "CHANGELOG.md", "THIRD_PARTY_LICENSES.md",
             "MODEL_REGISTRY.md", "ROADMAP.md", "DECISIONS.md")
RESERVED = {"AUX", "PRN", "CON", "NUL", "CONIN$", "CONOUT$"}
RESERVED.update(base+i for base in ("COM","LPT") for i in "0123456789¹²³")
SOURCE_DIRS = {"Source", "Models", "Tests", "Scripts", "Packaging", "Benchmarks", ".github", "ThirdParty",
               "Resources", "Documentation"}


def require(ok, message):
    if not ok:
        raise ValueError(message)


def digest(data):
    return sha256(data).hexdigest()


def read(path):
    require(path.is_file() and not path.is_symlink(), f"Not a regular file: {path}")
    return path.read_bytes()


def safe(name):
    # Archives are meant for Windows. Avoid aliases and illegal components
    # even when the archives are produced on a case-sensitive filesystem.
    parts = PurePosixPath(name).parts
    return (bool(parts) and PurePosixPath(name).as_posix() == name
            and not name.startswith("/") and ".." not in parts
            and not any(ord(c)<32 or c in '\\:<>"|?*' for c in name)
            and all(part[-1] not in " ." and part.partition(".")[0].rstrip().upper()
                    not in RESERVED for part in parts))


def manifest(entries):
    return "".join(f"{digest(data)}  {name}\n" for name, data in sorted(entries.items())).encode()


def archive(path, entries):
    names = {name.casefold() for name in entries}
    require(len(names) == len(entries) and MANIFEST.casefold() not in names, "Duplicate entry")
    require(all(safe(name) for name in entries), "Unsafe distribution path")
    contents = {**entries, MANIFEST: manifest(entries)}
    tmp = path.with_suffix(".zip.tmp")
    with ZipFile(tmp, "w") as out:
        for name, data in sorted(contents.items()):
            item = ZipInfo(name, (2026, 1, 1, 0, 0, 0))
            item.create_system = 3
            item.external_attr = 0o100644 << 16
            out.writestr(item, data, compress_type=ZIP_DEFLATED, compresslevel=9)
    with ZipFile(tmp) as z:
        require(z.namelist() == sorted(contents), "Unexpected inventory")
        for name, data in contents.items():
            require(z.read(name) == data, "Read-back failed for " + name)
    tmp.replace(path)
    print(f"{path.name}: {len(contents)} verified entries, {path.stat().st_size} bytes", flush=True)


def check_binary(data, dll):
    require(data[:2] == b"MZ" and len(data) >= 64, "Not a PE file")
    pos = struct.unpack_from("<I", data, 60)[0]
    require(data[pos:pos+4] == b"PE\0\0", "Invalid PE header")
    machine, flags, magic = struct.unpack_from("<H16xHH", data, pos+4)
    require(machine == 0x8664 and magic == 0x20b and bool(flags & 0x2000) == dll, "Expected x64 PE32+")
    if dll:
        for export in (b"GetPluginFactory\0", b"InitDll\0", b"ExitDll\0"):
            require(export in data, f"Missing VST3 export {export!r}")


def check_preset(data):
    require(24 <= len(data) <= 8192, "Unexpected preset size")
    magic, version, size, crc, kind, count = struct.unpack_from("<4s5I", data)
    require(magic == b"NVX1" and version == 1 and kind == 1 and size == len(data)
            and count == 89 and len(data) == 24 + count*8 and crc == zlib.crc32(data[16:]),
            "Invalid preset")
    values = list(struct.iter_unpack("<If", data[24:]))
    ids = [tag for tag, _ in values]
    require(ids == sorted(set(ids)) and ids[-1] < 184 and all(math.isfinite(v) for _,v in values),
            "Invalid or duplicate preset fields")
    return ids


def source():
    if (ROOT/".git").exists():
        files = subprocess.check_output(["git", "ls-files", "-z"], cwd=ROOT).decode().split("\0")
    else:
        files = (ROOT/"SOURCE_FILES.txt").read_text(encoding="utf-8").splitlines()
    result = {}
    allowed = {*ROOT_DOCS, ".gitattributes", ".gitignore", "AGENTS.md", "CMakeLists.txt"}
    for name in files:
        if not name:
            continue
        require(safe(name), f"Invalid source path {name!r}")
        if name not in allowed and name.partition("/")[0] not in SOURCE_DIRS:
            continue
        require(not name.lower().endswith((".pem", ".key", ".pfx", ".exe", ".dll", ".pyc")), name)
        data = read(ROOT/name)
        result[name] = data.replace(b"\r\n", b"\n").replace(b"\n", b"\r\n") if name.endswith(".cmd") else data
    for name in ("Models/dfn3.f32", "Models/FastWeights.h", "ThirdParty/vst3sdk-3.8.1.tar.gz",
                 "Packaging/Setup.cpp", "Scripts/package.py", ".github/workflows/windows.yml"):
        require(name in result, "Source tree incomplete: " + name)
    result["SOURCE_FILES.txt"] = ("\n".join(sorted(result))+"\n").encode()
    return result


VERIFICATION = {"host_tests.exe":"", "reference_tests.exe":"",
                "moduleinfotool.exe":"tools", "validator.exe":"tools"}


def executable(folder, name):
    path = folder / name
    # Ninja and multi-configuration generators use different layouts.
    if not path.exists():
        path = folder / "Release" / name
    data = read(path)
    check_binary(data, False)
    return data


def plugin_files(build, src):
    exe = read(build/BINARY)
    check_binary(exe, True)
    weights = src["Models/dfn3.f32"]
    require(digest(weights) == MODEL_SHA and weights in exe, "DFN3 model is missing or has changed")
    metadata = read(build/METADATA)
    info = json.loads(metadata)
    c, = info["Classes"]
    require(c["CID"] == CID and c["Name"] == "NeoVox Pro" and c["Version"] == info["Version"]
            and c["Category"] == "Audio Module Class", "Unexpected plugin identity")
    tool = executable(build, "neovox_benchmark.exe")
    require(weights in tool, "Benchmark is missing model resources")
    notices = read(build/"Packaging/ThirdPartyNotices.txt")
    files = {BINARY:exe, METADATA:metadata, NOTICES:notices,
             "Benchmark/neovox_benchmark.exe":tool,
             "Benchmark/Run-Benchmark.cmd":src["Packaging/Run-Benchmark.cmd"],
             "Check-VST3.cmd":src["Packaging/Check-VST3.cmd"]}
    for name, folder in VERIFICATION.items():
        files["Verification/"+name] = executable(build/folder, name)
    for name in ROOT_DOCS:
        files[name] = src[name]
    for name, data in src.items():
        if name.startswith(("ThirdParty/Licenses/", "Documentation/")) or name in (
                "Tests/Audio/ATTRIBUTION.txt", "Tests/Training/ATTRIBUTION.txt"):
            files[name] = data
    presets = sorted((build/"Factory").glob("*.nvx"))
    require(len(presets) == 16, "Run CTest to export all 16 factory presets")
    for path in presets:
        data = read(path)
        check_preset(data)
        files["Factory/"+path.name] = data
    for lang in ("ES", "EN"):
        for suffix in (".pdf", ".md"):
            require("Documentation/Manual-"+lang+suffix in files, "Missing manual")
    installer = read(build/"Installer"/SETUP)
    check_binary(installer, False)
    for payload in (exe, metadata, notices):
        require(payload in installer and digest(payload).encode() in installer, "Installer out of date")
    files["Build.json"] = (json.dumps({
        "name":"NeoVox Pro", "version":info["Version"], "arch":"Windows x86-64", "format":"VST3",
        "class_id":CID, "sdk":c["SDKVersion"], "plugin_sha256":digest(exe),
        "embedded_model_sha256":MODEL_SHA, "benchmark_sha256":digest(tool),
        "installer_sha256":digest(installer), "factory_presets":len(presets),
        "verification_sha256":{name:digest(files["Verification/"+name]) for name in VERIFICATION}
    }, indent=2)+"\n").encode()
    return files, installer


def audio_files(folder, src):
    files = {"README.txt":src["Packaging/README-WAV.txt"], "metrics.csv":read(folder/"metrics.csv"),
             "Tests/Audio/ATTRIBUTION.txt":src["Tests/Audio/ATTRIBUTION.txt"]}
    for name, data in src.items():
        if name.startswith("ThirdParty/Licenses/CC-BY-"):
            files[name] = data
    rows = list(csv.DictReader(files["metrics.csv"].decode().splitlines()))
    require(len(rows) == 55, "Incomplete audio results")
    for row in rows:
        if row["suite"] not in ("factory", "modules"):
            continue
        prefix = f'WAV/{row["suite"]}/{row["case"]}/'
        require(safe(prefix[:-1]), "Invalid audio path")
        names = ["01-Clean", "02-Degraded", "03-Processed", "04-Difference"]
        if int(row["aux_channels"]):
            names.append("05-Reference")
        for key in names:
            name = prefix+key+".wav"
            path = folder/name
            with wave.open(str(path), "rb") as wav:
                require(wav.getframerate() == 48000 and wav.getsampwidth() == 3
                        and wav.getnframes() == int(row["samples"]), name)
                require(wav.getnchannels() == int(row["aux_channels" if key == "05-Reference" else "channels"]), name)
            files[name] = read(path)
    require(sum(k.endswith(".wav") for k in files) == 105, "Expected 105 WAV files")
    return files


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--build", type=Path, default=Path("build-win"))
    parser.add_argument("--out", type=Path, default=Path("dist"))
    parser.add_argument("--audio", type=Path, required=True)
    opt = parser.parse_args()
    src = source()
    files, installer = plugin_files(opt.build, src)
    opt.out.mkdir(exist_ok=True, parents=True)
    outputs = {}
    for suffix, entries in [("Windows-x64",files), ("Source",src), ("WAV",audio_files(opt.audio,src))]:
        path = opt.out/("NeoVox-Pro-"+suffix+".zip")
        archive(path, entries)
        outputs[path.name] = read(path)
    setup = opt.out/SETUP
    setup.write_bytes(installer)
    outputs[setup.name] = read(setup)
    require(installer == outputs[setup.name], "Installer copy changed")
    (opt.out/MANIFEST).write_bytes(manifest(outputs))
    print((opt.out/MANIFEST).read_text())


if __name__ == "__main__":
    main()
