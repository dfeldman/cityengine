#pragma once
// engine/render.hpp — the renderer's face to the scene and the app
#include <atomic>
#include <cstdint>
#include <string>
#include <vector>
namespace godot { struct GpuTexture; struct MaterialGpu; struct GpuInstances; }
namespace eng {
struct Stats { int64_t frames = 0; double fps = 0; int draws = 0; int64_t prims = 0; std::atomic<int64_t> texBytes{0}, bufBytes{0}; double cpuMs = 0, listMs = 0; int missingShaders = 0, gpuErrors = 0; };
struct BufSplit { double shown = 0, idle = 0, inst = 0, packed = 0; int n = 0; }; BufSplit bufSplit(); std::string bufKinds();   // MB: meshes on the card drawn within 2 s, and not; instance lists; meshes packed off the card; how many
inline bool upFast = false; inline int upLate = 0;   // the loading screen is up: more meshes a picture may go to the card; meshes the last picture had no time for
extern Stats stats; extern float dbg[12];   // dbg: measuring switches, the script's "dbg i v" (render.cpp)
std::string userDir();    // settings, packs, caches: ENGINE_USER_DIR in the environment, else the system's place (userHome)
std::string userHome();
// any thread: the handles go to a queue the main thread empties
void freeTexture(godot::GpuTexture*); void freeMaterial(godot::MaterialGpu*); void freeInstances(godot::GpuInstances*);
struct Hud;
bool renderInit(const std::string& bundle, bool headless);   // the shader bundle of this backend
void renderFrame(int fbW, int fbH, double time);             // the scene's current camera into the swapchain
extern bool drawAside;   // the next frames go into a texture instead of the window, so that capture() can read them (a phone has no other way)
extern int upscaler;   // 0: graded at full size, straight from the small picture; 1: graded small, then stretched; 2: graded small, then MetalFX
struct ShaderUse { int id, draws; int64_t prims; std::string key; }; extern bool shadersWanted; extern std::vector<ShaderUse> shadersShown;   // of the next frame, once (app/still.cpp)
bool capture(const std::string& png);                        // the last finished frame (GPU readback)
bool grab(std::vector<uint8_t>& rgba, int& w, int& h);      // the same, as bytes
void clockHold(); void clockStep(double s); double wallS();  // Time's clock taken over: it moves by clockStep alone (budgets read the steady clock themselves). wallS: the true one
void renderShutdown(); int reloadShaders();                  // development: bakes and swaps in what changed on disk; how many
bool astcOk(); bool bcOk(); bool matsReady(); int shadersLate(); extern bool pipesAside;   // shaders the browser is still compiling
 inline std::atomic<int> quiet{0};   // for work that holds the page: 1 the bike stands, 2 for some seconds, or a map, a menu, the loading screen is up
 inline std::atomic<bool> streetUp{false};   // matsReady: the scanned surfaces are on the card
}  // namespace eng
#include <vector>
namespace eng {
constexpr int HUD_SLOTS = 6;   // four of the ride's, a note, the development panel
void hudImage(int slot, int w, int h, const std::vector<uint8_t>& rgba); void hudPlace(int slot, int x, int y, bool on);   // framebuffer pixels, top left
}

#include <cstdint>
namespace godot { template <class T> class Ref; class Texture2D; }
namespace eng {
/** 2D over the finished frame: framebuffer pixels, origin top left, y down, drawn in call order. Call each frame between app::step and the end of it; the list empties itself after the frame. */
struct Vert2D { float x, y, z = 0; uint8_t rgba[4]; float u = 0, v = 0; };   // display colours, straight alpha
struct Clip2D { int x = 0, y = 0, w = 0, h = 0; };                          // w = 0: no clipping
void draw2D(const std::vector<Vert2D>& triangles, godot::Texture2D* tex = nullptr, Clip2D clip = {});   // tex null: plain colour. The caller keeps tex alive over the frame
void cover3D(bool on);   // a full-screen page is up: the 3D passes are skipped
}
