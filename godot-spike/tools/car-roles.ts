import { readFileSync, writeFileSync } from 'node:fs'
import { ARCHETYPES, randomSpec } from '/Users/dfeldman/assetkit/carkit/src/spec.ts'
import { buildBody } from '/Users/dfeldman/assetkit/carkit/src/geometry/body.ts'
// Rebuild each dumped carkit body with carkit's own builder (archetype, livery, seed found by exact position match) to get
// the per-vertex face role (0 trim, 1 paint, 2 roof, 3 glass, 4.. lamps/signs) the dump lacks; writes
// project/shaders/carkit.roles.bin for traffic.cpp. Run after every new dump:
//   node --experimental-strip-types godot-spike/tools/car-roles.ts ../godot-tools/dump/opera4
const D = process.argv[2] ?? '/Users/dfeldman/godot-tools/dump/opera4'
const j = JSON.parse(readFileSync(D + '.json', 'utf8')); const bin = readFileSync(D + '.bin')
const meshes = j.meshes.filter((m: any) => m.name.startsWith('carkit.') && m.name !== 'carkit.wheels')
const chunks: Buffer[] = []
for (const m of meshes) {
  const arch = m.name.split('.')[1]
  const pos = new Float32Array(bin.buffer.slice(bin.byteOffset + m.pos, bin.byteOffset + m.pos + m.v * 12))
  let hit = ''
  for (const a of ARCHETYPES) { if (a !== arch) continue
    for (const lv of ['none','transit','taxi','taxi-paris'] as const) for (let s = 1; s <= 12 && !hit; s++) {
      let b: any; try { b = buildBody(randomSpec(a as any, s, lv as any)).body } catch { continue }
      if (b.positions.length !== pos.length) continue
      let ok = true; for (let i = 0; i < pos.length; i++) if (Math.abs(b.positions[i] - pos[i]) > 1e-3) { ok = false; break }
      if (ok) { hit = lv + ' seed ' + s
        const nm = Buffer.from(m.name); const h = Buffer.alloc(1 + nm.length + 4); h[0] = nm.length; nm.copy(h, 1); h.writeUInt32LE(m.v, 1 + nm.length)
        chunks.push(h, Buffer.from(Uint8Array.from(b.roles))) }
    }
  }
  if (!hit) {  // keep the records in step with the loader: an unmatched body is all paint (no glass)
    const nm = Buffer.from(m.name); const h = Buffer.alloc(1 + nm.length + 4); h[0] = nm.length; nm.copy(h, 1); h.writeUInt32LE(m.v, 1 + nm.length)
    chunks.push(h, Buffer.alloc(m.v, 1))
  }
  console.log(m.name, hit || 'NO MATCH')
}
writeFileSync('/Users/dfeldman/cityengine/godot-spike/project/shaders/carkit.roles.bin', Buffer.concat(chunks))
