// Native's own fetch works for file:// but its Response has no headers.get('content-type'), which the game's JSON probes require.
const g = globalThis as any
const nativeFetch = g.fetch.bind(g)
g.fetch = async (url: any, init?: any) => {
  const u = String(url?.href ?? url)
  const r = await nativeFetch(u, init)
  const ct = /\.json($|\?)/.test(u) ? 'application/json' : 'application/octet-stream'
  return new Proxy(r, { get(t: any, p: any) {
    if (p === 'headers') return { get: (n: string) => (n.toLowerCase() === 'content-type' ? ct : null) }
    const v = t[p]; return typeof v === 'function' ? v.bind(t) : v
  } })
}
export {}
