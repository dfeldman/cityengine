#pragma once
#include <array>
#include <cstddef>
#include <vector>
// lm_level.hpp — a landmark with coarser models of itself. The builder is run once a level on the same worker thread: LM_LEVEL says which (0 full, 1 middle, 2 far);
// a builder that has levels sets LM_LEVELS = 3 in its level-0 run, else it is run once and only simplified by the engine (engine/src/scene.cpp generate_lods).
// A long building may come in pieces, each with its own level: lmPiece(out) where a new one starts, the same pieces in the same order at every level (paris_louvre_rich.hpp).
// Who calls it and when each level is drawn: godot/src/ground_port.h (LM_NEAR_M, LM_MID_M).
namespace geo {
inline thread_local int LM_LEVEL = 0, LM_LEVELS = 1;
inline thread_local std::vector<std::array<size_t, 2>> LM_CUTS;   // the vertices and indices there were when each piece began
template <class MB> inline void lmPiece(const MB& m) { LM_CUTS.push_back({m.positions.size() / 3, m.indices.size()}); }
}
