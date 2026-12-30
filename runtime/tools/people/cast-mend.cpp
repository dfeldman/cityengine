// cast-mend.cpp: mend.hpp on a finished cast.bin.  cast-mend IN OUT [3,17,…]   (only those people; the others stay byte for byte)
#include <cstdio>
#include <fstream>
#include <sstream>
#include "mend.hpp"
int main(int c, char** v) { if (c < 3) return 1; std::ifstream i(v[1], std::ios::binary); std::stringstream s; s << i.rdbuf(); const std::string b = s.str(); uint32_t z[2]; std::memcpy(z, b.data(), 8); std::vector<uint8_t> raw(z[0]); uLongf n = z[0]; if (uncompress(raw.data(), &n, (const Bytef*)b.data() + 8, z[1]) != Z_OK) return 1; std::vector<int> only; if (c > 3) { std::stringstream l(v[3]); std::string t; while (std::getline(l, t, ',')) only.push_back(atoi(t.c_str())); }
  if (!mend::file(raw, only)) return 1; uLongf zn = compressBound(raw.size()); std::vector<uint8_t> o(zn); compress2(o.data(), &zn, raw.data(), raw.size(), 9); z[0] = (uint32_t)raw.size(); z[1] = (uint32_t)zn; std::ofstream f(v[2], std::ios::binary); f.write((char*)z, 8); f.write((char*)o.data(), (long)zn); printf("%s: %.1f MB\n", v[2], zn / 1e6); return f ? 0 : 1; }
