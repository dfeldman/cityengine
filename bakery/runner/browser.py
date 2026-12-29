"""The browser that a step draws with: `"browser": "chromium-headless-shell"` in its step.json, beside `playwright` among its packages.

It is the one that this version of Playwright was made for, by the revision in its browsers.json; no other is taken. The revision and its
version are part of the step's key. The clean room gets a copy, and the step finds the folder in job.json under "browser".
`npx playwright install chromium-headless-shell` in the checkout gets it.
"""
import json, os, shutil, sys

import packages, store as stores

NAMES = ("chromium-headless-shell",)
HOME = {"darwin": "~/Library/Caches/ms-playwright"}.get(sys.platform, "~/.cache/ms-playwright")


def faults(step):
    name = step.get("browser")
    if name is not None and name not in NAMES:
        return f'"browser" must be {" or ".join(NAMES)}'
    if name and "playwright" not in step.get("packages", []):
        return '"browser" needs "playwright" among its packages'


def find(repo, name):
    """(its folder, revision and version)"""
    with open(os.path.join(packages.home(repo), "playwright-core", "browsers.json"), encoding="utf-8") as f:
        b = next(b for b in json.load(f)["browsers"] if b["name"] == name)
    folder = os.path.join(os.path.expanduser(os.environ.get("PLAYWRIGHT_BROWSERS_PATH") or HOME), f"{name.replace('-', '_')}-{b['revision']}")
    if not os.path.isfile(os.path.join(folder, "INSTALLATION_COMPLETE")):
        raise SystemExit(f"{name} {b['revision']} is not here: npx playwright install {name}")
    return folder, f"{name} {b['browserVersion']}, revision {b['revision']}, {sys.platform}"


def lay_out(repo, name, folder):
    """copies it into folder, under the name Playwright looks for; gives folder"""
    source, _ = find(repo, name)
    os.makedirs(folder, exist_ok=True)
    if not stores.clone(source, os.path.join(folder, os.path.basename(source))):
        shutil.copytree(source, os.path.join(folder, os.path.basename(source)), symlinks=True)
    return folder
