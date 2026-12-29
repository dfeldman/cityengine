"""For steps that paint letters with PIL; they have `"python": ["PIL"]` and `"programs": ["fribidi"]`.

Letters are set by raqm (HarfBuzz) in every such step, as PIL does by itself where it can. The wheel of PIL holds raqm but wants the
system's fribidi, and looks for it in the current folder too: there it gets the library of the program the step declares.

`only(folder)` lets a script find the fonts it names by a path of this machine, and no others: a font is taken by the name of its file. One
that is not there stops the step, because such scripts go on with the next font of a list, and then the picture depends on the machine.
"""
import glob, os
import job
from PIL import features

home = os.path.dirname(os.path.dirname(os.path.realpath(job._job["programs"]["fribidi"])))
for p in glob.glob(os.path.join(home, "lib", "libfribidi.*.dylib")):
    os.symlink(p, "libfribidi.dylib")   # before PIL loads its part for fonts: it looks only once
if not features.check("raqm"):
    raise SystemExit("PIL cannot use raqm: is fribidi installed as a library?")
from PIL import ImageFont

_open = ImageFont.truetype


def only(folder):
    def truetype(font=None, *args, **more):
        if isinstance(font, (str, os.PathLike)):
            p = os.path.join(folder, os.path.basename(font))
            if not os.path.isfile(p):
                raise SystemExit(f"the font {font} is not among the inputs of this step")
            font = p
        return _open(font, *args, **more)
    ImageFont.truetype = truetype
