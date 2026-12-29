import os
import job, fonts, scripts

fonts.only(job.folder("fonts"))   # the words of the shopfronts
scripts.run("tools/facadegen/paint.py")
scripts.take("public/facades", "atlas.png", "atlas.json", "walls/*.png")
