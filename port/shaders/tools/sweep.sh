#!/bin/sh
# Compile coverage: temporary wrappers for tier/feature combinations the shipped variants do not hit (Godot drops dead #if branches,
# so each combination is a different program). Run from the repo root. Wrappers are deleted afterwards.
cd "$(dirname "$0")/.." || exit 1
mk() { f="zz-$1.gdshader"; shift; inc=$1; shift; { echo 'shader_type spatial;'; echo 'render_mode unshaded, cull_disabled, depth_draw_opaque, fog_disabled;'; for d in "$@"; do echo "#define $d"; done; echo "#include \"./$inc.gdshaderinc\""; } > "$f"; }
mk fac0 facade-material FACADE_DETAIL\ 0 GRASS_DETAIL\ 0
mk fac1g facade-material FACADE_DETAIL\ 1 GRASS_AREAS\ 1 GRASS_DETAIL\ 1 PLAZA_AREAS\ 1 LITTER\ 1 LITTER_SITE\ -1 LITTER_WALLS\ 1
mk fac2pg facade-material FACADE_DETAIL\ 2 PAGE_ARRAY\ 1 LITTER\ 2 LITTER_WALLS\ 1
mk fac2l2 facade-material FACADE_DETAIL\ 2 GRASS_AREAS\ 1 GRASS_DETAIL\ 2 PLAZA_AREAS\ 1 LITTER\ 2 LITTER_SITE\ 1
mk fac2s3 facade-material FACADE_DETAIL\ 2 LITTER\ 1 LITTER_SITE\ 3 LITTER_WALLS\ 1 SHOP_IM\ 1
mk fac2s4 facade-material FACADE_DETAIL\ 2 LITTER\ 1 LITTER_SITE\ 4
mk fac2s5 facade-material FACADE_DETAIL\ 2 LITTER\ 1 LITTER_SITE\ 5
mk road0 road-material ROAD_DETAIL\ 0 GRASS_DETAIL\ 0
mk road2l1 road-material ROAD_DETAIL\ 2 LITTER\ 1 LITTER_SITE\ 1
mk road2l3 road-material ROAD_DETAIL\ 2 LITTER\ 1 LITTER_SITE\ 3 TRAIL\ 1
mk road2t3 road-material ROAD_DETAIL\ 2 TRAIL\ 3 TR_PEBBLES\ 0.5
mk road2t4 road-material ROAD_DETAIL\ 2 TRAIL\ 4 TR_PEBBLES\ 0.28 LITTER\ 1 LITTER_SITE\ 4
mk road1k road-material ROAD_DETAIL\ 1 KERB\ 1 PAVE\ 1 COBBLE\ 1 GRASS_GROUND\ 1
mk cart0 cartoon-material FACADE_DETAIL\ 0
mk carts2 cartoon-material-static FACADE_DETAIL\ 2
sh tools/check.sh zz-
rm -f zz-*.gdshader
