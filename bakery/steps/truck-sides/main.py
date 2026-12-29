import fonts, scripts

scripts.lay("pictures", "port/build/truck-sides")
scripts.make("port/assets/cars")
scripts.run("port/tools/truck-sides.py")
scripts.take("port/assets/cars", "sides-*.webp")
