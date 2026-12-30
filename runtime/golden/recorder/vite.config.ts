/**
 * The game's own Vite config plus the call recorder (runtime/golden/recorder/rec-runtime.ts), on its own port so it never
 * disturbs the shared :5200 server. Which modules are wrapped: REC_MODULES, comma-separated paths under src/ (e.g.
 * "render/buildings.ts,city/facade.ts"). Only `export function` declarations (not generators) are wrapped, and only for
 * callers OUTSIDE the module: internal calls keep the original binding, as a unit test of the export would see it.
 *
 *   REC_MODULES=render/roofs.ts npx vite --config runtime/golden/recorder/vite.config.ts --port 5291
 */
import { appendFileSync, existsSync, mkdirSync, readFileSync, writeFileSync } from 'node:fs'
import { resolve } from 'node:path'
import type { Plugin, UserConfig } from 'vite'
import base from '../../../vite.config.ts'

const ROOT = resolve(import.meta.dirname, '../../..')
// (or runtime/golden/recorder/modules.txt, one per line, when the env is unset: launch.json cannot set env)
const LIST = resolve(import.meta.dirname, 'modules.txt')
const ENTRIES = (process.env.REC_MODULES ?? (existsSync(LIST) ? readFileSync(LIST, 'utf8').split('\n').join(',') : '')).split(',').map((m) => m.trim()).filter((m) => m && !m.startsWith('#'))
// `+path`: wrap EVERY top-level function (internal calls recorded too), via a hoisted forwarder so call order and hoisting hold
const MODULES = new Map(ENTRIES.map((m) => [resolve(ROOT, 'src', m.replace(/^\+/, '')), m.startsWith('+')]))

function recorder(): Plugin {
  return {
    name: 'port-call-recorder',
    enforce: 'pre',
    // POST /__rec/save?name=<file>&part=<n>: the page writes its log (JSON lines) to runtime/golden/out/<file> — part 0 truncates
    configureServer(server) {
      server.middlewares.use('/__rec/save', (req, res) => {
        const q = new URL(req.url ?? '', 'http://x').searchParams
        const name = (q.get('name') ?? 'rec.jsonl').replace(/[^\w.-]/g, '_')
        const out = resolve(ROOT, 'runtime/golden/out', name)
        let body = ''
        req.on('data', (c) => { body += c })
        req.on('end', () => {
          mkdirSync(resolve(ROOT, 'runtime/golden/out'), { recursive: true })
          if (q.get('part') === '0') writeFileSync(out, body)
          else appendFileSync(out, body)
          res.end(`ok ${body.length}`)
        })
      })
    },
    transform(code, id) {
      const file = id.split('?')[0]
      if (!MODULES.has(file)) return null
      const all = MODULES.get(file)!
      const mod = file.slice(ROOT.length + 5)
      const names: string[] = []
      const runtime = `import { __recWrap as __rw } from ${JSON.stringify(resolve(import.meta.dirname, 'rec-runtime.ts'))}`
      if (all) {
        // `[export ]function name<G>(` → a hoisted forwarder under the original name, the body renamed name__orig
        const out = code.replace(/^(export )?function (\w+)\s*(<[^>(]*>)?\s*\(/gm, (_m, exp: string | undefined, name: string, gen?: string) => {
          if (!names.includes(name)) names.push(name)
          return `${exp ?? ''}function ${name}(this: any, ...__a: any[]): any { return (__rec_${name} as any).apply(this, __a) }\nfunction ${name}__orig${gen ?? ''}(`
        })
        if (!names.length) return null
        const tail = [runtime, ...names.map((n) => `const __rec_${n} = __rw(${JSON.stringify(mod)}, ${JSON.stringify(n)}, ${n}__orig)`)].join('\n')
        return { code: out + '\n' + tail, map: null }
      }
      // `export function name(` → `function name(`; generators (`export function*`) and async left alone
      const out = code.replace(/^export function (\w+)\s*(<[^>(]*>)?\s*\(/gm, (_m, name: string, gen?: string) => {
        if (!names.includes(name)) names.push(name)
        return `function ${name}${gen ?? ''}(`
      })
      if (!names.length) return null
      const tail = [runtime,
        ...names.map((n) => `const __rec_${n} = __rw(${JSON.stringify(mod)}, ${JSON.stringify(n)}, ${n})`),
        `export { ${names.map((n) => `__rec_${n} as ${n}`).join(', ')} }`].join('\n')
      return { code: out + '\n' + tail, map: null }
    },
  }
}

const cfg = base as UserConfig
export default { ...cfg, plugins: [recorder(), ...(cfg.plugins ?? [])], server: { ...(cfg.server ?? {}), port: 5291, strictPort: true } } satisfies UserConfig
