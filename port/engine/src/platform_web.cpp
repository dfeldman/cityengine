// engine/platform_web.cpp — the browser: WebGL2 through sokol_app, loose files over HTTP (geo/datafs.hpp's fetch hook)
#include <emscripten.h>
#include <emscripten/html5.h>
#include <emscripten/threading.h>
#include <GLES3/gl3.h>
#include <map>
#include <sstream>
#include <string>
#include <vector>
#include "app.hpp"
#include "platform.hpp"
#include "render.hpp"
#include "datafs.hpp"
#define SOKOL_IMPL
#define SOKOL_GLES3
#define SOKOL_NO_ENTRY
#include "sokol_app.h"
#include "sokol_gfx.h"
#include "sokol_glue.h"
#include "sokol_log.h"
static bool window = true, clip01 = false, grabFrame = false;
bool platformOffscreen() { return false; }
void platformPool(const std::function<void()>& f) { f(); }
sg_environment platformEnvironment() { return sglue_environment(); }
bool platformSwapchain(sg_swapchain& s) { s = sglue_swapchain(); return true; }
int platformSamples(int n) { return n; }
bool platformClipZeroOne() { return clip01; }
const char* platformSlang() { return "glsl300es"; }
bool platformCanBake() { return false; }
std::string eng::userHome() { return "/user"; }
EM_JS(int, web_clip, (), { const e = GLctx.getExtension("EXT_clip_control"); if (!e) return 0; e.clipControlEXT(e.LOWER_LEFT_EXT, e.ZERO_TO_ONE_EXT); return 1; });
void platformReady() { clip01 = web_clip() != 0; if (!clip01) std::fprintf(stderr, "engine: no EXT_clip_control, distant depth is coarse\n"); }   // (reverse-Z needs z in 0..w: -w..w throws the float's precision away)

// A synchronous request: datafs callers block, as they do on a disk. A worker takes an ArrayBuffer; the page's own thread may not set responseType, so there the bytes come as text.
EM_JS_DEPS(web_deps, "$UTF8ToString,$FS");
EM_JS(double, web_get, (const char* key), {
  const url = "data/" + UTF8ToString(key).split("/").map(encodeURIComponent).join("/"), page = typeof document !== "undefined";
  for (let n = 0; n < 4; n++) {
    try {
      const x = new XMLHttpRequest(); x.open("GET", url, false); if (page) x.overrideMimeType("text/plain; charset=x-user-defined"); else x.responseType = "arraybuffer"; x.send();
      if (x.status === 404 || x.status === 403) return -1;
      if (x.status === 200) { if (page) { const t = x.responseText, b = new Uint8Array(t.length); for (let i = 0; i < t.length; i++) b[i] = t.charCodeAt(i) & 255; globalThis.webGot = b; } else globalThis.webGot = new Uint8Array(x.response); return globalThis.webGot.length; }
    } catch (e) { }
    if (!page) Atomics.wait(new Int32Array(new SharedArrayBuffer(4)), 0, 0, 250 << n);
  }
  err("engine: gave up on " + url); return -1;
});
EM_JS(void, web_take, (char* to), { HEAPU8.set(globalThis.webGot, to >>> 0); globalThis.webGot = null; });
static bool webFetch(const std::string& key, std::string& out) { const double n = web_get(key.c_str()); if (n < 0) return false; out.resize((size_t)n); web_take(&out[0]); return true; }
static bool onHide(int, const EmscriptenVisibilityChangeEvent* e, void*) { if (e->hidden) app::saveNow(); return false; }
void platformFiles() { emscripten_set_visibilitychange_callback(nullptr, false, onHide); std::string t; if (!webFetch("port/build/web/index.txt", t)) std::fprintf(stderr, "engine: no file index\n"); geo::datafs::setFetch(webFetch, t); }

