// engine/render_null.cpp — no GPU: the headless test build
#include "engine/gd.hpp"
#include "render.hpp"
namespace eng {
Stats stats; std::string userHome() { return "/tmp"; }
void freeTexture(godot::GpuTexture*) {} void freeMaterial(godot::MaterialGpu*) {} void freeInstances(godot::GpuInstances*) {}
bool renderInit(const std::string&, bool) { return true; } void renderFrame(int, int, double) {} bool capture(const std::string&) { return false; } void renderShutdown() {}
bool matsReady() { return true; } int shadersLate() { return 0; } bool astcOk() { return true; } bool bcOk() { return true; }
void hudImage(int, int, int, const std::vector<uint8_t>&) {} void hudPlace(int, int, int, bool) {} void draw2D(const std::vector<Vert2D>&, godot::Texture2D*, Clip2D) {} void cover3D(bool) {}
}
namespace godot { Texture2D::~Texture2D() {} void Texture2DArray::update_layer(const Ref<Image>&, int) {} }
void platformAudioMix() {}
