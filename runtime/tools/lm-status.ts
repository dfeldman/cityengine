/**
 * Landmark port tracker: which procedural builders exist (render/landmarks/procedural.ts PROCEDURAL), where each is defined, how
 * many manifest entries use it, which imported helper symbols it needs, and which of those already have a C++ port.
 *
 *   npx vite-node runtime/tools/lm-status.ts            (~30 s; writes runtime/landmarks-status.csv and docs/archive/runtime/LANDMARKS-STATUS.md)
 *
 * Read-only on src/. "Ported builder" = its key is dispatched in runtime/godot/src/landmarks_port.cpp. "Ported symbol" = a C++
 * definition of that name (inline/static/constexpr/struct) somewhere under runtime/geo. A builder is READY when every helper
 * symbol it imports (from any file other than its own) is ported: those are the cheap ones for a mass-port agent.
 */
import { readFileSync, writeFileSync, readdirSync, statSync, existsSync } from 'node:fs'
import { join, dirname, resolve, relative } from 'node:path'
import ts from 'typescript'

// TS_REPO=<checkout> looks at another checkout's game; KEYS_OUT=<file> writes only `key file function lines` (tab separated) of every builder
// and ends: that is what landmarks-left.py asks for (run with --config runtime/golden/vite-node.config.mjs)
const ROOT = resolve(process.env.TS_REPO ?? resolve(dirname(new URL(import.meta.url).pathname), '../..'))
const { PROCEDURAL } = await import(join(ROOT, 'src/render/landmarks/procedural.ts'))
const LM = join(ROOT, 'src/render/landmarks')
const walk = (d: string, ext: string, out: string[] = []): string[] => {
  for (const f of readdirSync(d)) {
    const p = join(d, f)
    if (statSync(p).isDirectory()) walk(p, ext, out)
    else if (p.endsWith(ext)) out.push(p)
  }
  return out
}

// ---- static parse of every landmark TS file ----
interface FileInfo {
  lines: number
  imports: Map<string, { from: string; orig: string; typeOnly: boolean }> // local name -> source
  defs: Set<string> // top-level functions / consts defined here
  props: Map<string, string> // object-literal key -> identifier it points to (registries)
}
const files = new Map<string, FileInfo>()
const resolveImport = (from: string, spec: string): string | null => {
  if (!spec.startsWith('.')) return null
  let p = resolve(dirname(from), spec)
  if (!p.endsWith('.ts')) p += '.ts'
  return existsSync(p) ? p : null
}
const parse = (file: string): FileInfo => {
  const hit = files.get(file)
  if (hit) return hit
  const text = readFileSync(file, 'utf8')
  const sf = ts.createSourceFile(file, text, ts.ScriptTarget.Latest, false)
  const info: FileInfo = { lines: text.split('\n').length, imports: new Map(), defs: new Set(), props: new Map() }
  files.set(file, info)
  for (const st of sf.statements) {
    if (ts.isImportDeclaration(st) && st.importClause) {
      const src = resolveImport(file, (st.moduleSpecifier as ts.StringLiteral).text)
      if (!src) continue
      const tOnly = !!st.importClause.isTypeOnly
      const nb = st.importClause.namedBindings
      if (nb && ts.isNamedImports(nb))
        for (const el of nb.elements)
          info.imports.set(el.name.text, { from: src, orig: (el.propertyName ?? el.name).text, typeOnly: tOnly || el.isTypeOnly })
    } else if (ts.isExportDeclaration(st) && st.moduleSpecifier && st.exportClause && ts.isNamedExports(st.exportClause)) {
      // export { a, b as c } from './x.ts' — a re-export resolves like an import
      const src = resolveImport(file, (st.moduleSpecifier as ts.StringLiteral).text)
      if (src) for (const el of st.exportClause.elements)
        info.imports.set(el.name.text, { from: src, orig: (el.propertyName ?? el.name).text, typeOnly: !!st.isTypeOnly || el.isTypeOnly })
    } else if (ts.isFunctionDeclaration(st) && st.name) info.defs.add(st.name.text)
    else if (ts.isVariableStatement(st))
      for (const d of st.declarationList.declarations) {
        if (!ts.isIdentifier(d.name)) continue
        info.defs.add(d.name.text)
        const visit = (n: ts.Node) => {
          if (ts.isPropertyAssignment(n) && (ts.isIdentifier(n.name) || ts.isStringLiteral(n.name))) {
            let target: string | null = null
            if (ts.isIdentifier(n.initializer)) target = n.initializer.text
            else {
              // (o, f) => fn(o, f, ...)  — first called identifier
              const find = (m: ts.Node): void => {
                if (target) return
                if (ts.isCallExpression(m) && ts.isIdentifier(m.expression)) target = m.expression.text
                else ts.forEachChild(m, find)
              }
              find(n.initializer)
            }
            if (target) info.props.set(n.name.text, target)
          } else if (ts.isShorthandPropertyAssignment(n)) info.props.set(n.name.text, n.name.text)
          ts.forEachChild(n, visit)
        }
        if (d.initializer) visit(d.initializer)
      }
  }
  return info
}
for (const f of walk(LM, '.ts')) parse(f)

