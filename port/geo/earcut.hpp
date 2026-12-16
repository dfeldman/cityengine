// Line-by-line C++17 port of earcut v3.2.3 (src/earcut.js, main earcut function only).
// Goal: bit-identical triangle index output to the JS. Do NOT compile with -ffast-math or
// -ffp-contract=fast (FMA fusing changes results); the pragmas below turn contraction off.
#pragma once
#pragma STDC FP_CONTRACT OFF
#if defined(__clang__)
#pragma clang fp contract(off)
#endif

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <deque>
#include <limits>
#include <unordered_set>
#include <vector>

namespace geo {
namespace earcut_detail {

struct Node {
    int i = 0;
    double x = 0, y = 0;
    Node* prev = nullptr;
    Node* next = nullptr;
    int32_t z = 0;  // z-order value; doubles as owning block index during eliminateHoles
    Node* prevZ = nullptr;
    Node* nextZ = nullptr;
};

inline int32_t toInt32(double v) {  // JS ToInt32 (for `| 0`)
    if (v != v || std::isinf(v)) return 0;
    if (v > -2147483649.0 && v < 2147483648.0) return (int32_t)v;
    double t = std::trunc(v);
    t = std::fmod(t, 4294967296.0);
    if (t < 0) t += 4294967296.0;
    return (int32_t)(uint32_t)t;
}

inline bool truthy(double v) { return v != 0 && v == v; }

inline int32_t zOrder(double xd, double yd, double minX, double minY, double invSize) {
    uint32_t x = (uint32_t)toInt32((xd - minX) * invSize);
    uint32_t y = (uint32_t)toInt32((yd - minY) * invSize);

    x = (x | (x << 8)) & 0x00FF00FFu;
    x = (x | (x << 4)) & 0x0F0F0F0Fu;
    x = (x | (x << 2)) & 0x33333333u;
    x = (x | (x << 1)) & 0x55555555u;

    y = (y | (y << 8)) & 0x00FF00FFu;
    y = (y | (y << 4)) & 0x0F0F0F0Fu;
    y = (y | (y << 2)) & 0x33333333u;
    y = (y | (y << 1)) & 0x55555555u;

    return (int32_t)(x | (y << 1));
}

inline double area(const Node* p, const Node* q, const Node* r) {
    return (q->y - p->y) * (r->x - q->x) - (q->x - p->x) * (r->y - q->y);
}

inline bool equals(const Node* p1, const Node* p2) { return p1->x == p2->x && p1->y == p2->y; }

inline bool pointInTriangle(double ax, double ay, double bx, double by, double cx, double cy, double px, double py) {
    return (cx - px) * (ay - py) >= (ax - px) * (cy - py) &&
           (ax - px) * (by - py) >= (bx - px) * (ay - py) &&
           (bx - px) * (cy - py) >= (cx - px) * (by - py);
}

inline bool sectorContainsSector(const Node* m, const Node* p) {
    return area(m->prev, m, p->prev) < 0 && area(p->next, m, m->next) < 0;
}

inline bool onSegment(const Node* p, const Node* q, const Node* r) {
    return q->x <= std::max(p->x, r->x) && q->x >= std::min(p->x, r->x) &&
           q->y <= std::max(p->y, r->y) && q->y >= std::min(p->y, r->y);
}

inline bool intersects(const Node* p1, const Node* q1, const Node* p2, const Node* q2, bool includeBoundary = true) {
    const double o1 = area(p1, q1, p2);
    const double o2 = area(p1, q1, q2);
    const double o3 = area(p2, q2, p1);
    const double o4 = area(p2, q2, q1);

    if (((o1 > 0 && o2 < 0) || (o1 < 0 && o2 > 0)) && ((o3 > 0 && o4 < 0) || (o3 < 0 && o4 > 0))) return true;

    if (!includeBoundary) return false;

    if (o1 == 0 && onSegment(p1, p2, q1)) return true;
    if (o2 == 0 && onSegment(p1, q2, q1)) return true;
    if (o3 == 0 && onSegment(p2, p1, q2)) return true;
    if (o4 == 0 && onSegment(p2, q1, q2)) return true;

    return false;
}

inline bool locallyInside(const Node* a, const Node* b) {
    return area(a->prev, a, a->next) < 0 ?
        area(a, b, a->next) >= 0 && area(a, a->prev, b) >= 0 :
        area(a, b, a->prev) < 0 || area(a, a->next, b) < 0;
}

inline bool middleInside(const Node* a, const Node* b) {
    const Node* p = a;
    bool inside = false;
    const double px = (a->x + b->x) / 2;
    const double py = (a->y + b->y) / 2;
    do {
        const Node* n = p->next;
        if (((p->y > py) != (n->y > py)) && (px < (n->x - p->x) * (py - p->y) / (n->y - p->y) + p->x))
            inside = !inside;
        p = n;
    } while (p != a);
    return inside;
}

inline bool intersectsPolygon(const Node* a, const Node* b) {
    const double minX = std::min(a->x, b->x);
    const double maxX = std::max(a->x, b->x);
    const double minY = std::min(a->y, b->y);
    const double maxY = std::max(a->y, b->y);

    const Node* p = a;
    do {
        const Node* n = p->next;
        if ((p->x > maxX && n->x > maxX) || (p->x < minX && n->x < minX) ||
            (p->y > maxY && n->y > maxY) || (p->y < minY && n->y < minY)) {
            p = n;
            continue;
        }
        if (p->i != a->i && n->i != a->i && p->i != b->i && n->i != b->i &&
            intersects(p, n, a, b)) return true;
        p = n;
    } while (p != a);

    return false;
}

inline bool isValidDiagonal(const Node* a, const Node* b) {
    const bool zeroLength = equals(a, b) && area(a->prev, a, a->next) > 0 && area(b->prev, b, b->next) > 0;
    return a->next->i != b->i && (zeroLength || (locallyInside(a, b) && locallyInside(b, a) &&
        (area(a->prev, a, b->prev) != 0 || area(a, b->prev, b) != 0))) &&
        !intersectsPolygon(a, b) && (zeroLength || middleInside(a, b));
}

inline double signedArea(const std::vector<double>& data, long start, long end, int dim) {
    double sum = 0;
    for (long i = start, j = end - dim; i < end; i += dim) {
        sum += (data[j] - data[i]) * (data[i + 1] + data[j + 1]);
        j = i;
    }
    return sum;
}

inline Node* getLeftmost(Node* start) {
    Node* p = start;
    Node* leftmost = start;
    do {
        if (p->x < leftmost->x || (p->x == leftmost->x && p->y < leftmost->y)) leftmost = p;
        p = p->next;
    } while (p != start);
    return leftmost;
}

// comparator value as JS computes it (NaN counts as falsy / tie)
inline double compareXYSlope(const Node* a, const Node* b) {
    double r = a->x - b->x;
    if (!truthy(r)) {
        r = a->y - b->y;
        if (!truthy(r)) {
            r = (a->next->y - a->y) / (a->next->x - a->x) -
                (b->next->y - b->y) / (b->next->x - b->x);
        }
    }
    return r;
}

class Earcut {
public:
    static constexpr int K = 16;

