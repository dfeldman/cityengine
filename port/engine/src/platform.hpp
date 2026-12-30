#pragma once
// engine/platform.hpp — what differs between Metal on Apple's systems (platform_apple.mm) and WebGL2 in a browser (platform_web.cpp)
#include <atomic>
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include "sokol_gfx.h"
struct sapp_event;
/** a window's life, as its owner wants it */
struct WindowCalls { void (*init)() = nullptr; void (*frame)() = nullptr; void (*cleanup)() = nullptr; void (*event)(const sapp_event*) = nullptr; int w = 0, h = 0; bool highDpi = true; const char* title = ""; };
void platformRun(const WindowCalls& c);   // the window's loop; in a browser it returns at once
namespace eng {
/** what the program tells the platform code, which knows nothing of it. `save`: the system may end us now. `cap`: pictures a second at most (0: the screen's), kept up to date each frame. w, h: the picture's size where there is no window */
struct Host { void (*save)() = [] {}; double cap = 0; int w = 1280, h = 800; };
Host& host();
}
bool platformHidden();                // covered, minimised or on another desktop
void platformGrab(bool on); bool platformGrabbing();   // this frame goes to a readable target, not the window
void platformBenchStart(); std::string platformBenchStop();   // the GPU's time a frame between the two, pass by pass (Metal; else "")
struct Pad { bool on = false; bool b[16] = {}; float x = 0, lt = 0, rt = 0; };   // b: the browser's standard numbering
Pad platformPad();
bool platformOffscreen();             // a GPU without a window
void platformPool(const std::function<void()>& f);   // one frame of a loop without a window
sg_environment platformEnvironment();
void platformReady();                 // after sg_setup
bool platformSwapchain(sg_swapchain& s);   // false: no window
bool platformClipZeroOne();           // clip z is 0..w
bool platformBufferRead(sg_buffer b, void* out, size_t n);   // a buffer that is never written again; false where it cannot be read
bool platformRead(sg_image img, int w, int h, uint8_t* rgba);   // of the last committed frame
int platformSamples(int n);            // the MSAA the GPU has for n: the simulator's has 4 but not 2
void platformAudioMix();              // the phone: beside the player's own music, silent with the ring switch
const char* platformSlang(); bool platformCanBake(); void platformLevels(sg_image img, int first, int last); void platformCopyLevel(sg_image from, sg_image to, int level, int w, int h); void platformPutShader(const std::string& key, const std::string& code);   // (the web: to serve.mjs, which writes it into shaders/variants)

struct Gauge { double gpuMs = 0, gpuWorst = 0, leftMB = 0, busyAll = 0; int64_t framesAll = 0; int shown = 0, uneven = 0; double metalMB = 0, heapMB = 0, heapHeldMB = 0; int frames = 0, heat = -1; std::string card; };   // whole frames of the GPU since the last read; what the system still grants (iOS); heat 0 cool .. 3 critical
void platformGauge(bool on, bool passes = false); std::string platformPasses(); bool platformUpscale(sg_image from, sg_image to, int w, int h, int W, int H);   /* shown, uneven: pictures that reached the screen since the last read, and how many of them stood another number of refreshes than the one before; busyAll, framesAll: since the start, never set back (busy: time in which the GPU did anything, overlaps counted once); passes: with the pass counters, their text since the last call; platformUpscale: MetalFX, false = there is none */ Gauge platformGaugeRead(bool keep = false); std::string platformDocs();   // app/measure.cpp; the phone's Documents folder (Mac: the user's folder)
/** a file over HTTP into `file`, on another thread. `done` last: the rest is final then. sha256 of the bytes on the disk, in hex. */
struct Download { std::atomic<bool> done{false}; std::atomic<int64_t> bytes{0}; std::string file, error, sha256; };
std::shared_ptr<Download> platformDownload(const std::string& url, const std::string& to);
#ifdef ENGINE_IOS
std::string platformShaders();        // the bundle inside the app
void platformSafe(int (&px)[4]);      // what the notch and the home bar take: top, left, bottom, right
#endif
#ifdef __EMSCRIPTEN__
void platformFiles();                 // before app::start: loose files over HTTP
void platformMap(const std::string& map);   // before anything of this map is read: which files it has
void platformSaved(const std::string& f);   // a picture was written
#endif
#if defined(__APPLE__)
#define ENGINE_PIPES_ASIDE 1
uint64_t platformPipelineStart(); bool platformPipelineDone(uint64_t k); void platformPipelineTake(uint64_t k);   // platform_apple.mm: the next sg_make_pipeline only begins; is it made; the next one takes it
#endif
#ifdef __EMSCRIPTEN__
uint64_t platformProgramStart(const char* vs, const char* fs); bool platformProgramDone(uint64_t k);   // platform_web.cpp: a shader compiled aside; 0: this browser cannot
#endif
