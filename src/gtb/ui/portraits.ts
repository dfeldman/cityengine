/**
 * GTB character portraits: hand-authored inline SVG, head-and-shoulders on a 200×240 poster block.
 * Style: thick black outlines, 3–4 tone cel shading (tones derived from one base colour), a saturated
 * background block with a diagonal band. Moods only swap the mouth and brows.
 *   portraitSvg('zoe', 'happy') → '<svg …>' | null
 *   portraitIdFor('Tonton Gérard') → 'gerard'
 */
export type Mood = 'neutral' | 'happy' | 'angry' | 'sad' | 'smug'
type MouthV = 'flat' | 'smile' | 'grin' | 'frown' | 'snarl' | 'smirk'
type BrowV = 'flat' | 'up' | 'worry' | 'cross' | 'arch'

// ---- tunables ----
const K = '#141018' // outline
const OUT = 4 // outline width
const SHADE = 0.3 // shade tone: mix toward SHADE_TO
const DEEP = 0.52
const LIGHT = 0.32
const SHADE_TO = '#2a0c3a' // shadows lean purple, poster-style

const MOUTH: Record<Mood, MouthV> = { neutral: 'flat', happy: 'grin', sad: 'frown', angry: 'snarl', smug: 'smirk' }
const BROW: Record<Mood, BrowV> = { neutral: 'flat', happy: 'up', sad: 'worry', angry: 'cross', smug: 'arch' }

// ---- colour ----
const rgb = (h: string): number[] => [1, 3, 5].map(i => parseInt(h.slice(i, i + 2), 16))
const mix = (a: string, b: string, t: number): string => {
  const x = rgb(a), y = rgb(b)
  return '#' + x.map((v, i) => Math.round(v + (y[i] - v) * t).toString(16).padStart(2, '0')).join('')
}
const sh = (c: string, t = SHADE): string => mix(c, SHADE_TO, t)
const dp = (c: string): string => mix(c, SHADE_TO, DEEP)
const hl = (c: string, t = LIGHT): string => mix(c, '#ffffff', t)

// ---- primitives ----
let uid = 0
/** fill d with base, paint `inner` clipped to it, then outline it */
function cel(d: string, base: string, inner: string, sw = OUT): string {
  const id = 'gtbp' + (uid++).toString(36)
  return `<clipPath id="${id}"><path d="${d}"/></clipPath><path d="${d}" fill="${base}" stroke="none"/><g clip-path="url(#${id})" stroke="none">${inner}</g><path d="${d}" fill="none" stroke-width="${sw}"/>`
}
/** a right-hand shade sweep from x, plus an optional left highlight */
const sweep = (x: number, c: string, y0 = -10, y1 = 250): string =>
  `<path d="M${x},${y0} C${x + 26},${(y0 + y1) * 0.35} ${x - 6},${(y0 + y1) * 0.6} ${x - 30},${y1} L260,${y1} L260,${y0}Z" fill="${c}"/>`
const P = (d: string, fill = 'none', extra = ''): string => `<path d="${d}" fill="${fill}" ${extra}/>`
const C = (x: number, y: number, r: number, fill: string, extra = ''): string => `<circle cx="${x}" cy="${y}" r="${r}" fill="${fill}" ${extra}/>`
const E = (x: number, y: number, rx: number, ry: number, fill: string, extra = ''): string => `<ellipse cx="${x}" cy="${y}" rx="${rx}" ry="${ry}" fill="${fill}" ${extra}/>`
const NS = 'stroke="none"'

function bg(a: string, b: string, c?: string): string {
  return `<rect width="200" height="240" fill="${a}" stroke="none"/>${P('M-10,175 L210,30 L210,92 L-10,236Z', b, NS)}` +
    (c ? P('M-10,150 L210,5 L210,16 L-10,161Z', c, NS) : '')
}