    std::deque<Node> pool;
    std::unordered_set<const Node*> steiners;
    bool filteredOut = false;
    bool indexActive = false;

    std::vector<double> blockBBox;
    long numBlocks = 0;
    std::vector<Node*> blockHead, blockStop;

    std::vector<Node*> sortArr, sortBuf;
    std::vector<uint32_t> zArr, zBuf;
    uint32_t counts[256];

    std::vector<uint32_t> triangles;

    std::vector<uint32_t> run(const std::vector<double>& data, const std::vector<uint32_t>& holeIndices, int dim) {
        const bool hasHoles = !holeIndices.empty();
        const long outerLen = hasHoles ? (long)holeIndices[0] * dim : (long)data.size();

        Node* outerNode = linkedList(data, 0, outerLen, dim, true);

        if (!outerNode || outerNode->next == outerNode->prev) return triangles;

        double minX = 0, minY = 0, invSize = 0;

        if (hasHoles) outerNode = eliminateHoles(data, holeIndices, outerNode, dim);

        if ((long)data.size() > 80L * dim) {
            minX = data[0];
            minY = data[1];
            double maxX = minX;
            double maxY = minY;

            for (long i = dim; i < outerLen; i += dim) {
                const double x = data[i];
                const double y = data[i + 1];
                if (x < minX) minX = x;
                if (y < minY) minY = y;
                if (x > maxX) maxX = x;
                if (y > maxY) maxY = y;
            }

            invSize = std::max(maxX - minX, maxY - minY);
            invSize = invSize != 0 ? 32767 / invSize : 0;
        }

        earcutLinked(outerNode, minX, minY, invSize);

        return triangles;
    }

private:
    Node* createNode(int i, double x, double y) {
        pool.emplace_back();
        Node* n = &pool.back();
        n->i = i; n->x = x; n->y = y;
        return n;
    }

