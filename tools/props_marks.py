"""Writes the landmarks and the moving scenes (docs/DESIGN.md "Landmarks", "Moving props"): data/models/marks_<venue>.txt,
data/scenes/marks_<venue>.txt, and the lines "landmark", "motif" and "say" of each track in data/tracks.
The arches over the start lines are in tools/marks/gantries.py, the arenas' centrepieces in arenas.py, the tracks' own
small things in motifs*.py.

    python tools/props_marks.py [VENUE ...]      (all of them without a name; seconds, no Blender)
"""
import glob
import importlib
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path.insert(0, os.path.join(HERE, "marks"))
from common import FILES, OWN, SCENES, TRACKS   # noqa: E402


def write(path, lines):
    with open(path, "w", encoding="utf-8", newline="") as f:
        f.write("\n".join(lines) + "\n")


def main():
    all_ = sorted(os.path.basename(p)[:-3] for p in glob.glob(os.path.join(HERE, "marks", "*.py")) if not p.endswith("common.py"))
    for venue in sys.argv[1:] or all_:
        for name in all_:   # gantries: gantries2 too, they share a file
            if name.rstrip("0123456789") == venue.rstrip("0123456789"):
                importlib.import_module(name)
    for venue, makers in FILES.items():
        out = ["# Landmarks and moving things (written by tools/props_marks.py from tools/marks/%s.py)." % venue]
        parts = 0
        for make in makers:
            m = make()
            parts += len(m.lines)
            out += [""] + m.text_block()
        write(os.path.join(ROOT, "data", "models", "marks_%s.txt" % venue), out)
        print("%-11s %2d models, %5d parts" % (venue, len(makers), parts))
    for venue, scenes in SCENES.items():
        out = ["# Landmarks and moving scenes (written by tools/props_marks.py from tools/marks/%s.py; docs/DESIGN.md \"Landmarks\")." % venue]
        for s in scenes:
            out += [""] + s
        write(os.path.join(ROOT, "data", "scenes", "marks_%s.txt" % venue), out)
    for path in glob.glob(os.path.join(ROOT, "data", "tracks", "*.txt")):
        with open(path, encoding="utf-8", newline="") as f:
            text = f.read()
        new = text
        for track, marks in TRACKS.items():
            pat = re.compile(r"(^track %s[ \t]*(?:#[^\r\n]*)?(\r?\n)(?:  [^\r\n]*\r?\n)*?  venue [^\r\n]*\r?\n)((?:  landmark [^\r\n]*\r?\n)*)" % track, re.M)
            new = pat.sub(lambda q: q.group(1) + "".join("  landmark %s%s" % (k, q.group(2)) for k in marks), new)
        for track, (motif, say) in OWN.items():
            pat = re.compile(r"(^track %s[ \t]*(?:#[^\r\n]*)?(\r?\n)(?:  [^\r\n]*\r?\n)*?  venue [^\r\n]*\r?\n(?:  landmark [^\r\n]*\r?\n)*)((?:  (?:motif|say) [^\r\n]*\r?\n)*)" % track, re.M)
            new, n = pat.subn(lambda q: q.group(1) + ("  motif " + motif + q.group(2) if motif else "") + '  say "%s"' % say + q.group(2), new)
        if new != text:
            with open(path, "w", encoding="utf-8", newline="") as f:
                f.write(new)
            print("tracks: " + os.path.basename(path))


if __name__ == "__main__":
    main()
