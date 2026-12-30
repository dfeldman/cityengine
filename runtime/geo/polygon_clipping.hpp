// polygon_clipping.hpp: faithful transliteration of npm polygon-clipping 0.15.7 (dist/polygon-clipping.esm.js), with its
// dependencies splaytree 3.2.3 (dist/splaytree.js) and robust-predicates 3.0.3 orient2d (esm/orient2d.js, util.js).
// Same comparator order, same splay-tree shapes, same rounder, same output ring order / start vertex / winding as the JS.
// Point identity (JS object ===) is kept with arena-allocated Pt*. Array.prototype.sort is V8's TimSort (binary insertion
// below 64 elements). Errors the JS throws become std::runtime_error. Compile with -ffp-contract=off.
// Golden: runtime/golden/polygon-clipping.ts -> runtime/golden/out/polygon_clipping.txt, test runtime/tests/polygon_clipping_test.cpp.
#pragma once
#include <array>
#include <cmath>
#include <deque>
#include <limits>
#include <map>
#include <stdexcept>
#include <utility>
#include <vector>

namespace geo {
namespace pc {

using Pair = std::array<double, 2>;
using Ring = std::vector<Pair>;
using Polygon = std::vector<Ring>;
using MultiPolygon = std::vector<Polygon>;

namespace detail {

// ---- robust-predicates util.js / orient2d.js ----
constexpr double rp_epsilon = 1.1102230246251565e-16;
constexpr double rp_splitter = 134217729;
constexpr double rp_resulterrbound = (3 + 8 * rp_epsilon) * rp_epsilon;
constexpr double ccwerrboundA = (3 + 16 * rp_epsilon) * rp_epsilon;
constexpr double ccwerrboundB = (2 + 12 * rp_epsilon) * rp_epsilon;
constexpr double ccwerrboundC = (9 + 64 * rp_epsilon) * rp_epsilon * rp_epsilon;

// util.js:6 sum (arrays padded by the caller so e[++eindex] past the end stays in bounds)
inline int rpSum(int elen, const double* e, int flen, const double* f, double* h) {
  double Q, Qnew, hh, bvirt;
  double enow = e[0];
  double fnow = f[0];
  int eindex = 0;
  int findex = 0;
  if ((fnow > enow) == (fnow > -enow)) {
    Q = enow;
    enow = e[++eindex];
  } else {
    Q = fnow;
    fnow = f[++findex];
  }
  int hindex = 0;
  if (eindex < elen && findex < flen) {
    if ((fnow > enow) == (fnow > -enow)) {
      Qnew = enow + Q;
      hh = Q - (Qnew - enow);
      enow = e[++eindex];
    } else {
      Qnew = fnow + Q;
      hh = Q - (Qnew - fnow);
      fnow = f[++findex];
    }
    Q = Qnew;
    if (hh != 0) h[hindex++] = hh;
    while (eindex < elen && findex < flen) {
      if ((fnow > enow) == (fnow > -enow)) {
        Qnew = Q + enow;
        bvirt = Qnew - Q;
        hh = Q - (Qnew - bvirt) + (enow - bvirt);
        enow = e[++eindex];
      } else {
        Qnew = Q + fnow;
        bvirt = Qnew - Q;
        hh = Q - (Qnew - bvirt) + (fnow - bvirt);
        fnow = f[++findex];
      }
      Q = Qnew;
      if (hh != 0) h[hindex++] = hh;
    }
  }
  while (eindex < elen) {
    Qnew = Q + enow;
    bvirt = Qnew - Q;
    hh = Q - (Qnew - bvirt) + (enow - bvirt);
    enow = e[++eindex];
    Q = Qnew;
    if (hh != 0) h[hindex++] = hh;
  }
  while (findex < flen) {
    Qnew = Q + fnow;
    bvirt = Qnew - Q;
    hh = Q - (Qnew - bvirt) + (fnow - bvirt);
    fnow = f[++findex];
    Q = Qnew;
    if (hh != 0) h[hindex++] = hh;
  }
  if (Q != 0 || hindex == 0) h[hindex++] = Q;
  return hindex;
}

// util.js:130 estimate
inline double rpEstimate(int elen, const double* e) {
  double Q = e[0];
  for (int i = 1; i < elen; i++) Q += e[i];
  return Q;
}

// orient2d.js two-product-diff block: writes 4 components of a*b - c*d style expansion (s1 = a*b, t1 = c*d)
inline void rpCrossTerm(double a, double b, double cc, double d, double* out) {
  double bvirt, c, ahi, alo, bhi, blo, _i, _j, _0, s1, s0, t1, t0, u3;
  s1 = a * b;
  c = rp_splitter * a;
  ahi = c - (c - a);
  alo = a - ahi;
  c = rp_splitter * b;
  bhi = c - (c - b);
  blo = b - bhi;
  s0 = alo * blo - (s1 - ahi * bhi - alo * bhi - ahi * blo);
  t1 = cc * d;
  c = rp_splitter * cc;
  ahi = c - (c - cc);
  alo = cc - ahi;
  c = rp_splitter * d;
  bhi = c - (c - d);
  blo = d - bhi;
  t0 = alo * blo - (t1 - ahi * bhi - alo * bhi - ahi * blo);
  _i = s0 - t0;
  bvirt = s0 - _i;
  out[0] = s0 - (_i + bvirt) + (bvirt - t0);
  _j = s1 + _i;
  bvirt = _j - s1;
  _0 = s1 - (_j - bvirt) + (_i - bvirt);
  _i = _0 - t1;
  bvirt = _0 - _i;
  out[1] = _0 - (_i + bvirt) + (bvirt - t1);
  u3 = _j + _i;
  bvirt = u3 - _j;
  out[2] = _j - (u3 - bvirt) + (_i - bvirt);
  out[3] = u3;
}

// orient2d.js:13 orient2dadapt
inline double orient2dadapt(double ax, double ay, double bx, double by, double cx, double cy, double detsum) {
  double B[8] = {}, C1[16] = {}, C2[20] = {}, D[24] = {}, u[8] = {};
  double acxtail, acytail, bcxtail, bcytail, bvirt;
  const double acx = ax - cx;
  const double bcx = bx - cx;
  const double acy = ay - cy;
  const double bcy = by - cy;
  rpCrossTerm(acx, bcy, acy, bcx, B);
  double det = rpEstimate(4, B);
  double errbound = ccwerrboundB * detsum;
  if (det >= errbound || -det >= errbound) return det;
  bvirt = ax - acx;
  acxtail = ax - (acx + bvirt) + (bvirt - cx);
  bvirt = bx - bcx;
  bcxtail = bx - (bcx + bvirt) + (bvirt - cx);
  bvirt = ay - acy;
  acytail = ay - (acy + bvirt) + (bvirt - cy);
  bvirt = by - bcy;
  bcytail = by - (bcy + bvirt) + (bvirt - cy);
  if (acxtail == 0 && acytail == 0 && bcxtail == 0 && bcytail == 0) return det;
  errbound = ccwerrboundC * detsum + rp_resulterrbound * std::fabs(det);
  det += (acx * bcytail + bcy * acxtail) - (acy * bcxtail + bcx * acytail);
  if (det >= errbound || -det >= errbound) return det;
  rpCrossTerm(acxtail, bcy, acytail, bcx, u);
  const int C1len = rpSum(4, B, 4, u, C1);
  rpCrossTerm(acx, bcytail, acy, bcxtail, u);
  const int C2len = rpSum(C1len, C1, 4, u, C2);
  rpCrossTerm(acxtail, bcytail, acytail, bcxtail, u);
  const int Dlen = rpSum(C2len, C2, 4, u, D);
  return D[Dlen - 1];
}

// orient2d.js:171 orient2d
inline double orient2d(double ax, double ay, double bx, double by, double cx, double cy) {
  const double detleft = (ay - cy) * (bx - cx);
  const double detright = (ax - cx) * (by - cy);
  const double det = detleft - detright;
  const double detsum = std::fabs(detleft + detright);
  if (std::fabs(det) >= ccwerrboundA * detsum) return det;
  return -orient2dadapt(ax, ay, bx, by, cx, cy, detsum);
}

// ---- splaytree.js ----
template <class K>
struct SNode {
  K key;
  SNode* left = nullptr;
  SNode* right = nullptr;
};

template <class K, class Cmp>
struct SplayTree {
  using N = SNode<K>;
  N* _root = nullptr;
  int size = 0;
  Cmp cmp;
  std::deque<N> arena;
  explicit SplayTree(Cmp c) : cmp(c) {}
  N* mk(K k) {
    arena.push_back(N{k, nullptr, nullptr});
    return &arena.back();
  }
  // splaytree.js:9 u (top-down splay)
  N* splay(const K& n, N* t) {
    N r{K{}, nullptr, nullptr};
    N* l = &r;
    N* i = &r;
    for (;;) {
      const int o = cmp(n, t->key);
      if (o < 0) {
        if (t->left == nullptr) break;
        if (cmp(n, t->left->key) < 0) {
          N* s = t->left;
          t->left = s->right;
          s->right = t;
          t = s;
          if (t->left == nullptr) break;
        }
        i->left = t;
        i = t;
        t = t->left;
      } else if (o > 0) {
        if (t->right == nullptr) break;
        if (cmp(n, t->right->key) > 0) {
          N* s = t->right;
          t->right = s->left;
          s->left = t;
          t = s;
          if (t->right == nullptr) break;
        }
        l->right = t;
        l = t;
        t = t->right;
      } else {
        break;
      }
    }
    l->right = t->left;
    i->left = t->right;
    t->left = r.right;
    t->right = r.left;
    return t;
  }
  // splaytree.js:67 insert (allows duplicates); c()
  N* insert(const K& n) {
    size++;
    N* l = mk(n);
    N* e = _root;
    if (e == nullptr) {
      l->left = l->right = nullptr;
      _root = l;
      return _root;
    }
    e = splay(n, e);
    const int i = cmp(n, e->key);
    if (i < 0) {
      l->left = e->left;
      l->right = e;
      e->left = nullptr;
    } else if (i >= 0) {
      l->right = e->right;
      l->left = e;
      e->right = nullptr;
    }
    _root = l;
    return _root;
  }
  // splaytree.js:73 add (if not present)
  N* add(const K& t) {
    N* r = mk(t);
    if (_root == nullptr) {
      r->left = r->right = nullptr;
      size++;
      _root = r;
    }
    N* i = splay(t, _root);
    const int o = cmp(t, i->key);
    if (o == 0) {
      _root = i;
    } else {
      if (o < 0) {
        r->left = i->left;
        r->right = i;
        i->left = nullptr;
      } else if (o > 0) {
        r->right = i->right;
        r->left = i;
        i->right = nullptr;
      }
      size++;
      _root = r;
    }
    return _root;
  }
  void remove(const K& t) { _root = _remove(t, _root); }
  // splaytree.js:89 _remove
  N* _remove(const K& t, N* e) {
    if (e == nullptr) return nullptr;
    e = splay(t, e);
    if (cmp(t, e->key) == 0) {
      N* l;
      if (e->left == nullptr) {
        l = e->right;
      } else {
        l = splay(t, e->left);
        l->right = e->right;
      }
      size--;
      return l;
    }
    return e;
  }
  // splaytree.js:96 pop
  bool pop(K& out) {
    N* t = _root;
    if (t) {
      while (t->left) t = t->left;
      _root = splay(t->key, _root);
      _root = _remove(t->key, _root);
      out = t->key;
      return true;
    }
    return false;
  }
  // splaytree.js:117 find
  N* find(const K& t) {
    if (_root) {
      _root = splay(t, _root);
      if (cmp(t, _root->key) != 0) return nullptr;
    }
    return _root;
  }
  // splaytree.js:203 next
  N* next(N* t) {
    N* e = _root;
    N* r = nullptr;
    if (t->right) {
      for (r = t->right; r->left;) r = r->left;
      return r;
    }
    while (e) {
      const int i = cmp(t->key, e->key);
      if (i == 0) break;
      if (i < 0) {
        r = e;
        e = e->left;
      } else {
        e = e->right;
      }
    }
    return r;
  }
  // splaytree.js:217 prev
  N* prev(N* t) {
    N* e = _root;
    N* r = nullptr;
    if (t->left != nullptr) {
      for (r = t->left; r->right;) r = r->right;
      return r;
    }
    while (e) {
      const int i = cmp(t->key, e->key);
      if (i == 0) break;
      if (i < 0) {
        e = e->left;
      } else {
        r = e;
        e = e->right;
      }
    }
    return r;
  }
};

// V8 Array.prototype.sort (array-sort.tq): TimSort; below 64 elements CountAndMakeRun + BinaryInsertionSort.
template <class T, class F>
void v8Sort(std::vector<T>& a, F compare) {
  const int n = (int)a.size();
  if (n < 2) return;
  auto binaryInsertion = [&](int low, int startArg, int high) {
    int start = low == startArg ? startArg + 1 : startArg;
    for (; start < high; ++start) {
      int left = low, right = start;
      T pivot = a[start];
      while (left < right) {
        const int mid = left + ((right - left) >> 1);
        const int order = compare(pivot, a[mid]);
        if (order < 0) right = mid;
        else left = mid + 1;
      }
      for (int p = start; p > left; --p) a[p] = a[p - 1];
      a[left] = pivot;
    }
  };
  auto countAndMakeRun = [&](int lowArg, int high) -> int {
    const int low = lowArg + 1;
    if (low == high) return 1;
    int runLength = 2;
    T elementLow = a[low];
    T elementLowPre = a[low - 1];
    int order = compare(elementLow, elementLowPre);
    const bool isDescending = order < 0;
    T previousElement = elementLow;
    for (int idx = low + 1; idx < high; ++idx) {
      T currentElement = a[idx];
      order = compare(currentElement, previousElement);
      if (isDescending) {
        if (order >= 0) break;
      } else {
        if (order < 0) break;
      }
      previousElement = currentElement;
      ++runLength;
    }
    if (isDescending) {
      int lo = lowArg, hi = lowArg + runLength - 1;
      while (lo < hi) std::swap(a[lo++], a[hi--]);
    }
    return runLength;
  };
  if (n >= 64) throw std::runtime_error("polygon_clipping v8Sort: >=64 elements not ported");
  const int run = countAndMakeRun(0, n);
  if (run < n) binaryInsertion(0, run, n);
}

// polygon-clipping.esm.js:91 cmp (rounder comparator)
constexpr double epsilon = std::numeric_limits<double>::epsilon();
constexpr double EPSILON_SQ = epsilon * epsilon;
inline int cmpEps(double a, double b) {
  if (-epsilon < a && a < epsilon) {
    if (-epsilon < b && b < epsilon) return 0;
  }
  const double ab = a - b;
  if (ab * ab < EPSILON_SQ * a * b) return 0;
  return a < b ? -1 : 1;
}

struct SweepEvent;
struct Segment;
struct RingIn;
struct PolyIn;
struct MultiPolyIn;
struct RingOut;
struct Ctx;

struct Pt {
  double x, y;
  bool hasEvents = false;
  std::vector<SweepEvent*> events;
};

struct Bbox {
  double llx, lly, urx, ury;
};

// polygon-clipping.esm.js:24 isInBbox
inline bool isInBbox(const Bbox& bbox, double px, double py) {
  return bbox.llx <= px && px <= bbox.urx && bbox.lly <= py && py <= bbox.ury;
}
// polygon-clipping.esm.js:31 getBboxOverlap (returns false for null)
inline bool getBboxOverlap(const Bbox& b1, const Bbox& b2, Bbox& out) {
  if (b2.urx < b1.llx || b1.urx < b2.llx || b2.ury < b1.lly || b1.ury < b2.lly) return false;
  const double lowerX = b1.llx < b2.llx ? b2.llx : b1.llx;
  const double upperX = b1.urx < b2.urx ? b1.urx : b2.urx;
  const double lowerY = b1.lly < b2.lly ? b2.lly : b1.lly;
  const double upperY = b1.ury < b2.ury ? b1.ury : b2.ury;
  out = Bbox{lowerX, lowerY, upperX, upperY};
  return true;
}

struct DefaultCmp {
  int operator()(double n, double t) const { return n > t ? 1 : n < t ? -1 : 0; }
};

// polygon-clipping.esm.js:144 CoordRounder
struct CoordRounder {
  SplayTree<double, DefaultCmp> tree{DefaultCmp{}};
  CoordRounder() { round(0); }
  double round(double coord) {
    auto* node = tree.add(coord);
    auto* prevNode = tree.prev(node);
    if (prevNode != nullptr && cmpEps(node->key, prevNode->key) == 0) {
      tree.remove(coord);
      return prevNode->key;
    }
    auto* nextNode = tree.next(node);
    if (nextNode != nullptr && cmpEps(node->key, nextNode->key) == 0) {
      tree.remove(coord);
      return nextNode->key;
    }
    return coord;
  }
};

struct State {
  std::vector<RingIn*> rings;
  std::vector<int> windings;
  std::vector<MultiPolyIn*> multiPolys;
};

struct RingIn {
  PolyIn* poly;
  bool isExterior;
  std::vector<Segment*> segments;
  Bbox bbox;
};
struct PolyIn {
  RingIn* exteriorRing;
  Bbox bbox;
  std::vector<RingIn*> interiorRings;
  MultiPolyIn* multiPoly;
};
struct MultiPolyIn {
  std::vector<PolyIn*> polys;
  Bbox bbox;
  bool isSubject;
};

struct SweepEvent {
  Pt* point;
  bool isLeft;
  Segment* segment = nullptr;
  SweepEvent* otherSE = nullptr;
  SweepEvent* consumedBy = nullptr;
};

struct Segment {
  int id;
  SweepEvent* leftSE;
  SweepEvent* rightSE;
  std::vector<RingIn*> rings;
  std::vector<int> windings;
  bool ringsNull = false;
  Segment* consumedBy = nullptr;
  Segment* prev = nullptr;
  RingOut* ringOut = nullptr;
  bool hasPrevInResult = false;
  Segment* _prevInResult = nullptr;
  State* _beforeState = nullptr;
  State* _afterState = nullptr;
  int _isInResult = -1;
};

struct RingOut {
  std::vector<SweepEvent*> events;
  struct PolyOut* poly = nullptr;
  int _isExteriorRing = -1;
  bool hasEnclosing = false;
  RingOut* _enclosingRing = nullptr;
};
struct PolyOut {
  RingOut* exteriorRing;
  std::vector<RingOut*> interiorRings;
};

inline int& segmentId() {
  static int id = 0;
  return id;
}

enum class OpType { Union, Intersection, Xor, Difference };

struct Ctx {
  OpType type;
  int numMultiPolys = 0;
  std::deque<Pt> pts;
  std::deque<SweepEvent> events;
  std::deque<Segment> segs;
  std::deque<State> states;
  std::deque<RingIn> ringsIn;
  std::deque<PolyIn> polysIn;
  std::deque<MultiPolyIn> mpsIn;
  std::deque<RingOut> ringsOut;
  std::deque<PolyOut> polysOut;
  CoordRounder* xr = nullptr;
  CoordRounder* yr = nullptr;
  std::deque<CoordRounder> rounders;

