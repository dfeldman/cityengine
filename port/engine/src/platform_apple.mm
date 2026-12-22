// engine/platform_apple.mm — macOS / iOS: sokol_app's window, or a Metal device alone
#import <Metal/Metal.h>
#include <TargetConditionals.h>
#include <map>
#include <sstream>
#include <string>
#include <vector>
#include "app.hpp"
#include "platform.hpp"
#include "render.hpp"
#define SOKOL_IMPL   // (each header's implementation once: nothing below may include them again)
#define SOKOL_METAL
#define SOKOL_NO_ENTRY
#include "sokol_app.h"
#include "sokol_gfx.h"
#include "sokol_glue.h"
#include "sokol_log.h"
static id<MTLDevice> device; static bool window = false, grabFrame = false;   // grabFrame: this frame goes to a readable target, not the window (ENGINE_DO's shot)
bool platformOffscreen() { device = MTLCreateSystemDefaultDevice(); if (!device) std::fprintf(stderr, "engine: no Metal device\n"); return device != nil; }
void platformPool(const std::function<void()>& f) { @autoreleasepool { f(); } }
sg_environment platformEnvironment() { if (window) return sglue_environment(); sg_environment e{}; e.defaults.color_format = SG_PIXELFORMAT_RGBA8; e.defaults.depth_format = SG_PIXELFORMAT_NONE; e.defaults.sample_count = 1; e.metal.device = (__bridge const void*)device; return e; }
void platformReady() {}
bool platformSwapchain(sg_swapchain& s) { if (!window || grabFrame) return false; s = sglue_swapchain(); return true; }
bool platformClipZeroOne() { return true; }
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
std::string eng::userDir() { @autoreleasepool { NSString* p = [NSSearchPathForDirectoriesInDomains(NSApplicationSupportDirectory, NSUserDomainMask, YES).firstObject stringByAppendingPathComponent:@"CityRide"]; [[NSFileManager defaultManager] createDirectoryAtPath:p withIntermediateDirectories:YES attributes:nil error:nil]; return p.UTF8String; } }
#include "window.inl"
