// lmF6 shared bits: the TS spreads `[...en(nu, nv), z] as V3`; here hn(en, z). Names in geo::lmf6.
#pragma once
#include "paris_catholic_common.hpp"

namespace geo {
namespace lmf6 {
using enframe::EN;
using catholic_ts::ChurchKit;
using catholic_ts::Pt2;
using std::vector;
inline vector<EN> mapEN(const ChurchKit& K, const vector<EN>& v) { vector<EN> r; for (const EN& p : v) r.push_back(K.en(p[0], p[1])); return r; }
inline vector<EN> shiftRing(const vector<EN>& r, double dx, double dy) { vector<EN> o; for (const EN& p : r) o.push_back({p[0] + dx, p[1] + dy}); return o; }
template <class A, class F> inline auto mapv(const vector<A>& v, F f) { vector<decltype(f(v[0]))> r; for (const A& a : v) r.push_back(f(a)); return r; }
inline vector<EN> concatEN(vector<EN> a, const vector<EN>& b) { a.insert(a.end(), b.begin(), b.end()); return a; }
inline vector<EN> revApp(vector<EN> a, const EN& b) { a.push_back(b); return vector<EN>(a.rbegin(), a.rend()); }
template <class F> inline vector<EN> genEN(int n, F f) { vector<EN> r; for (int i = 0; i < n; i++) r.push_back(f(i)); return r; }
inline V3 hn(const EN& e, double z) { return {e[0], e[1], z}; }
}  // namespace lmf6
}  // namespace geo
