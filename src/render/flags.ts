/**
 * FLAGS (owner, 2026-10-03: "SF is festooned with many flags … not just US but city, county, state, other countries";
 * "flags will be important when we add other cities, to remind the rider where they are"). OSM's flagpoles, sorted
 * into designs by tools/flags.ts (public/flags/<city>.json), drawn here: a pole, a ball on top, and the flag flying
 * from it on the prevailing west wind, a little wave in the cloth. The designs are drawn on a canvas — national and
 * civic flags are public-domain designs, so nothing is fetched — once, into one atlas: the Stars and Stripes, the
 * California bear flag, San Francisco's phoenix, the rainbow, and the countries OSM names.
 */
import { keepGeometry } from './keep-geometry.ts'
import { Mesh } from '@babylonjs/core/Meshes/mesh'
import type { Scene } from '@babylonjs/core/scene'
import { DynamicTexture } from '@babylonjs/core/Materials/Textures/dynamicTexture'
import { StandardMaterial } from '@babylonjs/core/Materials/standardMaterial'
import { Color3 } from '@babylonjs/core/Maths/math.color'
import { MeshBuilder } from './buildings.ts'
import { prism } from './models.ts'
import { cartoonMaterial } from './cartoon-material.ts'
import type { TileLayer } from './city.ts'
import type { Terrain } from '../city/terrain.ts'

export interface FlagPole {
  lat: number; lon: number; flag: string; pole: number; roof?: number; osm?: number
  /** more flags down the same pole, under the first (Pier 39's poles carry two) */
  more?: string[]
  /** long ribbon streamers flying from the pole: their colours, top down (`streamer_<colour>` cells) */
  streamers?: string[]
  /** a black pole, not a white one */
  black?: boolean
}

const KINDS = ['us', 'california', 'sanfrancisco', 'pride', 'taiwan', 'china', 'france', 'germany', 'italy', 'ireland',
  'japan', 'korea', 'uk', 'ukraine', 'un', 'india', 'uae', 'philippines', 'mexico', 'canada', 'banner', 'banner2', 'banner3', 'banner4',
  // (appended: Pier 39's own flag, and the plain colours its streamers are cut from)
  'pier39', 'streamer_orange', 'streamer_yellow', 'streamer_green', 'streamer_red', 'streamer_sky']
const COLS = 6
const ROWS = 5
const W = 240
const H = 150
/** the world-flag cells (national flags, below the legacy block): size, and how many to a row */
const WCW = 128
const WCH = 80
const WCOLS = 16
/** the whole atlas, in full-size units (≤ 2048 × 2048) */
const ATLAS_W = Math.max(COLS * W, WCOLS * WCW)
/** the atlas's scale on the memory-lean tiers */
export const FLAG_LEAN_SCALE = 0.5

type Ctx = CanvasRenderingContext2D
const stripes = (c: Ctx, x: number, y: number, colours: string[], vertical: boolean): void => {
  colours.forEach((col, i) => {
    c.fillStyle = col
    if (vertical) c.fillRect(x + (i * W) / colours.length, y, W / colours.length + 1, H)
    else c.fillRect(x, y + (i * H) / colours.length, W, H / colours.length + 1)
  })
}
const star = (c: Ctx, cx: number, cy: number, r: number, col: string): void => {
  c.fillStyle = col
  c.beginPath()
  for (let k = 0; k < 10; k++) {
    const a = -Math.PI / 2 + (k * Math.PI) / 5
    const rr = k % 2 === 0 ? r : r * 0.42
    c.lineTo(cx + Math.cos(a) * rr, cy + Math.sin(a) * rr)
  }
  c.closePath()
  c.fill()
}

