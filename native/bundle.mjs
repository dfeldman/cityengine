// Bundle a game TS entry into one classic ES2020 script for Babylon Native.
// Every @babylonjs/* import is redirected to the UMD global BABYLON that the
// Native bootstrap already loads, so the game and NativeEngine share one core.
// usage: node native/bundle.mjs <entry.ts> <out.js>
import { build } from 'esbuild'
const [entry, out] = process.argv.slice(2)
const babylonGlobal = {
  name: 'babylon-global',
  setup(b) {
    b.onResolve({ filter: /^@babylonjs\// }, a => ({ path: a.path, namespace: 'bjs' }))
    b.onLoad({ filter: /.*/, namespace: 'bjs' }, () => ({ contents: 'module.exports = globalThis.BABYLON', loader: 'js' }))
    b.onResolve({ filter: /^node:/ }, a => ({ path: a.path, namespace: 'stub' }))
    // Vite-only asset imports (?url, ?raw) are stubbed; native supplies its own paths.
    b.onResolve({ filter: /\?(url|raw|worker)$/ }, a => ({ path: a.path, namespace: 'stub' }))
    b.onLoad({ filter: /.*/, namespace: 'stub' }, () => ({ contents: 'export default ""', loader: 'js' }))
  },
}
await build({
  entryPoints: [entry], outfile: out, bundle: true, format: 'iife', target: 'es2020',
  platform: 'neutral', mainFields: ['module', 'main'], plugins: [babylonGlobal],
  define: { 'import.meta.env.DEV': 'false', 'import.meta.env.PROD': 'true', 'import.meta.url': '"app:///"' },
  logLevel: 'warning', sourcemap: false, minify: !!process.env.MINIFY,
})
console.log('bundled', out)
