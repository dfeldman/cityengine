import scripts

scripts.lay("pictures", "runtime/build/murals")
scripts.run("runtime/tools/murals-pack.py")
scripts.take("public/murals", "*.webp")
