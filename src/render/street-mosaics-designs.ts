/**
 * THE MOSAIC DESIGNS for render/street-mosaics.ts: small pixel-tile panels (owner, 2026-12-04: "more french flag mosaics ... we
 * want to make it feel like Paris!"). Every one is our own: a grid of square tiles with grout lines, a flag, a cocarde, a baguette.
 * None is a real artist's piece. Pure drawing code (no Babylon), so the data tool can list the names.
 * A design draws itself into a w×h px rectangle of a canvas; alpha is the shape (the shader discards below 0.5).
 */
export interface MosaicDesign {
  /** width over height of the panel */
  aspect: number
  /** a French flag or its colours (the flag-theme share) */
  flag: boolean
  draw(ctx: CanvasRenderingContext2D, x: number, y: number, w: number, h: number): void
}

const BLUE = '#1c3f9e', WHITE = '#f3f0e6', RED = '#d1222f', GROUT = '#6d6a64', NAVY = '#14224f'
type Fill = string | null

function rng(seed: number): () => number {
  let s = seed >>> 0
  return () => { s = (s + 0x6d2b79f5) >>> 0; let t = Math.imul(s ^ (s >>> 15), 1 | s); t ^= t + Math.imul(t ^ (t >>> 7), 61 | t); return ((t ^ (t >>> 14)) >>> 0) / 4294967296 }
}

/** A gw×gh grid of tiles; `fn` gives each tile's colour, or null for none. A slight per-tile tone and a grout gap. */
function grid(ctx: CanvasRenderingContext2D, x: number, y: number, w: number, h: number, gw: number, gh: number,
  fn: (i: number, j: number) => Fill, grout = true): void {
  const tw = w / gw, th = h / gh
  const r = rng(gw * 131 + gh)
  for (let j = 0; j < gh; j++) for (let i = 0; i < gw; i++) {
    const c = fn(i, j)
    const tone = (r() - 0.5) * 0.12
    if (!c) continue
    if (grout) { ctx.fillStyle = GROUT; ctx.fillRect(Math.floor(x + i * tw), Math.floor(y + j * th), Math.ceil(tw), Math.ceil(th)) }
    ctx.fillStyle = c
    ctx.fillRect(x + i * tw + 0.6, y + j * th + 0.6, tw - 1.2, th - 1.2)
    if (tone > 0) ctx.fillStyle = `rgba(255,255,255,${tone})`; else ctx.fillStyle = `rgba(0,0,0,${-tone})`
    ctx.fillRect(x + i * tw + 0.6, y + j * th + 0.6, tw - 1.2, th - 1.2)
  }
}

const band = (i: number, gw: number): string => (i < gw / 3 ? BLUE : i < (2 * gw) / 3 ? WHITE : RED)

/** a bitmap in strings: '.' none, others look up in `key` */
function bitmap(rows: string[], key: Record<string, string>, bg: Fill = null): MosaicDesign['draw'] {
  const gh = rows.length, gw = rows[0].length
  return (ctx, x, y, w, h) => grid(ctx, x, y, w, h, gw, gh, (i, j) => { const ch = rows[j][i]; return ch === '.' ? bg : key[ch] ?? bg })
}

/** the half of a sprite, mirrored: a seeded little creature */
function sprite(seed: number, gw: number, gh: number, cols: string[], bg: Fill): MosaicDesign['draw'] {
  const r = rng(seed)
  const half = Math.ceil(gw / 2)
  const cells: number[][] = []
  for (let j = 0; j < gh; j++) { cells.push([]); for (let i = 0; i < half; i++) cells[j].push(r() < 0.58 ? 1 : 0) }
  for (let j = 0; j < gh; j++) cells[j][half - 1] = j > 0 && j < gh - 1 ? 1 : cells[j][half - 1]
  const eye = Math.max(1, Math.floor(gh / 3))
  return (ctx, x, y, w, h) => grid(ctx, x, y, w, h, gw, gh, (i, j) => {
    const k = i < half ? i : gw - 1 - i
    if (j === eye && (k === 1 || k === 2) && i !== half - 1) return WHITE
    return cells[j][k] ? cols[0] : bg
  })
}

const dist = (i: number, j: number, cx: number, cy: number): number => Math.hypot(i + 0.5 - cx, j + 0.5 - cy)

