import { symlinkSync } from 'node:fs'
import { join } from 'node:path'
import { ROOT, absent, job, make, run, take } from '../../lib/drawn.mjs'

make('public')
symlinkSync(join(job.in.maps, 'public/cities'), join(ROOT, 'public/cities'))
absent('Trebuchet MS')
await run('runtime/tools/sign-glyphs.mjs')
take('runtime/assets/signs')
