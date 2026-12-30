"""Every word in quotes in the sources of the landmark models: the tables that lead from a name to its function, and the rows of data that
are models. Two families put their names together, and so does this: a word that a name begins with, and the words or numbers of that file."""
import glob, os, re
import job

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))
WORD = re.compile(r'"([A-Za-z_][A-Za-z0-9_]*)"')
COMMENT = re.compile(r"(?m)(?<!:)//.*$")
BEGINS = re.compile(r'\.rfind\("(\w+)", ?0\)')                    # key.rfind("folie", 0) == 0: folieJ5
NUMBERED = re.compile(r'"(\w+)" ?\+ ?std::to_string')              # "beachTownhouse_" + std::to_string(id)
# they say how models that other files make are finished and lit: a name that only stands here has no model
DRESS = {"finish.hpp", "fountain_dress.hpp", "floodlights.hpp"}

names = set()
for path in [os.path.join(ROOT, "runtime/godot/src/landmarks_port.cpp"), *glob.glob(os.path.join(ROOT, "runtime/geo/landmarks/*.hpp"))]:
    if os.path.basename(path) in DRESS:
        continue
    with open(path, encoding="utf-8") as f:
        text = COMMENT.sub("", f.read())
    words = set(WORD.findall(text))
    names |= words
    names |= {begin + w for begin in BEGINS.findall(text) for w in words}
    if begins := NUMBERED.findall(text):
        names |= {begin + n for begin in begins for n in re.findall(r"\b\d{6,}\b", text)}
for d, _, files in os.walk(job.folder("rows")):
    for f in files:
        with open(os.path.join(d, f), encoding="utf-8") as g:
            names |= set(WORD.findall(g.read()))
if not names:
    raise SystemExit("no names of models in the sources: do the files still lie where step.json says?")
job.write("names.json", sorted(names))
print(f"{len(names)} names")
