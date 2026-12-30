#!/usr/bin/env python3
"""Bakes a map as `bakery/bake MAP` does and prints what each step says: the runner keeps nothing of it. A step that need not run says nothing."""
import os, runpy, sys
B = os.path.join(os.path.dirname(os.path.dirname(os.path.dirname(os.path.realpath(__file__)))), "bakery"); sys.path.insert(0, os.path.join(B, "runner"))
import room
old = room.run
def run(*a, **k):
    r = old(*a, **k); print(r[0].stdout); return r
room.run = run; sys.argv = [os.path.join(B, "bake"), *(sys.argv[1:] or ["acidcity1"])]; runpy.run_path(sys.argv[0], run_name="__main__")