function draw(c: Ctx, kind: string, x: number, y: number): void {
  c.save()
  c.beginPath(); c.rect(x, y, W, H); c.clip()
  switch (kind) {
    case 'us': {
      for (let i = 0; i < 13; i++) { c.fillStyle = i % 2 ? '#ffffff' : '#b22234'; c.fillRect(x, y + (i * H) / 13, W, H / 13 + 1) }
      c.fillStyle = '#3c3b6e'; c.fillRect(x, y, W * 0.4, (H * 7) / 13)
      c.fillStyle = '#ffffff'
      for (let r = 0; r < 9; r++) for (let k = 0; k < (r % 2 ? 5 : 6); k++) {
        c.beginPath(); c.arc(x + 8 + k * 15.5 + (r % 2 ? 7.7 : 0), y + 6 + r * 8.6, 2.2, 0, Math.PI * 2); c.fill()
      }
      break
    }
    case 'california': {
      c.fillStyle = '#ffffff'; c.fillRect(x, y, W, H)
      c.fillStyle = '#b22234'; c.fillRect(x, y + H * 0.84, W, H * 0.16)
      star(c, x + 30, y + 26, 16, '#b22234')
      // the grizzly, walking left on a green plot
      c.fillStyle = '#6b8e23'; c.fillRect(x + 58, y + 98, 124, 8)
      c.fillStyle = '#5b3a1e'
      c.beginPath(); c.ellipse(x + 125, y + 72, 52, 24, 0, 0, Math.PI * 2); c.fill()
      c.beginPath(); c.ellipse(x + 70, y + 62, 16, 13, -0.3, 0, Math.PI * 2); c.fill()
      for (const lx of [88, 108, 145, 165]) c.fillRect(x + lx, y + 84, 9, 16)
      c.fillStyle = '#5b3a1e'; c.font = '700 13px Georgia, serif'; c.textAlign = 'center'
      c.fillText('CALIFORNIA REPUBLIC', x + W / 2, y + 122)
      break
    }
    case 'sanfrancisco': {
      c.fillStyle = '#ffffff'; c.fillRect(x, y, W, H)
      c.strokeStyle = '#c9a227'; c.lineWidth = 8; c.strokeRect(x + 4, y + 4, W - 8, H - 8)
      // the phoenix rising from flames: gold wings up, a red-gold body, flames under it
      c.fillStyle = '#c9a227'
      c.beginPath(); c.moveTo(x + 120, y + 70); c.lineTo(x + 70, y + 22); c.lineTo(x + 92, y + 70); c.fill()
      c.beginPath(); c.moveTo(x + 120, y + 70); c.lineTo(x + 170, y + 22); c.lineTo(x + 148, y + 70); c.fill()
      c.fillStyle = '#b5482a'; c.beginPath(); c.ellipse(x + 120, y + 72, 14, 20, 0, 0, Math.PI * 2); c.fill()
      c.fillStyle = '#e07a1f'
      for (const fx of [100, 112, 124, 136]) { c.beginPath(); c.moveTo(fx + x, y + 108); c.lineTo(fx + x + 6, y + 88); c.lineTo(fx + x + 12, y + 108); c.fill() }
      c.fillStyle = '#c9a227'; c.fillRect(x + 50, y + 114, 140, 14)
      c.fillStyle = '#5a3d0e'; c.font = '700 9px Georgia, serif'; c.textAlign = 'center'; c.fillText('ORO EN PAZ · FIERRO EN GUERRA', x + 120, y + 124)
      break
    }
    case 'pride': stripes(c, x, y, ['#e40303', '#ff8c00', '#ffed00', '#008026', '#004dff', '#750787'], false); break
    case 'taiwan': {
      c.fillStyle = '#fe0000'; c.fillRect(x, y, W, H)
      c.fillStyle = '#000095'; c.fillRect(x, y, W / 2, H / 2)
      star(c, x + W / 4, y + H / 4, 22, '#ffffff'); c.fillStyle = '#000095'; c.beginPath(); c.arc(x + W / 4, y + H / 4, 12, 0, Math.PI * 2); c.fill()
      c.fillStyle = '#ffffff'; c.beginPath(); c.arc(x + W / 4, y + H / 4, 9, 0, Math.PI * 2); c.fill()
      break
    }
    case 'china': {
      c.fillStyle = '#de2910'; c.fillRect(x, y, W, H)
      star(c, x + 40, y + 38, 22, '#ffde00')
      for (const [sx, sy] of [[80, 15], [94, 30], [94, 52], [80, 66]]) star(c, x + sx, y + sy, 7, '#ffde00')
      break
    }
    case 'france': stripes(c, x, y, ['#0055a4', '#ffffff', '#ef4135'], true); break
    case 'germany': stripes(c, x, y, ['#000000', '#dd0000', '#ffce00'], false); break
    case 'italy': stripes(c, x, y, ['#009246', '#ffffff', '#ce2b37'], true); break
    case 'ireland': stripes(c, x, y, ['#169b62', '#ffffff', '#ff883e'], true); break
    case 'ukraine': stripes(c, x, y, ['#0057b7', '#ffd700'], false); break
    case 'japan': c.fillStyle = '#ffffff'; c.fillRect(x, y, W, H); c.fillStyle = '#bc002d'; c.beginPath(); c.arc(x + W / 2, y + H / 2, H * 0.3, 0, Math.PI * 2); c.fill(); break
    case 'korea': {
      c.fillStyle = '#ffffff'; c.fillRect(x, y, W, H)
      c.fillStyle = '#cd2e3a'; c.beginPath(); c.arc(x + W / 2, y + H / 2, 34, Math.PI, 0); c.fill()
      c.fillStyle = '#0047a0'; c.beginPath(); c.arc(x + W / 2, y + H / 2, 34, 0, Math.PI); c.fill()
      c.fillStyle = '#000000'
      for (const [tx, ty] of [[40, 30], [200, 30], [40, 120], [200, 120]]) for (let k = 0; k < 3; k++) c.fillRect(x + tx - 14, y + ty - 10 + k * 8, 28, 5)
      break
    }
    case 'uk': {
      c.fillStyle = '#012169'; c.fillRect(x, y, W, H)
      c.strokeStyle = '#ffffff'; c.lineWidth = 26
      c.beginPath(); c.moveTo(x, y); c.lineTo(x + W, y + H); c.moveTo(x + W, y); c.lineTo(x, y + H); c.stroke()
      c.strokeStyle = '#c8102e'; c.lineWidth = 9; c.stroke()
      c.fillStyle = '#ffffff'; c.fillRect(x, y + H / 2 - 22, W, 44); c.fillRect(x + W / 2 - 22, y, 44, H)
      c.fillStyle = '#c8102e'; c.fillRect(x, y + H / 2 - 13, W, 26); c.fillRect(x + W / 2 - 13, y, 26, H)
      break
    }
    case 'un': {
      c.fillStyle = '#5b92e5'; c.fillRect(x, y, W, H)
      c.strokeStyle = '#ffffff'; c.lineWidth = 3
      for (const r of [12, 24, 36]) { c.beginPath(); c.arc(x + W / 2, y + H / 2 - 6, r, 0, Math.PI * 2); c.stroke() }
      c.beginPath(); c.moveTo(x + W / 2 - 36, y + H / 2 - 6); c.lineTo(x + W / 2 + 36, y + H / 2 - 6); c.stroke()
      break
    }
    case 'india': {
      stripes(c, x, y, ['#ff9933', '#ffffff', '#138808'], false)
      c.strokeStyle = '#000080'; c.lineWidth = 3; c.beginPath(); c.arc(x + W / 2, y + H / 2, 18, 0, Math.PI * 2); c.stroke()
      break
    }
    case 'uae': stripes(c, x, y, ['#00732f', '#ffffff', '#000000'], false); c.fillStyle = '#ff0000'; c.fillRect(x, y, W * 0.25, H); break
    case 'philippines': {
      stripes(c, x, y, ['#0038a8', '#ce1126'], false)
      c.fillStyle = '#ffffff'; c.beginPath(); c.moveTo(x, y); c.lineTo(x + H * 0.87, y + H / 2); c.lineTo(x, y + H); c.fill()
      c.fillStyle = '#fcd116'; c.beginPath(); c.arc(x + 40, y + H / 2, 14, 0, Math.PI * 2); c.fill()
      break
    }
    case 'mexico': stripes(c, x, y, ['#006847', '#ffffff', '#ce1126'], true); c.fillStyle = '#8b5a2b'; c.beginPath(); c.arc(x + W / 2, y + H / 2, 16, 0, Math.PI * 2); c.fill(); break
    case 'canada': {
      stripes(c, x, y, ['#d52b1e', '#ffffff', '#ffffff', '#d52b1e'], true)
      star(c, x + W / 2, y + H / 2, 34, '#d52b1e')
      break
    }
    case 'pier39': {
      // PIER 39's own (Commons "Flags of Pier 39 (TK)"): blue over white over blue, the name in black serif capitals
      stripes(c, x, y, ['#2f63b8', '#ffffff', '#ffffff', '#2f63b8'], false)
      c.fillStyle = '#ffffff'; c.fillRect(x, y + H * 0.27, W, H * 0.46)
      c.fillStyle = '#17181a'; c.font = `bold ${Math.round(H * 0.3)}px Georgia, 'Times New Roman', serif`
      c.textAlign = 'center'; c.textBaseline = 'middle'
      c.fillText('PIER 39', x + W / 2, y + H / 2 + 2)
      break
    }
    case 'streamer_orange': c.fillStyle = '#f26a2e'; c.fillRect(x, y, W, H); break
    case 'streamer_yellow': c.fillStyle = '#f5c518'; c.fillRect(x, y, W, H); break
    case 'streamer_green': c.fillStyle = '#2bb24c'; c.fillRect(x, y, W, H); break
    case 'streamer_red': c.fillStyle = '#e0242c'; c.fillRect(x, y, W, H); break
    case 'streamer_sky': c.fillStyle = '#7fc4f0'; c.fillRect(x, y, W, H); break
    default: {
      // a banner — a team's, a hotel's, a shop's: bold colours and a band, by its number
      const n = kind === 'banner' ? 0 : Number(kind.slice(-1)) || 0
      const pal = [['#fdb927', '#1d428a'], ['#fd5a1e', '#27251f'], ['#aa0000', '#b3995d'], ['#006d75', '#ffffff']][n % 4]
      c.fillStyle = pal[0]; c.fillRect(x, y, W, H)
      c.fillStyle = pal[1]; c.fillRect(x, y + H * 0.38, W, H * 0.24); c.fillRect(x + W * 0.12, y, W * 0.1, H)
    }
  }
  c.restore()
}

// ---------------------------------------------------------------------------------------------------------------------
// WORLD FLAGS — the national flags of the UNESCO member states, by ISO 3166-1 alpha-2 code. Each is a compact spec: ops
// joined by '|', each op `name arg arg …`. Everything is in fractions of the 240×150 design cell (x of W, y and radii of
// H), drawn by drawWorld below, then scaled into the small world-flag cells of the atlas.
//   H/V c[*weight] …          stripes (horizontal / vertical), weights default 1     bg c            fill
//   rect c x y w h            poly c x y x y …            line c x0 y0 x1 y1 th (th of H)
//   cross c th cx cy          full-width bars (Nordic: cx<.5)       plus c cx cy len th   short cross
//   salt c th                 corner-to-corner saltire              disc c cx cy r   ring c cx cy r th
//   star c cx cy r [n rot° inner]   starline c cx cy r th   ringstars c n cx cy R r [rot°]
//   cres c cx cy r [open°]    crescent opening toward `open°` (0 right, -90 up)    rays c cx cy r1 r2 n [width]
//   arc c cx cy r th a0° a1°  hexa c cx cy r th (Star of David)    jack x y w h (the Union Flag in a box)
//   emb kind c cx cy r        the fallback for coats of arms: shield disc eagle tree temple hat trident dragon …
//   @name                     a legacy KINDS design
// 'w' and 'k' are white and black; any other colour is a #hex literal.
// ---------------------------------------------------------------------------------------------------------------------
const seq = (n: number, f: (i: number) => string): string => Array.from({ length: n }, (_, i) => f(i)).join('|')
/** a serrated hoist (Bahrain, Qatar): the white teeth along x = base, tips at `tip` */
const teeth = (col: string, base: number, tip: number, n: number): string => {
  const pts = ['0 0', `${base} 0`]
  for (let i = 0; i < n; i++) pts.push(`${tip} ${(i + 0.5) / n}`, `${base} ${(i + 1) / n}`)
  pts.push('0 1')
  return `poly ${col} ${pts.join(' ')}`
}
const alt = (n: number, a: string, b: string): string => 'H ' + Array.from({ length: n }, (_, i) => (i % 2 ? b : a)).join(' ')
const ARC = (c: string, n: number, cx: number, cy: number, R: number, r: number, a0: number, a1: number): string =>
  seq(n, (i) => { const a = ((a0 + ((a1 - a0) * i) / (n - 1)) * Math.PI) / 180; return `star ${c} ${(cx + (Math.cos(a) * R * 150) / 240).toFixed(3)} ${(cy + Math.sin(a) * R).toFixed(3)} ${r} 5` })
