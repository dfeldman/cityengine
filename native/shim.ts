// Minimal browser globals for running game modules under Babylon Native.
// Must be the first import of every native entry (esbuild keeps import order).
const g = globalThis as any
const base: string = g.__assetBase ?? 'app:///public/'
g.window ??= g
g.self ??= g
g.location ??= { search: '?facadektx=0', origin: 'app://', href: base, protocol: 'app:', hostname: 'native' }
g.document ??= { baseURI: base, createElement: () => { throw new Error('no DOM in native') } }
g.navigator ??= { userAgent: 'BabylonNative', hardwareConcurrency: 4 }
g.performance ??= { now: () => Date.now() }
export {}
