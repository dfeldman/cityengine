// lean.hpp — PORT-ONLY: what weak machines get less of, for code under geo/ that does not know the quality settings (godot/src/quality.h build() sets it before the first tile is read)
#pragma once
namespace geo::lean {
inline int marinTreeKinds = 5;   // forms among Marin's added trees (marin_trees.hpp): each is draws of its own on every tile; 2: oaks and cypresses only
}
