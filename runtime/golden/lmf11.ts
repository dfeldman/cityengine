// lmF11: nine Paris churches (runtime/geo/landmarks/paris_lmf11.hpp). A key is added here in the same step as its dispatch row.
import { notreDameDeLorette } from '../../src/render/landmarks/paris/monuments/notre-dame-de-lorette.ts'
import { saintAlexandreNevsky } from '../../src/render/landmarks/paris/monuments/saint-alexandre-nevsky.ts'
import { saintAmbroise } from '../../src/render/landmarks/paris/monuments/saint-ambroise.ts'
import { saintFrancoisXavier } from '../../src/render/landmarks/paris/monuments/saint-francois-xavier.ts'
import { saintJeanMontmartre } from '../../src/render/landmarks/paris/monuments/saint-jean-montmartre.ts'
import { saintLaurent } from '../../src/render/landmarks/paris/monuments/saint-laurent.ts'
import { saintNicolasDesChamps } from '../../src/render/landmarks/paris/monuments/saint-nicolas-des-champs.ts'
import { chapelleSalpetriere } from '../../src/render/landmarks/paris/monuments/chapelle-salpetriere.ts'
import { saintMerri } from '../../src/render/landmarks/paris/saint-merri.ts'
//@@IMPORTS

type Entry = [string, (m: any, fit?: any) => void, any[]]
type H = { frameFit: (f: any) => any; rr: (hx: number, hz: number) => any[]; rrAt: (hx: number, hz: number, k: number, dx: number, dz: number) => any[] }
// Saint-Merri's real outline (OSM way 55742120, local frame: z east, x south, centred on its box)
const MERRI_RING = [{x:-13.0,z:3.4},{x:-13.4,z:3.5},{x:-11.4,z:7.5},{x:-11.0,z:7.3},{x:-9.1,z:11.2},{x:-9.4,z:11.3},{x:-9.0,z:12.1},{x:-8.7,z:11.9},{x:-1.2,z:26.9},{x:4.7,z:32.9},{x:4.8,z:33.8},{x:5.6,z:34.5},{x:6.6,z:34.5},{x:6.9,z:34.2},{x:8.7,z:36.7},{x:9.0,z:34.2},{x:13.1,z:34.8},{x:13.2,z:35.0},{x:13.7,z:35.1},{x:14.3,z:34.8},{x:14.3,z:34.6},{x:20.6,z:31.2},{x:20.8,z:31.4},{x:20.9,z:31.4},{x:21.4,z:31.1},{x:21.6,z:30.5},{x:21.4,z:30.4},{x:22.6,z:27.9},{x:24.9,z:23.2},{x:25.1,z:23.1},{x:25.2,z:22.8},{x:25.3,z:22.4},{x:25.0,z:22.0},{x:24.2,z:17.6},{x:24.0,z:16.5},{x:23.7,z:15.0},{x:23.8,z:14.8},{x:23.4,z:14.0},{x:23.1,z:13.9},{x:21.6,z:11.1},{x:21.7,z:10.9},{x:21.3,z:10.2},{x:21.1,z:10.3},{x:19.6,z:7.2},{x:19.7,z:7.1},{x:19.3,z:6.4},{x:19.1,z:6.4},{x:17.6,z:3.5},{x:17.8,z:3.3},{x:17.4,z:2.7},{x:17.2,z:2.6},{x:15.9,z:0.3},{x:16.5,z:-0.0},{x:17.5,z:0.0},{x:17.6,z:0.2},{x:18.1,z:-0.0},{x:18.0,z:-0.3},{x:18.5,z:-1.1},{x:18.8,z:-1.1},{x:18.8,z:-1.7},{x:18.7,z:-1.7},{x:18.1,z:-2.6},{x:18.3,z:-2.9},{x:17.9,z:-3.1},{x:17.8,z:-2.9},{x:17.3,z:-3.0},{x:16.5,z:-3.1},{x:16.4,z:-3.3},{x:15.9,z:-3.1},{x:16.0,z:-2.8},{x:15.5,z:-1.7},{x:12.4,z:-8.0},{x:13.3,z:-8.0},{x:13.4,z:-7.8},{x:13.8,z:-8.0},{x:13.7,z:-8.3},{x:14.3,z:-9.0},{x:14.5,z:-9.0},{x:14.5,z:-9.4},{x:14.2,z:-9.4},{x:13.8,z:-10.2},{x:13.9,z:-10.5},{x:13.4,z:-10.8},{x:11.5,z:-14.6},{x:18.4,z:-18.2},{x:16.1,z:-22.9},{x:16.3,z:-23.1},{x:15.7,z:-24.2},{x:15.4,z:-24.0},{x:14.2,z:-26.3},{x:13.6,z:-27.5},{x:13.9,z:-27.7},{x:13.2,z:-29.1},{x:13.0,z:-29.0},{x:10.7,z:-32.8},{x:7.4,z:-31.2},{x:4.2,z:-29.7},{x:2.3,z:-33.4},{x:0.1,z:-32.3},{x:-2.1,z:-36.3},{x:-2.3,z:-36.7},{x:-3.2,z:-36.3},{x:-3.0,z:-35.9},{x:-6.5,z:-34.4},{x:-6.7,z:-34.7},{x:-7.5,z:-34.4},{x:-7.4,z:-33.9},{x:-7.6,z:-33.8},{x:-7.4,z:-33.4},{x:-6.6,z:-32.1},{x:-7.0,z:-31.8},{x:-7.3,z:-32.0},{x:-7.5,z:-31.4},{x:-8.2,z:-31.1},{x:-8.9,z:-30.7},{x:-9.4,z:-30.7},{x:-9.8,z:-30.2},{x:-10.6,z:-31.8},{x:-11.4,z:-31.4},{x:-10.9,z:-30.3},{x:-10.9,z:-30.1},{x:-11.3,z:-29.9},{x:-11.7,z:-30.1},{x:-11.7,z:-29.7},{x:-12.0,z:-29.6},{x:-12.1,z:-29.6},{x:-11.8,z:-29.1},{x:-14.1,z:-28.0},{x:-14.2,z:-28.0},{x:-16.3,z:-27.0},{x:-16.5,z:-27.5},{x:-16.5,z:-27.4},{x:-16.9,z:-27.3},{x:-17.1,z:-27.4},{x:-17.2,z:-27.0},{x:-17.5,z:-26.9},{x:-17.9,z:-27.1},{x:-18.2,z:-27.9},{x:-19.0,z:-27.5},{x:-18.5,z:-26.4},{x:-18.9,z:-26.1},{x:-19.2,z:-26.2},{x:-19.3,z:-25.7},{x:-20.0,z:-25.3},{x:-20.6,z:-25.0},{x:-21.1,z:-25.2},{x:-21.1,z:-24.8},{x:-22.1,z:-25.1},{x:-23.0,z:-24.6},{x:-23.3,z:-23.6},{x:-22.8,z:-22.5},{x:-25.3,z:-21.3},{x:-21.1,z:-12.9}]
export function lf11(h: H): Entry[] {
  // fits from the real placements (public/landmarks/paris/monuments.json): size/2 and height; one on a slope, one with a ring
  const mk = (sx: number, sz: number, height: number): any[] => [
    { hx: sx / 2, hz: sz / 2, height },
    h.frameFit({ hx: sx / 2, hz: sz / 2, height, grade: 1.7, gk: [0.4, 0.01, -0.02] }),
    { hx: sx / 2, hz: sz / 2, height, ring: h.rr(sx / 2, sz / 2), grade: 0.8 },
  ]
  const rot = MERRI_RING.map((p: any) => ({ x: -p.z, z: p.x }))
  const merri: any[] = [
    { hx: 25.3, hz: 36.7, height: 41, ring: MERRI_RING },
    { hx: 25.3, hz: 36.7, height: 41 },
    { hx: 36.7, hz: 25.3, height: 41, ring: rot },
    { hx: 20, hz: 30, height: 41, ring: h.rr(20, 30) },
  ]
  return [
    ['notreDameDeLorette', notreDameDeLorette, mk(32.7, 69.3, 33)],
    ['saintAlexandreNevsky', saintAlexandreNevsky, mk(27.3, 32.7, 48)],
    ['saintAmbroise', saintAmbroise, mk(38.2, 87.6, 68)],
    ['saintFrancoisXavier', saintFrancoisXavier, mk(32.5, 93.9, 46)],
    ['saintJeanMontmartre', saintJeanMontmartre, mk(28.7, 54.2, 28.5)],
    ['saintLaurent', saintLaurent, mk(48, 70.5, 53)],
    ['saintNicolasDesChamps', saintNicolasDesChamps, mk(41.3, 92.6, 40)],
    ['chapelleSalpetriere', chapelleSalpetriere, mk(73.4, 71.6, 42.4)],
    ['saintMerri', saintMerri, merri],
//@@ENTRIES
  ]
}
