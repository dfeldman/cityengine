#pragma once
// app/map/map.hpp — the full-screen city map: pan, zoom, labels, search, go-to. Knows nothing of the 3D scene; the shell feeds it input and the rider, and asks it what was chosen.
#include <cstdint>
#include <string>
#include <utility>
#include <vector>
namespace app::map {
// city metres: x east, z north (geo::Projection); heading in radians clockwise from north, as RidePort's (dx = sin h, dz = cos h)
struct Rider { bool valid = false; double x = 0, z = 0, heading = 0; std::vector<std::pair<double, double>> route; bool haveDest = false; double destX = 0, destZ = 0; std::string destName; };
struct Goto { bool valid = false; double x = 0, z = 0; double lat = 0, lon = 0; std::string name; bool jump = false; };   // jump: be put there; else ride there
void start(const std::string& repoRoot, const std::string& city);   // cheap: loading runs on its own thread, through geo::datafs
bool isOpen(); void open(bool on);   // the map may close itself (Esc, the close button, "Go here"): poll isOpen()
// input in framebuffer pixels, only sent while open. Each returns true when it was used. button: 0 left, 1 right, 2 middle.
bool mouse(int button, bool down, float x, float y); bool move(float x, float y); bool wheel(float dy, float x, float y); bool pinch(float scale, float cx, float cy, float dx, float dy); bool key(int k, bool down, int mods = 0) /* mods: 1 cmd or ctrl, 2 shift, 4 alt */; bool text(uint32_t codepoint);
void paste(const std::string& s);   // the shell's clipboard-pasted event
std::string queryText(); std::string takeCopy();             // "" or the text the shell must put on the clipboard (once)
void draw(int w, int h, float dpi, double dt, const Rider& r);      // through eng::draw2D
Goto takeGoto();                    // the place the user chose, once
std::string coordsText(double x, double z);   // "48.854774, 2.362375", what Maps and Street View read ("" until the city's origin is known)
bool parseCoords(const std::string& s, double& lat, double& lon); bool toCity(double lat, double lon, double& x, double& z);
// for tests and the development overlay
struct MapStats { bool ready = false, busy = true; size_t bytes = 0, verts = 0, places = 0; double buildMs = 0, loadMs = 0; int atlasResets = 0; };
MapStats mapStats(); void view(double x, double z, double pxPerMetre);
}