    Node* insertNode(int i, double x, double y, Node* last) {
        Node* p = createNode(i, x, y);
        if (!last) {
            p->prev = p;
            p->next = p;
        } else {
            p->next = last->next;
            p->prev = last;
            last->next->prev = p;
            last->next = p;
        }
        return p;
    }

    void growBlock(const Node* head, const Node* tail) {
        const long g = (long)head->z * 4;
        if (g < 0 || g + 3 >= (long)blockBBox.size()) return;  // JS: out-of-range typed array access is a no-op
        if (tail->x < blockBBox[g]) blockBBox[g] = tail->x;
        if (tail->y < blockBBox[g + 1]) blockBBox[g + 1] = tail->y;
        if (tail->x > blockBBox[g + 2]) blockBBox[g + 2] = tail->x;
        if (tail->y > blockBBox[g + 3]) blockBBox[g + 3] = tail->y;
    }

    void removeNode(Node* p) {
        p->next->prev = p->prev;
        p->prev->next = p->next;

        if (p->prevZ) p->prevZ->nextZ = p->nextZ;
        if (p->nextZ) p->nextZ->prevZ = p->prevZ;

        if (indexActive) growBlock(p->prev, p->next);
    }

    Node* linkedList(const std::vector<double>& data, long start, long end, int dim, bool clockwise) {
        Node* last = nullptr;

        if (clockwise == (signedArea(data, start, end, dim) > 0)) {
            for (long i = start; i < end; i += dim) last = insertNode((int)(i / dim), data[i], data[i + 1], last);
        } else {
            for (long i = end - dim; i >= start; i -= dim) last = insertNode((int)(i / dim), data[i], data[i + 1], last);
        }

        if (last && equals(last, last->next)) {
            removeNode(last);
            last = last->next;
        }

        return last;
    }

    Node* filterPoints(Node* start) { return filterPoints(start, start); }

    Node* filterPoints(Node* start, Node* end) {
        const bool full = end == start;

        Node* p = start;
        bool again;
        do {
            again = false;
            if (p != p->next && (steiners.empty() || steiners.find(p) == steiners.end()) &&
                (equals(p, p->next) || area(p->prev, p, p->next) == 0)) {
                if (full || p == end) end = p->prev;
                filteredOut = true;
                removeNode(p);
                p = p->prev;
                again = true;
            } else if (full || p != end) {
                p = p->next;
                again = !full;
            }
        } while (again || p != end);

        return end;
    }

    void earcutLinked(Node* ear, double minX, double minY, double invSize) {
        if (truthy(invSize)) indexCurve(ear, minX, minY, invSize);

        Node* stop = ear;
        bool cured = false;

        while (ear->prev != ear->next) {
            Node* prev = ear->prev;
            Node* next = ear->next;

            if (area(prev, ear, next) < 0 && (truthy(invSize) ? isEarHashed(ear, minX, minY, invSize) : isEar(ear))) {
                triangles.push_back((uint32_t)prev->i);
                triangles.push_back((uint32_t)ear->i);
                triangles.push_back((uint32_t)next->i);

                removeNode(ear);
                ear = next;
                stop = next;
                continue;
            }

            ear = next;

            if (ear == stop) {
                filteredOut = false;
                ear = filterPoints(ear);
                if (filteredOut) { stop = ear; continue; }

                if (!cured) {
                    ear = cureLocalIntersections(ear);
                    stop = ear;
                    cured = true;
                    continue;
                }

                splitEarcut(ear, minX, minY, invSize);
                break;
            }
        }
    }

