import scripts

scripts.run("tools/palmgen/paint.py")
scripts.take("public/palms", "*.png", but=["sheet.png"])