const DESIGNS: Record<string, string> = {
  ad: 'V #10069f #fedf00*1.2 #d50032|emb shield #c8102e .5 .5 .17',
  ae: '@uae',
  af: 'V k #be0000 #007a36|disc w .5 .5 .17|ring #be0000 .5 .5 .12 .02',
  ag: 'H k*3 #0072c6 w*2|poly #ce1126 0 0 0 1 .5 1|poly #ce1126 1 0 1 1 .5 1|disc #fcd116 .5 .4 .11|rays #fcd116 .5 .4 .13 .2 12 .5',
  al: 'bg #e41e20|emb eagle k .5 .5 .3',
  am: 'H #d90012 #0033a0 #f2a800',
  ao: 'H #cc092f k|ring #ffcb00 .5 .5 .22 .04|star #ffcb00 .5 .5 .13',
  ar: 'H #74acdf w #74acdf|disc #f6b40e .5 .5 .1|rays #f6b40e .5 .5 .11 .2 16 .35',
  at: 'H #ed2939 w #ed2939',
  au: 'bg #00247d|jack 0 0 .5 .5|star w .25 .75 .12 7|star w .75 .85 .07 7|star w .62 .5 .06 7|star w .88 .4 .06 7|star w .75 .15 .06 7|star w .82 .58 .03 5',
  az: 'H #00b5e2 #ef3340 #509e2f|cres w .45 .5 .17 0|star w .53 .5 .07 8',
  ba: 'bg #002395|poly #fecb00 .27 0 .77 0 .77 1|' + seq(8, (i) => `star w ${(0.2 + i * 0.075).toFixed(3)} ${(0.04 + i * 0.13).toFixed(3)} .06 5`),
  bb: 'V #00267f #ffc726 #00267f|emb trident k .5 .5 .35',
  bd: 'bg #006a4e|disc #f42a41 .45 .5 .3',
  be: 'V k #fae042 #ed2939',
  bf: 'H #ef2b2d #009e49|star #fcd116 .5 .5 .2',
  bg: 'H w #00966e #d62612',
  bh: 'bg #ce1126|' + teeth('w', 0.28, 0.2, 5),
  bi: 'bg #1eb53a|poly #ce1126 0 0 1 0 .5 .5|poly #ce1126 0 1 1 1 .5 .5|salt w .1|disc w .5 .5 .22|star #ce1126 .5 .42 .06|star #ce1126 .44 .56 .06|star #ce1126 .56 .56 .06',
  bj: 'bg #fcd116|rect #e8112d .4 .5 .6 .5|rect #008751 0 0 .4 1',
  bn: 'bg #f7e017|poly w 0 .12 0 .34 1 .88 1 .66|poly k 0 .34 0 .48 1 1 1 .88|emb shield #cf1126 .5 .5 .2',
  bo: 'H #d52b1e #f9e300 #007934|disc #8c6d3f .5 .5 .1',
  br: 'bg #009739|poly #fedd00 .5 .08 .93 .5 .5 .92 .07 .5|disc #012169 .5 .5 .27|arc w .5 .8 .36 .05 -145 -35',
  bs: 'H #00778b #ffc72c #00778b|poly k 0 0 .43 .5 0 1',
  bt: 'bg #ffd520|poly #ff4e12 1 0 1 1 0 1|emb dragon w .5 .5 .3',
  bw: 'bg #75aadb|rect w 0 .36 1 .28|rect k 0 .41 1 .18',
  by: 'H #cf101a*2 #00a651|rect w 0 0 .12 1|rect #cf101a .02 .08 .08 .84',
  bz: 'bg #003f87|rect #ce1126 0 0 1 .1|rect #ce1126 0 .9 1 .1|disc w .5 .5 .36|ring #388e3c .5 .5 .31 .05',
  ca: 'V #d52b1e w*2 #d52b1e|star #d52b1e .5 .5 .3 11 0 .62',
  cd: 'bg #007fff|line #f7d618 -.1 1.1 1.1 -.1 .3|line #ce1021 -.1 1.1 1.1 -.1 .2|star #f7d618 .15 .22 .13',
  cf: 'H #003082 w #289728 #ffce00|rect #d21034 .44 0 .12 1|star #ffce00 .1 .1 .08',
  cg: 'bg #fbde4a|poly #009543 0 0 .6 0 0 1|poly #dc241f .4 1 1 1 1 0',
  ch: 'bg #d52b1e|rect w .305 .405 .39 .19|rect w .442 .185 .117 .63',
  ci: 'V #f77f00 w #009e60',
  ck: 'bg #00247d|jack 0 0 .5 .5|ringstars w 15 .75 .5 .2 .05',
  cl: 'H w #d52b1e|rect #0039a6 0 0 .31 .5|star w .155 .25 .11',
  cm: 'V #007a5e #ce1126 #fcd116|star #fcd116 .5 .5 .17',
  cn: '@china',
  co: 'H #fcd116*2 #003893 #ce1126',
  cr: 'H #002b7f w #ce1126*2 w #002b7f',
  cu: 'H #002a8f w #002a8f w #002a8f|poly #cb1515 0 0 .43 .5 0 1|star w .14 .5 .1',
  cv: 'bg #003893|rect w 0 .54 1 .24|rect #cf2027 0 .6 1 .12|ringstars #f7d116 10 .36 .6 .32 .045',
  cy: 'bg w|emb map #d57800 .5 .45 .26|line #4e9a3a .38 .82 .5 .88 .02|line #4e9a3a .62 .82 .5 .88 .02',
  cz: 'H w #d7141a|poly #11457e 0 0 .5 .5 0 1',
  de: '@germany',
  dj: 'H #6ab2e7 #12ad2b|poly w 0 0 .43 .5 0 1|star #d7141a .14 .5 .09',
  dk: 'bg #c8102e|cross w .14 .3 .5',
  dm: 'bg #006b3f|cross #fcd116 .2 .5 .5|cross k .13 .5 .5|cross w .06 .5 .5|disc #d41c30 .5 .5 .2|ringstars #006b3f 10 .5 .5 .26 .04',
  do: 'bg w|rect #002d62 0 0 .42 .4|rect #ce1126 .58 0 .42 .4|rect #ce1126 0 .6 .42 .4|rect #002d62 .58 .6 .42 .4|disc #4a7c3a .5 .5 .08',
  dz: 'V #006233 w|cres #d21034 .5 .5 .3 0|star #d21034 .57 .5 .13',
  ec: 'H #ffdd00*2 #034ea2 #ed1c24|disc #a07a20 .5 .5 .13',
  ee: 'H #0072ce k w',
  eg: 'H #ce1126 w k|emb eagle #c09300 .5 .5 .13',
  er: 'bg #12ad2b|poly #4189dd 0 1 1 1 1 .5|poly #ea0437 0 0 1 .5 0 1|ring #ffc726 .17 .5 .17 .04',
  es: 'H #aa151b #f1bf00*2 #aa151b|emb shield #b9885a .3 .5 .12',
  et: 'H #078930 #fcdd09 #da121a|disc #0f47af .5 .5 .26|star #fcdd09 .5 .5 .18',
  fi: 'bg w|cross #003580 .22 .36 .5',
  fj: 'bg #68bfe5|jack 0 0 .5 .5|poly w .64 .25 .88 .25 .88 .6 .76 .72 .64 .6|rect #cf142b .64 .25 .24 .1|rect #cf142b .74 .25 .04 .45',
  fm: 'bg #75b2dd|star w .5 .2 .09|star w .5 .8 .09|star w .36 .5 .09|star w .64 .5 .09',
  fr: '@france',
  ga: 'H #009e60 #fcd116 #3a75c4',
  gb: '@uk',
  gd: 'bg #007a5e|poly #fcd116 0 0 1 0 .5 .5|poly #fcd116 0 1 1 1 .5 .5|rect #ce1126 0 0 1 .12|rect #ce1126 0 .88 1 .12|rect #ce1126 0 0 .06 1|rect #ce1126 .94 0 .06 1|disc #ce1126 .5 .5 .15|star #fcd116 .5 .5 .1|' +
    seq(3, (i) => `star #fcd116 ${0.25 + i * 0.25} .06 .05|star #fcd116 ${0.25 + i * 0.25} .94 .05`),
  ge: 'bg w|cross #ff0000 .17 .5 .5|plus #ff0000 .25 .25 .09 .04|plus #ff0000 .75 .25 .09 .04|plus #ff0000 .25 .75 .09 .04|plus #ff0000 .75 .75 .09 .04',
  gh: 'H #ce1126 #fcd116 #006b3f|star k .5 .5 .17',
  gm: 'H #ce1126*6 w #0c1c8c*4 w #3a7728*6',
  gn: 'V #ce1126 #fcd116 #009460',
  gq: 'H #3e9a00 w #e32118|poly #0073ce 0 0 .3 .5 0 1|disc #888888 .5 .5 .06',
  gr: alt(9, '#0d5eaf', 'w') + '|rect #0d5eaf 0 0 .37 .5556|rect w .15 0 .07 .5556|rect w 0 .23 .37 .1',
  gt: 'V #4997d0 w #4997d0|disc #5d8a4a .5 .5 .1',
  gw: 'bg #fcd116|rect #009e49 0 .5 1 .5|rect #ce1126 0 0 .33 1|star k .165 .5 .15',
  gy: 'bg #009e49|poly w 0 0 1 .5 0 1|poly #fcd116 0 .05 .93 .5 0 .95|poly k 0 0 .4 .5 0 1|poly #ce1126 0 .07 .35 .5 0 .93',
  hn: 'H #0073cf w #0073cf|star #0073cf .5 .5 .06|star #0073cf .4 .4 .06|star #0073cf .6 .4 .06|star #0073cf .4 .6 .06|star #0073cf .6 .6 .06',
  hr: 'H #ff0000 w #171796|emb shield #ff0000 .5 .5 .2|rect #171796 .45 .27 .1 .06',
  ht: 'H #00209f #d21034|rect w .35 .3 .3 .4|disc #2a8a3a .5 .5 .08',
  hu: 'H #ce2939 w #477050',
  id: 'H #ff0000 w',
  ie: '@ireland',
  il: 'bg w|rect #0038b8 0 .08 1 .14|rect #0038b8 0 .78 1 .14|hexa #0038b8 .5 .5 .2 .03',
  in: '@india',
  iq: 'H #ce1126 w k|rect #007a3d .3 .43 .4 .14',
  ir: 'H #239f40 w #da0000|ring #da0000 .5 .5 .1 .03|rect #da0000 0 .32 1 .02|rect #239f40 0 .31 1 .02',
  is: 'bg #02529c|cross w .2 .32 .5|cross #dc1e35 .1 .32 .5',
  it: '@italy',
  jm: 'bg k|poly #009b3a 0 0 .5 .5 0 1|poly #009b3a 1 0 .5 .5 1 1|salt #fed100 .16',
  jo: 'H k w #007a3d|poly #ce1126 0 0 .5 .5 0 1|star w .17 .5 .07 7',
  jp: '@japan',
  ke: 'H k*6 w #bb0000*8 w #006600*6|emb shield #bb0000 .5 .5 .2',
  kg: 'bg #e8112d|disc #ffef00 .5 .5 .3|disc #e8112d .5 .5 .2|rays #ffef00 .5 .5 .3 .38 40 .5',
  kh: 'H #032ea1 #e00025*2 #032ea1|emb temple w .5 .5 .24',
  ki: 'bg #ce1126|disc #fcd116 .5 .5 .22|rays #fcd116 .5 .5 .24 .33 16 .4|rect #003f87 0 .5 1 .5|rect w 0 .58 1 .06|rect w 0 .72 1 .06|rect w 0 .86 1 .06|emb bird #fcd116 .5 .2 .15',
  km: 'H #ffc61e w #ce1126 #3a75c4|poly #3d8e33 0 0 .45 .5 0 1|cres w .12 .5 .14 0|star w .2 .36 .03|star w .2 .46 .03|star w .2 .56 .03|star w .2 .66 .03',
  kn: 'bg #ce1126|poly #009e49 0 0 1 0 0 1|line #fcd116 -.1 1.1 1.1 -.1 .36|line k -.1 1.1 1.1 -.1 .26|star w .38 .65 .07|star w .62 .35 .07',
  kp: 'H #024fa2*2 w*.3 #ed1c27*5.5 w*.3 #024fa2*2|disc w .35 .5 .21|star #ed1c27 .35 .5 .17',
  kr: '@korea',
  kw: 'H #007a3d w #ce1126|poly k 0 0 .25 .33 .25 .67 0 1',
  kz: 'bg #00afca|disc #fec50c .5 .4 .14|rays #fec50c .5 .4 .17 .3 32 .35|emb eagle #fec50c .5 .75 .18|rect #fec50c .04 0 .04 1',
  la: 'H #ce1126 #002868*2 #ce1126|disc w .5 .5 .2',
  lb: 'H #ed1c24 w*2 #ed1c24|emb tree #00a651 .5 .5 .22',
  lc: 'bg #66ccff|poly w .5 .12 .75 .83 .25 .83|poly k .5 .2 .7 .78 .3 .78|poly #fcd116 .5 .5 .7 .78 .3 .78',
  li: 'H #002b7f #ce1126|emb crown #ffd83e .2 .25 .12',
  lk: 'bg #ffbe29|rect #8d153a .27 .06 .68 .88|rect #00534e .06 .08 .09 .84|rect #eb7400 .16 .08 .09 .84|emb lion #ffbe29 .62 .5 .2',
  lr: alt(11, '#bf0a30', 'w') + '|rect #002868 0 0 .34 .5455|star w .17 .27 .1',
  ls: 'H #00209f w*2 #009543|emb hat k .5 .5 .2',
  lt: 'H #fdb913 #006a44 #c1272d',
  lu: 'H #ed2939 w #00a1de',
  lv: 'H #9e3039*2 w #9e3039*2',
  ly: 'H #e70013 k*2 #239e46|cres w .5 .5 .17 0|star w .57 .5 .06',
  ma: 'bg #c1272d|starline #006233 .5 .5 .22 .03',
  mc: 'H #ce1126 w',
  md: 'V #0046ae #ffd200 #cc092f|emb shield #a56c3c .5 .5 .17',
  me: 'bg #d3ae3b|rect #c40308 .03 .05 .94 .9|emb eagle #d3ae3b .5 .5 .3',
  mg: 'bg #fc3d32|rect #007e3a .33 .5 .67 .5|rect w 0 0 .33 1',
  mh: 'bg #003893|poly #dd7500 0 1 1 .1 1 .4|poly w 0 1 1 .4 1 .7|star w .2 .25 .17 12 0 .6',
  mk: 'bg #d82126|rays #ffe600 .5 .5 .1 1.3 8 .35|disc #ffe600 .5 .5 .13|ring #d82126 .5 .5 .13 .03',
  ml: 'V #14b53a #fcd116 #ce1126',
  mm: 'H #fecb00 #34b233 #ea2839|star w .5 .53 .3',
  mn: 'V #c4272f #015197 #c4272f|emb soyombo #f9cf02 .17 .5 .22',
  mr: 'bg #00a95c|rect #d01c1f 0 0 1 .12|rect #d01c1f 0 .88 1 .12|cres #ffc400 .5 .45 .28 -90|star #ffc400 .5 .42 .06',
  mt: 'V w #cf142b|rect #9aa0a8 .04 .05 .14 .22',
  mu: 'H #ea2839 #1a206d #ffd500 #00a551',
  mv: 'bg #d21034|rect #007e3a .2 .2 .6 .6|cres w .5 .5 .2 0',
  mw: 'H k #ce1126 #339e35|disc #ce1126 .5 .33 .15|rays #ce1126 .5 .33 .17 .26 12 .4',
  mx: 'V #006847 w #ce1126|disc #b08a4a .5 .5 .12|ring #006847 .5 .5 .16 .02',
  my: alt(14, '#cc0001', 'w') + '|rect #010066 0 0 .5 .5|cres #ffcc00 .2 .25 .16 0|star #ffcc00 .28 .25 .12 14 0 .5',
  mz: 'H #007168*3 w*.4 k*1.6 w*.4 #fce100*3|poly #ce1126 0 0 .43 .5 0 1|star #fce100 .12 .5 .1',
  na: 'bg #009543|poly #003580 0 0 1 0 0 1|line w -.1 1.1 1.1 -.1 .36|line #d21034 -.1 1.1 1.1 -.1 .26|disc #ffce00 .17 .2 .08|rays #ffce00 .17 .2 .09 .16 12 .4',
  ne: 'H #e05206 w #0db02b|disc #e05206 .5 .5 .12',
  ng: 'V #008751 w #008751',
  ni: 'H #0067c6 w #0067c6|disc #c9b037 .5 .5 .08',
  nl: 'H #ae1c28 w #21468b',
  no: 'bg #ba0c2f|cross w .22 .36 .5|cross #00205b .11 .36 .5',
  np: 'bg #003893|rect #dc143c .03 .05 .94 .9|cres w .5 .3 .14 -90|disc w .5 .72 .1|rays w .5 .72 .11 .17 12 .5',
  nr: 'bg #002b7f|rect #ffc61e 0 .47 1 .06|star w .25 .72 .16 12 0 .6',
  nu: 'bg #fedd00|jack 0 0 .5 .5|disc #012169 .25 .25 .13|star #fedd00 .25 .25 .1',
  nz: 'bg #00247d|jack 0 0 .5 .5|star #cc142b .75 .85 .07|star #cc142b .62 .5 .06|star #cc142b .88 .4 .06|star #cc142b .75 .15 .06',
  om: 'bg w|rect #db161b 0 .33 1 .34|rect #008000 0 .67 1 .33|rect #db161b 0 0 .27 1|disc w .13 .15 .06',
  pa: 'bg w|rect #d21034 .5 0 .5 .5|rect #005293 0 .5 .5 .5|star #005293 .25 .25 .12|star #d21034 .75 .75 .12',
  pe: 'V #d91023 w #d91023|disc #6b8e23 .5 .55 .06',
  pg: 'bg #ce1126|poly k 0 0 0 1 1 1|emb bird #fcd116 .75 .3 .15|star w .2 .55 .05|star w .12 .7 .05|star w .28 .72 .06|star w .2 .86 .05|star w .36 .88 .03',
  ph: '@philippines',
  pk: 'bg #01411c|rect w 0 0 .25 1|cres w .62 .5 .26 -20|star w .72 .36 .08',
  pl: 'H w #dc143c',
  ps: 'H k w #009736|poly #ed2e38 0 0 .4 .5 0 1',
  pt: 'V #006600*2 #ff0000*3|disc #ffd800 .4 .5 .2|emb shield #ff0000 .4 .5 .14|emb shield w .4 .5 .08',
  pw: 'bg #4aadd6|disc #ffde00 .42 .5 .3',
  py: 'H #d52b1e w #0038a8|ring #3d7a3a .5 .5 .11 .03',
  qa: 'bg #8d1b3d|' + teeth('w', 0.3, 0.2, 9),
  ro: 'V #002b7f #fcd116 #ce1126',
  rs: 'H #c6363c #0c4076 w|emb shield #c6363c .3 .5 .15',
  ru: 'H w #0039a6 #d52b1e',
  rw: 'H #00a1de*2 #fad201 #20603d|disc #e5be01 .83 .25 .1|rays #e5be01 .83 .25 .12 .18 24 .4',
  sa: 'bg #006c35|rect w .25 .32 .5 .05|rect w .3 .4 .35 .05|rect w .24 .62 .52 .035|rect w .36 .58 .035 .11',
  sb: 'bg #215b33|poly #0051ba 0 0 1 0 0 1|line #fcd116 -.1 1.1 1.1 -.1 .06|star w .1 .1 .05|star w .24 .1 .05|star w .17 .2 .05|star w .1 .3 .05|star w .24 .3 .05',
  sc: 'bg #007a3d|poly #003f87 0 1 0 0 .33 0|poly #fcd856 0 1 .33 0 .67 0|poly #d62828 0 1 .67 0 1 0|poly w 0 1 1 0 1 .5',
  sd: 'H #d21034 w k|poly #007229 0 0 .35 .5 0 1',
  se: 'bg #006aa7|cross #fecc00 .14 .31 .5',
  sg: 'H #ef3340 w|cres w .17 .22 .15 0|ringstars w 5 .3 .22 .1 .035',
  si: 'H w #005da4 #ed1c24|emb shield #005da4 .2 .3 .13',
  sk: 'H w #0b4ea2 #ee1c25|emb shield #ee1c25 .3 .5 .2|plus w .3 .48 .1 .035',
  sl: 'H #1eb53a w #0072c6',
  sm: 'H w #5eb6e4|emb shield #d4a017 .5 .5 .15',
  sn: 'V #00853f #fdef42 #e31b23|star #00853f .5 .5 .17',
  so: 'bg #4189dd|star w .5 .5 .24',
  sr: 'H #377e3f*2 w #b40a2d*4 w #377e3f*2|star #ecc81d .5 .5 .2',
  ss: 'H k*3 w*.5 #da121a*3 w*.5 #078930*3|poly #0f47af 0 0 .4 .5 0 1|star #fcdd09 .13 .5 .1',
  st: 'H #12ad2b #ffce00*2 #12ad2b|poly #d21034 0 0 .4 .5 0 1|star k .5 .5 .1|star k .72 .5 .1',
  sv: 'H #0f47af w #0f47af|disc #5aa05a .5 .5 .1',
  sy: 'H #ce1126 w k|star #007a3d .3 .5 .09|star #007a3d .7 .5 .09',
  sz: 'H #3e5eb9*3 #ffd900*.5 #b10c0c*7 #ffd900*.5 #3e5eb9*3|emb shield k .5 .5 .17',
  td: 'V #002664 #fecb00 #c60c30',
  tg: 'H #006a4e #ffce00 #006a4e #ffce00 #006a4e|rect #d21034 0 0 .4 .6|star w .2 .3 .1',
  th: 'H #a51931 w #2d2a4a*2 w #a51931',
  tj: 'H #cc0000*2 w*3 #006600*2|disc #f8c300 .5 .5 .08',
  tl: 'bg #dc241f|poly #ffc726 0 0 .55 .5 0 1|poly k 0 0 .33 .5 0 1|star w .12 .5 .08',
  tm: 'bg #00843d|rect #d22630 .1 0 .14 1|cres w .38 .2 .12 0|star w .5 .12 .03|star w .5 .2 .03|star w .5 .28 .03',
  tn: 'bg #e70013|disc w .5 .5 .3|cres #e70013 .48 .5 .22 0|star #e70013 .54 .5 .09',
  to: 'bg #c10000|rect w 0 0 .38 .55|rect #c10000 .16 .05 .06 .45|rect #c10000 .04 .22 .3 .1',
  tr: 'bg #e30a17|cres w .39 .5 .27 0|star w .56 .5 .1',
  tt: 'bg #ce1126|line w 0 0 1 1 .45|line k 0 0 1 1 .3',
  tv: 'bg #009fca|jack 0 0 .5 .5|star #ffd100 .72 .2 .05|star #ffd100 .88 .35 .05|star #ffd100 .65 .5 .05|star #ffd100 .8 .6 .05|star #ffd100 .92 .78 .05|star #ffd100 .6 .78 .05|star #ffd100 .72 .92 .05|star #ffd100 .3 .65 .05|star #ffd100 .4 .85 .05',
  tz: 'bg #00a3dd|poly #1eb53a 0 0 1 0 0 1|line #fcd116 -.1 1.1 1.1 -.1 .36|line k -.1 1.1 1.1 -.1 .26',
  ua: '@ukraine',
  ug: 'H k #fcdc04 #d90000 k #fcdc04 #d90000|disc w .5 .5 .27|disc #666666 .5 .5 .12',
  us: '@us',
  uy: alt(9, 'w', '#0038a8') + '|rect w 0 0 .38 .5556|disc #fcd116 .19 .278 .12|rays #fcd116 .19 .278 .12 .17 16 .4',
  uz: 'H #0099b5*8 #ce1126*.5 w*7 #ce1126*.5 #1eb53a*8|cres w .12 .13 .1 0|' + seq(6, (i) => `star w ${(0.24 + (i % 3) * 0.045).toFixed(3)} ${(0.07 + Math.floor(i / 3) * 0.09).toFixed(3)} .025`),
  vc: 'V #0072c6 #fcd116*2 #009e60|poly #009e60 .5 .22 .56 .35 .5 .48 .44 .35|poly #009e60 .4 .5 .46 .62 .4 .75 .34 .62|poly #009e60 .6 .5 .66 .62 .6 .75 .54 .62',
  ve: 'H #ffcc00 #00247d #cf142b|' + ARC('w', 8, 0.5, 0.58, 0.3, 0.04, 195, 345),
  vn: 'bg #da251d|star #ffff00 .5 .5 .3',
  vu: 'H #d21034 #009543|line #fcd116 0 0 .4 .5 .4|line #fcd116 0 1 .4 .5 .4|line #fcd116 .4 .5 1 .5 .4|line k 0 0 .4 .5 .26|line k 0 1 .4 .5 .26|line k .4 .5 1 .5 .26|poly k 0 .18 0 .82 .3 .5|ring #fcd116 .12 .5 .09 .03',
  ws: 'bg #ce1126|rect #002b7f 0 0 .5 .5|star w .25 .08 .05|star w .15 .22 .05|star w .35 .22 .05|star w .25 .4 .05|star w .4 .32 .03',
  ye: 'H #ce1126 w k',
  za: 'H #e03c31 #001489|line w 0 0 .4 .5 .36|line w 0 1 .4 .5 .36|line w .4 .5 1 .5 .36|line #007749 0 0 .4 .5 .24|line #007749 0 1 .4 .5 .24|line #007749 .4 .5 1 .5 .24|poly #ffb612 0 .12 0 .88 .33 .5|poly k 0 .2 0 .8 .27 .5',
  zm: 'bg #198a00|rect #de2010 .67 .5 .11 .5|rect k .78 .5 .11 .5|rect #ef7d00 .89 .5 .11 .5|emb eagle #ef7d00 .8 .25 .15',
  zw: 'H #006400 #ffd200 #d40000 k #d40000 #ffd200 #006400|poly k 0 0 .5 .5 0 1|poly w 0 .06 .43 .5 0 .94|star #d40000 .12 .5 .12'
}
/** the UNESCO member states' flags, by lowercase ISO 3166-1 alpha-2 code, alphabetical (a pole's `flag` is one of these, or `world:<code>`) */
export const WORLD_FLAGS: string[] = Object.keys(DESIGNS).sort()
const WORLD_INDEX = new Map(WORLD_FLAGS.map((k, i) => [k, i]))

