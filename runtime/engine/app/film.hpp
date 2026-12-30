#pragma once
// app/film.hpp — the ride as a film: every picture is the game a fixed slice of time further on, however long it took to draw (tools/tour-movie/tour-movie.ts and clock.ts, without a browser). runtime/tools/trailer.mjs drives it.
#include <map>
#include <string>
namespace godot { class RidePort; }
namespace app::film {
void init(std::map<std::string, std::string>& o);   // --film=<file or pipe>: raw RGBA pictures, --size each. --film-fps=30 --film-speed=1 --film-s=<seconds of the ride> --film-skip=<s, not filmed> --film-kmh=20 --film-hud; --tour=<id>, or --film-at=lat,lon[,bearing] --film-to=lat,lon
bool on(); bool between();                           // between: a step on the way to the next picture, nobody sees it
double before(godot::RidePort* r, double dt);       // each turn of the loop: how much time it gets
void after(godot::RidePort* r);                     // the picture is drawn: into the film when it is one
}
