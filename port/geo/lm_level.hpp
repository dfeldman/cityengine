#pragma once
// lm_level.hpp — a landmark with coarser models of itself. The builder is run once a level on the same worker thread: LM_LEVEL says which (0 full, 1 middle, 2 far);
// a builder that has levels sets LM_LEVELS = 3 in its level-0 run, else it is run once and only simplified by the engine (engine/src/scene.cpp generate_lods).
// Who calls it and when each level is drawn: godot/src/ground_port.h (LM_NEAR_M, LM_MID_M).
namespace geo {
inline thread_local int LM_LEVEL = 0, LM_LEVELS = 1;
}
