/**
 * Rules from OSM tags to a kind of street furniture, as a city's data states them: the first that fits wins.
 * A condition is "key" (the tag is there), "key=value" or "key~regular expression"; a list of them is met by any one.
 */
import type { PackedFurniture } from '../../../src/city/package.ts'

export type KindRule = { kind: PackedFurniture['kind']; all: (string | string[])[]; none?: string[] }

const met = (c: string, t: Record<string, string>): boolean => {
  const m = /^([^=~]+)(?:([=~])(.*))?$/.exec(c)
  if (!m) throw new Error(`no condition: ${c}`)
  const v = t[m[1]]
  return v !== undefined && (m[2] === '=' ? v === m[3] : m[2] === '~' ? new RegExp(m[3]).test(v) : true)
}
export const fits = (r: KindRule, t: Record<string, string>): boolean =>
  r.all.every((c) => (typeof c === 'string' ? met(c, t) : c.some((x) => met(x, t)))) && !(r.none ?? []).some((c) => met(c, t))
