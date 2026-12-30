/**
 * City Dash on Cloudflare: serves the R2 bucket `dash` as dash.dfeldman.org. The bucket is filled by runtime/tools/web-upload.sh, which stores
 * every file packed (Content-Encoding) and with its own type. `/`, and any path without a file extension, is index.html.
 *
 *   cd worker && npx wrangler deploy     (CLOUDFLARE_API_TOKEN from ../.env: `set -a && . ../.env && set +a` first)
 *
 * The old game (dash.html, assets/) still lies in the bucket for Dandyhorse and is served by the same general rules.
 */
export default {
  async fetch(request, env) {
    if (request.method !== 'GET' && request.method !== 'HEAD') return new Response('Method not allowed', { status: 405, headers: { allow: 'GET, HEAD' } })
    let key = decodeURIComponent(new URL(request.url).pathname.replace(/^\/+/, ''))
    if (!(key.split('/').pop() ?? '').includes('.')) key = 'index.html'

    const obj = await env.BUCKET.get(key, { onlyIf: request.headers, range: request.headers })
    if (obj === null) return new Response('Not found', { status: 404, headers: { 'content-type': 'text/plain; charset=utf-8' } })

    const headers = new Headers()
    obj.writeHttpMetadata(headers)
    headers.set('etag', obj.httpEtag)
    // g/ is named per build and never changes; pages, their scripts and every list are asked for anew (a 304 when unchanged), the rest is kept an hour
    headers.set('cache-control', key.startsWith('g/') ? 'public, max-age=31536000, immutable'
      : /\.(html|json|webmanifest)$/.test(key) || /^[^/]+\.js$/.test(key) ? 'private, no-cache'
      : 'public, max-age=3600')
    headers.set('access-control-allow-origin', '*')
    headers.set('cross-origin-resource-policy', 'cross-origin')
    // the game uses threads: its pages must be cross-origin isolated
    if (key === 'index.html' || key === 'ride.html') headers.set('cross-origin-opener-policy', 'same-origin')
    // and so must be the scripts its threads start from, or the browser blocks them (ERR_BLOCKED_BY_RESPONSE)
    if (key === 'index.html' || key === 'ride.html' || /^(g\/)?[^/]+\.js$/.test(key)) headers.set('cross-origin-embedder-policy', 'require-corp')
    // a file stored packed goes out as it lies (else it would be packed a second time)
    const encodeBody = obj.httpMetadata?.contentEncoding ? 'manual' : 'automatic'

    if (!('body' in obj)) return new Response(null, { status: 304, headers })   // the browser's copy is still right
    const body = request.method === 'HEAD' ? null : obj.body
    if (obj.range && request.headers.has('range')) {   // the trailer, in pieces
      const r = obj.range, start = 'offset' in r ? r.offset : 'suffix' in r ? obj.size - r.suffix : 0, len = 'length' in r ? r.length : obj.size - start
      headers.set('content-range', `bytes ${start}-${start + len - 1}/${obj.size}`)
      return new Response(body, { status: 206, headers, encodeBody })
    }
    return new Response(body, { headers, encodeBody })
  },
}
