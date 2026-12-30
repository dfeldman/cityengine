import { defineConfig } from 'vite'
import { resolve } from 'node:path'
const here = import.meta.dirname
/** golden/overrides.ts: ridefile.ts `rideFor` ends in `return rideGraph(...)`; the golden wants the exact arguments, so the call is swapped for a capture (the TS file is not touched) */
export default defineConfig({
  root: resolve(here, '../..'),
  define: { __ASSETKIT_DIR__: JSON.stringify(''), __AVATARKIT_DIR__: JSON.stringify(''), __GIT_REV__: JSON.stringify('overrides') },
  plugins: [{
    name: 'capture-ride-graph',
    transform(code: string, id: string) {
      if (!id.endsWith('/src/city/ridefile.ts')) return null
      const at = 'return rideGraph(walks.length'
      if (!code.includes(at)) throw new Error('ridefile.ts no longer ends rideFor in `return rideGraph(walks.length`: update runtime/golden/overrides.vite.config.ts')
      return code.replace(at, 'return globalThis.__rideGraphCapture(walks.length')
    },
  }],
})
