import { run, take } from '../../lib/drawn.mjs'

await run('port/tools/mosaics-atlas.mjs')
take('port/assets/mosaics')