function facePath(cx: number, cy: number, w: number, h: number, jaw: number): string {
  return `M${cx - w},${cy} C${cx - w},${cy - h * 1.1} ${cx + w},${cy - h * 1.1} ${cx + w},${cy} C${cx + w},${cy + h * 0.55} ${cx + w * jaw},${cy + h} ${cx},${cy + h} C${cx - w * jaw},${cy + h} ${cx - w},${cy + h * 0.55} ${cx - w},${cy}Z`
}
interface F { cx: number; cy: number; w: number; h: number; jaw: number; skin: string; ey: number; ex: number; my: number; mw: number }
function face(f: F, more = ''): string {
  const { cx, cy, w, h } = f
  return cel(facePath(cx, cy, w, h, f.jaw), f.skin,
    P(`M${cx + w * 0.3},${cy - h} C${cx + w * 0.95},${cy - h * 0.2} ${cx + w * 0.55},${cy + h * 0.6} ${cx - w * 0.15},${cy + h + 4} L${cx + w + 10},${cy + h + 10} L${cx + w + 10},${cy - h - 20}Z`, sh(f.skin)) +
    E(cx - w * 0.5, cy - h * 0.45, w * 0.22, h * 0.14, hl(f.skin, 0.25)) + more)
}
function ears(f: F, dy = 2): string {
  return [-1, 1].map(s => E(f.cx + s * (f.w + 1), f.ey + dy + 4, 7, 11, s > 0 ? sh(f.skin) : f.skin) +
    P(`M${f.cx + s * (f.w + 2)},${f.ey + dy} q${s * 4},4 0,10`, 'none', 'stroke-width="2.5"')).join('')
}
function neck(f: F, w = 13, bot = 190): string {
  const t = f.cy + f.h * 0.5
  return cel(`M${f.cx - w},${t} L${f.cx - w - 2},${bot} L${f.cx + w + 2},${bot} L${f.cx + w},${t}Z`, f.skin,
    E(f.cx, f.cy + f.h + 2, w + 10, 14, sh(f.skin)) + P(`M${f.cx + w * 0.3},${t} L${f.cx + w + 4},${t} L${f.cx + w + 4},${bot} L${f.cx + w * 0.5},${bot}Z`, sh(f.skin)))
}
function shoulders(base: string, inner = '', w = 0): string {
  const d = `M${4 - w},244 C${6 - w},198 ${42 - w},184 74,178 L126,178 C${158 + w},184 ${194 + w},198 ${196 + w},244Z`
  return cel(d, base, sweep(150, sh(base)) + P('M-5,244 L40,190 L60,244Z', hl(base, 0.18)) + inner)
}
interface EyeO { dx?: number; lid?: number; iris?: string; wing?: boolean; lash?: number; rx?: number }
function eyes(f: F, o: EyeO = {}): string {
  const { dx = 0, lid = 0.15, iris = '#3a2416', wing = false, lash = 3.5, rx = 7.5 } = o
  return [-1, 1].map(s => {
    const x = f.cx + s * f.ex, y = f.ey, ly = y - 5 + lid * 10
    return E(x, y, rx, 5, '#fff', 'stroke-width="2.5"') + C(x + dx, y + 0.6, 3.6, iris, NS) + C(x + dx, y + 0.6, 1.6, '#000', NS) +
      C(x + dx - 1.2, y - 0.8, 1.1, '#fff', NS) +
      (lid > 0.05 ? P(`M${x - rx - 1},${y - 6} L${x + rx + 1},${y - 6} L${x + rx + 1},${ly} Q${x},${ly + 2} ${x - rx - 1},${ly}Z`, f.skin, NS) : '') +
      P(`M${x - rx - 1},${lid > 0.05 ? ly : y} Q${x},${lid > 0.05 ? ly + 1.5 : y - 7} ${x + rx + 1},${lid > 0.05 ? ly : y}`, 'none', `stroke-width="${lash}"`) +
      (wing ? P(`M${x + s * rx},${lid > 0.05 ? ly : y - 1} l${s * 4},-3`, 'none', 'stroke-width="3"') : '')
  }).join('')
}
function brows(f: F, v: BrowV, col: string, thick = 6, lift = 0): string {
  const y = f.ey - 12 - lift
  const one = (s: number): string => {
    const xo = f.cx + s * (f.ex + 10), xi = f.cx + s * (f.ex - 9)
    let yo = y, yi = y, ym = y - 3
    if (v === 'up') { yo = y - 2; yi = y - 3; ym = y - 9 }
    if (v === 'worry') { yo = y + 2; yi = y - 7; ym = y - 3 }
    if (v === 'cross') { yo = y - 5; yi = y + 4; ym = y - 2 }
    if (v === 'arch') { if (s > 0) { yo = y - 4; yi = y - 7; ym = y - 12 } else { yo = y + 2; yi = y + 2; ym = y } }
    return P(`M${xo},${yo} Q${(xo + xi) / 2},${ym} ${xi},${yi}`, 'none', `stroke="${col}" stroke-width="${thick}"`)
  }
  return one(-1) + one(1)
}
function nose(f: F, ny: number, big = 1): string {
  const x = f.cx
  return P(`M${x + 1},${ny - 16 * big} Q${x + 8 * big},${ny - 2} ${x + 3},${ny + 2}`, 'none', 'stroke-width="3"') +
    P(`M${x - 6 * big},${ny + 1} Q${x - 2},${ny + 5} ${x + 5 * big},${ny + 2}`, 'none', 'stroke-width="3"')
}
function mouth(f: F, v: MouthV, lip?: string, teeth = '#fff'): string {
  const { cx: x, my: y, mw: w } = f
  const lipBase = lip ? E(x, y + 2, w * 0.8, 4.5, lip, NS) : ''
  switch (v) {
    case 'flat': return lipBase + P(`M${x - w},${y} Q${x},${y + 2} ${x + w},${y - 1}`, 'none', 'stroke-width="3.5"')
    case 'smile': return lipBase + P(`M${x - w - 2},${y - 3} Q${x},${y + 8} ${x + w + 2},${y - 3}`, 'none', 'stroke-width="3.5"')
    case 'frown': return lipBase + P(`M${x - w},${y + 5} Q${x},${y - 6} ${x + w},${y + 5}`, 'none', 'stroke-width="3.5"')
    case 'smirk': return lipBase + P(`M${x - w},${y + 1} Q${x + 2},${y + 4} ${x + w + 2},${y - 6}`, 'none', 'stroke-width="3.5"') +
      P(`M${x + w + 1},${y - 9} q3,3 1,6`, 'none', 'stroke-width="2.5"')
    case 'grin': return P(`M${x - w - 3},${y - 3} Q${x},${y - 1} ${x + w + 3},${y - 3} Q${x + w},${y + 16} ${x},${y + 16} Q${x - w},${y + 16} ${x - w - 3},${y - 3}Z`, '#5a1220', 'stroke-width="3.5"') +
      P(`M${x - w - 1},${y - 1.5} Q${x},${y} ${x + w + 1},${y - 1.5} Q${x + w - 2},${y + 6} ${x},${y + 6} Q${x - w + 2},${y + 6} ${x - w - 1},${y - 1.5}Z`, teeth, NS) +
      E(x, y + 12, w * 0.5, 3, '#d0505e', NS)
    case 'snarl': return P(`M${x - w},${y - 2} L${x + w},${y - 4} L${x + w - 2},${y + 7} L${x - w + 2},${y + 8}Z`, teeth, 'stroke-width="3.5"') +
      P(`M${x - w + 1},${y + 2.5} L${x + w - 1},${y + 1.5} M${x - 3},${y - 3} L${x - 3},${y + 8} M${x + 4},${y - 3} L${x + 4},${y + 7}`, 'none', 'stroke-width="1.8"')
  }
}
/** a fist seen from the front at (x,y) */
function fist(x: number, y: number, skin: string, r = 0): string {
  return `<g transform="translate(${x},${y}) rotate(${r})">` + cel('M-14,-10 Q-14,-16 -6,-16 L10,-16 Q16,-16 16,-8 L16,8 Q16,14 8,14 L-8,14 Q-14,14 -14,8Z', skin, P('M4,-20 L30,-20 L30,20 L4,20Z', sh(skin))) +
    P('M-14,-4 L8,-4 M-14,3 L8,3 M-12,9 L6,9', 'none', 'stroke-width="2.5"') + P('M-14,-10 Q-20,-2 -10,2', skin, 'stroke-width="3"') + '</g>'
}
function curls(pts: number[][], col: string, r = 11): string {
  return pts.map(([x, y, rr], i) => C(x, y, rr ?? r, i % 3 === 0 ? hl(col, 0.12) : col, 'stroke-width="3.5"') +
    P(`M${x - (rr ?? r) * 0.4},${y + 1} q${(rr ?? r) * 0.4},-${(rr ?? r) * 0.6} ${(rr ?? r) * 0.7},0`, 'none', `stroke="${hl(col, 0.35)}" stroke-width="2.5"`)).join('')
}
const text = (x: number, y: number, s: string, size: number, fill: string, extra = ''): string =>
  `<text x="${x}" y="${y}" font-family="Impact,Haettenschweiler,'Arial Black',sans-serif" font-size="${size}" text-anchor="middle" fill="${fill}" stroke="none" ${extra}>${s}</text>`