const shieldPath = (c: Ctx, cx: number, cy: number, r: number): void => {
  c.beginPath()
  c.moveTo(cx - r * 0.8, cy - r); c.lineTo(cx + r * 0.8, cy - r); c.lineTo(cx + r * 0.8, cy + r * 0.2)
  c.quadraticCurveTo(cx + r * 0.7, cy + r * 0.8, cx, cy + r); c.quadraticCurveTo(cx - r * 0.7, cy + r * 0.8, cx - r * 0.8, cy + r * 0.2)
  c.closePath()
}
function emblem(c: Ctx, kind: string, col: string, cx: number, cy: number, r: number): void {
  c.fillStyle = col; c.strokeStyle = col
  const P = (pts: number[][]): void => { c.beginPath(); pts.forEach(([a, b], i) => (i ? c.lineTo(cx + a * r, cy + b * r) : c.moveTo(cx + a * r, cy + b * r))); c.closePath(); c.fill() }
  switch (kind) {
    case 'shield': shieldPath(c, cx, cy, r); c.fill(); c.lineWidth = Math.max(1, r * 0.1); c.strokeStyle = 'rgba(0,0,0,0.55)'; c.stroke(); break
    case 'eagle': P([[0, -0.9], [0.2, -0.4], [1, -0.8], [0.8, -0.1], [1, 0.1], [0.5, 0.2], [0.3, 0.9], [-0.3, 0.9], [-0.5, 0.2], [-1, 0.1], [-0.8, -0.1], [-1, -0.8], [-0.2, -0.4]]); break
    case 'tree': P([[0, -1], [0.45, -0.35], [0.2, -0.35], [0.65, 0.2], [0.1, 0.2], [0.1, 0.9], [-0.1, 0.9], [-0.1, 0.2], [-0.65, 0.2], [-0.2, -0.35], [-0.45, -0.35]]); break
    case 'temple':
      c.fillRect(cx - r, cy + r * 0.45, r * 2, r * 0.5)
      for (const k of [-0.55, 0, 0.55]) { const h = k === 0 ? 1.2 : 0.85; P([[k - 0.28, 0.5], [k - 0.2, 0.5 - h * 0.4], [k, 0.5 - h], [k + 0.2, 0.5 - h * 0.4], [k + 0.28, 0.5]]) }
      break
    case 'hat': P([[0, -1], [0.75, 0.6], [-0.75, 0.6]]); c.beginPath(); c.arc(cx, cy - r, r * 0.12, 0, 7); c.fill(); break
    case 'trident':
      c.lineWidth = r * 0.12; c.lineCap = 'butt'
      c.beginPath(); c.moveTo(cx, cy - r * 0.8); c.lineTo(cx, cy + r); c.moveTo(cx - r * 0.5, cy - r * 0.8); c.lineTo(cx - r * 0.5, cy - r * 0.1); c.lineTo(cx + r * 0.5, cy - r * 0.1); c.lineTo(cx + r * 0.5, cy - r * 0.8); c.stroke()
      break
    case 'dragon': {
      c.lineWidth = r * 0.28; c.lineCap = 'round'; c.beginPath()
      for (let t = 0; t <= 1.001; t += 0.05) { const px = cx + (t * 2 - 1) * r * 1.4, py = cy + Math.sin(t * Math.PI * 3) * r * 0.45; t ? c.lineTo(px, py) : c.moveTo(px, py) }
      c.stroke(); break
    }
    case 'soyombo': c.fillRect(cx - r * 0.75, cy - r, r * 0.25, r * 2); c.fillRect(cx + r * 0.5, cy - r, r * 0.25, r * 2); c.beginPath(); c.arc(cx, cy - r * 0.1, r * 0.3, 0, 7); c.fill(); P([[0, -1], [0.25, -0.5], [-0.25, -0.5]]); c.beginPath(); c.arc(cx, cy + r * 0.45, r * 0.3, 0, 7); c.fill(); break
    case 'lion': c.beginPath(); c.ellipse(cx, cy + r * 0.2, r * 0.8, r * 0.45, 0, 0, 7); c.fill(); c.beginPath(); c.arc(cx - r * 0.55, cy - r * 0.35, r * 0.35, 0, 7); c.fill(); break
    case 'map': c.beginPath(); c.ellipse(cx, cy, r * 1.1, r * 0.55, 0, 0, 7); c.fill(); break
    case 'crown': P([[-1, 0.8], [-1, -0.6], [-0.5, 0], [0, -0.9], [0.5, 0], [1, -0.6], [1, 0.8]]); break
    case 'bird': P([[-1, -0.4], [-0.3, -0.2], [0, -0.9], [0.3, -0.2], [1, -0.4], [0.4, 0.2], [0.2, 0.9], [-0.2, 0.9], [-0.4, 0.2]]); break
    default: c.beginPath(); c.arc(cx, cy, r, 0, 7); c.fill()
  }
}
const ctr = (col: string): string => (col === 'w' ? '#ffffff' : col === 'k' ? '#000000' : col)

