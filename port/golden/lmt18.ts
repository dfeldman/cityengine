// lmT18: Paris long-tail builders (port/geo/landmarks/paris_lmt18*.hpp). Rows: key -> [fn, fit set]; set 'F3' = F3(30, 25, 25), 'T4L:hx,hz,h' = T4L(hx, hz, h).
import { collegeDesBernardins } from '../../src/render/landmarks/paris/audit/bernardins.ts'
//@@IMPORTS

export const LT18: Record<string, [Function, string]> = {
  collegeDesBernardins: [collegeDesBernardins, 'F3'],
//@@ROWS
}