// ---- characters ----
type Draw = (m: MouthV, b: BrowV, mood: Mood) => string
interface Def { draw: Draw; neutral?: [MouthV, BrowV]; smug?: [MouthV, BrowV] }

const JM: Def = {
  neutral: ['smirk', 'flat'],
  draw: (m, b) => {
    const f: F = { cx: 100, cy: 108, w: 35, h: 50, jaw: 0.34, skin: '#e8b48c', ey: 106, ex: 15, my: 140, mw: 11 }
    const jersey = '#79aac4', hair = '#5a3a22'
    return bg('#e5412b', '#ffc21a', '#ffffff') +
      shoulders(jersey, `<rect x="0" y="210" width="200" height="17" fill="#f3e9c6"/>${text(100, 224, 'PÉDALE', 15, '#c22a2a', 'letter-spacing="3"')}` +
        P('M0,196 L60,180 L66,244 L0,244Z', hl(jersey, 0.45)) + P('M200,196 L140,180 L134,244 L200,244Z', '#5b86a0') +
        `<rect x="0" y="232" width="200" height="4" fill="#e5412b"/>`) +
      neck(f) + P('M78,178 Q100,194 122,178 L121,188 Q100,204 79,188Z', '#f3e9c6', 'stroke-width="3.5"') + P('M100,196 L100,244', 'none', 'stroke-width="3"') +
      ears(f) +
      face(f, P('M60,128 Q72,152 100,160 Q128,152 140,128 L140,170 L60,170Z', '#6a4a3a', 'opacity=".28"') +
        P('M115,118 q10,6 16,4', 'none', `stroke="${dp(f.skin)}" stroke-width="3"`)) +
      // sideburns + hair poking under the cap
      P('M65,92 L63,116 L69,110 L70,94Z M135,92 L137,116 L131,110 L130,94Z', hair, 'stroke-width="3"') +
      // backwards cap: flipped brim behind, dome, stripes
      P('M70,64 Q100,26 132,62 Q100,48 70,64Z', '#c22a2a') +
      cel('M63,92 C60,52 140,52 137,92 Q100,82 63,92Z', '#f4f1ea', '<rect x="90" y="40" width="20" height="60" fill="#c22a2a"/><rect x="84" y="40" width="6" height="60" fill="#2a58b8"/><rect x="110" y="40" width="6" height="60" fill="#2a58b8"/>' + sweep(122, 'rgba(60,20,80,.25)')) +
      P('M63,92 Q100,82 137,92 L136,97 Q100,88 64,97Z', '#2a58b8', 'stroke-width="3"') +
      eyes(f, { lid: 0.42, iris: '#4a7a3a' }) + brows(f, b, hair, 6) + nose(f, 126) + mouth(f, m) +
      P('M80,158 Q100,166 120,158', 'none', `stroke="${dp(f.skin)}" stroke-width="2.5"`)
  },
}

