/**
 * Values as text, and back exactly: what one step of a map hands to the next.
 *
 * JSON gives every finite number back as it was, but turns NaN and Infinity into null, -0 into 0, a Map into {} and a typed array into
 * an object, all without a word. Here -0 is written as -0, which JSON.parse reads, and all the others are an error that says where.
 * A key whose value is undefined is left out, as in JSON.
 *
 * A list is written one item a line: JSON as a whole, and read line by line, so it may be longer than the longest string of
 * JavaScript (512 MB), and a difference between two bakes is a line.
 */

/** what JSON would lose of a value, or null; for an object or list only what it is itself */
function lost(v: unknown): string | null {
  if (typeof v === 'number') return Number.isFinite(v) ? null : String(v)
  if (typeof v === 'string' || typeof v === 'boolean' || v === null || Array.isArray(v)) return null
  if (typeof v !== 'object') return typeof v
  return Object.getPrototypeOf(v) === Object.prototype ? null : `a ${v.constructor?.name ?? 'strange object'}`
}

/** Says whether there is a -0; throws where JSON would lose something, and says where. */
function look(v: unknown, name: string): boolean {
  const bad = lost(v)
  if (bad) throw new Error(`${name} is ${bad}`)
  if (typeof v !== 'object' || v === null) return Object.is(v, -0)
  let minus = false
  if (Array.isArray(v)) {
    for (let i = 0; i < v.length; i++) {
      const x: unknown = v[i]
      if (typeof x === 'number' && Number.isFinite(x)) { if (x === 0 && Object.is(x, -0)) minus = true }   // (most of a city)
      else if (look(x, `${name}[${i}]`)) minus = true
    }
  } else for (const k of Object.keys(v)) {
    const x = (v as Record<string, unknown>)[k]
    if (x !== undefined && look(x, `${name}.${k}`)) minus = true
  }
  return minus
}

/** JSON.stringify, slower, but -0 stays -0 */
function withMinus(v: unknown): string {
  if (Array.isArray(v)) return `[${v.map(withMinus).join(',')}]`
  if (v && typeof v === 'object') return `{${Object.entries(v).filter(([, x]) => x !== undefined).map(([k, x]) => `${JSON.stringify(k)}:${withMinus(x)}`).join(',')}}`
  return Object.is(v, -0) ? '-0' : JSON.stringify(v)
}

/** One value as text; `name` is for the error. */
export const exactText = (v: unknown, name: string): string => (look(v, name) ? withMinus(v) : JSON.stringify(v))

/** A list as text in pieces of about a megabyte. */
export function* listText(list: readonly unknown[], name: string): Generator<string> {
  let piece = '['
  for (let i = 0; i < list.length; i++) {
    piece += `${i ? ',' : ''}\n${exactText(list[i], `${name}[${i}]`)}`
    if (piece.length > 1e6) { yield piece; piece = '' }
  }
  yield `${piece}\n]\n`
}

/** A list from the bytes of `listText`. */
export function readList<T>(bytes: Uint8Array): T[] {
  const utf8 = new TextDecoder(), out: T[] = []
  for (let at = bytes.indexOf(10) + 1; at < bytes.length;) {
    const end = bytes.indexOf(10, at)
    if (end < 0) throw new Error('a list that breaks off')
    if (bytes[at] === 93) return out   // ]
    out.push(JSON.parse(utf8.decode(bytes.subarray(at, bytes[end - 1] === 44 ? end - 1 : end))) as T)   // without the comma
    at = end + 1
  }
  throw new Error('a list that breaks off')
}
