// City Ride's service worker. It does one thing: the page (ride.html) and the program with its threads (g/app-*) get the headers that shared memory needs, which a plain bucket cannot send.
// Registered twice, for ride.html and for g/; index.html, dash.html and everything else never pass through it. It keeps nothing.
// Inside Dandyhorse the framing pages give the isolation and it is not needed (cross-origin: so that their frame may show the page when it did come through here).
self.addEventListener('install', () => self.skipWaiting())
self.addEventListener('activate', e => e.waitUntil(self.clients.claim()))
self.addEventListener('fetch', e => {
  const u = new URL(e.request.url), base = new URL('./', self.location).pathname; if (u.origin !== self.location.origin || e.request.method !== 'GET' || !(u.pathname === base + 'ride.html' || u.pathname.startsWith(base + 'g/app-'))) return
  e.respondWith(fetch(e.request).then(r => {
    if (r.status !== 200 || r.type === 'opaque') return r
    const h = new Headers(r.headers); h.set('Cross-Origin-Opener-Policy', 'same-origin'); h.set('Cross-Origin-Embedder-Policy', 'require-corp'); h.set('Cross-Origin-Resource-Policy', 'cross-origin')
    return new Response(r.body, { status: 200, headers: h })
  }))
})
