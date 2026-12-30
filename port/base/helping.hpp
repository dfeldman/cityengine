// helping.hpp: how many helper threads make something for the scene right now (bodies, models, routes). Each is taken in by the frame that finds it done, so what a frame shows
// depends on how fast they were. The game never asks; tests/world_snap.cpp lets them end between two steps. What the simulations read must not come from such a thread at all.
#pragma once
#include <atomic>
namespace helping {
inline std::atomic<int> now{0};
inline void start() { now++; }        // before the thread or the task is started
struct End { ~End() { now--; } };     // in it, first of all
}