// identifier `name` as seen from `file` -> defining file
const defining = (file: string, name: string, depth = 0): string | null => {
  const fi = parse(file)
  if (fi.defs.has(name)) return file
  const im = fi.imports.get(name)
  if (im && depth < 8) return defining(im.from, im.orig, depth + 1)
  return null
}

// key -> (file, fn): search registry objects for the key, then follow the identifier
const keyOwner = new Map<string, { file: string; fn: string }>()
for (const [file, fi] of files)
  for (const [k, target] of fi.props) {
    if (!(k in PROCEDURAL) || keyOwner.has(k)) continue
    const df = defining(file, target)
    if (df) keyOwner.set(k, { file: df, fn: target })
  }
for (const k of Object.keys(PROCEDURAL)) if (!keyOwner.has(k)) for (const [file, fi] of files) if (fi.defs.has(k)) { keyOwner.set(k, { file, fn: k }); break }
// computed keys (Object.fromEntries, `prefix_${id}`, data tables): the file that spells the key, else its prefix in a template;
// a pure data file hands over to the first landmark file importing it
const texts = new Map([...files.keys()].map(f => [f, readFileSync(f, 'utf8')]))
const fnCount = (f: string) => (texts.get(f)!.match(/\bfunction\b|=>/g) ?? []).length
const viaImporter = (f: string) => {
  if (fnCount(f) > 0) return f
  for (const [g, gi] of files) for (const [, im] of gi.imports) if (im.from === f) return g
  return f
}
for (const k of Object.keys(PROCEDURAL)) {
  if (keyOwner.has(k)) continue
  const word = new RegExp(`['"\`]${k}['"\`]|\\b${k}\\s*:`)
  const m = k.match(/^([A-Za-z]+?)(?:_?[A-Z0-9_].*)?$/)
  const pre = k.replace(/_[A-Za-z]?\d+$/, '')
  let hit = [...texts].find(([, t]) => word.test(t))?.[0]
  if (!hit) hit = [...texts].find(([, t]) => t.includes('`' + pre + '_${') || t.includes('`' + pre + '${'))?.[0]
  if (!hit && m) hit = [...texts].find(([, t]) => t.includes('`' + m[1] + '${') || t.includes('`' + m[1] + '_${'))?.[0]
  if (hit) keyOwner.set(k, { file: viaImporter(hit), fn: '(computed)' })
}

if (process.env.KEYS_OUT) {
  const row = (k: string) => {
    const o = keyOwner.get(k)
    return [k, o ? relative(LM, o.file) : '?', o?.fn ?? '?', o ? parse(o.file).lines : 0].join('\t')
  }
  writeFileSync(process.env.KEYS_OUT, Object.keys(PROCEDURAL).map(row).join('\n') + '\n')
  process.exit(0)
}

// ---- manifest usage ----
const uses = new Map<string, { n: number; city: Set<string> }>()
for (const f of walk(join(ROOT, 'public/landmarks'), '.json')) {
  const city = relative(join(ROOT, 'public/landmarks'), f).startsWith('san-francisco') ? 'sf' : 'paris'
  for (const m of readFileSync(f, 'utf8').matchAll(/"procedural"\s*:\s*"([^"]+)"/g)) {
    const u = uses.get(m[1]) ?? { n: 0, city: new Set() }
    u.n++; u.city.add(city); uses.set(m[1], u)
  }
}

