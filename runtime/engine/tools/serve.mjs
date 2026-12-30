// Development server for the web build: node runtime/engine/tools/serve.mjs [--port=5230] [--shots=DIR] [--root=FOLDER of runtime/build, engine-web]
// /            runtime/build/engine-web, with the headers threads need (COOP, COEP)
// /data/<key>  loose files by datafs key: public/, runtime/, data/, tools/ from the repo, kits/<kit>/ from the kits. A static host needs the same layout.
import { createServer } from 'node:http'; import { createReadStream, statSync, writeFileSync, mkdirSync } from 'node:fs'; import { resolve, join, sep, basename, dirname } from 'node:path'; import { fileURLToPath } from 'node:url'; import { homedir } from 'node:os'; import { createGzip } from 'node:zlib'
const REPO = resolve(fileURLToPath(import.meta.url), '../../../..'), opt = Object.fromEntries(process.argv.slice(2).map(a => a.replace(/^--/, '').split('='))), PORT = +(opt.port ?? process.env.PORT ?? 5230), SHOTS = opt.shots
const ROOTS = { public: REPO + '/public', runtime: REPO + '/runtime', data: REPO + '/data', tools: REPO + '/tools', src: REPO + '/src' }, KITS = { assetkit: process.env.ASSETKIT_DIR || homedir() + '/assetkit', avatarkit: homedir() + '/avatarkit' }
const TYPES = { html: 'text/html; charset=utf-8', js: 'text/javascript', wasm: 'application/wasm', json: 'application/json', txt: 'text/plain', png: 'image/png', webp: 'image/webp', jpg: 'image/jpeg' }, GZ = new Set(['json', 'js', 'wasm', 'txt', 'bin', 'html', 'tex'])
function under(root, rel) { const p = resolve(root, rel); return p === root || p.startsWith(root + sep) ? p : null }
function file(url) {
  const p = decodeURIComponent(url.split('?')[0]).split('/').filter(Boolean)
  if (p.some(x => x === '..' || x === '.git' || x.startsWith('.env'))) return null
  if (p[0] !== 'data') return under(REPO + '/runtime/build/' + (opt.root ?? 'engine-web'), p.length ? p.join('/') : 'cityride.html')
  if (p[1] === 'kits') return KITS[p[2]] ? under(KITS[p[2]], p.slice(3).join('/')) : null
  return ROOTS[p[1]] ? under(ROOTS[p[1]], p.slice(2).join('/')) : null
}
let sent = 0, files = 0; const missing = new Set(), list = []; let since = 0   // /served: what went out since the last look, as it went over the wire, what was asked for and is not there, and each file: name, MB, seconds after the first
createServer((q, r) => {
  const H = { 'Cross-Origin-Opener-Policy': 'same-origin', 'Cross-Origin-Embedder-Policy': 'require-corp', 'Cross-Origin-Resource-Policy': 'same-origin', 'Cache-Control': 'no-cache' }
  if (q.method === 'POST' && SHOTS && q.url.startsWith('/shot/')) { const b = []; q.on('data', d => b.push(d)).on('end', () => { mkdirSync(SHOTS, { recursive: true }); writeFileSync(join(SHOTS, basename(decodeURIComponent(q.url.slice(6)))), Buffer.concat(b)); r.writeHead(204, H); r.end() }); return }
  if (q.method === 'POST' && /^\/data\/runtime\/build\/texweb\/(bc|astc)\/[0-9a-z]{8,20}\.tex$|^\/data\/runtime\/engine\/shaders\/variants\/[0-9a-f]{16}\.gdshader$/.test(q.url)) { const b = []; q.on('data', d => b.push(d)).on('end', () => { const f = REPO + q.url.slice(5); mkdirSync(dirname(f), { recursive: true }); writeFileSync(f, Buffer.concat(b)); r.writeHead(204, H); r.end() }); return }
  if (q.url === '/served') { r.writeHead(200, { 'Content-Type': 'application/json', 'Cache-Control': 'no-store' }); r.end(JSON.stringify({ MB: +(sent / 1e6).toFixed(1), files, missing: [...missing], list: list.map(x => [x[0], +(x[1].n / 1e6).toFixed(2), x[2]]).filter(x => x[1] >= 0.01) })); list.length = 0; since = 0; sent = files = 0; missing.clear(); return }
  let f = null, st = null; try { f = file(q.url); st = f && statSync(f) } catch { }
  if (!st || !st.isFile()) { missing.add(q.url); r.writeHead(404, H); r.end(); return }
  const tag = `"${st.size.toString(36)}-${Math.round(st.mtimeMs).toString(36)}"`; H.ETag = tag; if (q.headers['if-none-match'] === tag) { r.writeHead(304, H); r.end(); return }
  const ext = f.slice(f.lastIndexOf('.') + 1); H['Content-Type'] = TYPES[ext] ?? 'application/octet-stream'
  const gz = GZ.has(ext) && st.size > 1024 && /gzip/.test(q.headers['accept-encoding'] ?? ''); if (gz) H['Content-Encoding'] = 'gzip'; else H['Content-Length'] = st.size
  r.writeHead(200, H); if (q.method === 'HEAD') { r.end(); return } const s = createReadStream(f); s.on('error', () => r.destroy()); const o = gz ? s.pipe(createGzip({ level: 1 })) : s; files++; const one = { n: 0 }; since ||= Date.now(); list.push([q.url, one, +((Date.now() - since) / 1000).toFixed(1)]); o.on('data', d => { sent += d.length; one.n += d.length }); o.pipe(r)
}).listen(PORT, '127.0.0.1', () => console.log(`http://localhost:${PORT}/?ride&city=paris-centre`))
