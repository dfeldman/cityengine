// engine/platform_apple.mm — macOS / iOS: sokol_app's window, or a Metal device alone
#import <Metal/Metal.h>
#include <CommonCrypto/CommonDigest.h>
#include <TargetConditionals.h>
#if TARGET_OS_IPHONE
#include <os/proc.h>
#endif
#if TARGET_OS_IPHONE && !TARGET_OS_SIMULATOR
#import <MetalFX/MetalFX.h>
#endif
#include <cmath>
#include <cstring>
#import <QuartzCore/CAMetalLayer.h>
#include <malloc/malloc.h>
#include <map>
#include <utility>
#include <memory>
#include <mutex>
#include <sstream>
#include <string>
#include <vector>
#include "app.hpp"
#include "ui/menu.hpp"
#include "platform.hpp"
#include "render.hpp"
#include "../../geo/mem_cap.hpp"
#define SOKOL_IMPL   // (each header's implementation once: nothing below may include them again)
#define SOKOL_METAL
#define SOKOL_NO_ENTRY
static void passHook(MTLRenderPassDescriptor* d, const char* label, id<MTLCommandBuffer> c);
#define SOKOL_MTL_PASS_HOOK(d, label, c) passHook(d, label, c)
static void present(id<MTLCommandBuffer> c, id<CAMetalDrawable> d);
#define SOKOL_MTL_PRESENT(c, d) present(c, d)
#include "sokol_app.h"
#include "sokol_gfx.h"
#include "sokol_glue.h"
#include "sokol_log.h"
#include "sokol_audio.h"
#if TARGET_OS_OSX
// ---- the menu bar: what the keys do, where people look for it. An item's tag is the key it stands for (sokol's codes), 0 and below: see pick
@interface CityMenu : NSObject
- (void)pick:(NSMenuItem*)i;
@end
@implementation CityMenu
- (void)pick:(NSMenuItem*)i {
  if (i.tag == 0) app::openSettings(); else if (i.tag == -1) app::menu::openKeys(); else if (i.tag == -2) sapp_toggle_fullscreen(); else { app::rideKey((int)i.tag, true, 0); app::rideKey((int)i.tag, false, 0); }
}
@end
static void menuBar() {
  if (NSApp.mainMenu.numberOfItems) return; static CityMenu* to = [CityMenu new]; NSMenu* bar = [NSMenu new];
  auto menu = [&](NSString* title) { NSMenuItem* h = [NSMenuItem new]; NSMenu* m = [[NSMenu alloc] initWithTitle:title]; h.submenu = m; [bar addItem:h]; return m; };
  auto item = [&](NSMenu* m, NSString* title, NSInteger tag, NSString* key = @"") { NSMenuItem* i = [[NSMenuItem alloc] initWithTitle:title action:@selector(pick:) keyEquivalent:key]; i.target = to; i.tag = tag; [m addItem:i]; return i; };
  NSMenu* m = menu(@"City Ride"); item(m, @"Settings\u2026", 0, @","); item(m, @"Keys", -1); [m addItem:NSMenuItem.separatorItem]; [m addItemWithTitle:@"Hide City Ride" action:@selector(hide:) keyEquivalent:@"h"]; [m addItemWithTitle:@"Quit City Ride" action:@selector(terminate:) keyEquivalent:@"q"];
  m = menu(@"Ride"); item(m, @"Pause and Look Round   (Space)", SAPP_KEYCODE_SPACE); item(m, @"Next Camera   (H)", SAPP_KEYCODE_H); item(m, @"Turn Round   (U)", SAPP_KEYCODE_U); item(m, @"Fly Around   (V)", SAPP_KEYCODE_V); [m addItem:NSMenuItem.separatorItem]; item(m, @"Map   (M)", SAPP_KEYCODE_M); item(m, @"Search\u2026", SAPP_KEYCODE_G, @"f");
  m = menu(@"View"); item(m, @"Show or Hide the Display   (K)", SAPP_KEYCODE_K); item(m, @"Frame Rate and Figures   (F3)", SAPP_KEYCODE_F3); item(m, @"Full Screen", -2, @"f").keyEquivalentModifierMask = NSEventModifierFlagCommand | NSEventModifierFlagControl;
  NSApp.mainMenu = bar;
}
#endif
static id<MTLDevice> device; static bool window = false, grabFrame = false;   // grabFrame: this frame goes to a readable target, not the window (ENGINE_DO's shot)
bool platformOffscreen() { device = MTLCreateSystemDefaultDevice(); if (!device) std::fprintf(stderr, "engine: no Metal device\n"); return device != nil; }
void platformPool(const std::function<void()>& f) { @autoreleasepool { f(); } }
sg_environment platformEnvironment() { if (window) return sglue_environment(); sg_environment e{}; e.defaults.color_format = SG_PIXELFORMAT_RGBA8; e.defaults.depth_format = SG_PIXELFORMAT_NONE; e.defaults.sample_count = 1; e.metal.device = (__bridge const void*)device; return e; }
void platformReady() {
#if TARGET_OS_OSX
  if (window) menuBar();
#endif
}
/** covered, minimised or on another desktop: no drawable comes then, and asking for one stands a second */
static bool platformHidden() {
#if TARGET_OS_IPHONE
  return false;
#else
  NSWindow* w = (__bridge NSWindow*)sapp_macos_get_window(); return w && !(w.occlusionState & NSWindowOcclusionStateVisible);
#endif
}
static void notePresented(const void* drawable);
bool platformSwapchain(sg_swapchain& s) { if (!window || grabFrame || platformHidden()) return false; s = sglue_swapchain();
#if TARGET_OS_IPHONE && !TARGET_OS_SIMULATOR
  notePresented(s.metal.current_drawable);
#endif
  return true; }
