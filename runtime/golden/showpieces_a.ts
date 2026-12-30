// lmSPa golden cases: the SF showpieces (src/render/landmarks/sf/showpieces/*.ts), each builder imported from its own
// showpiece file (never an older builder of the same name). Dispatch: runtime/geo/landmarks/sf_showpieces_a.hpp.
// Fits: each building's real OSM outline (norcal pbf, metres about the min-area rectangle's centre, long axis along x),
// at its real height, turned and run backwards, plus the bare rectangle and a graded frame fit.
import { EMBARCADERO_CENTER } from '../../src/render/landmarks/sf/showpieces/embarcadero-center.ts'
import { BANK_OF_ITALY } from '../../src/render/landmarks/sf/showpieces/bank-of-italy.ts'
import { NEW_MONTGOMERY_140 } from '../../src/render/landmarks/sf/showpieces/new-montgomery-140.ts'
import { BETHLEHEM_STEEL } from '../../src/render/landmarks/sf/showpieces/bethlehem-steel.ts'
import { ONE_OH_ONE_CALIFORNIA } from '../../src/render/landmarks/sf/showpieces/one-oh-one-california.ts'
import { PALACE_HOTEL } from '../../src/render/landmarks/sf/showpieces/palace-hotel.ts'
// lmF1: the rest of lmSPa's showpieces
import { MARK_HOPKINS } from '../../src/render/landmarks/sf/showpieces/mark-hopkins.ts'
import { NINTH_CIRCUIT } from '../../src/render/landmarks/sf/showpieces/ninth-circuit.ts'
import { FAIRMONT } from '../../src/render/landmarks/sf/showpieces/fairmont.ts'
import { SHERITH_ISRAEL } from '../../src/render/landmarks/sf/showpieces/sherith-israel.ts'
import { GRACE_CATHEDRAL } from '../../src/render/landmarks/sf/showpieces/grace-cathedral.ts'

