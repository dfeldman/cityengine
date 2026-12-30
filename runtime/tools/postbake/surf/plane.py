"""Fits level or evenly sloped planes to a paved area: one if it lies flat, else the area is halved along a line until each part does."""
import math

GOOD = 0.15       # m: nine of ten places of a part lie this near its plane
STEEP = 0.13      # the steepest plane that is still a square
LEVEL = 0.004     # a gentler slope is made level
LEAST = 60        # m2: no part smaller than this,
SHARE = 0.02      # nor than this share of the whole
DEEP = 10         # halvings at most, in the largest
GAIN = 0.85       # a halving has to bring the squared error to this share
FAR = 0.40        # m: and 49 of 50 this near, or there is a step or a bank in it
FEW = 5           # samples a plane needs


def solve(s):
    """least squares y = a + b x + c z from the sums (n, x, z, xx, xz, zz, y, xy, zy, yy) -> (a, b, c, squared error)"""
    n, x, z, xx, xz, zz, y, xy, zy, yy = s
    if n <= 0:
        return 0, 0, 0, 0
    mx, mz, my = x / n, z / n, y / n
    A, B, C, D, E = xx - n * mx * mx, xz - n * mx * mz, zz - n * mz * mz, xy - n * mx * my, zy - n * mz * my
    det = A * C - B * B
    b = c = 0
    if det > 1e-6 * max(1, A * C):
        b, c = (D * C - E * B) / det, (E * A - D * B) / det
    elif A + C > 1e-9:                       # all on one line: a slope along it
        k = (D * A + E * B) / (A * A + B * B) if A >= C else (D * B + E * C) / (B * B + C * C)
        b, c = (k, k * B / A) if A >= C else (k * B / C, k)
    err = yy - n * my * my - b * D - c * E
    return my - b * mx - c * mz, b, c, max(0, err)


def term(p, w=None):
    x, z, y, k = p
    w = k if w is None else w
    return (w, w * x, w * z, w * x * x, w * x * z, w * z * z, w * y, w * x * y, w * z * y, w * y * y)


def add(s, t, q=1):
    return tuple(a + q * b for a, b in zip(s, t))


ZERO = (0,) * 10


def robust(pts):
    """-> (a, b, c), the distance nine of ten samples stay under, and 49 of 50"""
    w = [p[3] for p in pts]
    for _ in range(6):
        s = ZERO
        for p, k in zip(pts, w):
            s = add(s, term(p, k))
        a, b, c, _ = solve(s)
        r = [abs(p[2] - a - b * p[0] - c * p[1]) for p in pts]
        mid = max(0.03, sorted(r)[len(r) // 2] * 1.5)
        w = [p[3] / (1 + (q / mid) ** 2) for p, q in zip(pts, r)]
    if math.hypot(b, c) < LEVEL:
        n = sum(w)
        a, b, c = sum(k * p[2] for p, k in zip(pts, w)) / n, 0, 0
        r = [abs(p[2] - a) for p in pts]
    r.sort()
    return (a, b, c), r[int(len(r) * 0.9)], r[int(len(r) * 0.98)]


def halve(pts, area, least):
    """the best line to part the samples: (nx, nz, d) with n.p < d on the first side; None if none helps"""
    some = pts[:: max(1, len(pts) // 500)]
    whole = solve(tuple(map(sum, zip(*[term(p) for p in some]))))[3]
    best, line = whole * GAIN, None
    margin = max(FEW, int(len(some) * min(0.45, least / max(area, 1))))
    for k in range(8):
        nx, nz = math.cos(k * math.pi / 8), math.sin(k * math.pi / 8)
        row = sorted((p[0] * nx + p[1] * nz, p) for p in some)
        terms = [term(p) for _, p in row]
        left, right = ZERO, tuple(map(sum, zip(*terms)))
        for i in range(len(row) - margin):
            left, right = add(left, terms[i]), add(right, terms[i], -1)
            if i + 1 < margin or (i % max(1, len(row) // 24)):
                continue
            e = solve(left)[3] + solve(right)[3]
            if e < best:
                best, line = e, (nx, nz, (row[i][0] + row[i + 1][0]) / 2)
    return line


def fit(pts, area, deep=None, least=LEAST):
    """-> [(cuts, plane, p90 or None when it is no square, n)], cuts: half planes (nx, nz, d, side) that bound the part"""
    if len(pts) < FEW:
        return []
    if deep is None:
        deep = min(DEEP, max(1, 3 + int(math.log2(max(1, area / 300)))))
        least = max(LEAST, SHARE * area)
    plane, off, far = robust(pts)
    good = off <= GOOD and far <= FAR and math.hypot(plane[1], plane[2]) <= STEEP
    if good:
        return [((), plane, off, len(pts))]
    line = halve(pts, area, least) if deep and area >= 2 * least else None
    if not line:
        return [((), plane, None, len(pts))]
    nx, nz, d = line
    out = []
    for side in (1, -1):
        part = [p for p in pts if (p[0] * nx + p[1] * nz - d) * side < 0]
        for cuts, pl, o, n in fit(part, area * len(part) / len(pts), deep - 1, least):
            out.append((((nx, nz, d, side),) + cuts, pl, o, n))
    return out


def clip(rings, cut):
    """the part of a polygon with holes on one side of a line: what is left of each ring, joined along the line two crossings at a time"""
    nx, nz, d, side = cut
    whole, chains = [], []
    for ring in rings:
        v = [(p[0] * nx + p[1] * nz - d) * side for p in ring]
        if all(q < 0 for q in v):
            whole.append(ring)
            continue
        n = len(ring)
        for i in range(n):
            if v[i - 1] < 0 or v[i] >= 0:
                continue                             # a chain begins where the ring comes over to this side
            chain, k = [cross(ring[i - 1], ring[i], v[i - 1], v[i])], i
            while v[k] < 0:
                chain.append(ring[k])
                k = (k + 1) % n
            chain.append(cross(ring[k - 1], ring[k], v[k - 1], v[k]))
            chains.append(chain)
    ends = sorted((p[0] * -nz + p[1] * nx, i, e) for i, c in enumerate(chains) for e, p in ((0, c[0]), (1, c[-1])))
    pair = {}
    for a, b in zip(ends[::2], ends[1::2]):
        pair[a[1:]], pair[b[1:]] = b[1:], a[1:]
    left = set(range(len(chains)))
    while left:
        i, e, ring = min(left), 0, []
        while i in left:
            left.remove(i)
            ring += chains[i] if e == 0 else chains[i][::-1]
            i, e = pair[i, 1 - e]
        whole.append(ring)
    return whole


def cross(a, b, va, vb):
    t = va / (va - vb)
    return (a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t)
