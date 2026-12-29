import scripts

scripts.lay("pictures", "port/build/murals")
scripts.run("port/tools/murals-pack.py")
scripts.take("public/murals", "*.webp")