// Textures a run encoded (tex_compress.h) go to the development server, which keeps them in port/build/texweb/<bc|astc>/; the next run, and a published build, read them there.
static std::string texKey(const std::string& k) { return std::string("port/build/texweb/") + (eng::astcOk() ? "astc/" : "bc/") + k; }
EM_JS(void, web_put, (const char* key, const char* p, double n), { const x = new XMLHttpRequest(); try { x.open("POST", "data/" + UTF8ToString(key), false); x.send(HEAPU8.slice(p >>> 0, (p >>> 0) + n)); } catch (e) { } });
void platformPutShader(const std::string& k, const std::string& code) { web_put(("port/engine/shaders/variants/" + k + ".gdshader").c_str(), code.data(), (double)code.size()); }
namespace tc { bool webTexRead(const std::string& k, std::string& out) { return webFetch(texKey(k), out); } void webTexWrite(const std::string& k, const std::string& b) { static const bool put = std::getenv("ENGINE_PUT_TEX") != nullptr; if (put) web_put(texKey(k).c_str(), b.data(), (double)b.size()); } }

void platformLevels(sg_image img, int a, int b) { const sg_gl_image_info i = sg_gl_query_image_info(img); glBindTexture(GL_TEXTURE_2D, i.tex[i.active_slot]); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_BASE_LEVEL, a); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, b); glBindTexture(GL_TEXTURE_2D, 0); sg_reset_state_cache(); }
void platformCopyLevel(sg_image from, sg_image to, int level, int w, int h) {
  const sg_gl_image_info a = sg_gl_query_image_info(from), b = sg_gl_query_image_info(to); static GLuint f = 0; if (!f) glGenFramebuffers(1, &f); glBindFramebuffer(GL_FRAMEBUFFER, f); glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, a.tex[a.active_slot], 0);
  glBindTexture(GL_TEXTURE_2D, b.tex[b.active_slot]); glCopyTexSubImage2D(GL_TEXTURE_2D, level, 0, 0, 0, 0, w, h); glBindTexture(GL_TEXTURE_2D, 0); glBindFramebuffer(GL_FRAMEBUFFER, 0); sg_reset_state_cache();
}
bool platformRead(sg_image img, int w, int h, uint8_t* out) {
  GLuint f = 0; if (img.id) { const sg_gl_image_info i = sg_gl_query_image_info(img); glGenFramebuffers(1, &f); glBindFramebuffer(GL_FRAMEBUFFER, f); glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, i.tex[i.active_slot], 0); } else glBindFramebuffer(GL_FRAMEBUFFER, 0);
  const bool ok = glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE; if (ok) { glPixelStorei(GL_PACK_ALIGNMENT, 1); glReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, out); }
  glBindFramebuffer(GL_FRAMEBUFFER, 0); if (f) glDeleteFramebuffers(1, &f); sg_reset_state_cache(); if (!ok) return false;
  const size_t row = (size_t)w * 4; std::vector<uint8_t> t(row); for (int y = 0; y < h / 2; y++) { uint8_t *a = out + row * (size_t)y, *b = out + row * (size_t)(h - 1 - y); std::memcpy(t.data(), a, row); std::memcpy(a, b, row); std::memcpy(b, t.data(), row); }
  return true;
}
EM_JS(void, web_saved, (const char* p), { const f = UTF8ToString(p); fetch("shot/" + encodeURIComponent(f.split("/").pop()), { method: "POST", body: FS.readFile(f) }).catch(() => {}); FS.unlink(f); });
// /user is IndexedDB (web/shell.html mounts and fills it before main): one sync at a time, and one more when something changed meanwhile
EM_JS(void, web_sync, (), { const s = Module.userSync ??= { busy: false, again: false }; if (s.busy) { s.again = true; return; } s.busy = true; FS.syncfs(false, e => { s.busy = false; if (e) err("settings: not kept: " + e); if (s.again) { s.again = false; _web_sync_again(); } }); });
extern "C" EMSCRIPTEN_KEEPALIVE void web_sync_again() { web_sync(); }
void platformAudioMix() {}
void platformSync() { web_sync(); }
void platformSaved(const std::string& f) { web_saved(f.c_str()); }   // a shot goes to the development server
static bool platformHidden() { return false; }   // (a hidden page gets no frames at all)
#include "window.inl"
