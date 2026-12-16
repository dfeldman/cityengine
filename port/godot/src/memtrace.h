// memtrace.h (port-only test tool, GP_MEMTRACE=1): which call sites hold the live heap. It hooks macOS's malloc_logger (the hook that
// MallocStackLogging uses; `heap` / `leaks` cannot attach to the Godot app), records every live block with a short backtrace in mmap'd tables
// (no malloc inside the hook), and dump() prints the top sites by live bytes with image+offset (symbolise with atos). Slows the game a lot.
#pragma once
#if defined(__APPLE__)
#include <TargetConditionals.h>
#endif
#if defined(__APPLE__) && TARGET_OS_OSX  // (macOS only: never in the iPhone build)
#include <dlfcn.h>
#include <execinfo.h>
#include <sys/mman.h>
#include <pthread.h>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <algorithm>
#include <vector>
namespace memtrace {
using Logger = void(uint32_t type, uintptr_t a1, uintptr_t a2, uintptr_t a3, uintptr_t result, uint32_t skip);
constexpr int FRAMES = 7, SKIP = 3;  // frames kept per site (after the logger's own)
constexpr size_t BLOCKS = size_t(1) << 24, SITES = size_t(1) << 18;
struct Block { uintptr_t p; uint32_t size, site; };
struct Site { uint64_t h; uintptr_t f[FRAMES]; int64_t bytes, n; };
inline Block* blocks = nullptr;
inline Site* sites = nullptr;
inline std::atomic<uintptr_t> owner{0};  // the thread inside the hook (no thread_local: its first use may malloc)
inline bool enter() {
  const uintptr_t me = (uintptr_t)pthread_self();
  if (owner.load(std::memory_order_relaxed) == me) return false;  // a malloc from inside the hook (backtrace)
  uintptr_t z = 0;
  while (!owner.compare_exchange_weak(z, me, std::memory_order_acquire)) z = 0;
  return true;
}
inline void leave() { owner.store(0, std::memory_order_release); }
inline size_t hashP(uintptr_t p) { return (size_t)((p >> 4) * 0x9E3779B97F4A7C15ull) >> (64 - 24); }
inline void dropBlock(uintptr_t p) {
  size_t i = hashP(p);
  for (size_t k = 0; k < 64; k++, i = (i + 1) & (BLOCKS - 1)) {
    Block& b = blocks[i];
    if (b.p == 0) return;
    if (b.p == p) {
      Site& s = sites[b.site]; s.bytes -= b.size; s.n--;
      // backward-shift delete keeps the probe chains whole
      size_t j = i;
      for (;;) {
        j = (j + 1) & (BLOCKS - 1);
        if (blocks[j].p == 0) break;
        const size_t h = hashP(blocks[j].p);
        if ((j > i && (h <= i || h > j)) || (j < i && (h <= i && h > j))) { blocks[i] = blocks[j]; i = j; }
      }
      blocks[i].p = 0;
      return;
    }
  }
}
inline void addBlock(uintptr_t p, size_t size, uint32_t site) {
  size_t i = hashP(p);
  for (size_t k = 0; k < 64; k++, i = (i + 1) & (BLOCKS - 1))
    if (blocks[i].p == 0 || blocks[i].p == p) { blocks[i] = {p, (uint32_t)std::min<size_t>(size, 0xffffffffu), site}; sites[site].bytes += (int64_t)size; sites[site].n++; return; }
}
inline uint32_t siteOf(void** fr, int n) {
  uint64_t h = 1469598103934665603ull;
  for (int i = SKIP; i < n && i < SKIP + FRAMES; i++) h = (h ^ (uint64_t)(uintptr_t)fr[i]) * 1099511628211ull;
  size_t i = (size_t)(h % (SITES - 1)) + 1;
  for (size_t k = 0; k < SITES; k++, i = i + 1 < SITES ? i + 1 : 1) {
    Site& s = sites[i];
    if (s.h == h) return (uint32_t)i;
    if (s.h == 0) { s.h = h; for (int f = 0; f < FRAMES; f++) s.f[f] = SKIP + f < n ? (uintptr_t)fr[SKIP + f] : 0; return (uint32_t)i; }
  }
  return 0;
}
inline void hook(uint32_t type, uintptr_t a1, uintptr_t a2, uintptr_t a3, uintptr_t result, uint32_t) {
  if (!blocks || !enter()) return;
  const bool alloc = type & 2, dealloc = type & 4;
  uintptr_t freed = 0, got = 0; size_t size = 0;
  if (alloc && dealloc) { freed = a2; got = result; size = a3; }       // realloc
  else if (alloc) { got = result; size = a2; }
  else if (dealloc) freed = a2;
  void* fr[SKIP + FRAMES]; int n = 0;
  if (got) n = backtrace(fr, SKIP + FRAMES);
  if (freed) dropBlock(freed);
  if (got) addBlock(got, size, siteOf(fr, n));
  leave();
}
inline bool install() {
  void* sym = dlsym(RTLD_DEFAULT, "malloc_logger");
  if (!sym) { std::fprintf(stderr, "memtrace: no malloc_logger\n"); return false; }
  blocks = (Block*)mmap(nullptr, BLOCKS * sizeof(Block), PROT_READ | PROT_WRITE, MAP_ANON | MAP_PRIVATE, -1, 0);
  sites = (Site*)mmap(nullptr, SITES * sizeof(Site), PROT_READ | PROT_WRITE, MAP_ANON | MAP_PRIVATE, -1, 0);
  *(Logger**)sym = &hook;
  std::fprintf(stderr, "memtrace: on\n");
  return true;
}
/** the top `top` sites by live bytes, each frame as image+offset (symbol when exported) */
inline void dump(const char* tag, int top = 40) {
  if (!sites) return;
  std::vector<uint32_t> idx; idx.reserve(4096);  // (before entering: this mallocs)
  if (!enter()) return;
  for (uint32_t i = 1; i < SITES; i++) if (sites[i].bytes > (1 << 20)) idx.push_back(i);
  std::sort(idx.begin(), idx.end(), [](uint32_t a, uint32_t b) { return sites[a].bytes > sites[b].bytes; });
  for (size_t k = 0; k < idx.size() && (int)k < top; k++) {
    const Site& s = sites[idx[k]];
    std::fprintf(stderr, "MEMTRACE %s %.1fMB n=%lld", tag, s.bytes / 1048576.0, (long long)s.n);
    for (int f = 0; f < FRAMES && s.f[f]; f++) {
      Dl_info di; const char* img = "?"; uintptr_t off = s.f[f];
      if (dladdr((void*)s.f[f], &di) && di.dli_fname) { img = std::strrchr(di.dli_fname, '/') ? std::strrchr(di.dli_fname, '/') + 1 : di.dli_fname; off = s.f[f] - (uintptr_t)di.dli_fbase; }
      std::fprintf(stderr, " %s+0x%lx", img, (unsigned long)off);
    }
    std::fprintf(stderr, "\n");
  }
  leave();
}
}  // namespace memtrace
#else
namespace memtrace { inline bool install() { return false; } inline void dump(const char*, int = 40) {} }
#endif
