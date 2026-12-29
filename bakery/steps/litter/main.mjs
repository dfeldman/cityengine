import { run, take } from '../../lib/drawn.mjs'

await run('port/tools/litter-bake.mjs')
take('port/assets/litter')
