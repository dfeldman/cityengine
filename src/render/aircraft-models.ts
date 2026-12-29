/**
 * The aircraft (render/aircraft.ts): an airliner, a helicopter and its rotor, a float plane and its propeller, and a
 * hot-air balloon. All face +z, wheels/skids/floats/basket at y = 0 unless said otherwise, in metres.
 *
 * Pale paint is tagged `metal`: an untagged pale face is read by the shader as dressed stone and gets ashlar
 * courses (a white airliner in limestone blocks). BODY faces take the instance's colour — the livery.
 */
import { MeshBuilder } from './buildings.ts'
import { surfaceTag } from './cartoon-material.ts'
import { BODY, box, EMIT, FIXED, lathe, tube } from './models.ts'

type Rgb = [number, number, number]
const METAL = surfaceTag('metal')
const GLASS = surfaceTag('glass')
const WHITE: Rgb = [0.93, 0.94, 0.96]
const GREY: Rgb = [0.55, 0.57, 0.62]
const DARK: Rgb = [0.1, 0.11, 0.13]
const WINDOW: Rgb = [0.12, 0.16, 0.22]

/** the navigation lights, which are what you see of any of these at night: red to port, green to starboard */
function navLights(out: MeshBuilder, span: number, y: number, z: number, s: number): void {
  box(out, -span, y, z, s, s, s, [1.0, 0.15, 0.12], EMIT)
  box(out, span, y, z, s, s, s, [0.15, 1.0, 0.3], EMIT)
}

/** A narrow-body airliner, ~38 m long and ~35 m across: round fuselage, swept wings, two engines, a coloured fin. */
export function airliner(out: MeshBuilder): void {
  // fuselage along z, nose at +19, tail cone rising a little
  tube(out, [[0, 0, 19.2], [0, 0, 18.4], [0, 0.1, 16.6], [0, 0, 13], [0, 0, -10], [0, 0.4, -15], [0, 1.1, -18.6]],
    [0.05, 1.1, 1.85, 2.0, 2.0, 1.4, 0.25], 10, WHITE, METAL)
  // the cockpit glazing and a belly stripe in the livery
  box(out, 0, 0.75, 16.9, 0.95, 0.32, 0.7, WINDOW, GLASS)
  box(out, 0, -1.05, 1, 1.7, 0.5, 13, [0.5, 0.5, 0.5], BODY)
  // swept wings (each a short run of boxes stepping back toward the tip)
  for (const s of [-1, 1]) {
    for (let k = 0; k < 4; k++) {
      const x = s * (3.2 + k * 3.4), z = 2.2 - k * 1.55, c = 3.0 - k * 0.45
      box(out, x, -0.55 + k * 0.12, z, 1.75, 0.2, c, WHITE, METAL)
    }
    box(out, s * 16.8, 0.4, -3.6, 0.12, 0.9, 0.7, [0.5, 0.5, 0.5], BODY)            // winglet
    tube(out, [[s * 5.8, -1.45, 5.2], [s * 5.8, -1.45, 1.6]], [0.95, 0.85], 8, GREY, METAL)   // engine
    box(out, s * 6.2, -0.3, -14.6, 3.0, 0.15, 1.2, WHITE, METAL)                  // tailplane
  }
  box(out, 0, 3.6, -16.2, 0.18, 3.0, 1.9, [0.5, 0.5, 0.5], BODY)                   // the fin, in the livery
  navLights(out, 16.9, -0.1, -3.4, 0.22)
  box(out, 0, 6.5, -17.6, 0.2, 0.2, 0.2, [1, 1, 1], EMIT)
}

