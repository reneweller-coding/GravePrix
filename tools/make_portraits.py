"""Paints the portraits of the hub's people and the crew locally with FLUX.2 in WSL (Dark Concordance's
tools/flux_wsl.py) from the "portrait" lines of data/characters.txt and data/crew.txt, and keeps them as
assets/people/<key>.jpg (480x600). Fictional people only, no text.

    python tools/make_portraits.py [--only key,key] [--force] [--seed N]

One GPU user at a time: start it through G:/Tools/Games/gpu_card.py run.
"""
import argparse
import json
import os
import re
import subprocess
import sys

from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
WORK = os.path.join(ROOT, "work", "portraits")
OUT = os.path.join(ROOT, "assets", "people")
FLUX = "/mnt/g/Tools/Games/DarkConcordance/tools/flux_wsl.py"
SKIP = {"announcer_voice"}

STYLE = ("Painted character portrait for a darkly comic combat racing game, oil on canvas with visible brush strokes, "
         "waist-up, one main figure filling the picture, face clearly visible, warm key light from the upper left, "
         "cold rim light, deep shadows, muted earthy colours with one strong accent, plain unmarked surfaces, "
         "fictional person. ")


def people():
    """The keys and descriptions, in the files' order."""
    out = []
    for name, word in (("characters.txt", "character"), ("crew.txt", "member")):
        key = None
        for line in open(os.path.join(ROOT, "data", name), encoding="utf-8"):
            m = re.match(r"(\w+) (\S+)", line)
            if m:
                key = m.group(2) if m.group(1) == word else None
            m = re.match(r'  portrait "(.*)"\s*$', line)
            if m and key and key not in SKIP:
                out.append((key, m.group(1)))
    return out


def linux(path):
    path = os.path.abspath(path).replace("\\", "/")
    return "/mnt/%s/%s" % (path[0].lower(), path[3:])


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--only", default="")
    ap.add_argument("--force", action="store_true")
    ap.add_argument("--seed", type=int, default=5)
    args = ap.parse_args()
    only = {k for k in args.only.split(",") if k}
    os.makedirs(WORK, exist_ok=True)
    os.makedirs(OUT, exist_ok=True)
    jobs = [(k, d) for k, d in people() if not only or k in only]
    tasks = []
    for k, d in jobs:
        raw = os.path.join(WORK, k + ".jpg")
        if args.force and os.path.exists(raw):
            os.remove(raw)
        if not os.path.exists(raw):
            tasks.append({"prompt": STYLE + d, "out": raw.replace("\\", "/"), "width": 832, "height": 1040,
                          "seed": args.seed})
    if tasks:
        spec = os.path.join(WORK, "tasks.json")
        json.dump(tasks, open(spec, "w", encoding="utf-8"), indent=1)
        cmd = "~/miniconda3/envs/flux/bin/python %s %s" % (FLUX, linux(spec))
        r = subprocess.run(["wsl.exe", "-d", "Ubuntu-22.04", "--", "bash", "-c", cmd], creationflags=0x08000000)
        if r.returncode:
            return r.returncode
    for k, _ in jobs:
        raw = os.path.join(WORK, k + ".jpg")
        if os.path.exists(raw):
            Image.open(raw).convert("RGB").resize((480, 600), Image.LANCZOS).save(os.path.join(OUT, k + ".jpg"), quality=88)
        else:
            print("missing", k)
    return 0


if __name__ == "__main__":
    sys.exit(main())
