/**
 * Paints a set of street ads (runtime/data/posters/<set>.json) into its atlas page, public/affiches/<set>.webp, cell by
 * cell where bakery/steps/posters/layout.ts puts them: each ad an HTML card — real type in the Mac's own faces,
 * gradients, the pictograms of tools/affiches/art.ts — laid out by one of twenty templates, photographed once by
 * headless Chromium. The game only ever samples the picture.
 *
 *   npx vite-node tools/affiches/render.ts -- [paris|sf ...]        (no argument: every set)
 *   AFFICHE_PHOTOS=<folder>  ads with a picture ad_<id>_0.png there use it (loadPhotos below)
 *   AFFICHE_OUT=<folder>     writes there instead of public/affiches
 *   AFFICHE_PREVIEW=1 also writes a half-size PNG beside it, to look at
 */
import { existsSync, readFileSync, mkdirSync } from 'node:fs'
import { resolve } from 'node:path'
import { chromium } from 'playwright'
import sharp from 'sharp'
import { CELL, FAMILIES, GUTTER, PAGE_W, packAffiches, type AfficheFamily, type AfficheRect } from '../../bakery/steps/posters/layout.ts'
import { artSvg } from './art.ts'

interface Entry {
  id: string; family: AfficheFamily; kind: string; layout: string; brand: string; headline: string; sub?: string; small?: string
  art: string; palette: [string, string, string]; font: string
  /** what it is about (the game keeps neighbours apart by it), and the picture's file name when it is not ad_<id>_0 */
  topic?: string; photo?: string
}

const FONTS: Record<string, string> = {
  sans: `'Helvetica Neue', Helvetica, Arial, sans-serif`,
  condensed: `'Avenir Next Condensed', 'Helvetica Neue', 'Arial Narrow', sans-serif`,
  serif: `Georgia, Baskerville, serif`,
  didone: `Didot, 'Bodoni 72', Georgia, serif`,
  slab: `Rockwell, 'American Typewriter', Georgia, serif`,
  script: `'Snell Roundhand', 'Brush Script MT', cursive`,
  mono: `Menlo, 'Courier New', monospace`,
  hand: `'Marker Felt', Noteworthy, 'Chalkboard SE', cursive`,
  black: `'Arial Black', Impact, 'Helvetica Neue', sans-serif`,
  futura: `Futura, 'Avenir Next', sans-serif`,
  gill: `'Gill Sans', 'Gill Sans MT', sans-serif`,
  copper: `Copperplate, 'Copperplate Gothic Light', serif`,
  din: `'DIN Condensed', 'Avenir Next Condensed', sans-serif`,
  rounded: `'Arial Rounded MT Bold', 'Avenir Next', sans-serif`,
  chalk: `Chalkduster, 'Marker Felt', cursive`,
  bradley: `'Bradley Hand', Noteworthy, cursive`,
  phosphate: `Phosphate, Impact, sans-serif`,
  signpainter: `SignPainter, 'SignPainter-HouseScript', 'Brush Script MT', cursive`,
  clarendon: `Superclarendon, Rockwell, Georgia, serif`,
  optima: `Optima, 'Gill Sans', sans-serif`,
  comic: `'Comic Sans MS', 'Chalkboard SE', cursive`,
  typewriter: `'American Typewriter', 'Courier New', monospace`,
  cochin: `Cochin, Baskerville, serif`,
  herculanum: `Herculanum, Papyrus, serif`,
  party: `'Party LET', 'Marker Felt', cursive`,
}
/** the heavy face a template's headline falls back on when the entry's own is a light one */
const WEIGHT: Record<string, number> = { sans: 900, condensed: 800, serif: 700, didone: 400, slab: 700, script: 400, mono: 700, hand: 700, black: 900,
  futura: 700, gill: 700, copper: 400, din: 700, rounded: 700, chalk: 400, bradley: 700, phosphate: 400, signpainter: 400, clarendon: 900, optima: 700,
  comic: 700, typewriter: 700, cochin: 700, herculanum: 400, party: 400 }

/** the set being painted (its quotation marks) */
let LANG = 'paris'
const esc = (s = ''): string => s.replace(/&/g, '&amp;').replace(/</g, '&lt;')
const hash = (s: string): number => { let h = 2166136261; for (const c of s) h = Math.imul(h ^ c.charCodeAt(0), 16777619); return h >>> 0 }

/** a box in percent of the card, its text fitted into it by the page script (`fit`, `max` in card-height %) */
function bx(l: number, t: number, w: number, h: number, inner: string, style = '', max = 0): string {
  return `<div class="b${max ? ' fit' : ''}" data-max="${max}" style="left:${l}%;top:${t}%;width:${w}%;height:${h}%;${style}">${inner}</div>`
}
const art = (e: Entry, l: number, t: number, w: number, h: number, colour: string, flip = false): string =>
  PHOTOS.has(e.id)
    ? bx(l, t, w, h, '', `background:url(${PHOTOS.get(e.id)!.uri}) center/cover;${e.layout === 'gig' ? 'filter:grayscale(1) contrast(1.7);mix-blend-mode:multiply;' : e.layout === 'lost' ? 'border:3px solid #fff;outline:1px solid #999;' : 'border-radius:3%;'}`)
    : bx(l, t, w, h, artSvg(e.art), `color:${colour};${flip ? 'transform:scaleX(-1);' : ''}`)


/** a pictogram as a CSS background tile, in one colour, its cut-outs clear */
const artTile = (key: string, colour: string): string =>
  `url('data:image/svg+xml,${encodeURIComponent(artSvg(key).replace('<svg ', '<svg xmlns="http://www.w3.org/2000/svg" ').replace(/currentColor/g, colour).replace(/var\(--bg\)/g, 'none')).replace(/'/g, '%27')}')`
/** a starburst's polygon, n points, inner radius as a share of the outer */
const burst = (n: number, inner: number): string => Array.from({ length: n * 2 }, (_, i) => {
  const a = (i / (n * 2)) * Math.PI * 2, rr = i % 2 ? inner : 1
  return `${(50 + Math.sin(a) * 50 * rr).toFixed(1)}% ${(50 - Math.cos(a) * 50 * rr).toFixed(1)}%`
}).join(',')
/**
 * The painted pictures (FLUX on ml1, runtime/tools/flux-wishes.txt): AFFICHE_PHOTOS names a folder with ad_<id>_0.png. An ad with
 * one is laid out by photoCard (a flyer keeps its template, the picture in the pictogram's place); one without stays as it was.
 * Where the picture is plain — and so where the words go — is read out of its wish.
 */
