import fonts, scripts

scripts.lay("fonts", "runtime/build/poi-src/fonts")
scripts.make("runtime/assets/signs")
scripts.run("runtime/tools/chalk-boards.py", cwd="runtime")
scripts.take("runtime/assets/signs", "boards-*.png")
