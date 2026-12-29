// profile/transit.hpp — what runs on the rails here, and what the rider is told aboard.
#pragma once
#include "read.hpp"

namespace geo {
namespace profile {

/** a cabin on a cable between two stations: a funicular or a gondola */
struct Cabin {
  std::string name = "gondola";
  std::string top, bottom;                 // the stations, as a title: "Sacré-Cœur"
  std::string upTo, downTo;                // the same within a sentence: "the Sacré-Cœur"
  bool slope = false;                      // it runs on a hillside (a funicular); else it hangs, and one looks out from within
};

struct Transit {
  std::string stock = "streetcar";         // "streetcar": cable cars, streetcars, light rail; "metro": metro and modern trams
  std::string tram = "streetcar";          // the word for a car on street rails
  Cabin cabin;
};

inline void parse(Transit& t, const Json& j) {
  const Json& o = j["transit"];
  take(o, "stock", t.stock); take(o, "tram", t.tram);
  const Json& c = o["cabin"];
  take(c, "name", t.cabin.name); take(c, "slope", t.cabin.slope);
  take(c, "top", t.cabin.top); take(c, "bottom", t.cabin.bottom);
  t.cabin.upTo = t.cabin.top; t.cabin.downTo = t.cabin.bottom;
  take(c, "upTo", t.cabin.upTo); take(c, "downTo", t.cabin.downTo);
}

}  // namespace profile
}  // namespace geo
