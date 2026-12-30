# castfile.py: reads a cast.bin (people-bake.cpp, geo/cast.hpp) cut into its people, without changing a byte.  parts(FILE) -> head (magic .. motion), [bytes of each person], town (people before the beach's own)
import struct, zlib
LODS, BONES = 3, 21
PERSON = 32 + 8 + 16 + 12 + 5 * 16 + BONES * 12      # name, tags, height male age african, hair, wear, joints
VERTEX = 22                                          # 3 places, 2 texture places (16 bit); zones, normal 3, mat, bone 3, layer, ao, weight 2
def raw(path):
    b = open(path, 'rb').read(); n, z = struct.unpack_from('<II', b); r = zlib.decompress(b[8:8 + z]); assert len(r) == n; return r
def parts(path):
    r = raw(path); magic, town, layers, clips = struct.unpack_from('<4I', r); assert magic == 0x54534143; at = 16 + BONES * 12
    for _ in range(clips): frames = struct.unpack_from('<I', r, at + 20)[0]; at += 32 + frames * BONES * 8 + frames * 12 + frames * 2
    head, people = r[:at], []
    def person(at):
        e = at + PERSON
        for _ in range(LODS): nv, ni = struct.unpack_from('<II', r, e); e += 32 + nv * VERTEX + ni * 2
        people.append(r[at:e]); return e
    for _ in range(town): at = person(at)
    if at < len(r):
        mark, n = struct.unpack_from('<II', r, at); assert mark == 0x43414542; at += 8
        for _ in range(n): at = person(at)
    assert at == len(r), (at, len(r)); return head, people, town
def clips(head):      # the motions, each as its bytes, in order of name: two bakes may put them in another order
    out, at = [], 16 + BONES * 12
    for _ in range(struct.unpack_from('<4I', head)[3]): n = 32 + struct.unpack_from('<I', head, at + 20)[0] * (BONES * 8 + 14); out.append(head[at:at + n]); at += n
    return sorted(out)
def write(path, head, people, town):
    r = head + b''.join(people[:town]) + (struct.pack('<II', 0x43414542, len(people) - town) + b''.join(people[town:]) if len(people) > town else b''); z = zlib.compress(r, 9); open(path, 'wb').write(struct.pack('<II', len(r), len(z)) + z)
def name(p): return p[:32].split(b'\0')[0].decode()
def tags(p): return p[32:40].split(b'\0')[0].decode()
def layers(head): return struct.unpack_from('<I', head, 8)[0]
def _plane16(np, b, k): lo = np.frombuffer(b, np.uint8, k); hi = np.frombuffer(b, np.uint8, k, k); return np.cumsum(lo.astype(np.uint16) | (hi.astype(np.uint16) << 8), dtype=np.uint16)
def meshes(np, p):      # per level: texture places (n,2) 0..1, layer (n), triangles (m,3)
    out, at = [], PERSON
    for _ in range(LODS):
        nv, ni = struct.unpack_from('<II', p, at); at += 32; uv = np.stack([_plane16(np, p[at + nv * (6 + 2 * e):], nv) for e in (0, 1)], 1) / 65535.; lay = np.cumsum(np.frombuffer(p, np.uint8, nv, at + nv * (10 + 1 + 3 + 1 + 3)), dtype=np.uint8); ix = _plane16(np, p[at + nv * VERTEX:], ni).reshape(-1, 3); out.append((uv, lay, ix)); at += nv * VERTEX + ni * 2
    return out