  void rounderReset() {
    rounders.clear();
    rounders.emplace_back();
    xr = &rounders.back();
    rounders.emplace_back();
    yr = &rounders.back();
  }
  Pt* newPt(double x, double y) {
    pts.push_back(Pt{x, y, false, {}});
    return &pts.back();
  }
  // polygon-clipping.esm.js:127 PtRounder.round
  Pt* round(double x, double y) {
    const double rx = xr->round(x);
    const double ry = yr->round(y);
    return newPt(rx, ry);
  }

  // ---- SweepEvent ----
  // polygon-clipping.esm.js:254 constructor
  SweepEvent* newEvent(Pt* point, bool isLeft) {
    events.push_back(SweepEvent{point, isLeft});
    SweepEvent* e = &events.back();
    if (!point->hasEvents) {
      point->hasEvents = true;
      point->events = {e};
    } else {
      point->events.push_back(e);
    }
    return e;
  }
  // polygon-clipping.esm.js:246 comparePoints
  static int comparePoints(const Pt* aPt, const Pt* bPt) {
    if (aPt->x < bPt->x) return -1;
    if (aPt->x > bPt->x) return 1;
    if (aPt->y < bPt->y) return -1;
    if (aPt->y > bPt->y) return 1;
    return 0;
  }
  // polygon-clipping.esm.js:230 SweepEvent.compare
  int eventCompare(SweepEvent* a, SweepEvent* b) {
    const int ptCmp = comparePoints(a->point, b->point);
    if (ptCmp != 0) return ptCmp;
    if (a->point != b->point) link(a, b);
    if (a->isLeft != b->isLeft) return a->isLeft ? 1 : -1;
    return segCompare(a->segment, b->segment);
  }
  // polygon-clipping.esm.js:262 link
  void link(SweepEvent* self, SweepEvent* other) {
    if (other->point == self->point) throw std::runtime_error("Tried to link already linked events");
    std::vector<SweepEvent*> otherEvents = other->point->events;
    for (size_t i = 0, iMax = otherEvents.size(); i < iMax; i++) {
      SweepEvent* evt = otherEvents[i];
      self->point->events.push_back(evt);
      evt->point = self->point;
    }
    checkForConsuming(self);
  }
  // polygon-clipping.esm.js:276 checkForConsuming
  void checkForConsuming(SweepEvent* self) {
    const size_t numEvents = self->point->events.size();
    for (size_t i = 0; i < numEvents; i++) {
      SweepEvent* evt1 = self->point->events[i];
      if (evt1->segment->consumedBy != nullptr) continue;
      for (size_t j = i + 1; j < numEvents; j++) {
        SweepEvent* evt2 = self->point->events[j];
        if (evt2->consumedBy != nullptr) continue;
        if (evt1->otherSE->point != evt2->otherSE->point) continue;
        consume(evt1->segment, evt2->segment);
      }
    }
  }
  // polygon-clipping.esm.js:292 getAvailableLinkedEvents
  std::vector<SweepEvent*> getAvailableLinkedEvents(SweepEvent* self) {
    std::vector<SweepEvent*> out;
    for (size_t i = 0, iMax = self->point->events.size(); i < iMax; i++) {
      SweepEvent* evt = self->point->events[i];
      if (evt != self && !evt->segment->ringOut && isInResult(evt->segment)) out.push_back(evt);
    }
    return out;
  }