const ZOE: Def = {
  neutral: ['flat', 'arch'],
  draw: (m, b) => {
    const f: F = { cx: 100, cy: 110, w: 33, h: 46, jaw: 0.48, skin: '#c98c5e', ey: 108, ex: 14, my: 140, mw: 9 }
    const hair = '#2a1814', jacket = '#e3a51f', tee = '#2a2833'
    return bg('#13a5a4', '#ff3f8e', '#ffe34a') +
      // curly mass behind
      curls([[58, 92, 15], [52, 116, 15], [54, 140, 14], [62, 160, 13], [142, 92, 15], [148, 116, 15], [146, 140, 14], [138, 160, 13], [70, 72, 14], [130, 72, 14]], hair) +
      shoulders(jacket, P('M86,178 L100,214 L114,178Z', tee) +
        `<rect x="0" y="222" width="200" height="9" fill="#d8dde6"/><rect x="0" y="224" width="200" height="2" fill="#fff"/>` +
        P('M40,180 L58,178 L170,244 L146,244Z', tee) + `<rect x="98" y="208" width="18" height="12" fill="#9a9aa6" transform="rotate(32 107 214)"/>` +
        C(60, 205, 8, '#ff3f8e') + P('M57,200 l0,9 m3,-9 l0,9 m3,-9 l0,9', 'none', 'stroke="#fff" stroke-width="1.6"')) +
      P('M70,176 L62,206 L88,196 L92,180Z M130,176 L138,206 L112,196 L108,180Z', sh(jacket, 0.12), 'stroke-width="3.5"') +
      P('M100,214 L102,244', 'none', 'stroke-width="3"') +
      neck(f, 12, 196) + ears(f) +
      face(f, E(76, 128, 7, 4, '#d86a5a', 'opacity=".35"') + E(124, 128, 7, 4, '#d86a5a', 'opacity=".25"')) +
      // earbud (right), gold hoop (left)
      P('M133,118 q7,-6 9,2 q-1,6 -6,4 l1,14 l-4,0 l-1,-14Z', '#fafafa', 'stroke-width="3"') +
      C(66, 128, 4.5, 'none', 'stroke="#e8b730" stroke-width="2.5"') +
      // front curls under the helmet
      curls([[72, 76, 9], [86, 70, 9], [100, 68, 9], [114, 70, 9], [128, 76, 9], [66, 88, 8], [134, 88, 8]], hair) +
      // helmet pushed back, strap dangling
      cel('M50,74 C40,12 160,8 150,70 Q100,48 50,74Z', '#1e1e27', P('M60,58 C80,30 120,26 140,50 L140,56 C120,34 80,38 62,64Z', '#ff3f8e') + '<rect x="84" y="28" width="7" height="14" rx="3" fill="#5a5a6a"/><rect x="98" y="26" width="7" height="14" rx="3" fill="#5a5a6a"/><rect x="112" y="28" width="7" height="14" rx="3" fill="#5a5a6a"/>' + sweep(120, 'rgba(0,0,0,.35)')) +
      P('M60,68 Q58,110 66,138 M140,64 Q144,100 140,124', 'none', 'stroke="#1e1e27" stroke-width="3"') +
      eyes(f, { lid: 0.38, wing: true, lash: 4, iris: '#2a1608' }) + brows(f, b, hair, 6.5) + nose(f, 128, 0.85) + mouth(f, m, '#a85a4a')
  },
}

const GERARD: Def = {
  neutral: ['smile', 'up'],
  draw: (m, b) => {
    const f: F = { cx: 100, cy: 110, w: 45, h: 44, jaw: 0.8, skin: '#f0ad8c', ey: 104, ex: 17, my: 146, mw: 9 }
    const apron = '#8a5530', shirt = '#4f7fc2', grey = '#a7a39b'
    const spanner = (x: number, r: number): string => `<g transform="rotate(${r} ${x} 214)">${P(`M${x},236 L${x},204`, 'none', 'stroke-width="11"')}${P(`M${x},236 L${x},204`, 'none', `stroke="${grey}" stroke-width="5"`)}${C(x, 200, 8, grey, 'stroke-width="3.5"')}<rect x="${x - 3}" y="190" width="6" height="9" fill="${shirt}" stroke="none"/></g>`
    return bg('#f39a1e', '#7a2a12', '#ffe9a8') +
      shoulders(shirt, P('M0,200 L200,200 M0,215 L200,215 M0,230 L200,230', 'none', `stroke="${sh(shirt)}" stroke-width="4"`) +
        P('M62,188 L138,188 L150,244 L50,244Z', apron) + P('M120,188 L138,188 L150,244 L128,244Z', sh(apron)), 12) +
      P('M62,188 L138,188 L150,244 L50,244Z', 'none', 'stroke-width="3.5"') + P('M74,188 L82,170 M126,188 L118,170', 'none', 'stroke="#5a3418" stroke-width="5"') +
      spanner(84, -12) + spanner(96, 8) + P('M70,214 L124,214 L122,236 L72,236Z', sh(apron, 0.15), 'stroke-width="3.5"') +
      neck(f, 22, 192) + ears(f, -2) +
      face(f, C(72, 128, 9, '#e8585a', 'opacity=".45"') + C(128, 128, 9, '#e8585a', 'opacity=".45"')) +
      P('M70,156 Q100,170 130,156', 'none', 'stroke-width="3"') +
      // grey side tufts
      P('M54,96 Q48,112 56,124 Q60,110 62,98Z M146,96 Q152,112 144,124 Q140,110 138,98Z', grey, 'stroke-width="3"') +
      // beret + stalk
      P('M98,52 q2,-10 6,-10', 'none', 'stroke-width="4"') +
      cel('M48,78 C44,52 150,44 154,70 C156,82 120,82 100,80 C80,80 50,88 48,78Z', '#1f2733', sweep(118, '#141a24') + E(80, 60, 18, 5, '#3a4658')) +
      eyes(f, { lid: 0.2, rx: 6.5, iris: '#3a5a8a' }) + brows(f, b, grey, 7, 2) +
      mouth(f, m) +
      // walrus moustache over the mouth top
      cel('M66,134 Q84,118 100,128 Q116,118 134,134 Q134,148 118,142 Q108,138 100,140 Q92,138 82,142 Q66,148 66,134Z', '#8d8476', sweep(108, sh('#8d8476')) + P('M74,134 l6,6 M86,130 l4,7 M114,130 l-4,7 M126,134 l-6,6', 'none', `stroke="${dp('#8d8476')}" stroke-width="2"`)) +
      C(100, 122, 10, '#e88a74', 'stroke-width="3.5"') + C(96, 118, 3, hl('#e88a74', 0.5), NS)
  },
}