    bool isEar(Node* ear) {
        Node* a = ear->prev; Node* b = ear; Node* c = ear->next;
        const double ax = a->x, bx = b->x, cx = c->x, ay = a->y, by = b->y, cy = c->y;
        const double x0 = std::min(std::min(ax, bx), cx);
        const double y0 = std::min(std::min(ay, by), cy);
        const double x1 = std::max(std::max(ax, bx), cx);
        const double y1 = std::max(std::max(ay, by), cy);

        Node* p = c->next;
        while (p != a) {
            if (p->x >= x0 && p->x <= x1 && p->y >= y0 && p->y <= y1 && !(ax == p->x && ay == p->y) &&
                pointInTriangle(ax, ay, bx, by, cx, cy, p->x, p->y) && area(p->prev, p, p->next) >= 0) return false;
            p = p->next;
        }
        return true;
    }

    bool isEarHashed(Node* ear, double minX, double minY, double invSize) {
        Node* a = ear->prev; Node* b = ear; Node* c = ear->next;
        const double ax = a->x, bx = b->x, cx = c->x, ay = a->y, by = b->y, cy = c->y;
        const double x0 = std::min(std::min(ax, bx), cx);
        const double y0 = std::min(std::min(ay, by), cy);
        const double x1 = std::max(std::max(ax, bx), cx);
        const double y1 = std::max(std::max(ay, by), cy);
        const int32_t minZ = zOrder(x0, y0, minX, minY, invSize);
        const int32_t maxZ = zOrder(x1, y1, minX, minY, invSize);

        Node* p = ear->prevZ;
        while (p && p->z >= minZ) {
            if (p->x >= x0 && p->x <= x1 && p->y >= y0 && p->y <= y1 && p != c && !(ax == p->x && ay == p->y) &&
                pointInTriangle(ax, ay, bx, by, cx, cy, p->x, p->y) && area(p->prev, p, p->next) >= 0) return false;
            p = p->prevZ;
        }
        Node* n = ear->nextZ;
        while (n && n->z <= maxZ) {
            if (n->x >= x0 && n->x <= x1 && n->y >= y0 && n->y <= y1 && n != c && !(ax == n->x && ay == n->y) &&
                pointInTriangle(ax, ay, bx, by, cx, cy, n->x, n->y) && area(n->prev, n, n->next) >= 0) return false;
            n = n->nextZ;
        }
        return true;
    }

    Node* cureLocalIntersections(Node* start) {
        Node* p = start;
        bool cured = false;
        do {
            Node* a = p->prev;
            Node* b = p->next->next;

            if (intersects(a, p, p->next, b, false) && locallyInside(a, b) && locallyInside(b, a)) {
                triangles.push_back((uint32_t)a->i);
                triangles.push_back((uint32_t)p->i);
                triangles.push_back((uint32_t)b->i);

                removeNode(p);
                removeNode(p->next);

                p = start = b;
                cured = true;
            }
            p = p->next;
        } while (p != start);

        return cured ? filterPoints(p) : p;
    }

    void splitEarcut(Node* start, double minX, double minY, double invSize) {
        Node* a = start;
        do {
            Node* b = a->next->next;
            while (b != a->prev) {
                if (a->i != b->i && isValidDiagonal(a, b)) {
                    Node* c = splitPolygon(a, b);

                    a = filterPoints(a, a->next);
                    c = filterPoints(c, c->next);

                    earcutLinked(a, minX, minY, invSize);
                    earcutLinked(c, minX, minY, invSize);
                    return;
                }
                b = b->next;
            }
            a = a->next;
        } while (a != start);
    }

    Node* eliminateHoles(const std::vector<double>& data, const std::vector<uint32_t>& holeIndices, Node* outerNode, int dim) {
        std::vector<Node*> queue;

        for (size_t i = 0, len = holeIndices.size(); i < len; i++) {
            const long start = (long)holeIndices[i] * dim;
            const long end = i < len - 1 ? (long)holeIndices[i + 1] * dim : (long)data.size();
            Node* list = linkedList(data, start, end, dim, false);
            if (!list) continue;  // JS would throw on an empty hole
            if (list == list->next) steiners.insert(list);
            queue.push_back(getLeftmost(list));
        }

        // V8's Array.prototype.sort is stable; comparator NaN counts as 0 (tie)
        std::stable_sort(queue.begin(), queue.end(), [](const Node* a, const Node* b) {
            return compareXYSlope(a, b) < 0;
        });

        buildBlockIndex((double)data.size() / dim, (double)holeIndices.size());
        indexSegment(outerNode, outerNode);

        indexActive = true;
        for (size_t i = 0; i < queue.size(); i++) {
            outerNode = eliminateHole(queue[i], outerNode);
        }
        indexActive = false;

        return filterPoints(outerNode);
    }