  // ---- vector helpers, polygon-clipping.esm.js:173 ----
  static double crossProduct(double ax, double ay, double bx, double by) { return ax * by - ay * bx; }
  static double dotProduct(double ax, double ay, double bx, double by) { return ax * bx + ay * by; }
  static int compareVectorAngles(const Pt* basePt, const Pt* endPt1, const Pt* endPt2) {
    const double res = orient2d(basePt->x, basePt->y, endPt1->x, endPt1->y, endPt2->x, endPt2->y);
    if (res > 0) return -1;
    if (res < 0) return 1;
    return 0;
  }
  static double length(double vx, double vy) { return std::sqrt(dotProduct(vx, vy, vx, vy)); }
  static double sineOfAngle(const Pt* pShared, const Pt* pBase, const Pt* pAngle) {
    const double vBx = pBase->x - pShared->x, vBy = pBase->y - pShared->y;
    const double vAx = pAngle->x - pShared->x, vAy = pAngle->y - pShared->y;
    return crossProduct(vAx, vAy, vBx, vBy) / length(vAx, vAy) / length(vBx, vBy);
  }
  static double cosineOfAngle(const Pt* pShared, const Pt* pBase, const Pt* pAngle) {
    const double vBx = pBase->x - pShared->x, vBy = pBase->y - pShared->y;
    const double vAx = pAngle->x - pShared->x, vAy = pAngle->y - pShared->y;
    return dotProduct(vAx, vAy, vBx, vBy) / length(vAx, vAy) / length(vBx, vBy);
  }
  // polygon-clipping.esm.js:220 horizontalIntersection / verticalIntersection / intersection$1
  static bool horizontalIntersection(double px, double py, double vx, double vy, double y, double& ox, double& oy) {
    if (vy == 0) return false;
    ox = px + vx / vy * (y - py);
    oy = y;
    return true;
  }
  static bool verticalIntersection(double px, double py, double vx, double vy, double x, double& ox, double& oy) {
    if (vx == 0) return false;
    ox = x;
    oy = py + vy / vx * (x - px);
    return true;
  }
  static bool intersection1(double p1x, double p1y, double v1x, double v1y, double p2x, double p2y, double v2x, double v2y,
                            double& ox, double& oy) {
    if (v1x == 0) return verticalIntersection(p2x, p2y, v2x, v2y, p1x, ox, oy);
    if (v2x == 0) return verticalIntersection(p1x, p1y, v1x, v1y, p2x, ox, oy);
    if (v1y == 0) return horizontalIntersection(p2x, p2y, v2x, v2y, p1y, ox, oy);
    if (v2y == 0) return horizontalIntersection(p1x, p1y, v1x, v1y, p2y, ox, oy);
    const double kross = crossProduct(v1x, v1y, v2x, v2y);
    if (kross == 0) return false;
    const double vex = p2x - p1x, vey = p2y - p1y;
    const double d1 = crossProduct(vex, vey, v1x, v1y) / kross;
    const double d2 = crossProduct(vex, vey, v2x, v2y) / kross;
    const double x1 = p1x + d2 * v1x, x2 = p2x + d1 * v2x;
    const double y1 = p1y + d2 * v1y, y2 = p2y + d1 * v2y;
    ox = (x1 + x2) / 2;
    oy = (y1 + y2) / 2;
    return true;
  }