type R = { x: number; z: number }[]
type Real = { hx: number; hz: number; ring: R; holes?: R[] }
const RING: Record<string, Real> = {
  ec1: { hx: 37.6, hz: 16.4, ring: [{x:37.59,z:11.08},{x:37.51,z:5.61},{x:37.52,z:0.46},{x:33.17,z:0.44},{x:33.17,z:-4.02},{x:31.11,z:-4.02},{x:31.16,z:-10.47},{x:18.9,z:-10.59},{x:18.95,z:-16.02},{x:-17.88,z:-16.4},{x:-17.92,z:-10.78},{x:-37.53,z:-10.99},{x:-37.59,z:-4.43},{x:-35.12,z:-4.29},{x:-35.13,z:0.48},{x:-29.33,z:0.5},{x:-29.33,z:5.37},{x:-26.73,z:5.38},{x:-26.7,z:11.38},{x:-16.17,z:11.23},{x:-16.16,z:16.4},{x:25.38,z:16.4},{x:25.37,z:11.23}] },
  grace: { hx: 47.9, hz: 21.7, ring: [{x:47.87,z:-0.67},{x:47.37,z:-3.84},{x:45.85,z:-6.31},{x:43.47,z:-8.24},{x:40.15,z:-9.82},{x:36.49,z:-9.83},{x:19.58,z:-9.85},{x:19.57,z:-21.66},{x:6.47,z:-21.69},{x:6.47,z:-13.93},{x:-35.3,z:-13.98},{x:-46.04,z:-14.15},{x:-46.09,z:-5.68},{x:-47.87,z:-5.68},{x:-47.85,z:4.6},{x:-46.04,z:4.6},{x:-46,z:12.79},{x:-35.18,z:12.75},{x:6.68,z:12.77},{x:6.69,z:21.69},{x:19.3,z:21.69},{x:19.28,z:7.77},{x:37.06,z:7.78},{x:40.32,z:7.79},{x:42.54,z:6.62},{x:45.05,z:5.36},{x:47.2,z:2.2}] },
  fairmont: { hx: 58.9, hz: 42.0, ring: [{x:-58.94,z:-11.77},{x:-58.89,z:9.54},{x:-50.95,z:9.55},{x:-50.88,z:42.01},{x:12.49,z:42.01},{x:58.94,z:42.01},{x:58.79,z:16.95},{x:58.56,z:-22.77},{x:58.52,z:-42},{x:18.9,z:-42},{x:12.46,z:-42.01},{x:-52.17,z:-42.01},{x:-52.11,z:-11.78}], holes: [[{x:-29.36,z:-18.47},{x:-7.21,z:-18.41},{x:-7.21,z:19.93},{x:-29.36,z:19.88}]] },
  ecw: { hx: 20.6, hz: 18.2, ring: [{x:20.59,z:18.2},{x:20.56,z:5.63},{x:20.55,z:-3.66},{x:20.52,z:-17.06},{x:20.52,z:-18.19},{x:-20.59,z:-18.2},{x:-20.52,z:18.2}] },
  sherith: { hx: 19.1, hz: 16.9, ring: [{x:19.14,z:-16.26},{x:9.43,z:-16.26},{x:9.43,z:-16.91},{x:-0.56,z:-16.9},{x:-0.56,z:-16.3},{x:-6.85,z:-16.29},{x:-6.85,z:-15.92},{x:-17.98,z:-15.91},{x:-18,z:-7.16},{x:-19.12,z:-7.17},{x:-19.14,z:4.06},{x:-18.01,z:4.06},{x:-18.03,z:12.99},{x:-10.87,z:13},{x:-10.88,z:16.91},{x:-4.55,z:16.91},{x:-4.54,z:13.59},{x:14.08,z:13.59},{x:14.08,z:12.88},{x:19.1,z:12.88}] },
  nm140: { hx: 24.5, hz: 22.4, ring: [{x:-24.46,z:22.39},{x:-9.81,z:22.39},{x:-9.59,z:-9.14},{x:-5.76,z:-9.15},{x:-5.79,z:-4.72},{x:-4.82,z:-4.73},{x:-4.86,z:3.36},{x:5,z:3.34},{x:5.02,z:0.76},{x:6.54,z:0.75},{x:6.58,z:-7.05},{x:8.68,z:-7.05},{x:8.66,z:-3.67},{x:9.44,z:-3.66},{x:9.4,z:3.47},{x:22.73,z:3.47},{x:22.77,z:-3.7},{x:23.37,z:-3.7},{x:24.33,z:-3.7},{x:24.46,z:-22.39},{x:-24.15,z:-22.38}] },
  boi: { hx: 9.7, hz: 7.2, ring: [{x:9.66,z:-7.2},{x:-9.64,z:-7.15},{x:-9.66,z:-3.92},{x:-6.49,z:-3.91},{x:-6.52,z:1.97},{x:-6.56,z:7.05},{x:9.66,z:7.2}] },
  beth: { hx: 23.6, hz: 23.0, ring: [{x:19.67,z:-23},{x:-17.76,z:-22.91},{x:-20.71,z:-19.91},{x:-23.51,z:-17.08},{x:-23.56,z:23},{x:-11.65,z:23},{x:-11.64,z:20.1},{x:-7.19,z:20.11},{x:-7.18,z:11.38},{x:-3.02,z:11.37},{x:-3.02,z:14.75},{x:14.65,z:14.74},{x:14.65,z:-3.19},{x:11.12,z:-3.18},{x:11.11,z:-6.7},{x:19.85,z:-6.72},{x:19.83,z:-10.88},{x:23.56,z:-10.89},{x:23.56,z:-18.7},{x:19.67,z:-18.69}] },
  palace: { hx: 51.4, hz: 39.3, ring: [{x:51.36,z:-39.29},{x:-9.09,z:-39.29},{x:-50.82,z:-39.28},{x:-50.93,z:-23.44},{x:-51.25,z:23.24},{x:-51.36,z:39.29},{x:50.81,z:39.29},{x:50.9,z:25.34},{x:51.25,z:-24.24}], holes: [[{x:37.87,z:-23.7},{x:37.55,z:21.63},{x:28.61,z:21.63},{x:28.93,z:-23.7}]] },
  c101: { hx: 41.6, hz: 41.6, ring: [{x:41.61,z:41.56},{x:41.61,z:-19.62},{x:41.21,z:-41.33},{x:11.38,z:-41.56},{x:11.5,z:-26.56},{x:10.44,z:-27.55},{x:10.71,z:-27.82},{x:8.56,z:-29.96},{x:8.47,z:-29.8},{x:5.1,z:-33.14},{x:4.73,z:-32.7},{x:3.58,z:-33.82},{x:3.24,z:-33.49},{x:2.13,z:-34.59},{x:1.76,z:-34.18},{x:0.63,z:-35.25},{x:0.27,z:-34.89},{x:-0.84,z:-35.83},{x:-1.3,z:-35.37},{x:-2.43,z:-36.34},{x:-3,z:-35.8},{x:-4.15,z:-36.85},{x:-4.78,z:-36.19},{x:-5.9,z:-37.23},{x:-6.67,z:-36.47},{x:-7.76,z:-37.51},{x:-8.65,z:-36.69},{x:-9.78,z:-37.63},{x:-10.75,z:-36.65},{x:-11.97,z:-37.63},{x:-12.98,z:-36.62},{x:-14.04,z:-37.54},{x:-15.08,z:-36.6},{x:-16.27,z:-37.59},{x:-17.28,z:-36.6},{x:-18.23,z:-37.45},{x:-18.24,z:-41.04},{x:-41.25,z:-40.74},{x:-32.25,z:-31.6},{x:-34.43,z:-29.33},{x:-35.27,z:-28.41},{x:-36.39,z:-27.29},{x:-36.19,z:-26.97},{x:-37.01,z:-25.93},{x:-36.84,z:-25.77},{x:-36.99,z:-25.58},{x:-37.9,z:-24.59},{x:-37.58,z:-24.3},{x:-38.61,z:-23.26},{x:-38.25,z:-22.99},{x:-38.4,z:-22.78},{x:-39.29,z:-21.66},{x:-38.99,z:-21.27},{x:-39.95,z:-20.16},{x:-39.51,z:-19.69},{x:-40.45,z:-18.7},{x:-39.9,z:-18.21},{x:-40.89,z:-17.01},{x:-40.32,z:-16.37},{x:-41.34,z:-15.18},{x:-40.55,z:-14.52},{x:-41.46,z:-13.48},{x:-40.7,z:-12.47},{x:-41.54,z:-11.26},{x:-40.69,z:-10.39},{x:-41.61,z:-9.18},{x:-40.64,z:-8.39},{x:-41.26,z:-7.35},{x:-40.28,z:-6.54},{x:-40.79,z:-5.59},{x:-40,z:-4.82},{x:-40.36,z:-3.91},{x:-39.42,z:-3.02},{x:-39.7,z:-2.29},{x:-38.73,z:-1.38},{x:-39.13,z:-0.92},{x:-38.16,z:0.1},{x:-38.47,z:0.57},{x:-37.43,z:1.59},{x:-37.63,z:1.95},{x:-36.73,z:3.1},{x:-35.74,z:4.03},{x:-35.9,z:4.28},{x:-34.85,z:5.2},{x:-34.99,z:5.47},{x:-33.86,z:6.47},{x:-34.09,z:6.75},{x:-30.77,z:10.06},{x:-30.52,z:9.81},{x:-28.32,z:12.09},{x:-28.09,z:11.86},{x:-27.17,z:12.95},{x:-26.66,z:12.8},{x:-25.81,z:13.8},{x:-25.27,z:13.55},{x:-24.22,z:14.52},{x:-23.77,z:14.21},{x:-22.7,z:15.32},{x:-22.36,z:14.92},{x:-21.21,z:15.81},{x:-20.86,z:15.46},{x:-19.63,z:16.46},{x:-19.03,z:15.89},{x:-18.08,z:16.94},{x:-17.39,z:16.26},{x:-16.33,z:17.24},{x:-15.57,z:16.61},{x:-14.33,z:17.53},{x:-13.43,z:16.73},{x:-12.22,z:17.62},{x:-11.16,z:16.51},{x:-10.21,z:17.43},{x:2.73,z:3.94},{x:6.42,z:7.51}] },
  hopkins: { hx: 31.5, hz: 29.6, ring: [{x:9.2,z:-29.57},{x:-19.27,z:-29.49},{x:-30.61,z:-29.47},{x:-30.62,z:-14.69},{x:-31.52,z:-14.69},{x:-31.55,z:29.57},{x:-19.59,z:29.54},{x:12.95,z:29.48},{x:31.54,z:29.52},{x:31.54,z:22.53},{x:31.55,z:-7.91},{x:26.32,z:-7.91},{x:22.82,z:-11.33},{x:24.44,z:-13.09},{x:24.51,z:-13.54},{x:24.07,z:-14.2},{x:24.13,z:-15.2},{x:23.8,z:-15.82},{x:23.12,z:-16.1},{x:22.27,z:-15.92},{x:21.02,z:-17.15},{x:21.2,z:-17.72},{x:20.87,z:-18.64},{x:20.11,z:-18.9},{x:19.34,z:-18.83},{x:18.24,z:-19.98},{x:18.23,z:-20.92},{x:17.92,z:-21.63},{x:17.3,z:-21.88},{x:16.57,z:-21.8},{x:15.51,z:-21.96},{x:14.73,z:-21.57},{x:13.61,z:-20.34},{x:9.2,z:-24.66}] },
  ninth: { hx: 51.7, hz: 42.0, ring: [{x:-48.54,z:42.03},{x:47.55,z:42.03},{x:47.61,z:34.79},{x:51.29,z:34.79},{x:51.39,z:20.47},{x:47.53,z:20.47},{x:47.69,z:-3.61},{x:51.56,z:-3.61},{x:51.65,z:-17.54},{x:47.78,z:-17.54},{x:47.83,z:-23.82},{x:42.45,z:-23.82},{x:42.58,z:-42.03},{x:-38.84,z:-42.03},{x:-38.95,z:-26.45},{x:-47.87,z:-26.46},{x:-47.93,z:-19.38},{x:-51.3,z:-19.39},{x:-51.4,z:-4.31},{x:-48.24,z:-4.31},{x:-48.4,z:18.42},{x:-51.56,z:18.41},{x:-51.65,z:32.7},{x:-48.48,z:32.69}], holes: [[{x:-30.4,z:24.86},{x:-29.52,z:-19.56},{x:-26.38,z:-19.42},{x:-26.31,z:-22.67},{x:23.74,z:-21.83},{x:23.55,z:-18.26},{x:26.26,z:-18.24},{x:25.73,z:25.99}]] },
}
const turn = (r: R, th: number, back: boolean): R => { const q = r.map((p) => ({ x: p.x * Math.cos(th) - p.z * Math.sin(th), z: p.x * Math.sin(th) + p.z * Math.cos(th) })); return back ? q.reverse() : q }
const fitsOf = (id: string, height: number, frameFit: (f: any) => any): any[] => {
  const r = RING[id]
  const h = r.holes ? { holes: r.holes } : {}
  return [{ hx: r.hx, hz: r.hz, height, ring: r.ring, ...h }, { hx: r.hx, hz: r.hz, height, ring: turn(r.ring, Math.PI, true) },
    { hx: r.hx, hz: r.hz, height, ring: turn(r.ring, 0.4, false), ...h }, { hx: r.hx, hz: r.hz, height },
    frameFit({ hx: r.hx, hz: r.hz, height, ring: r.ring, grade: 1.7, gk: [0.5, 0.01, 0.02] }), { hx: r.hx, hz: r.hz, height: 0, ring: r.ring }]
}
type Entry = [string, (m: any, fit?: any) => void, any[]]
export function spa(frameFit: (f: any) => any): Entry[] {
  const E: Entry[] = []
  const add = (name: string, fn: any, fits: any[]): void => { E.push([name, fn, fits]) }
  // lmSPa:keys (one add per ported key, added with its dispatch)
  add('embarcaderoCenter', EMBARCADERO_CENTER.embarcaderoCenter, [...fitsOf('ec1', 173, frameFit), ...fitsOf('ecw', 123, frameFit), { hx: 30, hz: 14, height: 130 }])
  add('bankOfItaly', BANK_OF_ITALY.bankOfItaly, fitsOf('boi', 35, frameFit))
  add('oneFortyNewMontgomery', NEW_MONTGOMERY_140.oneFortyNewMontgomery, fitsOf('nm140', 133, frameFit))
  add('b4_industrial_257338315', BETHLEHEM_STEEL.b4_industrial_257338315, fitsOf('beth', 19, frameFit))
  add('oneOhOneCalifornia', ONE_OH_ONE_CALIFORNIA.oneOhOneCalifornia, fitsOf('c101', 183, frameFit))
  add('palaceHotel', PALACE_HOTEL.palaceHotel, fitsOf('palace', 37, frameFit))
  // lmF1: fitsOf plus a small turned and moved rectangle (the rrAt fit of showpieces_b.ts)
  const small = (h: number): any => ({ hx: 9, hz: 7, height: h * 0.7, ring: turn([{ x: -9, z: -7 }, { x: 9, z: -7 }, { x: 9, z: 7 }, { x: -9, z: 7 }], 0.4, false).map((p) => ({ x: p.x + 1, z: p.z - 1 })) })
  add('intercontinentalMarkHopkins', MARK_HOPKINS.intercontinentalMarkHopkins, [...fitsOf('hopkins', 79, frameFit), small(79)])
  add('ninthCircuitCourthouse_19306325', NINTH_CIRCUIT.ninthCircuitCourthouse_19306325, [...fitsOf('ninth', 29, frameFit), small(29)])
  add('fairmontHotel', FAIRMONT.fairmontHotel, [...fitsOf('fairmont', 37, frameFit), small(37)])
  add('sherithIsrael', SHERITH_ISRAEL.sherithIsrael, [...fitsOf('sherith', 26, frameFit), small(26)])
  add('graceCathedral', GRACE_CATHEDRAL.graceCathedral, [...fitsOf('grace', 75, frameFit), small(75)])
  return E
}
