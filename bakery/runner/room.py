"""The clean room a step runs in: its own copy of its inputs and code, an empty environment, no network.

macOS closes the checkout, the home folder and the network with sandbox-exec, Linux closes the network and everything not listed with
bwrap. So a read that was not declared fails, on the day it is written. Without either program only the empty
environment and the copies protect, and the result says "strict": false.
"""
import functools, os, shutil, subprocess, sys

FONTS = ("/System/Library/Fonts", "/System/Library/AssetsV2", "/Library/Fonts")   # other versions on another machine: a source, macos-fonts
LINUX = ("/usr", "/bin", "/lib", "/lib64", "/opt", "/etc")


@functools.cache
def tool(name):
    """the program and its version, which is part of a step's key"""
    path = sys.executable if name == "python3" else shutil.which(name)
    if not path:
        raise SystemExit(f"{name} is not installed")
    said = subprocess.run([path, "--version"], capture_output=True, text=True)
    return os.path.realpath(path), (said.stdout or said.stderr).strip().split("\n")[0]


def quote(p):
    return '"' + p.replace("\\", "\\\\").replace('"', '\\"') + '"'


def mac_rules(work, closed, python=None):
    shut = " ".join(f"(subpath {quote(p)})" for p in closed)
    return (f"(version 1)(allow default)(deny network*)(deny file-read-data {shut})(deny file-write*)"
            f"(allow file-read-data (subpath {quote(os.path.realpath(python or sys.base_prefix))}))(allow file-read-data file-write* (subpath {quote(work)}))(allow file-write* (literal \"/dev/null\") (literal \"/dev/tty\"))")


def closed_places(repo):
    home = os.path.realpath(os.path.expanduser("~"))
    return [p for p in (os.path.realpath(repo), home, "/private/tmp", "/private/var/folders", "/Volumes", *FONTS) if os.path.isdir(p)]


def wrap(command, work, repo, python=None):
    """the command inside the room, and whether the room is really closed. python: the folder of another Python than the bake's own"""
    if sys.platform == "darwin" and shutil.which("sandbox-exec"):
        return ["sandbox-exec", "-p", mac_rules(work, closed_places(repo), python), *command], True
    if shutil.which("bwrap"):
        binds = [x for p in (*LINUX, *([python] if python else [])) if os.path.exists(p) for x in ("--ro-bind", p, p)]
        return ["bwrap", "--unshare-net", "--die-with-parent", "--proc", "/proc", "--dev", "/dev", *binds, "--bind", work, work,
                "--chdir", work, *command], True
    return command, False


def run(command, work, cwd, repo, python_path, python=None):
    env = {"PATH": "/usr/bin:/bin", "HOME": work, "TMPDIR": os.path.join(work, "tmp"), "LANG": "C.UTF-8", "TZ": "UTC",
           "PYTHONPATH": os.pathsep.join(python_path), "PYTHONHASHSEED": "0", "PYTHONDONTWRITEBYTECODE": "1", "PYTHONNOUSERSITE": "1",
           "JOB": os.path.join(work, "job.json")}
    os.makedirs(env["TMPDIR"], exist_ok=True)
    full, strict = wrap(command, work, repo, python)
    if full[0] == "bwrap":
        full[full.index("--chdir") + 1] = cwd
    return subprocess.run(full, cwd=cwd, env=env, stdin=subprocess.DEVNULL, capture_output=True, text=True), strict