/** A light utility helicopter (~12 m with the boom): glazed nose, cabin, boom, fin, skids. The rotor is separate. */
export function helicopter(out: MeshBuilder): void {
  tube(out, [[0, 1.45, 2.4], [0, 1.4, 2.05], [0, 1.5, 1.0], [0, 1.6, -0.6], [0, 1.85, -1.6], [0, 2.0, -2.2]],
    [0.05, 0.7, 1.0, 1.05, 0.7, 0.35], 9, [0.5, 0.5, 0.5], BODY)
  box(out, 0, 1.6, 1.55, 0.82, 0.5, 0.55, WINDOW, GLASS)                        // the bubble's glazing
  box(out, 0, 2.55, -0.3, 0.45, 0.3, 0.9, GREY, METAL)                          // engine fairing over the cabin
  tube(out, [[0, 2.0, -2.0], [0, 2.15, -6.6]], [0.3, 0.14], 6, [0.5, 0.5, 0.5], BODY)   // tail boom
  box(out, 0, 2.75, -6.5, 0.07, 0.7, 0.4, [0.5, 0.5, 0.5], BODY)                // fin
  box(out, 0, 2.15, -5.6, 1.0, 0.05, 0.25, DARK, FIXED)                         // stabiliser
  box(out, 0.2, 2.6, -6.75, 0.03, 0.55, 0.12, DARK, FIXED)                      // tail rotor (a blur)
  for (const s of [-1, 1]) {
    box(out, s * 0.95, 0.05, 0.2, 0.06, 0.05, 1.6, DARK, FIXED)                 // skid
    box(out, s * 0.75, 0.45, 0.9, 0.04, 0.42, 0.04, DARK, FIXED)                // cross tubes
    box(out, s * 0.75, 0.45, -0.6, 0.04, 0.42, 0.04, DARK, FIXED)
  }
  box(out, 0, 2.85, 0, 0.12, 0.15, 0.12, DARK, FIXED)                           // mast
  navLights(out, 1.05, 1.5, 0.2, 0.08)
  box(out, 0, 2.95, -6.9, 0.1, 0.1, 0.1, [1, 0.2, 0.15], EMIT)                  // the anti-collision beacon
}

/** Two crossed blades (~10.5 m across) about the y axis at y = 0; the helicopter places it on the mast and spins it. */
export function rotor(out: MeshBuilder, r = 5.3): void {
  box(out, 0, 0, 0, r, 0.03, 0.17, DARK, FIXED)
  box(out, 0, 0, 0, 0.17, 0.03, r, DARK, FIXED)
}

/** A float plane (a Beaver-like single prop, ~10 m long, 15 m span): high wing, struts, two floats. Prop separate. */
export function floatPlane(out: MeshBuilder): void { highWingPlane(out, true) }

/** the light plane's fuselage centre over its wheels: the propeller hub (render/aircraft.ts LIGHT_PROP_Y) */
export const LIGHT_PLANE_Y = 1.25

/** A light plane (a Cessna-like high-wing single, ~8 m long, 11 m span) on fixed wheels. Prop separate. */
export function lightPlane(out: MeshBuilder): void { highWingPlane(out, false) }

