"""Negative and positive checks for the release archive verifier. Standard library only."""
import io
from pathlib import Path
import struct
import sys
import tempfile
import unittest
import wave
from zipfile import ZipFile, ZipInfo
import zlib

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "Scripts"))
import audit_release as checks
import package as pack


def preset(records):
    body = struct.pack("<II", 1, len(records))
    body += b"".join(struct.pack("<If", k, v) for k,v in records)
    return struct.pack("<4sIII", b"NVX1", 1, len(body)+16, zlib.crc32(body)) + body


class ArchiveTests(unittest.TestCase):
    def test_windows_paths(self):
        for name in ("", ".", "../file", "dir/../data", "a//b", "C:/file", "/vst",
                     "a\\b", "data.\n", "aux.dat", "dir/coM².ogg", "LPT2 .wav", "icon.",
                     "icon ", "a/b:c", "a/.", "conin$", "COM1", "folder/prn.h"):
            self.assertFalse(pack.safe(name), name)
        for name in ("NeoVox Pro.vst3/Contents/x86_64-win/NeoVox Pro.vst3",
                     ".github/workflows/windows.yml", "Tests/Audio/voz ñ.wav"):
            self.assertTrue(pack.safe(name), name)

    def test_manifest(self):
        data = {"images/a.png":b"data", "manual.txt":b"v1"}
        with tempfile.TemporaryDirectory() as work:
            folder = Path(work)
            first, second = folder/"first.zip", folder/"second.zip"
            pack.archive(first, data)
            pack.archive(second, dict(reversed(list(data.items()))))
            self.assertEqual(first.read_bytes(), second.read_bytes())
            self.assertEqual(checks.inspect(first), data)
            with self.assertRaises(ValueError):
                pack.archive(first, {"NAME":b"a","name":b"b"})
            with ZipFile(second, "w") as z:
                for name, value in {**data, "manual.txt":b"v2", pack.MANIFEST:pack.manifest(data)}.items():
                    zi = ZipInfo(name)
                    zi.external_attr = 0o100644 << 16
                    z.writestr(zi, value)
            with self.assertRaisesRegex(ValueError, "checksums"):
                checks.inspect(second)

    def test_preset_integrity(self):
        normal = [(i, 0.) for i in range(89)]
        good = preset(normal)
        self.assertEqual(pack.check_preset(good), list(range(89)))
        for data in (b"", good[:-1], good+b"x", good[:-1]+b"\x07",
                     preset(normal[:-1]+[(0, 0.)]), preset(normal[:-1]+[(999, 0.)]),
                     preset(normal[:-1]+[(88, float("nan"))]), preset(normal[:-1]+[(88, float("inf"))])):
            with self.assertRaises(ValueError):
                pack.check_preset(data)

    def test_pcm(self):
        frames = [-8388608,-1538,-1,0,1,345,8388607]
        buf = io.BytesIO()
        with wave.open(buf, "wb") as w:
            w.setparams((1,3,48000,len(frames),"NONE",""))
            w.writeframes(b"".join(x.to_bytes(3, "little", signed=True) for x in frames))
        data = buf.getvalue()
        self.assertEqual(list(checks.samples(checks.wav_pcm(data, len(frames), 1, "test"))), frames)
        for content,n,ch in ((data[:-1],len(frames),1), (data,len(frames)+1,1), (data,len(frames),2)):
            with self.assertRaises(ValueError):
                checks.wav_pcm(content, n, ch, "test")


if __name__ == "__main__":
    unittest.main()
