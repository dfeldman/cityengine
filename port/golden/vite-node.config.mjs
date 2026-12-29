// vite-node settings to run the generators of port/golden and port/tools (*.ts) from this worktree without a browser:
//   ../../../node_modules/.bin/vite-node --config port/golden/vite-node.config.mjs port/golden/landmarks.ts
const stub = { name: 'stub', enforce: 'pre', resolveId(id) { if (/\?url$/.test(id)) return '\0stub' + id.replace(/[?].*/, '') }, load(id) { if (id.startsWith('\0stub')) return 'export default ""' } }
export default { root: new URL('../..', import.meta.url).pathname, plugins: [stub], ssr: { noExternal: [/ktx2decoder/] }, server: { fs: { strict: false, allow: ['/'] } } }
globalThis.document ??= { baseURI: 'http://localhost/' }
