# The second half of runtime/engine/tools/bake_shaders.py: LANGUAGE/HASH.json is what sokol-shdc makes of the text with that hash. A text that
# another shader or an earlier bake had is not compiled again (`reuses` in step.json).
import hashlib, os, subprocess, tempfile
from concurrent.futures import ThreadPoolExecutor
import bake_shaders as shaders, job

AT_ONCE = 3
texts = {}   # {hash: file}
for name in sorted(os.listdir(job.folder("texts"))):
    path = os.path.join(job.folder("texts"), name)
    with open(path, "rb") as f:
        texts.setdefault(hashlib.sha256(f.read()).hexdigest()[:20], path)


def one(item):
    language, hash = item
    path = f"{language}/{hash}.json"
    old = os.path.join(job._job["known"], path)
    if os.path.isfile(old):
        with open(old, "rb") as f:
            job.write(path, f.read())
        return
    end = ".metal" if "metal" in language else ".wgsl" if language == "wgsl" else ".glsl"
    with tempfile.TemporaryDirectory() as work:
        done = subprocess.run([job._job["programs"]["sokol-shdc"], "-i", texts[hash], "-o", work + "/o", "-l", language, "-f", "bare_yaml"], capture_output=True, text=True)
        if done.returncode or not os.path.exists(work + "/o_reflection.yaml"):
            return f"{os.path.basename(texts[hash])}, {language}: {(done.stdout + done.stderr)[:800]}"

        def read(name):
            with open(f"{work}/o_{name}", encoding="utf-8") as f:
                return f.read()
        job.write(path, {"vs": read(f"p_{language}_vertex{end}"), "fs": read(f"p_{language}_fragment{end}"), "y": shaders.yaml_glsl(read("reflection.yaml"), language)})


with ThreadPoolExecutor(AT_ONCE) as pool:
    bad = [b for b in pool.map(one, [(l, h) for l in job.params["languages"].split() for h in texts]) if b]
if bad:
    raise SystemExit("\n".join(bad[:10]))