const BRIGITTE: Def = {
  neutral: ['flat', 'flat'],
  draw: (m, b) => {
    const f: F = { cx: 100, cy: 110, w: 32, h: 46, jaw: 0.44, skin: '#f3cdb3', ey: 108, ex: 13.5, my: 140, mw: 8 }
    const silver = '#cfd2dc', dress = '#1b1a24'
    const pearls = Array.from({ length: 9 }, (_, i) => { const t = i / 8, x = 78 + 44 * t, y = 186 + 22 * Math.sin(Math.PI * t); return C(x, y, 4.2, '#f6f2ea', 'stroke-width="2"') + C(x - 1.2, y - 1.2, 1.2, '#fff', NS) }).join('')
    return bg('#7c1338', '#e6b94a', '#f4d9e4') +
      C(100, 58, 19, silver, 'stroke-width="4"') + P('M88,52 Q100,42 112,54 M90,62 Q100,56 110,64', 'none', `stroke="${sh(silver)}" stroke-width="2.5"`) +
      shoulders(dress, P('M72,178 Q100,216 128,178Z', f.skin) + P('M100,178 Q118,200 128,178Z', sh(f.skin))) +
      neck(f, 11, 190) + pearls +
      ears(f) + C(68, 124, 3.6, '#f6f2ea', 'stroke-width="2"') + C(132, 124, 3.6, '#f6f2ea', 'stroke-width="2"') +
      face(f, E(78, 128, 6, 3.5, '#e08a9a', 'opacity=".4"') + E(122, 128, 6, 3.5, '#e08a9a', 'opacity=".3"')) +
      cel('M66,112 C54,56 146,56 134,112 C132,86 118,74 100,76 C84,74 70,84 66,112Z', silver, sweep(112, sh(silver)) + P('M76,70 Q90,82 92,96 M106,72 Q118,80 124,96', 'none', `stroke="${dp(silver)}" stroke-width="2.5"`)) +
      eyes(f, { lid: 0.5, lash: 4.5, wing: true, iris: '#5a6a7a' }) + E(86, 101, 7, 3, '#9a7aa8', 'opacity=".5" stroke="none"') + E(114, 101, 7, 3, '#9a7aa8', 'opacity=".5" stroke="none"') +
      brows(f, b, '#8a8c96', 3.5, 2) + nose(f, 127, 0.8) + mouth(f, m, '#c8102e', '#fff') +
      // the cheese knife, held like a cigarette holder
      P('M142,244 C140,214 146,196 156,186 L176,196 C170,210 172,228 176,244Z', dress) +
      `<g transform="rotate(28 164 178)">${P('M158,178 L170,178 L170,150 L158,150Z', '#6a3a1e', 'stroke-width="3"')}${P('M160,150 L160,104 L163,98 L163,104 L165,104 L165,98 L168,104 L168,150Z', '#d8dce4', 'stroke-width="3"')}${P('M156,112 L172,106 L170,122 Z', '#f4cf4a', 'stroke-width="2.5"')}${C(164,114,1.6,'#c9a02e',NS)}</g>` +
      fist(162, 182, f.skin, -10) +
      P('M190,140 q6,-6 0,-12 q-6,-6 0,-12 M180,128 q5,-5 0,-10 q-5,-5 0,-10', 'none', 'stroke="#c8d86a" stroke-width="2.5"')
  },
}

const LENTEUR: Def = {
  neutral: ['smirk', 'arch'],
  draw: (m, b) => {
    const f: F = { cx: 100, cy: 114, w: 31, h: 48, jaw: 0.4, skin: '#eab896', ey: 112, ex: 13.5, my: 146, mw: 9 }
    const navy = '#1c2a5c', silver = '#cfd3dc', gold = '#e8b730'
    return bg('#2f5fd0', '#ffffff', '#e5243b') +
      shoulders(navy, P('M80,178 L100,214 L120,178Z', '#9cc2ea') + P('M96,186 L104,186 L106,232 L100,240 L94,232Z', '#11183a', 'stroke="#000" stroke-width="2"') +
        P('M22,190 L66,180 L68,192 L24,202Z M178,190 L134,180 L132,192 L176,202Z', silver) + C(30, 218, 3, gold) + C(170, 218, 3, gold)) +
      P('M80,178 L100,214 L120,178', 'none', 'stroke-width="3.5"') +
      neck(f, 11, 182) + ears(f) + face(f) +
      // képi
      cel('M66,90 L70,40 L130,40 L134,90Z', navy, sweep(112, sh(navy, 0.4)) + `<rect x="60" y="76" width="80" height="12" fill="${silver}"/><rect x="60" y="79" width="80" height="2" fill="${sh(silver)}"/>`) +
      E(100, 40, 30, 7, hl(navy, 0.15), 'stroke-width="4"') +
      P('M97,52 L100,46 L103,52 L109,54 L103,58 L100,66 L97,58 L91,54Z', gold, 'stroke-width="2"') +
      cel('M60,90 Q100,102 140,90 L146,98 Q100,116 54,98Z', '#0a0a10', P('M66,96 Q100,104 120,98', 'none', 'stroke="#5a5a72" stroke-width="3"')) +
      eyes(f, { lid: 0.48, dx: -1.5, iris: '#4a3a2a' }) + brows(f, b, '#2a1a10', 4.5) + nose(f, 132) + mouth(f, m) +
      P('M88,139 Q94,134 99,138 Q104,134 112,139', 'none', 'stroke="#2a1a10" stroke-width="3.5"') +
      // notepad + pencil
      `<g transform="rotate(-12 160 204)">${P('M136,180 L182,180 L182,236 L136,236Z', '#fbf7e8', 'stroke-width="3.5"')}${P('M142,196 L176,196 M142,206 L176,206 M142,216 L170,216', 'none', 'stroke="#7aa0d8" stroke-width="2"')}${text(158, 194, 'PV', 13, '#c22a2a')}${P('M136,180 L182,180 L182,186 L136,186Z', '#c22a2a', 'stroke-width="3"')}</g>` +
      fist(134, 214, f.skin, 20) + P('M118,232 L144,190', 'none', 'stroke="#ffcf3a" stroke-width="6"')
  },
}

