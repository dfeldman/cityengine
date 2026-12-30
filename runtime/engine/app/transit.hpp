#pragma once
// app/transit.hpp — riding aboard (B), ferries and the Metro (T): the keys, the pills and the card over geo/game/transit_loop.hpp (game.ts:2684-2990, :3960-4030, ui/hud.ts)
#include <string>
namespace godot { class RidePort; }
namespace app {
void transitInit(godot::RidePort* r, bool transit, bool travel);   // the switches: settings "transit" and "travel", --without=transit,travel
void transitStep(double dt); bool transitKey(int key);
std::string transitState(); void transitSay(); bool transitStuck();                     // for the scripted test; the RIDE-TRANSIT line at the end of a run
}
