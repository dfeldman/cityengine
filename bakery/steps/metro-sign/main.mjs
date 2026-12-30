import { run, take } from '../../lib/drawn.mjs'

await run('runtime/tools/metrosign-atlas.mjs')
take('runtime/assets', /^metrosign/)