/** one national flag, drawn into the 240×150 design cell at (x, y) */
function drawWorld(c: Ctx, code: string, x: number, y: number): void {
  const spec = DESIGNS[code]
  if (spec === undefined) return
  if (spec[0] === '@') { draw(c, spec.slice(1), x, y); return }
  c.save()
  c.beginPath(); c.rect(x, y, W, H); c.clip()
  const X = (f: number): number => x + f * W, Y = (f: number): number => y + f * H, R = (f: number): number => f * H
  for (const op of spec.split('|')) {
    const t = op.trim().split(/\s+/), o = t[0], a = t.slice(1)
    const n = (i: number, d = 0): number => (a[i] === undefined ? d : parseFloat(a[i]))
    const col = ctr(a[0] ?? 'w')
    c.fillStyle = col; c.strokeStyle = col
    switch (o) {
      case 'H': case 'V': {
        const items = a.map((s) => { const [cc, wt] = s.split('*'); return { cc: ctr(cc), wt: wt ? parseFloat(wt) : 1 } })
        const tot = items.reduce((s, i) => s + i.wt, 0)
        let acc = 0
        for (const it of items) {
          c.fillStyle = it.cc
          if (o === 'V') c.fillRect(X(acc / tot), y, (W * it.wt) / tot + 0.8, H)
          else c.fillRect(x, Y(acc / tot), W, (H * it.wt) / tot + 0.8)
          acc += it.wt
        }
        break
      }
      case 'bg': c.fillRect(x, y, W, H); break
      case 'rect': c.fillRect(X(n(1)), Y(n(2)), n(3) * W, n(4) * H); break
      case 'poly': c.beginPath(); for (let i = 1; i + 1 < a.length; i += 2) (i === 1 ? c.moveTo : c.lineTo).call(c, X(n(i)), Y(n(i + 1))); c.closePath(); c.fill(); break
      case 'line': c.lineWidth = R(n(5)); c.lineCap = 'butt'; c.beginPath(); c.moveTo(X(n(1)), Y(n(2))); c.lineTo(X(n(3)), Y(n(4))); c.stroke(); break
      case 'cross': c.fillRect(X(n(2)) - R(n(1)) / 2, y, R(n(1)), H); c.fillRect(x, Y(n(3)) - R(n(1)) / 2, W, R(n(1))); break
      case 'plus': c.fillRect(X(n(1)) - R(n(3)), Y(n(2)) - R(n(4)) / 2, R(n(3)) * 2, R(n(4))); c.fillRect(X(n(1)) - R(n(4)) / 2, Y(n(2)) - R(n(3)), R(n(4)), R(n(3)) * 2); break
      case 'salt': c.lineWidth = R(n(1)); c.beginPath(); c.moveTo(x, y); c.lineTo(x + W, y + H); c.moveTo(x + W, y); c.lineTo(x, y + H); c.stroke(); break
      case 'disc': c.beginPath(); c.arc(X(n(1)), Y(n(2)), R(n(3)), 0, Math.PI * 2); c.fill(); break
      case 'ring': c.lineWidth = R(n(4)); c.beginPath(); c.arc(X(n(1)), Y(n(2)), R(n(3)), 0, Math.PI * 2); c.stroke(); break
      case 'arc': c.lineWidth = R(n(4)); c.beginPath(); c.arc(X(n(1)), Y(n(2)), R(n(3)), (n(5) * Math.PI) / 180, (n(6) * Math.PI) / 180); c.stroke(); break
      case 'star': case 'starline': {
        const pts = o === 'star' ? n(4, 5) : 5, rot = o === 'star' ? n(5, 0) : 0
        const inner = o === 'star' ? n(6, pts === 5 ? 0.382 : pts <= 8 ? 0.5 : 0.7) : 0.382
        c.beginPath()
        for (let k = 0; k < pts * 2; k++) {
          const ang = -Math.PI / 2 + (rot * Math.PI) / 180 + (k * Math.PI) / pts, rr = R(n(3)) * (k % 2 ? inner : 1)
          c.lineTo(X(n(1)) + Math.cos(ang) * rr, Y(n(2)) + Math.sin(ang) * rr)
        }
        c.closePath()
        if (o === 'star') c.fill(); else { c.lineWidth = R(n(4, 0.03)); c.lineJoin = 'miter'; c.stroke() }
        break
      }
      case 'ringstars': {
        const k = n(1), rot = n(6, -90)
        for (let i = 0; i < k; i++) {
          const ang = ((rot + (360 * i) / k) * Math.PI) / 180
          const sx = X(n(2)) + Math.cos(ang) * R(n(4)), sy = Y(n(3)) + Math.sin(ang) * R(n(4)), r = R(n(5))
          c.beginPath()
          for (let j = 0; j < 10; j++) { const b = -Math.PI / 2 + (j * Math.PI) / 5, rr = j % 2 ? r * 0.4 : r; c.lineTo(sx + Math.cos(b) * rr, sy + Math.sin(b) * rr) }
          c.closePath(); c.fill()
        }
        break
      }
      case 'cres': {
        const d = (n(4, 0) * Math.PI) / 180, cx = X(n(1)), cy = Y(n(2)), r = R(n(3))
        c.save(); c.beginPath(); c.arc(cx, cy, r, 0, Math.PI * 2); c.clip()
        c.beginPath(); c.rect(x - 10, y - 10, W + 20, H + 20)
        const ix = cx + Math.cos(d) * r * 0.3, iy = cy + Math.sin(d) * r * 0.3
        c.moveTo(ix + r * 0.8, iy); c.arc(ix, iy, r * 0.8, 0, Math.PI * 2)
        c.fill('evenodd'); c.restore()
        break
      }
      case 'rays': {
        const k = n(5), w = n(6, 0.5) * (Math.PI / k)
        for (let i = 0; i < k; i++) {
          const ang = (2 * Math.PI * i) / k - Math.PI / 2
          c.beginPath()
          c.moveTo(X(n(1)) + Math.cos(ang - w) * R(n(3)), Y(n(2)) + Math.sin(ang - w) * R(n(3)))
          c.lineTo(X(n(1)) + Math.cos(ang) * R(n(4)), Y(n(2)) + Math.sin(ang) * R(n(4)))
          c.lineTo(X(n(1)) + Math.cos(ang + w) * R(n(3)), Y(n(2)) + Math.sin(ang + w) * R(n(3)))
          c.closePath(); c.fill()
        }
        break
      }
      case 'hexa': {
        c.lineWidth = R(n(4)); c.lineJoin = 'miter'
        for (const s of [-1, 1]) {
          c.beginPath()
          for (let k = 0; k < 3; k++) { const ang = Math.PI / 2 * s + (k * 2 * Math.PI) / 3; c.lineTo(X(n(1)) + Math.cos(ang) * R(n(3)), Y(n(2)) + Math.sin(ang) * R(n(3))) }
          c.closePath(); c.stroke()
        }
        break
      }
      case 'jack': {
        c.save(); c.translate(X(n(0)), Y(n(1))); c.scale(n(2), n(3)); draw(c, 'uk', 0, 0); c.restore()
        break
      }
      case 'emb': emblem(c, a[0], ctr(a[1]), X(n(2)), Y(n(3)), R(n(4))); break
      default: break
    }
  }
  c.restore()
}