  // ---- Segment ----
  // polygon-clipping.esm.js:338 Segment.compare
  static int segCompare(Segment* a, Segment* b) {
    const double alx = a->leftSE->point->x;
    const double blx = b->leftSE->point->x;
    const double arx = a->rightSE->point->x;
    const double brx = b->rightSE->point->x;
    if (brx < alx) return 1;
    if (arx < blx) return -1;
    const double aly = a->leftSE->point->y;
    const double bly = b->leftSE->point->y;
    const double ary = a->rightSE->point->y;
    const double bry = b->rightSE->point->y;
    if (alx < blx) {
      if (bly < aly && bly < ary) return 1;
      if (bly > aly && bly > ary) return -1;
      const int aCmpBLeft = comparePoint(a, b->leftSE->point);
      if (aCmpBLeft < 0) return 1;
      if (aCmpBLeft > 0) return -1;
      const int bCmpARight = comparePoint(b, a->rightSE->point);
      if (bCmpARight != 0) return bCmpARight;
      return -1;
    }
    if (alx > blx) {
      if (aly < bly && aly < bry) return -1;
      if (aly > bly && aly > bry) return 1;
      const int bCmpALeft = comparePoint(b, a->leftSE->point);
      if (bCmpALeft != 0) return bCmpALeft;
      const int aCmpBRight = comparePoint(a, b->rightSE->point);
      if (aCmpBRight < 0) return 1;
      if (aCmpBRight > 0) return -1;
      return 1;
    }
    if (aly < bly) return -1;
    if (aly > bly) return 1;
    if (arx < brx) {
      const int bCmpARight = comparePoint(b, a->rightSE->point);
      if (bCmpARight != 0) return bCmpARight;
    }
    if (arx > brx) {
      const int aCmpBRight = comparePoint(a, b->rightSE->point);
      if (aCmpBRight < 0) return 1;
      if (aCmpBRight > 0) return -1;
    }
    if (arx != brx) {
      const double ay = ary - aly;
      const double ax = arx - alx;
      const double by = bry - bly;
      const double bx = brx - blx;
      if (ay > ax && by < bx) return 1;
      if (ay < ax && by > bx) return -1;
    }
    if (arx > brx) return 1;
    if (arx < brx) return -1;
    if (ary < bry) return -1;
    if (ary > bry) return 1;
    if (a->id < b->id) return -1;
    if (a->id > b->id) return 1;
    return 0;
  }
  // polygon-clipping.esm.js:441 constructor
  Segment* newSegment(SweepEvent* leftSE, SweepEvent* rightSE, std::vector<RingIn*> rings, std::vector<int> windings) {
    segs.push_back(Segment{});
    Segment* s = &segs.back();
    s->id = ++segmentId();
    s->leftSE = leftSE;
    leftSE->segment = s;
    leftSE->otherSE = rightSE;
    s->rightSE = rightSE;
    rightSE->segment = s;
    rightSE->otherSE = leftSE;
    s->rings = std::move(rings);
    s->windings = std::move(windings);
    return s;
  }
  // polygon-clipping.esm.js:452 fromRing
  Segment* fromRing(Pt* pt1, Pt* pt2, RingIn* ring) {
    Pt *leftPt, *rightPt;
    int winding;
    const int cmpPts = comparePoints(pt1, pt2);
    if (cmpPts < 0) {
      leftPt = pt1;
      rightPt = pt2;
      winding = 1;
    } else if (cmpPts > 0) {
      leftPt = pt2;
      rightPt = pt1;
      winding = -1;
    } else {
      throw std::runtime_error("Tried to create degenerate segment");
    }
    SweepEvent* leftSE = newEvent(leftPt, true);
    SweepEvent* rightSE = newEvent(rightPt, false);
    return newSegment(leftSE, rightSE, {ring}, {winding});
  }
  // polygon-clipping.esm.js:472 replaceRightSE
  static void replaceRightSE(Segment* s, SweepEvent* newRightSE) {
    s->rightSE = newRightSE;
    s->rightSE->segment = s;
    s->rightSE->otherSE = s->leftSE;
    s->leftSE->otherSE = s->rightSE;
  }
  // polygon-clipping.esm.js:479 bbox
  static Bbox segBbox(const Segment* s) {
    const double y1 = s->leftSE->point->y;
    const double y2 = s->rightSE->point->y;
    return Bbox{s->leftSE->point->x, y1 < y2 ? y1 : y2, s->rightSE->point->x, y1 > y2 ? y1 : y2};
  }
  // polygon-clipping.esm.js:496 isAnEndpoint
  static bool isAnEndpoint(const Segment* s, const Pt* pt) {
    return (pt->x == s->leftSE->point->x && pt->y == s->leftSE->point->y) ||
           (pt->x == s->rightSE->point->x && pt->y == s->rightSE->point->y);
  }
  // polygon-clipping.esm.js:499 comparePoint
  static int comparePoint(const Segment* s, const Pt* point) {
    if (isAnEndpoint(s, point)) return 0;
    const Pt* lPt = s->leftSE->point;
    const Pt* rPt = s->rightSE->point;
    const double vx = s->rightSE->point->x - s->leftSE->point->x;
    const double vy = s->rightSE->point->y - s->leftSE->point->y;
    if (lPt->x == rPt->x) {
      if (point->x == lPt->x) return 0;
      return point->x < lPt->x ? 1 : -1;
    }
    const double yDist = (point->y - lPt->y) / vy;
    const double xFromYDist = lPt->x + yDist * vx;
    if (point->x == xFromYDist) return 0;
    const double xDist = (point->x - lPt->x) / vx;
    const double yFromXDist = lPt->y + xDist * vy;
    if (point->y == yFromXDist) return 0;
    return point->y < yFromXDist ? -1 : 1;
  }
  // polygon-clipping.esm.js:527 getIntersection (nullptr for null)
  Pt* getIntersection(Segment* self, Segment* other) {
    const Bbox tBbox = segBbox(self);
    const Bbox oBbox = segBbox(other);
    Bbox bboxOverlap;
    if (!getBboxOverlap(tBbox, oBbox, bboxOverlap)) return nullptr;
    Pt* tlp = self->leftSE->point;
    Pt* trp = self->rightSE->point;
    Pt* olp = other->leftSE->point;
    Pt* orp = other->rightSE->point;
    const bool touchesOtherLSE = isInBbox(tBbox, olp->x, olp->y) && comparePoint(self, olp) == 0;
    const bool touchesThisLSE = isInBbox(oBbox, tlp->x, tlp->y) && comparePoint(other, tlp) == 0;
    const bool touchesOtherRSE = isInBbox(tBbox, orp->x, orp->y) && comparePoint(self, orp) == 0;
    const bool touchesThisRSE = isInBbox(oBbox, trp->x, trp->y) && comparePoint(other, trp) == 0;
    if (touchesThisLSE && touchesOtherLSE) {
      if (touchesThisRSE && !touchesOtherRSE) return trp;
      if (!touchesThisRSE && touchesOtherRSE) return orp;
      return nullptr;
    }
    if (touchesThisLSE) {
      if (touchesOtherRSE) {
        if (tlp->x == orp->x && tlp->y == orp->y) return nullptr;
      }
      return tlp;
    }
    if (touchesOtherLSE) {
      if (touchesThisRSE) {
        if (trp->x == olp->x && trp->y == olp->y) return nullptr;
      }
      return olp;
    }
    if (touchesThisRSE && touchesOtherRSE) return nullptr;
    if (touchesThisRSE) return trp;
    if (touchesOtherRSE) return orp;
    double px, py;
    const double tvx = self->rightSE->point->x - self->leftSE->point->x;
    const double tvy = self->rightSE->point->y - self->leftSE->point->y;
    const double ovx = other->rightSE->point->x - other->leftSE->point->x;
    const double ovy = other->rightSE->point->y - other->leftSE->point->y;
    if (!intersection1(tlp->x, tlp->y, tvx, tvy, olp->x, olp->y, ovx, ovy, px, py)) return nullptr;
    if (!isInBbox(bboxOverlap, px, py)) return nullptr;
    return round(px, py);
  }
  // polygon-clipping.esm.js:596 split
  std::vector<SweepEvent*> split(Segment* self, Pt* point) {
    std::vector<SweepEvent*> newEvents;
    const bool alreadyLinked = point->hasEvents;
    SweepEvent* newLeftSE = newEvent(point, true);
    SweepEvent* newRightSE = newEvent(point, false);
    SweepEvent* oldRightSE = self->rightSE;
    replaceRightSE(self, newRightSE);
    newEvents.push_back(newRightSE);
    newEvents.push_back(newLeftSE);
    Segment* newSeg = newSegment(newLeftSE, oldRightSE, self->rings, self->windings);
    if (comparePoints(newSeg->leftSE->point, newSeg->rightSE->point) > 0) swapEvents(newSeg);
    if (comparePoints(self->leftSE->point, self->rightSE->point) > 0) swapEvents(self);
    if (alreadyLinked) {
      checkForConsuming(newLeftSE);
      checkForConsuming(newRightSE);
    }
    return newEvents;
  }
  // polygon-clipping.esm.js:632 swapEvents
  static void swapEvents(Segment* s) {
    SweepEvent* tmpEvt = s->rightSE;
    s->rightSE = s->leftSE;
    s->leftSE = tmpEvt;
    s->leftSE->isLeft = true;
    s->rightSE->isLeft = false;
    for (size_t i = 0, iMax = s->windings.size(); i < iMax; i++) s->windings[i] *= -1;
  }
  // polygon-clipping.esm.js:645 consume
  void consume(Segment* self, Segment* other) {
    Segment* consumer = self;
    Segment* consumee = other;
    while (consumer->consumedBy) consumer = consumer->consumedBy;
    while (consumee->consumedBy) consumee = consumee->consumedBy;
    const int c = segCompare(consumer, consumee);
    if (c == 0) return;
    if (c > 0) std::swap(consumer, consumee);
    if (consumer->prev == consumee) std::swap(consumer, consumee);
    if (consumee->ringsNull || consumer->ringsNull) throw std::runtime_error("consume: rings is null");
    for (size_t i = 0, iMax = consumee->rings.size(); i < iMax; i++) {
      RingIn* ring = consumee->rings[i];
      const int winding = consumee->windings[i];
      int index = -1;
      for (size_t k = 0; k < consumer->rings.size(); k++) {
        if (consumer->rings[k] == ring) {
          index = (int)k;
          break;
        }
      }
      if (index == -1) {
        consumer->rings.push_back(ring);
        consumer->windings.push_back(winding);
      } else {
        consumer->windings[index] += winding;
      }
    }
    consumee->rings.clear();
    consumee->windings.clear();
    consumee->ringsNull = true;
    consumee->consumedBy = consumer;
    consumee->leftSE->consumedBy = consumer->leftSE;
    consumee->rightSE->consumedBy = consumer->rightSE;
  }
  // polygon-clipping.esm.js:682 prevInResult
  Segment* prevInResult(Segment* s) {
    if (s->hasPrevInResult) return s->_prevInResult;
    Segment* r;
    if (!s->prev) r = nullptr;
    else if (isInResult(s->prev)) r = s->prev;
    else r = prevInResult(s->prev);
    s->hasPrevInResult = true;
    s->_prevInResult = r;
    return r;
  }
  // polygon-clipping.esm.js:688 beforeState
  State* beforeState(Segment* s) {
    if (s->_beforeState) return s->_beforeState;
    if (!s->prev) {
      states.push_back(State{});
      s->_beforeState = &states.back();
    } else {
      Segment* seg = s->prev->consumedBy ? s->prev->consumedBy : s->prev;
      s->_beforeState = afterState(seg);
    }
    return s->_beforeState;
  }
  // polygon-clipping.esm.js:700 afterState
  State* afterState(Segment* s) {
    if (s->_afterState) return s->_afterState;
    State* before = beforeState(s);
    states.push_back(State{before->rings, before->windings, {}});
    State* after = &states.back();
    s->_afterState = after;
    if (s->ringsNull) throw std::runtime_error("afterState: rings is null");
    for (size_t i = 0, iMax = s->rings.size(); i < iMax; i++) {
      RingIn* ring = s->rings[i];
      const int winding = s->windings[i];
      int index = -1;
      for (size_t k = 0; k < after->rings.size(); k++) {
        if (after->rings[k] == ring) {
          index = (int)k;
          break;
        }
      }
      if (index == -1) {
        after->rings.push_back(ring);
        after->windings.push_back(winding);
      } else {
        after->windings[index] += winding;
      }
    }
    std::vector<PolyIn*> polysAfter;
    std::vector<PolyIn*> polysExclude;
    auto idx = [](const std::vector<PolyIn*>& v, PolyIn* p) -> int {
      for (size_t k = 0; k < v.size(); k++)
        if (v[k] == p) return (int)k;
      return -1;
    };
    for (size_t i = 0, iMax = after->rings.size(); i < iMax; i++) {
      if (after->windings[i] == 0) continue;
      RingIn* ring = after->rings[i];
      PolyIn* poly = ring->poly;
      if (idx(polysExclude, poly) != -1) continue;
      if (ring->isExterior) {
        polysAfter.push_back(poly);
      } else {
        if (idx(polysExclude, poly) == -1) polysExclude.push_back(poly);
        const int index = idx(polysAfter, ring->poly);
        if (index != -1) polysAfter.erase(polysAfter.begin() + index);
      }
    }
    for (size_t i = 0, iMax = polysAfter.size(); i < iMax; i++) {
      MultiPolyIn* mp = polysAfter[i]->multiPoly;
      bool found = false;
      for (MultiPolyIn* m : after->multiPolys)
        if (m == mp) found = true;
      if (!found) after->multiPolys.push_back(mp);
    }
    return after;
  }
  // polygon-clipping.esm.js:747 isInResult
  bool isInResult(Segment* s) {
    if (s->consumedBy) return false;
    if (s->_isInResult != -1) return s->_isInResult == 1;
    const std::vector<MultiPolyIn*>& mpsBefore = beforeState(s)->multiPolys;
    const std::vector<MultiPolyIn*>& mpsAfter = afterState(s)->multiPolys;
    bool r = false;
    switch (type) {
      case OpType::Union: {
        const bool noBefores = mpsBefore.size() == 0;
        const bool noAfters = mpsAfter.size() == 0;
        r = noBefores != noAfters;
        break;
      }
      case OpType::Intersection: {
        size_t least, most;
        if (mpsBefore.size() < mpsAfter.size()) {
          least = mpsBefore.size();
          most = mpsAfter.size();
        } else {
          least = mpsAfter.size();
          most = mpsBefore.size();
        }
        r = (int)most == numMultiPolys && least < most;
        break;
      }
      case OpType::Xor: {
        const long diff = std::labs((long)mpsBefore.size() - (long)mpsAfter.size());
        r = diff % 2 == 1;
        break;
      }
      case OpType::Difference: {
        auto isJustSubject = [](const std::vector<MultiPolyIn*>& mps) { return mps.size() == 1 && mps[0]->isSubject; };
        r = isJustSubject(mpsBefore) != isJustSubject(mpsAfter);
        break;
      }
    }
    s->_isInResult = r ? 1 : 0;
    return r;
  }

