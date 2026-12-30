// vite-node settings to run the generators of runtime/golden and runtime/tools (*.ts) from this worktree without a browser:
//   ../../../node_modules/.bin/vite-node --config runtime/golden/vite-node.config.mjs runtime/golden/landmarks.ts
// The game's sources are taken from the main checkout (TS_REPO, three folders up): this branch's own src/ is older and lacks builders.
import { resolve } from 'node:path'
const HERE = new URL('../..', import.meta.url).pathname
const TS = resolve(process.env.TS_REPO ?? resolve(HERE, '../../..'))
const game = { name: 'game', enforce: 'pre', resolveId(id) { if (id.startsWith('../../src/')) return resolve(TS, id.slice(6)) } }
const stub = { name: 'stub', enforce: 'pre', resolveId(id) { if (/\?url$/.test(id)) return '\0stub' + id.replace(/[?].*/, '') }, load(id) { if (id.startsWith('\0stub')) return 'export default ""' } }
export default { root: HERE, plugins: [game, stub], ssr: { noExternal: [/ktx2decoder/] }, server: { fs: { strict: false, allow: ['/'] } } }
globalThis.document ??= { baseURI: 'http://localhost/' }
