/**
 * Cuts every way at the nodes it shares with another, gives each piece its width, pavement and surface, opens trails, and keeps
 * the largest connected net (and the islands a ferry reaches).
 *
 * Takes: authored, streets, proj, streetRegion.
 * Leaves: edges, kept.
 */
import { haversine } from '../../../../src/city/geo.ts'
import { largestComponent } from '../../../../src/city/graph.ts'
import { type PackedEdge, packPoints, unpackPoints } from '../../../../src/city/package.ts'
import { mainCarriageway, pavementFor } from '../../../../src/city/pavement.ts'
import { region } from '../../../../src/city/region.ts'
import { zonesAt } from '../../../../src/map/zones.ts'
import { footBridgeLinks } from '../../../../tools/bridges.ts'
import { loadZones } from '../hand-files.ts'
import { named } from '../named.ts'
import { PAVE_STREETS, isFoot, pavementForNA, surfaceOf, wayTags, widthOf, widthOfNA } from '../street-tags.ts'
import type { Given, State } from './state.ts'

export function pass(s: State, given: Given): void {
  const { spec, params, fixes } = given
  // streets that are cobbled though OSM does not say so: named one by one, and roads whose names begin like this
  const cobbled = new Set((fixes<{ maps: string[]; names: string[] }[]>('cobbled-streets') ?? []).filter((c) => c.maps.includes(spec.id)).flatMap((c) => c.names))
  const quayRoads = named(params['cobbled-service-roads']), stairStreet = named(params['streets-of-stairs'])
  // ---- streets: split every way at every node shared with another way
  const useCount = new Map<number, number>()
  for (const w of s.streets) for (const n of w.nodes) useCount.set(n, (useCount.get(n) ?? 0) + 1)

  s.edges = []
  let edgeId = 1
  for (const w of s.streets) {
    if (!w.geometry || w.geometry.length < 2) continue
    let startIdx = 0
    let last: PackedEdge | null = null
    for (let i = 1; i < w.nodes.length; i++) {
      const isJunction = (useCount.get(w.nodes[i]) ?? 0) > 1
      const isEnd = i === w.nodes.length - 1
      if (!isJunction && !isEnd) continue
      const geom = w.geometry.slice(startIdx, i + 1)
      let emitted = false
      if (geom.length >= 2) {
        const pts = geom.map((g) => s.proj.toLocal(g))
        let len = 0
        for (let k = 1; k < geom.length; k++) len += haversine(geom[k - 1], geom[k])
        if (len > 0.5) {
          const kerbToKerb = s.streetRegion.streetWidth === 'carriageway'
          const corridor = kerbToKerb ? widthOfNA(w.tags) : widthOf(w.tags, stairStreet)
          const foot = isFoot(w.tags)
          // mapped separately (`sidewalk=separate`, or its lanes counted): the tagged width is the carriageway —
          // the Pont Notre-Dame's two lanes came out as one 2.8 m lane between 4 m pavements
          // …but only when the width IS the carriageway's, from its lanes or its own width: without them the
          // class default is a whole corridor, and the Champs-Élysées' contre-allées spread over their pavements
          const measured = w.tags.width !== undefined || w.tags.lanes !== undefined
          const separate = measured && (/^(separate|no|none)$/.test(w.tags.sidewalk ?? '') || w.tags['sidewalk:both'] === 'separate')
          // (no pavement beside a freeway: the Bay Bridge's approaches had 3.8 m of paving each side, and people on it)
          const freeway = w.tags.highway === 'motorway' || w.tags.highway === 'motorway_link'
          // a main road whose lanes or width are TAGGED: that is its carriageway, never a corridor to take pavements from
          const main = !kerbToKerb && !foot && !freeway && !separate && measured ? mainCarriageway(w.tags, corridor) : null
          const walk = foot || freeway ? 0 : kerbToKerb ? pavementForNA(corridor) : separate ? 0.6 : main !== null ? pavementFor(main) : pavementFor(corridor)
          s.edges.push({
            id: edgeId++, a: w.nodes[startIdx], b: w.nodes[i],
            // (a stairway's own count, ramp and stone: render/stairs.ts lays Montmartre's long low stone flights and their
            //  cobbled side ramps from them — owner, 2026-12-07, Sacré-Cœur's stairs drawn as uniform grey concrete)
            ...(w.tags.highway === 'steps' ? {
              // (the pitch, not the count: a way is split into edges at its junctions, and each piece keeps the way's spacing)
              stepPitch: Number(w.tags.step_count) > 0 ? +(w.geometry.map((g) => s.proj.toLocal(g)).reduce((L, q, k, a) => k ? L + Math.hypot(q.x - a[k - 1].x, q.z - a[k - 1].z) : 0, 0) / Number(w.tags.step_count)).toFixed(3) : undefined,
              sideRamp: [w.tags.ramp, w.tags['ramp:bicycle'], w.tags['ramp:stroller']].includes('yes') ? true as const : undefined,
              stoneSteps: /^(paving_stones|sett|cobblestone|unhewn_cobblestone|stone|granite)$/.test(w.tags.surface ?? '') ? true as const : undefined,
            } : {}),
            // (the river city's lower quays, the "Port de …" roads along the river, are cobbled whatever OSM says — owner, 2026-10-30,
            //  at the Port de Javel: "this road is actually cobblestone which may not be reflected in OSM")
            // (and a the river city STREET OSM gives as paving_stones — Montorgueil, Vendôme, the Marais's pedestrian lanes — is laid in
            //  pavés, not the concrete the generic table gives it, which a carriageway then drew as asphalt; owner, 2026-11-06.
            //  Footways keep concrete: there it is the pavement's slabs.)
            points: packPoints(pts), surface: (cobbled.has(w.tags.name ?? '') || ((w.tags.highway === 'service' && quayRoads(w.tags.name) && /^(|paving_stones|concrete|sett|cobblestone)$/.test(w.tags.surface ?? '')) ||
              (params['paving-stones-are-setts'] && w.tags.surface === 'paving_stones' && PAVE_STREETS.has(w.tags.highway)))) ? 'cobblestone' : surfaceOf(w.tags),
            // the carriageway is the corridor less its two pavements, never narrower than a single lane —
            // or, where the region measures kerb to kerb, the width itself
            width: main ?? (foot || kerbToKerb || separate || freeway ? corridor : Math.max(2.8, corridor - 2 * walk)),
            walk,
            // (what the old rule gave: `fitMainRoads` never narrows below it, and drops the field)
            ...(main !== null ? { mainOld: Math.max(2.8, corridor - 2 * pavementFor(corridor)), mainOldWalk: pavementFor(corridor) } : {}),
            name: w.tags.name, foot,
            // OSM marks these itself, which is far better than guessing from where two ways overlap
            crossing: w.tags.footway === 'crossing' || w.tags.path === 'crossing'
              || w.tags.crossing !== undefined || w.tags.highway === 'crossing' || undefined,
            ...wayTags(w.tags),
            // (its own heights, at its nodes: the bake puts more points along long ways later, so they are kept with
            // where they are, and laid along every point at the end — tools/deck-conform.ts)
            ...({ _way: w.id } as {}),
            ...(w.tags['sr:authored'] ? { authored: true, _y: pts.map((p, k) => [p.x, p.z, s.authored.y.get(w.nodes[startIdx + k]) ?? 0]) } : {}),
          })
          last = s.edges[s.edges.length - 1]
          emitted = true
        }
      }
      /*
       * …and a piece under half a metre at the END of a way is folded BACK into the one before: there is no
       * next one. Rue de l'Archevêché's last 0.3 m, from the footway crossing to the node the Pont de
       * l'Archevêché starts from, was lost that way, and the bridge was a dead end (BUGS.md #9).
       */
      if (!emitted && isEnd && last && i > startIdx) {
        const pts = unpackPoints(last.points)
        pts.push(s.proj.toLocal(w.geometry[i]))
        last.points = packPoints(pts)
        last.b = w.nodes[i]
      }
      /*
       * A piece under half a metre is not dropped but folded into the next one: dropping it cut the graph.
       * The Pavillon du Roi's arch ends 0.4 m before the junction where Rue de Birague runs on into the Place
       * des Vosges, and without that 0.4 m the arch was a dead-end stub the ride graph pruned away.
       */
      if (emitted || isEnd) startIdx = i
    }
  }

  // ---- keep only the largest connected component: an island of three streets the rider can never
  // reach is worse than not having it, because it appears on the map and cannot be ridden to.
  /*
   * TRAILS a bike rides (owner, 2026-10-02: "there should be a trail to the baths"): in a zone with `trails: 'bike'`,
   * a footway, path or track with a riding surface (not steps, not sand) joins the bike network.
   */
  {
    const trailZones = loadZones(spec, (lat, lon) => s.proj.toLocal({ lat, lon })).filter((zn) => zn.props.trails === 'bike')
    let n = 0
    if (trailZones.length) for (const e of s.edges) {
      // (a bridge rides whatever its deck is: the Pont Suspendu's is timber)
      if (!/^(footway|path|track|bridleway)$/.test(e.kind ?? '') || (!e.bridge && /^(sand|mud|grass|rock|stone|wood)$/.test(e.surface ?? ''))) continue
      const pts = unpackPoints(e.points)
      const mid = pts[Math.floor(pts.length / 2)]
      if (trailZones.some((zn) => zonesAt([zn], mid.x, mid.z).length > 0)) { e.trail = true; n++ }
    }
    if (n) console.log(`  ${n} trails opened to bikes (zones with trails: 'bike')`)
    if (region(spec.region).rideFootBridges) {
      const ids = footBridgeLinks(s.edges)
      for (const e of s.edges) if (ids.has(e.id)) e.trail = true
      console.log(`  ${ids.size} ways of foot bridges (named, or unnamed over a motorway) opened to bikes`)
    }
  }
  // (and the islands a ferry serves: their paths are kept though no street reaches them — region `ferryIslands`)
  const ferryIslands = (region(spec.region ?? spec.id).ferryIslands ?? []).map((k) => ({ ...s.proj.toLocal({ lat: k.lat, lon: k.lon }), r: k.radius }))
  s.kept = largestComponent(s.edges, ferryIslands.length ? (e) => unpackPoints(e.points).some((p) => ferryIslands.some((k) => Math.hypot(p.x - k.x, p.z - k.z) < k.r)) : undefined)
  console.log(`  ${s.edges.length} edges → ${s.kept.length} in the largest connected network`)
  if (ferryIslands.length) {
    const near = (e: (typeof s.edges)[number]): boolean => unpackPoints(e.points).some((p) => ferryIslands.some((k) => Math.hypot(p.x - k.x, p.z - k.z) < k.r))
    console.log(`  ferry islands: ${s.edges.filter(near).length} edges near them, ${s.kept.filter(near).length} kept`)
  }
}
