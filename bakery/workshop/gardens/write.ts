/** Writes the plans of the gardens drawn here into the data of their city: node --experimental-strip-types bakery/workshop/gardens/write.ts */
import { writeFileSync } from 'node:fs'
import { resolve } from 'node:path'
import { GARDENS } from './paris.ts'

const about = 'Gardens traced from the aerial photographs, for what OSM does not map; latitude and longitude. Written by bakery/workshop/gardens/write.ts from the drawings beside it, where the reasons stand: change them there. The fields: bakery/lib/bake/garden-plan.ts.'
writeFileSync(resolve(import.meta.dirname, '..', '..', '..', 'runtime/data/cities/paris-centre/fixes/gardens/plans.json'),
  `{\n  "_": "${about}",\n  "list": [\n    ${GARDENS.map((g) => JSON.stringify(g)).join(',\n    ')}\n  ]\n}\n`)
