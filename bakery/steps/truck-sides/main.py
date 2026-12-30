import fonts, scripts

scripts.lay("pictures", "runtime/build/truck-sides")
scripts.make("runtime/assets/cars")
scripts.run("runtime/tools/truck-sides.py")
scripts.take("runtime/assets/cars", "sides-*.webp")
