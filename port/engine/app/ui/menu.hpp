#pragma once
// app/ui/menu.hpp — the pause menu (src/ui/menu.ts) with the settings, the keys and the end-of-ride summary (src/ui/end-screen.ts); and what the interface takes of the input
#include <functional>
#include <string>
namespace godot { class RidePort; }
namespace app::menu {
void init(godot::RidePort* r);
void open(); void openKeys(); void openSettings(); void close(); bool isOpen(); void endRide();
bool key(int k, bool down);        // sokol's key codes; while it is open it takes every key
void draw(double dt);
void setTours(std::function<void()> choose);   // the tours' own page: until it is given, the entry is grey
std::string state();
bool pointer(int kind, float x, float y, float a = 0);   // ui::pointer, the menu first
}
