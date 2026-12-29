import fonts, scripts

scripts.lay("fonts", "port/build/poi-src/fonts")
scripts.make("port/assets/signs")
scripts.run("port/tools/sign-fonts.py")   # (it compiles the few lines of C++ that it holds)
scripts.take("port/assets/signs", "glyphs-shop.*")
