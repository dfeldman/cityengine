"""The four parts of Python's old module audioop that runtime/tools/sound-bank.py uses, for samples of 16 bits, with the same results to the bit.
Python 3.13 has the module no more.
"""
import numpy as np


def _of(p, width):
    if width != 2:
        raise ValueError("only samples of 16 bits")
    return np.frombuffer(p, "<i2")


def rms(p, width):
    a = _of(p, width).astype(np.float64)
    return int(np.sqrt(np.dot(a, a) / len(a))) if len(a) else 0


def max(p, width):
    a = _of(p, width).astype(np.int32)
    return int(np.abs(a).max()) if len(a) else 0


def mul(p, width, factor):
    return np.floor(np.clip(_of(p, width) * float(factor), -32768, 32767)).astype("<i2").tobytes()


def add(p, q, width):
    return np.clip(_of(p, width).astype(np.int32) + _of(q, width), -32768, 32767).astype("<i2").tobytes()
