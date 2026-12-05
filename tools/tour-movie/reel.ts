/**
 * A HIGHLIGHT REEL from tour-movie clips: cut, captioned, cross-faded, one H.264 file.
 *
 *   node --experimental-strip-types tools/tour-movie/reel.ts <spec.json> [--out=reel.mp4] [--vertical]
 *
 * --vertical makes a 1080×1920 (9:16) cut for Instagram Reels / TikTok / Shorts: landscape clips are centre-cropped
 * (a clip's optional "cx", 0..1, moves the crop: 0 = left edge, 0.5 = centre), portrait clips are just scaled, and
 * the captions are wrapped and set in the top third, above the rider and inside the apps' safe zone (clear of the
 * header, the bottom caption/UI band and the right-hand button column). Default output name gets "-vertical".
 *
 * spec.json:
 *   { "title": "CityEngine", "subtitle": "San Francisco · Paris", "outro": ["…", "…"],
 *     "clips": [ { "file": "wharf.mp4", "start": 6, "dur": 9, "title": "Fisherman's Wharf", "sub": "San Francisco" }, … ] }
 * Clip files are relative to the spec. The title sits over the first clip; the outro is a card of its own.
 *
 * The system ffmpeg here has no drawtext (built without freetype), so every caption is a transparent PNG drawn by
 * sharp from SVG and faded in and out with overlay.
 */
import { spawnSync } from 'node:child_process'
import { mkdirSync, readFileSync } from 'node:fs'
import { resolve, dirname } from 'node:path'
import sharp from 'sharp'

// ---- tunables ----
const VERTICAL = process.argv.includes('--vertical')
const W = VERTICAL ? 1080 : 1920, H = VERTICAL ? 1920 : 1080, FPS = 30
/** vertical safe zone (px): the apps cover ~ the bottom 20 % and a ~130 px button column on the right */
const V_SIDE = 70, V_RIGHT = 150
/** vertical caption top (px from the frame top): above the rider, below the apps' ~200 px header */
const V_CAP_TOP = 300
/** vertical caption sizes; titles wrap at this many px (estimated, AVG_EM × size per character) */
const V_TITLE_PX = 76, V_SUB_PX = 34, V_LINE = 1.12, AVG_EM = 0.56
/** cross-fade length, seconds, and the transitions it cycles through (ffmpeg xfade names) */
const XF = 0.6
const TRANSITIONS = ['fade', 'smoothleft', 'fade', 'circleopen', 'fade', 'slideleft', 'fade', 'radial', 'fade', 'smoothup']
/** caption: in after CAP_IN s, out CAP_OUT s before the clip ends, fading over CAP_FADE */
const CAP_IN = 0.5, CAP_OUT = 1.0, CAP_FADE = 0.5
const TITLE_DUR = 3.2, OUTRO_DUR = 3.5
const FONT = 'Avenir Next, Helvetica Neue, Helvetica, sans-serif'
const CRF = 22

type Clip = { file: string; start: number; dur: number; title: string; sub?: string; cx?: number }
type Spec = { title: string; subtitle?: string; outro?: string[]; clips: Clip[] }
const specPath = resolve(process.argv[2] ?? '')
const spec = JSON.parse(readFileSync(specPath, 'utf8')) as Spec
const dir = dirname(specPath)
const outArg = process.argv.find((a) => a.startsWith('--out='))?.slice(6)
const out = resolve(outArg ?? resolve(dir, VERTICAL ? 'reel-vertical.mp4' : 'reel.mp4'))
const tmp = resolve(dir, '.reel-tmp')
mkdirSync(tmp, { recursive: true })
const esc = (t: string): string => t.replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/'/g, '&#39;')

