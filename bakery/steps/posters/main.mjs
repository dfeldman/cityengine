// tools/affiches/render.ts as it is, with the pinned pictures and fonts
import { job, make, run, take } from '../../lib/drawn.mjs'

process.env.AFFICHE_PHOTOS = job.in.pictures
make('public/affiches')
await run('tools/affiches/render.ts')
take('public/affiches', /\.webp$/)
