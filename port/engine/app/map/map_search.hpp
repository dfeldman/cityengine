#pragma once
// map_search.hpp — the search's pure half (src/ui/search.ts `normalize`, `score`; src/ui/goto.ts `parseLatLon`): no engine, no files, testable alone.
#include <string>
#include <vector>
namespace app::map {
std::string normalize(const std::string& utf8);   // lower case, no accents, punctuation as spaces
enum Kind : unsigned char { LANDMARK, STREET, PARK, DISTRICT, WATER, COORDS };
struct Place {
  std::string name, detail, key, also;   // key/also: normalized
  float x = 0, z = 0; Kind kind = LANDMARK; unsigned char rank = 0;   // rank: bigger places first among equals and for labels
};
void prepare(Place& p, const std::string& alsoRaw);
std::vector<int> search(const std::vector<Place>& all, const std::string& text, size_t limit);   // best first
}