function highWingPlane(out: MeshBuilder, floats: boolean): void {
  const y = floats ? 2.3 : LIGHT_PLANE_Y                                   // the fuselage's centre over keels / wheels
  const k = floats ? 1 : 0.78                                              // the light plane is smaller
  tube(out, [[0, y, 4.0 * k], [0, y, 3.3 * k], [0, y + 0.15, 1.6 * k], [0, y + 0.1, -1.5 * k], [0, y + 0.4, -5.6 * k]],
    [0.55, 0.7, 0.8, 0.7, 0.18].map((r) => r * k), 8, [0.5, 0.5, 0.5], BODY)
  box(out, 0, y + 0.55 * k, 2.0 * k, 0.66 * k, 0.25 * k, 0.5 * k, WINDOW, GLASS)       // windscreen
  for (const s of [-1, 1]) box(out, s * 0.72 * k, y + 0.35 * k, 0.6 * k, 0.02, 0.25 * k, 0.9 * k, WINDOW, GLASS)
  box(out, 0, y + 0.95 * k, 1.0 * k, 7.4 * k, 0.12, 0.95 * k, WHITE, METAL)            // the high wing
  box(out, 0, y + 0.6 * k, -5.2 * k, 2.4 * k, 0.08, 0.6 * k, WHITE, METAL)             // tailplane
  box(out, 0, y + 1.2 * k, -5.2 * k, 0.07, 0.85 * k, 0.55 * k, [0.5, 0.5, 0.5], BODY)  // fin
  for (const s of [-1, 1]) {
    box(out, s * 1.9 * k, y + 0.35 * k, 1.0 * k, 1.2 * k, 0.04, 0.05, DARK, FIXED)     // wing strut (simplified, flat)
    if (floats) {
      tube(out, [[s * 1.35, 0.35, 4.3], [s * 1.35, 0.4, 3.6], [s * 1.35, 0.5, 0], [s * 1.35, 0.55, -3.4]],
        [0.08, 0.34, 0.4, 0.12], 7, WHITE, METAL)                                  // float
      box(out, s * 0.75, 1.2, 1.6, 0.6, 0.04, 0.04, DARK, FIXED)                   // float struts
      box(out, s * 0.75, 1.2, -1.0, 0.6, 0.04, 0.04, DARK, FIXED)
      box(out, s * 1.2, 1.2, 1.6, 0.04, 0.6, 0.04, DARK, FIXED)
      box(out, s * 1.2, 1.2, -1.0, 0.04, 0.6, 0.04, DARK, FIXED)
    } else {
      box(out, s * 0.75, 0.6, 0.2, 0.5, 0.04, 0.05, DARK, FIXED)                   // main gear leg (spring steel)
      box(out, s * 1.2, 0.27, 0.2, 0.07, 0.27, 0.13, DARK, FIXED)                  // main wheel
    }
  }
  if (!floats) {
    box(out, 0, 0.55, 2.6, 0.04, 0.45, 0.04, DARK, FIXED)                          // nose leg
    box(out, 0, 0.22, 2.6, 0.06, 0.22, 0.11, DARK, FIXED)                          // nose wheel
  }
  box(out, 0, y, 4.05 * k, 0.18, 0.18, 0.15, DARK, FIXED)                          // spinner
  navLights(out, 7.4 * k, y + 0.95 * k, 1.0 * k, 0.08)
}

/**
 * A rigid airship like LTA Research's Pathfinder 1 out of Moffett Field (~124 m long, ~20 m across): a long silver
 * hull, four fins at the tail, a small gondola under the front third. Centred on the hull's axis.
 */
export function airship(out: MeshBuilder): void {
  const L = 62, R = 10
  const zs = [1, 0.97, 0.88, 0.7, 0.4, 0, -0.4, -0.7, -0.88, -0.97, -1]
  const prof = (u: number): number => {              // a blunt nose, the widest point well forward, a long taper
    const t = (1 - u) / 2                            // 0 at the nose, 1 at the tail
    return R * Math.max(0.04, Math.sqrt(Math.max(0, 1 - ((t - 0.38) / (t < 0.38 ? 0.38 : 0.62)) ** 2)))
  }
  tube(out, zs.map((u) => [0, 0, u * L] as [number, number, number]), zs.map(prof), 16, [0.82, 0.84, 0.87], METAL)
  // a dark band of the livery round the nose, and the fins
  tube(out, [[0, 0, 0.72 * L], [0, 0, 0.6 * L]], [prof(0.72) + 0.12, prof(0.6) + 0.12], 16, [0.5, 0.5, 0.5], BODY)
  for (const [c, d] of [[1, 0], [-1, 0], [0, 1], [0, -1]]) {        // four fins (a + from far off reads the same as its X)
    box(out, c * (R * 0.45 + 3.2), d * (R * 0.45 + 3.2), -0.8 * L, c ? 3.4 : 0.15, d ? 3.4 : 0.15, 6, [0.5, 0.5, 0.5], BODY)
  }
  box(out, 0, -R - 1.2, 0.3 * L, 1.6, 1.3, 6.5, [0.75, 0.77, 0.8], METAL)              // gondola
  box(out, 0, -R - 1.3, 0.3 * L + 5.5, 1.5, 0.6, 1.2, WINDOW, GLASS)
  box(out, 0, -R - 2.6, 0.3 * L, 0.3, 0.3, 0.3, [1, 0.2, 0.15], EMIT)                  // beacon
}
/** A two-bladed propeller about the z axis at the origin (~2.6 m), turned by the caller. */
export function propeller(out: MeshBuilder): void {
  box(out, 0, 0, 0, 1.3, 0.1, 0.03, DARK, FIXED)
}

