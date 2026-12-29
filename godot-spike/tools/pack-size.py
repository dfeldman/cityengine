#!/usr/bin/env python3
"""How small a dumped tile gets in a shipping format: quantise each stream, split into planes, then zstd.

usage: python3 godot-spike/tools/pack-size.py <tiles dir> [tile ...]   (default: every t_*.bin that is not _far)

Per mesh: positions to POS_Q metres relative to the mesh's bounding box (uint16 per axis when it fits, else uint32),
normals octahedral 2 x int8, uv and float colours half floats, 8-bit colours as they are, indices delta + zigzag
varints, instance matrices half floats (translation float32). Any other stream (crowd skinning, animation) is copied as is.
Every stream type goes in its own plane, so zstd sees like next to like. Prints raw, quantised and compressed sizes.
"""
import json, struct, sys, os, glob, subprocess, math, array

POS_Q = 0.01          # metres per position step
ZSTD = ['zstd', '-19', '--long=27', '-q', '-c']

def half(vals):
    return struct.pack('<%de' % len(vals), *[max(-65504.0, min(65504.0, v)) for v in vals])

def varint_deltas(idx):
    out = bytearray(); prev = 0
    for v in idx:
        d = v - prev; prev = v
        z = (d << 1) ^ (d >> 63)
        while z >= 0x80: out.append((z & 0x7f) | 0x80); z >>= 7
        out.append(z)
    return bytes(out)

def oct_n(x, y, z):
    s = abs(x) + abs(y) + abs(z) or 1.0
    u, v = x / s, y / s
    if z < 0: u, v = (1 - abs(v)) * math.copysign(1, u), (1 - abs(u)) * math.copysign(1, v)
    return max(-127, min(127, round(u * 127))), max(-127, min(127, round(v * 127)))

def pack_tile(base):
    meta = json.load(open(base + '.json')); b = open(base + '.bin', 'rb').read()
    planes = {k: bytearray() for k in ('pos', 'nrm', 'uv', 'col', 'colf', 'idx', 'inst', 'other', 'json')}
    known = {'pos', 'nrm', 'uv', 'col', 'colf', 'idx', 'thinM'}
    for m in meta['meshes']:
        nv, ni = m['v'], m['i']
        if 'pos' in m:
            p = struct.unpack_from('<%df' % (nv * 3), b, m['pos'])
            for a in range(3):
                c = p[a::3]; lo = min(c); q = [round((x - lo) / POS_Q) for x in c]
                fmt = 'H' if max(q) < 65536 else 'I'
                planes['pos'] += struct.pack('<f', lo) + array.array(fmt, q).tobytes()
        if 'nrm' in m:
            n = struct.unpack_from('<%df' % (nv * 3), b, m['nrm'])
            planes['nrm'] += bytes(bytearray(v & 0xff for i in range(nv) for v in oct_n(n[3 * i], n[3 * i + 1], n[3 * i + 2])))
        if 'uv' in m: planes['uv'] += half(struct.unpack_from('<%df' % (nv * 2), b, m['uv']))
        if 'col' in m: planes['col'] += b[m['col']:m['col'] + nv * 4]
        if 'colf' in m: planes['colf'] += half(struct.unpack_from('<%df' % (nv * 4), b, m['colf']))
        if 'idx' in m: planes['idx'] += varint_deltas(struct.unpack_from('<%dI' % ni, b, m['idx']))
        if m.get('thin') and 'thinM' in m:
            t = struct.unpack_from('<%df' % (m['thin'] * 16), b, m['thinM'])
            for k in range(m['thin']):
                r = t[16 * k:16 * k + 16]
                planes['inst'] += half(r[0:3] + r[4:7] + r[8:11]) + struct.pack('<3f', *r[12:15])
        # anything else the record points into the bin (crowd skinning, animation, per-copy colours): as it is
        OFFS = ('pos', 'nrm', 'uv', 'col', 'colf', 'idx', 'thinM', 'bi', 'bw', 'anim')
        here = sorted(m[k] for k in OFFS if k in m)
        for k in ('bi', 'bw', 'anim'):
            if k in m:
                off = m[k]; nxt = min([v for v in here if v > off] + [len(b)])
                planes['other'] += b[off:nxt]
    planes['json'] += json.dumps({k: v for k, v in meta.items() if k != 'meshes'}).encode() + json.dumps(
        [{k: v for k, v in m.items() if not isinstance(v, int) or k in ('v', 'i', 'thin', 'group', 'layer')} for m in meta['meshes']]).encode()
    q = sum(len(v) for v in planes.values())
    z = sum(len(subprocess.run(ZSTD, input=bytes(v), capture_output=True).stdout) for v in planes.values() if v)
    raw = len(b) + os.path.getsize(base + '.json')
    return raw, q, z, {k: len(v) for k, v in planes.items()}

if __name__ == '__main__':
    d = sys.argv[1]
    names = sys.argv[2:] or sorted(os.path.basename(f)[:-4] for f in glob.glob(d + '/t_*.bin') if '_far' not in f)
    R = Q = Z = 0
    for n in names:
        raw, q, z, planes = pack_tile(os.path.join(d, n))
        R += raw; Q += q; Z += z
        print(f'{n}: raw {raw / 1e6:.1f} MB, quantised {q / 1e6:.1f} MB, zstd {z / 1e6:.2f} MB  ' + ' '.join(f'{k}={v / 1e6:.1f}' for k, v in planes.items() if v))
    print(f'TOTAL {len(names)} tiles: raw {R / 1e6:.0f} MB, quantised {Q / 1e6:.0f} MB, zstd {Z / 1e6:.0f} MB ({Z / max(1, len(names)) / 1e6:.2f} MB/tile)')