const PAX: Def = {
  neutral: ['grin', 'flat'],
  draw: (m, b) => {
    const f: F = { cx: 100, cy: 106, w: 34, h: 48, jaw: 0.46, skin: '#e3a079', ey: 104, ex: 14.5, my: 138, mw: 11 }
    const vest = '#596173', hair = '#9a7240'
    return bg('#6a2fe0', '#3cf07a', '#ffffff') +
      shoulders('#16161c', cel('M18,244 C20,200 48,186 78,182 L86,244Z', vest, P('M0,200 L90,196 M0,216 L90,212 M0,232 L90,228', 'none', `stroke="${sh(vest)}" stroke-width="3"`)) +
        cel('M182,244 C180,200 152,186 122,182 L114,244Z', vest, P('M200,200 L110,196 M200,216 L110,212 M200,232 L110,228', 'none', `stroke="${sh(vest)}" stroke-width="3"`) + sweep(150, sh(vest))) +
        `<rect x="132" y="200" width="22" height="10" rx="2" fill="#3cf07a"/>` + text(143, 209, 'T.ai', 9, '#16161c')) +
      cel('M76,150 L124,150 L128,186 Q100,196 72,186Z', '#1e1e26', P('M74,162 Q100,170 126,162 M74,174 Q100,182 126,174', 'none', 'stroke="#3a3a48" stroke-width="2.5"')) +
      ears(f) + face(f) +
      P('M136,108 q8,-4 8,4 l-2,22 l-4,0Z M64,108 q-8,-4 -8,4 l2,22 l4,0Z', '#fdfdfd', 'stroke-width="3"') +
      cel('M64,98 C56,44 120,34 142,64 C150,76 140,96 136,96 C132,74 116,68 96,72 C80,76 70,84 64,98Z', hair, sweep(116, sh(hair)) + P('M80,60 Q104,48 132,62', 'none', `stroke="${hl(hair, 0.4)}" stroke-width="4"`)) +
      eyes(f, { lid: 0.05, iris: '#2a8ad8' }) + brows(f, b, '#6a4a28', 5) + nose(f, 124) + mouth(f, m, undefined, '#ffffff') +
      (m === 'grin' ? P('M126,130 l2,-6 l2,6 l6,2 l-6,2 l-2,6 l-2,-6 l-6,-2Z', '#ffffff', 'stroke-width="1.5"') : '')
  },
}

const MIME: Def = {
  neutral: ['flat', 'up'],
  draw: (m, b) => {
    const f: F = { cx: 100, cy: 110, w: 33, h: 46, jaw: 0.55, skin: '#f7f5f0', ey: 108, ex: 14, my: 140, mw: 8 }
    const glove = (x: number, s: number): string => `<g transform="translate(${x},150) rotate(${s * -10})">` +
      P(`M${-6 * s},40 L${-6 * s},70 L${10 * s},70 L${10 * s},40Z`, '#16161c', 'stroke-width="3.5"') +
      cel('M-15,10 L-15,-18 Q-15,-23 -10.5,-23 Q-7,-23 -7,-18 L-7,-26 Q-7,-31 -3,-31 Q1,-31 1,-26 L1,-24 Q1,-29 5,-29 Q9,-29 9,-24 L9,-14 Q9,-19 13,-19 Q17,-19 17,-14 L17,14 Q17,30 0,30 L-6,30 Q-15,30 -15,16Z', '#ffffff', P('M8,-40 L30,-40 L30,40 L8,40Z', '#d8d6e0')) +
      P('M-7,-18 L-7,4 M1,-24 L1,4 M9,-14 L9,4', 'none', 'stroke-width="2"') + '</g>'
    return bg('#d81e2c', '#16161c', '#ffffff') +
      shoulders('#fafafa', [190, 204, 218, 232].map(y => `<rect x="0" y="${y}" width="200" height="7" fill="#16161c"/>`).join('')) +
      neck(f, 12, 186) + P('M80,180 Q100,196 120,180 L126,190 L112,206 L100,196 L88,206 L74,190Z', '#d81e2c', 'stroke-width="3.5"') +
      ears(f) + face(f) +
      P('M86,96 L90,88 L94,96 M106,96 L110,88 L114,96', 'none', 'stroke="#16161c" stroke-width="2.5"') +
      P('M86,118 L84,128 L88,124Z M114,118 L116,128 L112,124Z', '#16161c', 'stroke-width="2"') +
      cel('M50,80 C40,52 150,42 156,68 C158,80 120,82 100,82 C80,82 52,90 50,80Z', '#16161c', E(80, 62, 18, 5, '#34343e')) + P('M110,52 q2,-10 7,-10', 'none', 'stroke-width="4"') +
      eyes(f, { lid: 0.1, iris: '#3a3a4a' }) + brows(f, b, '#16161c', 4, 4) + nose(f, 126, 0.75) + mouth(f, m, '#d81e2c') +
      glove(34, -1) + glove(166, 1)
  },
}