const heart = (i: number, j: number, gw: number, gh: number): boolean => {
  const X = ((i + 0.5) / gw - 0.5) * 2.6, Y = (0.55 - (j + 0.5) / gh) * 2.6
  return (X * X + Y * Y - 1) ** 3 - X * X * Y ** 3 < 0
}

export const MOSAIC_DESIGNS: Record<string, MosaicDesign> = {
  // ---- the flags: several proportions, one waving (its rows step up and down), one on its pole ----
  flag32: { aspect: 1.5, flag: true, draw: (c, x, y, w, h) => grid(c, x, y, w, h, 15, 10, (i) => band(i, 15)) },
  flag21: { aspect: 2, flag: true, draw: (c, x, y, w, h) => grid(c, x, y, w, h, 24, 12, (i, j) => (j === 0 || j === 11 || i === 0 || i === 23 ? NAVY : band(i, 24))) },
  flagWave: { aspect: 1.45, flag: true, draw: (c, x, y, w, h) => grid(c, x, y, w, h, 20, 14, (i, j) => {
    const jj = j - Math.round(1.6 * Math.sin(i * 0.5))
    return jj < 2 || jj > 11 ? null : band(i, 20)
  }) },
  flagSquare: { aspect: 1, flag: true, draw: (c, x, y, w, h) => grid(c, x, y, w, h, 12, 12, (i, j) => (i === 0 || j === 0 || i === 11 || j === 11 ? NAVY : band(i - 1, 10))) },
  flagPole: { aspect: 1.1, flag: true, draw: (c, x, y, w, h) => grid(c, x, y, w, h, 18, 16, (i, j) => {
    if (i === 1) return '#8a6a3a'
    if (i < 2 || j < 1 || j > 9 || i > 16) return null
    return band(i - 2, 15)
  }) },
  cocarde: { aspect: 1, flag: true, draw: (c, x, y, w, h) => grid(c, x, y, w, h, 15, 15, (i, j) => {
    const d = dist(i, j, 7.5, 7.5)
    return d < 2.4 ? RED : d < 4.9 ? WHITE : d < 7.4 ? BLUE : null
  }) },
  heartTri: { aspect: 1.1, flag: true, draw: (c, x, y, w, h) => grid(c, x, y, w, h, 16, 14, (i, j) => heart(i, j, 16, 14) ? band(i, 16) : null) },
  // ---- Paris ----
  eiffel: { aspect: 0.6, flag: false, draw: (c, x, y, w, h) => grid(c, x, y, w, h, 12, 20, (i, j) => {
    const t = j / 19, hw = 0.45 + 5.1 * t ** 2.4, dx = Math.abs(i + 0.5 - 6)
    let on = dx < hw + ((Math.abs(t - 0.4) < 0.04 || Math.abs(t - 0.66) < 0.04) ? 0.9 : 0) && dx > hw - 1.6 - t * 1.5 + (t < 0.2 ? 2 : 0)
    if (t > 0.78 && dx < hw * 0.5) on = false
    if (j >= 5 && (j === 8 || j === 13) && dx < hw + 0.9) on = true
    return on ? NAVY : '#5a8fdc'
  }) },
  baguette: { aspect: 2.6, flag: false, draw: bitmap([
    '..aaaaaaaaaaaaaaaaaaaa..',
    '.aabaabaabaabaabaabaaaa.',
    'aaabaabaabaabaabaabaaaaa',
    '.aabaabaabaabaabaabaaaa.',
    '..aaaaaaaaaaaaaaaaaaaa..',
  ], { a: '#dfa94a', b: '#a8691e' }) },
  rooster: { aspect: 0.9, flag: false, draw: bitmap([
    '......rr......',
    '.....rrr......',
    '....rrbyy.....',
    '.....bbb......',
    '.rr..bbbb.....',
    'rrr.bbbbbb....',
    'rrrrbbwwbbb...',
    'rrrbbwwwwbb...',
    '.rrbbbwwbbb...',
    '..rbbbbbbb....',
    '...yyyyyyy....',
    '....y...y.....',
    '....y...y.....',
    '...yy..yy.....',
  ], { r: RED, b: BLUE, y: '#e3b02a', w: WHITE }, '#e9e2cf') },
  plaque: { aspect: 2.4, flag: false, draw: (c, x, y, w, h) => {
    c.fillStyle = WHITE; c.fillRect(x, y, w, h)
    c.fillStyle = '#143f8c'; c.fillRect(x + 3, y + 3, w - 6, h - 6)
    c.strokeStyle = WHITE; c.lineWidth = Math.max(2, h * 0.04); c.strokeRect(x + 7, y + 7, w - 14, h - 14)
    c.fillStyle = WHITE; c.textAlign = 'center'; c.textBaseline = 'middle'
    c.font = `700 ${Math.floor(h * 0.3)}px Arial, sans-serif`; c.fillText('RUE DES', x + w / 2, y + h * 0.36)
    c.fillText('CARREAUX', x + w / 2, y + h * 0.68)
  } },
  // ---- pixel pets, faces and stars in bright tile colours ----
  smiley: { aspect: 1, flag: false, draw: (c, x, y, w, h) => grid(c, x, y, w, h, 12, 12, (i, j) => {
    const d = dist(i, j, 6, 6)
    if (d > 6) return null
    if (j === 4 && (i === 4 || i === 7)) return NAVY
    if (j === 5 && (i === 4 || i === 7)) return NAVY
    if (j === 8 && (i === 3 || i === 8)) return NAVY
    if (j === 9 && i >= 4 && i <= 7) return NAVY
    return '#f2c618'
  }) },
  star: { aspect: 1, flag: false, draw: (c, x, y, w, h) => grid(c, x, y, w, h, 13, 13, (i, j) => {
    const a = Math.atan2(j + 0.5 - 6.5, i + 0.5 - 6.5), d = dist(i, j, 6.5, 6.5)
    const R = 3.4 + 2.9 * Math.abs(Math.cos(2.5 * (a + Math.PI / 2))) ** 1.4
    return d < R ? '#f2c618' : '#2a8fb0'
  }) },
  alienA: { aspect: 1.2, flag: false, draw: sprite(11, 11, 9, ['#7a2bb8'], '#f1ecdc') },
  alienB: { aspect: 1, flag: false, draw: sprite(29, 9, 9, ['#2fa84f'], '#16203f') },
  fish: { aspect: 1.6, flag: false, draw: bitmap([
    '...oooo......o.',
    '.ooooooooo..oo.',
    'ooowoooooooooo.',
    'oooooooooooooo.',
    '.ooooooooo..oo.',
    '...oooo......o.',
  ], { o: '#ee7d1f', w: NAVY }, '#3d7fd0') },
  cat: { aspect: 1.1, flag: false, draw: bitmap([
    '.a.........a.',
    '.aa.......aa.',
    '.aaaaaaaaaaa.',
    '.aaaaaaaaaaa.',
    '.aagaaaaagaa.',
    '.aaaaapaaaaa.',
    '.aaaaaaaaaaa.',
    '..aaaaaaaaa..',
    '...aaaaaaa...',
  ], { a: '#d9d4c8', g: '#2fa84f', p: '#e86d8f' }, '#7a2bb8') },
}