// ---- C++ side ----
// a symbol of module M is ported when a header that cites M (`// M.ts:N` tags) defines it; models/buildings/cartoon-material
// pieces live in several headers, so the module match is by basename
const hpps = walk(join(ROOT, 'runtime/geo'), '.hpp').map(f => {
  const t = readFileSync(f, 'utf8')
  return { t, cites: new Set([...t.matchAll(/([\w.-]+)\.ts\b/g)].map(m => m[1])) }
})
const cppHas = new Map<string, boolean>()
const ported = (id: string) => {
  let v = cppHas.get(id)
  if (v === undefined) {
    const [mod, sym] = id.split('#')
    const base = mod.split('/').pop()!.replace(/\.ts$/, '')
    const re = new RegExp(`(inline|static|constexpr|struct|class)[^;={}]*\\b${sym}\\b\\s*[({<=\\[]`)
    v = hpps.some(h => h.cites.has(base) && re.test(h.t))
    // a re-exported / aliased constant (monuments/common.ts FIXED = models FIXED): a citing header names it and some header defines it
    if (!v) v = hpps.some(h => h.cites.has(base) && new RegExp(`\\b${sym}\\b`).test(h.t)) && hpps.some(h => re.test(h.t))
    cppHas.set(id, v)
  }
  return v
}
const dispatch = readFileSync(join(ROOT, 'runtime/godot/src/landmarks_port.cpp'), 'utf8')
const dispatched = new Set([...dispatch.matchAll(/proc == "([^"]+)"|^\s*\{"([^"]+)", /gm)].map(m => m[1] ?? m[2]))

// ---- per builder: helper symbols needed (runtime imports from other files, transitively through helpers' own imports
//      is NOT counted — porting a helper ports its internals) ----
const rel = (f: string) => relative(LM, f)
interface Row { key: string; city: string; uses: number; file: string; fn: string; lines: number; need: string[]; missing: string[]; status: string }
const rows: Row[] = []
const symUsers = new Map<string, Set<string>>() // "file#sym" -> builder keys
for (const key of Object.keys(PROCEDURAL)) {
  const own = keyOwner.get(key)
  const u = uses.get(key)
  const need: string[] = []
  if (own)
    for (const [, im] of parse(own.file).imports) {
      if (im.typeOnly || im.from === own.file) continue
      const df = defining(im.from, im.orig) ?? im.from
      const id = `${rel(df)}#${im.orig}`
      need.push(id)
      if (!symUsers.has(id)) symUsers.set(id, new Set())
      symUsers.get(id)!.add(key)
    }
  const missing = need.filter(id => !ported(id))
  rows.push({
    key, city: u ? [...u.city].join('+') : '-', uses: u?.n ?? 0, file: own ? rel(own.file) : '?', fn: own?.fn ?? '?',
    lines: own ? parse(own.file).lines : 0, need, missing,
    status: dispatched.has(key) ? 'V' : missing.length === 0 ? 'ready' : 'blocked',
  })
}

// ---- outputs ----
const csv = ['key,city,uses,status,file,fn,file_lines,missing_helpers']
for (const r of rows.sort((a, b) => a.file.localeCompare(b.file) || a.key.localeCompare(b.key)))
  csv.push([r.key, r.city, r.uses, r.status, r.file, r.fn, r.lines, r.missing.join(' ')].join(','))
writeFileSync(join(ROOT, 'runtime/landmarks-status.csv'), csv.join('\n') + '\n')

const count = (s: string) => rows.filter(r => r.status === s).length
const used = rows.filter(r => r.uses > 0)
const symRank = [...symUsers.entries()]
  .map(([id, ks]) => ({ id, n: ks.size, used: [...ks].filter(k => uses.has(k)).length, ok: ported(id) }))
  .sort((a, b) => b.used - a.used || b.n - a.n)
// how many blocked builders would become ready if this one symbol were ported (it is their only missing one)
const unlock = new Map<string, number>()
for (const r of rows) if (r.status === 'blocked' && r.missing.length === 1) unlock.set(r.missing[0], (unlock.get(r.missing[0]) ?? 0) + 1)
const modRank = new Map<string, { builders: Set<string>; missing: Set<string> }>()
for (const s of symRank) {
  const m = s.id.split('#')[0]
  const e = modRank.get(m) ?? { builders: new Set(), missing: new Set() }
  for (const k of symUsers.get(s.id)!) e.builders.add(k)
  if (!s.ok) e.missing.add(s.id.split('#')[1])
  modRank.set(m, e)
}
const md: string[] = []
md.push(`# Landmark port status (generated by runtime/tools/lm-status.ts — do not hand-edit; rerun it)`, '')
md.push(`Builders in PROCEDURAL: ${rows.length} (used by a manifest entry: ${used.length}; manifest entries naming a procedural: ${[...uses.values()].reduce((a, u) => a + u.n, 0)}).`)
md.push(`Status: V (dispatched in Godot) ${count('V')} · ready (every imported helper ported) ${count('ready')} · blocked ${count('blocked')}. Unresolved owner file: ${rows.filter(r => r.file === '?').length}.`, '')
md.push(`Full per-builder table: runtime/landmarks-status.csv (key, city, uses, status, file, fn, file_lines, missing_helpers).`, '')
md.push('## Helper modules, by builders depending on them', '', '| module | builders | missing symbols |', '|---|---:|---|')
for (const [m, e] of [...modRank.entries()].sort((a, b) => b[1].builders.size - a[1].builders.size).slice(0, 40))
  md.push(`| ${m} | ${e.builders.size} | ${[...e.missing].slice(0, 14).join(', ')}${e.missing.size > 14 ? ` … (+${e.missing.size - 14})` : ''} |`)
