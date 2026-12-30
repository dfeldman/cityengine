/**
 * How the passes of a step are put in order and checked. The step `city` is made of passes, and so are the steps cut out of it
 * (ground-measured, plants, walls, furniture, name-plates, sports-grounds): each has a folder here with its passes and their table,
 * passes.ts. The order is the parameter `passes` of the step, which a recipe changes with `pass-changes`, a list of changes under each name:
 *
 *     {"after": "bridges", "add": ["my-pass"]}   puts passes in after another
 *     {"drop": ["trees"]}                        leaves passes out
 *     {"replace": "fringe", "with": ["other"]}   puts others in its place
 *
 * The lists are applied in the order of their names, so a city writes "1-city" and a small map of it adds "2-map": recipes merge by
 * name, and the small map keeps all its city has. A child that writes "1-city" itself puts its own list in place of the city's.
 *
 * No pass asks which city it is in. What only some cities need is a pass of its own that a recipe adds, a parameter (step.json), or
 * data (runtime/data/cities/<city>/fixes). What such a pass fills is there from the start, empty (`startState`), and counts as taken.
 * In the comments "the river city" and "the bay city" are the two in which the rules were learnt.
 *
 * A new pass is a file in the folder of its step with one function `pass`, and an entry in the table there. `tests/split.ts` compares `takes` and `leaves`
 * with the code. The order is checked before anything runs: a pass must find all it takes. That a list has
 * already been changed in the way a pass expects cannot be seen from the code: such a pass names the others in its entry (`after`), and
 * each of them that is in the order has to stand before it.
 */
import { type Pass, type State, startState } from './city/state.ts'

export type Field = keyof State
export type Passes = Record<string, { load: () => Promise<{ pass: Pass }>; takes: Field[]; leaves: Field[]; after?: string[] }>
export type Change = { after: string; add: string[] } | { drop: string[] } | { replace: string; with: string[] }
/** the passes of a step: what they make, what its files give them to start with, and what must be there in the end */
export type Kit = { what: string; passes: Passes; given: Field[]; result: Field[] }

const list = (v: unknown): v is string[] => Array.isArray(v) && v.every((x) => typeof x === 'string')

/** the order with a recipe's changes: the lists by their names, each change after the other; one that does not fit is an error */
export function changed(order: string[], lists: Record<string, Change[]>): string[] {
  const changes = Object.keys(lists).sort().flatMap((k) => lists[k])
  const out = [...order]
  const at = (name: string, c: Change): number => {
    const i = out.indexOf(name)
    if (i < 0) throw new Error(`pass-changes: ${JSON.stringify(c)}: there is no pass ${name} in the list`)
    return i
  }
  for (const c of changes) {
    const keys = Object.keys(c ?? {}).sort().join()
    if (keys === 'add,after' && 'after' in c && list(c.add)) out.splice(at(c.after, c) + 1, 0, ...c.add)
    else if (keys === 'replace,with' && 'replace' in c && list(c.with)) out.splice(at(c.replace, c), 1, ...c.with)
    else if (keys === 'drop' && 'drop' in c && list(c.drop)) for (const name of c.drop) out.splice(at(name, c), 1)
    else throw new Error(`pass-changes: ${JSON.stringify(c)} is none of after/add, drop, replace/with`)
  }
  return out
}

/** stops for an order that cannot work: an unknown pass, one named twice, one that takes what no pass before it left */
export function checkOrder(kit: Kit, order: string[]): void {
  const PASSES = kit.passes
  const left = new Map<Field, string>(Object.keys(startState()).map((f) => [f as Field, 'the start'])), wrong: string[] = []
  for (const f of kit.given) left.set(f, 'the step before')
  const later = (f: Field, i: number): string => {
    const by = order.slice(i).find((n) => PASSES[n]?.leaves.includes(f)) ?? Object.keys(PASSES).find((n) => PASSES[n].leaves.includes(f))
    return by ? ` (${by} leaves it)` : ''
  }
  const find = (who: string, takes: Field[], i: number): void => {
    for (const f of takes) if (!left.has(f)) wrong.push(`${who} takes ${f}, which no pass before it leaves${later(f, i)}`)
  }
  order.forEach((name, i) => {
    if (!Object.hasOwn(PASSES, name)) { wrong.push(`there is no pass ${name}`); return }
    if (order.indexOf(name) < i) { wrong.push(`${name} is named twice`); return }
    find(name, PASSES[name].takes, i)
    for (const f of PASSES[name].after ?? []) {
      if (!Object.hasOwn(PASSES, f)) wrong.push(`${name} is to come after ${f}, and there is no such pass`)
      else if (order.indexOf(f) > i) wrong.push(`${name} has to come after ${f}`)
    }
    for (const f of PASSES[name].leaves) {
      if (left.has(f)) wrong.push(`${name} leaves ${f}, which ${left.get(f)} has left already`)
      left.set(f, name)
    }
  })
  find(kit.what, kit.result, order.length)
  if (wrong.length) throw new Error(`the passes of ${kit.what} do not fit together:\n  ${wrong.join('\n  ')}`)
}