int platformSamples(int n) { id<MTLDevice> d = (__bridge id<MTLDevice>)sg_mtl_device(); for (int k = n; k <= 4; k *= 2) if ([d supportsTextureSampleCount:(NSUInteger)k]) return k; return 1; }
// ---- the GPU's time, pass by pass (the script's "bench" step, window.inl): vertex and fragment stages from the timestamp counters, whole frames from the command buffers
struct PassTime { double v = 0, f = 0; int n = 0; }; static struct { std::mutex mu; std::map<std::string, PassTime> by; double gpu = 0, worst = 0, busy = 0, end = 0, shownAt = 0; int shown = 0, uneven = 0, stood = 0; int frames = 0; int64_t all = 0; } passTimes; static bool profOn = false, wholeOnly = false;   // wholeOnly: no counters (the measured ride)
static void passHook(MTLRenderPassDescriptor* d, const char* label, id<MTLCommandBuffer> c) {
  if (!profOn) return; constexpr int SLOTS = 4, MOST = 64; static id<MTLCounterSampleBuffer> sb[SLOTS]; static __unsafe_unretained id<MTLCommandBuffer> cur = nil; static int slot = 0; static std::shared_ptr<std::vector<std::string>> names; id<MTLDevice> dev = c.device; static double tick = 0;
  static const bool can = [&] { if (![dev supportsCounterSampling:MTLCounterSamplingPointAtStageBoundary]) return false; for (id<MTLCounterSet> q in dev.counterSets) if ([q.name isEqualToString:MTLCommonCounterSetTimestamp]) { for (auto& x : sb) { MTLCounterSampleBufferDescriptor* e = [MTLCounterSampleBufferDescriptor new]; e.counterSet = q; e.sampleCount = MOST * 4; e.storageMode = MTLStorageModeShared; x = [dev newCounterSampleBufferWithDescriptor:e error:nil]; if (!x) return false; } return true; } return false; }();
  if (can && !wholeOnly && !tick) { MTLTimestamp c0, g0, c1, g1; [dev sampleTimestamps:&c0 gpuTimestamp:&g0]; [NSThread sleepForTimeInterval:0.05]; [dev sampleTimestamps:&c1 gpuTimestamp:&g1]; tick = g1 > g0 ? (double)(c1 - c0) / (double)(g1 - g0) * 1e-6 : 1e-6; }   // ms a tick
  static uint32_t frame = 0; if (c != cur || frame != _sg.frame_index) { frame = _sg.frame_index; cur = c;   /* (the next buffer may lie at the same address) */ slot = (slot + 1) % SLOTS; names = std::make_shared<std::vector<std::string>>(); auto ns = names; id<MTLCounterSampleBuffer> b = can && !wholeOnly ? sb[slot] : nil;
    [c addCompletedHandler:^(id<MTLCommandBuffer> q) {
      std::lock_guard<std::mutex> g(passTimes.mu); passTimes.gpu += (q.GPUEndTime - q.GPUStartTime) * 1000; passTimes.frames++; passTimes.all++; passTimes.busy += std::max(0.0, q.GPUEndTime - std::max(q.GPUStartTime, passTimes.end)) * 1000; passTimes.end = std::max(passTimes.end, q.GPUEndTime); passTimes.worst = std::max(passTimes.worst, (q.GPUEndTime - q.GPUStartTime) * 1000); if (!b || ns->empty()) return; NSData* r = [b resolveCounterRange:NSMakeRange(0, ns->size() * 4)]; if (!r) return; const auto* t = (const MTLCounterResultTimestamp*)r.bytes;
      for (size_t i = 0; i < ns->size(); i++) { auto& o = passTimes.by[(*ns)[i]]; const auto dt = [&](size_t a) { const uint64_t x = t[i * 4 + a].timestamp, y = t[i * 4 + a + 1].timestamp; return x == MTLCounterErrorValue || y == MTLCounterErrorValue || y < x ? 0.0 : (double)(y - x) * tick; }; o.v += dt(0); o.f += dt(2); o.n++; } }]; }
  if (!can || wholeOnly || names->size() >= (size_t)MOST) return; const NSUInteger i = names->size() * 4; names->push_back(label ? label : "?"); MTLRenderPassSampleBufferAttachmentDescriptor* a = d.sampleBufferAttachments[0]; a.sampleBuffer = sb[slot]; a.startOfVertexSampleIndex = i; a.endOfVertexSampleIndex = i + 1; a.startOfFragmentSampleIndex = i + 2; a.endOfFragmentSampleIndex = i + 3;
}
/** under a cap of 30 every picture stands two refreshes: "the next one after the GPU is done" gives 1 and 3 by turns whenever the GPU's end lies near a refresh (seen on the phone) */
static void present(id<MTLCommandBuffer> c, id<CAMetalDrawable> d) { const double cap = TARGET_OS_SIMULATOR ? 0 : app::args().cap; if (cap > 0 && cap < 59) [c presentDrawable:d afterMinimumDuration:1 / cap - 0.004]; else [c presentDrawable:d]; }
/** when each picture really reached the screen: an even pace is what the eye sees, not the frame's own time */
static void notePresented(const void* p) {
#if !TARGET_OS_SIMULATOR   // (the simulator has no such time)
  if (!profOn || !p) return; [(__bridge id<CAMetalDrawable>)p addPresentedHandler:^(id<MTLDrawable> d) { const double t = d.presentedTime; if (t <= 0) return; std::lock_guard<std::mutex> g(passTimes.mu); const int n = (int)std::lround((t - passTimes.shownAt) * 60); passTimes.shownAt = t; passTimes.shown++; if (n != passTimes.stood) passTimes.uneven++; passTimes.stood = n; }];
#endif
}
void platformGauge(bool on, bool passes) {
  { std::lock_guard<std::mutex> g(passTimes.mu); passTimes.gpu = passTimes.worst = 0; passTimes.frames = 0; passTimes.by.clear(); } profOn = on; wholeOnly = on && !passes;
#if TARGET_OS_IPHONE
  UIApplication.sharedApplication.idleTimerDisabled = YES;
  static bool told = false; if (!std::exchange(told, true)) {
    [NSNotificationCenter.defaultCenter addObserverForName:UIApplicationDidReceiveMemoryWarningNotification object:nil queue:nil usingBlock:^(NSNotification*) { geo::memcap::warned = true; std::printf("PHONE-APP %.1f memory warning\n", app::now()); std::fflush(stdout); }];
    for (NSNotificationName n : {UISceneWillDeactivateNotification, UISceneDidActivateNotification, UISceneDidEnterBackgroundNotification, UISceneWillEnterForegroundNotification})   // what the system did to the game, in the ride's log: a soak once stood still and nothing said why
    [NSNotificationCenter.defaultCenter addObserverForName:n object:nil queue:nil usingBlock:^(NSNotification* q) { std::printf("PHONE-APP %.1f %s\n", app::now(), q.name.UTF8String); std::fflush(stdout); }];
  }
  if (const char* turn = std::getenv("GP_TURN"); on && turn) if (@available(iOS 16.0, *)) {   // a measured ride on its side with the phone lying flat: left or right (tools/phone.sh, TURN=)
    static bool once = false; if (UIWindow* w = (__bridge UIWindow*)sapp_ios_get_window(); w && !std::exchange(once, true)) { UIWindowSceneGeometryPreferencesIOS* p = [[UIWindowSceneGeometryPreferencesIOS alloc] initWithInterfaceOrientations:turn[0] == 'l' ? UIInterfaceOrientationMaskLandscapeLeft : UIInterfaceOrientationMaskLandscapeRight]; [w.windowScene requestGeometryUpdateWithPreferences:p errorHandler:^(NSError* e) { std::printf("PHONE-TURN %s\n", e.localizedDescription.UTF8String); }]; }
  }
#endif
}
Gauge platformGaugeRead(bool keep) {   // keep: the counts since the last read stay for the other reader
  Gauge g; { std::lock_guard<std::mutex> l(passTimes.mu); g.frames = passTimes.frames; g.gpuMs = passTimes.gpu / std::max(1, g.frames); g.gpuWorst = passTimes.worst; g.busyAll = passTimes.busy; g.framesAll = passTimes.all; g.shown = passTimes.shown; g.uneven = passTimes.uneven; if (!keep) { passTimes.shown = passTimes.uneven = 0; passTimes.gpu = passTimes.worst = 0; passTimes.frames = 0; } }
#if TARGET_OS_IPHONE
  g.leftMB = os_proc_available_memory() / 1048576.0;
#endif
  { malloc_statistics_t m; malloc_zone_statistics(nullptr, &m); g.heapMB = m.size_in_use / 1048576.0; g.heapHeldMB = m.size_allocated / 1048576.0; g.metalMB = ((__bridge id<MTLDevice>)sg_mtl_device()).currentAllocatedSize / 1048576.0; }
  g.heat = (int)NSProcessInfo.processInfo.thermalState; g.card = ((__bridge id<MTLDevice>)sg_mtl_device()).name.UTF8String ?: ""; return g;
}
std::string platformPasses() {   // vertex+fragment, ms a frame
  static int64_t from = 0; std::lock_guard<std::mutex> g(passTimes.mu); const double n = std::max<double>(1, (double)(passTimes.all - from)); from = passTimes.all; std::string s; char b[96]; for (auto& p : passTimes.by) { std::snprintf(b, sizeof b, "| %s %.2f+%.2f ", p.first.c_str(), p.second.v / n, p.second.f / n); s += b; } passTimes.by.clear(); return s;
}
#if TARGET_OS_IPHONE && !TARGET_OS_SIMULATOR
bool platformUpscale(sg_image from, sg_image to, int w, int h, int W, int H) {
  static id<MTLFXSpatialScaler> fx; static int was[4] = {}; const int is[4] = {w, h, W, H}; const sg_mtl_image_info a = sg_mtl_query_image_info(from), b = sg_mtl_query_image_info(to); id<MTLTexture> A = (__bridge id<MTLTexture>)a.tex[a.active_slot], B = (__bridge id<MTLTexture>)b.tex[b.active_slot]; id<MTLCommandBuffer> c = _sg.mtl.cmd_buffer; if (!A || !B || !c) return false;
  if (!fx || std::memcmp(was, is, sizeof was)) { std::memcpy(was, is, sizeof was); id<MTLDevice> d = (__bridge id<MTLDevice>)sg_mtl_device(); if (![MTLFXSpatialScalerDescriptor supportsDevice:d]) return false; MTLFXSpatialScalerDescriptor* q = [MTLFXSpatialScalerDescriptor new]; q.colorTextureFormat = A.pixelFormat; q.outputTextureFormat = B.pixelFormat; q.inputWidth = (NSUInteger)w; q.inputHeight = (NSUInteger)h; q.outputWidth = (NSUInteger)W; q.outputHeight = (NSUInteger)H; q.colorProcessingMode = MTLFXSpatialScalerColorProcessingModePerceptual; fx = [q newSpatialScalerWithDevice:d]; }
  if (!fx) return false; fx.colorTexture = A; fx.outputTexture = B; fx.inputContentWidth = (NSUInteger)w; fx.inputContentHeight = (NSUInteger)h; [fx encodeToCommandBuffer:c]; return true;
}
#else
bool platformUpscale(sg_image, sg_image, int, int, int, int) { return false; }
#endif
std::string platformDocs() {
#if TARGET_OS_IPHONE
  @autoreleasepool { return NSSearchPathForDirectoriesInDomains(NSDocumentDirectory, NSUserDomainMask, YES).firstObject.UTF8String ?: ""; }
#else
  return eng::userDir();
#endif
}
static void profStart() { std::lock_guard<std::mutex> g(passTimes.mu); passTimes.by.clear(); passTimes.gpu = 0; passTimes.frames = 0; profOn = true; }
static std::string profStop() {
  profOn = false; std::lock_guard<std::mutex> g(passTimes.mu); const double n = std::max(1, passTimes.frames); char b[96]; std::snprintf(b, sizeof b, "gpu=%.2f", passTimes.gpu / n); std::string s = b; for (auto& p : passTimes.by) { std::snprintf(b, sizeof b, " | %s %.2f+%.2f", p.first.c_str(), p.second.v / n, p.second.f / n); s += b; } return s;
}
bool platformClipZeroOne() { return true; }
bool platformBufferRead(sg_buffer b, void* out, size_t n) { const sg_mtl_buffer_info i = sg_mtl_query_buffer_info(b); id<MTLBuffer> m = (__bridge id<MTLBuffer>)i.buf[i.active_slot]; if (!m || m.storageMode == MTLStorageModePrivate || m.length < n) return false; std::memcpy(out, m.contents, n); return true; }
bool platformRead(sg_image img, int w, int h, uint8_t* out) {
  if (!img.id) return false;
  @autoreleasepool {
    const sg_mtl_image_info i = sg_mtl_query_image_info(img); id<MTLTexture> t = (__bridge id<MTLTexture>)i.tex[i.active_slot]; id<MTLCommandQueue> q = (__bridge id<MTLCommandQueue>)sg_mtl_command_queue(); if (!t || !q) return false;
    const NSUInteger row = (NSUInteger)w * 4; id<MTLBuffer> b = [t.device newBufferWithLength:row * (NSUInteger)h options:MTLResourceStorageModeShared]; id<MTLCommandBuffer> c = [q commandBuffer]; id<MTLBlitCommandEncoder> e = [c blitCommandEncoder];
    [e copyFromTexture:t sourceSlice:0 sourceLevel:0 sourceOrigin:MTLOriginMake(0, 0, 0) sourceSize:MTLSizeMake((NSUInteger)w, (NSUInteger)h, 1) toBuffer:b destinationOffset:0 destinationBytesPerRow:row destinationBytesPerImage:row * (NSUInteger)h]; [e endEncoding]; [c commit]; [c waitUntilCompleted]; std::memcpy(out, b.contents, row * (size_t)h); return true;
  }
}
#if TARGET_OS_SIMULATOR
const char* platformSlang() { return "metal_sim"; }
#elif TARGET_OS_IPHONE
const char* platformSlang() { return "metal_ios"; }
#else
const char* platformSlang() { return "metal_macos"; }
#endif
bool platformCanBake() { return !TARGET_OS_IPHONE && std::getenv("ENGINE_NO_BAKE") == nullptr; }
std::string eng::userHome() { @autoreleasepool { NSString* p = [NSSearchPathForDirectoriesInDomains(NSApplicationSupportDirectory, NSUserDomainMask, YES).firstObject stringByAppendingPathComponent:@"CityRide"]; [[NSFileManager defaultManager] createDirectoryAtPath:p withIntermediateDirectories:YES attributes:nil error:nil]; return p.UTF8String; } }