/** greedy word wrap by estimated text width */
function wrap(t: string, px: number, maxW: number): string[] {
  const lines: string[] = []
  let cur = ''
  for (const w of t.split(/\s+/)) {
    const next = cur ? `${cur} ${w}` : w
    if (cur && next.length * px * AVG_EM > maxW) { lines.push(cur); cur = w } else cur = next
  }
  if (cur) lines.push(cur)
  return lines
}
/** vertical caption: same look, stacked and wrapped, its top V_CAP_TOP below the frame's */
async function captionV(c: Clip, f: string): Promise<void> {
  const x = V_SIDE + 34, maxW = W - x - V_RIGHT
  const lines = wrap(c.title, V_TITLE_PX, maxW)
  const lh = V_TITLE_PX * V_LINE, subH = c.sub ? V_SUB_PX * 1.9 : 0
  const blockH = subH + lines.length * lh
  const top = V_CAP_TOP
  const svg = `<svg width="${W}" height="${H}" xmlns="http://www.w3.org/2000/svg">
    <defs><linearGradient id="g" x1="0" x2="1"><stop offset="0" stop-color="#000" stop-opacity="0.55"/><stop offset="1" stop-color="#000" stop-opacity="0"/></linearGradient>
    <filter id="s"><feDropShadow dx="0" dy="2" stdDeviation="3" flood-opacity="0.6"/></filter></defs>
    <rect x="0" y="${top - 40}" width="${W}" height="${blockH + 80}" fill="url(#g)"/>
    <rect x="${V_SIDE}" y="${top - 8}" width="6" height="${blockH + 8}" fill="#ffcc33"/>
    ${c.sub ? `<text x="${x + 4}" y="${top + V_SUB_PX}" font-family="${FONT}" font-size="${V_SUB_PX}" font-weight="600" letter-spacing="6" fill="#ffcc33" filter="url(#s)">${esc(c.sub.toUpperCase())}</text>` : ''}
    ${lines.map((l, i) => `<text x="${x}" y="${top + subH + (i + 0.82) * lh}" font-family="${FONT}" font-size="${V_TITLE_PX}" font-weight="700" fill="#fff" filter="url(#s)">${esc(l)}</text>`).join('')}
  </svg>`
  await sharp(Buffer.from(svg)).png().toFile(f)
}
/** lower-left caption: a soft dark band, the place in bold, the city small above it */
async function caption(c: Clip, f: string): Promise<void> {
  if (VERTICAL) return captionV(c, f)
  const svg = `<svg width="${W}" height="${H}" xmlns="http://www.w3.org/2000/svg">
    <defs><linearGradient id="g" x1="0" x2="1"><stop offset="0" stop-color="#000" stop-opacity="0.55"/><stop offset="1" stop-color="#000" stop-opacity="0"/></linearGradient>
    <filter id="s"><feDropShadow dx="0" dy="2" stdDeviation="3" flood-opacity="0.6"/></filter></defs>
    <rect x="0" y="${H - 250}" width="1100" height="170" fill="url(#g)"/>
    <rect x="80" y="${H - 222}" width="6" height="116" fill="#ffcc33"/>
    ${c.sub ? `<text x="108" y="${H - 186}" font-family="${FONT}" font-size="30" font-weight="600" letter-spacing="6" fill="#ffcc33" filter="url(#s)">${esc(c.sub.toUpperCase())}</text>` : ''}
    <text x="104" y="${H - 118}" font-family="${FONT}" font-size="68" font-weight="700" fill="#fff" filter="url(#s)">${esc(c.title)}</text>
  </svg>`
  await sharp(Buffer.from(svg)).png().toFile(f)
}
async function titleCard(f: string): Promise<void> {
  const svg = `<svg width="${W}" height="${H}" xmlns="http://www.w3.org/2000/svg">
    <defs><filter id="s"><feDropShadow dx="0" dy="3" stdDeviation="6" flood-opacity="0.7"/></filter>
    <radialGradient id="v"><stop offset="0.3" stop-color="#000" stop-opacity="0.15"/><stop offset="1" stop-color="#000" stop-opacity="0.6"/></radialGradient></defs>
    <rect width="${W}" height="${H}" fill="url(#v)"/>
    <text x="${W / 2}" y="${H / 2 + 10}" text-anchor="middle" font-family="${FONT}" font-size="${VERTICAL ? 140 : 150}" font-weight="800" letter-spacing="4" fill="#fff" filter="url(#s)">${esc(spec.title)}</text>
    ${spec.subtitle ? `<text x="${W / 2}" y="${H / 2 + 90}" text-anchor="middle" font-family="${FONT}" font-size="${VERTICAL ? 38 : 44}" font-weight="600" letter-spacing="${VERTICAL ? 6 : 10}" fill="#ffcc33" filter="url(#s)">${esc(spec.subtitle.toUpperCase())}</text>` : ''}
  </svg>`
  await sharp(Buffer.from(svg)).png().toFile(f)
}
async function outroCard(f: string): Promise<void> {
  const lines = spec.outro ?? []
  const svg = `<svg width="${W}" height="${H}" xmlns="http://www.w3.org/2000/svg">
    <rect width="${W}" height="${H}" fill="#101418"/>
    <text x="${W / 2}" y="${H / 2 - 40}" text-anchor="middle" font-family="${FONT}" font-size="110" font-weight="800" fill="#fff">${esc(spec.title)}</text>
    ${lines.map((l, i) => `<text x="${W / 2}" y="${H / 2 + 50 + i * (VERTICAL ? 64 : 56)}" text-anchor="middle" font-family="${FONT}" font-size="${VERTICAL ? 44 : 40}" font-weight="500" fill="${i === 0 ? '#ffcc33' : '#c8ccd0'}">${esc(l)}</text>`).join('')}
  </svg>`
  await sharp(Buffer.from(svg)).png().toFile(f)
}