const JOSETTE: Def = {
  neutral: ['smile', 'up'],
  draw: (m, b) => {
    const f: F = { cx: 100, cy: 114, w: 36, h: 44, jaw: 0.62, skin: '#f1c6aa', ey: 110, ex: 15, my: 142, mw: 9 }
    const card = '#d4507a', perm = '#eceaf3', red = '#d8282c'
    return bg('#9a6ed6', '#ffb0d0', '#fff7c2') +
      curls([[62, 94, 13], [58, 114, 11], [138, 94, 13], [142, 114, 11]], perm, 12) +
      shoulders(card, P('M80,178 L100,200 L120,178Z', '#fdfaf2') + [204, 220, 236].map(y => C(104, y, 3.4, '#f4d27a', 'stroke="#000" stroke-width="1.5"')).join('') +
        P('M104,196 L104,244', 'none', `stroke="${sh(card)}" stroke-width="3"`) + P('M0,236 L200,236', 'none', `stroke="${sh(card, 0.5)}" stroke-width="6"`)) +
      P('M78,178 Q86,190 100,200 Q114,190 122,178', 'none', 'stroke-width="3"') +
      neck(f, 13, 186) + ears(f) +
      face(f, P('M78,132 q6,8 0,14 M122,132 q-6,8 0,14 M84,82 Q100,78 116,82 M86,88 Q100,85 114,88', 'none', `stroke="${dp(f.skin)}" stroke-width="2"`) + C(76, 130, 8, '#f08a9a', 'opacity=".45"') + C(124, 130, 8, '#f08a9a', 'opacity=".45"')) +
      curls([[70, 76], [84, 66], [100, 62], [116, 66], [130, 76], [76, 90, 8], [124, 90, 8]], perm, 12) +
      eyes(f, { lid: 0.25, rx: 6.5, iris: '#4a6a9a' }) +
      [-1, 1].map(s => C(100 + s * 15, 110, 13, 'rgba(220,240,255,.25)', `stroke="${red}" stroke-width="4"`) + P(`M${100 + s * 15 - 8},${104} l6,-4`, 'none', 'stroke="#fff" stroke-width="2.5"')).join('') +
      P('M98,110 Q100,106 102,110 M72,108 L64,104 M128,108 L136,104', 'none', `stroke="${red}" stroke-width="3.5"`) +
      brows(f, b, '#cfcad6', 4, 6) + nose(f, 130, 0.9) + mouth(f, m) +
      // knitting bag with bolt cutters
      P('M88,206 L68,156 M98,206 L86,154', 'none', 'stroke-width="12"') + P('M88,206 L68,156 M98,206 L86,154', 'none', 'stroke="#c0c4cc" stroke-width="6"') +
      P('M62,160 L70,140 L78,152Z M80,154 L90,136 L94,152Z', '#8a8e98', 'stroke-width="3"') +
      P('M120,214 L150,162 M130,214 L164,168', 'none', 'stroke="#c8a24a" stroke-width="5"') + C(150, 162, 4, '#e8c86a', 'stroke-width="2"') + C(164, 168, 4, '#e8c86a', 'stroke-width="2"') +
      cel('M50,206 L150,206 L160,244 L40,244Z', '#5a7a3a', `<rect x="40" y="214" width="130" height="8" fill="#e8c34a"/><rect x="40" y="230" width="130" height="8" fill="#c84a5a"/>` + sweep(130, 'rgba(40,10,60,.35)')) +
      P('M70,206 Q100,186 130,206', 'none', 'stroke="#3a2a1a" stroke-width="5"') +
      C(140, 200, 11, '#7ac8e8', 'stroke-width="3.5"') + P('M132,196 Q140,206 148,196 M132,204 Q140,192 148,204', 'none', 'stroke="#4a98b8" stroke-width="2"')
  },
}

const KEVIN: Def = {
  neutral: ['grin', 'up'],
  draw: (m, b) => {
    const f: F = { cx: 100, cy: 112, w: 37, h: 46, jaw: 0.6, skin: '#f08766', ey: 112, ex: 15, my: 142, mw: 12 }
    const cap = '#c8102e', shirt = '#1fb8b0'
    const flowers = [[20, 200], [60, 226], [150, 196], [180, 230], [120, 236], [30, 238]].map(([x, y]) => C(x, y, 8, '#ff6a3a', NS) + C(x, y, 3, '#ffe34a', NS)).join('')
    return bg('#ff9a2e', '#2a6ad8', '#ffffff') +
      shoulders(shirt, flowers + P('M80,178 L100,208 L120,178Z', '#fff4ea') +
        P('M150,244 L46,178 L34,186 L136,244Z', '#16161c') + cel('M20,206 Q20,194 32,194 L72,194 Q84,194 84,206 L84,222 Q84,232 72,232 L32,232 Q20,232 20,222Z', '#c6ff2a', P('M24,206 L80,206', 'none', 'stroke="#000" stroke-width="2"') + sweep(66, '#8ec81a'))) +
      P('M20,206 Q20,194 32,194 L72,194 Q84,194 84,206 L84,222 Q84,232 72,232 L32,232 Q20,232 20,222Z', 'none', 'stroke-width="3.5"') +
      P('M84,186 Q100,216 116,186', 'none', 'stroke="#16161c" stroke-width="4"') +
      cel('M118,196 L172,196 L172,232 L118,232Z', '#2a2a32', `<rect x="124" y="190" width="14" height="8" fill="#555"/>` + sweep(160, '#16161c')) + P('M118,196 L172,196 L172,232 L118,232Z', 'none', 'stroke-width="3.5"') +
      C(146, 214, 12, '#3a3a48', 'stroke-width="3.5"') + C(146, 214, 7, '#5ac8ff', 'stroke-width="2"') + C(143, 211, 2.4, '#fff', NS) + `<rect x="160" y="200" width="8" height="5" fill="#ffe34a" stroke-width="2"/>` +
      neck(f, 14, 186) + ears(f) +
      face(f, P('M40,60 L160,60 L160,94 Q100,86 40,94Z', sh(f.skin)) + E(100, 128, 9, 7, '#e8433a') + C(74, 132, 9, '#e8433a', 'opacity=".5"') + C(126, 132, 9, '#e8433a', 'opacity=".5"') +
        P('M96,124 l3,3 M102,126 l3,-2', 'none', 'stroke="#fff3e0" stroke-width="2"')) +
      cel('M62,92 C60,46 140,46 138,92Z', cap, sweep(116, sh(cap)) + P('M100,48 L100,92', 'none', `stroke="${dp(cap)}" stroke-width="2"`)) +
      text(100, 84, 'OHIO', 19, '#ffffff', 'letter-spacing="1"') +
      cel('M54,94 Q100,82 146,94 Q152,104 100,104 Q48,104 54,94Z', dp(cap), '') +
      eyes(f, { lid: 0.08, iris: '#3a8ad8', rx: 7 }) + brows(f, b, '#c88a4a', 5) + nose(f, 128, 1.1) + mouth(f, m)
  },
}

