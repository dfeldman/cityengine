/**
 * Piscine Thérèse et Jeanne Brulé (formerly Piscine Élisabeth), avenue Paul-Appell by the Porte d'Orléans, way/779004544,
 * opened February 2020 (Ville de Paris). A low chamfered pool hall: lidar MNS (2026-12-12) 7–8 m over the hall, a 10–11 m
 * rooflight ridge, a 4 m entrance wing on the north. Panoramax: a white base of glazing in white frames, above it a band
 * of pale green glass panels under a thin white coping; the IGN orthophoto shows a planted roof with rows of solar panels
 * on its east half. Tunable in PISCINE_BRULE.
 */
import type { MeshBuilder } from '../../../buildings.ts'
import type { Fit } from '../../fit.ts'
import { hex } from '../../kit.ts'
import { ccwEN, type P2 } from '../museums/enframe.ts'
import { cityFrame, rawRing, roofBox, tools } from './porteOrleansKit.ts'

const ORIGIN: P2 = [-432, -4353]
const HALL = rawRing(ORIGIN, [-414.7, -4338.7, -439.0, -4330.9, -449.2, -4335.8, -448.6, -4336.9, -450.1, -4337.8, -456.4, -4356.2, -455.6, -4363.2, -453.4, -4382.3, -434.2, -4388.3, -418.2, -4381.9, -405.2, -4342.0, -408.7, -4340.8])
const WING = rawRing(ORIGIN, [-414.7, -4338.7, -410.5, -4326.1, -434.7, -4318.1, -439.0, -4330.9])

export const PISCINE_BRULE = {
  BASE: 3.4, H: 7.6, COPING: 0.4, WING_H: 4.2,
  GLASS_CELL: 1.5, PANEL_CELL: 1.25,
  RIDGE: [-437, -4344, 4, 4] as number[], RIDGE_H: 2.8, // the lidar's ~8 m square 10–11 m patch: city x, z, half-sizes
  PV_ROWS: 4, PV_W: 1.7, PV_GAP: 3.2, PV_LEN: 30, PV_AT: [-420, -4362] as number[], // first row's centre
  AXIS: [0.31, 0.95] as P2, // the hall's long east wall
}

export const piscineBrule = (out: MeshBuilder, fit: Fit): void => {
  const K = PISCINE_BRULE, F = cityFrame(fit, ORIGIN, [...HALL, ...WING]), T = tools(out, F)
  const white = hex('#eef0ee'), glass = hex('#9fb2b8'), panel = hex('#a8c4b4'), roof = hex('#66704f'), pv = hex('#2e3a52')
  const hall = ccwEN(HALL)
  for (let i = 0; i < hall.length; i++) {
    const p = hall[i], q = hall[(i + 1) % hall.length]
    T.wall(p, q, 0, 0.35, white)
    T.wall(p, q, 0.35, K.BASE, glass, K.GLASS_CELL, 0.05)
    T.wall(p, q, K.BASE, K.BASE + 0.3, white)
    T.wall(p, q, K.BASE + 0.3, K.H, panel, K.PANEL_CELL, 0.09)
    T.wall(p, q, K.H, K.H + K.COPING, white)
  }
  T.cap(hall, K.H + K.COPING, roof)
  const wing = ccwEN(WING)
  for (let i = 0; i < wing.length; i++) {
    const p = wing[i], q = wing[(i + 1) % wing.length]
    T.wall(p, q, 0, K.WING_H - 0.5, glass, K.GLASS_CELL, 0.05)
    T.wall(p, q, K.WING_H - 0.5, K.WING_H, white)
  }
  T.cap(wing, K.WING_H, white)
  const top = K.H + K.COPING
  const [rx, rz, ra, rb] = K.RIDGE
  roofBox(T, [rx - ORIGIN[0], rz - ORIGIN[1]], K.AXIS, ra, rb, top, top + K.RIDGE_H, glass, white)
  const [ux, uz] = K.AXIS, across: P2 = [uz, -ux]
  for (let r = 0; r < K.PV_ROWS; r++) {
    const c: P2 = [K.PV_AT[0] - ORIGIN[0] - across[0] * r * K.PV_GAP, K.PV_AT[1] - ORIGIN[1] - across[1] * r * K.PV_GAP]
    roofBox(T, c, K.AXIS, K.PV_LEN / 2, K.PV_W / 2, top, top + 0.35, hex('#5a6170'), pv)
  }
}
