#pragma once
// app/viewpoints.hpp — O: up a tower to look round, into the Camera Obscura, into Three Gems (game.ts:2998-3125, geo/game/viewpoints.hpp)
#include <string>
namespace godot { class RidePort; }
namespace app {
void viewInit(godot::RidePort* r, bool on);                        // the switch: setting "observe", --without=observe
void viewStep(double dt); bool viewKey(int key, bool down, int mods); bool viewOn(); void viewDown();
bool viewDrag(float dx, float dy, bool slide); bool viewZoom(float k); std::string viewState();
}
