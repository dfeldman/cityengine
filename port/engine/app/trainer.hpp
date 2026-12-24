// app/trainer.hpp — a real trainer through Dandyhorse (web only, ?session=): trainer.cpp
#pragma once
namespace godot { class RidePort; }
namespace app::trainer {
bool on(); double cadence(), heart();   // -1: no reading
void step(godot::RidePort* r, double dt, double grade);   // each frame of a ride
}
