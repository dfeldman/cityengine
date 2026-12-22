#pragma once
// engine/render.hpp — the renderer's face to the scene and the app
#include <atomic>
#include <cstdint>
#include <string>
namespace godot { struct GpuTexture; struct MaterialGpu; struct GpuInstances; }
namespace eng {
struct Stats { int64_t frames = 0; double fps = 0; int draws = 0; int64_t prims = 0; std::atomic<int64_t> texBytes{0}, bufBytes{0}; double cpuMs = 0; int missingShaders = 0; };
extern Stats stats;
std::string userDir();
// any thread: the handles go to a queue the main thread empties
void freeTexture(godot::GpuTexture*); void freeMaterial(godot::MaterialGpu*); void freeInstances(godot::GpuInstances*);
struct Hud;
bool renderInit(const std::string& bundle, bool headless);   // the shader bundle of this backend
void renderFrame(int fbW, int fbH, double time);             // the scene's current camera into the swapchain
bool capture(const std::string& png);                        // the last finished frame (GPU readback)
void renderShutdown();
bool astcOk(); bool bcOk();
}  // namespace eng
#include <vector>
namespace eng {
constexpr int HUD_SLOTS = 4;
void hudImage(int slot, int w, int h, const std::vector<uint8_t>& rgba); void hudPlace(int slot, int x, int y, bool on);   // framebuffer pixels, top left
}
