/**
 * Proof that a shot shows the code on disk, not an older version.
 *
 *   const fresh = freshStart(page)    // just before page.goto (it records what the page fetches)
 *   ... load, shoot ...
 *   const r = await freshCheck(fresh, base)   // after the last screenshot
 *   r.ok ? r.note : r.why
 *
 * Two checks:
 *  1. Nothing the page could have loaded (src/, public/landmarks/, index.html, dash.html) changed on disk between the
 *     start of the load and the end of the shooting: an edit landing mid-load (another session, say) can give a page
 *     built half from the old file.
 *  2. For every recently edited file the page actually fetched, the dev server served today's text: a Vite module's
 *     inline source map carries the source it was compiled from (sourcesContent), compared byte for byte with the disk;
 *     a static file (public/) is compared whole. This catches a file watcher that missed or lagged behind an edit.
 * SHOTS_FRESH=0 skips both.
 */
import { readFileSync, readdirSync, statSync } from 'node:fs'
import { join, relative, resolve } from 'node:path'
import type { Page } from 'playwright'

const ROOT = resolve(import.meta.dirname, '..')
const WATCH = ['src', 'public/landmarks', 'index.html', 'dash.html']
/** files edited this long before the load get their served text compared (older edits are long since picked up) */
const RECENT_MS = Number(process.env.SHOTS_FRESH_RECENT_MS ?? 6 * 3600_000)
const MAX_COMPARE = 60

function walk(p: string, out: Map<string, number>) {
  let st
  try { st = statSync(p) } catch { return }
  if (st.isDirectory()) { for (const n of readdirSync(p)) walk(join(p, n), out) }
  else out.set(relative(ROOT, p), st.mtimeMs)
}
const snapshot = () => { const m = new Map<string, number>(); for (const w of WATCH) walk(resolve(ROOT, w), m); return m }

export type Fresh = { t: number; files: Map<string, number>; urls: Set<string>; page: Page; on: (r: { url(): string }) => void }
/** (from Playwright's request events: the page's own resource-timing buffer keeps only 250 of a city's ~3,000 fetches) */
export function freshStart(page: Page): Fresh {
  const urls = new Set<string>()
  const on = (r: { url(): string }) => { urls.add(r.url()) }
  page.on('request', on)
  return { t: Date.now(), files: snapshot(), urls, page, on }
}

export async function freshCheck(start: Fresh, base: string): Promise<{ ok: boolean; note: string; why: string }> {
  start.page.off('request', start.on)
  if (process.env.SHOTS_FRESH === '0') return { ok: true, note: 'freshness not checked (SHOTS_FRESH=0)', why: '' }
  const now = snapshot()
  const moved: string[] = []
  for (const [f, m] of now) if (start.files.get(f) !== m) moved.push(f)
  for (const f of start.files.keys()) if (!now.has(f)) moved.push(f)
  if (moved.length) return { ok: false, note: '', why: `changed on disk during the shot: ${moved.slice(0, 5).join(', ')}${moved.length > 5 ? ` +${moved.length - 5}` : ''}` }

  // what the page fetched from this server, as files under the project
  const urls = [...start.urls]
  const origin = new URL(base).origin
  const cand: { file: string; url: string; vite: boolean }[] = []
  for (const u of urls) {
    if (!u.startsWith(origin)) continue
    const path = decodeURIComponent(new URL(u).pathname)
    let file: string | null = null
    if (path.startsWith('/src/')) file = path.slice(1)
    else if (path.startsWith('/@fs/')) { const abs = path.slice(4); if (abs.startsWith(ROOT + '/src/')) file = relative(ROOT, abs) }
    else if (path.startsWith('/landmarks/')) file = 'public' + path
    if (!file || !now.has(file) || start.t - now.get(file)! > RECENT_MS) continue
    cand.push({ file, url: origin + path, vite: file.startsWith('src/') })
  }
  cand.sort((a, b) => now.get(b.file)! - now.get(a.file)!)
  const bad: string[] = []
  let compared = 0
  for (const c of cand.slice(0, MAX_COMPARE)) {
    const disk = readFileSync(resolve(ROOT, c.file), 'utf8')
    const body = await (await fetch(c.url)).text()
    let served: string | null = body
    if (c.vite) {
      const m = body.match(/sourceMappingURL=data:application\/json;(?:charset=utf-8;)?base64,([A-Za-z0-9+/=]+)/)
      if (!m) continue // a module with no map (rare): nothing to compare
      try { served = (JSON.parse(Buffer.from(m[1], 'base64').toString('utf8')).sourcesContent ?? [])[0] ?? null } catch { served = null }
      if (served === null) continue
    }
    compared++
    if (served !== disk) bad.push(c.file)
  }
  if (bad.length) return { ok: false, note: '', why: `dev server served an old version of ${bad.slice(0, 5).join(', ')}` }
  return { ok: true, note: `code fresh (${compared} recently edited file${compared === 1 ? '' : 's'} matched disk, nothing changed during the shot)`, why: '' }
}
