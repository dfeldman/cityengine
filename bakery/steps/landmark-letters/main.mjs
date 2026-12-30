import { absent, run, take } from '../../lib/drawn.mjs'

absent('Times', 'Academy Engraved LET')
await run('runtime/tools/sign-glyphs-lm.mjs')
take('runtime/assets/signs')
