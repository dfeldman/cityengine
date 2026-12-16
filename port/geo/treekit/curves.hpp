// treekit/curves.hpp — tools/treekit/curves.py (Curve, Param)
#pragma once
#include "np.hpp"
#include "rng.hpp"

namespace geo {
namespace treekit {

struct Curve {  // curves.py:23
  std::vector<double> t, v;
  Curve() = default;
  Curve(std::vector<double> t_, std::vector<double> v_) : t(std::move(t_)), v(std::move(v_)) {}
  static Curve constant(double x) { return Curve({0.0, 1.0}, {x, x}); }
  static Curve of(const Json& spec) {  // curves.py:29
    if (spec.type == Json::Num) return constant(spec.n);
    const auto& pts = spec.a;
    std::vector<double> t, v;
    if (pts.empty()) throw std::runtime_error("empty curve");
    if (pts[0].type == Json::Arr) {
      for (auto& p : pts) { t.push_back(p.a[0].n); v.push_back(p.a[1].n); }
    } else {
      for (auto& p : pts) v.push_back(p.n);
      t = v.size() > 1 ? linspace01(v.size()) : std::vector<double>{0.0};
    }
    if (v.size() == 1) return constant(v[0]);
    return Curve(t, v);
  }
  double operator()(double x) const { return interp1(x, t, v); }  // curves.py:47
  std::vector<double> sample(const std::vector<double>& xs) const { std::vector<double> o; for (double x : xs) o.push_back((*this)(x)); return o; }
};

struct Param {  // curves.py:54
  Curve curve;
  double var = 0.0;
  static Param of(const Json& spec) {  // curves.py:62 (spec present)
    Param p;
    if (spec.type == Json::Obj) {
      const Json* c = spec.find("curve");
      if (!c) c = spec.find("value");
      p.curve = Curve::of(*c);
      p.var = getnum(spec, "var", 0.0);
      return p;
    }
    if (spec.type == Json::Arr && spec.a.size() == 2 && spec.a[0].type == Json::Num && spec.a[1].type == Json::Num) {
      p.curve = Curve::of(spec.a[0]);
      p.var = spec.a[1].n;
      return p;
    }
    p.curve = Curve::of(spec);
    return p;
  }
  // Param.of(spec.get(key, default)) — default given as JSON text
  static Param get(const Json& o, const char* key, const char* defJson) { return of(getj(o, key, defJson)); }
  double at(double t) const { return curve(t); }  // curves.py:73, no stream
  double at(double t, Generator& rng) const {
    double v = curve(t);
    if (var != 0.0) v += rng.uniform(-var, var);
    return v;
  }
};

}  // namespace treekit
}  // namespace geo