    Node* eliminateHole(Node* hole, Node* outerNode) {
        Node* bridge = findHoleBridge(hole, outerNode);
        if (!bridge) return outerNode;

        Node* bridgeReverse = splitPolygon(bridge, hole);

        Node* bridge2 = bridgeReverse->next;
        indexSegment(bridge, bridge2->next);

        filterPoints(bridgeReverse, bridgeReverse->next);
        return filterPoints(bridge, bridge->next);
    }

    void buildBlockIndex(double maxNodes, double numHoles) {
        const double maxBlocks = std::ceil((maxNodes + 2 * numHoles) / K) + numHoles + 2;
        const size_t need = (size_t)(maxBlocks * 4);
        if (blockBBox.size() < need) blockBBox.assign(need, 0.0);
        numBlocks = 0;
    }

    void indexSegment(Node* head, Node* stop) {
        Node* p = head;
        do {
            const long b = numBlocks++;
            if ((long)blockHead.size() <= b) { blockHead.resize(b + 1); blockStop.resize(b + 1); }
            blockHead[b] = p;
            double minX = std::numeric_limits<double>::infinity();
            double minY = minX;
            double maxX = -std::numeric_limits<double>::infinity();
            double maxY = maxX;
            int k = 0;
            do {
                Node* c = p->next;
                p->z = (int32_t)b;
                if (p->x < minX) minX = p->x;
                if (p->x > maxX) maxX = p->x;
                if (p->y < minY) minY = p->y;
                if (p->y > maxY) maxY = p->y;
                if (c->x < minX) minX = c->x;
                if (c->x > maxX) maxX = c->x;
                if (c->y < minY) minY = c->y;
                if (c->y > maxY) maxY = c->y;
                p = c;
            } while (++k < K && p != stop);
            blockStop[b] = p;
            const long g = b * 4;
            blockBBox[g] = minX; blockBBox[g + 1] = minY; blockBBox[g + 2] = maxX; blockBBox[g + 3] = maxY;
        } while (p != stop);
    }

    Node* liveBlockStop(long b) {
        Node* stop = blockStop[b];
        while (stop->prev->next != stop) stop = stop->next;
        blockStop[b] = stop;
        return stop;
    }

    Node* liveBlockHead(long b) {
        Node* head = blockHead[b];
        while (head->prev->next != head) head = head->next;
        blockHead[b] = head;
        return head;
    }

    Node* findHoleBridge(Node* hole, Node* outerNode) {
        Node* p = outerNode;
        const double hx = hole->x;
        const double hy = hole->y;
        double qx = -std::numeric_limits<double>::infinity();
        Node* m = nullptr;

        if (equals(hole, p)) return p;

        for (long b = 0, g = 0; b < numBlocks; b++, g += 4) {
            if (hy < blockBBox[g + 1] || hy > blockBBox[g + 3] || blockBBox[g] > hx || blockBBox[g + 2] <= qx) continue;

            Node* stop = liveBlockStop(b);

            p = liveBlockHead(b);
            do {
                if (p->prev->next == p) {
                    if (equals(hole, p->next)) return p->next;
                    else if (hy <= p->y && hy >= p->next->y && p->next->y != p->y) {
                        const double x = p->x + (hy - p->y) * (p->next->x - p->x) / (p->next->y - p->y);
                        if (x <= hx && x > qx) {
                            qx = x;
                            m = p->x < p->next->x ? p : p->next;
                            if (x == hx) return m;
                        }
                    }
                }
                p = p->next;
            } while (p != stop);
        }

        if (!m) return nullptr;

        const double mx = m->x;
        const double my = m->y;
        const double tminY = std::min(hy, my);
        const double tmaxY = std::max(hy, my);
        double tanMin = std::numeric_limits<double>::infinity();

        for (long b = 0, g = 0; b < numBlocks; b++, g += 4) {
            if (blockBBox[g + 2] < mx || blockBBox[g] > hx || blockBBox[g + 3] < tminY || blockBBox[g + 1] > tmaxY) continue;

            Node* stop = liveBlockStop(b);

            p = liveBlockHead(b);
            do {
                if (p->prev->next == p && hx >= p->x && p->x >= mx && hx != p->x &&
                    pointInTriangle(hy < my ? hx : qx, hy, mx, my, hy < my ? qx : hx, hy, p->x, p->y)) {

                    const double tan = std::fabs(hy - p->y) / (hx - p->x);

                    if ((locallyInside(p, hole) || (p->y == hy && p->next->y == hy && p->next->x > hx)) &&
                        (tan < tanMin || (tan == tanMin && (p->x > m->x || (p->x == m->x && sectorContainsSector(m, p)))))) {
                        m = p;
                        tanMin = tan;
                    }
                }

                p = p->next;
            } while (p != stop);
        }

        return m;
    }

