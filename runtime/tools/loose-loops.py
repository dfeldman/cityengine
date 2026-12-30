#!/usr/bin/env python3
"""loose-loops.py: finds `for (x : make()[...].member)`, a loop over part of a temporary.

Before C++23 the temporary dies before the first round, so the loop reads freed memory: on one machine it works, on another the
list is empty (29 Dec 2026: no statue on the Mac, all of them on Linux). A call by value followed by [..], -> or a method is
reported; bind the call to a name first. A plain `.member` is fine: it keeps the whole temporary alive. Run by check.sh.
"""
import os, re, subprocess, sys

PORT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
# calls that return a value (not a reference) of which loops like to take a part
MAKERS = re.compile(r"\b(?:parse|parseFile|readJson|load|loadJson|jsonOf|jsonFile|readJsonFile)\(")


def closing(s, i):
    """Index of the bracket that closes the one at i."""
    depth = 0
    for k in range(i, len(s)):
        depth += s[k] in "([{"
        depth -= s[k] in ")]}"
        if not depth:
            return k
    return len(s)


def loops(text):
    for m in re.finditer(r"\bfor \(", text):
        end = closing(text, m.end() - 1)
        head = text[m.end():end]
        depth = 0
        for k, c in enumerate(head):
            depth += c in "([{"
            depth -= c in ")]}"
            if c == ";" and not depth:
                break
            if c == ":" and not depth and head[k - 1:k] != ":" and head[k + 1:k + 2] != ":":
                yield m.start(), head[k + 1:].strip()
                break


files = subprocess.run(["git", "ls-files", "base", "geo", "godot/src", "engine/app", "engine/src", "tests"], cwd=PORT, capture_output=True, text=True).stdout.split()
found = 0
for f in files:
    if not f.endswith((".hpp", ".cpp", ".h", ".inl", ".mm")):
        continue
    text = open(os.path.join(PORT, f), errors="replace").read()
    for at, over in loops(text):
        for m in MAKERS.finditer(over):
            after = over[closing(over, m.end() - 1) + 1:]
            if re.match(r"(\.\w+)*(\[|->|\.\w+\()", after):
                found += 1
                print(f"{f}:{text.count(chr(10), 0, at) + 1}: for (... : {over[:150]})")
                break
print(f"loose-loops: {found} over a part of a temporary")
sys.exit(found > 0)
