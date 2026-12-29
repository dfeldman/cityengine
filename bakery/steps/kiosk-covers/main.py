import os
import fonts, scripts

scripts.lay("fonts", "port/build/poi-src/fonts")
scripts.make("public/affiches")
scripts.lay("green", "port/build/live/kiosk/out")
scripts.lay("round", "port/build/live/kiosk2/out")
os.symlink(os.path.join(scripts.ROOT, "port/tools/kiosk/covers.py"), os.path.join(scripts.ROOT, "port/build/live/kiosk/covers.py"))   # (it finds all from where it lay when it was written)
scripts.run("port/build/live/kiosk/covers.py")
scripts.run("port/tools/kiosk/covers_sf.py")
scripts.take("public/affiches", "kiosk*.webp")