const WROWS = Math.ceil(WORLD_FLAGS.length / WCOLS)
const ATLAS_H = ROWS * H + WROWS * WCH
/** the atlas's pixel size at scale 1, and a world flag's cell in it (for tools) */
export const FLAG_ATLAS_SIZE = { w: ATLAS_W, h: ATLAS_H, cw: WCW, ch: WCH, cols: WCOLS, top: ROWS * H }

/** draw every design into `ctx` (scaled by `sc`): the legacy cells, then the national flags */
export function drawFlagAtlas(ctx: Ctx, sc: number): void {
  ctx.save(); ctx.scale(sc, sc)
  KINDS.forEach((k, i) => draw(ctx, k, (i % COLS) * W, Math.floor(i / COLS) * H))
  WORLD_FLAGS.forEach((code, i) => {
    ctx.save(); ctx.translate((i % WCOLS) * WCW, ROWS * H + Math.floor(i / WCOLS) * WCH); ctx.scale(WCW / W, WCH / H)
    drawWorld(ctx, code, 0, 0)
    ctx.restore()
  })
  ctx.restore()
}

let atlas: StandardMaterial | null = null
function flagMaterial(scene: Scene): StandardMaterial {
  if (atlas) return atlas
  // (at FLAG_LEAN_SCALE on the memory-lean tiers — those that drop CPU copies, render/keep-geometry.ts: 5.5 → 1.4 MB; the cells
  //  are drawn in full-size units and scaled, and the UVs are fractions, so nothing else changes — docs/MAP-MEMORY.md)
  const sc = keepGeometry() ? 1 : FLAG_LEAN_SCALE
  const tex = new DynamicTexture('flags', { width: Math.round(ATLAS_W * sc), height: Math.round(ATLAS_H * sc) }, scene, true)
  const ctx = tex.getContext() as unknown as Ctx
  drawFlagAtlas(ctx, sc)
  tex.update(true)
  const mat = new StandardMaterial('flags', scene)
  mat.diffuseTexture = tex
  mat.emissiveColor = new Color3(0.6, 0.6, 0.6)
  mat.disableLighting = true
  // (both faces: a flag reads from behind, mirrored, as a real one does)
  mat.backFaceCulling = false
  atlas = mat
  return mat
}
/** a pole's `flag`: a legacy design name (KINDS), or a national flag by ISO code — 'fr' or 'world:fr' */
const cellOf = (kind: string): [number, number, number, number] => {
  const forced = kind.startsWith('world:')
  const li = forced ? -1 : KINDS.indexOf(kind)
  const wi = li >= 0 ? undefined : WORLD_INDEX.get(forced ? kind.slice(6) : kind)
  let px: number, py: number, pw: number, ph: number
  if (wi !== undefined) {
    // (inset half a texel so the mip chain doesn't bleed the neighbour's colour in)
    const e = 0.5
    px = (wi % WCOLS) * WCW + e; py = ROWS * H + Math.floor(wi / WCOLS) * WCH + e; pw = WCW - 2 * e; ph = WCH - 2 * e
  } else {
    const i = li >= 0 ? li : 0
    px = (i % COLS) * W; py = Math.floor(i / COLS) * H; pw = W; ph = H
  }
  return [px / ATLAS_W, 1 - (py + ph) / ATLAS_H, (px + pw) / ATLAS_W, 1 - py / ATLAS_H]
}

