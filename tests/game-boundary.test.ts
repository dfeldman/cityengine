// Import boundary for the game-mode plug-in refactor: src/gtb is reachable from the rest of src/ only through
// `import type` and dynamic `import('./gtb/...')`, and src/gtb takes no *values* from game.ts (types are fine).
import { describe, expect, it } from 'vitest'
import { readdirSync, readFileSync, statSync } from 'node:fs'
import { join, relative, resolve, dirname } from 'node:path'

const SRC = resolve(__dirname, '../src')
const GTB = join(SRC, 'gtb')

function walk(dir: string, out: string[] = []): string[] {
  for (const f of readdirSync(dir)) {
    const p = join(dir, f)
    if (statSync(p).isDirectory()) walk(p, out)
    else if (/\.(ts|tsx|mjs|js)$/.test(f)) out.push(p)
  }
  return out
}

/** static import/export-from statements, joined across lines: { line, text, spec } */
function statics(file: string): { line: number; text: string; spec: string }[] {
  const src = readFileSync(file, 'utf8')
  const out: { line: number; text: string; spec: string }[] = []
  const re = /^[ \t]*(?:import|export)\b(?:[^'";]*?\bfrom\s*|\s*)(['"])([^'"]+)\1/gm
  for (let m = re.exec(src); m; m = re.exec(src)) {
    out.push({ line: src.slice(0, m.index).split('\n').length, text: m[0].trim().replace(/\s+/g, ' '), spec: m[2] })
  }
  return out
}

const isType = (text: string): boolean => /^(import|export)\s+type\b/.test(text)
const resolves = (file: string, spec: string): string | null => (spec.startsWith('.') ? resolve(dirname(file), spec) : spec.startsWith('src/') ? resolve(SRC, '..', spec) : null)
const rel = (f: string): string => relative(SRC, f)

describe('game boundary', () => {
  it('nothing outside src/gtb imports a value from src/gtb (dynamic import() and import type are fine)', () => {
    const bad: string[] = []
    for (const f of walk(SRC).filter((f) => !f.startsWith(GTB + '/'))) {
      for (const s of statics(f)) {
        const to = resolves(f, s.spec)
        if (to && (to === GTB || to.startsWith(GTB + '/')) && !isType(s.text)) bad.push(`${rel(f)}:${s.line}: ${s.text}`)
      }
    }
    expect(bad, 'static value imports of src/gtb:\n' + bad.join('\n')).toEqual([])
  })

  it('src/gtb imports no value from game.ts (import type is fine)', () => {
    const bad: string[] = []
    for (const f of walk(GTB)) {
      for (const s of statics(f)) {
        const to = resolves(f, s.spec)
        if (to && /\/game(\.ts)?$/.test(to) && resolve(to, '..') === SRC && !isType(s.text)) bad.push(`${rel(f)}:${s.line}: ${s.text}`)
      }
    }
    expect(bad, 'value imports of game.ts from src/gtb:\n' + bad.join('\n')).toEqual([])
  })
})
