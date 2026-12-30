#!/usr/bin/env python3
"""Photographs the hard cases of AcidCity2 (runtime/data/cities/acidcity2/cases.json) from its last bake, in one go.

    cases.py OUT.jpg [3 5 9-walk ...] [--look=paris] [--size=240x150] [--wait=900]     all, or those named ("3" takes 3-inside too); prints what must be seen in each
    cases.py --start [--look=paris]      prints the command to ride there: it begins where the map says (case 17)
    cases.py --load                      seconds from the start of the game to a loaded town, without a picture

The sheet has three in a row, in the order printed. GAME=path takes another build.
"""
import json, os, subprocess, sys, time
HERE = os.path.dirname(os.path.realpath(__file__)); REPO = os.path.dirname(os.path.dirname(HERE)); CITY = "acidcity2"
shoot = [sys.executable, os.path.join(HERE, "shoot.py"), f"--city={CITY}"]; words = [a for a in sys.argv[1:] if not a.startswith("--")]; flags = [a for a in sys.argv[1:] if a.startswith("--") and a not in ("--start", "--load")]
if "--start" in sys.argv or "--load" in sys.argv:
    command = subprocess.run([*shoot, "--ride=1", *flags], check=True, capture_output=True, text=True).stdout.strip()
    if "--start" in sys.argv: print(command); raise SystemExit
    t = time.time(); r = subprocess.run([*command.split(), "--offscreen", "--fresh", "--power=0", "--size=480x300"], env={**os.environ, "ENGINE_DO": "0:until idle=1;0.1:end"}, capture_output=True, text=True, timeout=600)
    print(f"load {time.time() - t:.1f} s, exit {r.returncode}"); raise SystemExit(r.returncode)
if not words: raise SystemExit(__doc__)
out, *wanted = words; cases = [c for c in json.load(open(os.path.join(REPO, "runtime/data/cities", CITY, "cases.json")))["cases"] if not wanted or c["case"] in wanted or c["case"].split("-")[0] in wanted]
if not cases: raise SystemExit("no such case")
for i, c in enumerate(cases): print(f"row {i // 3 + 1}, {i % 3 + 1}: case {c['case']} ({c['x']:g}, {c['z']:g}): {c['see']}")
raise SystemExit(subprocess.run([*shoot, out, *(c["view"] for c in cases), *(flags if any(f.startswith("--wait") for f in flags) else [*flags, "--wait=900"])]).returncode)
