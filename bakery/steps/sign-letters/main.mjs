import { symlinkSync } from 'node:fs'
import { join } from 'node:path'
import { ROOT, job, make, run, take } from '../../lib/drawn.mjs'

make('public')
symlinkSync(join(job.in.maps, 'public/cities'), join(ROOT, 'public/cities'))
await run('port/tools/sign-glyphs.mjs')
take('port/assets/signs')