const DOC: Def = {
  neutral: ['flat', 'cross'],
  draw: (m, b) => {
    const f: F = { cx: 100, cy: 108, w: 34, h: 47, jaw: 0.5, skin: '#d9c196', ey: 106, ex: 14, my: 140, mw: 9 }
    const coat = '#f2f4f0', hair = '#b4b6ba', shirt = '#7aa06a'
    return bg('#173a28', '#7af04a', '#0d2418') +
      P('M20,30 L40,30 L40,10 L60,10 L60,30 L80,30 L80,50 L60,50 L60,70 L40,70 L40,50 L20,50Z', '#2ae06a', 'stroke-width="3"') +
      shoulders(coat, P('M78,178 L100,222 L122,178Z', shirt) + P('M96,184 L104,184 L108,226 L100,236 L92,226Z', '#c82a2a', 'stroke-width="2"') +
        P('M74,178 L100,232 L82,244 L60,190Z M126,178 L100,232 L118,244 L140,190Z', sh(coat, 0.12)) + `<rect x="140" y="214" width="26" height="22" fill="${sh(coat, 0.2)}"/>` +
        P('M146,214 L146,202 M152,214 L152,198 M158,214 L158,204', 'none', 'stroke="#2a58b8" stroke-width="3"')) +
      P('M74,178 L100,232 L82,244 M126,178 L100,232 L118,244', 'none', 'stroke-width="3.5"') +
      neck(f, 12, 186) + ears(f) +
      face(f, P('M58,124 Q70,152 100,158 Q130,152 142,124 L142,170 L58,170Z', '#5a5a3a', 'opacity=".3"') +
        P('M82,116 q6,3 12,0 M106,116 q6,3 12,0', 'none', `stroke="${dp(f.skin)}" stroke-width="2"`)) +
      P('M62,96 L52,80 L64,82 L58,62 L74,72 L76,52 L88,66 L98,46 L106,64 L118,48 L122,68 L138,58 L134,78 L150,76 L138,96 Q120,78 100,80 Q78,78 62,96Z', hair, 'stroke-width="3.5"') +
      eyes(f, { lid: 0.52, dx: 3.5, iris: '#6a5a2a' }) + brows(f, b, '#8a8c90', 5) + nose(f, 126, 1.1) + mouth(f, m) +
      // espresso
      P('M150,244 C150,214 152,198 158,190 L180,196 C176,212 176,228 178,244Z', coat) +
      E(156, 172, 22, 5, '#ffffff', 'stroke-width="3.5"') + cel('M142,150 L170,150 L166,170 L146,170Z', '#ffffff', sweep(160, '#d0d4dc')) + P('M170,154 q8,2 2,12', 'none', 'stroke-width="3"') +
      E(156, 151, 13, 2.5, '#4a2a14', 'stroke-width="2"') + fist(160, 186, f.skin, 0) +
      P('M150,140 q-5,-6 0,-12 q5,-6 0,-12 M160,140 q-5,-6 0,-12 q5,-6 0,-12', 'none', 'stroke="#e6f0e6" stroke-width="2.5"')
  },
}

const STRANGER: Def = {
  draw: () => bg('#56606e', '#3c4552', '#7c8696') +
    P('M10,244 C12,198 46,184 76,178 L124,178 C154,184 188,198 190,244Z', '#1c1f26') + P('M86,150 L86,182 L114,182 L114,150Z', '#1c1f26', NS) +
    E(100, 110, 36, 46, '#1c1f26') + text(102, 140, '?', 92, '#ffd21f', `stroke="${K}" stroke-width="5" paint-order="stroke"`),
}

const DEFS: Record<string, Def> = { jm: JM, zoe: ZOE, gerard: GERARD, brigitte: BRIGITTE, lenteur: LENTEUR, pax: PAX, mime: MIME, josette: JOSETTE, kevin: KEVIN, doc: DOC, stranger: STRANGER }
export const PORTRAIT_IDS = Object.keys(DEFS)

const NAMES: [RegExp, string][] = [[/^JM\b|Jean-Michel/, 'jm'], [/^Zo[ée]/, 'zoe'], [/G[ée]rard/, 'gerard'], [/Brigitte/, 'brigitte'], [/Lenteur/, 'lenteur'],
  [/PAX|Valmont/, 'pax'], [/Mime/, 'mime'], [/Josette/, 'josette'], [/Kevin/, 'kevin'], [/Dopage/, 'doc'], [/^(Passer-by|Stranger|\?+)$/i, 'stranger']]
/** speaker display name → portrait id (or null) */
export function portraitIdFor(name: string): string | null {
  if (DEFS[name]) return name
  for (const [re, id] of NAMES) if (re.test(name)) return id
  return null
}

export function portraitSvg(id: string, mood: Mood = 'neutral'): string | null {
  const d = DEFS[id]
  if (!d) return null
  const [m, b] = mood === 'neutral' && d.neutral ? d.neutral : mood === 'smug' && d.smug ? d.smug : [MOUTH[mood] ?? 'flat', BROW[mood] ?? 'flat']
  return `<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 200 240" width="100%" height="100%" preserveAspectRatio="xMidYMid slice"><g stroke="${K}" stroke-width="${OUT}" stroke-linejoin="round" stroke-linecap="round">${d.draw(m, b, mood)}</g></svg>`
}
