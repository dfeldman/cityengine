#!/usr/bin/env python3
"""metal_libs.py — the Metal programs compiled ahead (text -> .metallib), so that a Mac or an iPhone only has to make them fit its own card.

  python3 runtime/engine/tools/metal_libs.py [--slang metal_macos|metal_ios] [--jobs 4] [--strip FILE]

After bake_shaders.py. Reads build/shaders/<slang>.json, writes build/shaders/<slang>.libs: 8 letters "MTLLIBS1", a count, then {hash, offset, size} (3 x 8 bytes) a program, then the programs.
The hash is FNV-1a 64 of the program's text: a text that changed is simply not found and compiled by the game as before, so this file may be old but never wrong (engine/src/shader_libs.inl).
Each text is compiled once and kept in build/shaders/cache. Needs Xcode (the command line tools have no Metal compiler): without it nothing is written.
--strip FILE: also a copy of the bundle without the texts that are in the .libs, for a game to give away.
"""
import argparse, concurrent.futures as cf, hashlib, json, os, struct, subprocess, sys, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.normpath(HERE + '/../../build/shaders')
XCODE = os.environ.get('DEVELOPER_DIR', '/Applications/Xcode.app/Contents/Developer')
SDK = {'metal_macos': ('macosx', '-mmacosx-version-min=13.0'), 'metal_ios': ('iphoneos', '-mios-version-min=16.0')}
VERSION = '1'


def fnv(b):
    h = 1469598103934665603
    for c in b:
        h = ((h ^ c) * 1099511628211) & (2 ** 64 - 1)
    return h


def compile_one(a):
    text, slang, metal = a
    b = text.encode()
    kept = '%s/cache/%s-%s.metallib' % (OUT, hashlib.sha1((VERSION + slang).encode() + b).hexdigest()[:20], slang)
    if not os.path.exists(kept):
        with tempfile.TemporaryDirectory() as td:
            open(td + '/s.metal', 'w').write(text)
            sdk = subprocess.run(['xcrun', '--sdk', SDK[slang][0], '--show-sdk-path'], capture_output=True, text=True, env=dict(os.environ, DEVELOPER_DIR=XCODE)).stdout.strip()
            r = subprocess.run([metal, '-w', '-isysroot', sdk, SDK[slang][1], '-o', td + '/s.metallib', td + '/s.metal'], capture_output=True, text=True)
            if r.returncode:
                return fnv(b), None, r.stderr[:600]
            tmp = '%s.%d' % (kept, os.getpid())
            open(tmp, 'wb').write(open(td + '/s.metallib', 'rb').read())
            os.replace(tmp, kept)
    return fnv(b), kept, ''


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--slang', default='metal_macos', choices=list(SDK))
    ap.add_argument('--jobs', type=int, default=4)
    ap.add_argument('--strip')
    a = ap.parse_args()
    r = subprocess.run(['xcrun', '-f', 'metal'], capture_output=True, text=True, env=dict(os.environ, DEVELOPER_DIR=XCODE))
    if r.returncode:
        sys.exit('metal_libs: no Metal compiler (Xcode) here: the game compiles the texts itself')
    bundle = json.load(open('%s/%s.json' % (OUT, a.slang)))
    texts = sorted({s[k] for s in bundle['shaders'] for k in ('vs', 'fs')}, key=len, reverse=True)
    with cf.ProcessPoolExecutor(a.jobs) as ex:
        done = list(ex.map(compile_one, [(t, a.slang, r.stdout.strip()) for t in texts]))
    for h, kept, err in done:
        if not kept:
            print('FAIL %016x %s' % (h, err))
    done = sorted((h, kept) for h, kept, _ in done if kept)
    path = '%s/%s.libs' % (OUT, a.slang)
    at = 16 + 24 * len(done)
    with open(path + '.tmp', 'wb') as f:
        f.write(b'MTLLIBS1' + struct.pack('<Q', len(done)))
        for h, kept in done:
            n = os.path.getsize(kept)
            f.write(struct.pack('<QQQ', h, at, n))
            at += n
        for _, kept in done:
            f.write(open(kept, 'rb').read())
    os.replace(path + '.tmp', path)
    if a.strip:
        have = {h for h, _ in done}
        for s in bundle['shaders']:
            for k in ('vs', 'fs'):
                h = fnv(s[k].encode())
                s[k] = '#%016x' % h if h in have else s[k]
        json.dump(bundle, open(a.strip, 'w'))
    print('metal_libs: %d programs of %d texts, %.1f MB' % (len(done), len(texts), at / 1e6))


if __name__ == '__main__':
    main()
