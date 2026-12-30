import { run, take } from '../../lib/drawn.mjs'

await run('runtime/tools/litter-bake.mjs')
take('runtime/assets/litter')
