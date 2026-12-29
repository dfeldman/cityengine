// profile/flags.hpp — the flags on public buildings and hotels (geo/quickmarks.hpp).
#pragma once
#include "read.hpp"

namespace geo {
namespace profile {

struct Flags {
  std::string national = "stars-and-stripes";   // or "tricolour", "maple-leaf", "sun-disc"
  bool european = false;                        // the flag of the European Union beside it on town halls
  bool everySchool = true;                      // schools and museums fly one too; else two in five do
  bool hotels = false;                          // three flags over a hotel's door
};

inline void parse(Flags& f, const Json& j) {
  const Json& o = j["flags"];
  take(o, "national", f.national); take(o, "european", f.european); take(o, "everySchool", f.everySchool); take(o, "hotels", f.hotels);
}

}  // namespace profile
}  // namespace geo
