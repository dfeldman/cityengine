// engine/shader_libs.inl — programs compiled ahead for Metal (tools/metal_libs.py, <bundle>.libs), found by the hash of their text. Part of render.cpp, namespace eng.
// A program that is not there is compiled from its text, as in development after a change. ENGINE_NO_LIBS=1: always from the text.
struct LibAt { uint64_t hash, at, size; };
static std::string_view libsMap() {
  static const std::string_view m = [] {
    std::string p = bundlePath; if (p.size() < 5 || std::getenv("ENGINE_NO_LIBS")) return std::string_view();
    p.replace(p.size() - 5, 5, ".libs"); std::string_view v = bundleMap(p);
#ifdef ENGINE_REPO
    if (v.empty()) v = bundleMap(std::string(ENGINE_REPO "/runtime/build/shaders/") + platformSlang() + ".libs");
#endif
    return v.size() > 16 && v.substr(0, 8) == "MTLLIBS1" ? v : std::string_view();
  }();
  return m;
}
static uint64_t textHash(const std::string& s) { uint64_t h = 1469598103934665603ull; for (unsigned char c : s) { h ^= c; h *= 1099511628211ull; } return h; }
/** the program of a text, or of "#hash" (a bundle whose texts were left out); empty: not compiled ahead */
static std::string_view libOf(const std::string& text) {
  const std::string_view m = libsMap(); if (m.empty()) return {};
  const uint64_t h = text[0] == '#' && text.size() == 17 ? std::strtoull(text.c_str() + 1, nullptr, 16) : textHash(text);
  uint64_t n = 0; std::memcpy(&n, m.data() + 8, 8); const LibAt* first = (const LibAt*)(m.data() + 16);
  const LibAt* i = std::lower_bound(first, first + n, h, [](const LibAt& a, uint64_t b) { return a.hash < b; });
  return i != first + n && i->hash == h && i->at + i->size <= m.size() ? m.substr(i->at, i->size) : std::string_view();
}
