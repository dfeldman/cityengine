import { absent, run, take } from '../../lib/drawn.mjs'

absent('Times', 'Academy Engraved LET')
await run('port/tools/sign-glyphs-lm.mjs')
take('port/assets/signs')