  // ---- RingIn / PolyIn / MultiPolyIn, polygon-clipping.esm.js:811 ----
  RingIn* newRingIn(const Ring& geomRing, PolyIn* poly, bool isExterior) {
    if (geomRing.empty()) throw std::runtime_error("Input geometry is not a valid Polygon or MultiPolygon");
    ringsIn.push_back(RingIn{poly, isExterior, {}, {}});
    RingIn* r = &ringsIn.back();
    Pt* firstPoint = round(geomRing[0][0], geomRing[0][1]);
    r->bbox = Bbox{firstPoint->x, firstPoint->y, firstPoint->x, firstPoint->y};
    Pt* prevPoint = firstPoint;
    for (size_t i = 1, iMax = geomRing.size(); i < iMax; i++) {
      Pt* point = round(geomRing[i][0], geomRing[i][1]);
      if (point->x == prevPoint->x && point->y == prevPoint->y) continue;
      r->segments.push_back(fromRing(prevPoint, point, r));
      if (point->x < r->bbox.llx) r->bbox.llx = point->x;
      if (point->y < r->bbox.lly) r->bbox.lly = point->y;
      if (point->x > r->bbox.urx) r->bbox.urx = point->x;
      if (point->y > r->bbox.ury) r->bbox.ury = point->y;
      prevPoint = point;
    }
    if (firstPoint->x != prevPoint->x || firstPoint->y != prevPoint->y) {
      r->segments.push_back(fromRing(prevPoint, firstPoint, r));
    }
    return r;
  }
  static void ringSweepEvents(RingIn* r, std::vector<SweepEvent*>& out) {
    for (Segment* s : r->segments) {
      out.push_back(s->leftSE);
      out.push_back(s->rightSE);
    }
  }
  PolyIn* newPolyIn(const Polygon& geomPoly, MultiPolyIn* multiPoly) {
    polysIn.push_back(PolyIn{});
    PolyIn* p = &polysIn.back();
    if (geomPoly.empty()) throw std::runtime_error("Input geometry is not a valid Polygon or MultiPolygon");
    p->exteriorRing = newRingIn(geomPoly[0], p, true);
    p->bbox = p->exteriorRing->bbox;
    for (size_t i = 1, iMax = geomPoly.size(); i < iMax; i++) {
      RingIn* ring = newRingIn(geomPoly[i], p, false);
      if (ring->bbox.llx < p->bbox.llx) p->bbox.llx = ring->bbox.llx;
      if (ring->bbox.lly < p->bbox.lly) p->bbox.lly = ring->bbox.lly;
      if (ring->bbox.urx > p->bbox.urx) p->bbox.urx = ring->bbox.urx;
      if (ring->bbox.ury > p->bbox.ury) p->bbox.ury = ring->bbox.ury;
      p->interiorRings.push_back(ring);
    }
    p->multiPoly = multiPoly;
    return p;
  }
  MultiPolyIn* newMultiPolyIn(const MultiPolygon& geom, bool isSubject) {
    mpsIn.push_back(MultiPolyIn{});
    MultiPolyIn* m = &mpsIn.back();
    const double inf = std::numeric_limits<double>::infinity();
    m->bbox = Bbox{inf, inf, -inf, -inf};
    for (size_t i = 0, iMax = geom.size(); i < iMax; i++) {
      PolyIn* poly = newPolyIn(geom[i], m);
      if (poly->bbox.llx < m->bbox.llx) m->bbox.llx = poly->bbox.llx;
      if (poly->bbox.lly < m->bbox.lly) m->bbox.lly = poly->bbox.lly;
      if (poly->bbox.urx > m->bbox.urx) m->bbox.urx = poly->bbox.urx;
      if (poly->bbox.ury > m->bbox.ury) m->bbox.ury = poly->bbox.ury;
      m->polys.push_back(poly);
    }
    m->isSubject = isSubject;
    return m;
  }
  static std::vector<SweepEvent*> mpSweepEvents(MultiPolyIn* m) {
    std::vector<SweepEvent*> out;
    for (PolyIn* p : m->polys) {
      ringSweepEvents(p->exteriorRing, out);
      for (RingIn* r : p->interiorRings) ringSweepEvents(r, out);
    }
    return out;
  }

