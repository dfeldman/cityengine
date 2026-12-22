#pragma once
// app/sound.hpp — ui/sfx.ts: a handful of short quiet cues, synthesised, no files. They mark a moment and do not score the ride (the owner plays his own music over it). Setting `sound` 0 silences them.
namespace app::sound {
void chime(int stars);   // a drop-off: more notes for more stars
void pickup(); void bump(); void spoiled(); void levelUp();
void step(double bumpSeq);   // once a frame: bumps are told by their count
long played(); float level();   // for the tests: the cues so far, and the loudest sample they made
}
