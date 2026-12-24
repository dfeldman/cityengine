#pragma once
// par.h — each(n, f): f(0) … f(n - 1) over a few helper threads and the caller's own, back when all are done. For the tile worker's independent pieces (a mesh's distance models).
// The helpers are made once, at the first call. One caller at a time (a second waits its turn).
#include "tune.hpp"
#include "../../geo/mem_cap.hpp"
#include <algorithm>
#include <atomic>
#include <condition_variable>
#include <functional>
#include <mutex>
#include <thread>
namespace gp::par {
TUNE(int, HELPERS_MAX, 3);   // beside the caller: the game's own thread, the GPU driver and the other workers want cores too
struct Crew { std::mutex turn, mu; std::condition_variable go, end; const std::function<void(int)>* f = nullptr; int n = 0, in = 0; std::atomic<int> next{0}; uint64_t round = 0; int helpers = 0; };
inline Crew& crew() { static Crew& c = *new Crew; return c; }   // (never destroyed: the helpers outlive main)
inline void each(int n, const std::function<void(int)>& f) {
  if (n < 2 || geo::memcap::lean) { for (int i = 0; i < n; i++) f(i); return; } Crew& c = crew();   // (the lowest preset under the cap: one after the other, each needs up to 40 MB while it is made)
  std::lock_guard<std::mutex> turn(c.turn); std::unique_lock<std::mutex> l(c.mu);
  if (!c.helpers) for (const int want = std::clamp((int)std::thread::hardware_concurrency() - 3, 1, HELPERS_MAX); c.helpers < want; c.helpers++) std::thread([&c] {
    uint64_t seen = 0; std::unique_lock<std::mutex> l(c.mu);
    while (true) { c.go.wait(l, [&] { return c.round != seen; }); seen = c.round; if (!c.f) continue; c.in++; const auto* f = c.f; const int n = c.n; l.unlock(); for (int i; (i = c.next++) < n;) (*f)(i); l.lock(); if (--c.in == 0) c.end.notify_all(); }
  }).detach();
  c.f = &f; c.n = n; c.next = 0; c.round++; c.go.notify_all(); l.unlock(); for (int i; (i = c.next++) < n;) f(i); l.lock(); c.end.wait(l, [&] { return c.in == 0; }); c.f = nullptr;
}
}  // namespace gp::par
