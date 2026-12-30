#pragma once
// app/sound.hpp — ui/sfx.ts: a handful of short quiet cues, synthesised, no files. They mark a moment and do not score the ride (the owner plays his own music over it). Setting `sound` 0 silences them.
// The street (setting `sound.street`, off until the owner says otherwise), and over all of it `sound.all`: 0 gives the device back.
#include <string>
namespace godot { class RidePort; }
namespace app::sound {
void chime(int stars);   // a drop-off: more notes for more stars
void pickup(); void bump(); void spoiled(); void levelUp();
void step(godot::RidePort* r, double dt);   // once a frame
long played(); float level();   // for the tests: the cues so far, and the loudest sample they made
std::string report();   // the end of a test ride: what sounded and what it cost; closes the recording
}