    void indexCurve(Node* start, double minX, double minY, double invSize) {
        Node* p = start;
        sortArr.clear();
        do {
            p->z = zOrder(p->x, p->y, minX, minY, invSize);
            sortArr.push_back(p);
            p = p->next;
        } while (p != start);
        const size_t n = sortArr.size();

        sortNodes(n);

        Node* prev = nullptr;
        for (size_t i = 0; i < n; i++) {
            Node* node = sortArr[i];
            node->prevZ = prev;
            if (prev) prev->nextZ = node;
            prev = node;
        }
        prev->nextZ = nullptr;
    }

    void sortNodes(size_t n) {
        if (n <= 32) {
            for (size_t i = 1; i < n; i++) {
                Node* node = sortArr[i];
                const int32_t z = node->z;
                long j = (long)i - 1;
                while (j >= 0 && sortArr[j]->z > z) { sortArr[j + 1] = sortArr[j]; j--; }
                sortArr[j + 1] = node;
            }
            return;
        }

        if (zArr.size() < n) {
            zArr.resize(n);
            zBuf.resize(n);
        }
        if (sortBuf.size() < n) sortBuf.resize(n);
        for (size_t i = 0; i < n; i++) zArr[i] = (uint32_t)sortArr[i]->z;

        radixPass(n, sortArr, zArr, sortBuf, zBuf, 0);
        radixPass(n, sortBuf, zBuf, sortArr, zArr, 8);
        radixPass(n, sortArr, zArr, sortBuf, zBuf, 16);
        radixPass(n, sortBuf, zBuf, sortArr, zArr, 24);
    }

    void radixPass(size_t n, std::vector<Node*>& src, std::vector<uint32_t>& srcZ,
                   std::vector<Node*>& dst, std::vector<uint32_t>& dstZ, int shift) {
        std::fill(counts, counts + 256, 0u);
        for (size_t i = 0; i < n; i++) counts[(srcZ[i] >> shift) & 0xff]++;
        uint32_t sum = 0;
        for (int b = 0; b < 256; b++) { const uint32_t c = counts[b]; counts[b] = sum; sum += c; }
        for (size_t i = 0; i < n; i++) {
            const uint32_t z = srcZ[i];
            const uint32_t pos = counts[(z >> shift) & 0xff]++;
            dst[pos] = src[i];
            dstZ[pos] = z;
        }
    }

    Node* splitPolygon(Node* a, Node* b) {
        Node* a2 = createNode(a->i, a->x, a->y);
        Node* b2 = createNode(b->i, b->x, b->y);
        Node* an = a->next;
        Node* bp = b->prev;

        a->next = b;
        b->prev = a;

        a2->next = an;
        an->prev = a2;

        b2->next = a2;
        a2->prev = b2;

        bp->next = b2;
        b2->prev = bp;

        return b2;
    }
};

}  // namespace earcut_detail

// Triangulate a flat polygon (outer ring then holes); holeIndices are vertex (not coordinate) indices.
inline std::vector<uint32_t> earcut(const std::vector<double>& data, const std::vector<uint32_t>& holeIndices, int dim = 2) {
    earcut_detail::Earcut e;
    return e.run(data, holeIndices, dim);
}

}  // namespace geo
