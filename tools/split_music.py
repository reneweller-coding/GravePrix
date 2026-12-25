"""Splits the race music into two layers that the game mixes as the race goes (docs/DESIGN.md "Music that follows"):
assets/music/<piece>.ogg everything but the drums, assets/music/<piece>.drums.ogg the drums. Together they are the piece
as it was. The full mixes are kept in work/music_full (copied there from assets/music the first time).

    G:\\Tools\\PythonSkripts\\AudioGenerator\\venv\\Scripts\\python.exe tools\\split_music.py [PART/PARTS] [--force]

Demucs (htdemucs), its weights from the Hugging Face cache, on the processor below normal priority: about 20 seconds a
piece. PART/PARTS (0/3, 1/3, 2/3) shares the pieces between runs side by side. Needs ffmpeg with libvorbis on the PATH.
"""
import glob
import os
import shutil
import subprocess
import sys
import tempfile
import time

os.environ["HF_HUB_OFFLINE"] = "1"
import numpy as np
import soundfile as sf
import torch

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
FULL = os.path.join(ROOT, "work", "music_full")
OUT = os.path.join(ROOT, "assets", "music")
VENUES = ("cemetery", "desert", "docks", "downtown", "estate", "fairground", "junkyard", "pass", "proving", "refinery", "swamp", "metro", "lake", "airport")


def encode(x, fs, path):
    with tempfile.TemporaryDirectory() as d:
        wav = os.path.join(d, "x.wav")
        sf.write(wav, x, fs, subtype="FLOAT")
        subprocess.run(["ffmpeg", "-v", "error", "-y", "-i", wav, "-map_metadata", "-1", "-c:a", "libvorbis", "-q:a", "6", path], check=True)


def main():
    part, parts = 0, 1
    for a in sys.argv[1:]:
        if "/" in a:
            part, parts = (int(q) for q in a.split("/"))
    force = "--force" in sys.argv
    if os.name == "nt":
        import ctypes
        k = ctypes.WinDLL("kernel32")
        k.GetCurrentProcess.restype = ctypes.c_void_p
        k.SetPriorityClass.argtypes = (ctypes.c_void_p, ctypes.c_uint)
        k.SetPriorityClass(k.GetCurrentProcess(), 0x4000)   # below normal
    torch.set_num_threads(4)
    os.makedirs(FULL, exist_ok=True)
    pieces = sorted(p for p in glob.glob(os.path.join(OUT, "*.ogg")) if os.path.basename(p).split(".")[0].split("_")[0] in VENUES and ".drums." not in p)
    from demucs.apply import apply_model
    from demucs.pretrained import get_model
    model = get_model("htdemucs")
    model.eval()
    drums_at = model.sources.index("drums")
    for p in pieces[part::parts]:
        name = os.path.basename(p)[:-4]
        drums = os.path.join(OUT, name + ".drums.ogg")
        if os.path.exists(drums) and not force:
            continue
        full = os.path.join(FULL, name + ".ogg")
        if not os.path.exists(full):
            shutil.copy2(p, full)
        t0 = time.time()
        x, fs = sf.read(full, dtype="float32", always_2d=True)
        y = torch.from_numpy(x.T.copy())
        import torchaudio.functional as F
        z = F.resample(y, fs, model.samplerate)
        mean, std = z.mean(), z.std()
        with torch.no_grad():
            s = apply_model(model, ((z - mean) / std)[None], device="cpu", split=True, overlap=0.25, num_workers=0)[0][drums_at] * std
        d = F.resample(s, model.samplerate, fs).numpy().T[: len(x)]
        if len(d) < len(x):
            d = np.pad(d, ((0, len(x) - len(d)), (0, 0)))
        encode(d, fs, drums)
        encode(x - d, fs, os.path.join(OUT, name + ".ogg"))
        print(f"{name}: {len(x) / fs:.0f} s, drums {10 * np.log10(np.mean(d ** 2) / np.mean(x ** 2) + 1e-9):.1f} dB of the mix, {time.time() - t0:.0f} s", flush=True)


main()