// ---- downloads: straight to the disk, hashed from there when complete ----
static std::string sha256Of(const std::string& f) {
  FILE* h = std::fopen(f.c_str(), "rb"); if (!h) return ""; CC_SHA256_CTX c; CC_SHA256_Init(&c); std::vector<uint8_t> b(1 << 20); size_t n; while ((n = std::fread(b.data(), 1, b.size(), h)) > 0) CC_SHA256_Update(&c, b.data(), (CC_LONG)n); std::fclose(h);
  uint8_t d[CC_SHA256_DIGEST_LENGTH]; CC_SHA256_Final(d, &c); std::string s; char t[3]; for (uint8_t x : d) { std::snprintf(t, sizeof t, "%02x", x); s += t; } return s;
}
@interface PackFetch : NSObject <NSURLSessionDataDelegate> { @public std::shared_ptr<Download> d; FILE* out; } @end
@implementation PackFetch
- (void)URLSession:(NSURLSession*)s dataTask:(NSURLSessionDataTask*)t didReceiveResponse:(NSURLResponse*)r completionHandler:(void (^)(NSURLSessionResponseDisposition))go {
  const long c = [r isKindOfClass:[NSHTTPURLResponse class]] ? (long)((NSHTTPURLResponse*)r).statusCode : 0; if (c != 200) d->error = "HTTP " + std::to_string(c); go(c == 200 ? NSURLSessionResponseAllow : NSURLSessionResponseCancel);
}
- (void)URLSession:(NSURLSession*)s dataTask:(NSURLSessionDataTask*)t didReceiveData:(NSData*)data {
  [data enumerateByteRangesUsingBlock:^(const void* p, NSRange r, BOOL* stop) { if (std::fwrite(p, 1, r.length, self->out) != r.length) { self->d->error = "the disk is full"; *stop = YES; [t cancel]; } else self->d->bytes += (int64_t)r.length; }];
}
- (void)URLSession:(NSURLSession*)s task:(NSURLSessionTask*)t didCompleteWithError:(NSError*)e {
  if (std::fclose(out) && d->error.empty()) d->error = "the disk is full"; if (e && d->error.empty()) d->error = e.localizedDescription.UTF8String; if (d->error.empty()) d->sha256 = sha256Of(d->file); d->done = true; [s finishTasksAndInvalidate];
}
@end
std::shared_ptr<Download> platformDownload(const std::string& url, const std::string& to) {
#if TARGET_OS_IPHONE
  { NSURL* folder = [NSURL fileURLWithPath:@(to.c_str())].URLByDeletingLastPathComponent; [folder setResourceValue:@YES forKey:NSURLIsExcludedFromBackupKey error:nil]; }   // (they can be fetched again)
#endif
  auto d = std::make_shared<Download>(); d->file = to; NSURL* u = [NSURL URLWithString:@(url.c_str())]; FILE* f = u ? std::fopen(to.c_str(), "wb") : nullptr; if (!f) { d->error = u ? "cannot write " + to : "not an address: " + url; d->done = true; return d; }
  PackFetch* p = [PackFetch new]; p->d = d; p->out = f; NSURLSessionConfiguration* c = NSURLSessionConfiguration.ephemeralSessionConfiguration; c.requestCachePolicy = NSURLRequestReloadIgnoringLocalCacheData; [[[NSURLSession sessionWithConfiguration:c delegate:p delegateQueue:nil] dataTaskWithURL:u] resume]; [p release]; return d;   // (no ARC here: the session holds it)
}
#if TARGET_OS_IPHONE
void platformAudioMix() { [[AVAudioSession sharedInstance] setCategory:AVAudioSessionCategoryAmbient withOptions:AVAudioSessionCategoryOptionMixWithOthers error:nil]; }
#else
void platformAudioMix() {}
#endif
#if TARGET_OS_IPHONE
std::string platformShaders() { @autoreleasepool { return [[NSBundle mainBundle] pathForResource:@(platformSlang()) ofType:@"json"].UTF8String ?: ""; } }
void platformSafe(int (&px)[4]) {
  UIWindow* w = (__bridge UIWindow*)sapp_ios_get_window(); UIEdgeInsets i = w ? w.safeAreaInsets : UIEdgeInsetsZero; const float k = sapp_dpi_scale();
  // on its side iOS gives both sides the notch's margin; the side without it needs only the rounded corner
  constexpr CGFloat CORNER = 20; const UIInterfaceOrientation o = w.windowScene.interfaceOrientation;
  if (o == UIInterfaceOrientationLandscapeRight) i.right = MIN(i.right, CORNER);   // (the notch is at the left)
  if (o == UIInterfaceOrientationLandscapeLeft) i.left = MIN(i.left, CORNER);
  px[0] = (int)(i.top * k); px[1] = (int)(i.left * k); px[2] = (int)(i.bottom * k); px[3] = (int)(i.right * k);
}
#endif
#include "window.inl"
