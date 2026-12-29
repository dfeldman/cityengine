"""What a Python step needs: its inputs, its parameters and a place to write. Everything stands in the file named by $JOB."""
import json, os

with open(os.environ["JOB"], encoding="utf-8") as _f:
    _job = json.load(_f)
params = _job["params"]


def folder(name):
    """the folder that holds an input's files"""
    return _job["in"][name]


def has(name):
    """an optional input may be absent"""
    return name in _job["in"]


def read(name, path):
    with open(os.path.join(folder(name), path), encoding="utf-8") as f:
        return json.load(f)


def write(path, o):
    """bytes as they are, everything else as JSON without spaces"""
    full = os.path.join(_job["out"], path)
    os.makedirs(os.path.dirname(full), exist_ok=True)
    data = o if isinstance(o, bytes) else json.dumps(o, ensure_ascii=False, separators=(",", ":")).encode()
    with open(full, "wb") as f:
        f.write(data)
