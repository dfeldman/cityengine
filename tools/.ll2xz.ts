import { Projection } from '../src/city/geo.ts'
import { readPackage } from './bake-files.ts'
const [city, ...lls] = process.argv.slice(2)
const proj = new Projection(readPackage(city).origin)
for (const ll of lls) { const [lat, lon] = ll.split(',').map(Number); const c = proj.toLocal({ lat, lon }); console.log(`${ll} -> ${c.x.toFixed(1)},${c.z.toFixed(1)}`) }
