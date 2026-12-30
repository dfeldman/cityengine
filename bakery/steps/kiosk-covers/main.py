import os
import fonts, scripts

scripts.lay("fonts", "runtime/build/poi-src/fonts")
scripts.make("public/affiches")
scripts.lay("green", "runtime/build/live/kiosk/out")
scripts.lay("round", "runtime/build/live/kiosk2/out")
os.symlink(os.path.join(scripts.ROOT, "runtime/tools/kiosk/covers.py"), os.path.join(scripts.ROOT, "runtime/build/live/kiosk/covers.py"))   # (it finds all from where it lay when it was written)
scripts.run("runtime/build/live/kiosk/covers.py")
scripts.run("runtime/tools/kiosk/covers_sf.py")
scripts.take("public/affiches", "kiosk*.webp")
