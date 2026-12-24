#pragma once
// app/governor.hpp — the phone's own hand on render scale, dear switches and frame cap (governor.cpp)
namespace app::governor { struct State { double scale = 0, gpu = 0; int cuts = 0, moves = 0, heat = 0; bool slow = false; }; const State& state(); void step(double dt, bool playing, double userCap); }