const FLAGS = Object.keys(MOSAIC_DESIGNS).filter((k) => MOSAIC_DESIGNS[k].flag)
const OTHERS = Object.keys(MOSAIC_DESIGNS).filter((k) => !MOSAIC_DESIGNS[k].flag)
/** the share of mosaics that are flag-themed, where nothing says otherwise */
export const FLAG_SHARE = 0.36

const hash = (n: number, s: number): number => { let h = Math.imul(n ^ Math.imul(s, 0x27d4eb2d), 0x9e3779b1); h ^= h >>> 15; h = Math.imul(h, 0x85ebca6b); return ((h ^ (h >>> 13)) >>> 0) / 4294967296 }

/** A design for OSM id `id`: a flag where the text says drapeau, else flag-themed FLAG_SHARE of the time; a ground piece is a cocarde or a tricolore only. */
export function designFor(id: number, o: { flag: boolean; ground: boolean }): string {
  if (o.ground) return hash(id, 1) < 0.5 ? 'cocarde' : hash(id, 2) < 0.5 ? 'flag32' : 'heartTri'
  if (o.flag || hash(id, 1) < FLAG_SHARE) return FLAGS[Math.floor(hash(id, 4) * FLAGS.length)]
  return OTHERS[Math.floor(hash(id, 5) * OTHERS.length)]
}
