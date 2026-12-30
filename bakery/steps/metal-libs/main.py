# runtime/engine/tools/metal_libs.py, with the older file (`reuses` in step.json) in place of its folder of compiled texts: each program stands
# there with the hash of its text. The programs name neither a folder nor a time.
import json, os, struct, subprocess, tempfile
from concurrent.futures import ThreadPoolExecutor
import job, metal_libs

AT_ONCE = 3
METAL = job._job["programs"]["metal"]
PLATFORM = {"metal_macos": "MacOSX", "metal_ios": "iPhoneOS"}


def older(path):
    """{hash of a text: its program}"""
    if not os.path.isfile(path):
        return {}
    with open(path, "rb") as f:
        data = f.read()
    rows = (struct.unpack_from("<QQQ", data, 16 + 24 * i) for i in range(struct.unpack_from("<Q", data, 8)[0]))
    return {h: data[at:at + n] for h, at, n in rows}


def compile(text, language):
    top = METAL.partition("/Toolchains/")[0]
    with tempfile.TemporaryDirectory() as work:
        with open(work + "/s.metal", "w", encoding="utf-8") as f:
            f.write(text)
        sdk = f"{top}/Platforms/{PLATFORM[language]}.platform/Developer/SDKs/{PLATFORM[language]}.sdk"
        done = subprocess.run([METAL, "-w", "-isysroot", sdk, metal_libs.SDK[language][1], "-fmodules-cache-path=" + os.environ["TMPDIR"] + "/modules", "-o", work + "/s.metallib", work + "/s.metal"], capture_output=True, text=True)
        if done.returncode:
            raise SystemExit(f"{language}: {done.stderr[:1500]}")
        with open(work + "/s.metallib", "rb") as f:
            return f.read()


for name in sorted(os.listdir(job.folder("shaders"))):
    language = name[:-5]
    texts = {metal_libs.fnv(t.encode()): t for s in job.read("shaders", name)["shaders"] for t in (s["vs"], s["fs"])}
    known = older(os.path.join(job._job["known"], language + ".libs"))
    with ThreadPoolExecutor(AT_ONCE) as pool:
        made = dict(zip(sorted(texts), pool.map(lambda h: known.get(h) or compile(texts[h], language), sorted(texts))))
    head, at = b"MTLLIBS1" + struct.pack("<Q", len(made)), 16 + 24 * len(made)
    for h, program in made.items():
        head += struct.pack("<QQQ", h, at, len(program))
        at += len(program)
    job.write(language + ".libs", head + b"".join(made.values()))
