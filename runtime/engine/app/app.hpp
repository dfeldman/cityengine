#pragma once
// app/app.hpp — the game shell (what main.gd, hud.gd and fly_camera.gd are in the Godot build)
#include <algorithm>
#include <functional>
#include <initializer_list>
#include <string>
#include <vector>
#include "engine/gd.hpp"
namespace godot { class RidePort; }
namespace app {
void say(const char* fmt, std::initializer_list<godot::Variant> a);
void sayMemt(const godot::Dictionary& s); void sayBuilt(const godot::Dictionary& s);
void sayRide(const godot::Dictionary& s, bool bad, double wall0, double gpuSum, double gpuMax, double cpuSum, double n);
double now();   // seconds since the start
enum Mode { WINDOW, OFFSCREEN, HEADLESS };   // offscreen: the GPU without a window (shots, performance runs)
struct Args { Mode mode = WINDOW; int w = 1280, h = 800; bool sized = false, test = false, uncap = false; float dpi = 1; double cap = 0; int sweepFrom = 0; int safe[4] = {}; std::string bundle; };
Args& args();
inline float textH() { return std::min((float)args().h, args().w * 0.625f); }   // what text is sized by: the height, or less of it on an upright phone
void start(int argc, char** argv);    // parse, build the nodes, start the ride or the static build
bool step(double dt);                 // one frame before the render: false = quit (exitCode())
void rendered();                      // after the render: shots
int exitCode(); void stop(); void saveNow();   // saveNow: the settings and the place, before the system may end the game
struct Key { enum { W, A, S, D, Q, E, SHIFT, N }; }; void key(int k, bool down); void look(float dx, float dy); void tap(char c);   // input
// tools.cpp: the ride's keys (sokol key codes; true = used), the development panel, notes, places
bool rideKey(int key, bool down, int mods);   // mods: 1 cmd or ctrl, 2 shift, 4 alt; the map gets repeats too
 void touchTap(float u); bool lookDrag(float dx, float dy, bool move); bool lookZoom(float k); void pasted(const std::string& s); bool goTo(double lat, double lon); void note(const std::string& s);
void setClipboard(std::function<void(const std::string&)> f); void loadingStep(godot::RidePort* r, double dt); void loadingDraw(); bool loadingUp();   // loading.cpp
void toolsInit(godot::RidePort* r, bool dev); void toolsStep(double dt); std::string toolsState(); bool mapOn(); bool mapInput(int kind, float x, float y, float a = 0, float b = 0, float c = 0); void frameTimes(double dt, double stepMs, bool measure); void sayFrames();
// hud.cpp: the display; hudTop, hudFoot, hudLow: how much of the top left, of the bottom and of the bottom left it took last frame (what stacks over or under it asks); hudExitEdge: the nth exit of the junction on show, 0 none
void who(godot::RidePort* r, const std::string& spec); void followNamed(const std::string& word, int n); void followStep(godot::RidePort* r);   // find.cpp: what is drawn near by, and a camera that stays on it
void whoStep(const std::string& spec); void goStep(double x, double z);
void studioStep(const std::string& spec); void clockTo(double s);
bool look(const std::string& spec);   // "x=1 z=2 bearing=90 dist=30 up=6 aim=5 fov=50": the picture's camera ("off": the ride's again)
void ridesRelease(); bool backHeld(); void pad(double bars, double brake); bool padRides(), padMenus();   // free rider: held values
void effort(double watts);   // the effort outright (a pad's trigger)
void speedLines(double dt, double v);   // speedlines.cpp
void hudDraw(godot::RidePort* r, double dt, bool show); void hudOff(); bool hudNote(const std::string& s); float hudTop(); float hudFoot(); float hudLow(); double hudExitEdge(int n);
// app.cpp: a new ride inside the running game (the same city: ""), from the next frame on; couch or trainer, now and kept
void restartRide(const std::string& city); std::string playMode(); void setPlayMode(const std::string& mode); void openMap(bool search); void openSettings(); void touchHold(float u, bool down);
bool hidden(); void setHidden(bool on); void hudHint(bool on); void hudWake();   // K; hudWake: a finger asks for the way back
}