  // ---- RingOut, polygon-clipping.esm.js:1049 ----
  RingOut* newRingOut(std::vector<SweepEvent*> evs) {
    ringsOut.push_back(RingOut{});
    RingOut* r = &ringsOut.back();
    r->events = std::move(evs);
    for (SweepEvent* e : r->events) e->segment->ringOut = r;
    return r;
  }
  struct InterLE {
    size_t index;
    Pt* point;
  };
  std::vector<RingOut*> factory(const std::vector<Segment*>& allSegments) {
    std::vector<RingOut*> out;
    for (size_t i = 0, iMax = allSegments.size(); i < iMax; i++) {
      Segment* segment = allSegments[i];
      if (!isInResult(segment) || segment->ringOut) continue;
      SweepEvent* prevEvent = nullptr;
      SweepEvent* event = segment->leftSE;
      SweepEvent* nextEvent = segment->rightSE;
      std::vector<SweepEvent*> evs{event};
      Pt* startingPoint = event->point;
      std::vector<InterLE> intersectionLEs;
      while (true) {
        prevEvent = event;
        event = nextEvent;
        evs.push_back(event);
        if (event->point == startingPoint) break;
        while (true) {
          std::vector<SweepEvent*> availableLEs = getAvailableLinkedEvents(event);
          if (availableLEs.empty()) throw std::runtime_error("Unable to complete output ring");
          if (availableLEs.size() == 1) {
            nextEvent = availableLEs[0]->otherSE;
            break;
          }
          int indexLE = -1;
          for (size_t j = 0, jMax = intersectionLEs.size(); j < jMax; j++) {
            if (intersectionLEs[j].point == event->point) {
              indexLE = (int)j;
              break;
            }
          }
          if (indexLE != -1) {
            InterLE intersectionLE = intersectionLEs[indexLE];
            intersectionLEs.resize(indexLE);
            std::vector<SweepEvent*> ringEvents(evs.begin() + intersectionLE.index, evs.end());
            evs.resize(intersectionLE.index);
            ringEvents.insert(ringEvents.begin(), ringEvents[0]->otherSE);
            std::vector<SweepEvent*> rev(ringEvents.rbegin(), ringEvents.rend());
            out.push_back(newRingOut(std::move(rev)));
            continue;
          }
          intersectionLEs.push_back(InterLE{evs.size(), event->point});
          // getLeftmostComparator (polygon-clipping.esm.js:301)
          std::map<SweepEvent*, std::pair<double, double>> cache;
          SweepEvent* self = event;
          SweepEvent* baseEvent = prevEvent;
          auto fillCache = [&](SweepEvent* linkedEvent) {
            SweepEvent* nextE = linkedEvent->otherSE;
            cache[linkedEvent] = {sineOfAngle(self->point, baseEvent->point, nextE->point),
                                  cosineOfAngle(self->point, baseEvent->point, nextE->point)};
          };
          auto comparator = [&](SweepEvent* a, SweepEvent* b) -> int {
            if (!cache.count(a)) fillCache(a);
            if (!cache.count(b)) fillCache(b);
            const double asine = cache[a].first, acosine = cache[a].second;
            const double bsine = cache[b].first, bcosine = cache[b].second;
            if (asine >= 0 && bsine >= 0) {
              if (acosine < bcosine) return 1;
              if (acosine > bcosine) return -1;
              return 0;
            }
            if (asine < 0 && bsine < 0) {
              if (acosine < bcosine) return -1;
              if (acosine > bcosine) return 1;
              return 0;
            }
            if (bsine < asine) return -1;
            if (bsine > asine) return 1;
            return 0;
          };
          v8Sort(availableLEs, comparator);
          nextEvent = availableLEs[0]->otherSE;
          break;
        }
      }
      out.push_back(newRingOut(std::move(evs)));
    }
    return out;
  }
  // polygon-clipping.esm.js:1121 getGeom (false for null)
  bool ringGeom(RingOut* r, Ring& orderedPoints) {
    Pt* prevPt = r->events[0]->point;
    std::vector<Pt*> points{prevPt};
    for (size_t i = 1, iMax = r->events.size() - 1; i < iMax; i++) {
      Pt* pt = r->events[i]->point;
      Pt* nextPt = r->events[i + 1]->point;
      if (compareVectorAngles(pt, prevPt, nextPt) == 0) continue;
      points.push_back(pt);
      prevPt = pt;
    }
    if (points.size() == 1) return false;
    Pt* pt = points[0];
    Pt* nextPt = points[1];
    if (compareVectorAngles(pt, prevPt, nextPt) == 0) points.erase(points.begin());
    points.push_back(points[0]);
    const bool ext = isExteriorRing(r);
    const int step = ext ? 1 : -1;
    const long iStart = ext ? 0 : (long)points.size() - 1;
    const long iEnd = ext ? (long)points.size() : -1;
    orderedPoints.clear();
    for (long i = iStart; i != iEnd; i += step) orderedPoints.push_back(Pair{points[i]->x, points[i]->y});
    return true;
  }
  bool isExteriorRing(RingOut* r) {
    if (r->_isExteriorRing == -1) {
      RingOut* enclosing = enclosingRing(r);
      r->_isExteriorRing = enclosing ? !isExteriorRing(enclosing) : 1;
    }
    return r->_isExteriorRing == 1;
  }
  RingOut* enclosingRing(RingOut* r) {
    if (!r->hasEnclosing) {
      r->_enclosingRing = calcEnclosingRing(r);
      r->hasEnclosing = true;
    }
    return r->_enclosingRing;
  }
  // polygon-clipping.esm.js:1160 _calcEnclosingRing
  RingOut* calcEnclosingRing(RingOut* r) {
    SweepEvent* leftMostEvt = r->events[0];
    for (size_t i = 1, iMax = r->events.size(); i < iMax; i++) {
      SweepEvent* evt = r->events[i];
      if (eventCompare(leftMostEvt, evt) > 0) leftMostEvt = evt;
    }
    Segment* prevSeg = prevInResult(leftMostEvt->segment);
    Segment* prevPrevSeg = prevSeg ? prevInResult(prevSeg) : nullptr;
    while (true) {
      if (!prevSeg) return nullptr;
      if (!prevPrevSeg) return prevSeg->ringOut;
      if (prevPrevSeg->ringOut != prevSeg->ringOut) {
        if (enclosingRing(prevPrevSeg->ringOut) != prevSeg->ringOut) {
          return prevSeg->ringOut;
        } else {
          return enclosingRing(prevSeg->ringOut);
        }
      }
      prevSeg = prevInResult(prevPrevSeg);
      prevPrevSeg = prevSeg ? prevInResult(prevSeg) : nullptr;
    }
  }
  PolyOut* newPolyOut(RingOut* exteriorRing) {
    polysOut.push_back(PolyOut{exteriorRing, {}});
    PolyOut* p = &polysOut.back();
    exteriorRing->poly = p;
    return p;
  }
  // polygon-clipping.esm.js:1238 MultiPolyOut
  MultiPolygon multiPolyOutGeom(const std::vector<RingOut*>& rings) {
    std::vector<PolyOut*> polys;
    for (RingOut* ring : rings) {
      if (ring->poly) continue;
      if (isExteriorRing(ring)) {
        polys.push_back(newPolyOut(ring));
      } else {
        RingOut* enc = enclosingRing(ring);
        if (!enc->poly) polys.push_back(newPolyOut(enc));
        enc->poly->interiorRings.push_back(ring);
        ring->poly = enc->poly;
      }
    }
    MultiPolygon geom;
    for (PolyOut* p : polys) {
      Polygon pg;
      Ring rg;
      if (!ringGeom(p->exteriorRing, rg)) continue;
      pg.push_back(rg);
      for (RingOut* ir : p->interiorRings) {
        Ring g;
        if (!ringGeom(ir, g)) continue;
        pg.push_back(g);
      }
      geom.push_back(std::move(pg));
    }
    return geom;
  }

