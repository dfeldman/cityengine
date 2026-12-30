#pragma once
// engine/variant.hpp — String (UTF-8 bytes), StringName (interned), copy-on-write packed arrays, Array, Dictionary, Variant, Ref<T>.
#include <atomic>
#include <cstdio>
#include <cstring>
#include <memory>
#include <mutex>
#include <string>
#include <utility>
#include <vector>
#include "math.hpp"

namespace godot {

struct CharString { std::string s; const char* get_data() const { return s.c_str(); } int length() const { return (int)s.size(); } const char* ptr() const { return s.c_str(); } };

template <class T> class PackedArray;
struct String {
  std::string s;
  String() {}
  String(const char* c) : s(c ? c : "") {}
  String(const std::string& v) : s(v) {}
  explicit String(char c) : s(1, c) {}
  static String utf8(const char* c, int64_t len = -1) { return len < 0 ? String(c) : String(std::string(c, (size_t)len)); }
  static String num(double v, int decimals = -1) {
    char b[64];
    if (decimals < 0) { std::snprintf(b, sizeof b, "%.14g", v); return b; }
    std::snprintf(b, sizeof b, "%.*f", decimals, v); std::string r = b;   // Godot trims trailing zeros
    if (r.find('.') != std::string::npos) { while (r.back() == '0') r.pop_back(); if (r.back() == '.') r.pop_back(); }
    return r;
  }
  static String num_int64(int64_t v, int base = 10, bool = false) { char b[40]; std::snprintf(b, sizeof b, base == 16 ? "%llx" : "%lld", (long long)v); return b; }
  static String num_uint64(uint64_t v, int base = 10, bool = false) { char b[40]; std::snprintf(b, sizeof b, base == 16 ? "%llx" : "%llu", (unsigned long long)v); return b; }
  CharString utf8() const { return {s}; }
  CharString ascii() const { return {s}; }
  int64_t length() const { return (int64_t)s.size(); }
  bool is_empty() const { return s.empty(); }
  bool begins_with(const String& o) const { return s.rfind(o.s, 0) == 0; }
  bool ends_with(const String& o) const { return s.size() >= o.s.size() && s.compare(s.size() - o.s.size(), std::string::npos, o.s) == 0; }
  int64_t find(const String& o, int64_t from = 0) const { const size_t p = s.find(o.s, (size_t)from); return p == std::string::npos ? -1 : (int64_t)p; }
  bool contains(const String& o) const { return find(o) >= 0; }
  String replace(const String& a, const String& b) const { if (a.s.empty()) return *this; std::string r; size_t i = 0; for (;;) { const size_t p = s.find(a.s, i); if (p == std::string::npos) break; r.append(s, i, p - i); r += b.s; i = p + a.s.size(); } r.append(s, i, std::string::npos); return r; }
  String substr(int64_t from, int64_t n = -1) const { return from > (int64_t)s.size() ? String() : String(s.substr((size_t)from, n < 0 ? std::string::npos : (size_t)n)); }
  String to_lower() const { std::string r = s; for (char& c : r) c = (char)std::tolower((unsigned char)c); return r; }
  String strip_edges() const { size_t a = 0, b = s.size(); while (a < b && (unsigned char)s[a] <= ' ') a++; while (b > a && (unsigned char)s[b - 1] <= ' ') b--; return s.substr(a, b - a); }
  double to_float() const { return std::atof(s.c_str()); }
  int64_t to_int() const { return std::atoll(s.c_str()); }
  PackedArray<String> split(const String& sep, bool allow_empty = true) const;
  String operator+(const String& o) const { return s + o.s; }
  String& operator+=(const String& o) { s += o.s; return *this; }
  bool operator==(const String& o) const { return s == o.s; }
  bool operator!=(const String& o) const { return s != o.s; }
  bool operator<(const String& o) const { return s < o.s; }
};
inline String operator+(const char* a, const String& b) { return String(a) + b; }

/** an interned name: compared and hashed by pointer */
struct StringName {
  const std::string* p;
  StringName() : p(intern("")) {}
  StringName(const char* c) : p(intern(c)) {}
  StringName(const std::string& c) : p(intern(c.c_str())) {}
  StringName(const String& c) : p(intern(c.s.c_str())) {}
  operator String() const { return *p; }
  bool operator==(const StringName& o) const { return p == o.p; }
  static const std::string* intern(const char* c);
};
typedef StringName NodePath;

/** copy-on-write, as Godot's Packed*Array: copies are cheap, the first write to a shared one copies */
template <class T> class PackedArray {
  std::shared_ptr<std::vector<T>> d;
  std::vector<T>& w() { if (!d) d = std::make_shared<std::vector<T>>(); else if (d.use_count() > 1) d = std::make_shared<std::vector<T>>(*d); return *d; }
 public:
  PackedArray() {}
  PackedArray(std::initializer_list<T> l) : d(std::make_shared<std::vector<T>>(l)) {}
  int64_t size() const { return d ? (int64_t)d->size() : 0; }
  bool is_empty() const { return size() == 0; }
  int64_t resize(int64_t n) { w().resize((size_t)n); return 0; }
  void clear() { d.reset(); }
  void fill(const T& v) { auto& x = w(); std::fill(x.begin(), x.end(), v); }
  void push_back(const T& v) { w().push_back(v); }
  void append(const T& v) { w().push_back(v); }
  void append_array(const PackedArray& o) { if (o.d) { auto k = o.d; auto& x = w(); x.insert(x.end(), k->begin(), k->end()); } }
  T* ptrw() { return w().data(); }
  const T* ptr() const { return d ? d->data() : nullptr; }
  T& operator[](int64_t i) { return w()[(size_t)i]; }
  const T& operator[](int64_t i) const { return (*d)[(size_t)i]; }
  void set(int64_t i, const T& v) { w()[(size_t)i] = v; }
  const T& get(int64_t i) const { return (*d)[(size_t)i]; }
  bool has(const T& v) const { if (d) for (auto& x : *d) if (x == v) return true; return false; }
  const T* begin() const { return ptr(); }
  const T* end() const { return ptr() + size(); }
  T* begin() { return ptrw(); }
  T* end() { return ptrw() + size(); }
};
typedef PackedArray<uint8_t> PackedByteArray;
typedef PackedArray<int32_t> PackedInt32Array;
typedef PackedArray<int64_t> PackedInt64Array;
typedef PackedArray<float> PackedFloat32Array;
typedef PackedArray<String> PackedStringArray;
typedef PackedArray<Vector2> PackedVector2Array;
typedef PackedArray<Vector3> PackedVector3Array;
typedef PackedArray<Vector4> PackedVector4Array;
typedef PackedArray<Color> PackedColorArray;
inline PackedStringArray String::split(const String& sep, bool allow_empty) const { PackedStringArray r; size_t i = 0; for (;;) { const size_t p = s.find(sep.s, i); const std::string t = s.substr(i, p == std::string::npos ? p : p - i); if (allow_empty || !t.empty()) r.push_back(t); if (p == std::string::npos) break; i = p + sep.s.size(); } return r; }

// ---- objects ------------------------------------------------------------------------------------------------------------------
struct ObjectID { uint64_t id = 0; ObjectID() {} ObjectID(uint64_t v) : id(v) {} operator uint64_t() const { return id; } bool is_valid() const { return id != 0; } };
class RefCounted;

template <class T> class Ref {
  T* p = nullptr;
  template <class U> friend class Ref;
  void set(T* o);
 public:
  Ref() {}
  Ref(std::nullptr_t) {}
  Ref(T* o) { set(o); }
  Ref(const Ref& o) { set(o.p); }
  Ref(Ref&& o) noexcept : p(o.p) { o.p = nullptr; }
  template <class U> Ref(const Ref<U>& o) { set(dynamic_cast<T*>(o.p)); }
  template <class U> Ref(const Ref<U>& o, int) = delete;
  ~Ref() { set(nullptr); }
  Ref& operator=(const Ref& o) { set(o.p); return *this; }
  Ref& operator=(Ref&& o) noexcept { if (this != &o) { set(nullptr); p = o.p; o.p = nullptr; } return *this; }
  T* operator->() const { return p; }
  T& operator*() const { return *p; }
  T* ptr() const { return p; }
  bool is_valid() const { return p != nullptr; }
  bool is_null() const { return p == nullptr; }
  void unref() { set(nullptr); }
  void instantiate() { set(new T()); }
  bool operator==(const Ref& o) const { return p == o.p; }
  bool operator!=(const Ref& o) const { return p != o.p; }
  bool operator<(const Ref& o) const { return p < o.p; }
  explicit operator bool() const { return p != nullptr; }
};

class Array; class Dictionary;
class Variant {
 public:
  enum Type { NIL, BOOL, INT, FLOAT, STRING, VECTOR2, VECTOR3, VECTOR4, COLOR, TRANSFORM3D, OBJECT, ARRAY, DICTIONARY, PACKED_BYTE_ARRAY, PACKED_INT32_ARRAY, PACKED_FLOAT32_ARRAY, PACKED_STRING_ARRAY, PACKED_VECTOR2_ARRAY, PACKED_VECTOR3_ARRAY, PACKED_VECTOR4_ARRAY, PACKED_COLOR_ARRAY, STRING_NAME };
  Type type = NIL;
  union { bool b; int64_t i; double f; float v[4]; };
  std::shared_ptr<void> box;   // String, Transform3D, Array, Dictionary, the packed arrays, a Ref
  Variant() : i(0) {}
  Variant(bool x) : type(BOOL), i(0) { b = x; }
  Variant(int x) : type(INT), i(x) {}
  Variant(unsigned x) : type(INT), i(x) {}
  Variant(long x) : type(INT), i(x) {}
  Variant(unsigned long x) : type(INT), i((int64_t)x) {}
  Variant(long long x) : type(INT), i(x) {}
  Variant(unsigned long long x) : type(INT), i((int64_t)x) {}
  Variant(float x) : type(FLOAT), f(x) {}
  Variant(double x) : type(FLOAT), f(x) {}
  Variant(const char* c) : type(STRING), i(0), box(std::make_shared<String>(c)) {}
  Variant(const String& c) : type(STRING), i(0), box(std::make_shared<String>(c)) {}
  Variant(const StringName& c) : type(STRING), i(0), box(std::make_shared<String>(*c.p)) {}
  Variant(const Vector2& a) : type(VECTOR2) { v[0] = a.x; v[1] = a.y; v[2] = v[3] = 0; }
  Variant(const Vector3& a) : type(VECTOR3) { v[0] = a.x; v[1] = a.y; v[2] = a.z; v[3] = 0; }
  Variant(const Vector4& a) : type(VECTOR4) { v[0] = a.x; v[1] = a.y; v[2] = a.z; v[3] = a.w; }
  Variant(const Color& a) : type(COLOR) { v[0] = a.r; v[1] = a.g; v[2] = a.b; v[3] = a.a; }
  Variant(const Transform3D& a) : type(TRANSFORM3D), i(0), box(std::make_shared<Transform3D>(a)) {}
  Variant(const Array& a);
  Variant(const Dictionary& a);
  Variant(const PackedByteArray& a) : type(PACKED_BYTE_ARRAY), i(0), box(std::make_shared<PackedByteArray>(a)) {}
  Variant(const PackedInt32Array& a) : type(PACKED_INT32_ARRAY), i(0), box(std::make_shared<PackedInt32Array>(a)) {}
  Variant(const PackedFloat32Array& a) : type(PACKED_FLOAT32_ARRAY), i(0), box(std::make_shared<PackedFloat32Array>(a)) {}
  Variant(const PackedStringArray& a) : type(PACKED_STRING_ARRAY), i(0), box(std::make_shared<PackedStringArray>(a)) {}
  Variant(const PackedVector2Array& a) : type(PACKED_VECTOR2_ARRAY), i(0), box(std::make_shared<PackedVector2Array>(a)) {}
  Variant(const PackedVector3Array& a) : type(PACKED_VECTOR3_ARRAY), i(0), box(std::make_shared<PackedVector3Array>(a)) {}
  Variant(const PackedVector4Array& a) : type(PACKED_VECTOR4_ARRAY), i(0), box(std::make_shared<PackedVector4Array>(a)) {}
  Variant(const PackedColorArray& a) : type(PACKED_COLOR_ARRAY), i(0), box(std::make_shared<PackedColorArray>(a)) {}
  template <class T> Variant(const Ref<T>& r) : type(OBJECT), i(0), box(std::make_shared<Ref<RefCounted>>(r)) {}
  template <class T> const T* as(Type t) const { return type == t ? (const T*)box.get() : nullptr; }
  Type get_type() const { return type; }
  double num() const { return type == FLOAT ? f : type == INT ? (double)i : type == BOOL ? (b ? 1 : 0) : 0; }
  operator bool() const { return type == BOOL ? b : type == NIL ? false : num() != 0 || box != nullptr; }
  operator int() const { return (int)num(); }
  operator int64_t() const { return type == INT ? i : (int64_t)num(); }
  operator float() const { return (float)num(); }
  operator double() const { return num(); }
  operator String() const { return str(); }
  template <class T> Ref<T> ref() const { return type == OBJECT ? Ref<T>(*(const Ref<RefCounted>*)box.get()) : Ref<T>(); }
  String str() const;
};

class Array {
  std::shared_ptr<std::vector<Variant>> d = std::make_shared<std::vector<Variant>>();
 public:
  int64_t size() const { return (int64_t)d->size(); }
  int64_t resize(int64_t n) { d->resize((size_t)n); return 0; }
  bool is_empty() const { return d->empty(); }
  void push_back(const Variant& v) { d->push_back(v); }
  void append(const Variant& v) { d->push_back(v); }
  Variant& operator[](int64_t i) { return (*d)[(size_t)i]; }
  const Variant& operator[](int64_t i) const { return (*d)[(size_t)i]; }
};
template <class T> struct TypedArray : Array {};
class Dictionary {
  std::shared_ptr<std::vector<std::pair<String, Variant>>> d = std::make_shared<std::vector<std::pair<String, Variant>>>();
 public:
  Variant& operator[](const String& k) { for (auto& e : *d) if (e.first == k) return e.second; d->push_back({k, Variant()}); return d->back().second; }
  bool has(const String& k) const { for (auto& e : *d) if (e.first == k) return true; return false; }
  Variant get(const String& k, const Variant& def = Variant()) const { for (auto& e : *d) if (e.first == k) return e.second; return def; }
  int64_t size() const { return (int64_t)d->size(); }
  const std::vector<std::pair<String, Variant>>& items() const { return *d; }
};
inline Variant::Variant(const Array& a) : type(ARRAY), i(0), box(std::make_shared<Array>(a)) {}
inline Variant::Variant(const Dictionary& a) : type(DICTIONARY), i(0), box(std::make_shared<Dictionary>(a)) {}
}  // namespace godot
