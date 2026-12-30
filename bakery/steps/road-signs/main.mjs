import { mkdirSync, symlinkSync } from 'node:fs'
import { join } from 'node:path'
import { ROOT, run, take } from '../../lib/drawn.mjs'

// the script takes signkit from the kit beside the checkout; here it is a package
mkdirSync(join(ROOT, '../assetkit'))
symlinkSync(join(ROOT, 'node_modules/signkit'), join(ROOT, '../assetkit/signkit'))
await run('runtime/tools/road-signs-atlas.mjs')
take('runtime/assets/roadsigns')
