# Torn clothes, third round (30 Dec 2026): NOT GOOD by the rule, stopped. Read after HANDOVER-2.md. Code: runtime/tools/people (uncommitted) and outer-shell.patch
PICTURE strip-round3.jpg, same view in every row: today / r6-soft (nothing cut) / r6-bind (soft + bind.hpp) / r6-full (cut). Columns: 1, 2, 3 front, 3 back, 20 front, 20 back at level 0; 1, 20 at level 1.
NUMBERS hole+skin+layer (+loose), mean of seven, level 0/1/2: today 28.9/27.2/31.0 (37/47/0); soft 96.8/134.3/157.3 (70/29/37); bind 87.5/98.7/101.1 (32/49/47); full 24.4/28.7/26.0 (39/67/36). Loose of full: all person 1 (a trouser pocket that goes with the hand, in today's cast too), and 88 cm2 of person 3 at level 1.
FOUND
- The darker patches on the coat's front were the under front of the same coat. It counted as "seen" because a view from below looks into the coat. Now: under = other cloth over it along the outward normal and its outside not seen (seen.hpp `top`, `lid`, `outside`). Gone.
- The grey patches on the coat's chest were its lining: orientation voted against the wrong skin (arm beside the chest). Vote now in the pose the garment hangs in. Gone.
- The yellow ribbed spots at the coat's lapels are the kit sweater (dress-bake's own clothes, not the GLB): seen.hpp never sees it, its mark is 0. My reading of the code and the colour, not proved by a test.
- All seven have ONE GLB each: the code for two garments (covered() `inner`, result 2) has never run.
- At rest the layers were drawn with four joints a corner; now exactly as they came.
STEPS: 1 limb rule replaced by "beside" (forearm/hand cloth against cloth not of that arm) and facing. 2 above. 3 bind.hpp `tuck`: marks (hidden.bin, people-bake.cpp) -> cover's joints, depth, edges split, samples in all poses, drop. 4 skin: 0.0 everywhere, nothing done.
LEFT: shoulders of 1 (small beige bits), neck, shoulder seams and elbows of 3, lapels of 20. Shards of bind 13 % against 5 % of soft: triangles bent by the pushing.
COMMANDS: `zsh round.sh NAME` (build, bake, rank, picture; 5 min; NOBAKE=1 = mending only); same.cpp = strips (CAST@pictures[@marks], view letter a..h; marks painted red, half hidden magenta); go3.sh on ml1; MEND_HIDDEN, MEND_MARKS, SEEN_ORDER=1.
IDEAS, not tried: see the report. /scratch/tear on ml1 is still there (ours, may be deleted).
