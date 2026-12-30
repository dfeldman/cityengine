#pragma once
// app/measure.hpp — --measure=40: a hands-off ride on one fixed route in real time, a line a second in the log, a picture, the end (tools/phone.sh, IOS.md)
#include <map>
#include <string>
namespace godot { class RidePort; }
namespace app::measure {
void init(const std::map<std::string, std::string>& o); bool on(); void say(const char* fmt, ...); void stillInit(const std::map<std::string, std::string>& o); bool stillOn(); int extra(); bool stillStep(godot::RidePort* r, double dist);   /* still.cpp */ void step(godot::RidePort* r, double dt, double stepMs);
}
