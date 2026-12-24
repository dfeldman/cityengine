// GP_PROFILE=1: load-phase timing prints (stderr). Off by default; never affects results.
#pragma once
#include <chrono>
#include <cstdio>
#include <cstdlib>
#ifdef __linux__
#include <malloc.h>
#endif
#if defined(__APPLE__)
#include <mach/mach.h>
#include <malloc/malloc.h>
#endif
#if defined(__EMSCRIPTEN__)
#include <emscripten/heap.h>
#include <unistd.h>
#endif
namespace geo {
inline bool profOn() { static const bool on = std::getenv("GP_PROFILE") != nullptr; return on; }
/** resident set now (MB); 0 where unknown */
inline double rssMB() {
#if defined(__APPLE__)
  mach_task_basic_info_data_t i; mach_msg_type_number_t n = MACH_TASK_BASIC_INFO_COUNT;
  if (task_info(mach_task_self(), MACH_TASK_BASIC_INFO, (task_info_t)&i, &n) == KERN_SUCCESS) return i.resident_size / 1048576.0;
#endif
  return 0;
}
/** the process footprint now (MB): what iOS counts against the memory limit (resident + compressed) */
inline double footprintMB() {
#if defined(__APPLE__)
  task_vm_info_data_t i; mach_msg_type_number_t n = TASK_VM_INFO_COUNT;
  if (task_info(mach_task_self(), TASK_VM_INFO, (task_info_t)&i, &n) == KERN_SUCCESS) return i.phys_footprint / 1048576.0;
#endif
#if defined(__EMSCRIPTEN__)
  return emscripten_get_heap_size() / 1048576.0;   // the wasm memory: it grows and never shrinks
#endif
  return 0;
}
/** live heap bytes (malloc in use, MB) and give freed pages back to the OS; 0 where unknown */
inline double heapMB() {
#if defined(__APPLE__)
  malloc_statistics_t st; malloc_zone_statistics(nullptr, &st); return st.size_in_use / 1048576.0;
#elif defined(__EMSCRIPTEN__)
  return (double)(size_t)sbrk(0) / 1048576.0;   // what malloc has claimed
#else
  return 0;
#endif
}
/** return freed heap to the OS (macOS keeps it in RSS otherwise) */
inline size_t trimHeap(size_t goal = 0) {  // goal: stop after about this many bytes (0 = all); what was handed back
#if defined(__APPLE__)
  return malloc_zone_pressure_relief(nullptr, goal);
#elif defined(__GLIBC__)
  static const bool play = std::getenv("GP_MALLOCTRIM") != nullptr; if (!play) return 0;   // measuring on Linux what the phone's heap does
  auto rss = [] { long a = 0, r = 0; if (FILE* f = std::fopen("/proc/self/statm", "r")) { if (std::fscanf(f, "%ld %ld", &a, &r) != 2) r = 0; std::fclose(f); } return (size_t)r * 4096; }; const size_t was = rss(); malloc_trim(0); const size_t is = rss(); return was > is ? was - is : 0;
#else
  (void)goal; return 0;
#endif
}
struct ProfTimer {
  const char* name; std::chrono::steady_clock::time_point t0;
  explicit ProfTimer(const char* n) : name(n), t0(std::chrono::steady_clock::now()) {}
  ~ProfTimer() { if (profOn()) std::fprintf(stderr, "GP_PROFILE %-28s %8.0f ms  rss %6.0f MB heap %6.0f MB\n", name, std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count(), rssMB(), heapMB()); }
};
}  // namespace geo
