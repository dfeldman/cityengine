import { run, take } from '../../lib/drawn.mjs'

await run('port/tools/sign-glyphs-lm.mjs')
take('port/assets/signs')
