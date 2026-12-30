// engine/platform_web.cpp — the browser: WebGL2 through sokol_app, loose files over HTTP (base/datafs.hpp's fetch hook)
#include <emscripten.h>
#include <emscripten/html5.h>
#include <emscripten/threading.h>
#include <GLES3/gl3.h>
#include <algorithm>
#include <map>
#include <mutex>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>
#include "platform.hpp"
#include "render.hpp"
#include "datafs.hpp"
#include <unordered_map>
#include <wasi/api.h>
#define SOKOL_IMPL
#define SOKOL_GLES3
#define SOKOL_NO_ENTRY
unsigned int webProgram(const char* vs, const char* fs);
#define SG_GL_PROGRAM(vs, fs) webProgram(vs, fs)
#include "sokol_app.h"
#include "sokol_gfx.h"
#include "mem_cap.hpp"
#include "sokol_glue.h"
#include "sokol_log.h"
// Shaders compiled aside: the browser does it on threads of its own, and the page asks from time to time (KHR_parallel_shader_compile). Asked at once, each stops the page for 0.1 to 1 s, and every thread that waits for the page with it.
EM_JS(int, web_parallel, (), { return GLctx.getExtension("KHR_parallel_shader_compile") ? 1 : 0; });
static std::unordered_map<uint64_t, GLuint>& programs() { static auto& m = *new std::unordered_map<uint64_t, GLuint>; return m; }
static uint64_t programKey(const char* vs, const char* fs) { uint64_t h = 1469598103934665603ull; for (const char* s : {vs, fs}) for (; *s; s++) { h ^= (unsigned char)*s; h *= 1099511628211ull; } return h; }
uint64_t platformProgramStart(const char* vs, const char* fs) {
  static const bool can = web_parallel() != 0; if (!can) return 0; const uint64_t k = programKey(vs, fs); if (programs().count(k)) return k;
  const GLuint p = glCreateProgram(); for (int i = 0; i < 2; i++) { const char* s = i ? fs : vs; const GLuint h = glCreateShader(i ? GL_FRAGMENT_SHADER : GL_VERTEX_SHADER); glShaderSource(h, 1, &s, nullptr); glCompileShader(h); glAttachShader(p, h); glDeleteShader(h); } glLinkProgram(p); programs()[k] = p; return k;
}
bool platformProgramDone(uint64_t k) { const auto it = programs().find(k); if (it == programs().end()) return true; GLint v = 1; glGetProgramiv(it->second, 0x91B1 /* COMPLETION_STATUS_KHR */, &v); return v != 0; }
unsigned int webProgram(const char* vs, const char* fs) { const auto it = programs().find(programKey(vs, fs)); if (it == programs().end()) return 0; const GLuint p = it->second; programs().erase(it); return p; }
// What the threads print goes to the console from where they are. By the library's own way each line waits for the page's thread (the build of the first tile: 11 of 16 s). Linked with --wrap=__wasi_fd_write.
EM_JS(void, web_say, (int err, const char* p), { const t = UTF8ToString(p); if (err) console.warn(t); else console.log(t); });
extern "C" { __wasi_errno_t __real___wasi_fd_write(__wasi_fd_t fd, const __wasi_ciovec_t* v, size_t n, __wasi_size_t* out);
__wasi_errno_t __wrap___wasi_fd_write(__wasi_fd_t fd, const __wasi_ciovec_t* v, size_t n, __wasi_size_t* out) {
  if (fd != 1 && fd != 2) return __real___wasi_fd_write(fd, v, n, out); static thread_local char line[2][1024]; static thread_local int at[2]; char* l = line[fd - 1]; int& a = at[fd - 1]; __wasi_size_t sum = 0;
  for (size_t i = 0; i < n; i++) { sum += v[i].buf_len; for (size_t k = 0; k < v[i].buf_len; k++) { const char c = (char)v[i].buf[k]; if (c != '\n') l[a++] = c; if (c == '\n' || a == 1023) { l[a] = 0; web_say(fd == 2, l); a = 0; } } } *out = sum; return 0; } }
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
EM_JS_DEPS(web_deps, "$UTF8ToString,$stringToUTF8,$FS");
extern "C" EMSCRIPTEN_KEEPALIVE void web_lost() { eng::host().save(); }   // the page (shell.html) calls it when the browser took the graphics away, then loads itself again
EM_JS(double, web_get, (const char* folder, const char* name), {
  const url = ((typeof document !== "undefined" && globalThis.rideBase) || "") + UTF8ToString(folder) + UTF8ToString(name).split("/").map(encodeURIComponent).join("/"), page = typeof document !== "undefined";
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
EM_JS(void, web_take, (char* to, int tiny), { HEAPU8.set(globalThis.webGot, to >>> 0); if (tiny && globalThis.webGot.buffer.transfer) globalThis.webGot.buffer.transfer(0); globalThis.webGot = null; });   // (Phone: the copy goes at once, not when this thread next collects its garbage: 100 to 200 MB in WebKit)
// A published copy (tools/web-pack.py, the bake's step `web`) keeps each file under the hash of its content, for ever; g/manifest.json, which the page has read before the program starts, says which lists tell the paths: `all`,
// and for a map `paths` and `tiles`. What no list has is not asked for. Without a manifest (engine/tools/serve.mjs) each file is asked for by its path.
static bool published = false;
EM_JS(int, web_published, (), { return globalThis.rideManifest ? 1 : 0; });
EM_JS(int, web_list, (const char* map, const char* which, char* to), { const m = globalThis.rideManifest, k = UTF8ToString(map), o = k ? m.maps[k] : m; stringToUTF8(o && o[UTF8ToString(which)] || "", to, 64); return HEAPU8[to >>> 0]; });
static bool webFetch(const std::string& name, std::string& out) { const double n = web_get(published ? "files/" : "data/", name.c_str()); if (n < 0) return false; out.resize((size_t)n); web_take(&out[0], geo::memcap::tiny); return true; }
static void listing(const std::string& map, const char* which) { char name[64]; std::string t; if (!web_list(map.c_str(), which, name) || !webFetch(name, t)) std::fprintf(stderr, "ERROR no list of files: %s %s\n", map.c_str(), which); geo::datafs::setListing(which, std::move(t)); }
static bool onHide(int, const EmscriptenVisibilityChangeEvent* e, void*) { if (e->hidden) eng::host().save(); return false; }
void platformFiles() {
  emscripten_set_visibilitychange_callback(nullptr, false, onHide); published = web_published() != 0; geo::datafs::setFetch(webFetch, published); if (published) { listing("", "all"); return; }
  std::string t; if (!webFetch("runtime/build/web/index.txt", t)) std::fprintf(stderr, "engine: no file index\n"); geo::datafs::setListing("all", std::move(t));
}
void platformMap(const std::string& map) { static std::string had; if (!published || map == had) return; had = map; for (const char* which : {"paths", "tiles"}) listing(map, which); }

// Textures a run encoded (tex_compress.h) go to the development server, which keeps them in runtime/build/texweb/<bc|astc>/; the next run, and a published build, read them there.
static std::string texKey(const std::string& k) { return std::string("runtime/build/texweb/") + (eng::astcOk() ? "astc/" : "bc/") + k; }
EM_JS(void, web_put, (const char* key, const char* p, double n), { const x = new XMLHttpRequest(); try { x.open("POST", "data/" + UTF8ToString(key), false); x.send(HEAPU8.slice(p >>> 0, (p >>> 0) + n)); } catch (e) { } });
void platformPutShader(const std::string& k, const std::string& code) { web_put(("runtime/engine/shaders/variants/" + k + ".gdshader").c_str(), code.data(), (double)code.size()); }
// Pictures packed ahead (the bake's step `web-textures`): texweb/index.txt has a line for each picture and way it is read, "NAME PATH|WAY". Kept as two hashes a line, 16 bytes.
static std::string packedName(const std::string& asked) {
  static std::vector<std::pair<uint64_t, uint64_t>> v; static std::once_flag once; auto hash = [](std::string_view s) { uint64_t h = 1469598103934665603ull; for (unsigned char c : s) { h ^= c; h *= 1099511628211ull; } return h; };
  std::call_once(once, [&] { const std::string f = "runtime/build/texweb/index.txt"; std::string t; if (!geo::datafs::exists(f) || !geo::datafs::read(f, t)) return; constexpr size_t NAME = 16;
    for (size_t a = 0; a < t.size();) { size_t e = t.find('\n', a); if (e == std::string::npos) e = t.size(); if (e > a + NAME && t[a + NAME] == ' ') v.push_back({hash(std::string_view(t).substr(a + NAME + 1, e - a - NAME - 1)), std::strtoull(t.substr(a, NAME).c_str(), nullptr, 16)}); a = e + 1; }
    v.shrink_to_fit(); std::sort(v.begin(), v.end()); });
  const uint64_t h = hash(asked); const auto i = std::lower_bound(v.begin(), v.end(), std::make_pair(h, (uint64_t)0)); if (i == v.end() || i->first != h) return ""; char b[24]; std::snprintf(b, sizeof b, "%016llx.tex", (unsigned long long)i->second); return b;
}
namespace tc { bool webTexRead(const std::string& k, std::string& out) { return geo::datafs::read(texKey(k), out); }
bool webTexPacked(const std::string& path, const std::string& way, std::string& out) { const std::string n = packedName(geo::datafs::keyOf(path) + "|" + way); return !n.empty() && webTexRead(n, out); }
 void webTexWrite(const std::string& k, const std::string& b) { static const bool put = std::getenv("ENGINE_PUT_TEX") != nullptr; if (put) web_put(texKey(k).c_str(), b.data(), (double)b.size()); } }

void platformLevels(sg_image img, int a, int b) { const sg_gl_image_info i = sg_gl_query_image_info(img); glBindTexture(GL_TEXTURE_2D, i.tex[i.active_slot]); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_BASE_LEVEL, a); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, b); glBindTexture(GL_TEXTURE_2D, 0); sg_reset_state_cache(); }
void platformCopyLevel(sg_image from, sg_image to, int level, int w, int h) {
  const sg_gl_image_info a = sg_gl_query_image_info(from), b = sg_gl_query_image_info(to); static GLuint f = 0; if (!f) glGenFramebuffers(1, &f); glBindFramebuffer(GL_FRAMEBUFFER, f); glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, a.tex[a.active_slot], 0);
  glBindTexture(GL_TEXTURE_2D, b.tex[b.active_slot]); glCopyTexSubImage2D(GL_TEXTURE_2D, level, 0, 0, 0, 0, w, h); glBindTexture(GL_TEXTURE_2D, 0); glBindFramebuffer(GL_FRAMEBUFFER, 0); sg_reset_state_cache();
}
EM_JS(int, web_buf, (int id, void* to, size_t n), { const g = GLctx, C = 0x8F36; try { g.bindBuffer(C, GL.buffers[id]); const b = new Uint8Array(n); g.getBufferSubData(C, 0, b); HEAPU8.set(b, to >>> 0); g.bindBuffer(C, null); return 1; } catch (e) { return 0; } });
bool platformBufferRead(sg_buffer b, void* out, size_t n) { if (!geo::memcap::tiny) return false; const sg_gl_buffer_info i = sg_gl_query_buffer_info(b); const int id = (int)i.buf[i.active_slot]; return id && (!n || web_buf(id, out, n)); }   // (Phone only: meshes nobody sees go off the card, idle.inl)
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
bool platformHidden() { return false; }   // (a hidden page gets no frames at all)
void platformBenchStart() {} std::string platformBenchStop() { return {}; }   // (no such clocks here)
#include "window.inl"