  // ---- SweepLine, polygon-clipping.esm.js:1270 ----
  struct SegCmp {
    int operator()(Segment* a, Segment* b) const { return segCompare(a, b); }
  };
  struct EvtCmp {
    Ctx* c;
    int operator()(SweepEvent* a, SweepEvent* b) const { return c->eventCompare(a, b); }
  };
  using Queue = SplayTree<SweepEvent*, EvtCmp>;
  using Tree = SplayTree<Segment*, SegCmp>;
  std::vector<SweepEvent*> splitSafely(Tree& tree, Queue& queue, Segment* seg, Pt* pt) {
    tree.remove(seg);
    SweepEvent* rightSE = seg->rightSE;
    queue.remove(rightSE);
    std::vector<SweepEvent*> newEvents = split(seg, pt);
    newEvents.push_back(rightSE);
    if (seg->consumedBy == nullptr) tree.add(seg);
    return newEvents;
  }
  std::vector<SweepEvent*> process(Tree& tree, Queue& queue, std::vector<Segment*>& segments, SweepEvent* event) {
    Segment* segment = event->segment;
    std::vector<SweepEvent*> newEvents;
    auto append = [&](const std::vector<SweepEvent*>& v) { newEvents.insert(newEvents.end(), v.begin(), v.end()); };
    if (event->consumedBy) {
      if (event->isLeft) queue.remove(event->otherSE);
      else tree.remove(segment);
      return newEvents;
    }
    Tree::N* node = event->isLeft ? tree.add(segment) : tree.find(segment);
    if (!node) throw std::runtime_error("Unable to find segment in SweepLine tree.");
    Tree::N* prevNode = node;
    Tree::N* nextNode = node;
    bool prevSet = false, nextSet = false;
    Segment* prevSeg = nullptr;
    Segment* nextSeg = nullptr;
    while (!prevSet) {
      prevNode = tree.prev(prevNode);
      if (prevNode == nullptr) {
        prevSeg = nullptr;
        prevSet = true;
      } else if (prevNode->key->consumedBy == nullptr) {
        prevSeg = prevNode->key;
        prevSet = true;
      }
    }
    while (!nextSet) {
      nextNode = tree.next(nextNode);
      if (nextNode == nullptr) {
        nextSeg = nullptr;
        nextSet = true;
      } else if (nextNode->key->consumedBy == nullptr) {
        nextSeg = nextNode->key;
        nextSet = true;
      }
    }
    if (event->isLeft) {
      Pt* prevMySplitter = nullptr;
      if (prevSeg) {
        Pt* prevInter = getIntersection(prevSeg, segment);
        if (prevInter != nullptr) {
          if (!isAnEndpoint(segment, prevInter)) prevMySplitter = prevInter;
          if (!isAnEndpoint(prevSeg, prevInter)) append(splitSafely(tree, queue, prevSeg, prevInter));
        }
      }
      Pt* nextMySplitter = nullptr;
      if (nextSeg) {
        Pt* nextInter = getIntersection(nextSeg, segment);
        if (nextInter != nullptr) {
          if (!isAnEndpoint(segment, nextInter)) nextMySplitter = nextInter;
          if (!isAnEndpoint(nextSeg, nextInter)) append(splitSafely(tree, queue, nextSeg, nextInter));
        }
      }
      if (prevMySplitter != nullptr || nextMySplitter != nullptr) {
        Pt* mySplitter = nullptr;
        if (prevMySplitter == nullptr) mySplitter = nextMySplitter;
        else if (nextMySplitter == nullptr) mySplitter = prevMySplitter;
        else {
          const int cmpSplitters = comparePoints(prevMySplitter, nextMySplitter);
          mySplitter = cmpSplitters <= 0 ? prevMySplitter : nextMySplitter;
        }
        queue.remove(segment->rightSE);
        newEvents.push_back(segment->rightSE);
        append(split(segment, mySplitter));
      }
      if (!newEvents.empty()) {
        tree.remove(segment);
        newEvents.push_back(event);
      } else {
        segments.push_back(segment);
        segment->prev = prevSeg;
      }
    } else {
      if (prevSeg && nextSeg) {
        Pt* inter = getIntersection(prevSeg, nextSeg);
        if (inter != nullptr) {
          if (!isAnEndpoint(prevSeg, inter)) append(splitSafely(tree, queue, prevSeg, inter));
          if (!isAnEndpoint(nextSeg, inter)) append(splitSafely(tree, queue, nextSeg, inter));
        }
      }
      tree.remove(segment);
    }
    return newEvents;
  }

