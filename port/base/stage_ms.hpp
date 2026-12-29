// stage_ms.hpp — GP_STEPLOG=1: where a frame's CPU time goes, a mean of every stage every STEPLOG_S seconds ("STEPLOG ..."), for finding what grows downtown. Off: one test of a bool.
#pragma once
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
namespace geo::stage {
constexpr double STEPLOG_S = 5; constexpr int MOST = 60; constexpr double HITCH_MS = 50;
inline bool always = false;   // (the phone's cap is at work: frames that stood are said by part, without the means)
inline bool on() { static const bool v = std::getenv("GP_STEPLOG") != nullptr; return v || always; }
inline double now() { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
struct One { const char* name; double sum, cur; }; inline One ALL[MOST]; inline int N = 0;
inline void add(const char* name, double ms) { if (!on()) return; for (int i = 0; i < N; i++) if (!std::strcmp(ALL[i].name, name)) { ALL[i].sum += ms; ALL[i].cur += ms; return; } if (N < MOST) ALL[N++] = {name, ms, ms}; }
/** one frame is over (main thread only) */
inline void frame(const std::string& tail) {
  if (!on()) return; static double was = now(); const double at = now();   // a frame that stood: its own stages, at once
  if (at - was > HITCH_MS) { std::string h; char c[80]; for (int i = 0; i < N; i++) if (ALL[i].cur > 3) { std::snprintf(c, sizeof c, " %s=%.0f", ALL[i].name, ALL[i].cur); h += c; } std::printf("HITCH wall=%.0f%s | %s\n", at - was, h.c_str(), tail.c_str()); }
  was = at; for (int i = 0; i < N; i++) ALL[i].cur = 0;
  static const bool means = std::getenv("GP_STEPLOG") != nullptr; if (!means) return;
  static int n = 0; static double t0 = now(); n++; const double t = now(); if (t - t0 < STEPLOG_S * 1000) return;
  std::string s; char b[80]; for (int i = 0; i < N; i++) { std::snprintf(b, sizeof b, " %s=%.3f", ALL[i].name, ALL[i].sum / n); s += b; ALL[i].sum = 0; }
  std::fprintf(stderr, "STEPLOG n=%d%s | %s\n", n, s.c_str(), tail.c_str()); n = 0; t0 = t;
}
}  // namespace geo::stage
