# Puts the shaders together as runtime/engine/tools/bake_shaders.py main() does it; then runtime/engine/tools/lite_shaders.py as it is.
import hashlib, json, os
import bake_shaders as shaders, job, scripts

PLACE = "runtime/build/shaders"
keys = sorted(n[:-5] for n in os.listdir(job.folder("texts")) if n.endswith(".glsl"))
for language in sorted(os.listdir(job.folder("programs"))):
    out = []
    for key in keys:
        with open(os.path.join(job.folder("texts"), key + ".glsl"), "rb") as f:
            made = job.read("programs", f"{language}/{hashlib.sha256(f.read()).hexdigest()[:20]}.json")
        about = shaders.bound(job.read("texts", key + ".json"), made["y"])
        for u in about["ubs"]:
            if str(u["size"]) != made["y"]["ubs"][str(u["slot"])]["size"]:
                raise SystemExit(f"{key}, {language}: the block {u['slot']} has {u['size']} bytes, for sokol-shdc {made['y']['ubs'][str(u['slot'])]['size']}")
        out.append({**made, **about, "key": key})
    with open(os.path.join(scripts.make(PLACE), language + ".json"), "w", encoding="utf-8") as f:
        json.dump({"frame": shaders.FRAME_SIZE, "shaders": out}, f)
    if language == "glsl300es":
        scripts.run("runtime/engine/tools/lite_shaders.py")
scripts.take(PLACE, "*.json")
if os.path.isdir(os.path.join(scripts.ROOT, PLACE, "glsl300es-rest")):
    scripts.take(PLACE, "glsl300es-rest/*.json")