/**
 * The flags of a city as a tile layer: each tile's poles and cloth, built when its tile is. `toLocal` is the city's
 * projection; the poles stand on the terrain, or on the roof height tools/flags.ts found under them.
 */
export function flagsLayer(scene: Scene, poles: FlagPole[], toLocal: (lat: number, lon: number) => { x: number; z: number }, terrain: Terrain): TileLayer {
  const placed = poles.map((p, i) => ({ ...p, ...toLocal(p.lat, p.lon), i }))
  return {
    name: 'flags',
    range: 3,
    build(_near, rect) {
      const here = placed.filter((p) => p.x >= rect.x0 && p.x < rect.x1 && p.z >= rect.z0 && p.z < rect.z1)
      if (here.length === 0) return []
      const posts = new MeshBuilder()
      const cloth = new MeshBuilder()
      for (const p of here) {
        const y0 = terrain.heightAt(p.x, p.z) + (p.roof ?? 0)
        const top = y0 + p.pole
        const poleC: [number, number, number] = p.black ? [0.12, 0.12, 0.13] : [0.86, 0.86, 0.84]
        prism(posts, p.x, p.z, y0, top, p.black ? 0.09 : 0.07, 6, poleC)
        prism(posts, p.x, p.z, top, top + 0.22, 0.13, 6, p.black ? [0.15, 0.15, 0.16] : [0.82, 0.68, 0.3])
        // the flag, flying east on the west wind, give or take
        const a = (((p.i * 37) % 41) - 20) * (Math.PI / 180)
        const dx = Math.cos(a), dz = Math.sin(a)
        const L = Math.max(1.4, Math.min(3.2, p.pole * 0.2))
        const Hf = L * 0.62
        const N = 8
        const phase = p.i * 1.7
        const flags = [p.flag, ...(p.more ?? [])]
        // (each flag hangs under the last, a streamer's width apart when there are streamers between them)
        const gap = p.streamers?.length ? 1.3 : 0.35
        const flagTop = (k: number): number => top - (p.streamers?.length ? 1.1 : 0) - k * (Hf + gap)
        flags.forEach((kind, f) => {
          const [u0, v0, u1, v1] = cellOf(kind)
          const ft = flagTop(f)
          const ph = phase + f * 2.1
          const at = (s: number, y: number): [number, number, number] => {
            const w = Math.sin(s * Math.PI * 1.6 + ph) * 0.14 * L * s
            return [p.x + dx * L * s - dz * w, y, p.z + dz * L * s + dx * w]
          }
          for (let k = 0; k < N; k++) {
            const s0 = k / N, s1 = (k + 1) / N
            cloth.quad([at(s0, ft - Hf), at(s1, ft - Hf), at(s1, ft), at(s0, ft)], [-dz, 0, dx],
              [[u0 + (u1 - u0) * s0, v0], [u0 + (u1 - u0) * s1, v0], [u0 + (u1 - u0) * s1, v1], [u0 + (u1 - u0) * s0, v1]], [1, 1, 1], 0)
          }
        })
        /*
         * The streamers: long tapering ribbons, one over the top flag and one between each pair, rippling more than the
         * flags do and drooping toward their tails, each a little off the flags' line (Commons "Pier 39 01 Flags").
         */
        ;(p.streamers ?? []).forEach((colour, k) => {
          const [u0, v0, u1, v1] = cellOf(`streamer_${colour}`)
          const yA = k === 0 ? top - 0.1 : flagTop(k) + gap * 0.75
          const SL = L * 1.6, sw = 0.32
          const turn = (k % 2 ? 0.35 : -0.3)
          const ex = Math.cos(a + turn), ez = Math.sin(a + turn)
          const ph = phase + k * 1.3
          const M = 12
          const at = (s: number, off: number): [number, number, number] => {
            const w = Math.sin(s * Math.PI * 2.6 + ph) * 0.35 * s
            return [p.x + ex * SL * s - ez * w, yA - s * s * 0.9 + off, p.z + ez * SL * s + ex * w]
          }
          for (let m = 0; m < M; m++) {
            const s0 = m / M, s1 = (m + 1) / M
            const w0 = sw * (1 - s0 * 0.85), w1 = sw * (1 - s1 * 0.85)
            cloth.quad([at(s0, -w0), at(s1, -w1), at(s1, 0), at(s0, 0)], [-ez, 0, ex],
              [[u0 + 0.1 * (u1 - u0), v0 + 0.1 * (v1 - v0)], [u0 + 0.9 * (u1 - u0), v0 + 0.1 * (v1 - v0)], [u0 + 0.9 * (u1 - u0), v0 + 0.9 * (v1 - v0)], [u0 + 0.1 * (u1 - u0), v0 + 0.9 * (v1 - v0)]], [1, 1, 1], 0)
          }
        })
      }
      const out: Mesh[] = []
      const pm = new Mesh(`flagpoles:${rect.x0},${rect.z0}`, scene)
      posts.toVertexData().applyToMesh(pm)
      pm.material = cartoonMaterial(scene, 'cartoonStatic', false)
      pm.renderingGroupId = 3
      pm.isPickable = false
      out.push(pm)
      const cm = new Mesh(`flags:${rect.x0},${rect.z0}`, scene)
      cloth.toVertexData().applyToMesh(cm)
      cm.material = flagMaterial(scene)
      cm.renderingGroupId = 3
      cm.isPickable = false
      out.push(cm)
      return out
    },
  }
}

/** The city's flagpoles (public/flags/<city>.json), or none. */
export async function flagPoles(base: string, city: string): Promise<FlagPole[]> {
  // OSM's (tools/flags.ts writes it), and the poles placed by hand that OSM does not map (`<city>-placed.json`, edited
  // directly: Pier 39's flags, 2026-10-16)
  const one = async (name: string): Promise<FlagPole[]> => {
    try {
      const r = await fetch(new URL(`flags/${name}.json`, base).href)
      const text = await r.text()
      return r.ok && text.trimStart().startsWith('[') ? JSON.parse(text) as FlagPole[] : []
    } catch { return [] }
  }
  const [osm, placed] = await Promise.all([one(city), one(`${city}-placed`)])
  return [...osm, ...placed]
}
