import { defineConfig } from 'vite'
import { resolve } from 'node:path'
const here = import.meta.dirname
export default defineConfig({
  root: resolve(here, '../..'),
  define: { __ASSETKIT_DIR__: JSON.stringify(''), __AVATARKIT_DIR__: JSON.stringify(''), __GIT_REV__: JSON.stringify('veg') },
  resolve: { alias: [
    { find: /^@babylonjs\/core\/Loading\/sceneLoader$/, replacement: resolve(here, 'veg-stubs/loader.ts') },
    { find: /^@babylonjs\/loaders\/glTF\/2\.0$/, replacement: resolve(here, 'veg-stubs/empty.ts') },
  ] },
})
