"""For test steps: note each check, then say `done()`. A test looks at everything and lists all it finds; it does not stop at the first fault.

  check("every hole has a floor", not bad, f"{len(bad)} without: {bad[:5]}")
"""
import job

_checks = []


def check(name, ok, found=""):
    _checks.append({"name": name, "ok": bool(ok), "found": str(found)})


def note(name, found):
    """worth knowing, but no reason to stop a bake"""
    _checks.append({"name": name, "ok": True, "note": True, "found": str(found)})


def few(items, n=5):
    items = list(items)
    return ", ".join(str(i) for i in items[:n]) + (f" and {len(items) - n} more" if len(items) > n else "") if items else "none"


def done():
    if all(c.get("note") for c in _checks):
        raise SystemExit("a test that checks nothing")
    job.write("result.json", {"ok": all(c["ok"] for c in _checks), "checks": _checks})
