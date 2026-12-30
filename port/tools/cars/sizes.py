#!/usr/bin/env python3
"""sizes.py: writes godot/src/cars_sizes.h, the length and width of every model in assets/cars/cars.bin (after pack.py).
The traffic needs them before the models are read (cars_real.h RealFleet::size; its load() says when this list is old)."""
import pathlib, struct, zlib
port = pathlib.Path(__file__).resolve().parents[2]
LODS, CORNER = 3, 36   # as cars_real.h reads them
b = zlib.decompress((port / "assets/cars/cars.bin").read_bytes()[4:])
at, rows = 4, []
for _ in range(struct.unpack_from("<I", b, 0)[0]):
    back, front = struct.unpack_from("<2f", b, at); at += 20
    for l in range(LODS):
        nv, ni = struct.unpack_from("<2I", b, at); at += 8
        if not l: wide = max(abs(struct.unpack_from("<f", b, at + i * CORNER)[0]) for i in range(nv))
        at += nv * CORNER + ni * 4
    f32 = lambda v: struct.unpack("<f", struct.pack("<f", v))[0]
    rows.append("{%.3f, %.3f}" % (f32(front - back), 2 * wide - 0.12))
assert at == len(b), "cars.bin is laid out in another way"
(port / "godot/src/cars_sizes.h").write_text("// cars_sizes.h: written by tools/cars/sizes.py, do not edit: length and width in m of the models in assets/cars/cars.bin, in its order\n#pragma once\n"
    "namespace cityport { constexpr double CAR_SIZES[][2] = {\n  " + ",\n  ".join(", ".join(rows[i:i + 5]) for i in range(0, len(rows), 5)) + "}; }\n")