interface Photo { uri: string; zone: 'top' | 'topHalf' | 'low' | 'left' | 'all'; ground: string; foot: string; dark: boolean; footDark: boolean }
const PHOTOS = new Map<string, Photo>()
const PHOTO_DIR = process.env.AFFICHE_PHOTOS
/** how strong the ground under the words is, 0..1; its share of the card's height beyond the words */
const WASH = 0.82, WASH_FADE = 16, SHIFT = 0.24
/** pictures looked at and turned down (hands, faces, letters): these ads keep their drawn symbol */
const REJECT = new Set(['fs2-g3', 'fs2-g9', 'p2-doigts', 'p2-sonnette', 'f2-g1', 'e-reve'])
/** upright pictures whose words stand at the foot */
const LOW = new Set(['po_film2_0'])
/** pictures with a line of made-up letters at the foot: this share is cut off */
const CUT_FOOT: Record<string, number> = { po_film1_0: 0.1 }
/** share of the width over which a picture runs into the plain side; a step this strong (0..255) in all but SEAM_SURE of the rows is such an edge; SEAM_ROWS: over which share of the height, up and down, its strength is evened out */
const SEAM_FADE = 0.3, SEAM_STEP = 4, SEAM_ROWS = 0.3, SEAM_SURE = 0.2
/** many pictures came as two halves, a plain one and one with the thing: the hard edge between them goes, the thing's side taking the plain side's colour at the edge and losing it by degrees */
async function softSeam(png: Buffer): Promise<Buffer> {
  const { data: d, info } = await sharp(png).removeAlpha().raw().toBuffer({ resolveWithObject: true }), W = info.width, H = info.height, N = 3
  const med = (a: number[]): number => a.sort((p, q) => p - q)[a.length >> 1], sure = (a: number[]): number => a.sort((p, q) => p - q)[Math.floor(a.length * SEAM_SURE)]
  const at = (x: number, y: number, c: number): number => d[(y * W + x) * 3 + c]
  const side = (x: number, y: number, c: number, s: number): number => { let t = 0; for (let i = 0; i < N; i++) t += at(x + s * (i + 2), y, c); return t / N }
  const step: number[] = []
  const lo = Math.round(W * 0.2), hi = Math.round(W * 0.8)
  for (let x = lo; x < hi; x++) step.push(sure([...Array(H).keys()].map((y) => Math.max(...[0, 1, 2].map((c) => Math.abs(side(x, y, c, 1) - side(x, y, c, -1)))))))
  let k = 0; for (let i = 1; i < step.length; i++) if (step[i] > step[k]) k = i
  if (step[k] < SEAM_STEP || step[k] < 3 * med([...step])) return png
  // (the middle of the ridge) which side is plain: the one that changes less along its rows
  let a = k, b = k; while (a > 0 && step[a - 1] > step[k] * 0.9) a--; while (b < step.length - 1 && step[b + 1] > step[k] * 0.9) b++
  const x0 = lo + ((a + b) >> 1), rough = (s: number): number => { let t = 0, n = 0; for (let y = 0; y < H; y += 2) for (let i = 8; i < W * 0.2; i += 2) { t += Math.abs(at(x0 + s * i, y, 1) - at(x0 + s * (i + 2), y, 1)); n++ } return t / n }
  const s = rough(1) > rough(-1) ? 1 : -1, F = Math.round(W * SEAM_FADE), out = Buffer.from(d)
  for (let c = 0; c < 3; c++) {
    const diff = [...Array(H).keys()].map((y) => side(x0, y, c, -s) - side(x0, y, c, s))
    for (let y = 0; y < H; y++) {
      const near = med(diff.slice(Math.max(0, y - Math.round(H * SEAM_ROWS)), y + Math.round(H * SEAM_ROWS) + 1)), plain = side(x0, y, c, -s)
      for (let i = -3; i < F; i++) { const x = x0 + s * i; if (x < 0 || x >= W) break; const t = 1 - Math.max(0, i) / F, f = t * t * (3 - 2 * t); out[(y * W + x) * 3 + c] = i < 3 ? Math.round(plain) : Math.max(0, Math.min(255, Math.round(at(x, y, c) + near * f))) }
    }
  }
  seams++
  return sharp(out, { raw: { width: W, height: H, channels: 3 } }).png().toBuffer()
}
let seams = 0
const lumOf = (r: number, g: number, b: number): number => 0.299 * r + 0.587 * g + 0.114 * b
async function loadPhotos(entries: Entry[]): Promise<void> {
  PHOTOS.clear()
  if (!PHOTO_DIR) return
  const wishes = new Map(readFileSync('runtime/tools/flux-wishes.txt', 'utf8').split('\n').filter((l) => l.startsWith('w ad_'))
    .map((l) => { const c = l.split('|').map((x) => x.trim()); return [c[0].slice(5), c[3]] as [string, string] }))
  for (const e of entries) {
    const file = resolve(PHOTO_DIR, `${e.photo ?? `ad_${e.id}_0`}.png`)
    if (REJECT.has(e.id) || !existsSync(file)) continue
    const { w, h } = CELL[e.family], W = Math.round(w * 1.5), H = Math.round(h * 1.5)
    const wish = wishes.get(e.id) ?? ''
    const src = await sharp(file).metadata(), cut = CUT_FOOT[e.photo ?? ''] ?? 0
    let base = await sharp(file).extract({ left: 0, top: 0, width: src.width!, height: Math.round(src.height! * (1 - cut)) }).resize(W, H, { fit: 'cover', position: 'centre' }).png().toBuffer()
    if (w > h) base = await softSeam(base)
    // (a wish without a plain place: how busy each part is decides where the words go; a wide one is mirrored if its right is the plainer)
    const busy = async (left: number, top: number, width: number, height: number): Promise<number> =>
      (await sharp(await sharp(base).extract({ left, top, width, height }).png().toBuffer()).resize(Math.max(8, Math.round(width / 4))).greyscale().convolve({ width: 3, height: 3, kernel: [-1, -1, -1, -1, 8, -1, -1, -1, -1], offset: 0 }).stats()).channels[0].mean
    const own = !!e.photo, half = Math.round(W / 2)
    const beside = w > h * 2
    if (beside && await busy(0, 0, half, H) > await busy(W - half, 0, half, H)) base = await sharp(base).flop().png().toBuffer()
    // (a thing in the middle would stand behind the words: the picture moves over, its edge drawn out)
    const q = Math.round(W / 4), shift = Math.round(W * SHIFT)
    if (beside && await busy(q, 0, q, H) > 0.6 * await busy(W - q, 0, q, H)) base = await sharp(await sharp(base).extend({ left: shift, extendWith: 'copy' }).png().toBuffer()).extract({ left: 0, top: 0, width: W, height: H }).png().toBuffer()
    const zone = own ? (beside ? 'left' : LOW.has(e.photo!) ? 'low' : 'top') : /Lower third|Lower half/.test(wish) && !/upper half/i.test(wish) ? 'low' : /Left half/.test(wish) ? 'left' : /Fills the frame/.test(wish) ? 'all' : /Upper half/i.test(wish) ? 'topHalf' : w > h * 2 ? 'left' : 'top'
    const jpg = await sharp(base).jpeg({ quality: 90 }).toBuffer()
    const mean = async (left: number, top: number, width: number, height: number): Promise<[number, number, number]> => {
      const px = await sharp(await sharp(jpg).extract({ left, top, width, height }).toBuffer()).resize(1, 1, { fit: 'fill' }).removeAlpha().raw().toBuffer()
      return [px[0], px[1], px[2]]
    }
    const third = Math.round(H / 3)
    const m = zone === 'left' ? await mean(0, 0, Math.round(W / 2), H) : zone === 'low' ? await mean(0, H - third, W, third) : await mean(0, 0, W, third)
    const ft = await mean(0, Math.round(H * 0.86), W, H - Math.round(H * 0.86))
    PHOTOS.set(e.id, { uri: `data:image/jpeg;base64,${jpg.toString('base64')}`, zone, ground: m.join(','), foot: ft.join(','), dark: lumOf(...m) < 140, footDark: lumOf(...ft) < 140 })
  }
  console.log(`${PHOTOS.size} of ${entries.length} ads have their picture, ${seams} with a hard edge softened`)
}
/** the palette's colour that reads best on a ground; plain white or near-black if none is far enough from it */
function inkOn(e: Entry, ground: string, dark: boolean): string {
  const L = (c: string): number => { const n = parseInt(c.slice(1), 16); return lumOf(n >> 16, (n >> 8) & 255, n & 255) }
  const g = lumOf(...(ground.split(',').map(Number) as [number, number, number]))
  const best = [...e.palette].sort((a, b) => Math.abs(L(b) - g) - Math.abs(L(a) - g))[0]
  return Math.abs(L(best) - g) > 125 ? best : dark ? '#ffffff' : '#141414'
}
/** a picture edge to edge, its own colour deepened under the words, the headline in the ad's own face but finer, the name small */
function photoCard(e: Entry, p: Photo, wide: boolean, f: string): string {
  const fw = Math.min(700, WEIGHT[e.font] ?? 700), r = hash(e.id)
  const ink = inkOn(e, p.ground, p.dark), foot = inkOn(e, p.foot, p.footDark)
  const loud = e.layout === 'sale' || e.headline.length < 12
  const side = r % 3 === 0 || e.layout === 'swiss' ? 'left' : 'center'
  const glow = e.layout === 'neon' ? `;text-shadow:0 0 .04em #fff,0 0 .18em ${e.palette[2]},0 0 .4em ${e.palette[2]}` : ''
  const bare = e.headline.replace(/^[\s«»“”"']+|[\s«»“”"']+$/g, '')
  const words = e.layout === 'quote' ? (LANG === 'paris' ? `« ${bare} »` : `“${bare}”`) : e.headline
  const head = `font-family:${e.layout === 'quote' ? 'Georgia,serif;font-style:italic' : f};font-weight:${fw};line-height:1.03;letter-spacing:-.01em;color:${ink};text-align:${side}${glow}`
  const line = `font-family:${f};font-weight:500;line-height:1.2;color:${ink};text-align:${side}`
  const pic = bx(0, 0, 100, 100, '', `background:url(${p.uri}) center/cover`)
  const wash = (dir: string, c: string, solid: number): string =>
    bx(0, 0, 100, 100, '', `background:linear-gradient(${dir},rgba(${c},${WASH}) 0%,rgba(${c},${WASH * 0.85}) ${solid}%,rgba(${c},0) ${solid + WASH_FADE}%)`)
  if (p.zone === 'left' || (wide && CELL[e.family].w > CELL[e.family].h * 2)) {
    return pic + wash('90deg', p.ground, 38) +
      bx(4, 9, 45, e.sub ? 48 : 60, esc(words), head.replace('text-align:center', 'text-align:left'), loud ? 46 : 30) +
      (e.sub ? bx(4, 58, 45, 15, esc(e.sub), line.replace('text-align:center', 'text-align:left'), 11) : '') +
      bx(4, 76, 48, 16, esc(e.brand), `font-family:${f};font-weight:700;letter-spacing:.12em;color:${ink}`, 11)
  }
  const deep = p.zone === 'topHalf' ? 44 : 33, t0 = p.zone === 'low' ? 58 : 5, subH = e.sub ? 7.5 : 0
  return pic + wash(p.zone === 'low' ? '0deg' : '180deg', p.ground, p.zone === 'low' ? 40 : deep - 6) + (p.zone === 'low' ? '' : wash('0deg', p.foot, 11)) +
    bx(7, t0, 86, deep - subH - 4, esc(words), head, loud ? 19 : wide ? 15 : 10.5) +
    (e.sub ? bx(7, t0 + deep - subH - 3, 86, subH, esc(e.sub), line, wide ? 5 : 3.4) : '') +
    bx(6, 91, 46, 6, esc(e.brand), `font-family:${f};font-weight:700;letter-spacing:.08em;color:${p.zone === 'low' ? ink : foot}`, wide ? 5 : 3.4) +
    (e.small ? bx(54, 91, 40, 6, esc(e.small), `font-family:${FONTS.sans};text-align:right;opacity:.9;color:${p.zone === 'low' ? ink : foot}`, wide ? 3.4 : 2.2) : '')
}

/** ransom-note letters: each its own scrap, face, tilt */
function ransom(text: string, seed: number): string {
  const faces = ['black', 'didone', 'slab', 'clarendon', 'typewriter', 'futura', 'phosphate', 'cochin']
  const scraps = ['#fff', '#111', '#f7e463', '#e84a5f', '#9ad3f7', '#f2f0e6']
  let i = 0
  return text.split(/\s+/).map((word) => `<span style="display:inline-block;white-space:nowrap;margin:0 .15em">${[...word].map((ch) => {
    i++
    const h = hash(String(seed) + i), bg = scraps[h % scraps.length]
    const ink = bg === '#111' ? '#fff' : bg === '#e84a5f' ? '#fff' : '#111'
    return `<span style="display:inline-block;padding:0 .06em;margin:.02em;background:${bg};color:${ink};font-family:${FONTS[faces[(h >> 4) % faces.length]]};font-weight:${(h >> 8) % 2 ? 900 : 400};transform:rotate(${((h >> 12) % 13) - 6}deg) translateY(${((h >> 16) % 5) - 2}%)">${esc(ch)}</span>`
  }).join('')}</span>`).join(' ')
}

function card(e: Entry): string {
  const wide = CELL[e.family].w > CELL[e.family].h
  const f = FONTS[e.font] ?? FONTS.sans
  const photo = PHOTOS.get(e.id)
  if (photo && e.family !== 'flyer') return photoCard(e, photo, wide, f)
  const fw = WEIGHT[e.font] ?? 800
  const H = `font-family:${f};font-weight:${fw};`
  const r = hash(e.id)
  const lum = (c: string): number => { const n = parseInt(c.slice(1), 16); return 0.299 * (n >> 16) + 0.587 * ((n >> 8) & 255) + 0.114 * (n & 255) }
  const onSky = Math.abs(lum(e.palette[1]) - lum(e.palette[2])) >= Math.abs(lum(e.palette[0]) - lum(e.palette[2])) ? 'var(--ink)' : 'var(--bg)'
  const flip = (r & 1) === 1
  const brandBar = (t: number, h: number): string => bx(0, t, 100, h,
    `<span class="fitx" style="${H}letter-spacing:.04em">${esc(e.brand)}</span><span class="sm">${esc(e.small)}</span>`,
    'background:var(--ink);color:var(--bg);display:flex;align-items:center;justify-content:space-between;padding:0 5%;box-sizing:border-box;gap:4%')
  const skyAngle = 160 + (r % 40)
  const sky = (l: number, t: number, w: number, h: number): string => bx(l, t, w, h, '',
    `background:linear-gradient(${skyAngle}deg, color-mix(in srgb, var(--acc) 35%, white), var(--acc) 70%, color-mix(in srgb, var(--acc) 70%, black))`)
  switch (e.layout) {
    case 'photo': return wide
      ? sky(0, 0, 100, 80) + art(e, flip ? 64 : 3, 6, 32, 70, onSky, flip) +
        bx(flip ? 4 : 38, 8, 58, 46, esc(e.headline), `${H}color:${onSky}`, 34) +
        bx(flip ? 4 : 38, 56, 58, 20, esc(e.sub), `color:${onSky};font-weight:600`, 14) + brandBar(80, 20)
      : sky(0, 0, 100, 70) + bx(0, 56, 100, 16, '<svg viewBox="0 0 100 20" preserveAspectRatio="none" style="width:100%;height:100%"><path d="M0 12 Q30 0 60 8 T100 6 V20 H0Z" fill="var(--bg)"/></svg>') +
        bx(0, 70, 100, 14, '', 'background:var(--bg)') + art(e, 18, 20, 64, 40, onSky, flip) +
        bx(6, 3, 88, 17, esc(e.headline), `${H}color:${onSky}`, 9) +
        bx(8, 70, 84, 13, esc(e.sub), 'color:var(--ink);font-weight:600', 4.2) + brandBar(85, 15)
    case 'type': return wide
      ? bx(4, 8, 72, 64, esc(e.headline), `${H}line-height:.95`, 40) + art(e, 80, 12, 16, 52, 'var(--acc)') +
        bx(4, 76, 56, 18, esc(e.sub || e.small), 'color:var(--acc);font-weight:700', 12) +
        bx(62, 74, 34, 20, esc(e.brand), `${H}text-align:right;color:var(--acc)`, 16)
      : bx(6, 5, 88, 60, esc(e.headline), `${H}line-height:.95`, 15) +
        bx(6, 67, 66, 12, esc(e.sub), 'color:var(--acc);font-weight:700', 4.5) + art(e, 74, 66, 20, 16, 'var(--acc)') +
        bx(6, 84, 88, 8, esc(e.brand), `${H}color:var(--acc);letter-spacing:.03em`, 6) +
        bx(6, 93, 88, 5, esc(e.small), 'opacity:.8;font-weight:500', 2.6)
    case 'minimal': return wide
      ? art(e, 8, 20, 22, 60, 'var(--acc)') +
        bx(36, 20, 58, 28, esc(e.brand), `font-family:${f};font-weight:400;letter-spacing:.35em`, 22) +
        bx(36, 54, 58, 18, esc(e.headline), 'font-family:Didot,Georgia,serif;font-style:italic', 12) +
        bx(36, 78, 58, 10, esc(e.small), 'letter-spacing:.2em;opacity:.7;font-size:8px', 6)
      : art(e, 36, 26, 28, 22, 'var(--acc)') +
        bx(5, 56, 90, 8, esc(e.brand), `font-family:${f};font-weight:400;letter-spacing:.35em`, 5.5) +
        bx(10, 68, 80, 10, esc(e.headline), 'font-family:Didot,Georgia,serif;font-style:italic', 3.6) +
        bx(10, 91, 80, 4, esc(e.small), 'letter-spacing:.2em;opacity:.7', 2)
    case 'split': return wide
      ? bx(flip ? 58 : 0, 0, 42, 100, '', 'background:var(--acc)') + art(e, flip ? 64 : 6, 14, 30, 72, 'var(--bg)', flip) +
        bx(flip ? 4 : 46, 8, 50, 52, esc(e.headline), H, 30) +
        bx(flip ? 4 : 46, 62, 50, 14, esc(e.sub), 'font-weight:600', 11) +
        bx(flip ? 4 : 46, 78, 50, 16, esc(e.brand), `${H}color:var(--acc)`, 14)
      : bx(0, 0, 100, 48, '', 'background:var(--acc)') + art(e, 24, 6, 52, 38, 'var(--bg)', flip) +
        bx(6, 51, 88, 24, esc(e.headline), H, 8) +
        bx(6, 75, 88, 10, esc(e.sub), 'font-weight:600', 3.8) +
        bx(6, 86, 88, 8, esc(e.brand), `${H}color:var(--acc)`, 5.5) +
        bx(6, 94.5, 88, 4, esc(e.small), 'opacity:.75;font-weight:500', 2.4)
    case 'event': {
      const g = r % 3
      const geo = g === 0 ? bx(-20, -8, 140, 62, '', 'border-radius:50%;background:var(--acc)')
        : g === 1 ? [0, 1, 2, 3, 4].map((i) => bx(-10, 4 + i * 8, 120, 4, '', `background:var(--acc);transform:rotate(-12deg)`)).join('')
        : bx(0, 0, 100, 44, '', 'background:var(--acc);clip-path:polygon(0 0,100% 0,100% 40%,0 100%)')
      return geo + art(e, 34, 12, 32, 26, 'var(--ink)') +
        bx(6, 3, 88, 5, esc(e.brand), 'letter-spacing:.18em;font-weight:700', 2.8) +
        bx(5, 43, 90, 25, esc(e.headline).toUpperCase(), `${H}line-height:.92`, 11) +
        bx(6, 69, 88, 10, esc(e.sub), 'font-style:italic;font-weight:500', 3.6) +
        bx(0, 81, 100, 14, `<span class="fitx" style="${H}">${esc(e.small)}</span>`, 'background:var(--ink);color:var(--bg);display:flex;align-items:center;justify-content:center')
    }
    case 'hero': { // one giant picture, the words kept small (luxury, tech)
      const glow = (cx: number, cy: number): string => bx(0, 0, 100, 100, '', `background:radial-gradient(circle at ${cx}% ${cy}%, color-mix(in srgb, var(--acc) 28%, var(--bg)), var(--bg) 62%)`)
      const quiet = `font-family:${f};font-weight:400;letter-spacing:.3em`
      return wide
        ? glow(flip ? 75 : 25, 50) + art(e, flip ? 56 : 4, 5, 40, 90, 'var(--acc)', flip) +
          bx(flip ? 5 : 49, 18, 46, 38, esc(e.headline), H, 24) + bx(flip ? 5 : 49, 58, 46, 16, esc(e.sub), 'font-weight:500;opacity:.85', 10) +
          bx(flip ? 5 : 49, 78, 46, 14, esc(e.brand), quiet, 10)
        : glow(50, 38) + art(e, 9, 5, 82, 62, 'var(--acc)', flip) +
          bx(8, 69, 84, 11, esc(e.headline), `${H}text-align:center`, 5.5) + bx(8, 80, 84, 7, esc(e.sub), 'font-weight:500;opacity:.85;text-align:center', 3) +
          bx(8, 89, 56, 7, esc(e.brand), quiet, 3.6) + bx(66, 89, 28, 7, esc(e.small), 'text-align:right;opacity:.7', 2.2)
    }
    case 'quote': { // a testimonial, big, in a serif, between the set's own quotation marks
      // (the copy sometimes brings its own marks: off, so there is one pair)
      const bare = e.headline.replace(/^[\s«»“”"']+|[\s«»“”"']+$/g, '')
      const [lq, rq] = LANG === 'paris' ? ['« ', ' »'] : ['“', '”']
      const q = `font-family:Georgia,Baskerville,serif;font-style:italic;font-weight:400;line-height:1.08`
      const mark = (l: number, t: number, sz: number): string => bx(l, t, 30, 30, LANG === 'paris' ? '«' : '“', `font-family:Georgia,serif;font-size:${sz}em;color:var(--acc);line-height:1;opacity:.22`)
      return wide
        ? mark(2, -12, 70) + bx(14, 8, 62, 58, esc(lq + bare + rq), q, 30) + bx(14, 68, 62, 14, esc(e.sub), 'font-weight:600;color:var(--acc)', 10) +
          bx(78, 0, 22, 100, '', 'background:var(--acc)') + art(e, 80, 14, 18, 44, 'var(--bg)') + bx(79, 64, 20, 30, esc(e.brand), `${H}color:var(--bg);text-align:center`, 10)
        : mark(4, -4, 40) + bx(8, 14, 84, 50, esc(lq + bare + rq), q, 11) + bx(8, 65, 84, 9, esc(e.sub), 'font-weight:600;color:var(--acc)', 3.6) +
          art(e, 8, 76, 18, 14, 'var(--acc)') + bx(30, 76, 64, 14, esc(e.brand), `${H}text-align:right`, 6) +
          bx(0, 93, 100, 7, esc(e.small), 'background:var(--acc);color:var(--bg);text-align:center;font-weight:600', 2.4)
    }
    case 'retro': { // a sunburst, a round badge with the picture, the name on a ribbon (a 1950s travel or soda poster)
      const rays = `background:repeating-conic-gradient(from ${r % 30}deg at 50% ${wide ? 50 : 34}%, var(--acc) 0 8deg, color-mix(in srgb, var(--acc) 70%, var(--bg)) 8deg 16deg)`
      const ribbon = 'background:var(--ink);color:var(--bg);clip-path:polygon(0 0,100% 0,96% 50%,100% 100%,0 100%,4% 50%);text-align:center;padding:0 7%;box-sizing:border-box'
      const R = `font-family:${FONTS.clarendon};font-weight:900`
      return wide
        ? bx(0, 0, 100, 100, '', rays) + bx(36, 6, 28, 88, '', 'background:var(--bg);border-radius:50%;border:3px solid var(--ink)') + art(e, 40, 18, 20, 52, 'var(--ink)', flip) +
          bx(2, 18, 33, 40, esc(e.headline), `${R};color:var(--bg);text-shadow:2px 2px 0 var(--ink);text-align:center`, 12) + bx(2, 62, 33, 26, esc(e.sub), `font-weight:700;color:var(--bg);text-align:center;text-shadow:1px 1px 0 var(--ink)`, 10) +
          bx(66, 30, 32, 34, esc(e.brand), `${R};${ribbon}`, 14) + bx(66, 70, 32, 16, esc(e.small), 'font-weight:700;color:var(--bg);text-align:center', 7)
        : bx(0, 0, 100, 100, '', rays) + bx(20, 9, 60, 41, '', 'background:var(--bg);border-radius:50%;border:3px solid var(--ink)') + art(e, 30, 16, 40, 27, 'var(--ink)', flip) +
          bx(4, 53, 92, 15, esc(e.headline), `${R};${ribbon}`, 7) +
          bx(8, 70, 84, 13, esc(e.sub), `font-weight:700;color:var(--bg);text-align:center;text-shadow:1px 1px 0 var(--ink)`, 4.2) +
          bx(0, 86, 100, 14, esc(e.brand), `${R};background:var(--ink);color:var(--acc);text-align:center;letter-spacing:.06em`, 6)
    }
    case 'pattern': { // the picture as wallpaper, a label in the middle (packaging, a shop's own paper)
      const wall = `opacity:.5;background:${artTile(e.art, e.palette[2])} 0 0/${wide ? 12 : 22}% auto, var(--bg)`
      return bx(-5, -5, 110, 110, '', `${wall};transform:rotate(${flip ? -8 : 8}deg)`) + (wide
        ? bx(22, 14, 56, 72, '', 'background:var(--bg);border:3px solid var(--ink);border-radius:6px;box-shadow:4px 4px 0 var(--acc)') +
          bx(26, 18, 48, 36, esc(e.headline), `${H}text-align:center`, 20) + bx(26, 56, 48, 14, esc(e.sub), 'text-align:center;font-weight:500', 8) +
          bx(26, 71, 48, 12, esc(e.brand), `${H}color:var(--acc);text-align:center;letter-spacing:.08em`, 8)
        : bx(10, 26, 80, 50, '', 'background:var(--bg);border:3px solid var(--ink);border-radius:50% / 22%;box-shadow:3px 3px 0 var(--acc)') +
          bx(16, 32, 68, 18, esc(e.brand), `${H}color:var(--acc);text-align:center`, 7) + bx(16, 50, 68, 13, esc(e.headline), `font-family:${f};text-align:center;font-weight:600`, 4.4) +
          bx(16, 63, 68, 9, esc(e.sub), 'text-align:center;opacity:.8', 3) + bx(0, 88, 100, 12, esc(e.small), 'background:var(--ink);color:var(--bg);text-align:center;font-weight:700', 3))
    }
    case 'sale': { // a starburst shouting a number or a word, askew; the rest tidy beneath
      const star = `background:var(--acc);clip-path:polygon(${burst(16, 0.78)});transform:rotate(${flip ? 8 : -8}deg);text-align:center;color:var(--bg)`
      return wide
        ? bx(0, 0, 100, 100, '', 'background:repeating-linear-gradient(135deg, transparent 0 14px, rgba(0,0,0,.05) 14px 28px)') +
          bx(flip ? 66 : 2, 2, 32, 96, `<span style="${H}">${esc(e.headline)}</span>`, `${star};padding:0 17%;box-sizing:border-box`, 20) +
          bx(flip ? 4 : 37, 12, 58, 44, esc(e.sub), `${H}`, 22) + art(e, flip ? 50 : 84, 58, 13, 34, 'var(--acc)') +
          bx(flip ? 4 : 37, 62, 44, 28, esc(e.brand), `${H}color:var(--acc)`, 16)
        : bx(0, 0, 100, 100, '', 'background:repeating-linear-gradient(135deg, transparent 0 10px, rgba(0,0,0,.05) 10px 20px)') +
          bx(6, 4, 88, 60, `<span style="${H}">${esc(e.headline)}</span>`, `${star};padding:0 14%;box-sizing:border-box`, 12) +
          bx(6, 64, 88, 13, esc(e.sub), `${H}text-align:center`, 5) + art(e, 6, 79, 16, 13, 'var(--acc)') +
          bx(26, 79, 68, 13, esc(e.brand), `${H}color:var(--acc);text-align:right`, 5.5) + bx(6, 93, 88, 5, esc(e.small), 'opacity:.7;text-align:center', 2.2)
    }
    case 'comic': { // a character with something to say: the picture, a speech bubble, a halftone sky
      const dots = 'background:radial-gradient(color-mix(in srgb, var(--acc) 60%, var(--bg)) 30%, transparent 33%) 0 0/7px 7px, var(--bg)'
      const bubble = (l: number, t: number, w: number, h: number, tail: string): string =>
        bx(l, t, w, h, `<svg viewBox="0 0 100 100" preserveAspectRatio="none"><path d="M8 4 H92 Q98 4 98 12 V70 Q98 78 90 78 H${tail} Q6 78 4 70 V12 Q4 4 12 4 Z" fill="#fff" stroke="#111" stroke-width="2.5" vector-effect="non-scaling-stroke"/></svg>`)
      const say = `font-family:${FONTS.comic};font-weight:700;color:#111;text-align:center`
      return wide
        ? bx(0, 0, 100, 100, '', dots) + art(e, 3, 30, 22, 66, 'var(--ink)', flip) +
          bubble(22, 4, 52, 88, '40 L22 98 L30 78') + bx(26, 10, 44, 54, esc(e.headline), say, 24) +
          bx(76, 12, 22, 50, esc(e.sub), `font-weight:700;color:var(--ink)`, 10) + bx(76, 68, 22, 24, esc(e.brand), `${H}color:var(--acc);text-shadow:1px 1px 0 var(--ink)`, 12)
        : bx(0, 0, 100, 100, '', dots) + bubble(4, 3, 92, 48, '46 L28 98 L34 78') + bx(10, 7, 80, 28, esc(e.headline), say, 8) +
          art(e, 8, 50, 46, 32, 'var(--ink)', flip) + bx(56, 52, 40, 28, esc(e.sub), 'font-weight:700', 4) +
          bx(0, 84, 100, 16, esc(e.brand), `${H}background:var(--ink);color:var(--acc);text-align:center`, 6.5)
    }
    case 'neon': { // a night sign: dark brick, the words and the picture in glowing tube
      const glow = (c: string): string => `color:${c};text-shadow:0 0 2px #fff, 0 0 6px ${c}, 0 0 14px ${c}`
      const brick = 'background:repeating-linear-gradient(0deg, rgba(255,255,255,.04) 0 1px, transparent 1px 9px), repeating-linear-gradient(90deg, rgba(255,255,255,.03) 0 1px, transparent 1px 18px), #16121c'
      const tube = `filter:drop-shadow(0 0 2px #fff) drop-shadow(0 0 6px ${e.palette[2]})`
      return wide
        ? bx(0, 0, 100, 100, '', brick) + art(e, flip ? 76 : 4, 14, 20, 72, e.palette[2], flip).replace('style="', `style="${tube};`) +
          bx(flip ? 4 : 27, 10, 68, 50, esc(e.headline), `font-family:${FONTS.signpainter};${glow(e.palette[2])};text-align:center`, 34) +
          bx(flip ? 4 : 27, 62, 68, 14, esc(e.sub), `${glow(e.palette[0])};text-align:center;font-weight:600`, 9) +
          bx(flip ? 4 : 27, 78, 68, 14, esc(e.brand), `font-family:${f};${glow('#fff')};text-align:center;letter-spacing:.2em`, 9)
        : bx(0, 0, 100, 100, '', brick) + art(e, 26, 8, 48, 32, e.palette[2], flip).replace('style="', `style="${tube};`) +
          bx(5, 42, 90, 24, esc(e.headline), `font-family:${FONTS.signpainter};${glow(e.palette[2])};text-align:center`, 12) +
          bx(8, 67, 84, 10, esc(e.sub), `${glow(e.palette[0])};text-align:center;font-weight:600`, 4) +
          bx(6, 80, 88, 9, esc(e.brand), `font-family:${f};${glow('#fff')};text-align:center;letter-spacing:.2em`, 4.6) +
          bx(6, 91, 88, 6, esc(e.small), 'color:#aaa;text-align:center', 2.4)
    }
    case 'swiss': { // a museum's poster: big plain geometry overlapping, small grotesk on a strict grid
      const g = r % 3
      const shapes = g === 0 ? bx(-10, -6, 90, 62, '', 'border-radius:50%;background:color-mix(in srgb, var(--acc) 70%, white)') + bx(30, 20, 80, 54, '', 'border-radius:50%;background:var(--ink);opacity:.8')
        : g === 1 ? [0, 1, 2, 3].map((i) => bx(8 + i * 22, 6 + i * 5, 14, 60 - i * 6, '', `background:${i % 2 ? 'var(--ink)' : 'var(--acc)'}`)).join('')
        : bx(10, 4, 80, 64, '', 'background:var(--acc);clip-path:polygon(50% 0,100% 100%,0 100%)') + bx(30, 30, 40, 40, '', 'border-radius:50%;background:var(--bg)')
      const grot = `font-family:${FONTS.gill};font-weight:600`
      return wide
        ? bx(0, 0, 52, 100, '', '') + shapes.replace(/left:(-?[\d.]+)%;top:(-?[\d.]+)%;width:([\d.]+)%;height:([\d.]+)%/g, (_m, l, t, w, h) => `left:${+l * 0.5}%;top:${+t * 1.4}%;width:${+w * 0.5}%;height:${+h * 1.4}%`) +
          bx(56, 10, 40, 50, esc(e.headline).toLowerCase(), `${grot};line-height:1`, 22) + bx(56, 62, 40, 14, esc(e.sub), grot + ';font-weight:400', 8) +
          bx(56, 80, 40, 12, esc(e.brand), grot + ';color:var(--acc)', 8)
        : shapes + bx(6, 70, 60, 16, esc(e.headline).toLowerCase(), `${grot};line-height:1`, 6.5) + bx(6, 86, 60, 9, esc(e.sub), grot + ';font-weight:400', 2.8) +
          bx(70, 70, 24, 26, esc(e.brand), `${grot};text-align:right;color:var(--acc)`, 3.4) + bx(70, 92, 24, 5, esc(e.small), 'text-align:right;font-size:8px;opacity:.7', 2)
    }
    case 'ransom': { // the headline cut letter by letter from magazines
      return bx(0, 0, 100, 100, '', 'box-shadow:inset 0 0 12px rgba(0,0,0,.25)') +
        bx(4, 4, 92, wide ? 56 : 44, `<div style="text-align:center;line-height:1.15">${ransom(e.headline.toUpperCase(), r)}</div>`, '', wide ? 15 : 9) +
        art(e, wide ? 4 : 30, wide ? 62 : 49, wide ? 14 : 40, wide ? 34 : 22, 'var(--ink)', flip) +
        bx(wide ? 22 : 6, wide ? 62 : 72, wide ? 74 : 88, wide ? 20 : 14, esc(e.sub), `font-family:${FONTS.typewriter};text-align:center`, wide ? 9 : 4.6) +
        bx(wide ? 22 : 6, wide ? 84 : 87, wide ? 74 : 88, wide ? 12 : 10, esc(e.small || e.brand), `font-family:${FONTS.black};font-weight:900;text-align:center;color:var(--acc)`, wide ? 7 : 5)
    }
    case 'notebook': { // a page torn from a school notebook: blue rules, the red margin, ballpoint
      const ruled = 'background:repeating-linear-gradient(180deg, transparent 0 9.2%, #9ec3e6 9.2% 10%), #fdfdf6'
      const pen = '#1d3c8f'
      return bx(0, 0, 100, 100, '', ruled) + bx(13, 0, 1, 100, '', 'background:#e88') +
        [...Array(6)].map((_, i) => bx(3, 8 + i * 16, 5, 4, '', 'background:#777;border-radius:50%')).join('') +
        bx(16, 3, 80, 18, esc(e.headline), `font-family:${FONTS.bradley};font-weight:700;color:${pen};text-decoration:underline;text-align:center`, 9) +
        art(e, 56, 22, 36, 26, pen, flip) +
        bx(17, 24, 40, 50, esc(e.sub), `font-family:${FONTS.bradley};color:${pen};line-height:1.25`, 6) +
        bx(16, 78, 80, 16, esc(e.small), `font-family:${FONTS.bradley};font-weight:700;color:#b0102a;text-align:center;transform:rotate(-3deg)`, 6)
    }
    case 'menu': { // the takeaway's menu: the name in a band, the dishes with their prices
      const items = (e.sub ?? '').split(/\s*·\s*/).filter(Boolean).slice(0, 6)
      const rows = items.map((it) => {
        const m = it.match(/^(.*?)\s+([\d,.]+\s?(?:€|\$)|\$[\d.]+)$/)
        return `<div style="display:flex;gap:4%;white-space:nowrap"><span style="overflow:hidden">${esc(m ? m[1] : it)}</span><span style="flex:1;border-bottom:1px dotted currentColor;margin-bottom:.3em"></span><b>${esc(m ? m[2] : '')}</b></div>`
      }).join('')
      return bx(0, 0, 100, 22, esc(e.brand), `font-family:${FONTS.phosphate};background:var(--acc);color:var(--bg);text-align:center`, 12) +
        bx(5, 23, 90, 10, esc(e.headline), `font-family:${FONTS.signpainter};text-align:center;color:var(--acc)`, 7) +
        art(e, 70, 34, 26, 18, 'var(--acc)', flip) +
        bx(6, 35, flip ? 62 : 62, 50, rows, `font-family:${FONTS.din};font-weight:700;line-height:1.3`, 5.6) +
        bx(0, 87, 100, 13, esc(e.small), `font-family:${FONTS.black};font-weight:900;background:var(--ink);color:var(--bg);text-align:center`, 6)
    }
    case 'gig': { // a xeroxed show bill on loud paper: the venue in a black band, the act huge and askew, the art in coarse dots
      const tilt = ((r % 7) - 3) * 1.2
      return bx(0, 0, 100, 100, '', 'box-shadow:inset 0 0 14px rgba(0,0,0,.35)') +
        bx(0, 3, 100, 11, esc(e.brand).toUpperCase(), `${H}background:var(--ink);color:var(--bg);text-align:center;letter-spacing:.05em`, 7) +
        bx(4, 15, 92, 28, esc(e.headline).toUpperCase(), `font-family:${FONTS.black};font-weight:900;line-height:.9;text-align:center;transform:rotate(${tilt}deg)`, 16) +
        art(e, 22, 43, 56, 28, 'var(--ink)', flip) +
        bx(22, 43, 56, 28, '', 'background:radial-gradient(var(--bg) 28%, transparent 32%) 0 0/3px 3px;mix-blend-mode:screen;opacity:.55') +
        bx(5, 72, 90, 13, esc(e.sub), `font-family:${FONTS.condensed};font-weight:700;text-align:center;color:var(--acc)`, 5.5) +
        bx(5, 86, 90, 11, esc(e.small), `font-family:${FONTS.black};font-weight:900;text-align:center`, 7)
    }
    case 'lost': { // LOST / PERDU: the word in red, the snapshot in its frame, the name, the plea
      return bx(46, -2, 10, 6, '', 'background:#bbb;transform:rotate(3deg)') +
        bx(4, 3, 92, 19, esc(e.headline).toUpperCase(), `font-family:${FONTS.black};font-weight:900;color:var(--acc);text-align:center;line-height:.95`, 16) +
        bx(16, 23, 68, 34, '', 'background:color-mix(in srgb, var(--ink) 12%, var(--bg));border:2px solid var(--ink)') +
        art(e, 22, 25, 56, 30, 'var(--ink)', flip) +
        bx(6, 58, 88, 10, esc(e.brand).toUpperCase(), `${H}text-align:center`, 7) +
        bx(7, 68, 86, 19, esc(e.sub), `font-family:${f};text-align:center`, 4.6) +
        bx(6, 88, 88, 9, esc(e.small), 'font-weight:800;text-align:center;border-top:1px dashed var(--ink)', 4.4)
    }
    case 'notice': { // a typed notice in its ruled frame, a strip of tape across the head
      return bx(4, 4, 92, 92, '', 'border:1.5px double var(--ink)') +
        bx(34, -3, 32, 8, '', 'background:rgba(255,250,210,.6);transform:rotate(-5deg)') +
        bx(9, 7, 82, 8, esc(e.brand), `font-family:${FONTS.mono};letter-spacing:.06em;text-align:center;opacity:.8`, 3.4) +
        bx(9, 16, 82, 15, esc(e.headline).toUpperCase(), `font-family:${FONTS.mono};font-weight:800;text-align:center;text-decoration:underline;color:var(--acc)`, 8) +
        bx(10, 33, 80, 50, esc(e.sub), `font-family:${FONTS.mono};line-height:1.15`, 5.5) +
        bx(10, 84, 80, 8, esc(e.small), `font-family:${FONTS.mono};font-style:italic;text-align:right`, 3.4)
    }
    default: { // the flyer: a photocopied sheet, hand-lettered, tear-off tabs along the foot
      const tabs = Array.from({ length: 7 }, (_, i) => bx(i * (100 / 7), 76, 100 / 7, 24,
        `<span style="writing-mode:vertical-rl;font-size:7px;font-family:Menlo,monospace">${esc(e.small)}</span>`,
        `border-left:${i ? '1px dashed #999' : 'none'};display:flex;justify-content:center;overflow:hidden;transform:translateY(${(hash(e.id + i) % 3)}px) rotate(${(hash(e.id + i) % 5) - 2}deg)`)).join('')
      return bx(-5, -5, 110, 110, '', `background:radial-gradient(circle at ${r % 100}% ${(r >> 8) % 100}%, transparent 40%, rgba(0,0,0,.08));`) +
        `<div class="b" style="left:0;top:0;width:100%;height:100%;transform:rotate(${((r % 5) - 2) * 0.6}deg)">` +
        bx(6, 4, 88, 18, esc(e.headline), `font-family:${FONTS.hand};font-weight:700;color:#141414;text-align:center;justify-content:safe center`, 9) +
        art(e, 32, 23, 36, 25, e.palette[2]) +
        bx(7, 50, 86, 25, esc(e.sub), `font-family:${FONTS.hand};color:#222;text-align:center;justify-content:safe center`, 5.5) + tabs + '</div>'
    }
  }
}

function page(entries: Entry[], rects: Record<AfficheFamily, AfficheRect[]>, height: number): string {
  const seen: Record<AfficheFamily, number> = { portrait: 0, landscape: 0, wide: 0, flyer: 0 }
  const cards = entries.map((e) => {
    const rc = rects[e.family][seen[e.family]++]
    // (the tear-off sheet is always the copier's white; the other flyers bring their own paper)
    const [bg, ink, acc] = e.layout === 'flyer' ? ['#f2f0e6', '#151515', e.palette[2]] : e.palette
    // (the card drawn over its gutter too, so the gutter is its own ground; the content keeps to the cell)
    return `<div class="card" style="left:${rc.x - GUTTER}px;top:${rc.y - GUTTER}px;padding:${GUTTER}px;--bg:${bg};--ink:${ink};--acc:${acc};background:${bg};color:${ink}">
      <div class="in" style="--grain:${e.family === 'flyer' ? 0.55 : 0.3};width:${rc.w}px;height:${rc.h}px;font-size:${rc.h / 100}px;font-family:${FONTS[e.font] ?? FONTS.sans}">${card(e)}</div></div>`
  }).join('\n')
  return `<!doctype html><html><head><meta charset="utf-8"><style>
    html,body{margin:0;width:${PAGE_W}px;height:${height}px;background:#777;overflow:hidden}
    .card{position:absolute;overflow:hidden}
    .in{position:relative;overflow:hidden}
    .in::after{content:'';position:absolute;inset:0;pointer-events:none;mix-blend-mode:multiply;opacity:var(--grain);background:url("data:image/svg+xml,${encodeURIComponent('<svg xmlns="http://www.w3.org/2000/svg" width="160" height="160"><filter id="n"><feTurbulence type="fractalNoise" baseFrequency=".9" numOctaves="2" seed="4"/><feColorMatrix values="0 0 0 0 .5  0 0 0 0 .45  0 0 0 0 .4  0 0 0 1.4 -.35"/></filter><rect width="100%" height="100%" filter="url(#n)"/></svg>')}")}
    .b{position:absolute;display:flex;flex-direction:column;justify-content:safe center;overflow:hidden;line-height:1.05;word-break:normal;overflow-wrap:normal;hyphens:none}
    .b svg{width:100%;height:100%}
    .sm{font-size:max(7px,2.4em);opacity:.85;text-align:right;white-space:nowrap;overflow:hidden;text-overflow:clip;flex:1}
    .fitx{white-space:nowrap;font-size:6em}
  </style></head><body>${cards}</body></html>`
}

/** each fitted box: from its largest size down until the text fits the box (the page's own script) */
const FIT = `(() => {
  for (const el of document.querySelectorAll('.fit')) {
    const unit = parseFloat(getComputedStyle(el.closest('.in')).fontSize)
    let s = parseFloat(el.dataset.max) * unit
    el.style.fontSize = s + 'px'
    while (s > 5 && (el.scrollHeight > el.clientHeight + 1 || el.scrollWidth > el.clientWidth + 1)) { s *= 0.94; el.style.fontSize = s + 'px' }
    // (words never break mid-word unless even the smallest size cannot hold one)
    if (el.scrollWidth > el.clientWidth + 1) el.style.overflowWrap = 'anywhere'
  }
  for (const el of document.querySelectorAll('.fitx')) {
    const box = el.parentElement
    let s = box.clientHeight * 0.6
    el.style.fontSize = s + 'px'
    const room = () => box.clientWidth * (el.nextElementSibling ? 0.62 : 0.92)
    while (s > 5 && el.scrollWidth > room()) { s *= 0.94; el.style.fontSize = s + 'px' }
  }
})()`

const sets = process.argv.slice(2).filter((a) => !a.startsWith('-'))
const out = resolve(process.env.AFFICHE_OUT ?? 'public/affiches')
mkdirSync(out, { recursive: true })
const browser = await chromium.launch()
for (const set of sets.length ? sets : ['paris', 'sf']) {
  // (a .json path paints a trial set beside itself: AFFICHE_LANG=paris|sf picks its quotation marks)
  const trial = set.endsWith('.json')
  LANG = trial ? (process.env.AFFICHE_LANG ?? 'paris') : set
  const entries = JSON.parse(readFileSync(trial ? resolve(set) : resolve(`runtime/data/posters/${set}.json`), 'utf8')) as Entry[]
  const counts = Object.fromEntries(FAMILIES.map((f) => [f, entries.filter((e) => e.family === f).length])) as Record<AfficheFamily, number>
  const { rects, height } = packAffiches(counts)
  await loadPhotos(entries)
  const pg = await browser.newPage({ viewport: { width: PAGE_W, height } })
  await pg.setContent(page(entries, rects, height))
  await pg.evaluate(() => document.fonts.ready)
  await pg.evaluate(FIT)
  const png = await pg.screenshot({ type: 'png' })
  await pg.close()
  if (trial) { await sharp(png).extract({ left: 0, top: 0, width: PAGE_W, height: Math.min(height, Number(process.env.AFFICHE_CROP ?? height)) }).png().toFile(set.replace(/\.json$/, '.png')); continue }
  await sharp(png).webp({ quality: 90 }).toFile(`${out}/${set}.webp`)
  if (process.env.AFFICHE_PREVIEW) await sharp(png).resize(Math.round(PAGE_W / 2)).png().toFile(`${out}/${set}-preview.png`)
  console.log(`${set}: ${entries.length} ads, ${JSON.stringify(counts)}, page ${PAGE_W}×${height}`)
}
await browser.close()
