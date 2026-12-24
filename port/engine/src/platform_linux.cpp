// engine/platform_linux.cpp — Linux without a window (a server): OpenGL 4.6 on an EGL device, no X and no Wayland. Pictures by tools/ml1-live.py.
// ENGINE_GPU=<n>: that EGL device (default: the first of NVIDIA's); ENGINE_SOFT=1 lets a software renderer do.
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <sys/stat.h>
#include <unistd.h>
#include <vector>
#include "app.hpp"
#include "platform.hpp"
#include "render.hpp"
#include "avatarkit/assets.hpp"
#include "datafs.hpp"
#define SOKOL_GFX_IMPL
#define SOKOL_LOG_IMPL
#define SOKOL_GLCORE   // (not ES: its sokol has no views of single mip levels, which the sky needs)
#define SOKOL_NO_ENTRY
#include "sokol_app.h"   // the events' types alone: nothing of its Linux half is built
#include "sokol_gfx.h"
#include "sokol_log.h"
static bool window = false, clip01 = false, grabFrame = false;
// ENGINE_KITS=<folder with assetkit/ and avatarkit/>: the two kits, which the port looks for in their author's home. Before anything reads a file
static const bool kits = [] {
  const char* e = std::getenv("ENGINE_KITS"); if (!e || !*e) return false; const std::string k = e; setenv("ASSETKIT_DIR", (k + "/assetkit").c_str(), 0); setenv("ASSETKIT", (k + "/assetkit/public").c_str(), 0);
  geo::avatarkit::assetRootRef() = k + "/avatarkit/public/mh/"; geo::avatarkit::mhBaseRef() = k + "/avatarkit/src/body/mhbase.json"; geo::datafs::state().aliases.push_back({k + "/avatarkit", "kits/avatarkit"}); return true;
}();
// what window.inl asks of a window
extern "C" {
double sapp_frame_duration(void) { return 1 / 60.0; } int sapp_width(void) { return app::args().w; } int sapp_height(void) { return app::args().h; } float sapp_dpi_scale(void) { return 1; }
void sapp_lock_mouse(bool) {} bool sapp_mouse_locked(void) { return false; } void sapp_toggle_fullscreen(void) {} void sapp_quit(void) {} const char* sapp_get_clipboard_string(void) { return ""; } void sapp_set_clipboard_string(const char*) {}
void sapp_run(const sapp_desc*) { std::fputs("engine: no windows in the Linux build: --offscreen or --headless\n", stderr); std::exit(1); }
}
static const char* glText(GLenum e) { const char* s = (const char*)glGetString(e); return s ? s : ""; }
bool platformOffscreen() {
  // (Mesa's vendor library would try the machine's cards too, and complain of their rights)
  constexpr const char* NV = "/usr/share/glvnd/egl_vendor.d/10_nvidia.json"; const bool soft = std::getenv("ENGINE_SOFT") != nullptr; if (!soft && access(NV, R_OK) == 0) setenv("__EGL_VENDOR_LIBRARY_FILENAMES", NV, 0);
  setenv("__GL_THREADED_OPTIMIZATIONS", "0", 0); setenv("__GL_YIELD", "USLEEP", 0);   // (the driver's own thread and its waiting took a core each)
  auto devices = (PFNEGLQUERYDEVICESEXTPROC)eglGetProcAddress("eglQueryDevicesEXT"); auto display = (PFNEGLGETPLATFORMDISPLAYEXTPROC)eglGetProcAddress("eglGetPlatformDisplayEXT"); if (!devices || !display) { std::fputs("engine: EGL without devices\n", stderr); return false; }
  EGLDeviceEXT d[16]; EGLint n = 0; devices(16, d, &n); const char* want = std::getenv("ENGINE_GPU");
  for (int i = 0; i < n; i++) {
    if (want && std::atoi(want) != i) continue; EGLDisplay y = display(EGL_PLATFORM_DEVICE_EXT, d[i], nullptr); EGLint a, b; if (y == EGL_NO_DISPLAY || !eglInitialize(y, &a, &b) || !eglBindAPI(EGL_OPENGL_API)) continue;
    const EGLint ca[] = {EGL_RENDERABLE_TYPE, EGL_OPENGL_BIT, EGL_SURFACE_TYPE, EGL_DONT_CARE, EGL_NONE}, at[] = {EGL_CONTEXT_MAJOR_VERSION, 4, EGL_CONTEXT_MINOR_VERSION, 5, EGL_CONTEXT_OPENGL_PROFILE_MASK, EGL_CONTEXT_OPENGL_CORE_PROFILE_BIT, EGL_NONE}; EGLConfig c = nullptr; EGLint k = 0; eglChooseConfig(y, ca, &c, 1, &k);
    EGLContext x = eglCreateContext(y, k ? c : EGL_NO_CONFIG_KHR, EGL_NO_CONTEXT, at); if (x == EGL_NO_CONTEXT || !eglMakeCurrent(y, EGL_NO_SURFACE, EGL_NO_SURFACE, x)) continue;
    const std::string r = glText(GL_RENDERER); std::printf("engine: GPU %d: %s | %s\n", i, r.c_str(), glText(GL_VERSION)); if (!soft && r.find("llvmpipe") != std::string::npos) { std::fputs("engine: that is software (ENGINE_SOFT=1 allows it)\n", stderr); continue; } return true;
  }
  std::fprintf(stderr, "engine: no usable GPU among %d EGL devices\n", n); return false;
}
void platformPool(const std::function<void()>& f) { f(); }
sg_environment platformEnvironment() { sg_environment e{}; e.defaults.color_format = SG_PIXELFORMAT_RGBA8; e.defaults.depth_format = SG_PIXELFORMAT_NONE; e.defaults.sample_count = 1; return e; }
bool platformSwapchain(sg_swapchain&) { return false; }
int platformSamples(int n) { GLint m = 4; glGetIntegerv(GL_MAX_SAMPLES, &m); return n > m ? m : n; }
bool platformClipZeroOne() { return clip01; }
const char* platformSlang() { return "glsl430"; }
bool platformCanBake() { return std::getenv("ENGINE_NO_BAKE") == nullptr; }
std::string eng::userHome() { const char* h = std::getenv("HOME"); const std::string d = std::string(h ? h : "/tmp") + "/.cityride"; mkdir(d.c_str(), 0755); return d; }
void platformReady() { glClipControl(GL_LOWER_LEFT, GL_ZERO_TO_ONE); clip01 = true; }   // reverse-Z needs z in 0..w (platform_web.cpp)
bool platformBufferRead(sg_buffer b, void* out, size_t n) { const sg_gl_buffer_info i = sg_gl_query_buffer_info(b); const GLuint id = i.buf[i.active_slot]; if (!id) return false; if (n) { glBindBuffer(GL_COPY_READ_BUFFER, id); glGetBufferSubData(GL_COPY_READ_BUFFER, 0, (GLsizeiptr)n, out); glBindBuffer(GL_COPY_READ_BUFFER, 0); } return true; }
bool platformRead(sg_image img, int w, int h, uint8_t* out) {
  if (!img.id) return false; GLuint f = 0; const sg_gl_image_info i = sg_gl_query_image_info(img); glGenFramebuffers(1, &f); glBindFramebuffer(GL_FRAMEBUFFER, f); glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, i.tex[i.active_slot], 0);
  const bool ok = glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE; if (ok) { glPixelStorei(GL_PACK_ALIGNMENT, 1); glReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, out); }
  glBindFramebuffer(GL_FRAMEBUFFER, 0); glDeleteFramebuffers(1, &f); sg_reset_state_cache(); if (!ok) return false;
  const size_t row = (size_t)w * 4; std::vector<uint8_t> t(row); for (int y = 0; y < h / 2; y++) { uint8_t *a = out + row * (size_t)y, *b = out + row * (size_t)(h - 1 - y); std::memcpy(t.data(), a, row); std::memcpy(a, b, row); std::memcpy(b, t.data(), row); }
  return true;
}
void platformAudioMix() {}
static bool platformHidden() { return false; }
// ENGINE_GPUTIME=1: the graphics card's own time for a picture, every 60 pictures: the least (nobody else on the card then) and the middle one
void gpuTime(bool begin) {
  static const bool on = std::getenv("ENGINE_GPUTIME") != nullptr; if (!on) return; static GLuint q[8] = {}; static int64_t n = 0; static std::vector<double> v; if (!q[0]) glGenQueries(8, q);
  if (begin) { if (n >= 8) { GLuint64 t = 0; glGetQueryObjectui64v(q[n % 8], GL_QUERY_RESULT, &t); v.push_back(t / 1e6); } glBeginQuery(GL_TIME_ELAPSED, q[n % 8]); return; } glEndQuery(GL_TIME_ELAPSED); n++;
  if (v.size() >= 60) { std::sort(v.begin(), v.end()); const char* g = std::getenv("ENGINE_GRASS"); std::printf("GPUTIME least=%.2f middle=%.2f ms grass=%s\n", v[0], v[30], g ? g : "-"); std::fflush(stdout); v.clear(); }
}
#include "window.inl"
