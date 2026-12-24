// The published folder on this machine as the plain bucket gives it: only the stored type, packing and cache rule of FOLDER.tsv, NO isolation headers. node web-site/serve.mjs --dir=FOLDER [--port=5251]. /served: what went out since the last look.
import { createServer } from 'node:http'; import { createReadStream, readFileSync, statSync } from 'node:fs'; import { resolve } from 'node:path'
const o = Object.fromEntries(process.argv.slice(2).map(a => a.replace(/^--/, '').split('='))), DIR = resolve(o.dir), PORT = +(o.port ?? 5251); let sent = 0, t0 = 0; const missing = new Set(), list = []
const rows = () => new Map(readFileSync(DIR + '.tsv', 'utf8').trim().split('\n').map(l => { const [n, ...r] = l.split('\t'); return [n, r] })), known = rows()
createServer((q, r) => {
  if (q.url === '/served') { r.end(JSON.stringify({ MB: +(sent / 1e6).toFixed(1), files: list.length, missing: [...missing], list })); sent = 0; t0 = 0; list.length = 0; missing.clear(); return }
  let k = ''; try { k = decodeURIComponent(q.url.split('?')[0]).slice(1) || 'index.html' } catch { } const m = known.get(k); if (!m) { missing.add(q.url); r.writeHead(404); r.end(); return }
  const f = DIR + '/' + k, s = statSync(f), etag = `"${s.size.toString(36)}-${Math.round(s.mtimeMs).toString(36)}"`, h = { 'Content-Type': m[0], 'Cache-Control': m[2], ETag: etag, ...(m[1] ? { 'Content-Encoding': m[1] } : {}) }
  if (q.headers['if-none-match'] === etag) { r.writeHead(304, h); r.end(); return } r.writeHead(200, { ...h, 'Content-Length': s.size }); t0 ||= Date.now(); sent += s.size; list.push([q.url, +(s.size / 1e6).toFixed(2), +((Date.now() - t0) / 1000).toFixed(1)]); if (q.method === 'HEAD') r.end(); else createReadStream(f).pipe(r)
}).listen(PORT, '127.0.0.1', () => console.log(`http://localhost:${PORT}/ride.html`))
