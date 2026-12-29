/** aggregate a big .heapsnapshot (over Node's string limit) by type/constructor: node --max-old-space-size=8192 tools/.snapstat.mjs file [top] */
import { readFileSync } from 'node:fs'
const buf = readFileSync(process.argv[2])
const find = (s, from = 0) => buf.indexOf(Buffer.from(s), from)
const meta = JSON.parse(buf.subarray(find('{"snapshot":') + 12, buf.lastIndexOf(Buffer.from('}'), find('"nodes":[')) + 1).toString())
const f = meta.meta.node_fields, NF = f.length, types = meta.meta.node_types[0]
const iT = f.indexOf('type'), iN = f.indexOf('name'), iS = f.indexOf('self_size')
let p = find('"nodes":[') + 9
const end = find(']', p)
const nodes = new Float64Array(meta.node_count * NF)
let n = 0, v = 0, inNum = false
for (; p < end; p++) { const c = buf[p]; if (c >= 48 && c <= 57) { v = v * 10 + c - 48; inNum = true } else if (inNum) { nodes[n++] = v; v = 0; inNum = false } }
if (inNum) nodes[n++] = v
const sp = find('"strings":[') + 10
const strings = JSON.parse(buf.subarray(sp, buf.lastIndexOf(Buffer.from(']')) + 1).toString())
const by = new Map(); let total = 0
for (let i = 0; i < n; i += NF) {
  const t = types[nodes[i + iT]], sz = nodes[i + iS]; total += sz
  const nm = strings[nodes[i + iN]] ?? ''
  const k = t === 'object' || t === 'closure' ? `${t}:${nm.slice(0, 50)}` : t === 'native' ? `native:${nm.slice(0, 40)}` : t
  by.set(k, (by.get(k) ?? 0) + sz)
}
console.log(`snapshot self total ${Math.round(total / 1048576)} MB, ${n / NF} nodes`)
for (const [k, s] of [...by].sort((a, b) => b[1] - a[1]).slice(0, Number(process.argv[3] ?? 40))) console.log(`${(s / 1048576).toFixed(1).padStart(7)} MB  ${k}`)
// the biggest array buffers, and a size histogram
const ab = []
for (let i = 0; i < n; i += NF) if (types[nodes[i + iT]] === 'native' && (strings[nodes[i + iN]] ?? '').includes('JSArrayBufferData')) ab.push(nodes[i + iS])
ab.sort((a, b) => b - a)
console.log(`array buffers: ${ab.length}, top 25 (MB):`, ab.slice(0, 25).map((s) => (s / 1048576).toFixed(1)).join(' '))
const hist = new Map()
for (const s of ab) { const k = s >= 1048576 ? '>=1MB' : s >= 65536 ? '64k-1MB' : s >= 4096 ? '4k-64k' : '<4k'; hist.set(k, (hist.get(k) ?? 0) + s) }
console.log('by size:', [...hist].map(([k, s]) => `${k} ${(s / 1048576).toFixed(0)} MB`).join(', '))
// who holds the biggest buffers: two levels of retainers, with the property names
{
  const ef = meta.meta.edge_fields, EF = ef.length, etypes = meta.meta.edge_types[0]
  const iEC = f.indexOf('edge_count'), eT = ef.indexOf('type'), eN = ef.indexOf('name_or_index'), eTo = ef.indexOf('to_node')
  let q = find('"edges":[') + 9
  const qend = find(']', q)
  const edges = new Float64Array(meta.edge_count * EF)
  let m = 0, w = 0, num = false
  for (; q < qend; q++) { const c = buf[q]; if (c >= 48 && c <= 57) { w = w * 10 + c - 48; num = true } else if (num) { edges[m++] = w; w = 0; num = false } }
  if (num) edges[m++] = w
  const want = new Map()
  const bigs = []
  for (let i = 0; i < n; i += NF) if (types[nodes[i + iT]] === 'native' && (strings[nodes[i + iN]] ?? '').includes('JSArrayBufferData') && nodes[i + iS] >= Number(process.argv[4] ?? 2.5) * 1048576 && nodes[i + iS] < Number(process.argv[5] ?? 1e9) * 1048576) bigs.push(i)
  const holders = new Map() // node offset → [from offset, edge name]
  const targets = new Set(bigs)
  const scan = () => {
    let e = 0
    for (let i = 0; i < n; i += NF) {
      const ec = nodes[i + iEC]
      for (let k = 0; k < ec; k++, e += EF) {
        const to = edges[e + eTo]
        if (targets.has(to) && !holders.has(to)) { const et = etypes[edges[e + eT]]; holders.set(to, [i, et === 'element' || et === 'hidden' ? `[${edges[e + eN]}]` : strings[edges[e + eN]]]) }
      }
    }
  }
  const label = (i) => `${types[nodes[i + iT]]}:${(strings[nodes[i + iN]] ?? '').slice(0, 40)}`
  scan()
  for (let lvl = 0; lvl < 4; lvl++) { for (const [, [from]] of [...holders]) targets.add(from); scan() }
  const agg = new Map()
  for (const b of bigs) {
    const chain = []; let at = b
    for (let lvl = 0; lvl < 5 && holders.has(at); lvl++) { const [from, nm] = holders.get(at); chain.push(`${String(nm).replace(/@\d+/g, '').replace(/^\[\d+\]$/, '[]').slice(0, 30)} ← ${label(from).replace(/@\d+/g, '')}`); at = from }
    const k = chain.join('  |  ')
    const a = agg.get(k) ?? [0, 0]; a[0] += nodes[b + iS]; a[1]++; agg.set(k, a)
  }
  for (const [k, [sz, c]] of [...agg].sort((x, y) => y[1][0] - x[1][0]).slice(0, 14)) console.log(`${(sz / 1048576).toFixed(1).padStart(6)} MB ×${c}: ${k}`)
}