/**
 * A hot-air balloon, ~18 m across and ~22 m from basket floor to crown: the envelope in horizontal bands, alternately
 * the livery (BODY) and two fixed colours, then the throat, the cables and a wicker basket. Basket floor at y = 0.
 */
export function hotAirBalloon(out: MeshBuilder, a: Rgb = [0.95, 0.82, 0.18], b: Rgb = [0.96, 0.95, 0.92]): void {
  // a profile of (radius, height) from the throat to the crown: an inverted teardrop
  const prof: [number, number][] = [[1.6, 6.5], [3.6, 8.2], [6.2, 10.6], [8.3, 13.6], [9.1, 16.2], [8.9, 18.6], [7.6, 21.0],
    [5.2, 23.0], [2.3, 24.2], [0, 24.5]]
  const bands: [Rgb, number][] = [[a, FIXED], [[0.5, 0.5, 0.5], BODY], [b, METAL], [[0.5, 0.5, 0.5], BODY], [a, FIXED],
    [[0.5, 0.5, 0.5], BODY], [b, METAL], [[0.5, 0.5, 0.5], BODY], [a, FIXED]]
  for (let k = 0; k < prof.length - 1; k++) {
    const [c, tag] = bands[k % bands.length]
    lathe(out, 0, 0, [prof[k], prof[k + 1]], 14, c, tag)
  }
  // cables from the throat to the basket's corners
  for (const [sx, sz] of [[1, 1], [1, -1], [-1, 1], [-1, -1]]) {
    tube(out, [[sx * 0.62, 1.1, sz * 0.62], [sx * 1.15, 6.5, sz * 1.15]], 0.025, 3, DARK, FIXED)
  }
  box(out, 0, 0.55, 0, 0.65, 0.55, 0.65, [0.55, 0.38, 0.2], FIXED)               // the wicker basket
  box(out, 0, 1.6, 0, 0.3, 0.2, 0.3, [1.0, 0.65, 0.25], EMIT)                    // burner (glows a little)
}

// ---- flying birds (render/aircraft.ts flocks) ----
/**
 * A goose or duck in flight, ~0.9 m beak to tail, centred on the shoulders, facing +z. The body takes the instance
 * colour (greylag grey-brown, Canada brown, mallard); neck and head are dark, the beak orange. The wings are
 * separate meshes (`flyingWing`) so they can flap.
 */
export function flyingBird(out: MeshBuilder): void {
  tube(out, [[0, -0.02, 0.18], [0, 0, 0.05], [0, 0.01, -0.2], [0, 0.03, -0.42], [0, 0.05, -0.52]],
    [0.08, 0.13, 0.13, 0.08, 0.02], 7, [0.5, 0.5, 0.5], BODY)
  tube(out, [[0, 0, 0.14], [0, 0.03, 0.32], [0, 0.05, 0.42]], [0.06, 0.045, 0.045], 6, DARK, FIXED)   // neck
  box(out, 0, 0.055, 0.46, 0.045, 0.045, 0.06, DARK, FIXED)                                      // head
  box(out, 0, 0.045, 0.54, 0.02, 0.018, 0.04, [0.95, 0.55, 0.15], FIXED)                         // beak
  box(out, 0, -0.03, -0.5, 0.06, 0.012, 0.07, DARK, FIXED)                                       // tail
}

/** One wing, root at the shoulder (x = 0) reaching to x = s × 0.8: an inner and an outer panel with dark primaries. */
export function flyingWing(out: MeshBuilder, s: 1 | -1): void {
  box(out, s * 0.2, 0, -0.02, 0.2, 0.018, 0.13, [0.5, 0.5, 0.5], BODY)
  box(out, s * 0.52, 0, -0.06, 0.13, 0.014, 0.1, [0.5, 0.5, 0.5], BODY)
  box(out, s * 0.74, 0, -0.09, 0.09, 0.012, 0.075, DARK, FIXED)
}
