# Mending the clothes and the hands

Made: the `cast.bin` in the game, from the one before. Note: `clothes.md`. Code in git: `runtime/tools/people/cast-mend.cpp`, `mend.hpp`, `cuffs.hpp`.

1. `final.sh`: builds `cast-mend` and `cloth_test` on ml1, mends all, ranks both, `gate.py` lets only those pass that got better, mends only these (`only.txt`: 57 of 80). `mendall.sh` and `fetch.sh`: the first trial round.
2. `hands/`: sleeves drawn back to the wrist (`cast-mend IN OUT -1`).

The casts before each round are kept as source `cityengine-cast-before`.
