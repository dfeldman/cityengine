#pragma once
// geo/smoke_book.hpp — the chimneys that smoke: the tile workers put each stack's top here (roofs.hpp addRoofscape), godot/src/air_port.h draws the ones near the rider.
#include <atomic>
#include <cmath>
#include <cstdint>
#include <mutex>
#include <unordered_map>
#include <vector>
namespace geo {
struct SmokeAt { float x, y, z; };
struct SmokeBook { std::mutex mu; std::unordered_map<int64_t, SmokeAt> at; std::atomic<int> version{0}; };
inline SmokeBook& smokeBook() { static SmokeBook* b = new SmokeBook(); return *b; }
inline void smokeAt(double x, double y, double z) {   // one stack a half-metre square, however often its tile is built
  const int64_t k = ((int64_t)std::lround(x * 2) << 32) ^ (uint32_t)std::lround(z * 2); SmokeBook& b = smokeBook(); std::lock_guard<std::mutex> g(b.mu); if (b.at.size() > 60000) b.at.clear(); if (b.at.emplace(k, SmokeAt{(float)x, (float)y, (float)z}).second) b.version++;
}
}  // namespace geo
