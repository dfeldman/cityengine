// The fonts in a file: one, or all of a collection (.ttc), each as a file of its own, with what a browser needs to find it. A browser takes
// only the first font of a collection. The old resource files (.dfont) hold fonts too.

const tag = (b, at) => b.toString('latin1', at, at + 4)

/** one font of a collection as a file: its tables one after the other, with the offsets put right */
function alone(b, at) {
  const n = b.readUInt16BE(at + 4), head = Buffer.from(b.subarray(at, at + 12 + 16 * n)), parts = [head]
  let end = head.length
  for (let i = 0; i < n; i++) {
    const r = 12 + 16 * i, from = b.readUInt32BE(at + r + 8), length = b.readUInt32BE(at + r + 12), padded = Buffer.alloc((length + 3) & ~3)
    b.copy(padded, 0, from, from + length)
    head.writeUInt32BE(end, r + 8)
    parts.push(padded); end += padded.length
  }
  return Buffer.concat(parts)
}

/** {name: [offset, length]} of its tables */
function tables(b) {
  return Object.fromEntries(Array.from({ length: b.readUInt16BE(4) }, (_, i) => [tag(b, 12 + 16 * i), [b.readUInt32BE(20 + 16 * i), b.readUInt32BE(24 + 16 * i)]]))
}

/** the weights of a variable font: `100 900` */
function range(b, fvar) {
  if (!fvar) return
  for (let i = 0, at = fvar + b.readUInt16BE(fvar + 4); i < b.readUInt16BE(fvar + 8); i++, at += b.readUInt16BE(fvar + 10)) {
    if (tag(b, at) === 'wght') return `${b.readInt32BE(at + 4) / 65536} ${b.readInt32BE(at + 12) / 65536}`
  }
}

function about(bytes) {
  const t = tables(bytes), [name] = t.name, [os2] = t['OS/2'] ?? [0], names = {}
  const n = bytes.readUInt16BE(name + 2), texts = name + bytes.readUInt16BE(name + 4)
  for (let i = 0; i < n; i++) {
    const r = name + 6 + 12 * i, platform = bytes.readUInt16BE(r), language = bytes.readUInt16BE(r + 4), id = bytes.readUInt16BE(r + 6)
    const raw = bytes.subarray(texts + bytes.readUInt16BE(r + 10), texts + bytes.readUInt16BE(r + 10) + bytes.readUInt16BE(r + 8))
    if (platform === 3 && language === 0x409) names[id] = Buffer.from(raw).swap16().toString('utf16le')
    else if (platform === 1 && language === 0) names[id] ??= raw.toString('latin1')
  }
  const mac = bytes.readUInt16BE(t.head[0] + 44)   // bold, italic
  return {
    bytes, family: names[16] ?? names[1],
    weight: range(bytes, t.fvar?.[0]) ?? Math.min(1000, Math.max(1, (os2 && bytes.readUInt16BE(os2 + 4)) || (mac & 1 ? 700 : 400))), italic: !!(mac & 2),
    stretch: ['', '50%', '62.5%', '75%', '87.5%', '100%', '112.5%', '125%', '150%', '200%'][os2 ? bytes.readUInt16BE(os2 + 6) : 5] || '100%',
  }
}

export function faces(b) {
  if (tag(b, 0) === 'ttcf') return Array.from({ length: b.readUInt32BE(8) }, (_, i) => about(alone(b, b.readUInt32BE(12 + 4 * i))))
  if (b.readUInt32BE(0) !== 0x100) return [about(b)]
  const data = b.readUInt32BE(0), map = b.readUInt32BE(4), types = map + b.readUInt16BE(map + 24), out = []   // a resource file
  for (let i = 0; i <= b.readUInt16BE(types); i++) {
    const r = types + 2 + 8 * i
    if (tag(b, r) !== 'sfnt') continue
    for (let k = 0; k <= b.readUInt16BE(r + 4); k++) {
      const at = data + (b.readUInt32BE(types + b.readUInt16BE(r + 6) + 12 * k + 4) & 0xffffff)
      out.push(about(alone(Buffer.from(b.subarray(at + 4, at + 4 + b.readUInt32BE(at))), 0)))
    }
  }
  return out
}
