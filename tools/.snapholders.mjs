/** which holders (constructor.property) retain the most small values of a type: node --max-old-space-size=8192 tools/.snapholders.mjs file [types=number,array,string,object:Object] */
import { readFileSync } from 'node:fs'
const buf = readFileSync(process.argv[2])
const find = (s, from = 0) => buf.indexOf(Buffer.from(s), from)
const meta = JSON.parse(buf.subarray(find('{"snapshot":') + 12, buf.lastIndexOf(Buffer.from('}'), find('"nodes":[')) + 1).toString())
const f = meta.meta.node_fields, NF = f.length, types = meta.meta.node_types[0]
const iT = f.indexOf('type'), iN = f.indexOf('name'), iS = f.indexOf('self_size'), iEC = f.indexOf('edge_count')
const ints = (key, count) => { let p = find(key) + key.length; const end = find(']', p); const a = new Float64Array(count); let n = 0, v = 0, num = false; for (; p < end; p++) { const c = buf[p]; if (c >= 48 && c <= 57) { v = v * 10 + c - 48; num = true } else if (num) { a[n++] = v; v = 0; num = false } } if (num) a[n++] = v; return a }
const nodes = ints('"nodes":[', meta.node_count * NF)
const ef = meta.meta.edge_fields, EF = ef.length, etypes = meta.meta.edge_types[0]
const edges = ints('"edges":[', meta.edge_count * EF)
const strings = JSON.parse(buf.subarray(find('"strings":[') + 10, buf.lastIndexOf(Buffer.from(']')) + 1).toString())
const want = new Set((process.argv[3] ?? 'number,array,string,object:Object').split(','))
const kind = (i) => { const t = types[nodes[i + iT]]; return t === 'object' ? `object:${strings[nodes[i + iN]]}` : t }
const label = (i) => { const t = types[nodes[i + iT]]; return t === 'object' || t === 'closure' ? (strings[nodes[i + iN]] || t).slice(0, 30) : t }
const by = new Map(), owned = new Uint8Array(meta.node_count), ownerOf = new Int32Array(meta.node_count).fill(-1), ownerEdge = new Array(meta.node_count)
let e = 0
for (let i = 0; i < nodes.length; i += NF) {
  const ec = nodes[i + iEC], from = label(i)
  for (let k = 0; k < ec; k++, e += EF) {
    const et = etypes[edges[e]]
    if (et === 'weak' || et === 'shortcut') continue
    const to = edges[e + 2], ti = to / NF
    if (owned[ti]) continue
    const kk = kind(to)
    if (!want.has(kk)) continue
    owned[ti] = 1
    ownerOf[ti] = i / NF
    const nm = et === 'element' || et === 'hidden' ? '[]' : String(strings[edges[e + 1]]).slice(0, 24)
    ownerEdge[ti] = nm
    by.set(ti, nm)
  }
}
// second pass: every owned value keyed by its owner's owner (two property hops up), so an array of points says whose it is
const parentName = (ni) => { const o = ownerOf[ni]; return o < 0 ? '?' : `${label(o * NF)}.${ownerEdge[o] ?? '?'}` }
const agg = new Map()
for (const [ti, nm] of by) {
  const o = ownerOf[ti]
  const key = `${kind(ti * NF).padEnd(14)} ${o < 0 ? '?' : parentName(o)} → ${label(o * NF)}.${nm}`
  agg.set(key, (agg.get(key) ?? 0) + nodes[ti * NF + iS])
}
for (const [k, s] of [...agg].sort((a, b) => b[1] - a[1]).slice(0, Number(process.argv[4] ?? 40))) console.log(`${(s / 1048576).toFixed(1).padStart(6)} MB  ${k}`)
