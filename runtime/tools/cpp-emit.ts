/** TS literal -> C++ statement emitters shared by runtime/tools/gen-recipe-rows.ts and gen-facade-rows.ts (tower.hpp's TowerFace/Crown). Throw on any field they do not know. */
// ---- C++ literals (shortest round-trip JS numbers parse to the same double)
/** a leaf that equals the fit's height under every probe fit (gen-tower-rows.ts) */
export const FIT_HEIGHT = '__FIT_HEIGHT__'
export const num = (v: unknown): string => {
  if (v === FIT_HEIGHT) return 'fit.height'
  if (typeof v === 'string' && v.startsWith('__FIT_RATIO__')) return num(Number(v.slice(13))) + ' * fit.height'
  if (typeof v !== 'number' || !Number.isFinite(v)) throw new Error('not a number: ' + String(v))
  const s = String(v)
  return /[.e]/.test(s) ? s : s + '.0'
}
export const rgb = (v: unknown): string => {
  if (!Array.isArray(v) || v.length !== 3) throw new Error('not an Rgb: ' + JSON.stringify(v))
  return `Rgb{${v.map(num).join(', ')}}`
}
export const str = (v: unknown): string => { if (typeof v !== 'string') throw new Error('not a string'); return JSON.stringify(v) }
const KINDS = ['punched', 'bands', 'fins', 'curtain', 'xbrace', 'blank', 'bays']
export function face(v: any, pre: string): string[] {
  const L: string[] = []
  for (const [k, x] of Object.entries(v)) {
    if (x === undefined) continue
    if (k === 'kind') { if (!KINDS.includes(x as string)) throw new Error('face kind ' + x); L.push(`${pre}.kind = FaceKind::${x};`) }
    else if (k === 'wall') L.push(`${pre}.wall = ${rgb(x)};`)
    else if (k === 'glass') L.push(`${pre}.glass = ${rgb(x)};`)
    else if (['floor', 'pitch', 'solid', 'depth', 'brace'].includes(k)) L.push(`${pre}.${k} = ${num(x)};`)
    else if (k === 'continuous' || k === 'arched') L.push(`${pre}.${k} = ${x ? 'true' : 'false'};`)
    else if (k === 'material' || k === 'head') L.push(`${pre}.${k} = ${str(x)};`)
    else if (k === 'bay') { const b = x as any; for (const bk of Object.keys(b)) if (bk !== 'depth' && bk !== 'round') throw new Error('bay field ' + bk); L.push(`${pre}.bay = TowerFace::Bay{${b.depth === undefined ? 'std::nullopt' : num(b.depth)}, ${b.round ? 'true' : 'false'}};`) }
    else throw new Error('face field ' + k)
  }
  return L
}
export function crown(v: any, pre: string, depth = 0): string[] {
  const L: string[] = []
  for (const [k, x] of Object.entries(v)) {
    if (x === undefined) continue
    if (k === 'kind' || k === 'material') L.push(`${pre}.${k} = ${str(x)};`)
    else if (k === 'height') L.push(`${pre}.height = ${num(x)};`)
    else if (k === 'colour') L.push(`${pre}.colour = ${rgb(x)};`)
    else if (k === 'pier') L.push(`${pre}.pier = ${x ? 'true' : 'false'};`)
    else if (['inset', 'dormers', 'radius', 'drum', 'steps', 'width', 'pitch', 'n'].includes(k)) L.push(`${pre}.${k} = ${num(x)};`)
    else if (k === 'face') { const f = `f${depth}`; L.push(`{ TowerFace ${f};`, ...face(x, f), `${pre}.face = ${f}; }`) }
    else if (k === 'cap') { const c = `c${depth + 1}`; L.push(`{ Crown ${c};`, ...crown(x, c, depth + 1), `${pre}.cap = std::make_shared<Crown>(${c}); }`) }
    else throw new Error('crown field ' + k)
  }
  return L
}
