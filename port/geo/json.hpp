// geo::Json — a minimal JSON value + parser + writer, no dependencies (iOS/Godot-safe). Objects keep insertion order,
// as JS objects do for string keys. Numbers are doubles parsed with strtod (JS round-trip exact).
#pragma once
#include "fast_num.hpp"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace geo {

struct Json {
  enum Type { Null, Bool, Num, Str, Arr, Obj } type = Null;
  bool b = false;
  double n = 0;
  std::string s;
  std::vector<Json> a;
  std::vector<std::pair<std::string, Json>> o;

  Json() = default;
  Json(double v) : type(Num), n(v) {}
  Json(int v) : type(Num), n(v) {}
  Json(bool v) : type(Bool), b(v) {}
  Json(const char* v) : type(Str), s(v) {}
  Json(std::string v) : type(Str), s(std::move(v)) {}
  static Json array() { Json j; j.type = Arr; return j; }
  static Json object() { Json j; j.type = Obj; return j; }

  bool isNull() const { return type == Null; }
  bool has(const std::string& k) const { return find(k) != nullptr; }
  const Json* find(const std::string& k) const {
    for (auto& kv : o) if (kv.first == k) return &kv.second;
    return nullptr;
  }
  const Json& operator[](const std::string& k) const {
    static const Json none;
    const Json* p = find(k);
    return p ? *p : none;
  }
  Json& set(const std::string& k, Json v) {
    type = Obj;
    for (auto& kv : o) if (kv.first == k) { kv.second = std::move(v); return kv.second; }
    o.emplace_back(k, std::move(v));
    return o.back().second;
  }
  const Json& operator[](size_t i) const { return a[i]; }
  Json& push(Json v) { type = Arr; a.push_back(std::move(v)); return a.back(); }
  size_t size() const { return type == Arr ? a.size() : o.size(); }
  double num(double d = 0) const { return type == Num ? n : d; }
  const std::string& str() const { return s; }

  // ---- parse ----
  static Json parse(const std::string& text) {
    size_t i = 0;
    Json v = parseAt(text, i);
    return v;
  }

  // ---- write (numbers as %.17g, which strtod reads back exactly) ----
  std::string dump() const { std::string out; write(out); return out; }
  void write(std::string& out) const {
    char buf[40];
    switch (type) {
      case Null: out += "null"; break;
      case Bool: out += b ? "true" : "false"; break;
      case Num:
        if (std::isfinite(n)) { std::snprintf(buf, sizeof buf, "%.17g", n); out += buf; }
        else out += "null";
        break;
      case Str: writeStr(out, s); break;
      case Arr:
        out += '[';
        for (size_t i = 0; i < a.size(); i++) { if (i) out += ','; a[i].write(out); }
        out += ']';
        break;
      case Obj:
        out += '{';
        for (size_t i = 0; i < o.size(); i++) { if (i) out += ','; writeStr(out, o[i].first); out += ':'; o[i].second.write(out); }
        out += '}';
        break;
    }
  }

 private:
  static void writeStr(std::string& out, const std::string& v) {
    out += '"';
    for (char c : v) {
      if (c == '"' || c == '\\') { out += '\\'; out += c; }
      else if (c == '\n') out += "\\n";
      else if ((unsigned char)c < 0x20) { char b[8]; std::snprintf(b, sizeof b, "\\u%04x", c); out += b; }
      else out += c;
    }
    out += '"';
  }
  static void ws(const std::string& t, size_t& i) { while (i < t.size() && (t[i] == ' ' || t[i] == '\n' || t[i] == '\r' || t[i] == '\t')) i++; }
  static void utf8(std::string& out, unsigned cp) {
    if (cp < 0x80) out += (char)cp;
    else if (cp < 0x800) { out += (char)(0xC0 | (cp >> 6)); out += (char)(0x80 | (cp & 0x3F)); }
    else if (cp < 0x10000) { out += (char)(0xE0 | (cp >> 12)); out += (char)(0x80 | ((cp >> 6) & 0x3F)); out += (char)(0x80 | (cp & 0x3F)); }
    else { out += (char)(0xF0 | (cp >> 18)); out += (char)(0x80 | ((cp >> 12) & 0x3F)); out += (char)(0x80 | ((cp >> 6) & 0x3F)); out += (char)(0x80 | (cp & 0x3F)); }
  }
  static std::string parseStr(const std::string& t, size_t& i) {
    std::string out;
    i++;  // opening quote
    while (i < t.size() && t[i] != '"') {
      char c = t[i++];
      if (c != '\\') { out += c; continue; }
      char e = t[i++];
      switch (e) {
        case 'n': out += '\n'; break;
        case 't': out += '\t'; break;
        case 'r': out += '\r'; break;
        case 'b': out += '\b'; break;
        case 'f': out += '\f'; break;
        case 'u': {
          unsigned cp = (unsigned)std::strtoul(t.substr(i, 4).c_str(), nullptr, 16);
          i += 4;
          if (cp >= 0xD800 && cp < 0xDC00 && i + 6 <= t.size() && t[i] == '\\' && t[i + 1] == 'u') {
            unsigned lo = (unsigned)std::strtoul(t.substr(i + 2, 4).c_str(), nullptr, 16);
            i += 6;
            cp = 0x10000 + ((cp - 0xD800) << 10) + (lo - 0xDC00);
          }
          utf8(out, cp);
          break;
        }
        default: out += e;
      }
    }
    i++;  // closing quote
    return out;
  }
  static Json parseAt(const std::string& t, size_t& i) {
    ws(t, i);
    if (i >= t.size()) throw std::runtime_error("json: unexpected end");
    char c = t[i];
    if (c == '{') {
      Json j = object();
      i++; ws(t, i);
      if (t[i] == '}') { i++; return j; }
      for (;;) {
        ws(t, i);
        std::string k = parseStr(t, i);
        ws(t, i); i++;  // ':'
        j.o.emplace_back(std::move(k), parseAt(t, i));
        ws(t, i);
        if (t[i] == ',') { i++; continue; }
        i++;  // '}'
        return j;
      }
    }
    if (c == '[') {
      Json j = array();
      i++; ws(t, i);
      if (t[i] == ']') { i++; return j; }
      for (;;) {
        j.a.push_back(parseAt(t, i));
        ws(t, i);
        if (t[i] == ',') { i++; continue; }
        i++;  // ']'
        return j;
      }
    }
    if (c == '"') return Json(parseStr(t, i));
    if (t.compare(i, 4, "true") == 0) { i += 4; return Json(true); }
    if (t.compare(i, 5, "false") == 0) { i += 5; return Json(false); }
    if (t.compare(i, 4, "null") == 0) { i += 4; return Json(); }
    const char* start = t.c_str() + i;
    char* end = nullptr;
    double v = fastStrtod(start, &end);
    if (end == start) throw std::runtime_error("json: bad token at " + std::to_string(i));
    i += (size_t)(end - start);
    return Json(v);
  }
};

}  // namespace geo
