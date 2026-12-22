#pragma once
// app/app.hpp — the game shell (what main.gd, hud.gd and fly_camera.gd are in the Godot build)
#include <initializer_list>
#include <string>
#include <vector>
#include "engine/gd.hpp"
namespace app {
void say(const char* fmt, std::initializer_list<godot::Variant> a);
void sayMemt(const godot::Dictionary& s); void sayBuilt(const godot::Dictionary& s);
void sayRide(const godot::Dictionary& s, bool bad, double wall0, double gpuSum, double gpuMax, double cpuSum, double n);
double now();   // seconds since the start
enum Mode { WINDOW, OFFSCREEN, HEADLESS };   // offscreen: the GPU without a window (shots, performance runs)
struct Args { Mode mode = WINDOW; int w = 1280, h = 800; bool sized = false; std::string bundle; };
Args& args();
void start(int argc, char** argv);    // parse, build the nodes, start the ride or the static build
bool step(double dt);                 // one frame before the render: false = quit (exitCode())
void rendered();                      // after the render: shots
int exitCode(); void stop();
struct Key { enum { W, A, S, D, Q, E, SHIFT, N }; }; void key(int k, bool down); void look(float dx, float dy); void tap(char c);   // input
void hudInit(int w, int h); void hudUpdate(const godot::Dictionary& s, double watts, int w, int h); void hudOff();
}
