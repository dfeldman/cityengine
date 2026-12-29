import { run, take } from '../../lib/drawn.mjs'

await run('port/tools/flags-atlas.mjs')
take('port/assets/flags')
