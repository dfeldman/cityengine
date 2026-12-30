import { run, take } from '../../lib/drawn.mjs'

await run('runtime/tools/mosaics-atlas.mjs')
take('runtime/assets/mosaics')
