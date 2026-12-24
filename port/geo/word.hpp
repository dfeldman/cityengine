// word.hpp — small shapes for tables of a whole city. Word: a text that many rows share (a street's kind, a shop's trade): one pointer into a pool, read as a std::string.
// IdMap: id -> place in a list, one flat table (no node and no malloc per entry). PORT-ONLY.
#pragma once
#include <cstdint>
#include <mutex>
#include <string>
#include <unordered_set>
#include <utility>
#include <vector>

namespace geo {
/** the pool only grows: a city's words are some thousand, and the next city has most of them too */
struct Word {
  Word() = default;
  explicit Word(const std::string& s) { set(s); }
  Word& operator=(const std::string& s) { set(s); return *this; }
  Word& operator=(const char* s) { set(s); return *this; }
  const std::string& str() const { static const std::string& none = *new std::string; return p ? *p : none; }
  operator const std::string&() const { return str(); }
  bool empty() const { return !p; }
  size_t size() const { return str().size(); }
  const char* c_str() const { return str().c_str(); }
  size_t find(const char* s, size_t at = 0) const { return str().find(s, at); }
  size_t find(char c, size_t at = 0) const { return str().find(c, at); }
  size_t rfind(const char* s, size_t at = std::string::npos) const { return str().rfind(s, at); }
  size_t rfind(char c, size_t at = std::string::npos) const { return str().rfind(c, at); }
  template <class... A> int compare(A... a) const { return str().compare(a...); }
  const char& operator[](size_t i) const { return str()[i]; }
  const char& back() const { return str().back(); }
  std::string::const_iterator begin() const { return str().begin(); }
  std::string::const_iterator end() const { return str().end(); }
  std::string substr(size_t a, size_t n = std::string::npos) const { return str().substr(a, n); }
  friend bool operator==(const Word& a, const Word& b) { return a.p == b.p; }
  friend bool operator!=(const Word& a, const Word& b) { return a.p != b.p; }
  friend bool operator==(const Word& a, const std::string& b) { return a.str() == b; }
  friend bool operator!=(const Word& a, const std::string& b) { return a.str() != b; }
  friend bool operator==(const std::string& a, const Word& b) { return a == b.str(); }
  friend bool operator!=(const std::string& a, const Word& b) { return a != b.str(); }
  friend bool operator==(const Word& a, const char* b) { return a.str() == b; }
  friend bool operator!=(const Word& a, const char* b) { return a.str() != b; }
  friend bool operator<(const Word& a, const Word& b) { return a.str() < b.str(); }
  friend std::string operator+(const Word& a, const std::string& b) { return a.str() + b; }
  friend std::string operator+(const std::string& a, const Word& b) { return a + b.str(); }
  friend std::string operator+(const Word& a, const char* b) { return a.str() + b; }
  friend std::string operator+(const char* a, const Word& b) { return a + b.str(); }
 private:
  const std::string* p = nullptr;   // null: the empty text
  void set(const std::string& s) {
    if (s.empty()) { p = nullptr; return; }
    static std::mutex& mu = *new std::mutex; static auto& pool = *new std::unordered_set<std::string>; std::lock_guard<std::mutex> g(mu); p = &*pool.insert(s).first;
  }
};

struct IdMap {
  using value_type = std::pair<int64_t, size_t>;
  struct Slot { int64_t first = 0; uint32_t second = 0; uint32_t state = 0; };   // state 0 free, 1 held, 2 taken out
  using iterator = Slot*; using const_iterator = const Slot*;
  Slot* end() { return nullptr; }
  const Slot* end() const { return nullptr; }
  Slot* find(int64_t id) { return const_cast<Slot*>(static_cast<const IdMap*>(this)->find(id)); }
  const Slot* find(int64_t id) const { if (tab.empty()) return nullptr; for (size_t i = at(id);; i = (i + 1) & (tab.size() - 1)) { const Slot& s = tab[i]; if (!s.state) return nullptr; if (s.state == 1 && s.first == id) return &s; } }
  size_t count(int64_t id) const { return find(id) ? 1 : 0; }
  size_t size() const { return n; }
  bool empty() const { return !n; }
  void clear() { std::vector<Slot>().swap(tab); n = used = 0; }
  void erase(Slot* s) { if (s) { s->state = 2; n--; } }
  void erase(int64_t id) { erase(find(id)); }
  std::pair<Slot*, bool> emplace(int64_t id, size_t v) { if (Slot* s = find(id)) return {s, false}; grow(); Slot* s = put(id, (uint32_t)v); n++; return {s, true}; }
  uint32_t& operator[](int64_t id) { return emplace(id, 0).first->second; }
 private:
  std::vector<Slot> tab; size_t n = 0, used = 0;   // used: with those taken out
  size_t at(int64_t id) const { uint64_t h = (uint64_t)id * 0x9E3779B97F4A7C15ull; return (size_t)(h ^ h >> 32) & (tab.size() - 1); }
  Slot* put(int64_t id, uint32_t v) { for (size_t i = at(id);; i = (i + 1) & (tab.size() - 1)) if (tab[i].state != 1) { if (!tab[i].state) used++; tab[i] = {id, v, 1}; return &tab[i]; } }
  void grow() { if (!tab.empty() && (used + 1) * 4 <= tab.size() * 3) return; size_t c = 16; while (c * 5 < (n + 1) * 8) c *= 2; std::vector<Slot> old(c); old.swap(tab); used = 0; for (const Slot& s : old) if (s.state == 1) put(s.first, s.second); }
};
}  // namespace geo
