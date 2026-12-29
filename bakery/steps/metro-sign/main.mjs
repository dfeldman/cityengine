import { run, take } from '../../lib/drawn.mjs'

await run('port/tools/metrosign-atlas.mjs')
take('port/assets', /^metrosign/)