const inputs: string[] = []
const filters: string[] = []
let n = 0
const addInput = (...a: string[]): number => { inputs.push(...a); return n++ }

const titlePng = resolve(tmp, 'title.png'); await titleCard(titlePng)
const outroPng = resolve(tmp, 'outro.png'); await outroCard(outroPng)
const segs: { label: string; dur: number }[] = []
for (const [i, c] of spec.clips.entries()) {
  const cap = resolve(tmp, `cap${i}.png`); await caption(c, cap)
  const v = addInput('-ss', String(c.start), '-t', String(c.dur), '-i', resolve(dir, c.file))
  const p = addInput('-loop', '1', '-t', String(c.dur), '-i', cap)
  // the opening caption waits for the title to go
  const capIn = i === 0 ? TITLE_DUR : CAP_IN
  const capOut = Math.max(capIn + CAP_FADE, c.dur - CAP_OUT - CAP_FADE)
  // vertical: fill the frame (scale the short side up), then crop to W×H around cx
  const fit = VERTICAL
    ? `scale=${W}:${H}:force_original_aspect_ratio=increase:flags=lanczos,crop=${W}:${H}:(iw-${W})*${c.cx ?? 0.5}:(ih-${H})/2`
    : `scale=${W}:${H}:flags=lanczos`
  filters.push(`[${v}:v]${fit},fps=${FPS},format=yuv420p,setpts=PTS-STARTPTS[v${i}]`)
  filters.push(`[${p}:v]format=rgba,fade=in:st=${capIn}:d=${CAP_FADE}:alpha=1,fade=out:st=${capOut}:d=${CAP_FADE}:alpha=1[c${i}]`)
  let last = `[v${i}][c${i}]overlay=format=auto`
  if (i === 0) {
    // the title over the opening shot, before its caption
    const t = addInput('-loop', '1', '-t', String(c.dur), '-i', titlePng)
    filters.push(`[${t}:v]format=rgba,fade=in:st=0.2:d=0.6:alpha=1,fade=out:st=${TITLE_DUR - 0.6}:d=0.6:alpha=1[t0]`)
    filters.push(`${last}[o0]`); last = `[o0][t0]overlay=format=auto`
  }
  filters.push(`${last},format=yuv420p,setsar=1[s${i}]`)
  segs.push({ label: `s${i}`, dur: c.dur })
}
const o = addInput('-loop', '1', '-t', String(OUTRO_DUR), '-i', outroPng)
filters.push(`[${o}:v]fps=${FPS},format=yuv420p,setsar=1,fade=in:st=0:d=0.4[s${segs.length}]`)
segs.push({ label: `s${segs.length}`, dur: OUTRO_DUR })

// chain the cross-fades: each offset is the running length less one fade
let cur = segs[0].label, len = segs[0].dur
for (let i = 1; i < segs.length; i++) {
  const t = i === segs.length - 1 ? 'fadeblack' : TRANSITIONS[(i - 1) % TRANSITIONS.length]
  const lab = i === segs.length - 1 ? 'vout' : `x${i}`
  filters.push(`[${cur}][${segs[i].label}]xfade=transition=${t}:duration=${XF}:offset=${(len - XF).toFixed(3)}[${lab}]`)
  cur = lab; len += segs[i].dur - XF
}
console.log(`${spec.clips.length} clips, ${len.toFixed(1)} s → ${out}`)
const r = spawnSync('ffmpeg', ['-hide_banner', '-loglevel', 'error', '-y', ...inputs, '-filter_complex', filters.join(';'), '-map', '[vout]',
  '-c:v', 'libx264', '-preset', 'slow', '-crf', String(CRF), '-pix_fmt', 'yuv420p', '-movflags', '+faststart', '-r', String(FPS), out], { stdio: 'inherit' })
process.exit(r.status ?? 1)
