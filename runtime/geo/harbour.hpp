// harbour.hpp — the boats of a harbour that is a landmark model (sf_lmt5_marina.hpp, sf_lmt23_wharf.hpp), handed over instead of built into its mesh: whoever builds the landmark (landmarks_port.cpp) sets SINK, and the port's own boats (boats_own.h) lie there.
// SINK null (the goldens, GP_BOXBOATS=1): the TypeScript's boxes, as before.
#pragma once
#include <functional>
#include <mutex>
#include <string>
#include <vector>
namespace geo {
namespace harbour {
struct Berth { int kind = 0; double L = 0, x = 0, z = 0, angle = 0, seed = 0, ground = -1e9; };   // kind: 0 a sailing boat, 1 a motor yacht, 2 a speedboat, 3 a crab boat, 4 to 8 a floating home; in the model's frame, then the world's
inline thread_local std::vector<Berth>* SINK = nullptr;
struct Catch { std::vector<Berth> got; std::vector<Berth>* was; explicit Catch(bool on) : was(SINK) { SINK = on ? &got : nullptr; } ~Catch() { SINK = was; } };
// from the workers that build landmarks to the fleet: by the place of the model, so one built twice is there once
inline std::mutex MU; inline std::vector<std::pair<std::string, std::vector<Berth>>> FRESH;
inline void give(std::string key, std::vector<Berth> b) { std::lock_guard<std::mutex> l(MU); FRESH.emplace_back(std::move(key), std::move(b)); }
}  // namespace harbour
}  // namespace geo
