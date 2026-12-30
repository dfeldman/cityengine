# The first half of runtime/engine/tools/bake_shaders.py: for each shader KEY.glsl, the text for sokol-shdc, and KEY.json, what the renderer must
# know of it. All of them each time, about two minutes; what costs is the next step, and it goes by these texts.
import os
from concurrent.futures import ProcessPoolExecutor
from fnmatch import fnmatchcase
import bake_shaders as shaders, job

AT_ONCE = 3


def one(name):
    with open(os.path.join(shaders.VAR, name), encoding="utf-8") as f:
        code = f.read()
    key = shaders.fnv(code)
    if name != key + ".gdshader":
        return f"{name} holds the shader {key}"
    shaders.WHOLE, shaders.SHADOW, shaders.SKIN = (f"#define ENGINE_{n}" in code for n in ("WHOLE", "SHADOW", "SKIN"))
    try:
        text, about = shaders.translate(shaders.whole_text(code))
    except Exception as e:
        return f"{key}: {type(e).__name__}: {str(e)[:300]}"
    job.write(key + ".glsl", text.encode())
    job.write(key + ".json", about)


if __name__ == "__main__":
    names = [n for n in sorted(os.listdir(shaders.VAR)) if any(fnmatchcase(n[:-9], w) for w in job.params["only"].split())]
    with ProcessPoolExecutor(AT_ONCE) as pool:
        bad = [b for b in pool.map(one, names, chunksize=8) if b]
    if bad:
        raise SystemExit("\n".join(bad[:20]))