md.push('', '## Unported helper symbols, by manifest-used builders needing them (port these first)', '', '| symbol | used builders | all builders | sole blocker for |', '|---|---:|---:|---:|')
for (const s of symRank.filter(s => !s.ok).slice(0, 80)) md.push(`| ${s.id} | ${s.used} | ${s.n} | ${unlock.get(s.id) ?? 0} |`)
// greedy helper-module port order: each step ports the module that makes the most manifest-used builders READY
{
  const blocked = rows.filter(r => r.status === 'blocked' && r.uses > 0).map(r => new Set(r.missing.map(id => id.split('#')[0])))
  const done = new Set<string>()
  let ready = count('ready') + count('V')
  md.push('', '## Greedy helper-module port order (each row assumes the rows above are ported)', '',
    '| # | module | file lines | used builders newly ready | cumulative ready+V |', '|---:|---|---:|---:|---:|')
  for (let step = 1; step <= 30; step++) {
    const gain = new Map<string, number>()
    for (const b of blocked) {
      const left = [...b].filter(m => !done.has(m))
      if (left.length === 0) continue
      // credit modules of builders 1 module away fully; 2 away half (so big shared kits surface early)
      for (const m of left) gain.set(m, (gain.get(m) ?? 0) + (left.length === 1 ? 1 : left.length === 2 ? 0.25 : 0))
    }
    const best = [...gain.entries()].sort((a, b) => b[1] - a[1])[0]
    if (!best || best[1] === 0) break
    done.add(best[0])
    const newly = blocked.filter(b => [...b].every(m => done.has(m))).length
    const lines = (() => { try { return readFileSync(join(LM, best[0]), 'utf8').split('\n').length } catch { return 0 } })()
    md.push(`| ${step} | ${best[0]} | ${lines} | ${newly - (ready - count('ready') - count('V'))} | ${count('ready') + count('V') + newly} |`)
    ready = count('ready') + count('V') + newly
  }
}
// per source file: the unit a porting agent claims. Claims live in the hand-edited runtime/landmarks-claims.tsv
// (file<TAB>owner<TAB>date<TAB>state[<TAB>note]); state: wip | done | skip. The claim wins over the computed status.
{
  const claims = new Map<string, string[]>()
  const cp = join(ROOT, 'runtime/landmarks-claims.tsv')
  if (existsSync(cp)) for (const l of readFileSync(cp, 'utf8').split('\n')) {
    if (!l.trim() || l.startsWith('#')) continue
    const c = l.split('\t'); claims.set(c[0], c)
  }
  const byFile = new Map<string, Row[]>()
  for (const r of rows) { const a = byFile.get(r.file) ?? []; a.push(r); byFile.set(r.file, a) }
  const out = ['file,lines,builders,used_entries,status,claim,missing_modules']
  const st = { V: 0, ready: 0, blocked: 0, wip: 0 }
  for (const [f, rs] of [...byFile.entries()].sort()) {
    const mods = new Set(rs.flatMap(r => r.missing.map(id => id.split('#')[0])))
    const status = rs.every(r => r.status === 'V') ? 'V' : mods.size === 0 ? 'ready' : 'blocked'
    const cl = claims.get(f)
    const shown = cl ? cl[3] : status
    if (shown === 'wip') st.wip++; else if (shown in st) st[shown as 'V']++
    out.push([f, rs[0].lines, rs.length, rs.reduce((a, r) => a + r.uses, 0), status, cl ? `${cl[1]}:${cl[3]}` : '', [...mods].join(' ')].join(','))
  }
  writeFileSync(join(ROOT, 'runtime/landmarks-files.csv'), out.join('\n') + '\n')
  md.splice(5, 0, `Source files (the claim unit, runtime/landmarks-files.csv): ${byFile.size} — V ${st.V} · ready ${st.ready} · blocked ${st.blocked} · wip ${st.wip}. Claims: runtime/landmarks-claims.tsv.`, '')
}
writeFileSync(join(ROOT, 'docs/archive/runtime/LANDMARKS-STATUS.md'), md.join('\n') + '\n')
console.log(`builders ${rows.length} used ${used.length} V ${count('V')} ready ${count('ready')} blocked ${count('blocked')} unresolved ${rows.filter(r => r.file === '?').length}`)
