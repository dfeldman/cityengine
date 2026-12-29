import fonts, scripts

scripts.lay("fonts", "port/build/poi-src/fonts")
scripts.make("port/assets/signs")
scripts.run("port/tools/chalk-boards.py", cwd="port")
scripts.take("port/assets/signs", "boards-*.png")