  // ---- Operation.run, polygon-clipping.esm.js:1383 ----
  MultiPolygon run(OpType t, const MultiPolygon& geom, const std::vector<MultiPolygon>& moreGeoms) {
    type = t;
    rounderReset();
    std::vector<MultiPolyIn*> multipolys{newMultiPolyIn(geom, true)};
    for (const MultiPolygon& g : moreGeoms) multipolys.push_back(newMultiPolyIn(g, false));
    numMultiPolys = (int)multipolys.size();
    if (type == OpType::Difference) {
      MultiPolyIn* subject = multipolys[0];
      size_t i = 1;
      Bbox tmp;
      while (i < multipolys.size()) {
        if (getBboxOverlap(multipolys[i]->bbox, subject->bbox, tmp)) i++;
        else multipolys.erase(multipolys.begin() + i);
      }
    }
    if (type == OpType::Intersection) {
      Bbox tmp;
      for (size_t i = 0, iMax = multipolys.size(); i < iMax; i++) {
        for (size_t j = i + 1, jMax = multipolys.size(); j < jMax; j++) {
          if (!getBboxOverlap(multipolys[i]->bbox, multipolys[j]->bbox, tmp)) return {};
        }
      }
    }
    Queue queue{EvtCmp{this}};
    for (MultiPolyIn* m : multipolys) {
      for (SweepEvent* e : mpSweepEvents(m)) queue.insert(e);
    }
    Tree tree{SegCmp{}};
    std::vector<Segment*> segments;
    int prevQueueSize = queue.size;
    SweepEvent* evt = nullptr;
    bool have = queue.pop(evt);
    while (have) {
      if (queue.size == prevQueueSize) throw std::runtime_error("Unable to pop() SweepEvent from queue.");
      std::vector<SweepEvent*> newEvents = process(tree, queue, segments, evt);
      for (SweepEvent* e : newEvents) {
        if (e->consumedBy == nullptr) queue.insert(e);
      }
      prevQueueSize = queue.size;
      have = queue.pop(evt);
    }
    rounderReset();
    std::vector<RingOut*> ro = factory(segments);
    return multiPolyOutGeom(ro);
  }
};

inline MultiPolygon runOp(OpType t, const MultiPolygon& geom, const std::vector<MultiPolygon>& more) {
  Ctx ctx;
  return ctx.run(t, geom, more);
}

}  // namespace detail

// polygon-clipping.esm.js:1471 public API. Pass a Polygon as MultiPolygon{poly} (the JS auto-detects a bare Polygon).
inline MultiPolygon union_(const MultiPolygon& geom, const std::vector<MultiPolygon>& more = {}) {
  return detail::runOp(detail::OpType::Union, geom, more);
}
inline MultiPolygon intersection(const MultiPolygon& geom, const std::vector<MultiPolygon>& more = {}) {
  return detail::runOp(detail::OpType::Intersection, geom, more);
}
inline MultiPolygon xor_(const MultiPolygon& geom, const std::vector<MultiPolygon>& more = {}) {
  return detail::runOp(detail::OpType::Xor, geom, more);
}
inline MultiPolygon difference(const MultiPolygon& geom, const std::vector<MultiPolygon>& more = {}) {
  return detail::runOp(detail::OpType::Difference, geom, more);
}

}  // namespace pc
}  // namespace geo
