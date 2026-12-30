import fonts, scripts

scripts.lay("fonts", "runtime/build/poi-src/fonts")
scripts.make("runtime/assets/signs")
scripts.run("runtime/tools/sign-fonts.py")   # (it compiles the few lines of C++ that it holds)
scripts.take("runtime/assets/signs", "glyphs-shop.*")
