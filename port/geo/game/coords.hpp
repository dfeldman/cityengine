// coords.hpp — a latitude and longitude out of whatever was pasted: "48.86, 2.35", "48.86° N, 2.35° E", "(48.86 2.35)", 48°51'24"N 2°21'03"E, a maps link with @lat,lon
#pragma once
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <string>
#include <vector>
namespace geo::game {
inline bool readCoords(const std::string& text, double& lat, double& lon) {
  std::string s = text; bool link = false; if (const size_t at = s.find('@'); at != std::string::npos) s = s.substr(at + 1), link = true; else if (const size_t q = s.find("://"); q != std::string::npos) { const size_t e = s.find_last_of("=/"); if (e == std::string::npos) return false; s = s.substr(e + 1); }
  struct Num { double v; bool neg, dot; int mark; char side; }; std::vector<Num> ns; size_t i = 0;   // mark: 0 plain, 1 degrees, 2 minutes, 3 seconds
  while (i < s.size() && ns.size() < (link ? 2u : 8u)) {
    const unsigned char c = (unsigned char)s[i];
    if (std::isdigit(c) || ((c == '-' || c == '+') && i + 1 < s.size() && std::isdigit((unsigned char)s[i + 1]))) {
      char* e = nullptr; const double v = std::strtod(s.c_str() + i, &e); const size_t n = (size_t)(e - s.c_str()); Num m{std::fabs(v), c == '-', s.substr(i, n - i).find('.') != std::string::npos, 0, 0}; i = n;
      while (i < s.size() && s[i] == ' ') i++;
      if (s.compare(i, 2, "\xC2\xB0") == 0) { m.mark = 1; i += 2; } else if (s.compare(i, 3, "\xE2\x80\xB2") == 0) { m.mark = 2; i += 3; } else if (s.compare(i, 3, "\xE2\x80\xB3") == 0) { m.mark = 3; i += 3; } else if (i < s.size() && s[i] == '\'') { m.mark = 2; i++; } else if (i < s.size() && s[i] == '"') { m.mark = 3; i++; }
      ns.push_back(m); continue;
    }
    const char u = (char)std::toupper(c); if (u == 'N' || u == 'S' || u == 'E' || u == 'W') { if (!ns.empty() && (i + 1 >= s.size() || !std::isalpha((unsigned char)s[i + 1]))) ns.back().side = u; } else if (std::isalpha(c)) return false;   // (a name with a number in it is a name)
    i++;
  }
  std::vector<double> v; std::vector<char> sides; bool dots = true; for (auto& n : ns) { if (n.mark >= 2) { if (v.empty()) return false; const double part = n.v / (n.mark == 2 ? 60 : 3600); v.back() += v.back() < 0 ? -part : part; if (n.side) sides.back() = n.side; dots = true; } else { v.push_back(n.neg ? -n.v : n.v); sides.push_back(n.side); dots = dots && (n.dot || n.mark || n.side); } }
  if (v.size() < 2 || !dots) return false;   // ("12 34" is a street number, not a place)
  for (int k = 0; k < 2; k++) if (sides[k] == 'S' || sides[k] == 'W') v[(size_t)k] = -std::fabs(v[(size_t)k]);
  if (sides[0] == 'E' || sides[0] == 'W') std::swap(v[0], v[1]);
  lat = v[0]; lon = v[1]; return std::fabs(lat) <= 90 && std::fabs(lon) <= 180 && (lat != 0 || lon != 0);
}
}  // namespace geo::game
