/**
 * The ride itself: a city, a rider on it, a camera behind them and a HUD.
 *
 * Standalone the controls are the keyboard; on Dandyhorse the same `Controls` interface is backed by the
 * platform session and nothing else here changes. See INTEGRATION.md.
 */
import { installStaticCull } from './render/static-cull.ts'
import { setHandOrigin } from './city/hand-looks.ts'
import { CourtPlayers } from './sim/players.ts'
import { setSignPlates } from './render/sign-plates.ts'
import { Color4 } from '@babylonjs/core/Maths/math.color'
import { Engine } from '@babylonjs/core/Engines/engine'
import { FreeCamera } from '@babylonjs/core/Cameras/freeCamera'
import { Scene } from '@babylonjs/core/scene'
import { Vector3 } from '@babylonjs/core/Maths/math.vector'
import { Ray } from '@babylonjs/core/Culling/ray'
import '@babylonjs/core/Materials/standardMaterial'
import { setTimeOfDay, setWeather, type TimeOfDay, type Weather } from './render/facade-material.ts'
import { Rain } from './render/rain.ts'
import { DebugPanel, LookPad, OrbitLook, copyText } from './ui/debug.ts'
import { Projection } from './city/geo.ts'
import { GUIMARD_EDICULES, guimardTest } from './render/paris/guimard-sites.ts'
import { railGapTest } from './render/paris/rail-gaps.ts'
import { RED_WALLACE } from './render/paris/wallace.ts'
import { loadLooks } from './city/appearance.ts'
import { parseLatLon } from './ui/goto.ts'
import { decodeGeo, encodeGeo, regionAt } from './ui/geocode.ts'
import { asMassing, fringeLayer, massing, midRoads } from './render/fringe.ts'
import { terraceGroundStats, terracesLayer } from './render/terraces.ts'
import { MID, VIEW, setGroundStride, setRings, setBuildBudget } from './render/city.ts'
import { keyed, touchScreen } from './ui/touch.ts'
import { Inspector } from './ui/inspector.ts'
import { flagPoles, flagsLayer } from './render/flags.ts'
import { cliffsLayer } from './render/cliffs.ts'
import { MemoryTiles, TILE, tileKey, type CityIndex, type TileData } from './city/tiles.ts'
import { nearLevel, Terrain } from './city/terrain.ts'
import { tilePreparer } from './render/prepare.ts'
import { ParkMap } from './city/park-area.ts'
import { plog } from './profile.ts'
import { quaysLayer } from './render/quays.ts'
import { LoadingScreen, closeWelcome, welcomeOpen, welcomeScreen } from './ui/loading.ts'
import { TravelCard } from './ui/travel.ts'
import { stationsFor, metroName, fareFrom, destinations, type Station } from './game/stations.ts'
import { LandmarkCard, loadLandmarkNotes, noteKey, type LandmarkInfo } from './ui/landmark-card.ts'
import { Plants } from './render/plants.ts'
import { roundaboutMonuments } from './render/paris/roundabout-monuments.ts'
import { RIDE_OVERRIDES } from './city/overrides.ts'
import { quickMarksLayer } from './render/quickmarks.ts'
import { setIslandRings, trafficIslandsLayer } from './render/traffic-islands.ts'
import { postersLayer } from './render/posters.ts'
import { Fountains, fountainManifest, wallaceLayer } from './render/fountains.ts'
import { bridgeStructuresLayer, PARIS_BRIDGES, STEEL_OVER_WATER } from './render/bridge-structures.ts'
import { passagesLayer } from './render/passages.ts'
import { arcadesLayer } from './render/arcades.ts'
import { parisHousesLayer } from './render/paris-houses.ts'
import { boatsLayer, type LocalHandBoat } from './render/boats.ts'
import { RiverTraffic, riverLine } from './render/river-traffic.ts'
import { regionKit } from './render/region-kits.ts'
import { metroSignsLayer } from './render/metrosigns.ts'
import { PathMap } from './render/pathmap.ts'
import { region } from './city/region.ts'
import { GRADE, GRADE_NO_AO } from './render/grade.ts'
import { postStack } from './render/post.ts'
import { City, setupGroundLayers, BRIDGE_CROWN_REACH } from './render/city.ts'
import { FarMassing, FAR_FOG } from './render/far-massing.ts'
import { Crowd, crowdChairs, crowdLook, crowdPrams, crowdSkaters } from './sim/crowd.ts'
import { Life } from './render/life.ts'
import { OverheadLines } from './render/overhead.ts'
import { streetRailsLayer } from './render/street-rails.ts'
import { stairsLayer } from './render/stairs.ts'
import { SF_STAIRWAYS } from './render/landmarks/sf/stairways.ts'
import { THREE_GEMS_EYE } from './render/landmarks/sf/de-young-garden.ts'
import { SF_TUNNELS } from './render/landmarks/sf/tunnels.ts'
import { FAR_SKYLINE } from './render/landmarks/sf/far-clusters.ts'

/**
 * Far landmarks added at load rather than baked into the index (no rebake for a far stand-in): the tall places across
 * the bay from San Francisco (render/landmarks/sf/far-clusters.ts). One a future bake already carries, by name, is skipped.
 */
function withRuntimeSkyline(pkg: { region?: string; origin: { lat: number; lon: number }; skyline?: CityPackage['skyline'] }, sea: number): CityPackage['skyline'] {
  const have = pkg.skyline ?? []
  if (pkg.region !== 'san-francisco') return have
  const proj = new Projection(pkg.origin)
  return [...have, ...FAR_SKYLINE.filter((o) => !have.some((s) => s.name === o.name)).map((o) => {
    const p = proj.toLocal(o)
    return { name: o.name, x: p.x, z: p.z, procedural: o.procedural, heightM: o.heightM, baseY: sea + o.ground, boost: o.boost, hazeMax: o.hazeMax }
  })]
}
import { SF_BRIDGE_DECKS, BAY_CROSSINGS, GONDOLA_NAME, GONDOLA_TRACK, LIFT_NAME } from './city/sf/bridges.ts'
/** seconds a ride in one of Salesforce Park's lifts takes */
/** how long a frame spends placing queued landmarks (render/landmarks.ts `drain`; at least one a frame) */
const LANDMARK_PLACE_MS = 4
/*
 * THE LOADING SCREEN WAITS FOR START-UP'S WORK (owner, 2026-12-09: "the first 60 seconds after load being very slow creates a
 * perception of slower speed"). It used to go after four seconds at most, and the next ~45 s ran at 11–19 fps while the landmarks
 * were placed (~12 ms a frame), the pedestrian groups built (~4 ms) and, in Paris, the near tiles (~10 ms). Now it stays until the
 * tiles in hand are built and none are on their way, no landmark is queued and every group of people is built — START_STEADY_FRAMES
 * frames running — or START_HOLD_MS at most; under it the rider is held and the landmarks and tile builds get bigger slices, since
 * nobody is watching the frame rate. `?starthold=0` brings back the old four seconds.
 */
const START_HOLD = new URLSearchParams(location.search).get('starthold') !== '0'
const START_HOLD_MS = 30_000, START_STEADY_FRAMES = 20, START_PLACE_MS = 25, START_BUILD_X = 3
const LIFT_SECONDS = 6
import { BridgeDecks, placement, toWorld } from './city/bridge-decks.ts'
import { Sky } from './render/sky.ts'
import { Landmarks, landmarkManifest, packedIds, setKeepGeometry } from './render/landmarks.ts'
import { Statues, statueManifest } from './render/statues.ts'
import { Vases } from './render/vases.ts'
import { Traffic, laneOf, onEdge, type Body, type RiderNow, type Vehicle } from './sim/traffic.ts'
import { Signals } from './sim/signals.ts'
import { RoadSigns } from './render/road-signs.ts'
import { StreetMosaics, MOSAICS_OFF } from './render/street-mosaics.ts'
import { SignalLamps } from './render/lamps.ts'
import { ATE_LINES, PARIS_ATE_LINES, DEFAULTS as DELIVERY_DEFAULTS, Delivery, rate, type DeliveryEvent, type Job, type Source, type Stop } from './game/delivery.ts'
import { DeliveryCard } from './ui/delivery-card.ts'
import { Tunnels } from './render/tunnels.ts'
import { Beacon } from './render/beacon.ts'
import { SIZE, boxOf, overlap, segmentHits } from './sim/collide.ts'
import { inRing } from './map/zones.ts'
import { BakedCrowd, cityClothes, peopleLights, wardrobeFor } from './render/crowd-baked.ts'
import { DogWalks } from './render/dog-walks.ts'
import { HERDS, Zoo } from './render/zoo.ts'
import { Birds } from './render/birds.ts'
import { Aircraft } from './render/aircraft.ts'
import { EiffelNight } from './render/paris/eiffel-night.ts'
import { Critters } from './render/critters.ts'
import { waterLookup } from './render/watermask.ts'
import { CableRiders } from './render/cable-riders.ts'
import { CafeDiners } from './render/cafe-diners.ts'
import { StreetEntertainers } from './render/street-entertainers.ts'
import { Buskers } from './render/buskers.ts'
import { SHARES_NONE, SHARES_PARIS, SHARES_SF } from './sim/two-wheelers.ts'
import { FerrisWheel, ROUE_DE_PARIS, SKYSTAR } from './render/sf/ferris.ts'
import { Balloon, BALLON_DE_PARIS, Rides, VASQUE, type Ride as BoardRide } from './render/paris/balloons.ts'
import { PARIS_OBSERVE, type ObservePoint } from './game/observe-points.ts'
import { PLAYER_SPOT } from './render/sf/trains.ts'
import { normalizeSpec, randomSpec } from 'avatarkit'
import { Rider } from './render/rider.ts'
import { Signs, setTextScale, type SignedJunction } from './render/signs.ts'
import { GPU_PER_TILE_MB, HEAP_PER_TILE_MB, HIGH_DPR, TIERS, type Tier } from './tier.ts'
import { MODES, type GameMode } from './modes.ts'
import SF_KITCHENS from './city/sf/restaurants.json'
import PARIS_KITCHENS from './city/paris/restaurants.json'
import SF_SLOW_STREETS from './city/sf/slow-streets.json'
import { Energy } from './sim/energy.ts'
import { capTextures } from './render/texture-cap.ts'
import { Vegetation, foliageLights } from './render/vegetation.ts'
import { updateCartoonEye } from './render/cartoon-material.ts'
import { DAYLIGHT, setFacadeDetail, setWeathering, updateEye } from './render/facade-material.ts'
import { setShopRegion, shopRegionOf, updateShopFronts } from './render/shop-interiors.ts'
import { setRoadDetail } from './render/road-material.ts'
import { setLitter, setLitterPlace } from './render/litter-glsl.ts'
import { updateLeafMap } from './render/leaf-map.ts'
import { setGrassDetail, getGrassDetail, GRASS_FIELD_GLSL } from './render/grass-glsl.ts'
import { GrassMask } from './render/grass-mask.ts'
import { GrassNear } from './render/grass-near.ts'
import { obscuraView } from './render/obscura.ts'
import { bouldersLayer } from './render/boulders.ts'
import { beachRuns, beachSurfLayer, inBeachZone, seaShore, shoreFrame } from './render/beach-surf.ts'
import { BeachCrowd } from './render/beach-crowd.ts'
import { updateWater } from './render/water-material.ts'
import { Hud } from './ui/hud.ts'
import { Menu, type MenuItem } from './ui/menu.ts'
import { SearchScreen, landmarkPlaces, loadWhere, type Place } from './ui/search.ts'
import { Mesh } from '@babylonjs/core/Meshes/mesh'
import { Color3 } from '@babylonjs/core/Maths/math.color'
import { CreateSphere } from '@babylonjs/core/Meshes/Builders/sphereBuilder'
import { CreateCylinder } from '@babylonjs/core/Meshes/Builders/cylinderBuilder'
import { StandardMaterial } from '@babylonjs/core/Materials/standardMaterial'
import { BugReports, type BugPlace } from './ui/bugs.ts'
import { telemetryBake, telemetryBug, telemetryEvent, telemetryOptions, telemetryReady, telemetryWorld } from './telemetry.ts'
import { autoReduced, recoveryNote, riding as ridingNow } from './ui/crashguard.ts'
import { FEATURE_OFF, SETTING_DEFS, onSettings, setSetting, settings, type SettingDef } from './ui/settings.ts'
import { PBR_FOG, photoMode, setRegionFog } from './render/photo.ts'
import { installPbrGammaFog } from './render/pbr-fog.ts'
import { setAnisotropyForTier } from './render/aniso.ts'
import { setFacadeTier } from './render/facade-ktx2.ts'
import { applyCityLook } from './render/city-looks.ts'
import { gpuMB, showMemory, watchHeap } from './render/heap.ts'
import { Minimap } from './ui/minimap.ts'
import { LocalControls, type Controls } from './controls.ts'
import type { Platform } from './platform.ts'
import { EndScreen, type EndDelivery, type EndTour } from './ui/end-screen.ts'
import { Tools } from '@babylonjs/core/Misc/tools'
import { Navigator, pointAlong } from './sim/navigate.ts'
import { Transit, type Placer, type TransitKind, type VehicleView } from './sim/transit.ts'
import { Ride, cornerRadius } from './sim/ride.ts'
import { addEdges, departureBearing, exits, resolve, type CityGraph, type Edge } from './city/graph.ts'
import { modelLevelAt, onLevels, modelWalkCircles } from './city/model-walks.ts'
import { locate, rideExits, type RideGraph } from './city/ridegraph.ts'
import { isTunnel, nearestOnGraph, planRoute, tourEdgeCost, type Route } from './sim/route.ts'
import { SCENIC } from './city/scenic.ts'
import { sightsFor } from './city/sights.ts'
import { Sights, statsOf, TourGuide, toursFor, type GuideEvent, type Tour } from './game/tour.ts'
import { TourCard, pickTour } from './ui/tour.ts'
import { unpackPoints, wholeWater, type CityPackage, type PackedArea, type PackedRail } from './city/package.ts'
import { loadRide, openCity } from './city/tilestore.ts'
import { PlantZones } from './city/zone-planting.ts'
import { mapEdges } from './city/ridefile.ts'
import { rideColumns, rideEdgeOver, rideOverIds } from './city/ridebin.ts'
import type { AtlasManifest } from './render/buildings.ts'
import { SpeedLines, fovFor } from './ui/speedlines.ts'
import * as sfx from './ui/sfx.ts'
import { Cemetery, inCemetery } from './render/sf/cemetery.ts'
import { Cemeteries, cemeteryManifest } from './render/cemeteries.ts'
import { inGolfCourse } from './render/sf/golf.ts'
import { setupVr, type VrHandle } from './render/vr.ts'

const ASSETS = new URL('facades/', document.baseURI).href

/**
 * How thick a closed wood is drawn, against what the bake put there (`?veg=`, render/infill.ts).
 *
 * The bake's ceiling is `TILE_TREES = 380` a 200 m tile, set when the vegetation was thought to be what the
 * frame was spent on. BUGS.md #205 decomposed that and found ~7 ms of it was per-mesh overhead paid whether
 * a plant was drawn or not, and only ~0.12 ms per thousand plants — so the density the bake was capped at is
 * several times below what can be afforded. Until a bake raises the cap, the canopy is closed here.
 */
const CANOPY = 3
/** geocodes (ui/geocode.ts): which city a region's codes reload into, how often the = display refreshes (ms), and
 *  where a restored view looks — at the ground GEO_AHEAD m ahead, or GEO_AHEAD_K camera heights ahead if further */
const GEO_HOME: Record<string, string> = { paris: 'paris-centre', sf: 'san-francisco' }
const GEO_HUD_MS = 200
const GEO_AHEAD = 25
const GEO_AHEAD_K = 1.5

export async function game(canvas: HTMLCanvasElement, opts: {
  city: string; device: 'bike' | 'treadmill'; traffic?: 'none' | 'some' | 'busy'
  /** subsystems to leave out, for isolating a visual fault: sky, life, trees */
  without?: Set<string>
  /** when the ride happens; the sun, the sky and the lit windows all follow from it */
  time?: TimeOfDay
  weather?: Weather
  /** how many walkers near the rider get a real avatar-kit body */
  bodies?: number
  /** start on this edge instead of the city's own start */
  startEdge?: number
  /** `?at=lat,lon`: start on the rideable street nearest this point (the go-to, G or a paste) */
  at?: { lat: number; lon: number }
  /** go to a pasted "lat, lon" (ui/goto.ts); returns why not, or null as the page reloads */
  goTo?: (text: string, here?: boolean) => string | null
  /**
   * Hold the rider still. The shot harness needs the same frame every time: left running, the rider covers a
   * different distance depending on how long the avatar took to build and how fast the machine is, and two
   * screenshots meant to differ by one change end up differing by fifty metres of street as well.
   */
  freeze?: boolean
  /** on Dandyhorse: the session's controls, and what the game tells it (src/platform.ts) */
  platform?: Platform
  /**
   * The player's own AvatarSpec from Dandyhorse. The rider is them when this is given.
   *
   * Owner, 2026-10-20: *"in Trail trainer and cycle dash, the player avatar should be YOUR specific
   * avatar from dandyhorse, not a random one"* — which replaces the random-body-per-load below. Absent
   * (outside Dandyhorse, or they have never made one) the random rider is what you get.
   */
  playerAvatar?: Record<string, unknown>
  /** `?paths=1`: start with the ride-graph overlay on (J toggles it; render/pathmap.ts) */
  paths?: boolean
  /**
   * A raised camera, for judging the city rather than riding it. Rooflines, block shapes and the road
   * network are invisible from the saddle and obvious from thirty metres up, and most of what makes a city
   * look built rather than generated lives up there.
   */
  view?: 'ride' | 'high' | 'first'
  /** road traffic (cars and buses): on unless `?cars=0` (2026-09-29) */
  cars?: boolean
  /**
   * `?input=fast` (the default on a keyboard) or `?input=slow` (src/sim/navigate.ts): fast, a held arrow steers and
   * the turn is taken at the corner; slow, a press declares the turn well before it, for trainers and the phone
   * bridge's second-late presses. Fast needs controls that can say what is held (`steerAxis`), or it falls back.
   */
  input?: 'fast' | 'slow'
  /**
   * `?route=auto` (the default) or `?route=manual`: auto, an accepted delivery is routed — to the pickup, then the
   * drop-off — and the game takes each turn of it, so a rider can just pedal (owner, 2026-09-30: "MOST users will
   * use auto-routing"); manual, finding the way is the game, as it was.
   */
  route?: 'auto' | 'manual'
  /** TOUR MODE (src/game/tour.ts): no deliveries; `pick` the tour to ride, null for a free ride */
  tour?: { pick: Tour | null }
  /** how much the device can hold (src/tier.ts); desktop when not said */
  tier?: Tier
  /** couch, trainer or trainer debug (src/modes.ts); trainer debug when not said (the tools' and tests' game) */
  mode?: GameMode
  /** world metres per physical metre, overriding the mode's (sim/ride.ts `speedup`) */
  speedup?: number
  /**
   * How many times the baked tree count a CLOSED wood grows to at render time (render/infill.ts). The park
   * is thickened by default — *"parts of the real park feel like a forest"* — and `?veg=1` is the package
   * exactly as it was baked, which is what the before-and-after measurement wants.
   */
  veg?: number
  /** the merging of BUGS.md #205 (`?vegmerge=0` to measure without it) */
  vegMerge?: boolean
  /** debugging: ride this many metres from the start (at 15 km/h, asking for `turn`) before anything draws */
  advance?: number
  turn?: 'left' | 'straight' | 'right'
}): Promise<void> {
  const off = opts.without ?? new Set<string>()
  // (what the URL itself left out, before the tier and the settings add to `off`, which is the same set)
  const askedWithout = new Set(off)
  /*
   * THE OPENING VIEW (2026-10-01, for the demo): with no `?at=`, no `?start=` and nothing to resume, the ride begins
   * where the city looks its best and facing the right way — not on the bake's arbitrary start edge (a side street,
   * facing a tree). `?start=` still gives the bake's own start.
   */
  const showcase = !opts.at && opts.startEdge === undefined ? SHOWCASE_START[opts.city] : undefined
  if (showcase) opts = { ...opts, at: { lat: showcase.lat, lon: showcase.lon } }
  // what this device can hold (src/tier.ts, BUGS.md #242): set before anything is built
  const tier = TIERS[opts.tier ?? 'desktop']
  setAnisotropyForTier(opts.tier ?? 'desktop')
  setFacadeTier(opts.tier ?? 'desktop')
  // `?rings=2,5` tries other rings on a device without a code change (src/tier.ts has the defaults)
  const rings = new URLSearchParams(location.search).get('rings')?.split(',').map(Number)
  setRings(rings?.[0] ?? tier.view, rings?.[1] ?? tier.mid)
  // An allocation rate, not a performance knob — see tier.ts `buildMs`.
  const buildMs = Number(new URLSearchParams(location.search).get('buildms')) || tier.buildMs
  // (bigger under the loading screen: START_HOLD above; back to buildMs when it goes)
  setBuildBudget(START_HOLD && !opts.freeze ? buildMs * START_BUILD_X : buildMs)
  setTextScale(tier.textScale)
  setGroundStride(tier.groundStride)
  // `?keepgeo=0|1` overrides the tier, to measure what the CPU copies of the models' vertices cost
  { const k = new URLSearchParams(location.search).get('keepgeo'); setKeepGeometry(k === null ? tier.keepGeometry : k === '1') }
  // the costly finishing passes (render/post.ts) go where the AO goes; Menu → Settings → Graphics overrides below
  // 2026-12-08: High (quality 'desktop' chosen by hand) is the "effects on" preset: it keeps AO/shadows/bloom although the
  // desktop tier now has them off for Auto; the per-feature settings below still win (Off stays off)
  const effectsPreset = (new URLSearchParams(location.search).get('tier') ?? settings().quality) === 'desktop'
  if (!tier.ao && !effectsPreset) for (const n of ['ao', 'shadows', 'bloom']) off.add(n)
  // `?with=grade,plants` puts back what the tier leaves out, to measure it on a device without a code change
  const back = new Set((new URLSearchParams(location.search).get('with') ?? '').split(',').filter(Boolean))
  for (const w of tier.without) if (!back.has(w)) off.add(w)
  // Menu → Settings → Graphics → Speed streaks, and → World (ui/settings.ts): on or off over the tier's choice; an
  // explicit `?without=` still wins
  if (!settings().motion) off.add('speedlines')
  for (const k of ['film', 'weathering', 'vignette', 'grain'] as const) if (!settings()[k]) off.add(k)
  for (const [f, names] of Object.entries(FEATURE_OFF)) {
    const v = settings()[f as keyof typeof FEATURE_OFF]
    for (const n of names) {
      if (v === 'off') off.add(n)
      else if (v === 'on' && !askedWithout.has(n)) off.delete(n)
    }
  }
  // The buildings' name plates: a DynamicTexture each, sized to its own text (render/sign-plates.ts).
  // After `off` is finished, not before — the tier's own `without` is merged in just above.
  setSignPlates(!off.has('signplates'))
  plog('tier', opts.tier ?? 'desktop')
  /*
   * Load-stage timings (tools/measure-load.ts): each mark is the milliseconds the stage since the previous one
   * took, so a slow stage is obvious as the city grows.
   */
  const marks: Record<string, number> = {}
  let lastMark = performance.now()
  const heapMB = (): number => Math.round(((performance as unknown as { memory?: { usedJSHeapSize: number } }).memory?.usedJSHeapSize ?? 0) / 1e6)
  // the loading screen (ui/loading.ts) follows the stages; `?freeze=1` shots and probes skip it
  let loading: LoadingScreen | null = opts.freeze ? null : LoadingScreen.get()
  if (opts.freeze) LoadingScreen.dismiss()
  loading?.device(opts.device)
  const mark = (name: string): void => {
    loading?.stage(name)
    const t = performance.now()
    marks[name] = Math.round(t - lastMark)
    marks[`${name}MB`] = heapMB()
    telemetryEvent(`load:${name}`, { ms: marks[name] })
    lastMark = t
  }
  ;(window as unknown as { __marks?: unknown }).__marks = marks
  let firstFrameAt = 0
  /** frames in a row with start-up's work all done (START_HOLD) */
  let startSteady = 0
  const [src, atlas] = await Promise.all([
    // the index now, the tiles as the rider needs them (city/tilestore.ts, map/store.ts: the shipped bake, v3)
    openCity(document.baseURI, opts.city),
    fetch(`${ASSETS}atlas.json`).then((r) => r.json()) as Promise<AtlasManifest>,
  ])
  loading?.city(src.index?.name ?? opts.city)
  mark('opened')
  // the city's landmarks, or its region's (the Marais and central Paris share Paris's)
  const landmarkList = await landmarkManifest(document.baseURI, opts.city, src.index.region)
  /*
   * THE BRIDGE DECKS (src/city/bridge-decks.ts): every bridge model the region knows the decks of, placed as its
   * manifest entry places it. The ways over it — the ride graph now, each tile's edges as they arrive — take its
   * deck's heights, so the rider, the cars and the GPS line are on the steel.
   */
  const bridgeDecks = new BridgeDecks()
  {
    const decls: Record<string, import('./city/bridge-decks.ts').DeckDecl[]> = src.index.region === 'san-francisco' ? SF_BRIDGE_DECKS : {}
    const pr = new Projection(src.index.origin)
    for (const e of landmarkList) {
      const d = e.procedural ? decls[e.procedural] : undefined
      if (d && e.lat !== undefined && e.lon !== undefined) bridgeDecks.add(placement({ ...e, lat: e.lat, lon: e.lon }, pr), d)
    }
  }
  // no tree on a bridge deck (the bake planted a row down the Golden Gate; src/city/plantings.ts no longer does,
  // and this keeps a package baked before that honest). The WAYS over a deck carry its heights from the bake
  // (src/city/bridge-decks.ts conformGraph, tools/bake.ts) — nothing is regraded here.
  // …nor a wood over the National Cemetery (render/sf/cemetery.ts, BUGS.md #246): the Presidio's forest planting covers
  // it, and the real one is open lawn between the rows with a few old trees — one tree in twelve is kept
  const cemeteryAt = src.index.region === 'san-francisco' ? inCemetery(new Projection(src.index.origin)) : null
  // …nor on the Presidio golf course's fairways, greens, tees and bunkers (render/sf/golf.ts): the woods between the
  // holes stay, but nothing grows on a grass or sand area inside its outline
  const golfAt = src.index.region === 'san-francisco' ? inGolfCourse(new Projection(src.index.origin)) : null
  const conformTile = (t: TileData): void => {
    if (bridgeDecks.size === 0 && !cemeteryAt && !golfAt) return
    const p = t.plantings
    if (p?.length) {
      const keep: number[] = []
      const keepY: number[] = []
      // the tile's mown and sandy ground, where it is on the course
      const open = golfAt ? t.areas.filter((a) => (a.kind === 'grass' || a.kind === 'sand') && a.ring.length >= 6 && golfAt(a.ring[0], a.ring[1])) : []
      const onOpen = (x: number, z: number): boolean => open.some((a) => {
        const r = a.ring
        let hit = false
        for (let i = 0, j = r.length - 2; i < r.length; j = i, i += 2) {
          if ((r[i + 1] > z) !== (r[j + 1] > z) && x < ((r[j] - r[i]) * (z - r[i + 1])) / (r[j + 1] - r[i + 1]) + r[i]) hit = !hit
        }
        return hit
      })
      for (let i = 0; i + 4 < p.length; i += 5) {
        if (open.length && golfAt!(p[i], p[i + 1]) && onOpen(p[i], p[i + 1])) continue
        if (bridgeDecks.size > 0 && bridgeDecks.covers(p[i], p[i + 1])) continue
        if (cemeteryAt?.(p[i], p[i + 1]) && (Math.floor(p[i] * 7.3 + p[i + 1] * 3.1) & 0xff) % 12 !== 0) continue
        keep.push(p[i], p[i + 1], p[i + 2], p[i + 3], p[i + 4])
        if (t.plantingY) keepY.push(t.plantingY[i / 5])
      }
      if (keep.length !== p.length) { t.plantings = keep; if (t.plantingY) t.plantingY = keepY }
    }
  }
  // (`?looks=imputed`: every building's answers from the appearance model, before any building is drawn — city/appearance.ts)
  await loadLooks(document.baseURI)
  mark('fetched')
  const index = src.index
  // what the rest of the game reads of the city as a whole: the index's global part
  const pkg = {
    id: index.id, name: index.name, origin: index.origin, region: index.region, ground: index.ground,
    terrain: index.terrain, start: index.start, landmarks: index.landmarks, water: index.water, skyline: index.skyline,
    areas: [] as PackedArea[], rails: [] as PackedRail[],
  }
  /*
   * Where the open country is (city/park-area.ts), filled as tiles arrive and asked of the rider each frame:
   * a park is a place with its own air and its own rules, selected by AREA rather than by city so the same
   * seam serves the Presidio, Central Park and the Bois de Boulogne.
   */
  const parkStyle = region(index.region).park
  const parkMap = new ParkMap(parkStyle.minPieceM2)
  /** the rider's side of the park's edge, so the fog is rewritten on the crossing and not every frame */
  let inPark = false
  /*
   * And caught up every couple of seconds while the rider is IN the park: materials are created lazily as
   * tiles stream in, so one built after the crossing would otherwise keep the city's thin air and its tile
   * would be the one clear patch in a fogged wood. `photo.ts` solves the identical problem the identical
   * way, and the walk is a few dozen materials.
   */
  /*
   * The air from an observation top (owner, 2026-12-04: "greatly reduce fog when in observe mode on top of buildings,
   * it's impossible to see anything until you turn it off"). The street's fog (~0.001–0.003/m) whites out a
   * city seen from 200 m up within a kilometre; this one leaves ~11% haze at 1 km and ~30% at 3 km.
   */
  const OBSERVE_FOG = 0.00012
  let observeAir = false
  let farShown = false
  /** whose air the shaders draw with now: the top's, the far city's, the park's, or the hour's own (null) */
  const placeAir = (): number | null => observeAir ? OBSERVE_FOG : farShown ? FAR_FOG : inPark ? parkStyle.fogDensity : null
  setInterval(() => { if (inPark && !observeAir) setRegionFog(scene, parkStyle.fogDensity) }, 2000)
  const prepare = tilePreparer(landmarkList, index, parkMap)
  /*
   * The ride graph first: it is global and baked (city/ridefile.ts) — the rider is steered through it, its
   * junctions carry the corner plaques — and it says where the ride starts, so the right tiles come first.
   */
  const mode = opts.device === 'treadmill' ? 'run' : 'bike'
  const baked = await loadRide(document.baseURI, opts.city, mode, src.stamp)
  if (!baked) throw new Error(`${opts.city} has no baked ride graph — npm run bake -- ${opts.city}`)
  const rides: RideGraph = baked
  // (its walks on a model's own paved levels on those levels, as the tiles' are: city/model-walks.ts)
  const modelLevel = index.origin ? modelLevelAt(region(index.region).modelWalks, new Projection(index.origin)) : null
  // (only the ways with a point inside a model's circle: reading every foot way's points made ~128 MB of garbage at load and pinned them)
  if (modelLevel) {
    const circles = modelWalkCircles(region(index.region).modelWalks, new Projection(index.origin!)), c = rideColumns(rides)
    for (let i = 0; i < c.ids.length; i++) {
      let near = false
      for (let p = c.pOff[i]; p < c.pOff[i + 1] && !near; p++) for (const k of circles) if (Math.hypot(c.px[p] - k.x, c.pz[p] - k.z) <= k.r) { near = true; break }
      if (!near) continue
      const e = rides.edges.get(c.ids[i])
      if (e?.foot && e.heights) { const r = onLevels(modelLevel, e.points, e.heights); if (r) { e.heights = r.heights; e.onModel = true } }
    }
  }
  mark('rideGraph')

  /*
   * Before anything is built. The materials read the look when they are created and the shadows are baked
   * with this sun, so choosing the hour later would leave a city lit at noon under a midnight sky.
   */
  setTimeOfDay(opts.time ?? 'day')
  // the city's own light (render/city-looks.ts), under the weather and over the hour; day only
  if (!new URLSearchParams(location.search).has('nocitylook')) applyCityLook(opts.city, opts.time ?? 'day')
  // and then the weather on top of it, for the same reason and in this order: it modifies the hour it is
  setWeather(opts.weather ?? 'clear')
  // Menu → Settings → Graphics → Fog (owner, 2026-10-15): off clears the air — every material reads this density as
  // it is made, so like the time of day it applies from the next ride
  if (!settings().fog) DAYLIGHT.fogDensity = 0
  // Menu → Settings → Graphics → Weathered walls (render/facade-material.ts), read as each facade material is made
  setWeathering(off.has('weathering') ? 0 : 1)
  // Menu → Settings → Graphics → Detailed roads (render/road-material.ts): 2 full, 1 the cheap set phones get on Auto,
  // 0 the plain page; `?roads=0|1|2` wins, to compare them
  { const asked = new URLSearchParams(location.search).get('roads'), r = settings().roads ?? 'auto'
    setRoadDetail(asked !== null ? Number(asked) : r === 'off' ? 0 : r === 'on' ? 2 : opts.tier === 'ultra' ? 1 : 2) }
  // Detailed facades (render/facade-material.ts F_, cartoon-material.ts A_): stone bedding, courses, crust and relief on
  // the city's walls and the landmarks' stone; the same levels and Auto rule, `?facades=0|1|2` wins
  { const asked = new URLSearchParams(location.search).get('facades'), r = settings().facades ?? 'auto'
    setFacadeDetail(asked !== null ? Number(asked) : r === 'off' ? 0 : r === 'on' ? 2 : opts.tier === 'ultra' ? 1 : 2) }
  // Detailed grass (render/grass-glsl.ts GR): olive lawns, dry patches, stripes, weeds, a grazing-angle shift; the same levels and Auto
  // rule, `?grass=0|1|2` wins
  { const asked = new URLSearchParams(location.search).get('grass'), r = settings().grass ?? 'auto'
    setGrassDetail(asked !== null ? Number(asked) : r === 'off' ? 0 : r === 'on' ? 2 : opts.tier === 'ultra' ? 1 : 2) }
  // Litter and graffiti (render/litter-glsl.ts LT, LITTER_PLACES): leaves, twigs, paper, cans, gum, mud, footprints in the ground
  // shaders, tags on the walls. Auto is High (the desktop tier) only; `?litter=0|1|2` wins (2 tints the ground by the amounts)
  { const asked = new URLSearchParams(location.search).get('litter'), r = settings().litter ?? 'auto'
    setLitter(asked !== null ? Number(asked) : r === 'off' ? 0 : r === 'on' ? 1 : (opts.tier ?? 'desktop') === 'desktop' ? 1 : 0)
    setLitterPlace(src.index.region ?? '', src.index.origin, Number(new URLSearchParams(location.search).get('litterx') ?? 1) || 1) }
  if (new URLSearchParams(location.search).has('dev')) (window as unknown as { __weathering?: (v: number) => void }).__weathering = (v) => setWeathering(v, scene)

  const __t0 = performance.now()
  // (`limitDeviceRatio`: an iPhone's 3x is nine times the pixels — the framebuffer and every full-screen target)
  const dprAsked = Number(new URLSearchParams(location.search).get('dpr')) || 0
  // (`?hcache=0`: the ground height cache off, city/terrain.ts — to compare against)
  { const hb = new URLSearchParams(location.search).get('hcache'); if (hb !== null) Terrain.cacheBits = Math.max(0, Math.min(22, Number(hb) || 0)) }
  // (High chosen by hand draws at HIGH_DPR, now 1 like Auto: src/tier.ts)
  const highChosen = (new URLSearchParams(location.search).get('tier') ?? settings().quality) === 'desktop'
  const maxDpr = dprAsked > 0 ? dprAsked : highChosen ? HIGH_DPR : tier.maxDpr
  const engine = new Engine(canvas, true, { antialias: true, limitDeviceRatio: maxDpr === Infinity ? undefined : maxDpr,
    doNotHandleContextLost: !tier.recoverContext }, true)
  capTextures(engine, tier.textureCaps, tier.textureMax)
  /*
   * The canvas keeps the shape it was given until it is told otherwise, and it used to be told only from the end of loading on. Paris takes
   * a minute on a phone: a turn of the phone or Safari's toolbars settling in that minute left a landscape picture in a portrait window
   * (owner, 2026-10-30: "On iOS Safari only Paris is squished horizontally about 50%. Sf is fine"). From the first moment, and checked
   * again every frame (`fitCanvas` below), since iOS does not always say.
   */
  const fitCanvas = (): void => {
    const w = canvas.clientWidth, h = canvas.clientHeight
    if (w > 0 && h > 0 && canvas.height > 0 && Math.abs(canvas.width / canvas.height - w / h) > 0.01) engine.resize()
  }
  addEventListener('resize', () => engine.resize())
  addEventListener('orientationchange', () => engine.resize())
  if (typeof ResizeObserver !== 'undefined') new ResizeObserver(fitCanvas).observe(canvas)
  if (!tier.recoverContext) {
    // nothing kept to rebuild from, so a lost context (iOS can take it from a backgrounded tab) starts again
    canvas.addEventListener('webglcontextlost', () => location.reload())
  }
  plog('engine', Math.round(performance.now() - __t0))
  const __t1 = performance.now()
  const scene = new Scene(engine)
  installStaticCull(scene)
  // the Babylon lights, always (render/crowd-baked.ts, vegetation.ts): the rider's avatar is lit by them, and with
  // the crowd and the trees left out (iOS's ultra tier) nothing made any light — the rider rode as a black silhouette
  peopleLights(scene)
  /*
   * BABYLON'S VERTEX CACHE (BUGS.md #243): `refreshBoundingInfo` — ours, and Babylon's own for thin instances — keeps
   * every vertex of the mesh as a Vector3 object (`_positions`), for picking and collisions, which nothing here uses
   * but the debug probes. On iOS's ultra tier that was ~60 MB of a 250 MB heap: 860 000 Vector3s and their 2.6
   * million boxed numbers. Dropped every five seconds; Babylon rebuilds it if a pick ever asks.
   */
  setInterval(() => {
    for (const m of scene.meshes) {
      const info = (m as unknown as { _internalAbstractMeshDataInfo?: { _positions: unknown } })._internalAbstractMeshDataInfo
      if (info?._positions) info._positions = null
    }
  }, 5000)
  /*
   * NO SWEEP OF BABYLON'S CPU COPY OF STATIC VERTEX BUFFERS. There was one here; it was wrong, and this
   * note is so nobody writes it again.
   *
   * `Buffer` keeps the typed array it was constructed with in `_data`, and for a static buffer nothing
   * reads it again after `create()` hands it to the GPU — or so it looked. Nulling it every five seconds
   * saved about 20 MB on the iOS tier and broke the pavements. Owner, 2026-10-21, with photographs: "the
   * mysterious chunk of road in the middle of a sidewalk", "areas that used to have sidewalks but don't
   * anymore", "the displayed sidewalk is below the level of the street, causing the person to walk on
   * air". Bisected to this sweep, and confirmed by turning this one off and leaving the `_positions` one
   * above on: the pavements came back.
   *
   * The reason is that "nothing reads it again" is false. A kerb or a pavement is re-read and re-laid
   * after it is built — tiles arrive out of order and a street's grade can be filed after the pavement
   * beside it already exists — and a buffer whose `_data` has been taken away reads back as nothing, so
   * the geometry is rebuilt from a blank. It fails only where the second pass happens, which is why it
   * looked fine everywhere I checked and wrong everywhere the owner rode.
   *
   * It is not worth finding a narrower version. The 20 MB bought nothing we still need: the tier it was
   * for retains 158-202 MB against a 384 MB ceiling (docs/IOS_MEMORY.md), with the real savings elsewhere.
   * The `_positions` sweep above is kept — it is a cache Babylon rebuilds on demand, and with the vertex
   * data left alone there is now something for it to rebuild from, which there was not before.
   */
  foliageLights(scene)
  if (!tier.recoverContext) {
    // and a texture's own copy of its source bytes (a glTF image's PNG, ~2 MB a leaf atlas) once it is on the GPU
    // (swept, not hooked: a texture whose image is already cached never fires its load observable)
    setInterval(() => {
      for (const t of scene.textures) {
        const tex = t as unknown as { _buffer?: unknown }
        if (tex._buffer && t.isReady()) tex._buffer = null
      }
    }, 3000)
  }
  scene.clearColor = new Color4(DAYLIGHT.fogColour.r, DAYLIGHT.fogColour.g, DAYLIGHT.fogColour.b, 1)
  /*
   * Babylon's OWN fog, for the one family of materials that is not a hand-written shader: the trees' and the
   * avatars' PBR (appearance audit, 2026-10-02 — the city faded into the haze and its trees did not, so every
   * distant hill wore a crop of dark trees floating over pale roofs). The same exponential law as the shaders'
   * `1 - exp(-depth * fogDensity)`, the same colour object (the hour's look mutates it in place), a quarter of
   * the density (`PBR_FOG`: PBR mixes in linear light); photo mode and the parks' air move it with the shaders' (render/photo.ts).
   */
  scene.fogMode = Scene.FOGMODE_EXP
  scene.fogColor = DAYLIGHT.fogColour
  scene.fogDensity = DAYLIGHT.fogDensity * PBR_FOG
  installPbrGammaFog(scene) // the PBR materials take this density but fog in display space (render/pbr-fog.ts)
  setupGroundLayers(scene)
  plog('scene+ground', Math.round(performance.now() - __t1))
  const __t2 = performance.now()
  /*
   * WHERE THE CONTENT IS, for the ground and the depth occluder (BUGS.md #225, #230).
   *
   * Not from geometry: `City` has none at construction — its `pkg` is this meta with `edges: []`, and
   * buildings arrive per tile. The index's own tile list answers it instead, and better: every tile that
   * holds a building or an edge, at 200 m granularity, which is far finer than an occluder needs and costs
   * one pass over a list already in memory. In San Francisco the content reaches ~1.3 km past the box's
   * north edge, because Overpass returns whole ways — see #225, where Sausalito's buildings sat 265 m
   * outside the ground that was being drawn and showed straight through the hill in front of them.
   */
  const contentBox = ((): { x0: number; x1: number; z0: number; z1: number } | undefined => {
    let x0 = Infinity; let x1 = -Infinity; let z0 = Infinity; let z1 = -Infinity
    for (const t of index.tiles ?? []) {
      if (t.buildings === 0 && t.edges === 0) continue
      if (t.tx * TILE < x0) x0 = t.tx * TILE
      if ((t.tx + 1) * TILE > x1) x1 = (t.tx + 1) * TILE
      if (t.tz * TILE < z0) z0 = t.tz * TILE
      if ((t.tz + 1) * TILE > z1) z1 = (t.tz + 1) * TILE
    }
    return Number.isFinite(x0) ? { x0, x1, z0, z1 } : undefined
  })()
  setShopRegion(shopRegionOf(region(pkg.region).roadPaint)) // shop-interiors.ts: which sheet of rooms
  setHandOrigin(pkg.origin) // hand-looks.ts: area palettes are lat/lon rings
  const city = new City(scene, { name: pkg.name, origin: pkg.origin, ground: pkg.ground, region: pkg.region, terrain: pkg.terrain, sea: index.sea,
    water: pkg.water, box: index.box, walls: index.walls, garden: index.garden, contentBox, ...(index.quayWalls ? { quayWalls: index.quayWalls } : {}) }, atlas, ASSETS).omit(off)
  // which Paris métro entrances are Guimard's own (render/paris/guimard-sites.ts), before any tile places its furniture
  if (region(pkg.region).pointFurniture.metro === 'guimard') {
    const gp = new Projection(pkg.origin)
    city.guimardAt = guimardTest((lat, lon) => gp.toLocal({ lat, lon }))
    city.ediculeAt = guimardTest((lat, lon) => gp.toLocal({ lat, lon }), 8, GUIMARD_EDICULES)
    city.railGapAt = railGapTest((lat, lon) => gp.toLocal({ lat, lon }))
    city.redWallace = gp.toLocal({ lat: RED_WALLACE[0], lon: RED_WALLACE[1] })
  }
  /*
   * The sandy beaches' coastline (render/beach-surf.ts), and the beach face it gives the ground: the elevation data has
   * the sand 3 m over the sea at the waterline. Set before any tile drapes its ground.
   */
  const seaRings = index.sea !== undefined && index.sea !== null
    ? wholeWater(pkg).filter((a) => a.sea).map((a) => ({ ring: unpackPoints(a.ring), holes: (a.holes ?? []).map(unpackPoints) }))
    : []
  const beachShore = seaRings.length ? beachRuns(index.zones ?? [], seaRings, index.box ?? undefined) : []
  // and the rocky shores' (`water: 'waves'`), which get the same rollers breaking close in, and spray, but no beach face
  const rockShore = seaRings.length ? beachRuns(index.zones ?? [], seaRings, index.box ?? undefined, 'waves') : []
  // and the seabed off those beaches held under the sea (beach-surf.ts seaClamp: the data's offshore sandbars stood dry)
  if (index.sea !== undefined && index.sea !== null) city.terrain.shore = seaShore(beachShore, seaRings, index.sea)
  plog('City ctor', Math.round(performance.now() - __t2))
  /*
   * Streaming (PARIS_EXPAND §2): each tile, when it arrives, is prepared (landmarks' buildings out, restyles
   * in, render/prepare.ts), taken in by the City and its per-tile layers, added to the map graph the crowd
   * walks, and handed to whatever else wants it (the landmarks, the trains, the minimap). The tiles within
   * the mid ring of the start are in before the first frame; the rest follow the rider.
   */
  const prepared = new MemoryTiles(new Map())
  city.source = prepared
  city.viaductStations = (region(pkg.region).viaductStations ?? []).map((q) => new Projection(pkg.origin).toLocal(q))
  // (the zones whose grass is dry: the Marin Headlands' summer-gold scrub, not a lawn)
  city.dryZones = (index.zones ?? []).filter((z) => z.props.dry)
  city.rainbowSpots = (region(pkg.region).rainbowCrossings ?? []).map((r) => ({ ...new Projection(pkg.origin).toLocal({ lat: r.lat, lon: r.lon }), radius: r.radius }))
  city.touristRings = (region(pkg.region).touristStrips ?? []).map((t) => t.ring.map(([lat, lon]) => new Projection(pkg.origin).toLocal({ lat, lon })))
  city.lanternStretches = (region(pkg.region).lanternStreets ?? []).map((l) => ({ street: l.street, colour: l.colour ?? [0.78, 0.1, 0.08],
    a: new Projection(pkg.origin).toLocal({ lat: l.from[0], lon: l.from[1] }), b: new Projection(pkg.origin).toLocal({ lat: l.to[0], lon: l.to[1] }) }))
  city.stripedStretches = (region(pkg.region).stripedStreets ?? []).map((l) => ({ street: l.street, cobbles: l.cobbles ?? 3.4,
    a: new Projection(pkg.origin).toLocal({ lat: l.from[0], lon: l.from[1] }), b: new Projection(pkg.origin).toLocal({ lat: l.to[0], lon: l.to[1] }) }))
  city.exists = (k) => src.has(k)
  const graph: CityGraph = { nodes: new Map(), edges: new Map() }
  const arrived: { raw: TileData; ready: TileData; edges: Edge[] }[] = []
  const listeners: ((a: { raw: TileData; ready: TileData; edges: Edge[] }) => void)[] = []
  /** be told of every tile, the ones already in first */
  const onTile = (f: (a: { raw: TileData; ready: TileData; edges: Edge[] }) => void): void => {
    listeners.push(f)
    for (const a of arrived) f(a)
  }
  /*
   * Two levels of a tile: FULL (streets, buildings, furniture, trees — taken in by the City) within VIEW + 2 of
   * the focus, which is every tile a built tile or its neighbourhood reads, and MASSING (its buildings only,
   * for the mid ring) out to MID + 1. Central Paris held a gigabyte with every tile full (PARIS_EXPAND §2).
   */
  const tileLevel = new Map<string, 'mid' | 'full'>()
  /** the tiles whose full detail is in the city (a jump waits on the ones round where it lands: `__jump`) */
  const fullReady = new Set<string>()
  let keepArrived = true
  /** told of every tile's raw data, mid or full (the landmarks); the raw tiles seen before they subscribe */
  const anyTile: ((raw: TileData) => void)[] = []
  const seenRaw: TileData[] = []
  anyTile.push((raw) => { if (keepArrived) seenRaw.push(raw) })
  /** told of every tile whose raw data is dropped (`wantTiles`): the landmarks release theirs */
  const anyDrop: ((key: string) => void)[] = []
  /*
   * THE MAP GRAPH FORGETS TOO (docs/MAP-MEMORY.md, 2026-12-10). Every full tile's streets went into `graph` and nothing ever took
   * them out, so the graph held every street the session had passed: eight jumps round Paris took it from 2.7k edges to 27.5k and
   * the heap up ~100 MB, on a phone whose tab dies at ~384 MB, in a game that must run for hours unattended. Each edge now counts
   * the kept full tiles that file it (an edge is filed whole in every tile it crosses); when the last of them is dropped it is an
   * orphan, and `pruneMapGraph` takes orphans out — never one a car or a walker is on, which waits for the next drop.
   */
  const tileEdgeIds = new Map<string, number[]>()
  const edgeRefs = new Map<number, number>()
  const orphanEdges = new Set<number>()
  const fileTileEdges = (k: string, edges: readonly { id: number }[]): void => {
    if (tileEdgeIds.has(k)) return
    const ids = edges.map((e) => e.id)
    tileEdgeIds.set(k, ids)
    for (const id of ids) { edgeRefs.set(id, (edgeRefs.get(id) ?? 0) + 1); orphanEdges.delete(id) }
  }
  const unfileTileEdges = (k: string): void => {
    const ids = tileEdgeIds.get(k)
    if (!ids) return
    tileEdgeIds.delete(k)
    for (const id of ids) {
      const n = (edgeRefs.get(id) ?? 1) - 1
      if (n > 0) edgeRefs.set(id, n)
      else { edgeRefs.delete(id); orphanEdges.add(id) }
    }
  }
  /** who is standing on which street (set once the traffic and the crowd exist) */
  const edgesInUse: ((out: Set<number>) => void)[] = []
  let mapEdgesPruned = 0
  const pruneMapGraph = (): void => {
    if (!orphanEdges.size) return
    const busy = new Set<number>()
    for (const f of edgesInUse) f(busy)
    for (const id of orphanEdges) {
      if (busy.has(id)) continue
      orphanEdges.delete(id)
      const e = graph.edges.get(id)
      if (!e) continue
      graph.edges.delete(id)
      mapEdgesPruned++
      for (const nid of [e.a, e.b]) {
        const n = graph.nodes.get(nid)
        if (!n) continue
        const i = n.edges.indexOf(id)
        if (i >= 0) n.edges.splice(i, 1)
        if (!n.edges.length) graph.nodes.delete(nid)
      }
    }
  }
  ;(window as unknown as { __mapPrune?: () => unknown }).__mapPrune = () => ({ edges: graph.edges.size, orphans: orphanEdges.size, pruned: mapEdgesPruned, tiles: tileEdgeIds.size })
  /*
   * The tile's own ground, for EVERY tile fetched — mid ring as well as full (BUGS.md #206k).
   *
   * `bringNow` returns before `city.ingest` for a mid tile, so registering the block there would have left
   * the fine ground stopping at the full ring: the mid ring's massing would stand on the coarse grid and
   * then jump when the tile was promoted, and the fine/coarse seam would sit a couple of hundred metres
   * from the rider rather than out at the edge of what is loaded. A block is 5 kB as `Int16`, so all 225
   * of them are about 1.2 MB — nothing against the 3 GB ceiling (#177), and `wantTiles` drops them with
   * the tile.
   */
  anyTile.push((raw) => {
    const [tx, tz] = raw.key.split(',').map(Number)
    city.terrain.addTile(tx, tz, raw.terrain)
  })
  // BUGS.md #164/#169/#179: per-tile timing, to find where `bring()` spends the load. Cheap (a handful of
  // performance.now() calls per tile) and left in — `window.__bringStats()` prints the summary on demand.
  const bringStats = { count: 0, loadMs: 0, prepareMs: 0, ingestMs: 0, mapEdgesMs: 0, addEdgesMs: 0,
    tailMs: 0, deferred: 0, worst: { key: '', ms: 0 } }
  ;(window as unknown as { __bringStats?: unknown }).__bringStats = () => ({ ...bringStats })
  /*
   * HOW MANY TILES MAY BE IN THE AIR, AND HOW MUCH OF A FRAME THEY MAY HAVE (BUGS.md #179).
   *
   * `wantTiles` used to fire `bring()` at every tile of the ring at once through one `Promise.all` — 225 at
   * the start, and about 30 every time a riding focus crosses a tile boundary. Nothing bounded them, so
   * every one of those tiles finished its fetch within a few milliseconds of the others and ran its
   * synchronous tail — prepare, ingest, mapEdges, addEdges, and then every listener (the landmarks, the
   * minimap, the vegetation, the crowd) — inside a single frame. That burst is the stutter: jumping across
   * the city measured p50 52 ms / p95 223 ms / max 1067 ms, a full one-second stall.
   *
   * Two bounds, and no change to WHAT is fetched:
   *   - at most `INFLIGHT` tiles between the request and the finished tail, so the tails are spread out;
   *   - at most `BUDGET` ms of tile work per animation frame, after which a tile waits for the next frame.
   * A tile is never dropped, only deferred, so the ring still fills — it fills over several frames instead
   * of inside one. The budget is off during the initial load, where there is no frame to protect yet and
   * waiting on rAF would only lengthen the loading screen.
   */
  // `?burst=1` restores the old unbounded behaviour, which is how the two are measured against each other
  const unbounded = new URLSearchParams(location.search).get('burst') === '1'
  /*
   * Twelve, not four. Bounding the in-flight count bounds the FETCH as well as the tail, and a tile's fetch
   * is a second or more of waiting on the server while costing the main thread nothing (measured: 2.9 s of
   * `loadMs` per tile against 5.9 ms of actual work). At four, the ring filled so slowly that the city took
   * 229 s to be ready against 37 s unbounded. Twelve — the old tile store's own figure — keeps the fetches
   * saturated; it is the frame budget below, not this number, that protects the frame.
   */
  const INFLIGHT = unbounded ? Infinity : 12
  const BUDGET = unbounded ? Infinity : 6
  let inflight = 0
  const waiting: (() => void)[] = []
  const slot = (): Promise<void> => {
    if (inflight < INFLIGHT) { inflight++; return Promise.resolve() }
    return new Promise<void>((res) => waiting.push(res))
  }
  /** hand the slot straight to the next waiter, so the count never dips and lets a burst through */
  const freeSlot = (): void => { const n = waiting.shift(); if (n) n(); else inflight-- }
  let streaming = false
  let spent = 0
  const tick = (): void => { spent = 0; requestAnimationFrame(tick) }
  requestAnimationFrame(tick)
  const nextFrame = (): Promise<void> => new Promise<void>((res) => requestAnimationFrame(() => res()))

  const bring = async (k: string, full: boolean): Promise<void> => {
    const have = tileLevel.get(k)
    if (have === 'full' || (have === 'mid' && !full) || !src.has(k)) return
    tileLevel.set(k, full ? 'full' : 'mid')
    await slot()
    try {
      await bringNow(k, full)
    } finally {
      freeSlot()
    }
  }
  const bringNow = async (k: string, full: boolean): Promise<void> => {
    const t0 = performance.now()
    const raw = await src.load(k)
    let t1 = performance.now()
    if (!raw) return
    // the tile is here; the work it costs waits for a frame that can afford it
    if (streaming && spent > BUDGET) { bringStats.deferred++; await nextFrame(); t1 = performance.now() }
    const ready = prepare(raw)
    conformTile(ready)
    const t2 = performance.now()
    // the landmarks from every tile, near or far: an icon is seen from a kilometre and more
    for (const f of anyTile) f(raw)
    if (!full) {
      // what the mid ring's massing needs, and nothing else
      // (and a slim copy of the streets, for the road ribbons that run on ahead of the full ring: render/fringe.ts midRoads
      // — on the phone tiers only, whose full ring is the rider's own tile: on a desktop the full ring already reaches
      // 600 m, and ribbons over the whole mid ring were a hundred-odd more draw calls and a pale wash over the distance
      // in the fog — owner, 2026-10-03: "the game suddenly got much slower … everything look washed out")
      /*
       * RAISED WAYS ARE IN THE SLIM COPY NOW. Owner, 2026-10-20, on an iPhone: "I now see cars flying in
       * the air near 514 Townsend. I think that's the freeway!" This filter was where the freeway went: it
       * dropped every bridge and every way on a layer above the ground, so out in the mid ring the
       * elevated road did not exist, while the traffic drove along it at its mapped heights 17 m up over a
       * goods yard. A tunnel is still dropped — a bore is under the ground, and its surface drawn would
       * lay asphalt across whatever sits on top of it.
       *
       * `bridge` and `authored` have to be carried for `midRoads` to apply the same exclusions the
       * full-detail pass does; without them every way looks like a plain surface way to it.
       */
      const slim = VIEW > 1 ? [] : ready.edges.filter((e) => !e.tunnel)
        .map((e) => ({ id: e.id, a: e.a, b: e.b, points: e.points, heights: e.heights, width: e.width, walk: e.walk, foot: e.foot, kind: e.kind, layer: e.layer, bridge: e.bridge, authored: e.authored }) as typeof e)
      // (beside `edges`, not in them: a full tile at the ring's edge reads its neighbours' edges, and these are partial)
      if (tileLevel.get(k) === 'mid') prepared.tiles.set(k, { ...ready, edges: [], midEdges: slim, areas: [], trees: [], pois: [], furniture: [], landmarks: [], rails: [], plantings: [] } as typeof ready)
      spent += performance.now() - t1
      return
    }
    prepared.tiles.set(k, ready)
    fullReady.add(k)
    city.ingest(ready)
    const t3 = performance.now()
    const fresh = mapEdges(ready.edges.filter((e) => !graph.edges.has(e.id)), city.terrain)
    const t4 = performance.now()
    addEdges(graph, fresh)
    fileTileEdges(k, ready.edges)
    const t5 = performance.now()
    bringStats.count++
    bringStats.loadMs += t1 - t0
    bringStats.prepareMs += t2 - t1
    bringStats.ingestMs += t3 - t2
    bringStats.mapEdgesMs += t4 - t3
    bringStats.addEdgesMs += t5 - t4
    const total = t5 - t0
    if (total > bringStats.worst.ms) bringStats.worst = { key: k, ms: Math.round(total) }
    const a = { raw, ready, edges: fresh }
    if (keepArrived) arrived.push(a)
    for (const f of listeners) f(a)
    /*
     * What this tile actually cost the frame — INCLUDING the listeners. `bringStats` stops at `addEdges`,
     * which is why the chain looked cheap (~215 ms over a 77-tile jump) while the frame stalled for a
     * second: the landmarks, the minimap, the vegetation and the crowd all run here, untimed. The budget
     * above counts the whole tail, so it throttles the real cost rather than the measured part of it.
     */
    const cost = performance.now() - t1
    spent += cost
    bringStats.tailMs += cost
  }
  /** the tiles round (x, z) asked for, nearest first, full near and massing further; resolves when all are in */
  let wasAt: { x: number; z: number } | null = null
  const wantTiles = (x: number, z: number, radius = MID + 1): Promise<void> => {
    const [cx, cz] = [Math.floor(x / TILE), Math.floor(z / TILE)]
    /*
     * ASK FOR WHAT IS AHEAD FIRST (BUGS.md #179). The ring is the same ring — extending it forward would
     * fetch tiles that the `keep` sweep below then drops again — but with the number of tiles in flight now
     * bounded, the ORDER decides what is ready when the rider gets there. Sorted by distance to the focus,
     * a tile entering the ring behind the rider competes with the one they are about to ride onto, and on a
     * fast descent (docs/DEMO.md corridor 1, California Street downhill) that is the tile that is late.
     *
     * The direction comes from where the focus has moved since the last call, a quarter of a second ago —
     * no heading convention to get wrong, and it is right for the orbit camera and the transit too. Half a
     * ring ahead: enough to win the tie, not so far that the tiles behind never come.
     */
    let lx = x, lz = z
    if (wasAt) {
      const dx = x - wasAt.x
      const dz = z - wasAt.z
      const d = Math.hypot(dx, dz)
      if (d > 1) { lx = x + (dx / d) * TILE * 2; lz = z + (dz / d) * TILE * 2 }
    }
    wasAt = { x, z }
    const jobs: [string, boolean, number][] = []
    for (let dz = -radius; dz <= radius; dz++) for (let dx = -radius; dx <= radius; dx++) {
      const d = Math.max(Math.abs(dx), Math.abs(dz))
      // the ring's membership and its level are the focus's; only the order is the direction of travel's
      const tx = (cx + dx) * TILE + TILE / 2
      const tz = (cz + dz) * TILE + TILE / 2
      jobs.push([tileKey(cx + dx, cz + dz), d <= VIEW + 2, Math.hypot(tx - lx, tz - lz)])
    }
    jobs.sort((p, q) => p[2] - q[2])
    /*
     * DROP WHAT IS OUT OF RANGE (BUGS.md #121). The old tile store kept the parsed JSON of every tile it has
     * ever fetched — buildings with their rings, streets, areas, the lot — and `forget()` existed but was
     * called from NOWHERE, so the raw data of every tile ever visited was retained for the session. Riding
     * hides it, because a rider crosses tiles slowly; JUMPING exposes it, because `__jump` and `?at=` sweep
     * in tiles from all over the city in seconds. Chrome's heap is a hard ~3 GB with no flag to raise it, so
     * the tab simply dies (owner, 2026-09-23: "it is crashing the game right now").
     *
     * Dropped one ring beyond the furthest thing that reads a tile (MID + 1), so a rider oscillating across a
     * boundary does not thrash: `bring()` refetches from the network cache if it comes back.
     */
    const keep = MID + 2
    for (const k of [...tileLevel.keys()]) {
      const [kx, kz] = k.split(',').map(Number)
      if (Math.max(Math.abs(kx - cx), Math.abs(kz - cz)) > keep) {
        tileLevel.delete(k)
        fullReady.delete(k)
        src.forget(k)
        prepared.tiles.delete(k)
        city.forget(k)
        const [dx, dz] = k.split(',').map(Number)
        city.terrain.dropTile(dx, dz)
        unfileTileEdges(k)
        for (const f of anyDrop) f(k)
      }
    }
    pruneMapGraph()
    return Promise.all(jobs.map(([k, full]) => bring(k, full))).then(() => undefined)
  }
  const first = startPoint(rides, index, opts)
  /*
   * START ON THE TILES YOU ARE STANDING ON, NOT ON ALL OF THEM (BUGS.md #164).
   *
   * This used to `await wantTiles(first.x, first.z)` at the default radius of MID + 1 = 7, which is a 15 x 15
   * block — 225 tiles fetched, parsed and ingested before the first frame could be drawn. The owner: "Loading
   * takes so long Chrome shows a dialog asking if you want to kill the process."
   *
   * Nine tiles is enough to stand on and to see the street you start on. The remaining 216 are exactly the
   * same call, unawaited: `bring()` already ingests each tile as it lands and notifies its listeners, because
   * tiles were always meant to stream — that is what the ring-dropping logic above exists for. So the rest of
   * the city fills in behind the player instead of in front of the loading screen.
   */
  const __t3 = performance.now()
  await wantTiles(first.x, first.z, 1)
  plog('wantTiles(radius1)', Math.round(performance.now() - __t3))
  void wantTiles(first.x, first.z)
  // from here on there is a frame to protect, so the tile work takes its slice of each one rather than all of it
  streaming = true
  mark('city')
  // (`?edit=1` or `?dev=1`: the inspector, ui/inspector.ts, which needs the buildings' ids on their meshes)
  const editing = new URLSearchParams(location.search).get('edit') === '1' || new URLSearchParams(location.search).get('dev') === '1'
  city.pickable = editing || new URLSearchParams(location.search).get('pick') === '1'
  // and the city beyond the box, as plain massing, so it does not stop at a field (render/fringe.ts)
  // (the bake leaves out of the fringe every building the city itself has)
  city.addLayer(fringeLayer(scene, region(pkg.region), city.terrain, ASSETS, new Set<number>()))
  mark('fringe')
  // the bare rock of the cliffs, in zones with `cliffs: true` (render/cliffs.ts)
  if (!off.has('cliffs')) {
    const cl = cliffsLayer(scene, index.zones ?? [], city.terrain, index.sea)
    if (cl) city.addLayer(cl)
  }
  // and Trail Trainer's boulders on them (render/boulders.ts), once their models have loaded
  if (!off.has('boulders')) {
    void bouldersLayer(scene, index.zones ?? [], city.terrain, index.sea, new URL('./', document.baseURI).href).then((l) => { if (l) city.addLayer(l) })
  }
  // the surf: on the sandy beaches rollers and swash, on the rocks (`water: 'waves'`) rollers and spray (render/beach-surf.ts)
  let beachCrowd: BeachCrowd | null = null
  if (index.sea !== undefined && index.sea !== null && !off.has('surf')) {
    const beach = beachSurfLayer(scene, city.terrain, index.sea, [...beachShore, ...rockShore])
    if (beach) city.addLayer(beach)
    // and the people on the sand, on towels, under umbrellas (render/beach-crowd.ts)
    if (beachShore.length && !off.has('beachcrowd')) {
      beachCrowd = new BeachCrowd(scene)
      city.addLayer(beachCrowd.layer(city.terrain, shoreFrame(beachShore), inBeachZone(index.zones ?? [])))
      const bc = beachCrowd
      ;(window as unknown as Record<string, unknown>).__beachLineup = (x: number, z: number) => bc.lineup(x, z, (a, b) => city.terrain.rawHeightAt(a, b))
    }
  }
  // café terraces on the pavement, where the region sets them out (render/terraces.ts)
  // the mid ring (PARIS_EXPAND §2): every building of a far tile as plain massing, so the city has a horizon
  if (!off.has('fringe')) {
    city.midBuild = (t) => [...massing(scene, [...t.buildings.map(asMassing), ...t.fringe],
      region(pkg.region), city.terrain, ASSETS, `mid:${t.key}`), ...(VIEW <= 1 ? midRoads(scene, (t as { midEdges?: typeof t.edges }).midEdges ?? t.edges, city.terrain, t.key) : [])]
  }
  // and people at their tables (render/cafe-diners.ts): off wherever the street crowd is; bodies baked after the crowd's
  const cafeDiners = region(pkg.region).furniture.terraces && !off.has('crowd') && !off.has('diners') && !off.has('life') ? new CafeDiners(scene) : null
  ;(window as unknown as Record<string, unknown>).__diners = () => cafeDiners?.stats()
  ;(window as unknown as Record<string, unknown>).__dinerSeats = () => cafeDiners?.allSeats()
  ;(window as unknown as Record<string, unknown>).__terraceGround = terraceGroundStats
  if (region(pkg.region).furniture.terraces) city.addLayer(terracesLayer(scene, city.terrain, cafeDiners))
  // street entertainers on the paved squares (render/street-entertainers.ts): mimes, statues, painters, jugglers, a slackline, unicycles
  const entertainers = !off.has('crowd') && !off.has('entertainers') && !off.has('life') ? new StreetEntertainers(scene, city.terrain, pkg.region ?? 'paris', pkg.origin) : null
  ;(window as unknown as Record<string, unknown>).__entertainers = () => entertainers?.stats()
  if (entertainers) city.addLayer(entertainers.layer())
  // buskers on the pavements and by metro entrances (render/buskers.ts): guitar, accordion, trumpet
  const buskers = !off.has('crowd') && !off.has('buskers') && !off.has('life') ? new Buskers(scene, city.terrain, pkg.region) : null
  ;(window as unknown as Record<string, unknown>).__buskers = () => buskers?.stats()
  ;(window as unknown as Record<string, unknown>).__buskerPin = (x?: number, z?: number) => { if (buskers) buskers.pinned = x === undefined || z === undefined ? null : { x, z } }
  if (buskers) city.addLayer(buskers.layer())
  // the market stalls' sellers and customers (render/market-stalls.ts): the same standing bodies, placed by the city's furniture
  const marketPeople = !off.has('crowd') && !off.has('market') && !off.has('life') ? new CafeDiners(scene, { clip: 'Idle_Loop', name: 'marketPerson', variants: 3 }) : null
  city.marketPeople = marketPeople
  ;(window as unknown as Record<string, unknown>).__market = () => marketPeople?.stats()
  mark('terraces')
  // the river's parapets and the bouquinistes on the quays (render/quays.ts)
  const quays = quaysLayer(scene, pkg, city.terrain, region(pkg.region).riverDrop ?? 0, region(pkg.region).lowerQuays, index.quayWalls)
  city.addLayer(quays)
  // the kerbed traffic islands OSM maps (render/traffic-islands.ts): absent from a package baked before them
  if (index.islands?.length && !off.has('islands')) {
    // (and the signal posts and lamps beside one stand on it: render/traffic-islands.ts islandSpot)
    setIslandRings(index.islands)
    city.addLayer(trafficIslandsLayer(scene, city.terrain, index.islands))
  }
  // the bridges, each built once from its outline in its own design (render/bridge-structures.ts, BUGS.md #37)
  city.addLayer(bridgeStructuresLayer(scene, pkg, city.terrain, region(pkg.region).riverDrop ?? 0,
    pkg.region === 'paris' ? PARIS_BRIDGES : {}, (id) => city.coversOutline(id), pkg.region === 'paris' ? undefined : STEEL_OVER_WATER))
  mark('quays')
  // the arches and covered ways that take streets through buildings (render/passages.ts)
  city.addLayer(passagesLayer(scene, city.terrain, pkg.region === 'paris'))
  // the stone galleries under the Rue de Rivoli's raised strips: piers, arches, balcony, hanging lanterns (render/arcades.ts)
  if (pkg.region === 'paris') city.addLayer(arcadesLayer(scene, city.terrain, pkg.region))
  // the suburban single-family houses of the Paris city (render/paris-houses.ts)
  if (pkg.region === 'paris') city.addLayer(parisHousesLayer(scene, city.terrain))
  // the buildings people steer by, marked by their kind: flags on the civic ones, towers on the churches (BUGS.md #41)
  city.addLayer(quickMarksLayer(scene, city.terrain, pkg.region))
  /*
   * PARIS'S PLACE MONUMENTS (render/paris/roundabout-monuments.ts): one in the middle of each roundabout the bake found,
   * unless a modelled landmark or a hand-made place is there already (the Bastille's column, the Étoile's arch).
   */
  if (pkg.region === 'paris' && index.roundabouts?.length) {
    const pr = new Projection(pkg.origin)
    const placed = landmarkList.filter((e) => e.lat !== undefined && e.lon !== undefined).map((e) => pr.toLocal({ lat: e.lat!, lon: e.lon! }))
    const hand = (RIDE_OVERRIDES.paris?.roundabouts ?? []).map((h) => ({ ...pr.toLocal({ lat: h.lat, lon: h.lon }), R: h.R }))
    const rings = index.roundabouts.map((r) => ({ ...pr.toLocal({ lat: r.lat, lon: r.lon }), r: r.r }))
    const m = roundaboutMonuments(scene, rings, (x, z) => city.terrain.heightAt(x, z),
      (x, z, r) => placed.some((p) => Math.hypot(p.x - x, p.z - z) < r) || hand.some((h) => Math.hypot(h.x - x, h.z - z) < h.R))
    if (m) console.log('[paris] place monuments', rings.length)
  }
  // OSM's flagpoles and what they fly (render/flags.ts, tools/flags.ts)
  if (!off.has('flags')) {
    const fp = new Projection(pkg.origin)
    void flagPoles(document.baseURI, opts.city).then((poles) => {
      if (poles.length) city.addLayer(flagsLayer(scene, poles, (lat, lon) => fp.toLocal({ lat, lon }), city.terrain))
    })
  }
  // moving water: the region's fountains, and a trickle from every Wallace fountain (render/fountains.ts)
  if (!off.has('fountains')) city.addLayer(wallaceLayer(scene, city.terrain))
  let fountains: Fountains | null = null
  if (!off.has('fountains')) {
    void fountainManifest(document.baseURI, pkg.region ? [opts.city, pkg.region] : [opts.city]).then((specs) => {
      const pr = new Projection(pkg.origin)
      fountains = new Fountains(scene, specs, (lat, lon) => pr.toLocal({ lat, lon }), city.terrain,
        (x, z) => city.waterLevelAt(x, z), () => landmarks?.placed ?? [])
    })
  }
  // the posters on the Morris columns, from the region's poster library (PARIS_EXPAND §6 item 9)
  if (!off.has('furniture')) city.addLayer(postersLayer(scene, city.terrain, pkg.region))
  // the péniches moored along the river (render/boats.ts)
  {
    // …drawn from the region's boat library, with the boats hand-placed off aerials (render/paris/hand-boats.json), when it has them
    const proj = new Projection(pkg.origin)
    const hand: LocalHandBoat[] = (regionKit(pkg.region).moorings ?? []).flatMap((t, i) => t.boats.map((h, j) => {
      const a = proj.toLocal({ lat: h.a[0], lon: h.a[1] }), b = proj.toLocal({ lat: h.b[0], lon: h.b[1] })
      return { ax: a.x, az: a.z, bx: b.x, bz: b.z, w: h.w, kind: h.kind, seed: 7001 + i * 131 + j * 17 }
    }))
    city.addLayer(boatsLayer(scene, city.terrain, regionKit(pkg.region).boats ?? null, hand))
  }
  // …and the boats under way on it (render/river-traffic.ts)
  let river: RiverTraffic | null = null
  // (a river line is a region with a river fleet — Paris and the Seine; San Francisco's boats run the bay's routes, below,
  // and asking it for a river.json was a 404 on every start)
  if (!off.has('life') && regionKit(pkg.region).fleet) void riverLine(document.baseURI, opts.city, src.stamp).then((pts) => { if (pts) river = new RiverTraffic(scene, pts, (x, z) => city.waterLevelAt(x, z),
    regionKit(pkg.region).fleet) })
  // …and on open water, the region's routes: San Francisco's ferries and sailboats (render/sf/boats.ts)
  const bay: RiverTraffic[] = []
  if (!off.has('life')) {
    const p = new Projection(pkg.origin)
    for (const r of regionKit(pkg.region).routes ?? []) {
      bay.push(new RiverTraffic(scene, r.points.flatMap(([lat, lon]) => { const q = p.toLocal({ lat, lon }); return [q.x, q.z] }),
        (x, z) => city.waterLevelAt(x, z), r.fleet))
    }
  }
  mark('passages')
  // the MÉTROPOLITAIN lettering on the Guimard entrances (render/metrosigns.ts)
  if (region(pkg.region).pointFurniture.metro === 'guimard') {
    city.addLayer(metroSignsLayer(scene, city.terrain, (x, z) => city.streetBearing(x, z), city.guimardAt ?? (() => true), (x, z) => city.metroSpot.get(`${x},${z}`) ?? null))
  }
  const sky = off.has('sky') ? null : new Sky(scene)
  // the Eiffel Tower's beacon and its sparkle, after dark (render/paris/eiffel-night.ts)
  const eiffelNight = pkg.region === 'paris' && !off.has('eiffelnight') ? EiffelNight.create(scene, pkg.origin, (x, z) => city.terrain.heightAt(x, z)) : null
  // airliners, helicopters, San Francisco's float planes and hot-air balloons (render/aircraft.ts); `?aircraft=N` busier
  const aircraft = off.has('aircraft') || off.has('life') ? null : new Aircraft(scene, pkg.region ?? '', pkg.origin,
    (x, z) => city.waterLevelAt(x, z) ?? city.terrain.heightAt(x, z), Number(new URLSearchParams(location.search).get('aircraft') ?? 1) || 1,
    (x, z, r) => {    // the tallest roof near a point, so low passes clear it
      let top = -Infinity
      for (const t of prepared.tiles.values()) for (const b of t.buildings) {
        if (b.ring.length < 6 || Math.abs(b.ring[0] - x) > r + 60 || Math.abs(b.ring[1] - z) > r + 60) continue
        top = Math.max(top, (b.baseY ?? city.terrain.heightAt(b.ring[0], b.ring[1])) + (b.height ?? (b.levels ? b.levels * 3.2 : 10)))
      }
      return top
    })
  // ground landmarks pave, as trees clearings (render/vegetation.ts `clear`)
  const clearingsEarly: { x: number; z: number }[][] = []
  let treesReady = false
  const bridgeRings = new Set<{ x: number; z: number }[]>()
  city.eachBridgeOutline((ring) => { bridgeRings.add(ring); clearingsEarly.push(ring); if (treesReady) trees.clear(ring, BRIDGE_CROWN_REACH) })
  let plantsClear: ((ring: { x: number; z: number }[]) => void) | null = null
  // the whole city as coarse blocks past the streamed tiles, shown from high up (render/far-massing.ts)
  // Settings → Far city: Auto is the High tier only (Paris: ~0.5 M triangles in view and 12 MB, not yet measured on a phone)
  // (?farmass loads it whatever the setting and quality, and shows it at street level too)
  const farMassForce = new URLSearchParams(location.search).has('farmass')
  const farCity = settings().farCity ?? 'auto'
  if (!off.has('farmass') && (farMassForce || farCity === 'on' || farCity === 'auto' && (opts.tier ?? 'desktop') === 'desktop')) {
    void FarMassing.load(scene, new URL(`cities/${opts.city}/v3/farmass.bin?b=${src.stamp}`, document.baseURI).href, TILE, () => MID,
      (x, z) => city.terrain.heightAt(x, z)).then((f) => {
      ;(window as unknown as { __farMass?: unknown }).__farMass = f
      // from high up the street's fog would wash the loaded city out whiter than the far blocks beyond it: thin it to theirs
      if (f) f.onShow = (on) => { farShown = on; setRegionFog(scene, placeAir()) }
      if (f) scene.onBeforeCameraRenderObservable.add((cam) => { if (cam === scene.activeCamera) f.update(cam, city.ringAt.x, city.ringAt.z, farMassForce) })
    })
  }
  const landmarks = off.has('landmarks') ? null
    // (the sea's level, from the index: `deckAbove` — the piers — places by it; without it every pier fell through to
    //  the drape on the sea bed and stood 3-10 m under the water, BUGS.md #258)
    : new Landmarks(scene, { ...pkg, skyline: withRuntimeSkyline(pkg, index.sea ?? 0), seaLevel: index.sea ?? null }, landmarkList, city.terrain, new URL(`landmarks/${pkg.region ?? opts.city}/`, document.baseURI).href)
  // each fitted to its own building as the tile with it arrives — the building as baked, before prepare took it out
  // the statues from the user's models, at most three in memory (render/statues.ts)
  // zoo animals at their hand-placed spots (render/zoo.ts): loaded only when the rider comes near one
  const zooWet = (() => {
    const look = waterLookup(wholeWater(pkg).map((a) => {
      const ring = unpackPoints(a.ring)
      let x0 = Infinity, x1 = -Infinity, z0 = Infinity, z1 = -Infinity
      for (const q of ring) { x0 = Math.min(x0, q.x); x1 = Math.max(x1, q.x); z0 = Math.min(z0, q.z); z1 = Math.max(z1, q.z) }
      return { ring, holes: (a.holes ?? []).map(unpackPoints), x0, x1, z0, z1, level: 0 }
    }))
    return (x: number, z: number) => look(x, z) !== null
  })()
  const zoo = off.has('zoo') ? null : new Zoo(scene, pkg.origin, city.terrain, new URL('models/', document.baseURI).href, HERDS, zooWet, (x, z) => city.waterLevelAt(x, z))
  // pigeons, crows, gulls, sparrows and doves on the pavements and in the parks (render/birds.ts, birdkit): a flock every
  // few minutes of riding; `?birds=1` puts one in every square, `?without=birds` none
  const birds = off.has('birds') || off.has('life') ? null : new Birds(scene, city, pkg.region ?? '', pkg.origin, new URLSearchParams(location.search).get('birds') === '1')
  ;(window as unknown as { __birds?: Birds | null }).__birds = birds
  // squirrels nearly everywhere there are trees, rabbits, foxes and coyotes in the woods and scrub, the cemetery cats of
  // Montmartre and Père-Lachaise (render/critters.ts, critterkit); `?critters=1` a group in every square, `?without=critters` none
  const critters = off.has('critters') || off.has('life') ? null : new Critters(scene, city, pkg.region ?? '', pkg.origin, new URLSearchParams(location.search).get('critters') === '1')
  ;(window as unknown as { __critters?: Critters | null }).__critters = critters
  /*
   * NEAR-FIELD GRASS (render/grass-near.ts, docs/GRASS-PLAN.md): cards and shells standing on the lawns round the rider, from
   * a mask of where each kind of grass is (render/grass-mask.ts). Desktop at full grass detail only; a 5 MP canvas takes the
   * Medium set (its cost is the shells' fill). `?grassnear=0|1|2` (off, Medium, High) wins; `?without=grassnear` none.
   */
  const grassNear = ((): { mask: GrassMask; near: GrassNear } | null => {
    const asked = new URLSearchParams(location.search).get('grassnear')
    const big = engine.getRenderWidth() * engine.getRenderHeight() > 3.5e6
    const q = asked !== null ? (asked === '0' ? null : asked === '1' ? 'medium' : 'high')
      : getGrassDetail() >= 2 && opts.tier === 'desktop' ? (big ? 'medium' : 'high') : null
    if (!q || off.has('grassnear')) return null
    const dry = city.dryZones
    const inRing = (r: number[], x: number, z: number): boolean => {
      let c = false
      for (let i = 0, j = r.length - 2; i < r.length; j = i, i += 2) {
        if ((r[i + 1] > z) !== (r[j + 1] > z) && x < (r[j] - r[i]) * (z - r[i + 1]) / (r[j + 1] - r[i + 1]) + r[i]) c = !c
      }
      return c
    }
    const mask = new GrassMask(scene, {
      heightAt: (x, z) => city.terrain.grassHeightAt(x, z),
      // (a formal garden's lawns are manicured, as the ground shader has them; its gravel and beds grow nothing)
      extra: (rect) => (city.gardenTiles()?.flatsIn(Math.floor(rect.x0 / 200 + 0.5), Math.floor(rect.z0 / 200 + 0.5)) ?? [])
        .map((f) => ({ ring: f.ring.flatMap((p) => [p.x, p.z]), type: f.kind === 'lawn' ? 1 : 0 })),
      dry: dry.length ? (x, z) => dry.some((d) => x >= d.bbox[0] && x <= d.bbox[2] && z >= d.bbox[1] && z <= d.bbox[3] && inRing(d.ring, x, z)) : undefined,
    })
    city.addLayer(mask.layer(1))
    ;(window as unknown as { __grassMask?: GrassMask }).__grassMask = mask   // read by godot-spike/tools/tex-capture.mjs
    // (group 3, the buildings' own: depth is cleared between groups, and there the hills' and the buildings' depth hides it)
    const near = new GrassNear(scene, mask, { quality: q, fieldGlsl: GRASS_FIELD_GLSL, cityFog: true, renderingGroupId: 3 })
    near.setLight(DAYLIGHT.sun.negate(), { sky: DAYLIGHT.skyColour, sunCol: DAYLIGHT.sunColour, fog: DAYLIGHT.fogColour, fogD: DAYLIGHT.fogDensity, expo: 1 })
    // (before each render rather than in the ride loop, so a frozen view and the orbit camera get it too; centred on the camera)
    scene.onBeforeRenderObservable.add(() => {
      const cam = scene.activeCamera?.globalPosition
      if (!cam) return
      mask.near(cam.x, cam.z)
      near.update(cam.x, cam.z, performance.now() / 1000)
    })
    return { mask, near }
  })()
  ;(window as unknown as { __grassNear?: unknown }).__grassNear = grassNear
  const statues = off.has('landmarks') ? null : new Statues(scene, await statueManifest(document.baseURI, opts.city, pkg.region),
    pkg.origin, city.terrain, new URL('./', document.baseURI).href, () => landmarks?.placed ?? [], index.sea ?? null)
  ;(window as unknown as { __statues?: unknown }).__statues = statues
  // (a statue model hides the stand-in's shadow by name, so those keep their own meshes: landmarks.ts LM_SHADOW_MERGE)
  if (statues && landmarks) landmarks.setShadowApart(statues.replacedNames)
  /** a pooled statue is the real figure: no generic street figure within this many metres of it */
  const STATUE_FIGURE_CLEAR = 6
  for (const p of statues?.positions ?? []) city.noFigureNear(p.x, p.z, STATUE_FIGURE_CLEAR)
  // Versailles's ornamental vases on their pedestals, from a static JSON (render/vases.ts; no rebake)
  const vases = off.has('landmarks') ? null : await Vases.load(scene, new URL('./', document.baseURI).href, pkg.region, pkg.origin, city.terrain,
    (index as { box?: { x0: number; x1: number; z0: number; z1: number } }).box)
  ;(window as unknown as { __vases?: unknown }).__vases = vases
  for (const p of vases?.positions ?? []) city.noFigureNear(p.x, p.z, 1.5)
  if (landmarks) {
    // a landmark that hand-builds a bridge or canopy suppresses the OSM way under it, the moment it is
    // placed and before any tile is handed over — see Landmarks.covers / City.coverRaised (BUGS.md #136)
    landmarks.onCover = (c) => city.coverRaised(c)
    landmarks.passagesFor = (ring) => city.passageWaysThrough(ring)
    // (the trees are made further down: a paving that arrives first is queued for them)
    landmarks.onGround = (ring) => { city.paveGround(ring); clearingsEarly.push(ring); if (treesReady) trees.clear(ring); plantsClear?.(ring) }
    landmarks.onFootprint = (ring) => { city.noFigureIn(ring); clearingsEarly.push(ring); if (treesReady) trees.clear(ring); plantsClear?.(ring) }
    landmarks.dryAt = (x, z) => city.dryAt(x, z)
    if (bridgeDecks.size > 0) city.modelDeck = (x, z) => bridgeDecks.drawn(x, z)
    for (const raw of seenRaw) landmarks.addTile(raw)
    anyTile.push((raw) => landmarks.addTile(raw))
    anyDrop.push((k) => landmarks.dropTile(k))
  }
  mark('landmarks')
  const rain = opts.weather === 'rain' && !off.has('rain') ? new Rain(scene) : null
  /*
   * The rider is steered through the RIDE graph (city/ridegraph.ts): the streets, with the footways, the
   * driveways and the junctions drawn as four nodes taken out. Everything else — the ground, the crowd,
   * the traffic, the signs — keeps the map graph. Built here, before the signs, because the corner plaques
   * go at the junctions the rider is actually asked about.
   */
  /*
   * The ride graph, with the city's hand-made corrections: the Place de la Bastille is a tangle of lanes and
   * islands that no rule untangles, so inside it the graph is a circle and spokes (city/overrides.ts).
   */
  const junctions: SignedJunction[] = []
  for (const [id, node] of rides.nodes) {
    if (!node.edges.some((arr) => rideExits(rides, id, arr).length >= 2)) continue
    const arms = node.edges.map((eid) => rides.edges.get(eid)!).filter((e) => e.name)
      .map((e) => ({ name: e.name!, bearing: departureBearing(rides, e.id, id), width: e.width, walk: e.walk }))
    if (arms.length > 0) junctions.push({ at: node.at, arms })
  }
  // the names of real places, on boards above the shopfronts, and the streets' own names at the corners
  const noSign = new Set(landmarkList.filter((e) => e.sign === false).flatMap(packedIds))
  // (Chinatown's shops invent their names in Chinese and Chinatown English: region shopDistricts)
  const shopRings = (region(pkg.region).shopDistricts ?? []).map((d) => ({ lang: d.lang, ring: d.ring.map(([lat, lon]) => new Projection(pkg.origin).toLocal({ lat, lon })) }))
  const insideShopRing = (r: { x: number; z: number }[], x: number, z: number): boolean => {
    let c = false
    for (let i = 0, j = r.length - 1; i < r.length; j = i++) if ((r[i].z > z) !== (r[j].z > z) && x < ((r[j].x - r[i].x) * (z - r[i].z)) / (r[j].z - r[i].z) + r[i].x) c = !c
    return c
  }
  const signs = off.has('signs') ? null : new Signs(scene, pkg.id, region(pkg.region), city.terrain, junctions, noSign,
    (x, z) => parkMap.contains(x, z, TILE), (x, z) => shopRings.find((d) => insideShopRing(d.ring, x, z))?.lang ?? null)
  if (signs) city.addLayer(signs)
  // the wayfinding boards' destinations: Paris's own signs name the big stations and places, as the Métro list does
  if (signs && pkg.region === 'paris') {
    const pr = new Projection(pkg.origin)
    signs.destinations = stationsFor('paris').map((st) => ({ name: st.name, ...pr.toLocal({ lat: st.lat, lon: st.lon }) }))
  }
  mark('signs')
  const level = opts.traffic ?? 'some'
  /*
   * CARS ARE BACK, and dense (owner, 2026-09-29), reversing 2026-09-21's "this is a fantasy with no cars": the
   * delivery game is a spoof of gridlock. Dense traffic that turns at junctions under lights and stop signs, the
   * rider held behind cars on narrow streets, and collisions in junctions (sim/traffic.ts, sim/signals.ts; the
   * rules are in memory streetrunner-traffic-rules). `?cars=0` turns road traffic off; trains, trams and cable
   * cars run either way (they are drawn by Life from the rails, not by Traffic).
   */
  /*
   * `?traffic=<n>` and `?crowd=<n>` take a NUMBER — a density, beyond the named levels — for measuring what
   * this renderer can carry (owner, 2026-09-26: "can we up traffic to much larger numbers of people and cars?
   * Just for a quick test"). `busy` is density 11 and `crowded` is 95 per km; a number replaces those and the
   * range is widened with it, because packing more into the same 220 m only fills the near band.
   *
   * The RENDER POOLS are sized from the same numbers below. Left at their defaults (90 cars, 3000 people) a
   * raised density silently caps at the pool and nothing says so, which would make the measurement a lie.
   */
  const numArg = (name: string): number | null => {
    const v = new URLSearchParams(location.search).get(name)
    const n = v === null ? NaN : Number(v)
    return Number.isFinite(n) && n > 0 ? n : null
  }
  const trafficN = numArg('traffic')
  // who may go at each junction: the renderer's lit junctions are the timed ones (sim/signals.ts)
  const signals = new Signals(graph, (id) => city.lit.has(id), (id) => city.litDecided(id))
  // the road signs (render/road-signs.ts): stop and give-way where the traffic above stops, one-way, hill, dead-end and a few
  // a block, in the region's own catalogue (signkit). Asked about only once a junction's lights are decided
  const roadSigns = off.has('roadsigns') || !region(pkg.region).roadSigns ? null : new RoadSigns(scene, region(pkg.region), city.terrain, graph,
    (id) => city.litDecided(id) ? signals.control(id) : null, (x, z) => parkMap.contains(x, z, TILE))
  if (roadSigns) { city.addLayer(roadSigns); (window as unknown as { __roadSigns: RoadSigns }).__roadSigns = roadSigns }
  // tiled tricolore and cocarde inlays in the Paris pavement (render/street-mosaics.ts); ?mosaics=0 or ?without=mosaics for none
  if (!off.has('mosaics') && !MOSAICS_OFF && region(pkg.region).roadSigns?.catalogue === 'fr') city.addLayer(new StreetMosaics(scene, city.terrain, pkg.origin))
  // how thick the traffic is, by zone (ZoneProps.traffic, a multiplier): Chinatown gridlocked, the Presidio quiet
  // (and how thick the CROWD is, ZoneProps.crowd, the same way: the parks full of walkers, the headlands empty)
  const zoneProp = (key: 'traffic' | 'crowd') => {
    const zs = (index.zones ?? []).filter((z) => typeof z.props[key] === 'number').sort((a, b) => b.priority - a.priority)
    return (p: { x: number; z: number }): number => {
      for (const z of zs) {
        const [x0, z0, x1, z1] = z.bbox
        if (p.x >= x0 && p.x <= x1 && p.z >= z0 && p.z <= z1 && inRing(z.ring, p.x, p.z)) return z.props[key]!
      }
      return 1
    }
  }
  const zoneFactor = zoneProp('traffic')
  const crowdZone = zoneProp('crowd')
  const trafficLevel = trafficN !== null
    ? { density: trafficN, range: Math.max(220, 40 * Math.sqrt(trafficN)) }
    : !opts.cars ? 'none' as const
    : (opts.traffic && opts.traffic !== 'some' ? opts.traffic : 'dense' as const)
  /*
   * MARKET STREET IS CAR-FREE (owner, 2026-10-03: "buses and taxis only … and streetcars … and delivery bikes"): from
   * 10th Street to the Embarcadero since 2020. 10th meets Market at about x = −490 in San Francisco's frame.
   */
  /** the full-detail ring reaches beyond the rider's own tile, so raised decks are drawn around them */
  const deckEverywhere = VIEW > 0
  const carFreeX = new Map<number, boolean>()
  const carFree = index.region === 'san-francisco' ? (e: { id: number; name?: string; points: { x: number; z: number }[] }): boolean => {
    if (e.name !== 'Market Street') return false
    let v = carFreeX.get(e.id)
    if (v === undefined) { v = e.points[Math.floor(e.points.length / 2)].x > -490; carFreeX.set(e.id, v) }
    return v
  } : undefined
  /*
   * AND NOTHING DRIVES ON AN ELEVATED ROAD ON THE PHONE TIERS.
   *
   * Owner, 2026-10-21, with a photograph of cars strung across the sky beside a viaduct that had drawn
   * properly, pillars and all, a hundred metres nearer: *"I think somehow we have to stop rendering cars
   * on freeways on iOS unless we fix this."*
   *
   * The deck IS drawn out here now — the mid ring stopped skipping raised ways earlier today — but not far
   * enough. Traffic was measured reaching 318 m from the rider while the mid ring is two tiles, and where
   * in its tile the rider happens to stand decides whether that 318 m is covered, so the last stretch is
   * sometimes road and sometimes sky. The owner also reports the ribbon sitting slightly off the real
   * deck, which is a second reason not to put cars on it: a flat ribbon has no kerb, camber or parapet to
   * line a car up against.
   *
   * So on a tier whose full-detail ring is the rider's own tile, elevated roads carry no traffic at all.
   * An empty viaduct reads as quiet. Cars hanging over a goods yard read as broken, and they are the first
   * thing anybody notices. Tunnels are unaffected: a bore is raised in the data but underground in fact,
   * and nobody can see into one.
   */
  /*
   * …and NO VEHICLE on a service way mapped THROUGH a building (a passage): a private parking aisle under the Muni
   * yard at Mariposa and York (owner, 2026-10-07: "a tunnel with cars coming out of it … it stores streetcars"), a
   * garage's ramps, a hotel's loading bay — 273 of them in San Francisco. Cars spawned in them and drove out of the
   * walls. Streets through a building (an arcade, a covered lane) are still driven.
   */
  /*
   * …and none on SUNSET DUNES, the Upper Great Highway from Lincoln Way to Sloat Boulevard, closed to cars and made a park
   * in 2025 (owner, 2026-10-07: "famous bikeways … streets for bikes only"). The bake still has it as the primary road it
   * was; the rider rides it as before. (JFK Promenade and the closed loop of Twin Peaks Boulevard are already a
   * cycleway and pedestrian ways in OSM, which no car drives.)
   */
  const dunes = index.region === 'san-francisco'
    ? ((p: Projection) => ({ zN: p.toLocal({ lat: 37.7655, lon: -122.509 }).z, zS: p.toLocal({ lat: 37.7354, lon: -122.507 }).z }))(new Projection(pkg.origin))
    : null
  const closed = (e: { kind?: string; service?: string; passage?: boolean; name?: string; points?: { x: number; z: number }[]
    raised?: boolean; bore?: boolean }): boolean => {
    /*
     * NOTHING DRIVES ON AN ELEVATED ROAD WHERE THE DECK IS NOT DRAWN EVERYWHERE TRAFFIC REACHES.
     *
     * Owner, 2026-10-21, with a photograph of cars strung across the sky beside a viaduct that had drawn
     * properly, pillars and all, a hundred metres nearer: *"I think somehow we have to stop rendering cars
     * on freeways on iOS unless we fix this."*
     *
     * The deck IS drawn out here now — the mid ring stopped skipping raised ways earlier today — but not
     * far enough. Traffic was measured reaching 318 m from the rider while the mid ring is two tiles, and
     * where in its tile the rider stands decides whether that 318 m is covered, so the last stretch is
     * sometimes road and sometimes sky. The owner also reports the ribbon sitting slightly off the real
     * deck, which is a second reason not to put cars on it.
     *
     * `closed`, not `carFree`: car-free only thins a street to buses and taxis at 40% density, which still
     * leaves things in the air. This excludes the edge outright. Tunnels are unaffected — a bore is raised
     * in the data but underground in fact, and nobody can see into one.
     */
    if (!deckEverywhere && e.raised === true && e.bore !== true) return true
    if (e.passage && e.kind === 'service') return true
    // nor a driveway or a car park's aisle: they lead into a building's garage, and the traffic drove into the wall
    // (owner, 2026-10-15, Minna Street: "truck going into a building … several on this block")
    if (e.kind === 'service' && (e.service === 'driveway' || e.service === 'parking_aisle' || e.service === 'drive-through')) return true
    if (dunes && e.name === 'Great Highway' && e.points?.length) {
      const z = e.points[Math.floor(e.points.length / 2)].z
      return z > dunes.zS && z < dunes.zN
    }
    return false
  }
  /*
   * SLOW STREETS (owner, 2026-10-07: "add slow streets"): SFMTA's corridors — Page, Sanchez, Noe, Lake, Clay, Cabrillo,
   * Shotwell and the rest, city/sf/slow-streets.json from sfmta.com, each between its two cross streets. Open to local
   * traffic, closed to through traffic: a car or two, not a street's worth (15%).
   */
  const slowSegs = index.region === 'san-francisco'
    ? ((p: Projection) => (SF_SLOW_STREETS as { name: string; from?: number[]; to?: number[] }[]).map((s) => ({
        name: s.name,
        a: s.from ? p.toLocal({ lat: s.from[0], lon: s.from[1] }) : null,
        b: s.to ? p.toLocal({ lat: s.to[0], lon: s.to[1] }) : null,
      })))(new Projection(pkg.origin))
    : []
  const slowAt = new Map<number, number>()
  const edgeFactor = (e: { id: number; name?: string; kind?: string; points: { x: number; z: number }[] }): number => {
    let f = slowAt.get(e.id)
    if (f !== undefined) return f
    // a SERVICE lane — a pier's road, a car park's aisle, an alley — carries a car or two, not a street's worth (owner,
    // 2026-10-17, Al Scoma Way on Pier 47: "tons of cars on a narrow pier… not a million cars going there", BUGS.md #297)
    f = e.kind === 'service' ? 0.25 : 1
    const m = e.points[Math.floor(e.points.length / 2)]
    for (const s of slowSegs) {
      if (s.name !== e.name) continue
      if (!s.a || !s.b) { f = 0.15; break }       // a whole alley (SoMa's)
      const dx = s.b.x - s.a.x, dz = s.b.z - s.a.z, L2 = dx * dx + dz * dz || 1
      const t = ((m.x - s.a.x) * dx + (m.z - s.a.z) * dz) / L2
      const off = Math.abs((m.x - s.a.x) * dz - (m.z - s.a.z) * dx) / Math.sqrt(L2)
      if (t > -0.01 && t < 1.01 && off < 60) { f = 0.15; break }
    }
    slowAt.set(e.id, f)
    return f
  }
  // a few kick scooters, vespas and motorcycles among the cars (sim/two-wheelers.ts); more vespas in France
  const twoWheelers = off.has('twowheelers') ? SHARES_NONE : region(pkg.region).roadSigns?.catalogue === 'fr' ? SHARES_PARIS : SHARES_SF
  const traffic = new Traffic(graph, trafficLevel, { signals, zoneFactor, carFree, closed, edgeFactor, twoWheelers })
  edgesInUse.push((out) => traffic.edgesInUse(out))
  const courtPlayers = new CourtPlayers()
  // the never-stuck squeeze THROUGH a standing car: only on a trainer, which cannot back up (sim/traffic.ts `squeeze`)
  // …and in the trainer modes (slow input: a rider who may have no controls at all, owner 2026-10-03) the squeeze comes
  // sooner — the hands-off soak (tools/trainer-soak.ts) stood 5–8 s at junctions behind buses standing in the box
  const handsOff = !!opts.platform || opts.input === 'slow'
  traffic.squeeze = handsOff
  if (handsOff) traffic.squeezeAfter = 2.5
  traffic.rechooseOn = true
  let lastRider: RiderNow | null = null
  /*
   * WEAVING (sim/traffic.ts `weave`, owner 2026-09-29: "that's the whole advantage of a bike in a gridlocked city"):
   * each frame, the free strip past stopped traffic nearest where the rider is; the navigator steers across to it.
   */
  let weaveShift: number | null = 0
  /** the offset the weave last chose (metres right of the line), for its hold against dithering */
  let weaveAt: number | null = null
  /*
   * The crowd's CYCLISTS are solid too (owner, 2026-10-02: "you can pass right through npc cyclists, unlike npc
   * walkers"). Catching one up is no crash — that was a crash every 50 s, so they were left out altogether — the rider is
   * held behind one in their strip, at its pace, until they steer or weave past; and a step into one is undone (below).
   */
  /*
   * …but never for good (owner, 2026-12-04: "the most common way I get permanently stuck if I leave the game running":
   * behind an NPC cyclist queued behind a car, or face to face with one coming the other way — crowd cyclists do not
   * yield to the rider, the weave did not see them, and neither the 5 s valve nor the last resort let one go). Held by
   * the same cyclist that is standing or coming at the rider for CYCLIST_VALVE s, the rider passes it (and the last
   * resort passes every cyclist round them); a passed cyclist stops being solid to the rider for CYCLIST_PASSED s.
   * Every hold needs a release a hands-off rider reaches: docs/NEVER-STUCK.md.
   */
  const CYCLIST_VALVE = 4, CYCLIST_PASSED = 15
  const passedCyclists = new Map<number, number>()
  let cyclistHeld: { id: number; since: number } | null = null
  const cyclistPassed = (id: number): boolean => {
    const until = passedCyclists.get(id)
    if (until === undefined) return false
    if (until > traffic.time) return true
    passedCyclists.delete(id)
    return false
  }
  const cyclistAhead = (r: RiderNow, shift: number): { gap: number; speed: number; id: number } | null => {
    const fx = Math.sin(r.heading), fz = Math.cos(r.heading)
    const rx = Math.cos(r.heading), rz = -Math.sin(r.heading)
    let best: { gap: number; speed: number; id: number } | null = null
    for (const w of crowd.all) {
      if (w.kind !== 'cycle' || (!off.has('cyclistvalve') && cyclistPassed(w.id))) continue
      const dx = w.at.x - r.at.x, dz = w.at.z - r.at.z
      const along = dx * fx + dz * fz
      if (along <= 0 || along > 25 || Math.abs(dx * rx + dz * rz - shift) > 0.9) continue
      if (w.y !== undefined && r.y !== undefined && Math.abs(w.y - r.y) > 3.5) continue
      const gap = Math.max(0, along - 1.9)
      if (!best || gap < best.gap) best = { gap, speed: Math.max(0, w.speed * Math.cos(w.heading - r.heading)), id: w.id }
    }
    return best
  }
  /** the crowd's cyclists near the rider, not passed, as bodies for the weave to steer round */
  const cyclistBodies = (r: RiderNow): Body[] => {
    const out: Body[] = []
    for (const w of crowd.all) {
      if (w.kind !== 'cycle' || !w.at || Math.abs(w.at.x - r.at.x) > 30 || Math.abs(w.at.z - r.at.z) > 30 || cyclistPassed(w.id)) continue
      if (w.y !== undefined && r.y !== undefined && Math.abs(w.y - r.y) > 3.5) continue
      out.push({ box: boxOf(w.at.x, w.at.z, w.heading, SIZE.bike), speed: w.speed, heading: w.heading })
    }
    return out
  }
  const cyclistInside = (box: ReturnType<typeof boxOf>, was: ReturnType<typeof boxOf>): boolean => {
    for (const w of crowd.all) {
      if (w.kind !== 'cycle' || Math.abs(w.at.x - box.x) > 4 || Math.abs(w.at.z - box.z) > 4 || (!off.has('cyclistvalve') && cyclistPassed(w.id))) continue
      const b = boxOf(w.at.x, w.at.z, w.heading, SIZE.bike)
      if (overlap(box, b) && !overlap(was, b)) return true
    }
    return false
  }
  const heldBy = (r: RiderNow): { gap: number; speed: number } | null => {
    const car = carHeldBy(r)
    const bike = cyclistAhead(r, weaveShift ?? 0)
    const holder = !bike ? car : !car || bike.gap < car.gap ? bike : car
    // the cyclist valve: its clock runs only while that cyclist stands or comes at the rider, close (only the frame's
    // one real look: not `probe` calls)
    if (bike && holder === bike && bike.speed < 1 && bike.gap < 3 && !off.has('cyclistvalve')) {
      if (cyclistHeld?.id !== bike.id) cyclistHeld = { id: bike.id, since: traffic.time }
      if (traffic.time - cyclistHeld.since > CYCLIST_VALVE) { passedCyclists.set(bike.id, traffic.time + CYCLIST_PASSED); cyclistHeld = null; return car }
    } else cyclistHeld = null
    return holder
  }
  const carHeldBy = (r: RiderNow): { gap: number; speed: number } | null => {
    const shift = weaveShift ?? 0
    const lead = traffic.leaderFor(r, shift)
    if (shift === 0 || Math.abs(shift) < 0.2) return lead
    // swinging out takes |shift| / 1.5 s (the navigator's sideways speed): no faster than covers the gap in that time
    const inWay = traffic.leaderFor(r, 0, true)
    if (!inWay) return lead
    /*
     * No faster than covers the gap left in the time it takes to swing clear — and with no 2 m/s floor any more (owner,
     * 2026-10-01: riding through cars). That floor rolled the bike into the bumper of a car standing in a junction faster
     * than it moved across. The sideways rate does not depend on the forward speed (Navigator: 1.5 m/s as long as the
     * bike is rolling at all), so a 0.12 m/s creep still swings out at full rate.
     */
    const cap = Math.max(0.12, (1.5 * Math.max(0, inWay.gap - 0.4)) / Math.abs(shift))
    const swing = { gap: 0, speed: cap }
    return !lead || swing.speed < lead.speed ? swing : lead
  }
  // the lights' live lamps, on the SAME clock the traffic obeys (with the traffic off, the lights still cycle)
  const lamps = off.has('furniture') ? null : new SignalLamps(scene)
  // San Francisco National Cemetery's headstones, as items (render/sf/cemetery.ts, BUGS.md #246)
  const cemetery = off.has('furniture') || index.region !== 'san-francisco' ? null : new Cemetery(scene, {
    proj: new Projection(pkg.origin),
    ground: (x, z) => city.terrain.heightAt(x, z),
    // the drives and paths across it (the street graph streamed in so far: it is built when the rider is near) and its
    // paved areas (the drives round the sections are mapped as areas as much as ways)
    ways: () => [...graph.edges.values()].map((e) => ({ points: e.points, half: e.width / 2 + (e.foot ? 0 : Math.max(0, e.walk ?? 0)) })),
    paved: () => pkg.areas.filter((a) => a.kind === 'paved').map((a) => unpackPoints(a.ring)),
    version: () => graph.edges.size,
  })
  // every other cemetery, from the region's manifest (render/cemeteries.ts, tools/cemeteries.ts): Paris's chapels and slabs,
  // Suresnes's crosses, Mission Dolores's headstones
  let cemeteries: Cemeteries | null = null
  if (!off.has('furniture')) {
    void cemeteryManifest(document.baseURI, pkg.region ? [opts.city, pkg.region] : [opts.city]).then((specs) => {
      if (!specs.length) return
      const pr = new Projection(pkg.origin)
      cemeteries = new Cemeteries(scene, specs, {
        toLocal: (lat, lon) => pr.toLocal({ lat, lon }),
        ground: (x, z) => city.terrain.heightAt(x, z),
        // (an unnamed footway is an alley between tomb rows: Père-Lachaise maps hundreds of them)
        ways: () => [...graph.edges.values()].map((e) => ({ points: e.points, half: e.width / 2 + (e.foot ? 0 : Math.max(0, e.walk ?? 0)), row: e.kind === 'footway' && !e.name && !e.crossing })),
        paved: () => pkg.areas.filter((a) => a.kind === 'paved').map((a) => unpackPoints(a.ring)),
        version: () => graph.edges.size,
      })
      ;(window as unknown as { __cemeteries?: unknown }).__cemeteries = cemeteries
    })
  }
  let lightClock = 0
  let collisions = 0
  // a few seconds' grace after a collision: knocked down twice in a row while getting up is not fun
  let graceUntil = 0
  let heldStill = 0
  /** when the rider last stopped against a standing car (cars are solid, below): the hint comes sooner then */
  let solidAt = -1e9
  /** seconds stalled while asking to move, whatever is in the way: past STALL_LIMIT the rider is let through it */
  let stalled = 0
  let stallFrom: { x: number; z: number } | null = null
  // (a trainer cannot back up: sooner)
  const STALL_LIMIT = handsOff ? 3 : 8
  /*
   * THE BIKE'S STEERING (owner, 2026-09-29: "no animation when the bike is nudging… it should tilt a bit, with a
   * smooth fade in and out, and the front wheel should turn… at intersections it just flops to an angle and flops
   * back. We need a turning model"). One model for corners, nudges and weaving alike, from the motion as DRAWN:
   *
   *   * heading: the direction the drawn point actually moves — so a sideways nudge turns the bike a little
   *     towards where it is going, instead of sliding it crabwise;
   *   * lean: into the turn by its lateral acceleration, tan φ = v·ω/g (ω the rate that heading turns), eased in
   *     and out over a fraction of a second rather than switched on at the arc's first metre;
   *   * steer: the bars, by the kinematic bicycle, tan δ = L·ω/v (L ≈ 1 m of wheelbase), eased the same way —
   *     at walking pace a small turn is a big angle of bar, at speed a big turn is a small one.
   */
  let pAt: { x: number; z: number } | null = null
  let pHeading = 0
  let pYaw = 0
  let pLean = 0
  let pSteer = 0
  const wrap = (a: number): number => Math.atan2(Math.sin(a), Math.cos(a))
  const bikePose = (dt: number, p: { x: number; z: number }, path: number, speed: number): { heading: number; lean: number; steer: number } => {
    const step = pAt ? Math.hypot(p.x - pAt.x, p.z - pAt.z) : Infinity
    // a jump, a teleport, a first frame, or getting off a cable car: start again, upright
    if (!pAt || dt <= 0 || step > speed * dt * 3 + 2) {
      pAt = { ...p }; pHeading = path; pYaw = 0; pLean = 0; pSteer = 0
      return { heading: path, lean: 0, steer: 0 }
    }
    let target = path
    // moving: the heading of the motion, never more than ~17° off the street's (a nudge is a gentle swerve: at 25°
    // it leaned 13°, measured, which read as a lurch)
    if (speed > 0.5 && step > 0.004) target = path + Math.max(-0.3, Math.min(0.3, wrap(Math.atan2(p.x - pAt.x, p.z - pAt.z) - path)))
    pAt = { ...p }
    const before = pHeading
    pHeading = wrap(pHeading + wrap(target - pHeading) * Math.min(1, dt * 6))
    const yaw = wrap(pHeading - before) / dt
    pYaw += (yaw - pYaw) * Math.min(1, dt * 5)
    // clockwise (a right turn) leans right, which the rider draws as a negative roll
    const lean = -Math.max(-0.35, Math.min(0.35, Math.atan((speed * pYaw) / 9.81)))
    pLean += (lean - pLean) * Math.min(1, dt * 5)
    // ×2.5: the true angle at riding speed is 1–4°, which nobody can see — a cartoon bike shows its steering
    const steer = speed > 0.3 ? Math.max(-0.5, Math.min(0.5, 2.5 * Math.atan((1.0 * pYaw) / Math.max(speed, 1.5)))) : pSteer * 0.9
    pSteer += (steer - pSteer) * Math.min(1, dt * 6)
    return { heading: pHeading, lean: pLean, steer: pSteer }
  }
  // the vehicle that last hit the rider: they stay put until it has cleared their way, so they never ride off
  // THROUGH it (owner, 2026-09-29: "you start moving BEFORE the car")
  let hitBy: Vehicle | null = null
  let hitUntil = 0
  /*
   * …but only while it is MOVING clear, and for a few seconds at most (owner, 2026-10-17: "after a car hits you, you
   * should be able to continue. right now you get stuck because you and the car are in a deadlock"). A car that hit the
   * rider and then stopped — at a light, behind the queue — held them for 12 s while it never cleared. A bumped car is
   * not solid to the rider (traffic.solidAt), so once it stands still they ride on round it or creep past.
   */
  const stillInWay = (r: RiderNow | null, now: number): boolean => {
    if (!hitBy || !r || now > hitUntil || hitBy.speed < 1) { hitBy = null; return false }
    const hb = boxOf(hitBy.at.x, hitBy.at.z, hitBy.heading, hitBy.kind === 'bus' ? SIZE.bus : SIZE.car)
    const fx = Math.sin(r.heading)
    const fz = Math.cos(r.heading)
    for (let d = 0; d <= 3; d += 0.5) if (overlap({ ...r.box, x: r.box.x + fx * d, z: r.box.z + fz * d }, hb)) return true
    hitBy = null
    return false
  }
  // the crowd's own density: `?crowd=crowded` for a Saturday; the traffic level otherwise
  const crowdN = numArg('crowd')
  // (`without=crowd`, iOS's ultra tier: nobody on the pavements; the cars still drive)
  const crowdLevel = off.has('crowd') ? 'none' : (new URLSearchParams(location.search).get('crowd') as 'none' | 'some' | 'busy' | 'crowded' | null) ?? level
  // the city's own colours and clothes for its people (Paris's darker, with its coats)
  if (new URLSearchParams(location.search).has('skaters')) crowdSkaters(Number(new URLSearchParams(location.search).get('skaters')) || 1)
  if (new URLSearchParams(location.search).has('prams')) crowdPrams(Number(new URLSearchParams(location.search).get('prams')) || 1)
  if (new URLSearchParams(location.search).has('chairs')) crowdChairs(Number(new URLSearchParams(location.search).get('chairs')) || 1)
  crowdLook(pkg.region, new URLSearchParams(location.search).has("dogs") ? Number(new URLSearchParams(location.search).get("dogs")) || 1 : undefined)
  wardrobeFor(pkg.region)
  const crowd = new Crowd(graph, crowdN !== null
    ? { perKm: crowdN, range: Math.max(260, 26 * Math.sqrt(crowdN)) }
    : crowdLevel, crowdZone)
  // (Paris: "just on a random paris block it's common to see 30 pedestrians, often more … More pedestrians than cars" —
  //  owner, 2026-10-29, from street view; three times the default, to be checked by counting a block in the city)
  //  — and then balanced against memory, owner: "just do your best to find a good balance": twice on its streets, the parks
  //  as anywhere else)
  if (pkg.region === 'paris') { crowd.cycling = 1.6; crowd.density = 2 }
  mark('crowd')
  edgesInUse.push((out) => crowd.edgesInUse(out))
  crowd.setWater(wholeWater(pkg).map((a) => ({ ring: unpackPoints(a.ring), holes: (a.holes ?? []).map(unpackPoints) })))
  /*
   * The pools follow the density asked for (see `numArg` above), with the shipped defaults when nothing is.
   * Generous multiples of the density, because the count is over the whole populated RANGE, not per km.
   */
  /*
   * Dense traffic needs pools to match: the default 90 cars silently capped it (a pool that is full just stops
   * drawing). A few kilometres of street are in range at once, and a zone can triple the density.
   */
  const dense = trafficN === null && opts.cars && trafficLevel !== 'none'
  const budget = (trafficN !== null || crowdN !== null)
    ? {
        cars: Math.min(20000, Math.max(90, Math.round((trafficN ?? 11) * 120))),
        buses: Math.min(2000, Math.max(16, Math.round((trafficN ?? 11) * 8))),
        people: Math.min(40000, Math.max(3000, Math.round((crowdN ?? 95) * 60))),
      }
    : dense ? { cars: 900, buses: 80, people: 3000 } : undefined
  // (Paris's crowd is twice the default on its streets: room for it, or a full pool just stops drawing people)
  const peopled = pkg.region === 'paris' && crowdN === null ? { ...(budget ?? { cars: 90, buses: 16, people: 3000 }), people: Math.max(budget?.people ?? 3000, 5000) } : budget
  if (peopled) console.log('[density] pools', peopled, 'traffic', trafficN, 'crowd', crowdN)
  // the cars and buses by carkit (render/street-fleet.ts); `?without=carkit` for the old stand-ins
  const life = new Life(scene, pkg as unknown as CityPackage, peopled, regionKit(pkg.region).stock, city.viaductStations, !off.has('carkit'), regionKit(pkg.region).cars)
  /** seconds to the next refresh of the parked cars round the rider (city/parking.ts) */
  let parkClock = 0
  /*
   * The parked cars (the car parks' and the kerb bays') are solid, as the standing traffic is, and the rider's planners
   * steer round them: they are handed to the traffic each refresh (sim/traffic.ts `setParked`), which owns them from
   * there — the weave, the side fence, the hold, the solid step and the stall valve (owner, 2026-11-04: "if a parked
   * car blocks your route you are stuck forever"). Only those within PARKED_NEAR metres: the planners look 40 at most.
   */
  const PARKED_NEAR = 80
  /** metres of air between the rider and the parked cars they ride past: a door opening (Navigator `capHome`) */
  const DOOR_CLEAR = 0.6
  traffic.parkedPlan = !off.has('parkplan')
  /*
   * SALESFORCE PARK'S GONDOLA (docs/SALESFORCE-PARK.md; the owner, 2026-10-02: "the gondola should be like a cable car
   * or streetcar"): a transit line of one cabin, shuttling between Salesforce Plaza and the park, boarded like the
   * cable cars. Not in OSM's railways, so its track is laid here, where the Transit Center model is placed.
   */
  {
    const e = landmarkList.find((x) => x.procedural === 'salesforceTransitCenter')
    if (e && e.lat !== undefined && e.lon !== undefined && pkg.region === 'san-francisco') {
      const pl = placement({ ...e, lat: e.lat, lon: e.lon }, new Projection(pkg.origin))
      const ends = [GONDOLA_TRACK.lower, GONDOLA_TRACK.upper]
      const pts = Array.from({ length: 6 }, (_, i) => {
        const f = i / 5
        const m = { x: ends[0].x + f * (ends[1].x - ends[0].x), z: ends[0].z + f * (ends[1].z - ends[0].z) }
        const w = toWorld(pl, m)
        return { x: w.x, z: w.z, y: pl.baseY + ends[0].y + f * (ends[1].y - ends[0].y) }
      })
      life.addRails([{ id: -573719373, kind: 'tram', gondola: true, points: pts.flatMap((p) => [p.x, p.z]), heights: pts.map((p) => p.y) } as PackedRail])
    }
  }
  /*
   * Which way each street track runs (render/life.ts `trackDirection`): the street nearest the middle of the track, and
   * which side of it the track lies on — on the right of the way it runs, as the traffic keeps right. A track within
   * half a metre of the street's centre line is a single track, run both ways. Asked once per train, once its street
   * is in.
   */
  life.trackDirection = (pts) => {
    let n = 0
    for (let i = 1; i < pts.length; i++) n += Math.hypot(pts[i].x - pts[i - 1].x, pts[i].z - pts[i - 1].z)
    let acc = 0, mid = pts[0], dir = { x: 0, z: 1 }
    for (let i = 1; i < pts.length; i++) {
      const l = Math.hypot(pts[i].x - pts[i - 1].x, pts[i].z - pts[i - 1].z)
      if (acc + l >= n / 2) { const t = (n / 2 - acc) / (l || 1); mid = { x: pts[i - 1].x + (pts[i].x - pts[i - 1].x) * t, z: pts[i - 1].z + (pts[i].z - pts[i - 1].z) * t }; dir = { x: (pts[i].x - pts[i - 1].x) / (l || 1), z: (pts[i].z - pts[i - 1].z) / (l || 1) }; break }
      acc += l
    }
    let best: { d: number; q: { x: number; z: number }; e?: Edge } | null = null
    for (const id of city.edgesNear(mid.x, mid.z)) {
      const e = graph.edges.get(id)
      if (!e || e.foot) continue
      for (let i = 1; i < e.points.length; i++) {
        const a = e.points[i - 1], b = e.points[i]
        const dx = b.x - a.x, dz = b.z - a.z
        const t = Math.max(0, Math.min(1, ((mid.x - a.x) * dx + (mid.z - a.z) * dz) / (dx * dx + dz * dz || 1e-9)))
        const q = { x: a.x + dx * t, z: a.z + dz * t }
        const d = Math.hypot(mid.x - q.x, mid.z - q.z)
        if (d < 12 && (!best || d < best.d)) best = { d, q, e }
      }
    }
    if (!best) return undefined
    // a single track down the middle, run both ways: still on the lane line to the right of whichever way it goes
    if (best.d < 0.5) return { dir: null, d: best.d, lane: best.e ? laneOf(best.e) : 0 }
    /*
     * A ONE-WAY street (owner, 2026-10-16: "cable cars seem to get stuck a lot. probably just pointing the wrong
     * direction"): every lane runs the street's way, so the track does too, wherever it lies across the street — the
     * right-of-centre rule below sent a cable car on Jackson or Washington against all the traffic, held behind it for
     * good. It runs the way the street runs, and stays on its own track.
     */
    if (best.e?.oneway) {
      const ep = best.e.points
      let sx = 0, sz = 0
      for (let i = 1; i < ep.length; i++) { sx += ep[i].x - ep[i - 1].x; sz += ep[i].z - ep[i - 1].z }
      if (best.e.onewayBack) { sx = -sx; sz = -sz }
      return { dir: sx * dir.x + sz * dir.z >= 0 ? 1 : -1, d: best.d, lane: best.d, keep: true }
    }
    // the right of the direction a→b is (dz, −dx): the track to the right of the street's line, it runs a→b
    const side = (mid.x - best.q.x) * dir.z - (mid.z - best.q.z) * dir.x
    // and onto the traffic's lane line for that street: `laneOf` to the right of its way, from `best.d` now
    return { dir: side > 0 ? 1 : -1, d: best.d, lane: best.e ? laneOf(best.e) : 0 }
  }
  // street tunnels (render/tunnels.ts): the inside drawn only with the camera in it, the mouths otherwise
  const tunnels = new Tunnels(scene, city.terrain, pkg.region === 'san-francisco' ? SF_TUNNELS : {})
  onTile((a) => tunnels.add(a.ready.edges))
  ;(window as unknown as Record<string, unknown>).__tunnels = tunnels
  // the tram track in the street, and the wires over the electric track (render/street-rails.ts, overhead.ts)
  city.addLayer(streetRailsLayer(scene, city.terrain, pkg.region === 'paris'))
  // the public stairways as stairs (render/stairs.ts)
  city.addLayer(stairsLayer(scene, city.terrain, pkg.region === 'san-francisco' ? SF_STAIRWAYS : {}, (x, z) => city.inCover(x, z),
    (region(pkg.region).rainbowStairs ?? []).map((r) => ({ ...new Projection(pkg.origin).toLocal({ lat: r.lat, lon: r.lon }), radius: r.radius }))))
  const overhead = off.has('life') ? null : new OverheadLines(scene, city.terrain)
  // (its poles keep clear of the point furniture and the standalone models — shelters, kiosks: render/overhead.ts)
  if (overhead) overhead.blocked = (x, z) => city.furnitureNear(x, z, 1.6)
    || (landmarks?.standalone() ?? []).some((p) => Math.hypot(p.x - x, p.z - z) < p.r)
  onTile((a) => {
    // the tram stops first, so the tile's own lines find them
    life.addStops((a.ready.furniture ?? []).filter((f) => f.kind === 'tramstop'))
    life.addRails(a.ready.rails)
    overhead?.addRails(a.ready.rails, a.ready.key)
  })
  mark('life')
  // `?without=rider` is how the city is compared with and without the avatar kit, which brings its own
  // lighting and image-processing opinions along with the body
  /*
   * WHO THE RIDER IS.
   *
   * On Dandyhorse it is the player: their own avatar, so the person on the bike is recognisably them
   * (owner, 2026-10-20). Their clothes are still dressed for the city — trousers on a bike, because a
   * skirt hangs through the saddle — since that is about the bike rather than about taste.
   *
   * Everywhere else it is a different body every load (owner, 2026-10-03: "we had decided to make the
   * avatar random (with random clothes) on each load. That's a fun little gimmick"). Frozen shots keep
   * the preset so they repeat; `?rider=<n>` picks a seed.
   */
  const riderSeed = new URLSearchParams(location.search).get('rider')
  const dressFor = opts.device === 'bike' ? -1 : 0
  const riderSpec = opts.playerAvatar && riderSeed === null
    ? cityClothes(normalizeSpec(opts.playerAvatar), 0, dressFor)
    : opts.freeze && riderSeed === null ? undefined
      : (() => { const seed = riderSeed !== null ? Number(riderSeed) : Math.floor(Math.random() * 1e9); return cityClothes(randomSpec(seed), seed, dressFor) })()
  const rider = off.has('rider') ? null
    : Rider.create(scene, opts.device, { ...(riderSpec ? { spec: riderSpec } : {}), expressions: tier.expressions })
  /*
   * Every stranger is a real avatar-kit body, drawn by baked vertex animation (render/crowd-baked.ts).
   * The variants are built only once the rider's own body is on screen: the kit builds one body at a
   * time, and strangers queued ahead of the player meant the player rode the first seconds of every
   * session as a shadow with no one above it. Until they exist, the crowd is drawn as boxes.
   */
  let strangers: BakedCrowd | null = null
  let dogs: DogWalks | null = null
  let cableRiders: CableRiders | null = null
  /** the SkyStar wheel at Fisherman's Wharf (render/sf/ferris.ts): turning, and boarded with B */
  // and La Grande Roue de Paris at the Concorde, the same ride with its own legs
  const wheelSpec = pkg.region === 'san-francisco' ? SKYSTAR : pkg.region === 'paris' ? ROUE_DE_PARIS : null
  // (and in Paris the two tethered balloons, up and down every few minutes: render/paris/balloons.ts)
  const skystar = wheelSpec && !off.has('life') ? (() => {
    const proj = new Projection(pkg.origin)
    const p = proj.toLocal({ lat: wheelSpec.lat, lon: wheelSpec.lon })
    const all: BoardRide[] = [new FerrisWheel(scene, p.x, p.z, city.terrain.heightAt(p.x, p.z), wheelSpec)]
    if (pkg.region === 'paris') for (const b of [BALLON_DE_PARIS, VASQUE]) {
      const q = proj.toLocal({ lat: b.lat, lon: b.lon })
      all.push(new Balloon(scene, q.x, q.z, city.terrain.heightAt(q.x, q.z), b))
    }
    return new Rides(all)
  })() : null
  /** every group of people built (the street crowd and those chained after it): the loading screen waits for it (START_HOLD) */
  let peopleDone = off.has('life')
  void (rider?.ready ?? Promise.resolve()).then(() => {
    ;(window as unknown as { riderReady?: boolean }).riderReady = true
    ;(window as unknown as { __rider?: unknown }).__rider = rider
    if (off.has('life')) return
    const c = new BakedCrowd(scene, opts.bodies ?? tier.bodies, !off.has('crowd'))
    c.hurry = () => START_HOLD && loading !== null
    /*
     * The cable cars' passengers (render/cable-riders.ts), built after the street crowd: one body at a time.
     *
     * Off wherever the street crowd is. They were not: `without=crowd` emptied the pavements and the ultra
     * tier asked for `bodies: 0`, and four full kit bodies were still built to sit in the cable cars —
     * measured as four more avatars' worth of morph deltas and textures on the tier with the tightest
     * ceiling of all. A passenger is a stranger like any other.
     */
    if (!off.has('crowd') && !off.has('cableriders')) void c.ready.then(() => { cableRiders = new CableRiders(scene) })
    void c.ready.then(() => cafeDiners?.start()).then(() => marketPeople?.start()).then(() => entertainers?.start()).then(() => buskers?.start())
      .finally(() => { peopleDone = true; mark('people') })
    void c.ready.then(() => {
      mark('crowd')
      strangers = c
      // some strangers walk a dog on a lead (render/dog-walks.ts, dogkit dogs; who has one: sim/crowd.ts `dogShare`)
      if (!off.has('crowd') && !off.has('dogs')) {
        const d = new DogWalks(scene, pkg.region)
        dogs = d
        ;(window as unknown as { __dogs?: DogWalks }).__dogs = d
      }
      ;(window as unknown as { crowdReady?: boolean }).crowdReady = true
    })
  })
  const floraOf = regionKit(pkg.region).flora
  const trees: Vegetation = new Vegetation(scene, city.terrain, new URL('trees/', document.baseURI).href,
    floraOf?.((x, z) => new Projection(pkg.origin).toLatLon({ x, z })), opts.veg ?? CANOPY, opts.vegMerge !== false)
  trees.farCrowns = pkg.region === 'paris'
  if (!off.has('trees')) city.addLayer(trees.layer())
  quays.plantWith((k, ps) => trees.setTrees(k, ps))
  treesReady = true
  for (const r of clearingsEarly) trees.clear(r, bridgeRings.has(r) ? BRIDGE_CROWN_REACH : 0)
  mark('vegetation')
  // the models are a few megabytes, so the ride starts without them and they appear when they arrive
  // (`treesReady`: the shot tools wait for it — SF's forms are forty-odd models and take a while)
  if (!off.has('trees')) {
    void trees.load().catch((e) => console.warn('vegetation did not load:', e))
      .finally(() => { (window as unknown as Record<string, unknown>).treesReady = true })
  } else (window as unknown as Record<string, unknown>).treesReady = true
  // the shrubs and flower beds in the parks (render/plants.ts, PARIS_EXPAND §6 item 8)
  const plants = new Plants(scene, city.terrain, new URL('plants/', document.baseURI).href)
  // the zoo's enclosures dress themselves with the plants' boulders and shrubs
  if (zoo && !off.has('trees') && !off.has('plants')) zoo.plant = (list) => plants.addPlants(list)
  // which shrubs grow where, by zone (map format v3; a v2 city has none and gets the defaults everywhere)
  if (index.zones?.length) plants.zones = new PlantZones(index.zones)
  if (pkg.region === 'paris') plants.woodWalls = true
  // (the clearings the landmarks have asked for so far, and every one from now on)
  for (const r of clearingsEarly) plants.clearings.push(r)
  // (a formal garden has only its planned plants: render/garden.ts draws them)
  for (const r of index.garden?.formal ?? []) plants.clearings.push(unpackPoints(r))
  plantsClear = (ring) => plants.clear(ring)
  const plantsOn = !off.has('trees') && !off.has('plants')
  if (plantsOn) {
    city.addLayer(plants.layer())
    void plants.load().catch((e) => console.warn('plants did not load:', e))
    ;(window as unknown as Record<string, unknown>).__plants = plants
  }
  // skyparks (docs/SKYPARKS.md): a landmark builder can plant a raised deck on itself (Salesforce Park, on
  // the Transit Center's roof); its ring only exists once the landmark's own tile has arrived, so this is
  // drained a few at a time below rather than read once here
  let decksPlanted = 0
  let plantsPlaced = 0
  life.gradeAt = (x, z) => city.deckAt(x, z)

  const controls: Controls = opts.platform ?? new LocalControls(() => opts.device)
  // ?start=<edgeId> drops the rider onto a particular street, which is how the shot harness samples the
  // city: road rendering goes wrong at junctions, and the start point is on a quiet straight.
  /*
   * Places are still named by MAP edge ids (the package's start, ?start=, the shot harness), and `locate`
   * finds them on the ride graph; a map edge the ride graph does not cover (a footway on a bike) falls back
   * to the city's own start.
   */
  const wanted = opts.at ? nearestStart(opts.at)
    : opts.startEdge && graph.edges.has(opts.startEdge)
      ? locate(rides, graph, opts.startEdge, graph.edges.get(opts.startEdge)!.length * 0.35) : null
  /** The rideable street nearest a lat/lon, and how far along it, for `?at=`. */
  /*
   * THE WHOLE CITY, NOT THE TILES YOU HAVE ALREADY LOADED (BUGS.md #178).
   *
   * This searched `graph.edges` — the STREAMED city graph, which holds only the tiles fetched so far — so a
   * jump could only ever land somewhere already loaded. The large map draws the whole city from the baked
   * ride graph (`minimap.setRide`), so the Embarcadero and Chase Center are plainly visible on it and simply
   * would not accept a jump. The owner: "the map window seems to show the much older box... I can't jump to
   * Embarcadero or Chase Center on the map as they are outside the OLD box." There was no old box; there was
   * the edge of what had streamed, which looks just like one.
   *
   * `rides` is global and baked, and carries every edge's points, so the nearest rideable point can be found
   * anywhere in the city without a tile being present. `locate()` cannot help here — it resolves a STREAMED
   * map edge back to its ride edge and returns null when the tile is absent — so the ride edge is used
   * directly, which is what `placeAt` wants anyway. Tiles for the destination stream in straight after, from
   * the `city.update` that follows the jump.
   */
  function nearestStart(ll: { lat: number; lon: number }): ReturnType<typeof locate> {
    const p = new Projection(pkg.origin).toLocal(ll)
    let onRide: { id: number; s: number; d: number } | null = null
    // (from the columns, not `e.points`: a sweep of every edge's points would rebuild them all — city/ridebin.ts)
    const rc = rideColumns(rides)
    for (let ei = 0; ei < rc.ids.length; ei++) {
      let run = 0
      for (let i = rc.pOff[ei] + 1; i < rc.pOff[ei + 1]; i++) {
        const ax = rc.px[i - 1], az = rc.pz[i - 1]
        const dx = rc.px[i] - ax
        const dz = rc.pz[i] - az
        const len = Math.hypot(dx, dz) || 1e-6
        const t = Math.max(0, Math.min(1, ((p.x - ax) * dx + (p.z - az) * dz) / (len * len)))
        const d = Math.hypot(p.x - ax - dx * t, p.z - az - dz * t)
        if (!onRide || d < onRide.d) onRide = { id: rc.ids[ei], s: run + len * t, d }
        run += len
      }
    }
    return onRide ? { edgeId: onRide.id, s: onRide.s, reversed: false } : null
  }


  const start = wanted ?? locate(rides, graph, pkg.start.edgeId, pkg.start.s)
    ?? { edgeId: rides.edges.keys().next().value!, s: 0, reversed: false }
  const nav = new Navigator(rides, start, rideExits)
  // the showcase start faces its view: turned round if the street was found running the other way
  if (showcase && Math.cos(nav.heading() - showcase.heading) < 0) nav.turnAround()
  nav.fast = opts.input !== 'slow' && !!controls.steerAxis
  // slow input: ↑ cancels a signalled turn that has not latched yet, rather than adding power (src/controls.ts)
  if (controls instanceof LocalControls) controls.turnPending = () => !nav.fast && !nav.isCommitted && nav.requested !== 'straight'
  // fast input: the direction held last frame, so a fresh press is also a tap (a turn just ahead, however brief)
  let lastAxis: -1 | 0 | 1 = 0
  // the ride graph drawn on the ground, for seeing how a junction really works (J; render/pathmap.ts)
  const paths = new PathMap(scene, rides, city.terrain, rideExits)
  mark('pathmap')
  // the quiet overlay is on by default (BUGS.md #30); ?paths=1 starts with the full one
  paths.setMode(opts.paths ? 'full' : 'subtle')
  // `?advance=40&turn=right&freeze=1` photographs the rider part-way round a corner: frozen, nothing moves,
  // so the corner has to be ridden up to before the first frame
  if (opts.advance) {
    nav.request(opts.turn ?? 'straight')
    for (let m = 0; m < opts.advance; m += 0.25) nav.advance(Math.min(0.25, opts.advance - m), 4.2)
  }
  const ride = new Ride()
  const play = MODES[opts.mode ?? 'debug']
  ride.speedup = opts.speedup && opts.speedup > 0 ? opts.speedup : play.speedup
  /*
   * COUCH MODE's energy bar (sim/energy.ts): the watts typed with ↑/↓ are paid for out of it, and an empty bar caps
   * them until it has refilled a little. Shown under the speed.
   */
  // no energy bar in dev mode (?dev=1): testing wants unlimited power (owner, 2026-11-16, PARIS_BUGS #313)
  const energy = play.energy && new URLSearchParams(location.search).get('dev') !== '1' ? new Energy() : null
  // the bottom-left corner: the energy bar and the cash, side by side in one row, so neither can be drawn over the
  // other however wide the bar's label grows ("energy · spent"; owner, 2026-10-14: overlapping there)
  const corner = document.createElement('div')
  corner.className = 'sr-corner'
  if (!opts.freeze) document.body.appendChild(corner)
  const energyBar = energy && !opts.freeze ? (() => {
    const el = document.createElement('div')
    el.className = 'sr-energy'
    el.innerHTML = '<span class="label">energy</span><span class="track"><span class="fill"></span></span>'
    corner.appendChild(el)
    return { el, fill: el.querySelector('.fill') as HTMLElement }
  })() : null
  const hud = new Hud(document.getElementById('hud')!, () => (controls.press ? controls.press('back') : nav.turnAround()))
  // the turn arrows only where turns are picked at junctions (owner, 2026-10-14: "not needed in couch mode")
  hud.pickingTurns(!nav.fast)
  // (units: Menu → Settings → Display, the region's own by default — set with the menu, below)

  /*
   * THE DELIVERY GAME (src/game/delivery.ts, 2026-09-29): a job offer pops up — pick up at one building, deliver to
   * another, both within a kilometre — and the rider takes it (Y) or not (X, or just ignore it: then it is a free
   * ride and nothing at all happens). The logic is its own module; what it asks of the city is answered here.
   */
  const shorten = (n: string): string => n.replace(/\bStreet\b/, 'St').replace(/\bAvenue\b/, 'Ave')
    .replace(/\bBoulevard\b/, 'Blvd').replace(/\bDrive\b/, 'Dr').replace(/\bPlace\b/, 'Pl').replace(/\bTerrace\b/, 'Ter')
  // the named intersections, gridded, rebuilt when the street graph has grown (tiles stream in)
  let junctionGrid = new Map<string, { x: number; z: number; name: string }[]>()
  let gridFor = -1
  const namedJunctions = (): Map<string, { x: number; z: number; name: string }[]> => {
    if (gridFor === graph.nodes.size) return junctionGrid
    gridFor = graph.nodes.size
    junctionGrid = new Map()
    for (const n of graph.nodes.values()) {
      const named: { name: string; w: number }[] = []
      for (const id of n.edges) {
        const e = graph.edges.get(id)
        if (!e || e.foot || !e.name) continue
        const nm = shorten(e.name)
        if (!named.some((q) => q.name === nm)) named.push({ name: nm, w: e.width })
      }
      if (named.length < 2) continue
      named.sort((a, b) => b.w - a.w)
      const k = `${Math.floor(n.at.x / 100)},${Math.floor(n.at.z / 100)}`
      const l = junctionGrid.get(k) ?? junctionGrid.set(k, []).get(k)!
      l.push({ x: n.at.x, z: n.at.z, name: `${named[0].name} & ${named[1].name}` })
    }
    return junctionGrid
  }
  // the nearest point of a street the rider can ride (not a tunnel, not a raised deck) to any wall of a footprint:
  // how far a building is from the street, and where its "door" is for the beacon's marker on the street
  /*
   * The ridable segments in a STREET_CELL grid, rebuilt when the graph grows (2026-12-09: streetPoint walked every edge of the
   * streamed graph for each building the delivery game weighed — one call a building, 50–75 ms frames). A segment is filed in
   * every cell its box ± STREET_REACH touches, so a query reads exactly the segments the old 40 m box reject let through.
   */
  const STREET_CELL = 50, STREET_REACH = 40
  type Seg = { ax: number; az: number; bx: number; bz: number }
  let segGrid = new Map<number, Seg[]>(), segGridFor = -1
  const segCell = (cx: number, cz: number): number => (cx + 32768) * 65536 + (cz + 32768)
  const segsNear = (x0: number, x1: number, z0: number, z1: number): Seg[][] => {
    if (segGridFor !== graph.edges.size) {
      segGrid = new Map()
      for (const e of graph.edges.values()) {
        if (e.raised || e.tunnel) continue
        const p = e.points
        for (let k = 1; k < p.length; k++) {
          const g: Seg = { ax: p[k - 1].x, az: p[k - 1].z, bx: p[k].x, bz: p[k].z }
          for (let cx = Math.floor((Math.min(g.ax, g.bx) - STREET_REACH) / STREET_CELL); cx <= Math.floor((Math.max(g.ax, g.bx) + STREET_REACH) / STREET_CELL); cx++)
            for (let cz = Math.floor((Math.min(g.az, g.bz) - STREET_REACH) / STREET_CELL); cz <= Math.floor((Math.max(g.az, g.bz) + STREET_REACH) / STREET_CELL); cz++) {
              const c = segCell(cx, cz), l = segGrid.get(c)
              if (l) l.push(g); else segGrid.set(c, [g])
            }
        }
      }
      segGridFor = graph.edges.size
    }
    const out: Seg[][] = []
    for (let cx = Math.floor(x0 / STREET_CELL); cx <= Math.floor(x1 / STREET_CELL); cx++)
      for (let cz = Math.floor(z0 / STREET_CELL); cz <= Math.floor(z1 / STREET_CELL); cz++) { const l = segGrid.get(segCell(cx, cz)); if (l) out.push(l) }
    return out
  }
  // the nearest point of a street the rider can ride (not a tunnel, not a raised deck) to any wall of a footprint:
  // how far a building is from the street, and where its "door" is for the beacon's marker on the street
  const streetPoint = (ring: number[]): { d: number; x: number; z: number } => {
    let x0 = Infinity, x1 = -Infinity, z0 = Infinity, z1 = -Infinity
    for (let i = 0; i < ring.length; i += 2) { x0 = Math.min(x0, ring[i]); x1 = Math.max(x1, ring[i]); z0 = Math.min(z0, ring[i + 1]); z1 = Math.max(z1, ring[i + 1]) }
    const best = { d: Infinity, x: ring[0], z: ring[1] }
    const seen = new Set<Seg>()
    for (const l of segsNear(x0, x1, z0, z1)) for (const g of l) {
      if (seen.has(g)) continue
      seen.add(g)
      // a cheap reject: the segment is nowhere near the footprint's box
      if (Math.min(g.ax, g.bx) > x1 + STREET_REACH || Math.max(g.ax, g.bx) < x0 - STREET_REACH || Math.min(g.az, g.bz) > z1 + STREET_REACH || Math.max(g.az, g.bz) < z0 - STREET_REACH) continue
      const dx = g.bx - g.ax, dz = g.bz - g.az, l2 = dx * dx + dz * dz || 1e-9
      for (let i = 0; i < ring.length; i += 2) {
        const t = Math.max(0, Math.min(1, ((ring[i] - g.ax) * dx + (ring[i + 1] - g.az) * dz) / l2))
        const d = Math.hypot(g.ax + dx * t - ring[i], g.az + dz * t - ring[i + 1])
        if (d < best.d) { best.d = d; best.x = g.ax + dx * t; best.z = g.az + dz * t }
      }
    }
    return best
  }
  // the long jobs over the Bay Bridge (src/city/sf/bridges.ts), in this city's metres
  const crossings = (src.index.region === 'san-francisco' ? BAY_CROSSINGS : []).map((c) => {
    const pr = new Projection(src.index.origin)
    const f = pr.toLocal({ lat: c.from.lat, lon: c.from.lon })
    return { name: c.name, chance: c.chance, from: { x: f.x, z: f.z, r: c.from.r },
      places: c.places.map((p) => ({ name: p.name, ...pr.toLocal({ lat: p.lat, lon: p.lon }) })) }
  })
  /*
   * THE KITCHENS (game/delivery.ts `Source`; owner, 2026-10-01): invented restaurants at fixed places, where jobs
   * start. San Francisco's are in src/city/sf/restaurants.json, Paris's in src/city/paris/restaurants.json; a city without any keeps the old building-to-building
   * jobs. The LEVEL sets how far a drop-off may be (500 m at level 1): it rises every three deliveries in this city
   * (kept in the browser), or `?level=` sets it.
   */
  /**
   * Whether THE DELIVERY GAME is on. It is one game played in this world; tour mode (src/game/tour.ts) is another,
   * and more are coming (owner, 2026-10-27) — each turns this off and brings its own.
   */
  const deliveries = !opts.tour
  const kitchenList = src.index.region === 'san-francisco' ? SF_KITCHENS.restaurants : src.index.region === 'paris' ? PARIS_KITCHENS.restaurants : []
  const kitchens: Source[] = (() => {
    const pr = new Projection(pkg.origin)
    return kitchenList.map((k) => ({ ...k, ...pr.toLocal({ lat: k.lat, lon: k.lon }) }))
  })()
  const builtTiles = new Set((index.tiles ?? []).filter((t) => t.buildings > 0).map((t) => tileKey(t.tx, t.tz)))
  const DELIVERED_KEY = `sr-delivered:${opts.city}`
  // what the deliveries have earned, kept like the count (the receipt adds to it; shown by the energy bar)
  const EARNED_KEY = `sr-earned:${opts.city}`
  let earned = 0
  try { earned = Number(localStorage.getItem(EARNED_KEY)) || 0 } catch { /* private mode */ }
  let delivered = 0
  try { delivered = Number(localStorage.getItem(DELIVERED_KEY)) || 0 } catch { /* private mode: start at 0 */ }
  const askedLevel = Number(new URLSearchParams(location.search).get('level'))
  const levelFor = (n: number): number => askedLevel > 0 ? askedLevel : Math.min(DELIVERY_DEFAULTS.levels.length, 1 + Math.floor(n / 3))
  const delivery = new Delivery({
    builtAt: (x, z) => builtTiles.has(tileKey(Math.floor(x / TILE), Math.floor(z / TILE))),
    nameAt: (x, z) => {
      // the nearest named street on the ride graph (a far drop-off, before its tiles are in to find a crossing)
      let best: { name: string; d: number } | null = null
      const rc = rideColumns(rides)
      for (let ei = 0; ei < rc.ids.length; ei++) {
        const d = Math.hypot(rc.px[rc.pOff[ei]] - x, rc.pz[rc.pOff[ei]] - z)
        if (d >= 250 || (best && d >= best.d)) continue
        const name = rides.edges.get(rc.ids[ei])?.name
        if (name) best = { name, d }
      }
      return best ? `${best.name}` : null
    },
    buildingsNear: (x, z, r) => {
      const out: { id: number; ring: number[]; height: number; baseY: number }[] = []
      for (const t of prepared.tiles.values()) {
        for (const b of t.buildings) {
          if ((b.minHeight ?? 0) > 1 || b.ring.length < 6) continue
          if (Math.hypot(b.ring[0] - x, b.ring[1] - z) > r + 60) continue
          // the height and the foot, for lighting it up: the baked foot where the map has one (map format v3)
          const height = b.height ?? (b.levels ? b.levels * 3.2 : 10)
          const baseY = b.baseY ?? city.terrain.heightAt(b.ring[0], b.ring[1])
          out.push({ id: b.id, ring: b.ring, height, baseY })
        }
      }
      return out
    },
    streetDistance: (ring) => streetPoint(ring).d,
    junctionNear: (x, z, reach) => {
      const grid = namedJunctions()
      let best: { name: string; d: number } | null = null
      const cells = Math.ceil(reach / 100)
      const cx = Math.floor(x / 100)
      const cz = Math.floor(z / 100)
      for (let i = -cells; i <= cells; i++) for (let j = -cells; j <= cells; j++) {
        for (const q of grid.get(`${cx + i},${cz + j}`) ?? []) {
          const d = Math.hypot(q.x - x, q.z - z)
          if (d <= reach && (!best || d < best.d)) best = { name: q.name, d }
        }
      }
      return best
    },
  }, { crossings, autoAccept: play.autoAccept, sources: kitchens })
  delivery.level = levelFor(delivered)
  const deliveryCard = new DeliveryCard()
  if (!opts.freeze && deliveries) {
    deliveryCard.cash(earned)
    const cash = document.querySelector('.sr-cash')
    if (cash) corner.appendChild(cash)
  }
  /*
   * FERRIES AND MUNI METRO (game/stations.ts, ui/travel.ts): ride up to a terminal or a stop, pick where to go, fade to
   * black, and arrive. Both lines are free (FARES), so the deliveries' takings are untouched by travelling; the fare
   * is still taken off them here, against a price going back on a line (it may go below zero: travel is never refused).
   */
  const travel = opts.freeze ? null : new TravelCard()
  const stations: (Station & { x: number; z: number })[] = stationsFor(index.region)
    .map((st) => ({ ...st, ...new Projection(pkg.origin).toLocal({ lat: st.lat, lon: st.lon }) }))
  travel?.setMetroName(metroName(index.region))
  if (travel) travel.onGo = (to, fare) => {
    const jump = (window as unknown as { __jump?: (lat: number, lon: number) => boolean }).__jump
    if (!jump?.(to.lat, to.lon)) return
    earned -= fare
    try { localStorage.setItem(EARNED_KEY, earned.toFixed(2)) } catch { /* fine */ }
    deliveryCard.cash(earned, true)
    hud.banner(to.line === 'ferry' ? `Ferry to ${to.name}` : `${metroName(index.region)} to ${to.name}`, fare > 0 ? `fare $${fare.toFixed(2)}` : 'free')
  }
  // the target building, lit up (render/beacon.ts)
  const beacon = new Beacon(scene)
  const light = (s: Stop | null, kind: 'pickup' | 'dropoff'): void =>
    beacon.show(s ? { ring: s.ring, baseY: s.baseY ?? 0, height: s.height ?? 10, kind, door: doorOf(s) } : null)
  const doorOf = (s: Stop): { x: number; y: number; z: number } => {
    const p = streetPoint(s.ring)
    return { x: p.x, z: p.z, y: city.terrain.heightAt(p.x, p.z) }
  }
  /*
   * AUTO-ROUTING (`?route=auto`, the default): the job's stop is the destination — its door on the street — and
   * the navigator follows the planned route turn by turn, as it does for a pinned destination (the GPS). The plan is
   * on the ride network, which is what keeps it off the freeways nobody rides (src/city/ridegraph.ts).
   */
  let deliveryRouted = false
  const routeTo = (s: Stop | null): void => {
    if (opts.route === 'manual') return
    if (!s) { deliveryRouted = false; clearRoute(); return }
    const p = streetPoint(s.ring)
    destination = { x: p.x, z: p.z }
    tour = null
    deliveryRouted = true
    replan()
  }
  // [#303 HOOK, 2026-10-17] this session's jobs, for the end screen on Dandyhorse (src/ui/end-screen.ts, src/platform.ts)
  const sessionJobs: EndDelivery[] = []
  /** seconds actually ridden this session (pauses not counted), for the end screen */
  let rideSeconds = 0
  /**
   * The end screen off the platform too (owner, 2026-10-17: "I don't think we ever did that game end screen (if we did
   * I can't find it)"): it only came up when Dandyhorse ended a session. Menu → End ride shows the same summary; Done
   * clears the session's tally and rides on.
   */
  let endScreen: EndScreen | null = null
  const endRide = (): void => {
    endScreen ??= new EndScreen()
    endScreen.show({ travelled: nav.travelled - rideStartM, seconds: rideSeconds, deliveries: [...sessionJobs], imperial: imperialNow(), place: pkg.name,
      ...(opts.tour ? { tours: [...sessionTours] } : {}) }, () => {
      sessionJobs.length = 0
      sessionTours.length = 0
      rideSeconds = 0
      rideStartM = nav.travelled
    })
  }
  /** tour mode: the tours finished this session, for the end screen */
  const sessionTours: EndTour[] = []
  /**
   * END RIDE, in either mode (owner, 2026-10-28: "we don't have a good way to end a session … Right now it can be done
   * from the bridge app only"): on Dandyhorse the session completes from here and the platform's end screen comes up
   * (src/platform.ts `endSession`); standalone, the same summary, and Done rides on.
   */
  const endSession = (): void => {
    if (opts.platform) opts.platform.endSession()
    else endRide()
  }
  let rideStartM = 0
  const acceptedJobs = new Set<number>()
  const jobLine = (job: Job, outcome: EndDelivery['outcome'], stars: number, dollars: number, seconds: number): void => {
    sessionJobs.push({ emoji: job.item?.emoji ?? '📦', what: job.item?.name ?? 'A parcel', from: job.source?.name ?? job.pickup.label,
      to: job.dropoff.label, stars, dollars, seconds, outcome })
    telemetryEvent(`delivery:${outcome}`, { job: job.id, item: job.item?.name, stars, dollars, seconds: Math.round(seconds) })
  }
  const onDelivery = (events: DeliveryEvent[]): void => {
    for (const ev of events) {
      if (ev.kind === 'offer') {
        const take = (): void => onDelivery(delivery.accept())
        const skip = (): void => onDelivery(delivery.decline())
        deliveryCard.offer(ev.job, play.autoAccept ?? DELIVERY_DEFAULTS.offerLasts, take, skip, opts.route !== 'manual', play.autoAccept !== null)
        // trainer mode: on the phone too, beside the d-pad (src/platform.ts `offer`)
        opts.platform?.offer(`${ev.job.item?.emoji ?? '📦'} ${ev.job.item?.name ?? 'a parcel'}: ${ev.job.pickup.label} → ${ev.job.dropoff.label}`, play.autoAccept ?? DELIVERY_DEFAULTS.offerLasts, take, skip)
      } else if (ev.kind === 'offerExpired' || ev.kind === 'declined') {
        deliveryCard.hideOffer()
        opts.platform?.endOffer()
      } else if (ev.kind === 'accepted') {
        acceptedJobs.add(ev.job.id)   // [#303 HOOK]
        telemetryEvent('delivery:accept', { job: ev.job.id, item: ev.job.item?.name, from: ev.job.pickup.label, to: ev.job.dropoff.label })
        deliveryCard.hideOffer()
        opts.platform?.endOffer()
        const what = ev.job.item ? `${ev.job.item.emoji} ` : ''
        deliveryCard.going(`1 · Pick up ${what}${ev.job.source ? 'at' : 'near'} ${ev.job.pickup.label}`)
        light(ev.job.pickup, 'pickup')
        routeTo(ev.job.pickup)
        hud.banner('Go!', `pick up ${ev.job.item ? `the ${ev.job.item.name} ` : ''}${ev.job.source ? 'at' : 'near'} ${ev.job.pickup.label}`, 3000)
      } else if (ev.kind === 'pickedUp') {
        const what = ev.job.item ? `${ev.job.item.emoji} ` : ''
        deliveryCard.going(`2 · Deliver ${what}near ${ev.job.dropoff.label}`)
        light(ev.job.dropoff, 'dropoff')
        routeTo(ev.job.dropoff)
        sfx.pickup()
        hud.banner('Picked up!', `${ev.job.item?.fragile ? 'FRAGILE — no crashes! ' : ''}now deliver near ${ev.job.dropoff.label}`, 3000)
      } else if (ev.kind === 'stopMoved') {
        // (a far stop pinned to its building once its tiles came in: light that, and route to its door — if it is
        // the leg being ridden; a pickup pinned while still on offer just waits)
        if (ev.stop === 'dropoff' || delivery.phase === 'toPickup') {
          light(ev.job[ev.stop], ev.stop)
          routeTo(ev.job[ev.stop])
        }
      } else if (ev.kind === 'forfeit') {
        // a jump on the map: the job is off, unpaid (no teleporting to the door). And an offer still on the card goes
        // with it (owner, 2026-10-05: a jump with the offer open left it stuck — the job was gone, so its buttons did
        // nothing and it never timed out)
        deliveryCard.hideOffer()
        opts.platform?.endOffer()
        deliveryCard.going(null)
        light(null, 'pickup')
        routeTo(null)
        hud.banner('Delivery forfeit', `jumped away from the ${ev.job.item?.name ?? 'order'} · job cancelled, no pay`, 4500)
        if (acceptedJobs.has(ev.job.id)) jobLine(ev.job, 'forfeit', 0, 0, 0)   // [#303 HOOK]
      } else if (ev.kind === 'spoiled') {
        // a fragile item and a collision: the job is off
        deliveryCard.going(null)
        light(null, 'pickup')
        routeTo(null)
        sfx.spoiled()
        hud.banner(`${ev.job.item?.emoji ?? ''} Splat!`, `the ${ev.job.item?.name ?? 'delivery'} did not survive · job cancelled`, 4500)
        jobLine(ev.job, 'spoiled', 0, 0, 0)   // [#303 HOOK]
      } else if (ev.kind === 'eaten') {
        // the pass: full energy, no pay, one star, and the customer has something to say
        deliveryCard.going(null)
        light(null, 'pickup')
        routeTo(null)
        eatHint = 0
        if (energy) { energy.level = 1; energy.bonked = false }
        const ate = pkg.region === 'paris' ? PARIS_ATE_LINES : ATE_LINES
        const line = ate[Math.floor(Math.random() * ate.length)]
        deliveryCard.receipt(ev.job, { stars: 1, fee: 0, tip: 0, line }, ev.seconds, null, `Ate the ${ev.job.item?.name ?? 'order'}`)
        hud.banner(`${ev.job.item?.emoji ?? '🍽'} Mmm.`, 'full energy · no pay for this one', 3500)
        jobLine(ev.job, 'eaten', 1, 0, ev.seconds)   // [#303 HOOK]
      } else if (ev.kind === 'delivered') {
        deliveryCard.going(null)
        light(null, 'pickup')
        routeTo(null)
        delivered++
        try { localStorage.setItem(DELIVERED_KEY, String(delivered)) } catch { /* fine */ }
        const was = delivery.level
        delivery.level = levelFor(delivered)
        // the customer's stars and the pay (game/delivery.ts `rate`): judged at a steady rider's pace in this mode
        const r = rate(ev.job, ev.seconds, ev.bumps, was, 6.5 * play.speedup, Math.random(), pkg.region === 'paris')
        earned += r.fee + r.tip
        try { localStorage.setItem(EARNED_KEY, earned.toFixed(2)) } catch { /* fine */ }
        deliveryCard.receipt(ev.job, r, ev.seconds, delivery.level > was ? delivery.level : null)
        deliveryCard.cash(earned, true)
        jobLine(ev.job, 'delivered', r.stars, r.fee + r.tip, ev.seconds)   // [#303 HOOK]
      }
    }
  }
  addEventListener('keydown', (e) => { if (deliveryCard.key(e.code)) e.preventDefault() })
  // E eats the order you are carrying (the pass); the hint comes up, for a few seconds a minute, once you are very late
  let eatHint = 0
  addEventListener('keydown', (e) => {
    if (e.code !== 'KeyE' || frozen || (e.target instanceof HTMLElement && e.target.closest('input, textarea, select'))) return
    onDelivery(delivery.eat())
  })
  ;(window as unknown as Record<string, unknown>).__delivery = delivery
  // the landmark card (ui/landmark-card.ts): notes on the major landmark nearby, toggled with I
  const staticPlaces: { name: string; x: number; z: number }[] = []
  {
    const pr = new Projection(pkg.origin)
    for (const e of landmarkList) {
      if (!e.within) continue
      const pts = e.within.map(([lat, lon]) => pr.toLocal({ lat, lon }))
      staticPlaces.push({ name: e.name, x: pts.reduce((a, q) => a + q.x, 0) / pts.length, z: pts.reduce((a, q) => a + q.z, 0) / pts.length })
    }
    for (const l of pkg.landmarks ?? []) staticPlaces.push({ name: l.name, x: l.x, z: l.z })
  }
  // (not in tour mode: the stop card, ui/tour.ts, has its corner)
  const card = opts.freeze || opts.tour ? null : new LandmarkCard(function* () {
    yield* landmarks?.placed ?? []
    yield* staticPlaces
  })
  void card?.load(document.baseURI, pkg.region ? [opts.city, pkg.region] : [opts.city])
  hud.onExit = (edgeId) => {
    nav.requestEdge(edgeId)
    ownChoiceAt = nav.next()?.nodeId ?? null
  }
  const rideable = rideOverIds(rides)
  const minimap = new Minimap(document.getElementById('minimap') as HTMLCanvasElement, graph, {}, rideable)
  onTile((a) => minimap.addEdges(a.edges))
  // the whole city for the zoomed-out large map, and a click on it goes there (user: jump anywhere, for debugging)
  minimap.setRide(rideColumns(rides))
  // the baked box, so the map shows where the world actually ends (BUGS.md #163)
  minimap.box = index.box ?? null
  minimap.detail = index.detail ?? null
  /*
   * The GPS (PARIS_EXPAND §6 item 11): a click on the large map sets the destination, shift-click goes there.
   * The route is re-planned from the rider every second (so a wrong turn is simply a new route), shown on the
   * minimap, and at each junction it asks for its own exit — unless the rider has pressed a turn themselves
   * for that junction, which always wins. Esc (or N) clears it.
   */
  let destination: { x: number; z: number } | null = null
  let route: Route | null = null
  nav.routeAt = (n) => route?.leave.get(n)
  let routedAt = 0
  let ownChoiceAt: number | null = null
  const replan = (): void => {
    if (!destination) { route = null; minimap.route = null; minimap.destination = null; paths.setRoute(null); return }
    // (tour mode keeps out of tunnels and never ends a leg in one: sim/route.ts `tourEdgeCost`)
    route = opts.tour ? planRoute(rides, nav.position, destination, nearestOnGraph(rides, destination, isTunnel), tourEdgeCost)
      : planRoute(rides, nav.position, destination)
    minimap.route = route?.line ?? null
    minimap.destination = destination
    paths.setRoute(route ? [nav.position.edgeId, ...route.nodes.map((n) => route!.leave.get(n)!).filter((x) => x !== undefined)] : null)
  }
  // a preplanned route: its waypoints still to reach, and its name for the HUD
  let tour: { name: string; left: { x: number; z: number }[]; of: number } | null = null
  const clearRoute = (): void => { destination = null; tour = null; replan(); hud.gps(null) }
  /** what a destination is called: the nearest landmark within 150 m, else the street it ends on */
  const placeName = (p: { x: number; z: number }): string => {
    let best: { name: string; d: number } | null = null
    for (const l of [...(landmarks?.placed ?? []), ...(pkg.landmarks ?? [])]) {
      const d = Math.hypot(l.x - p.x, l.z - p.z)
      if (d < 150 && (!best || d < best.d)) best = { name: l.name, d }
    }
    if (best) return best.name.replace(/ — .*$/, '')
    const street = route ? rides.edges.get(route.target.edgeId)?.name : undefined
    return street ?? 'the pin'
  }
  const minutes = (m: number): string => `${Math.max(1, Math.round(m / (4.5 * 60)))} min at 16 km/h`
  const nextWaypoint = (): boolean => {
    if (!tour || tour.left.length === 0) return false
    destination = tour.left.shift()!
    replan()
    return true
  }
  const scenic = SCENIC[pkg.region ?? ''] ?? []
  if (scenic.length) {
    const menu = document.createElement('select')
    menu.className = 'sr-city sr-routes'
    menu.title = 'ride a preplanned route'
    menu.add(new Option('routes…', ''))
    // each route's length, leg by leg along the ride graph from its first stop
    const pr0 = new Projection(pkg.origin)
    for (const r of scenic) {
      const pts = r.waypoints.map(([lat, lon]) => pr0.toLocal({ lat, lon }))
      let km = 0
      for (let i = 1; i < pts.length; i++) {
        const s0 = nearestOnGraph(rides, pts[i - 1])
        const leg = s0 ? planRoute(rides, { edgeId: s0.edgeId, s: s0.s, reversed: false }, pts[i]) : null
        km += (leg?.length ?? Math.hypot(pts[i].x - pts[i - 1].x, pts[i].z - pts[i - 1].z) * 1.3) / 1000
      }
      menu.add(new Option(`${r.name} — ${km.toFixed(1)} km`, r.name))
    }
    menu.addEventListener('keydown', (e) => e.stopPropagation())
    menu.addEventListener('change', () => {
      const r = scenic.find((q) => q.name === menu.value)
      menu.value = ''
      menu.blur()
      if (!r) return
      const pr = new Projection(pkg.origin)
      tour = { name: r.name, left: r.waypoints.map(([lat, lon]) => pr.toLocal({ lat, lon })), of: r.waypoints.length }
      nextWaypoint()
      hud.banner(r.name, `${tour.of} stops · first: ${placeName(destination!)}, ${((route?.length ?? 0) / 1000).toFixed(1)} km away`)
    })
    // hidden for now (owner, 2026-10-01: "remove the routes menu … but keep underlying functionality"): `?routes=1`
    if (new URLSearchParams(location.search).get('routes') === '1') document.body.appendChild(menu)
  }
  minimap.onPick = (p, jump) => {
    if (jump) {
      if (!opts.goTo) return
      const ll = new Projection(pkg.origin).toLatLon(p)
      const why = opts.goTo(`${ll.lat}, ${ll.lon}`, true)
      if (why) debug.toast(why)
      // (there: the map's job is done, and the street is what to look at)
      else if (minimap.isLarge) toggleMap()
      return
    }
    destination = p
    tour = null
    replan()
    if (!route) { hud.banner('No route there', 'the pin is off the streets that can be ridden'); clearRoute(); return }
    hud.banner(`Destination: ${placeName(p)}`, `${toGo(route.length)} · ${minutes(route.length)}${touchScreen() ? '' : ' · N clears'}`)
  }
  // (N only: Escape is the pause menu now, which has Ride → Clear the route)
  addEventListener('keydown', (e) => { if (e.code === 'KeyN' && !(e.target instanceof HTMLElement && e.target.closest('input, textarea, select'))) clearRoute() })
  /*
   * TOUR MODE (src/game/tour.ts): no deliveries. A tour's stops are the GPS's destinations one after another — so
   * the rider's own turn still wins at a junction, and a wrong turn is just a new route — with a card as each announced
   * stop comes up. Anything that drops the route (boarding a cable car, a jump, N) is undone a frame later: the tour
   * puts its stop back. A FREE RIDE has no route, and a card at each sight passed.
   */
  const tourPr = new Projection(pkg.origin)
  const tourLocal = (ll: { lat: number; lon: number }): { x: number; z: number } => tourPr.toLocal(ll)
  let guide: TourGuide | null = opts.tour?.pick ? new TourGuide(opts.tour.pick, tourLocal) : null
  // (the landmarks' notes too, wherever the landmarks have been placed: ui/landmark-card.ts)
  let tourNotes: Record<string, LandmarkInfo> = {}
  if (opts.tour) void loadLandmarkNotes(document.baseURI, pkg.region ? [opts.city, pkg.region] : [opts.city]).then((n) => { tourNotes = n })
  const sights = opts.tour ? new Sights(toursFor(opts.city), tourLocal, function* () {
    for (const p of [...(landmarks?.placed ?? []), ...staticPlaces]) {
      const k = noteKey(tourNotes, p.name)
      if (k) yield { name: k, x: p.x, z: p.z, text: tourNotes[k].text, meta: [tourNotes[k].kind, tourNotes[k].year].filter(Boolean).join(', ') }
    }
  }, sightsFor(opts.city)) : null
  /** where the last card of any kind came up (nav.travelled), so a tour's sights are spaced out */
  let lastCardAt = -Infinity
  /** metres ridden between a tour's cards at least, and how far off the next stop must still be for a sight's */
  const SIGHT_GAP = 250
  const SIGHT_CLEAR = 250
  const tourCard = opts.tour && !opts.freeze ? new TourCard() : null
  /** where the tour began, for its summary */
  let tourFrom = { m: 0, s: 0 }
  let tourPicking = false
  /** a tour just finished: End ride and Keep riding are on the phone's buttons until the rider chooses */
  let tourEndOffered = false
  const aimGuide = (): void => {
    const t = guide?.target
    if (!t) return
    destination = { x: t.x, z: t.z }
    tour = null
    replan()
  }
  /** the tour given up or finished: a free ride from here */
  const endTour = (): void => { guide = null; clearRoute() }
  const nextNamed = (i: number): string | undefined => guide?.stops.slice(i + 1).find((q) => q.n !== null)?.name
  const onGuide = (events: (GuideEvent | null)[]): void => {
    for (const ev of events) {
      if (!ev || !guide) continue
      if (ev.kind === 'approach') {
        const after = nextNamed(ev.stop.i)
        lastCardAt = nav.travelled
        tourCard?.show(`Stop ${ev.stop.n} of ${guide.count}`, ev.stop.name ?? '', ev.stop.text ?? '', after ? `Next: ${after}` : 'The last stop')
        continue
      }
      if (ev.next) { aimGuide(); continue }
      // the last stop: how far, how long, and what now (and the free ride's sights not over its card meanwhile)
      sights?.seen(ev.stop.name)
      sights?.seen(guide.stops.find((q) => Math.hypot(q.x - ev.stop.x, q.z - ev.stop.z) < 150 && q.name)?.name)
      const g = guide
      const summary = `${far(nav.travelled - tourFrom.m)} in ${clock(simSeconds - tourFrom.s)} · ${g.count} stops`
      sessionTours.push({ name: g.tour.name, stops: g.count })
      telemetryEvent('tour:complete', { tour: g.tour.id, stops: g.count, m: Math.round(nav.travelled - tourFrom.m), s: Math.round(simSeconds - tourFrom.s) })
      telemetryOptions({ tour: 'free' })
      // …and the end of the session on offer: on the card, and on the phone beside the d-pad (a trainer's rider may
      // have nothing else to press), until they choose
      const keepRiding = (): void => { tourEndOffered = false; hud.banner('Free ride', 'ride wherever you like') }
      setTimeout(() => {
        tourEndOffered = true
        tourCard?.complete(g.tour.name, summary, [
          { label: '🏁 End ride', run: () => { tourEndOffered = false; endSession() } },
          // (the picker needs a keyboard, a mouse or a finger: not offered on the phone)
          { label: 'Choose another tour', run: () => { tourEndOffered = false; void chooseTour() } },
          { label: 'Keep riding', run: keepRiding },
        ], { note: opts.platform ? 'Or 🏁 End ride on your phone' : undefined, focus: !touchScreen() })
      }, ev.stop.n !== null ? 9000 : 0)
      endTour()
    }
  }
  // the tour's state, for probes (read-only)
  ;(window as unknown as Record<string, unknown>).__tour = () => guide ? { id: guide.tour.id, next: guide.next, of: guide.stops.length,
    target: guide.target?.name ?? null, routeLeft: route ? Math.round(route.length) : null } : (opts.tour ? 'free' : null)
  /** Menu → Choose a tour, or the end card's button: the picker over the ride, then off to the first stop */
  const chooseTour = async (): Promise<void> => {
    if (tourPicking) return
    tourPicking = true
    tourEndOffered = false
    tourCard?.hide()
    const t = await pickTour(toursFor(opts.city), { speedup: play.speedup, imperial: imperialNow(), touch: touchScreen(), platform: !!opts.platform, city: src.index?.name })
    tourPicking = false
    if (!t) { endTour(); telemetryOptions({ tour: 'free' }); hud.banner('Free ride', 'ride wherever you like'); return }
    const jump = (window as unknown as { __jump?: (lat: number, lon: number, bearing?: number) => boolean }).__jump
    // facing the second stop, so a tour that starts short of a landmark starts looking at it (not the way it came)
    const a0 = tourLocal(t.stops[0]), a1 = t.stops[1] ? tourLocal(t.stops[1]) : a0
    const face = (Math.atan2(a1.x - a0.x, a1.z - a0.z) * 180) / Math.PI
    if (!jump?.(t.stops[0].lat, t.stops[0].lon, face)) { hud.banner('Could not start the tour', 'its first stop is off the streets'); return }
    guide = new TourGuide(t, tourLocal)
    tourFrom = { m: nav.travelled, s: simSeconds }
    telemetryOptions({ tour: t.id })
    telemetryEvent('tour:start', { tour: t.id, name: t.name })
    hud.banner(t.name, `${guide.count} stops`)
  }
  // the navigator's steering state, for probes of the two input modes (read-only)
  ;(window as unknown as Record<string, unknown>).__nav = () => {
    const j = nav.next()
    return { fast: nav.fast, requested: nav.requested, committed: nav.isCommitted, heading: nav.heading(), edge: nav.edge.id,
      across: nav.nudged, next: j ? { ahead: j.ahead, turns: [...j.turns], passThrough: j.passThrough, deadEnd: j.deadEnd } : null }
  }
  ;(window as unknown as Record<string, unknown>).__routeLeft = () => (route ? Math.round(route.length) : null)
  // the tour's progress, for tools/tour-movie (read-only): the next stop, how many, and whether it just finished
  ;(window as unknown as Record<string, unknown>).__tour = () => ({ id: guide?.tour.id ?? null, next: guide?.upcoming?.n ?? null, of: guide?.count ?? null, ended: tourEndOffered })
  ;(window as unknown as Record<string, unknown>).__travelled = () => nav.travelled
  // where the rider is, for the bike/run switch to carry over (main.ts)
  // (the ground's height at a lat/lon, for measuring a landmark's slope from tools/probe-eval.ts)
  ;(window as unknown as Record<string, unknown>).__ground = (lat: number, lon: number) => { const p = proj.toLocal({ lat, lon }); return city.terrain.rawHeightAt(p.x, p.z) }
  ;(window as unknown as Record<string, unknown>).__here = () => { const ll = proj.toLatLon(lastAt); return `${ll.lat.toFixed(6)},${ll.lon.toFixed(6)}` }
  ;(window as unknown as Record<string, unknown>).__route = (lat: number, lon: number) => {
    destination = new Projection(pkg.origin).toLocal({ lat, lon })
    replan()
    // (and its shape in lat/lon, every 20th point, for a probe to see which way it goes)
    const pr = new Projection(pkg.origin)
    return route ? { length: Math.round(route.length), junctions: route.nodes.length, turnRound: route.turnRound,
      line: route.line.filter((_, i) => i % 20 === 0).map((q) => { const ll = pr.toLatLon(q); return [+ll.lat.toFixed(5), +ll.lon.toFixed(5)] }) } : null
  }
  // the same in the code frame, for probes that ride a delivery (the game itself never draws the job's route)
  ;(window as unknown as Record<string, unknown>).__routeXZ = (x: number, z: number) => {
    destination = { x, z }
    replan()
    return route ? { length: Math.round(route.length), junctions: route.nodes.length } : null
  }
  // everyone has subscribed: the tiles need not be kept for replaying any more
  keepArrived = false
  arrived.length = 0
  seenRaw.length = 0
  mark('minimap')
  minimap.landmarks = (pkg.landmarks ?? []).map((l) => ({ x: l.x, z: l.z, name: l.name, tier: l.tier }))

  /** the big map, open or shut (M, Esc, Menu → Map, ☰ while it is open) */
  const toggleMap = (): void => {
    minimap.toggle()
    // (☰ becomes ✕ while it is open: on a phone that is the way out, ui/menu.ts)
    document.documentElement.classList.toggle('sr-map-open', minimap.isLarge)
  }
  /*
   * A click or tap beside the map closes it (owner, 2026-10-21). The large map is a centred square at 86%
   * of the shorter edge, so there is always a margin around it, and reaching for that margin is what
   * anybody does to dismiss a thing that has opened over what they were doing.
   *
   * On `pointerdown`, so it closes under the finger rather than a frame later, and in the CAPTURE phase so
   * it still works when something above the page would otherwise swallow it. The map's own canvas is left
   * alone — it has its own drag, tap and pinch — and so is any control around it. The landmark search is
   * an `input` with no class of its own, which is why the list names elements rather than a map-specific
   * class: buttons and fields have their own jobs and must not double as a way out.
   */
  addEventListener('pointerdown', (e) => {
    if (!minimap.isLarge) return
    const el = e.target as HTMLElement | null
    if (el?.id === 'minimap' || el?.closest('#minimap, .sr-menu, .sr-menu-button, input, textarea, button')) return
    toggleMap()
  }, true)
  addEventListener('keydown', (e) => {
    // Escape leaves the big map from anywhere — the landmark search has the focus while it is open, and M typed there is
    // a letter (owner, 2026-10-03: "hard to get out of map mode … you should just be able to press escape")
    const leaving = e.code === 'Escape' && minimap.isLarge
    if (!leaving && (e.code !== 'KeyM' || (e.target instanceof HTMLElement && e.target.closest('input, textarea, select')))) return
    if (leaving) e.preventDefault()
    toggleMap()
  })

  /*
   * Public transport (src/sim/transit.ts). The vehicles are the ones `Life` is already running along the
   * baked rails; all that happens here is that the rider is allowed onto one of them, and their position
   * comes from the vehicle instead of from the graph until they get off.
   *
   * Only the surface streetcar and cable-car track — kinds 2 and 3 in `Life` (tram track, and tram track
   * with no power). Kind 0 is the main line, kind 1 the métro, kind 4 Muni Metro's light rail: none of
   * those is something a rider wheels a bike onto.
   */
  const transit = new Transit()
  /** where the gondola's cabin was when the rider boarded it: they get off at the other station */
  let gondolaFrom: { x: number; z: number } | null = null
  /** the lift being ridden: seconds in it, and the one just ridden (not held in again on the way out of it) */
  let liftTime = 0
  let liftUsed = -1
  /** the last thing that knocked the rider over, for the probes (`__ride().lastHit`, tools/trainer-soak.ts) */
  let lastHit: { what: string; speed: number; why: string | null; junction: boolean; weave: number | null } | null = null
  /** why the rider is held this frame, for the probes (`__ride().hold`) */
  let holdWhy = ''
  /*
   * AFTER A JUMP, THE STREETS ROUND THE LANDING (owner, 2026-10-29, Paris: "teleporting on the map takes a really long
   * time … and you have to press f to actually move, and there's no loading indicator"). The rider waits — held, with
   * a banner counting the tiles in — until the nine tiles round the landing have their full detail, so they do not
   * ride off across bare ground; at most `LANDING_MS`, after which they go on whatever has arrived.
   */
  const LANDING_MS = 20_000
  let landing: { x: number; z: number; since: number; said: number; shown: boolean } | null = null
  /** the landing's tiles: how many of those that exist are in */
  const landingTiles = (l: { x: number; z: number }): { have: number; of: number } => {
    const cx = Math.floor(l.x / TILE)
    const cz = Math.floor(l.z / TILE)
    let have = 0
    let of = 0
    for (let dx = -1; dx <= 1; dx++) for (let dz = -1; dz <= 1; dz++) {
      const k = tileKey(cx + dx, cz + dz)
      if (!src.has(k)) continue
      of++
      if (fullReady.has(k)) have++
    }
    return { have, of }
  }
  /** still waiting on the landing (and the banner kept saying so): false once it is in, or has taken too long */
  const jumpWait = (): boolean => {
    if (!landing) return false
    const { have, of } = landingTiles(landing)
    const now = performance.now()
    if (have >= of || now - landing.since > LANDING_MS) {
      if (landing.shown) hud.banner('Ready', placeName(nav.at()), 2500)
      landing = null
      return false
    }
    // (only once it has taken a while: the caller's own banner — the tour's name, the place searched for — goes first)
    if (now - landing.since > 1500 && now - landing.said > 400) {
      landing.said = now
      landing.shown = true
      hud.banner('Loading the streets…', `${have} of ${of} · ${placeName(nav.at())}`, 1500)
    }
    return true
  }
  let welcomeFor = 0
  let welcomePedal = 0
  /** what the rider was held behind last frame, for the probes (tools/trainer-soak.ts) */
  let lastLead: { gap: number; speed: number } | null = null
  const BOARDABLE = new Map<number, TransitKind>([[2, 'streetcar'], [3, 'cable'], [5, 'gondola']])
  const vehicleView = (t: { id: number; kind: number; x: number; z: number; y: number; heading: number; v: number; wait: number }): VehicleView => ({
    id: String(t.id), kind: BOARDABLE.get(t.kind) ?? 'streetcar', x: t.x, z: t.z, y: t.y,
    heading: t.heading, speed: t.v, dwelling: t.wait > 0,
  })
  /** every vehicle worth offering — or, while aboard, just the one being ridden */
  function transitViews(): VehicleView[] {
    const on = transit.aboard
    if (on?.kind === 'wheel') return skystar?.views() ?? []
    if (on) {
      const t = life.train(Number(on.id))
      return t ? [vehicleView(t)] : []
    }
    /*
     * Every boardable vehicle, stops or no stops. It used to require `t.stops > 0`, on the reasoning that a
     * line which never dwells can never be boarded — true while boarding meant "standing beside it at a
     * stop", and wrong since boarding became "near enough" (sim/transit.ts `update`). It was also a second
     * silent way to be offered nothing at all, on top of the dwelling test.
     */
    return [...life.trainInfo().filter((t) => BOARDABLE.has(t.kind)).map(vehicleView), ...(skystar?.views() ?? [])]
  }
  /**
   * Back onto the ride graph, facing the way the vehicle was going. `reversed` is chosen by comparing the
   * edge's own direction with the vehicle's heading, so a rider put down on Hyde Street is not facing back
   * up the hill they just came down.
   */
  const placeOnGraph: Placer = (p, heading) => {
    // (never onto the gondola's way: getting off the gondola there would put the rider straight back aboard)
    const got = nearestOnGraph(rides, p, (e) => e.name === GONDOLA_NAME || e.name === LIFT_NAME)
    if (!got) return null
    const e = rides.edges.get(got.edgeId)!
    const a = pointAlong(e.points, Math.max(0, got.s - 2))
    const b = pointAlong(e.points, Math.min(e.length, got.s + 2))
    const along = Math.atan2(b.x - a.x, b.z - a.z)
    let d = heading - along
    while (d > Math.PI) d -= 2 * Math.PI
    while (d < -Math.PI) d += 2 * Math.PI
    return { pos: { edgeId: got.edgeId, s: got.s, reversed: Math.abs(d) > Math.PI / 2 }, d: got.d }
  }
  /** Put the rider back on the street at `pos`, and let the city stream round where they now are. */
  function backOnStreet(pos: { edgeId: number; s: number; reversed: boolean }): void {
    nav.placeAt(pos)
    const p = nav.at()
    // (the event's own position is where the rider got on or was carried from; `to` is where they are put down)
    const to = proj.toLatLon(p)
    telemetryEvent('transit:off', { to: { lat: to.lat, lon: to.lon }, street: nav.edge.name || undefined })
    city.update(p.x, p.z)
    camHeading = nav.heading()
  }
  addEventListener('keydown', (e) => {
    if (e.target instanceof HTMLElement && e.target.closest('input, textarea, select')) return
    if (e.code === 'Escape' && transit.aboard) {
      // the escape hatch: off, here, whatever it takes (sim/transit.ts `abandon`)
      if (transit.aboard.kind === 'wheel') skystar?.alighted()
      const pos = transit.abandon(placeOnGraph)
      if (pos) backOnStreet(pos)
      hud.banner('Off the transit', 'put back on the nearest street')
      return
    }
    if (e.code !== 'KeyB') return
    // (`&dev=1`: a bug report, unless there is something here to get on or off; flying about paused, always)
    // (and no B in the box it opens: the key's character would land in it)
    if (bugs && (e.shiftKey || frozen || (!transit.aboard && !transit.boardable))) { e.preventDefault(); reportBug(); return }
    transitAction()
  })
  /** B, or a tap on the transit line: off if aboard, on if something is boardable (owner, 2026-10-03: no way to board on mobile) */
  function transitAction(): void {
    if (transit.aboard) {
      // (the wheel lets you off at the bottom, which is the only place there is to get off)
      if (transit.aboard.kind === 'wheel' && skystar && !skystar.askOff()) { hud.note(skystar.words?.wait ?? 'off at the bottom, when the gondola comes round'); return }
      const wasWheel = transit.aboard.kind === 'wheel'
      const r = transit.alight(placeOnGraph)
      if (r.status === 'ok' && wasWheel) skystar?.alighted()
      if (r.status === 'ok') { backOnStreet(r.pos); hud.banner('Off you get', placeName(nav.at())) }
      else if (transit.prompt()?.includes('Esc')) {
        // (lost: the escape hatch, which on a phone is the same tap)
        const pos = transit.abandon(placeOnGraph)
        if (pos) backOnStreet(pos)
        hud.banner('Off the transit', 'put back on the nearest street')
      } else hud.note('no street to get off onto here')
      return
    }
    const v = transit.boardable
    if (!v) return
    if (transit.board(nav.position)) {
      telemetryEvent('transit:on', { kind: v.kind, name: v.name })
      destination = null
      tour = null
      clearRoute()
      if (v.kind === 'wheel') {
        skystar?.boarded(v.id)
        const w = skystar?.words
        hud.banner(`Aboard the ${skystar?.spec.name ?? 'wheel'}`, w ? `${w.sub} · ${w.wait}` : `once round, over the city · ${keyed('B', 'get off at the bottom')}`)
      } else if (v.kind === 'gondola') {
        // boarded with B rather than by waiting at the station: it still puts the rider off at the other end
        const a = transit.aboard!
        gondolaFrom = { x: a.x, z: a.z }
        if (pkg.region === 'paris') {
          // the Montmartre funicular, on the ground's own heights: up or down by which end it was boarded at
          const top = life.gondolaTop(a.x, a.z)
          hud.banner('Aboard the funicular', top !== null && a.y < top - 10 ? 'up to the Sacré-Cœur' : 'down to the Place Saint-Pierre')
        } else hud.banner('Aboard the gondola', a.y - city.terrain.heightAt(a.x, a.z) > 8 ? 'down to Salesforce Plaza' : 'up to Salesforce Park')
      } else hud.banner(`Aboard the ${v.name ?? (v.kind === 'cable' ? 'cable car' : pkg.region === 'paris' ? 'tram' : 'streetcar')}`, `${keyed('B', 'get off')} anywhere there is a street`)
    }
  }
  hud.onTransitTap = transitAction

  // debugging: freeze and look around, and copy where you are (see ui/debug.ts)
  const orbit = new OrbitLook(canvas)
  const proj = new Projection(pkg.origin)
  let frozen = false
  /** what the ride was last paused by, for beacons' pause / unpause events ('' = riding) */
  let pausedWas = ''
  // A and D nudge across the street at any time while riding (the arrows nudge only when the next junction is far,
  // and are turn requests near one); not while frozen, where WASD flies the camera
  addEventListener('keydown', (e) => {
    // (fast input: A and D are held steering like the arrows — src/controls.ts `steerAxis`)
    if (frozen || nav.fast || (e.code !== 'KeyA' && e.code !== 'KeyD')) return
    nav.nudge(e.code === 'KeyA' ? -1 : 1)
    hud.note(e.code === 'KeyA' ? '← nudge' : 'nudge →')
  })
  let lastAt = { x: 0, z: 0 }
  /** the drawn point and heading last frame, and a U-turn being shown (below) */
  let lastDrawn: { x: number; z: number; heading: number } | null = null
  let uTurn: { x: number; z: number; heading: number; t: number; sign: 1 | -1 } | null = null
  /** a sideways jump in the line ridden, being eased out (below) */
  const ease = { x: 0, z: 0 }
  /** hidden inside a streetcar */
  let riderHidden = false
  let lastY = 0
  /**
   * A camera held exactly somewhere (tools/views.ts, `window.__view`): the view files store the best place to
   * see each landmark from, and the city streams round what is looked at, as it does for the orbit look.
   */
  let held: { from: Vector3; to: Vector3 } | null = null
  let lastWant = 0
  // the inspector, for editing (`?edit=1` or `?dev=1`, I): what a building or a model is, and where its data came from
  if (editing) {
    const pr = new Projection(pkg.origin)
    new Inspector({
      scene,
      latLon: (x, z) => pr.toLatLon({ x, z }),
      building: (id) => {
        for (const [k, t] of prepared.tiles) {
          const b = t.buildings.find((q) => q.id === id) ?? t.fringe?.find((q) => (q as { id?: number }).id === id)
          if (b) return { tile: k, b: b as unknown as Record<string, unknown> }
        }
        return null
      },
      entriesFor: (id, partOf) => landmarkList.filter((e) => { const ids = packedIds(e); return ids.includes(id) || (partOf !== undefined && ids.includes(partOf)) }) as unknown as Record<string, unknown>[],
      model: (name) => ({
        entry: (landmarkList.find((e) => e.name === name) ?? null) as unknown as Record<string, unknown> | null,
        placed: (landmarks?.placed.find((p) => p.name === name) ?? null) as unknown as Record<string, unknown> | null,
      }),
    }, canvas)
  }
  // the paused camera's arrows on a touch screen (ui/debug.ts LookPad)
  const lookPad = touchScreen() ? new LookPad(orbit) : null
  /** P, or Menu → Look around: stop the rider and fly the camera; again to ride on */
  const toggleLook = (): void => {
    held = null
    frozen = !frozen
    orbit.active = frozen
    // (⏸ out of an observation: the Camera Obscura's table goes with it — on a phone it is the only way out)
    if (!frozen && observing) { observing = null; leaveTable() }
    if (frozen) {
      // start the look exactly where the chase camera already is, so freezing does not jump the view
      const l = orbit.look
      l.x = lastAt.x
      l.z = lastAt.z
      l.y = lastY + 1.5
      l.yaw = Math.atan2(-Math.sin(camHeading), -Math.cos(camHeading))
      l.pitch = 0.3
      l.dist = Math.max(4, camBack)
      orbit.lift = 0
    }
    debug.frozen(frozen)
    lookPad?.show(frozen)
  }
  /** every landmark with a place, once (Search's list, and C's "nearest") */
  let placesOnce: Promise<Place[]> | null = null
  const allPlaces = (): Promise<Place[]> => placesOnce ??= (async () => {
    const where = await loadWhere(document.baseURI, pkg.region ? [opts.city, pkg.region] : [opts.city])
    return landmarkPlaces(landmarkList, where, pkg.landmarks ?? [], (p) => proj.toLatLon(p))
  })()
  /** what is in the middle of the picture, and where: a model's name, or a building's name in the manifests or its OSM way */
  const lookingAt = (): { label: string; x: number; y: number; z: number } | null => {
    const eng = scene.getEngine()
    const hit = scene.pick(eng.getRenderWidth() / 2, eng.getRenderHeight() / 2, (m) => m.isEnabled() && m.isVisible && /^(b:|fringe|landmark:(?!shadow))/.test(m.name))
    if (!hit?.hit || !hit.pickedMesh || !hit.pickedPoint) return null
    const mesh = hit.pickedMesh
    const { x, y, z } = hit.pickedPoint
    if (mesh.name.startsWith('landmark:')) return { label: mesh.name.slice(9), x, y, z }
    let id: number | null = null
    for (const [start, bid] of (mesh.metadata?.buildingSpans ?? []) as [number, number][]) if (start <= hit.faceId) id = bid
    if (id === null) return null
    const ref = id % 2 === 1 && id > 2e10 ? `relation/${(id - 1) / 2}` : `way/${id}`
    const entry = landmarkList.find((e) => (Array.isArray(e.osm) ? e.osm : e.osm ? [e.osm] : []).includes(ref))
    return { label: entry?.name ? `${entry.name} (${ref})` : `an ordinary building (${ref})`, x, y, z }
  }
  /** the landmarks round a point, nearest first, by name and distance */
  const nearestNames = async (at: { x: number; z: number }): Promise<string[]> => {
    const places = await allPlaces().catch(() => [] as Place[])
    // (not the kit's unnamed ones, "fac 23757707": a number tells nobody what they are looking at)
    const near = places.filter((q) => q.lat !== undefined && q.lon !== undefined && !/^[a-z]+ \d+$/.test(q.name))
      .map((q) => { const p = proj.toLocal({ lat: q.lat!, lon: q.lon! }); return { name: q.name, d: Math.hypot(p.x - at.x, p.z - at.z) } })
      .filter((q) => q.d < 400).sort((a, b) => a.d - b.d)
    const seen = new Set<string>()
    return near.filter((q) => !seen.has(q.name) && !!seen.add(q.name)).slice(0, 3).map((q) => `${q.name} (${Math.round(q.d)} m)`)
  }
  /*
   * BUG REPORTS (ui/bugs.ts): the camera's place is taken as the key goes down, and the names joined to it as they come.
   */
  const bugs = new URLSearchParams(location.search).get('dev') === '1' ? new BugReports() : null
  const reportBug = (): void => {
    if (!bugs) return
    const facing = lookingAt()
    const dir = camera.getForwardRay().direction
    // the spot pointed at: what the middle of the view is on, else where its ray meets the ground, else what the camera is about
    let spot: { x: number; y: number; z: number } | null = facing
    for (let d = 2; !spot && d < 900 && dir.y < 0; d += 2) {
      const x = camera.position.x + dir.x * d, y = camera.position.y + dir.y * d, z = camera.position.z + dir.z * d
      if (y <= city.terrain.heightAt(x, z)) spot = { x, y, z }
    }
    if (!spot) { const a = frozen ? orbit.look : lastAt; spot = { x: a.x, y: city.terrain.heightAt(a.x, a.z), z: a.z } }
    const ll = proj.toLatLon({ x: spot.x, z: spot.z })
    const cl = proj.toLatLon({ x: camera.position.x, z: camera.position.z })
    const place: BugPlace = {
      city: opts.city, bake: (index as { bake?: string }).bake, lat: ll.lat, lon: ll.lon, spot,
      camLat: cl.lat, camLon: cl.lon, cam: { x: camera.position.x, y: camera.position.y, z: camera.position.z },
      bearing: ((Math.atan2(dir.x, dir.z) * 180) / Math.PI + 360) % 360,
      pitch: (Math.asin(Math.max(-1, Math.min(1, dir.y))) * 180) / Math.PI,
      street: frozen ? undefined : nav.edge.name || undefined, facing: facing?.label,
    }
    bugs.report(place)
    void nearestNames(spot).then((near) => { place.near = near })
  }
  /*
   * WHERE I HAVE BEEN ("a ball or something at the location of past bug reports, so i'd know if i reported it before"): a ball at each
   * report's spot on a thin post, so it shows over the roofs, red until it has been copied, then grey. Drawn through nothing else.
   */
  const bugMarkers: Mesh[] = []
  const showBugs = (): void => {
    for (const m of bugMarkers.splice(0)) m.dispose()
    if (!bugs) return
    const red = bugMarkerMaterial('bug-new', [1, 0.12, 0.1])
    const grey = bugMarkerMaterial('bug-copied', [0.62, 0.62, 0.66])
    for (const b of bugs.all) {
      if (b.city !== opts.city || !b.spot) continue
      const ball = CreateSphere('bug-ball', { diameter: 1.6, segments: 8 }, scene)
      ball.position.set(b.spot.x, b.spot.y + 1, b.spot.z)
      const post = CreateCylinder('bug-post', { height: 40, diameter: 0.14, tessellation: 5 }, scene)
      post.position.set(b.spot.x, b.spot.y + 21, b.spot.z)
      for (const m of [ball, post]) { m.material = b.copied ? grey : red; m.isPickable = false; m.renderingGroupId = 3; bugMarkers.push(m) }
    }
  }
  const bugMarkerMaterial = (name: string, c: [number, number, number]): StandardMaterial => {
    const had = scene.getMaterialByName(name) as StandardMaterial | null
    if (had) return had
    const m = new StandardMaterial(name, scene)
    m.emissiveColor = new Color3(c[0], c[1], c[2])
    m.diffuseColor = new Color3(0, 0, 0)
    m.specularColor = new Color3(0, 0, 0)
    m.disableLighting = true
    return m
  }
  if (bugs) {
    bugs.onChanged = showBugs
    showBugs()
    // and to beacons, pinned to the spot looked at, with a screenshot (src/telemetry.ts; nothing when telemetry is off)
    bugs.onReport = (b) => telemetryBug(b.text, { lat: b.lat, lon: b.lon, alt: b.spot.y },
      { street: b.street, facing: b.facing, near: b.near, cam: { lat: b.camLat, lon: b.camLon, y: b.cam.y }, bearing: b.bearing, pitch: b.pitch, localSpot: b.spot, geo: geoHere() })
    bugs.onSaved = (n, stored) => debug.toast(stored ? `bug report saved: ${n} in all (Menu → Bug reports)` : 'could not save the bug report: browser storage is full or off')
    bugs.onGo = (b) => { if (opts.goTo) { const why = opts.goTo(`${b.lat}, ${b.lon}`, true); if (why) debug.toast(why) } }
  }
  const debug = new DebugPanel(toggleLook, (latLon = false) => {
    const at = frozen ? { x: orbit.look.x, z: orbit.look.z } : lastAt
    const ll = proj.toLatLon(at)
    const text = `${ll.lat.toFixed(6)}, ${ll.lon.toFixed(6)}`
    /*
     * AND WHAT IT IS (owner, 2026-10-30: "is there any way to see what the nearest landmark is? I'm unfamiliar with paris and don't
     * know french"): the building in the middle of the view by its name or its OSM way, and the nearest landmarks by distance.
     * The clipboard stays a bare "lat, lon", which is what pastes into Google Maps.
     */
    const facing = lookingAt()
    /*
     * THE GEOCODE (ui/geocode.ts; owner, 2026-11-29): C copies the camera's pose as eight characters — what bug reports are
     * filed under, and what G or a paste takes back to the same view. The lat, lon is still in the toast.
     */
    const geo = geoHere()
    void Promise.all([copyText(latLon ? text : geo ?? text), nearestNames(at)]).then(([ok, names]) => {
      debug.toast(`${ok ? 'copied' : 'could not copy'}  ${geo ? `${geo}  ·  ` : ''}${text}`
        + (facing ? `\nlooking at: ${facing.label}` : '')
        + (names.length ? `\nnearest: ${names.join(' · ')}` : '')
        + `\nedge ${nav.mapEdgeId()}${nav.edge.name ? ` · ${nav.edge.name}` : ''}   ?city=${opts.city}&start=${nav.mapEdgeId()}`, 9000)
    })
  }, opts.goTo && (() => {
    const text = prompt('Go to — a geocode (ABCD-EFGH, from C or the = display) or "lat, lon" (from Street View or Google Maps):')
    if (!text) return
    const why = decodeGeo(text) ? geoGo(text) : opts.goTo!(text)
    if (why) debug.toast(why)
  }), () => {
    const mode = paths.cycle()
    debug.toast(mode === 'full'
      ? 'paths (full): blue streets, green paths, chevrons one-way; yellow = a junction with a choice, red = dead end;\n'
        + 'white = the edge you are on; the next junction\'s exits violet left, white straight, orange right'
      : mode === 'subtle' ? 'paths: quiet (J again for the full view)' : 'paths hidden')
  })
  // and pasting coordinates anywhere on the page goes there too
  addEventListener('paste', (e) => {
    if (!opts.goTo || (e.target instanceof HTMLElement && e.target.closest('input, textarea, select'))) return
    const text = e.clipboardData?.getData('text') ?? ''
    const geo = decodeGeo(text) !== null
    if (!geo && !parseLatLon(text)) return
    e.preventDefault()
    const why = geo ? geoGo(text) : opts.goTo(text)
    if (why) debug.toast(why)
  })
  /*
   * OBSERVE FROM THE TOP (owner, 2026-10-03: "a toast that allows you to press o to Observe from the top of major high up
   * landmarks, like Sutro, Salesforce Tower, Coit Tower, de Young Tower"). Near one, a pill offers it (tappable on a
   * phone); O lifts the paused camera to its top to look round, O or P comes back down. Heights are the viewing level,
   * metres over the ground at its foot.
   */
  const OBSERVE = (pkg.region === 'san-francisco' ? [
    { name: 'Sutro Tower', lat: 37.75523, lon: -122.45277, top: 235 },
    { name: 'Salesforce Tower', lat: 37.78977, lon: -122.39687, top: 300 },
    { name: 'Coit Tower', lat: 37.80239, lon: -122.40582, top: 62 },
    // (the tower itself, at the museum's north-east corner, from the model's own top: the museum's centre put the eye
    //  over its roof, 65 m from the tower — owner, 2026-10-06)
    // (53: two over the lid of the rebuilt tower, whose glazed floor is 46–50 m — 47 put the eye inside it, 2026-10-27)
    { name: 'the de Young\'s Hamon Tower', lat: 37.772015, lon: -122.468316, top: 53 },
    { name: 'the Transamerica Pyramid', lat: 37.79519, lon: -122.40279, top: 230 },
    /*
     * Not a top but a dark room (owner, 2026-10-06: "push O to observe in the camera obscura"): the eye at the Giant
     * Camera's lens, turning slowly round as its mirror does, and the picture thrown onto the round table inside
     * (render/obscura.ts). Offered only close to it.
     */
    { name: 'the Camera Obscura', lat: 37.778257, lon: -122.514234, top: 6, obscura: 'Camera Obscura', reach: 45 },
    /*
     * Not a top either but a room open to the sky (owner, 2026-10-27: "Three Gems … a tunnel leading to a hemispherical
     * underground chamber, with a hole in the top, making a 'skyspace'"): the eye seated in Turrell's chamber in the
     * de Young's garden (render/landmarks/sf/de-young-garden.ts), looking up through the oculus. Offered from 100 m: the
     * garden's own paths are not on the ride network, and a rider dropped beside it comes out on a way ~100 m off.
     */
    { name: 'Three Gems', lat: 37.7710835, lon: -122.4695866, top: THREE_GEMS_EYE, skyspace: 'Three Gems', reach: 100 },
  ] : pkg.region === 'paris' ? PARIS_OBSERVE : [] as ObservePoint[])
    .map((o) => ({ obscura: undefined as string | undefined, skyspace: undefined as string | undefined, exact: false, aloft: false, reach: 150, ...o, ...proj.toLocal({ lat: o.lat, lon: o.lon }) }))
  let observing: string | null = null
  const nearTop = (at: { x: number; z: number }): (typeof OBSERVE)[number] | null =>
    // (the nearest in reach: La Défense's towers are 300–400 m apart, their reaches overlap)
    OBSERVE.reduce<(typeof OBSERVE)[number] | null>((b, o) => { const d = Math.hypot(o.x - at.x, o.z - at.z); return d < o.reach && (!b || d < Math.hypot(b.x - at.x, b.z - at.z)) ? o : b }, null)
  let table: { dispose(): void } | null = null
  let turning: (() => void) | null = null
  /** off the Camera Obscura's table, by whatever way the view ended (O, ⏸, the map) */
  const leaveTable = (): void => {
    table?.dispose(); table = null
    // (and out of Three Gems: the look tips down again)
    orbit.pitchRange = [0.02, 1.5]
    if (turning) { scene.onBeforeRenderObservable.removeCallback(turning); turning = null }
  }
  const comeDown = (): void => {
    observing = null
    observeAir = false
    setRegionFog(scene, placeAir())
    leaveTable()
    frozen = false
    orbit.active = false
    debug.frozen(false)
    lookPad?.show(false)
  }
  const goUp = (o: (typeof OBSERVE)[number]): void => {
    held = null
    frozen = true
    orbit.active = true
    const l = orbit.look
    l.x = o.x
    l.z = o.z
    l.yaw = Math.atan2(-Math.sin(camHeading), -Math.cos(camHeading))
    l.pitch = 0.12
    l.dist = 3
    // the eye just over the MODEL's own top where one is placed there (the guessed heights put it inside Coit Tower)
    let topY = city.terrain.heightAt(o.x, o.z) + o.top
    for (const p of landmarks?.placed ?? []) {
      if (o.skyspace) {
        // the chamber's middle, wherever the model stands; its floor is the ground there (de-young-garden.ts)
        if (p.name === o.skyspace) { l.x = p.x; l.z = p.z; topY = city.terrain.heightAt(p.x, p.z) + o.top }
        continue
      }
      if (o.obscura) {
        // the lens: just over the camera's own roof, wherever the model stands (not over the Cliff House beside it)
        if (p.name === o.obscura && p.y !== undefined && p.height !== undefined) { l.x = p.x; l.z = p.z; topY = p.y + p.height + 0.6 }
        continue
      }
      if (!o.exact && Math.hypot(p.x - o.x, p.z - o.z) < 40 && p.y !== undefined && p.height !== undefined) topY = Math.max(topY, p.y + p.height + 2)
    }
    orbit.lift = topY - city.terrain.heightAt(o.x, o.z) - 1.5
    observing = o.name
    // (the thin air of the top; not in the Camera Obscura or Three Gems, which look at near things)
    if (!o.obscura && !o.skyspace) { observeAir = true; setRegionFog(scene, placeAir()) }
    debug.frozen(true)
    lookPad?.show(true)
    if (o.obscura) {
      // looking out a little down over the sea, the mirror turning once in three minutes
      l.pitch = -0.22
      l.dist = 0.5
      orbit.lift = topY - city.terrain.heightAt(l.x, l.z)
      table = obscuraView(camera)
      let last = performance.now()
      turning = () => { const now = performance.now(); l.yaw += ((now - last) / 1000) * (Math.PI * 2 / 180); last = now }
      scene.onBeforeRenderObservable.add(turning)
      hud.banner('Inside the Camera Obscura', touchScreen() ? 'the lens turns slowly · drag to look · ⏸ to come out' : 'the lens turns slowly · drag to look · O to come out', 4500)
      return
    }
    if (o.skyspace) {
      // seated in the chamber, the eye under the focus and looking up at it through the oculus; a drag turns the view
      // round the sky and tips it no lower than the chamber's wall
      orbit.pitchRange = [-1.5, -0.25]
      l.pitch = -1.2
      l.dist = 2.4
      orbit.lift = topY + l.dist * Math.sin(-l.pitch) - city.terrain.heightAt(l.x, l.z) - 1.5
      hud.banner('Inside Three Gems', touchScreen() ? 'the sky through the oculus · drag to look · ⏸ to come out' : 'the sky through the oculus · drag to look · O to come out', 4500)
      return
    }
    hud.banner(o.aloft ? `Aloft in ${o.name}` : `The top of ${o.name}`, touchScreen() ? 'drag to look round · ⏸ to come down' : 'drag to look round · O to come down', 4500)
  }
  addEventListener('keydown', (e) => {
    if (e.code !== 'KeyO' || e.ctrlKey || e.metaKey || (e.target instanceof HTMLElement && e.target.closest('input, textarea, select'))) return
    if (observing && frozen) { comeDown(); return }
    const o = !frozen && !skystar?.aboard ? nearTop(lastAt) : null
    if (o) goUp(o)
  })
  /** once a frame, from the ride loop: the pill by a tall landmark */
  const observeTick = (at: { x: number; z: number }): void => {
    // (unpaused some other way — ⏸ on a phone, a jump on the map: the table and its turning go too)
    if (observing && !frozen) { observing = null; observeAir = false; setRegionFog(scene, placeAir()); leaveTable() }
    // (not while riding a wheel or a balloon: the ride is its own view)
    const o = frozen || skystar?.aboard ? null : nearTop(at)
    const what = o?.obscura ? `look in ${o.name}` : o?.skyspace ? `sit in ${o.name}` : o?.aloft ? `observe from ${o.name}, aloft` : `observe from the top of ${o?.name}`
    hud.observe(o ? (touchScreen() ? `🔭 ${what[0].toUpperCase()}${what.slice(1)}` : `🔭 Press O to ${what}`) : null, o ? () => goUp(o) : undefined)
  }
  /*
   * SEARCH (ui/search.ts; Menu → Search, or /): every landmark in the city, filtered as you type, and the rider goes
   * there by the same road as a pasted "lat, lon" (ui/goto.ts). It replaces the `?dev=1` box over the large map,
   * which knew where barely a tenth of them were. The list is built the first time it is opened.
   */
  const search = opts.goTo ? new SearchScreen(allPlaces) : null
  if (search) {
    search.onPick = (p) => {
      const why = opts.goTo!(`${p.lat}, ${p.lon}`, true)
      if (why) return why
      // the map gets out of the way: you asked to go there in order to LOOK at it
      if (minimap.isLarge) toggleMap()
      hud.banner(p.name, `${p.lat!.toFixed(5)}, ${p.lon!.toFixed(5)}`)
      return null
    }
  }

  const label = document.getElementById('label')
  // ODbL: the attribution has to travel with the data and be visible, not just sit in the package. The
  // short form is the one OSM asks for on a screen; the full notice Overpass returned is in the package.
  if (label) label.textContent = `© OpenStreetMap contributors`

  const camera = new FreeCamera('chase', new Vector3(0, 2, 0), scene)
  // a tighter near plane wastes depth precision, and the ground layers are only centimetres apart
  camera.minZ = 0.9
  camera.maxZ = 1400   // comfortably outside the sky dome (SKY_RADIUS)
  camera.fov = 1.02
  scene.activeCamera = camera
  // EXPERIMENTAL VR (render/vr.ts): Chrome with a headset only; the headset rides along with this camera
  let vr: VrHandle | null = null
  void setupVr(scene).then((h) => { vr = h }).catch((e) => console.warn('VR unavailable:', e))
  /*
   * FIRST PERSON (H, Menu → Ride, `?view=first`; owner, 2026-11-27): the eye at the rider's own eyes, the arms, the
   * hands on the bars, the stem and the front wheel in the bottom of the view (render/rider.ts `eyeAt`: a helmet cam,
   * just behind and above the eyes, since the kit's upright pose has the hands under the chin). The near plane comes
   * in for it — the shoulders are under half a metre off — and goes back out for the chase camera, whose
   * depth precision the ground layers need. Aboard a transit, frozen or from above, it is the usual camera.
   */
  const FPV = {
    /** near plane, m: the shoulders are ~0.4 m from the helmet cam (render/rider.ts FPV_BACK/FPV_UP) */
    minZ: 0.3,
    /** vertical field of view, rad: wider than the chase camera's so the bars and wheel are in it */
    fov: 1.4,
    /** looking down from the road ahead, rad, so the bike is in the bottom of the frame */
    pitch: 0.4,
    /** how much of the body's lean the view rolls with */
    roll: 0.6,
    /** how fast the view follows the bike's heading, 1/s */
    turn: 10,
  }
  let firstPerson = opts.view === 'first'
  try { if (opts.view !== 'high' && localStorage.getItem('cityengine.view') === 'first') firstPerson = true } catch { /* private mode */ }
  let fpvHeading = nav.heading()
  let fpvOn = false
  const setFirstPerson = (on: boolean): void => {
    firstPerson = on
    try { localStorage.setItem('cityengine.view', on ? 'first' : 'chase') } catch { /* fine */ }
    hud.note(on ? 'first-person view' : 'chase view')
  }
  addEventListener('keydown', (e) => {
    if (e.code !== 'KeyH' || e.repeat || e.metaKey || e.ctrlKey || e.altKey) return
    if (e.target instanceof HTMLElement && e.target.closest('input, textarea, select')) return
    setFirstPerson(!firstPerson)
  })
  // speed, felt (ui/speedlines.ts): the view opens and streaks rush past the edges on a fast descent
  const speedLines = off.has('speedlines') || opts.freeze ? null : new SpeedLines()

  /*
   * Photo mode (src/render/photo.ts): P toggles fog off for clean aerial screenshots, [ and ] pull the draw
   * distance in and push it out. `?fog=off&far=6000` does the same from the URL for an unattended run.
   */
  photoMode(scene, camera, (s) => hud.banner(s))
  // Chrome's ~3 GB ceiling is fatal and silent (BUGS.md #121): say so while there is still a tab to say it in
  watchHeap((m) => hud.banner('memory', m))
  if (new URLSearchParams(location.search).get('mem') === '1') showMemory(scene, opts.tier ?? 'desktop')
  /*
   * THE MEMORY GOVERNOR (phones: src/tier.ts `memoryBudget`; owner, 2026-10-01: a Safari tab is killed at ~1 GB "with
   * no available instrumentation"). Every five seconds the footprint is ESTIMATED — the JS heap from a measured
   * model (a base plus a cost per tile held), the GPU from Babylon's own record of every buffer and texture — and
   * the massing ring pulled in by one when it is over budget (the tiles beyond it are dropped by the next
   * `wantTiles`), or grown back by one when the bigger ring would still fit with 5% to spare. `?budget=` sets the
   * MB; `window.__governor()` says what it decided.
   */
  const memBudget = Number(new URLSearchParams(location.search).get('budget')) || tier.memoryBudget
  const heapBudget = Number(new URLSearchParams(location.search).get('heapbudget')) || tier.heapBudget
  if (memBudget || heapBudget) {
    const last = { estimate: 0, heap: 0, mid: MID, changes: 0, bit: '' }
    ;(window as unknown as Record<string, unknown>).__governor = () =>
      ({ ...last, memBudget, heapBudget, held: tileLevel.size })
    setInterval(() => {
      const g = gpuMB(scene)
      /*
       * TWO ESTIMATES, because iOS enforces two different ceilings and they are nowhere near each other:
       * the JS heap on its own (the owner's 384 MB), and the whole footprint with every GPU buffer and
       * texture in it (the ~1 GB). Measuring the heap against the footprint's number, or the other way
       * round, gets one of them badly wrong — which it did: the heap's 384 was being applied to an
       * estimate that counted every texture, so the rings shut the moment a city loaded.
       */
      const heap = Math.round(tier.heapBase + HEAP_PER_TILE_MB * tileLevel.size)
      const estimate = Math.round(heap + g.buffers + g.textures)
      last.estimate = estimate
      last.heap = heap
      const grow = (8 * MID + 24) * (HEAP_PER_TILE_MB + GPU_PER_TILE_MB)
      const heapGrow = (8 * MID + 24) * HEAP_PER_TILE_MB
      const overFootprint = !!memBudget && estimate > memBudget
      const overHeap = !!heapBudget && heap > heapBudget
      // Room for a bigger ring only when BOTH would still fit: whichever is tighter decides.
      const roomToGrow = (!memBudget || estimate + grow < memBudget * 0.95)
        && (!heapBudget || heap + heapGrow < heapBudget * 0.95)
      if ((overFootprint || overHeap) && MID > tier.minMid) {
        setRings(VIEW, MID - 1)
        last.changes++
        last.bit = overHeap ? 'heap' : 'footprint'
        console.info(overHeap
          ? `[memory] heap ~${heap} MB of ${heapBudget}: massing ring in to ${MID}`
          : `[memory] ~${estimate} MB of ${memBudget}: massing ring in to ${MID}`)
      } else if (roomToGrow && MID < (rings?.[1] ?? tier.mid)) {
        setRings(VIEW, MID + 1)
        last.changes++
        console.info(`[memory] heap ~${heap} MB, all ~${estimate} MB: massing ring out to ${MID}`)
      }
      last.mid = MID
    }, 5000)
  }

  /*
   * THE PAUSE MENU (ui/menu.ts, docs/HUD.md): everything a rider does not need in the next ten seconds. ☰ on every
   * screen, Escape, a remote's Menu or Back; the ride is held while it is open. What it lists is built each time a
   * list is shown, so it is always current (on a cable car, carrying an order, looking round).
   */
  const devTools = editing || ['dev', 'buttons'].some((k) => new URLSearchParams(location.search).get(k) === '1')
  let minimapOn = false
  let menuHeld = false
  const imperialNow = (): boolean => {
    const u = settings().units
    return u === 'auto' ? region(pkg.region).units === 'imperial' : u === 'mph'
  }
  onSettings((s) => {
    hud.setUnits(imperialNow() ? 'imperial' : 'metric')
    minimapOn = s.minimap
    document.documentElement.classList.toggle('sr-minimap', s.minimap)
  })
  /** what a key does, for a menu item that does the same: the key's own handler stays the one place it is done */
  /** `shift` for a binding that wants it; nothing does at the moment, and it costs nothing to keep. */
  const press = (code: string, shift = false): void => {
    const key = code.replace(/^Key/, '').toLowerCase()
    const init = { code, key: shift ? key.toUpperCase() : key, shiftKey: shift, bubbles: true }
    dispatchEvent(new KeyboardEvent('keydown', init))
    dispatchEvent(new KeyboardEvent('keyup', init))
  }
  const far = (m: number): string => (imperialNow() ? `${(m / 1609.344).toFixed(2)} mi` : `${(m / 1000).toFixed(2)} km`)
  /** a distance still to go: feet or metres when short, a tenth of a mile or kilometre when not */
  const toGo = (m: number): string => imperialNow()
    ? (m < 805 ? `${Math.round(m * 3.28084 / 50) * 50} ft` : `${(m / 1609.344).toFixed(1)} mi`)
    : (m < 1000 ? `${Math.round(m / 10) * 10} m` : `${(m / 1000).toFixed(1)} km`)
  const clock = (sec: number): string => {
    const t = Math.round(sec)
    const mm = String(Math.floor(t / 60) % 60), ss = String(t % 60).padStart(2, '0')
    return t >= 3600 ? `${Math.floor(t / 3600)}:${mm.padStart(2, '0')}:${ss}` : `${mm}:${ss}`
  }
  let restartNeeded = false
  const settingsGroup = (group: SettingDef['group']): MenuItem[] => [
    ...SETTING_DEFS.filter((d) => d.group === group).map((d): MenuItem => ({
      label: d.label,
      choices: d.choices.map((c) => c.label),
      value: () => Math.max(0, d.choices.findIndex((c) => c.value === settings()[d.key])),
      set: (i) => { setSetting(d.key, d.choices[i].value as never); if (d.applies === 'ride') restartNeeded = true },
      note: d.applies === 'ride' ? 'Takes effect when the ride restarts' : undefined,
    })),
    ...(group === 'Display' && card ? [{ label: 'Facts about nearby landmarks', choices: ['Off', 'On'], value: () => (card.isOn ? 1 : 0),
      set: (i: number) => card.set(i === 1) }] : []),
    ...(restartNeeded ? [{ label: 'Restart the ride now', run: () => location.reload() }] : []),
  ]
  const groups = [...new Set(SETTING_DEFS.map((d) => d.group))]
  /** a key's name beside an item, where there is a keyboard to press it on */
  const keyHint = (k: string): string | undefined => (document.documentElement.classList.contains('sr-touch-on') ? undefined : k)
  /*
   * Everything you can press, in one place (owner, 2026-10-21: "a help screen available on the menu or by
   * pressing ? that just shows available keys OR on mobile a mobile specific help").
   *
   * Two lists, because a phone and a keyboard have nothing in common here. `touchScreen()` is read when
   * the menu is opened, not once at startup, so a tablet with a keyboard plugged in later still gets the
   * right one.
   *
   * Only what somebody would actually look up. Coast (C) and the second and third pause keys (P, F) are
   * left out although they work — owner, 2026-10-21: *"c to coast on desktop help isnt necsesary to
   * document"*, *"p, f, c... very rarely used"*. Boarding is off both lists: the ride offers it on screen
   * at the moment it is possible, which is better than a key in a list somebody has to go and find — and
   * on a touch screen it is a button, not a tap on the stop, so that line had been wrong as well.
   */
  const helpItems = (): MenuItem[] => touchScreen() ? [
    { label: 'Steer', info: 'touch left or right' },
    { label: 'Effort', info: 'the slider' },
    { label: 'Turn around', info: 'double-tap low down' },
    { label: 'Pause', info: 'the ⏸ button' },
    { label: 'Look around', info: 'drag to turn, pinch to zoom' },
    { label: 'Map', info: 'Menu → Map, pinch to zoom' },
    { label: 'Search landmarks', info: 'Menu → Search' },
  ] : [
    { label: 'Steer', info: '← →  or  A D' },
    { label: 'Effort', info: '↑ ↓  (hold shift for bigger steps)' },
    { label: 'Pause, look around', info: 'space' },
    { label: 'While paused', info: 'W A S D to move, Q E down and up, drag to orbit, wheel to zoom' },
    { label: 'Turn around', info: 'U' },
    { label: 'First-person view', info: 'H' },
    { label: 'Straight on', info: 'S' },
    { label: 'Map', info: 'M' },
    { label: 'Search landmarks', info: '/' },
    { label: 'Menu', info: 'Esc' },
    { label: 'This list', info: '?' },
  ]

  /** How the graphics setting reads in the menu (ui/settings.ts has the same four). */
  const QUALITY_NAME: Record<string, string> = { ultra: 'Low', phone: 'Medium', desktop: 'High' }

  const menu = new Menu(() => [
    /*
     * Said here, at the top, for as long as it is true: the graphics are where they are because a ride
     * crashed, not because anybody chose it. Nothing at all when the setting is Auto, which is the
     * default and worth no remark (owner, 2026-10-21). Choosing any quality clears it.
     */
    ...((): MenuItem[] => {
      const q = autoReduced()
      return q ? [{ label: `Graphics: ${QUALITY_NAME[q] ?? q}`, info: 'lowered after a crash · Settings → Graphics' }] : []
    })(),
    { label: frozen ? 'Ride on' : 'Resume', run: () => { if (frozen) toggleLook() } },
    { label: 'Map', hint: keyHint('M'), run: toggleMap },
    ...(search ? [{ label: 'Search', hint: keyHint('/'), run: () => search.open() }] : []),
    ...(frozen ? [] : [{ label: 'Look around', hint: keyHint('P'), run: toggleLook }]),
    // (on Dandyhorse it ends the session for good, so it asks first; standalone, Done on the summary rides on)
    opts.platform
      ? { label: '🏁 End ride', hint: 'finish the session', sub: (): MenuItem[] => [
        { label: 'End the session now?', info: `${far(nav.travelled)} · ${clock(simSeconds)}` },
        { label: 'Yes, end the ride', run: endSession },
        { label: 'No, keep riding', run: () => {} },
      ] }
      : { label: '🏁 End ride', hint: 'see the summary', run: endSession },
    { label: 'Ride', sub: (): MenuItem[] => [
      { label: 'Turn around', hint: keyHint('U'), run: () => (controls.press ? controls.press('back') : nav.turnAround()) },
      { label: firstPerson ? 'Chase view' : 'First-person view', hint: keyHint('H'), run: () => setFirstPerson(!firstPerson) },
      ...(transit.aboard ? [{ label: 'Get off', hint: keyHint('B'), run: transitAction },
        { label: 'Get off right here', hint: 'if stuck', run: () => {
          const pos = transit.abandon(placeOnGraph)
          if (pos) backOnStreet(pos)
          hud.banner('Off the transit', 'put back on the nearest street')
        } }] : transit.boardable ? [{ label: 'Get on', hint: keyHint('B'), run: transitAction }] : []),
      ...((destination || route) && !guide ? [{ label: 'Clear the route', hint: keyHint('N'), run: clearRoute }] : []),
    ] },
    ...(opts.tour ? [{ label: 'Tour', sub: (): MenuItem[] => guide ? [
      { label: guide.tour.name, info: `stop ${guide.upcoming?.n ?? guide.count} of ${guide.count}` },
      ...(guide.upcoming ? [{ label: 'Next', info: `${guide.upcoming.name ?? ''}${route ? ` · ${toGo(route.length)}` : ''}` }] : []),
      { label: 'Skip this stop', run: () => onGuide([guide?.skip() ?? null]) },
      { label: 'Choose another tour', run: () => void chooseTour() },
      { label: 'End the tour', hint: 'free ride', run: () => { endTour(); hud.banner('Free ride', 'ride wherever you like') } },
    ] : [
      { label: 'Free ride', info: 'no route' },
      { label: 'Choose a tour', run: () => void chooseTour() },
    ] }] : []),
    ...(!deliveries ? [] : [{ label: 'Deliveries', sub: (): MenuItem[] => [
      { label: 'Earned', info: `$${earned.toFixed(2)}` },
      { label: 'Delivered', info: String(delivered) },
      { label: 'Level', info: String(delivery.level) },
      ...(delivery.phase === 'toDropoff' ? [{ label: 'Eat the order', hint: 'full energy, no pay', run: () => onDelivery(delivery.eat()) }] : []),
    ] }]),
    { label: 'Session', sub: (): MenuItem[] => [
      // (where, for a bug report: "what is this train doing here?")
      { label: 'Where', info: `${placeName(lastAt)} · ${(() => { const ll = proj.toLatLon(lastAt); return `${ll.lat.toFixed(5)}, ${ll.lon.toFixed(5)}` })()}` },
      { label: 'Riding time', info: clock(simSeconds) },
      { label: 'Distance', info: far(nav.travelled) },
      ...(simSeconds > 10 ? [{ label: 'Average speed', info: imperialNow()
        ? `${(nav.travelled / simSeconds * 2.23694).toFixed(1)} mph` : `${(nav.travelled / simSeconds * 3.6).toFixed(1)} km/h` }] : []),
      ...(energy ? [{ label: 'Energy', info: `${Math.round(energy.level * 100)}%` }] : []),
    ] },
    ...(!bugs ? [] : [{ label: 'Bug reports', sub: (): MenuItem[] => [
      { label: 'Report a bug here', hint: keyHint('B'), run: reportBug },
      { label: 'All reports', info: String(bugs.count), run: () => bugs.list() },
    ] }]),
    { label: 'Settings', sub: (): MenuItem[] => groups.map((g) => ({ label: g, sub: () => settingsGroup(g) })) },
    { label: 'Help', sub: helpItems },
    { label: 'About', sub: (): MenuItem[] => [
      { label: 'Map data', info: '© OpenStreetMap contributors, ODbL' },
      { label: 'Engine', info: 'Babylon.js, Apache 2.0' },
      { label: 'Tag rules', info: 'streets-gl, MIT' },
      { label: 'Buildings, trees, cars', info: 'made here, CC0' },
    ] },
    ...(devTools ? [{ label: 'Developer', sub: (): MenuItem[] => [
      { label: 'Copy location', hint: keyHint('C'), run: () => press('KeyC') },
      { label: 'Go to…', hint: keyHint('G'), run: () => press('KeyG') },
      { label: 'Paths', hint: keyHint('J'), run: () => press('KeyJ') },
      { label: 'Fog', hint: keyHint('K'), run: () => press('KeyK') },
      { label: 'Copy view', hint: keyHint('V'), run: () => press('KeyV') },
    ] }] : []),
  ])
  menu.onChange = (open) => { menuHeld = open }
  if (search) search.onChange = (open) => { menuHeld = open }
  if (bugs) bugs.onChange = (open) => { menuHeld = open }
  // `/` opens it from the ride, as in most things with a search box
  addEventListener('keydown', (e) => {
    if (!search || e.key !== '/' || e.repeat || menu.isOpen || search.isOpen) return
    const el = e.target as HTMLElement | null
    if (el && (el.tagName === 'INPUT' || el.tagName === 'TEXTAREA' || el.isContentEditable)) return
    e.preventDefault()
    search.open()
  })
  /*
   * `?` opens the key list from anywhere (owner, 2026-10-21). Shift and slash on most layouts, but not on
   * all of them, so this matches the character produced rather than the physical key — on a German or
   * French keyboard `?` is somewhere else entirely and `Slash` would be the wrong thing to watch.
   */
  addEventListener('keydown', (e) => {
    if (e.key !== '?' || e.repeat || menu.isOpen) return
    const el = e.target as HTMLElement | null
    if (el && (el.tagName === 'INPUT' || el.tagName === 'TEXTAREA' || el.isContentEditable)) return
    e.preventDefault()
    menu.push('Help', helpItems)
  })
  if (!opts.freeze) {
    const b = document.createElement('button')
    b.className = 'sr-menu-button'
    b.textContent = '☰'
    b.title = 'Menu (Esc)'
    b.setAttribute('aria-label', 'Menu')
    b.addEventListener('click', () => { if (minimap.isLarge) toggleMap(); else menu.toggle(); b.blur() })
    document.body.appendChild(b)
  }
  // Escape (or a remote's Menu / Back) opens it — unless something else open is what Escape should close
  addEventListener('keydown', (e) => {
    if (menu.isOpen || e.repeat || (e.target instanceof HTMLElement && e.target.closest('input, textarea, select'))) return
    const k = e.code || e.key
    if (k !== 'Escape' && k !== 'ContextMenu' && k !== 'GoBack') return
    if (minimap.isLarge || travel?.isOpen || welcomeOpen()) return
    e.stopImmediatePropagation()
    e.preventDefault()
    menu.open()
  }, true)

  let last = performance.now()
  let frames = 0
  // The camera lags the rider in HEADING only, never in distance. Easing its position toward a moving target
  // meant that through a corner — where the rider turns faster than the camera does — the gap between them
  // opened and closed, and the camera appeared to zoom in and out on every turn. Smoothing the angle and
  // then placing the camera at a fixed distance along it keeps the framing rock steady.
  let camHeading = nav.heading()
  let camHeight = 3.6
  let camBack = 7.5
  /** how far the camera stands off to the right: aboard a cable car, beside it */
  let camSide = 0
  /**
   * …and, on a trainer, back toward the middle of the carriageway (owner, 2026-10-17: "in trainer mode, the camera is
   * going through trees most of the time… the camera should be closer to the center of the road while pointing at the
   * avatar"). The bike keeps right, by the kerb, and a camera straight behind it stood under the street trees; on the
   * couch the rider weaves and steers round them, so there it stays behind. Eased, so a change of lane swings it gently.
   */
  let camCentre = 0
  /**
   * …and in under the trees when they keep filling the view (owner, 2026-10-29: "without steering the camera is usually
   * up in the trees… detect when the camera is persistently in trees, and zoom in to a secondary position closer to the
   * rider"). `canopyScore` is how much of the last few seconds the USUAL position's sight line to the rider ran
   * through or close by a crown (render/vegetation.ts `canopyAlong`) — the usual one, never the tucked one, which is
   * under the leaves and would read clear and send the camera straight back up into them. A street of trees on the
   * kerb blocks it a third of the time, a tree at a time; a lone tree for a moment. Over 0.35 the camera tucks in; it
   * stands back out only once that has fallen under 0.05, five seconds or so clear, so a gap between two street
   * trees does not bounce it. `camTuck` is the ease between the two, 0 out, 1 in.
   */
  let canopyScore = 0
  let tucked = false
  let camTuck = 0
  // where the camera is LOOKING, in height: the road's own profile ahead, eased (BUGS.md #207)
  let aimY = nav.elevationAhead(12)

  // Contact shadows, sun shadows, bloom, the grade and its film look, FXAA (render/post.ts) — each `?without=` by name:
  // ao, aogeo (the AO kept on the pre-pass depth even when the shadows' geometry buffer is there), shadows, bloom, grade, film, vignette, grain (AO makes the geometry buffer itself when shadows are off: the pre-pass depth misses every ShaderMaterial)
  {
    const g = new URLSearchParams(location.search).get('grade')?.split(',').map(Number)
    postStack(scene, camera, {
      ao: !off.has('ao'), aoGeometry: !off.has('aogeo'), shadows: !off.has('shadows'), bloom: !off.has('bloom'),
      grade: !off.has('grade'), film: !off.has('film'), vignette: !off.has('vignette'), grain: !off.has('grain'),
    }, g && g.length === 3 && g.every((v) => v > 0) ? { exposure: g[0], saturation: g[1], contrast: g[2] } : off.has('ao') ? GRADE_NO_AO : GRADE)
  }

  let lastState: ReturnType<typeof ride.step> | null = null
  /*
   * The SIMULATED clock (`window.__clock`, tools/route-movie.ts). Not `performance.now()`: dt is clamped to
   * 0.1 s, so any frame slower than that is time the rider never gets — on a machine drawing 8 fps a minute of
   * wall clock would be forty seconds of riding. A tool that photographs the ride every two seconds of IN-GAME
   * time, or reports how long a route took a rider, has to read the same seconds the ride model was stepped
   * with, whatever the frame rate happened to be. Advanced only where the rider actually moves, so a freeze, a pause and a cable-car
   * ride cost the rider no time at all.
   */
  let simSeconds = 0
  const frame = (): void => {
    /*
     * Nothing to draw into: a hidden or collapsed pane leaves the canvas a pixel or so tall, render targets scaled
     * from it round to zero, and WebGL logs "Framebuffer is incomplete: Attachment has zero size" every frame (the
     * owner saw it, 2026-09-29). Skip the frame, and move the clock on so the first real one is not a huge step.
     */
    if (engine.getRenderWidth() < 4 || engine.getRenderHeight() < 4) { last = performance.now(); return }
    const now = performance.now()
    const dt = Math.min(0.1, (now - last) / 1000)
    last = now

    /*
     * The whole world stops while the big map is open, however it was opened — M, the menu, or the platform bridge's Map
     * button — and goes on when it shuts (owner, 2026-10-17: "when opening map using the button on the bridge, it should
     * pause the game, and unpause when closed"). The map is drawn by the paused branch below.
     */
    if (!controls.paused() && !minimap.isLarge) {
      /*
       * The transit (sim/transit.ts): which vehicle is near enough to get on, or where the one being ridden
       * has got to. Every frame while aboard — the rider's position comes from it — and a few times a second
       * otherwise, because the search is over every train in the city.
       */
      if (transit.aboard || frames % 6 === 0) {
        transit.update({ x: lastAt.x, z: lastAt.z, speed: lastState?.speed ?? 0 }, transitViews())
        // the vehicle stopped being reported (its line was rebuilt): put the rider down rather than let
        // them follow a ghost
        if (transit.vehicleLost) {
          const pos = transit.abandon(placeOnGraph)
          if (pos) backOnStreet(pos)
          hud.banner('Off the transit', 'the vehicle is no longer running')
        }
      }
      /*
       * THE GONDOLA (docs/SALESFORCE-PARK.md): its way joins the park to the streets, but nobody rides a bike up a 24°
       * track. A rider who reaches it waits at the station (held, below) and is put aboard the cabin when it is there;
       * aboard, they are put off when it stands at the OTHER station — onto the park's loop at the top, onto the
       * street at the foot — and never back onto its way (`placeOnGraph`).
       */
      const atGondola = !transit.aboard && nav.edge.name === GONDOLA_NAME
      if (atGondola) {
        // …the cabin at THIS station: the two stand ~30 m apart on the ground, inside the boarding reach, and a rider
        // at the top was put into the cabin waiting at the foot, 13 m below (probed 2026-10-02)
        const cabin = transit.boardable
        if (cabin?.kind === 'gondola' && cabin.dwelling && Math.abs(cabin.y - lastY) < 5 && transit.board(nav.position)) {
          const v = transit.aboard!
          gondolaFrom = { x: v.x, z: v.z }
          destination = null; tour = null; clearRoute()
          hud.banner('Aboard the gondola', lastY - city.terrain.heightAt(lastAt.x, lastAt.z) > 8 ? 'down to Salesforce Plaza' : 'up to Salesforce Park')
        } else if (frames % 120 === 0) hud.note('waiting for the gondola')
      }
      /*
       * THE LIFTS (src/city/sf/bridges.ts `SALESFORCE_LIFTS`): a few seconds standing in the car, then out at the
       * other end — the deck, or the concourse at street level.
       */
      if (!transit.aboard && nav.edge.name === LIFT_NAME && liftUsed !== nav.position.edgeId) {
        if (liftTime === 0) hud.note(lastY - city.terrain.heightAt(lastAt.x, lastAt.z) > 8 ? 'the lift down…' : 'the lift up to the park…')
        liftTime += dt
        if (liftTime >= LIFT_SECONDS) {
          const pos = nav.position
          const len = nav.edge.length
          liftUsed = pos.edgeId
          liftTime = 0
          // off onto the way beyond, not the lift's own end: the lift edge climbs 18 m in 3, and a rider left on it
          // never rolls the last few centimetres off (probed 2026-10-02)
          const far = pos.reversed ? nav.edge.a : nav.edge.b
          const next = rides.nodes.get(far)?.edges.map((id) => rides.edges.get(id)).find((e) => e && e.id !== pos.edgeId && e.name !== LIFT_NAME)
          if (next) {
            const out = next.a === far
            backOnStreet({ edgeId: next.id, s: out ? Math.min(0.5, next.length / 2) : Math.max(next.length / 2, next.length - 0.5), reversed: !out })
          } else backOnStreet({ edgeId: pos.edgeId, s: pos.reversed ? 0.05 : len - 0.05, reversed: pos.reversed })
          hud.banner(lastY - city.terrain.heightAt(lastAt.x, lastAt.z) > 8 ? 'Street level' : 'Salesforce Park', '')
        }
      } else if (nav.edge.name !== LIFT_NAME) { liftUsed = -1; liftTime = 0 }
      const onCabin = transit.aboard?.kind === 'gondola' ? transit.aboard : null
      if (onCabin && gondolaFrom && onCabin.dwelling && Math.hypot(onCabin.x - gondolaFrom.x, onCabin.z - gondolaFrom.z) > 25) {
        const r = transit.alight(placeOnGraph)
        if (r.status === 'ok') { backOnStreet(r.pos); hud.banner(onCabin.y - city.terrain.heightAt(onCabin.x, onCabin.z) > 8 ? 'Salesforce Park' : 'Salesforce Plaza', touchScreen() ? 'the transit line takes you off any transit; here it is automatic' : 'B gets you off any transit; here it is automatic') }
        gondolaFrom = null
      }
      skystar?.update(dt)
      if (skystar?.dueOff() && transit.aboard?.kind === 'wheel') {
        const r = transit.alight(placeOnGraph)
        if (r.status === 'ok') { skystar.alighted(); backOnStreet(r.pos); hud.banner(skystar.spec.offBanner ?? 'Back on the ground', placeName(nav.at())) }
      }
      const prompt = transit.prompt()
      // (on a touch screen the line is the button: it says so instead of naming a key)
      if (prompt) hud.transit(touchScreen() ? prompt.replace(/^B · board/, 'Tap · board').replace(/ · (B|Esc) to get off$/, ' · tap to get off') : prompt)
      else hud.transit(null)

      // Always drained, even aboard the transit: `steering()` empties a queue, and presses kept while the
      // rider was on a cable car would all fire the frame they stepped off — including a U-turn.
      const steers = controls.steering()
      /*
       * FAST INPUT (src/sim/navigate.ts): what is held steers, every frame, and a fresh press is a tap. The arrows'
       * queued presses are the slow model's and are not used — only U-turn and S (back to the middle) are.
       */
      if (nav.fast) {
        const axis = frozen || transit.aboard ? 0 : controls.steerAxis?.() ?? 0
        if (axis !== 0 && axis !== lastAxis) nav.tap(axis)
        nav.hold(axis)
        lastAxis = axis
        // the rider's own hand at the junction ahead wins over the GPS's exit
        if (axis !== 0) ownChoiceAt = nav.next()?.nodeId ?? ownChoiceAt
      }
      for (const t of transit.aboard ? [] : steers) {
        if (t === 'back') { nav.turnAround(); continue }
        if (nav.fast) { if (t === 'straight') nav.nudge(0); continue }
        /*
         * Item H: a press with the next junction more than six seconds away is a NUDGE across the
         * carriageway (straight comes back to the middle); inside six seconds it is a turn request, as
         * always. The HUD says which it was, so the rider is never unsure what a press did.
         */
        const ahead = nav.next()
        const far = !ahead || ahead.passThrough || ahead.ahead / Math.max(2, lastState?.speed ?? 0) > 6
        // straight on (↑, S, the d-pad's up) CANCELS a signalled turn wherever the rider is — before, far from
        // the junction it only re-centred them, and a turn once asked for could not be taken back
        if (t === 'straight' && !nav.isCommitted && nav.requested !== 'straight') {
          nav.request('straight')
          ownChoiceAt = ahead?.nodeId ?? null
          hud.note('↑ straight on')
          continue
        }
        if (far) {
          nav.nudge(t === 'left' ? -1 : t === 'right' ? 1 : 0)
          hud.note(t === 'left' ? '← nudge' : t === 'right' ? 'nudge →' : 'back to the middle')
        } else {
          nav.request(t)
          // the rider's own choice for this junction wins over the GPS's
          ownChoiceAt = ahead?.nodeId ?? null
        }
      }

      const junction = transit.aboard ? null : nav.next()
      // a star junction's exits by name (BUGS.md #40): the one the rider (or the GPS) picked, else the turn's
      if (junction && !junction.passThrough) {
        const picked = nav.requestedEdge ?? resolve(junction.exits, nav.requested)?.edgeId ?? null
        hud.exits(junction.exits.map((x) => ({ edgeId: x.edgeId, angle: x.angle, name: rides.edges.get(x.edgeId)?.name })), picked)
      } else hud.exits(null, null)
      // the tour (above): its stop back after anything dropped the route, and whether a stop is coming up or reached
      // (not under the loading screen: the first stop's card is for a rider who can see it)
      if (guide && !loading && !tourPicking && !transit.aboard) {
        const t = guide.target
        if (t && (!destination || destination.x !== t.x || destination.z !== t.z)) { aimGuide(); routedAt = now }
        onGuide(guide.update(nav.at(), route ? route.length : null, route ? route.target.at : null))
      } else if (sights && !guide && !loading && frames % 15 === 0) {
        const s = sights.update(nav.at(), [], () => !tourCard?.isOpen)
        if (s) tourCard?.show('Sight', s.name, s.text, s.meta)
      }
      // a tour's sights on the way: not over a stop's card, not just before the next stop's, and spaced out
      if (sights && guide && !loading && !tourPicking && frames % 15 === 0) {
        const toNext = route ? route.length : Infinity
        const s = sights.update(nav.at(), guide.stops.filter((q) => q.n !== null), () => !tourCard?.isOpen && toNext > SIGHT_CLEAR && nav.travelled - lastCardAt > SIGHT_GAP, true)
        if (s) {
          tourCard?.show('On the way', s.name, s.text, s.meta)
          lastCardAt = nav.travelled
        }
      }
      // the GPS: keep the route current, and ask for its exit at the junction ahead
      if (destination && now - routedAt > 1000) {
        routedAt = now
        replan()
        // (a delivery's own stop is the delivery's to announce: it says "picked up" and routes on)
        if (route && route.length < 20 && !deliveryRouted && !guide) {
          const here = destination!
          const reached = placeName(here)
          if (tour && nextWaypoint()) {
            const n = tour.of - tour.left.length
            hud.banner(`${reached}`, `stop ${n - 1} of ${tour.of} · next: ${placeName(destination!)}, ${((route?.length ?? 0) / 1000).toFixed(1)} km`)
          } else {
            const name = tour?.name
            hud.banner(name ? `${name} — complete` : `You have arrived: ${reached}`, name ? `the last stop: ${reached}` : '', 6000)
            clearRoute()
          }
        }
      }
      /*
       * Asked for even once the choice has latched (owner, 2026-11-06: the rider "goes right past the turn about 1/4
       * of the time"). Crossing a junction resets the turn to straight, and on a short block at speed the next one is
       * already inside the commit distance — so it latched straight in that same step, before this ever ran, and the
       * old `!nav.isCommitted` guard then kept the route's exit out. The edge still wins at the node (`step`); only the
       * turn intent is left alone once latched, or it would carry on to the junction after.
       */
      if (route && junction && !junction.passThrough && ownChoiceAt !== junction.nodeId) {
        const want = route.leave.get(junction.nodeId)
        // (the route's exit even where the junction's offer folded it into a neighbour: `Navigator` takes it by edge)
        const exit = want === undefined ? undefined
          : junction.exits.find((x) => x.edgeId === want) ?? exits(rides, junction.nodeId, nav.edge.id).find((x) => x.edgeId === want)
        if (exit && nav.requestedEdge !== exit.edgeId) { if (!nav.isCommitted) nav.request(exit.turn); nav.requestEdge(exit.edgeId) }
      }
      /*
       * The route's line: how far, and the next turn. Not during a delivery, whose compass pill already says how far,
       * and with no street names (owner, 2026-10-14: "user neither knows nor cares about street names"); the turn
       * itself shows on the arrows.
       */
      if (route && !delivery.job) {
        const want = junction ? route.leave.get(junction.nodeId) : undefined
        const exit = want === undefined || !junction ? undefined : junction.exits.find((x) => x.edgeId === want)
        const left = toGo(route.length)
        const next = route.turnRound ? 'turn round' : exit && junction && exit.turn !== 'straight' ? `${exit.turn} soon` : ''
        // a tour: which stop and how far to it, then how far ridden of the whole (owner, 2026-10-29: "display current
        // and total distance, as well as current and total waypoints")
        let line = `${tour ? `${tour.of - tour.left.length}/${tour.of} · ` : ''}${left}`
        if (guide) {
          const km = statsOf(guide.tour)?.km
          const d = (m: number): string => (imperialNow() ? (m / 1609.344) : (m / 1000)).toFixed(1)
          const unit = imperialNow() ? 'mi' : 'km'
          const ridden = nav.travelled - tourFrom.m
          line = `Stop ${guide.upcoming?.n ?? guide.count}/${guide.count} · ${left} · `
            + (km ? `${d(ridden)} of ${d(km * 1000)} ${unit}` : `${d(ridden)} ${unit} ridden`)
        }
        hud.gps(`⌖ ${line}${next ? ` · ${next}` : ''}`)
      } else if (route) hud.gps(null)
      paths.follow(nav.at())
      paths.update(nav.edge.id, junction, nav.requested)
      const edge = nav.edge
      // the corner the rider is approaching, if they are about to turn into one
      let radius = Infinity
      if (junction) {
        // A dead end is the tightest corner there is: the rider has to stop and turn the bike round. Feeding
        // it through the same corner model brakes them to walking pace on the approach instead of reversing
        // their direction at 25 km/h, which is what it did before and felt like hitting a wall.
        const chosen = resolve(junction.exits, nav.requested)
        radius = junction.deadEnd ? 2.2 : chosen ? cornerRadius(chosen.angle) : Infinity
      }
      /*
       * The real grade of the street, at last. This is the number the whole game exists to produce: the
       * platform scales it by the rider's difficulty setting, clamps it to what the machine can do, and the
       * trainer makes the hill the rider can see. A city baked flat asked for 0% from one end of a session
       * to the other.
       */
      const ground = nav.elevation()
      // the surface of the actual street under the wheels, not of the longest piece of the ride edge
      const surface = graph.edges.get(nav.mapEdgeId())?.surface ?? edge.surface
      // frozen for debugging: the ride model is not stepped at all, so the rider is exactly where they were
      // and paused on the platform: frozen too, the gap not integrated (docs/GAME_AUTHORING.md "Paused")
      /*
       * Aboard a cable car or a streetcar, the rider is not riding: the ride model is not stepped, the
       * navigator is not advanced, and the trainer is asked for no resistance at all. The vehicle carries
       * them, at its own speed, and the distance it covers is the vehicle's, not theirs.
       */
      const riding = transit.aboard !== null
      /*
       * HANDS OFF (owner, 2026-10-03: in trainer mode "the user never has to touch the controls at all (they may not
       * have any controls)"). The welcome card holds the ride until a key or a click — which a rider on a trainer with
       * no keyboard can never give, and the trainer soak stood still behind it for six minutes. With slow input (the
       * trainer modes) it goes on its own: after two seconds of pedalling, or twenty seconds up.
       */
      if (welcomeOpen() && !nav.fast) {
        welcomeFor += dt
        welcomePedal = (controls.measured().power ?? 0) > 30 ? welcomePedal + dt : 0
        if (welcomePedal > 2 || welcomeFor > 20) closeWelcome()
      }
      // …and while the rider is picking themselves up after a collision (render/rider.ts `tumble`)
      const pausedNow = controls.paused() ? 'paused' : frozen ? 'frozen' : menuHeld ? 'menu' : ''
      if (pausedNow !== pausedWas) { telemetryEvent(pausedNow ? 'pause' : 'unpause', { why: pausedNow || pausedWas }); pausedWas = pausedNow }
      const hold = frozen || menuHeld || jumpWait() || controls.paused() || riding || !!rider?.tumbling || stillInWay(lastRider, now) || welcomeOpen() || tourPicking
        // (under the loading screen, which now stays up to START_HOLD_MS: nobody rides off unseen)
        || (START_HOLD && loading !== null)
        // (waiting at the gondola's station: the cabin is boarded, the track is not ridden; and in a lift)
        || (!riding && nav.edge.name === GONDOLA_NAME)
        || (!riding && nav.edge.name === LIFT_NAME && liftUsed !== nav.position.edgeId)
      if (hold) holdWhy = START_HOLD && loading !== null ? 'loading' : frozen ? 'frozen' : menuHeld ? 'menu' : landing ? 'landing' : controls.paused() ? 'paused' : riding ? 'riding' : rider?.tumbling ? 'tumbling'
        : welcomeOpen() ? 'welcome' : nav.edge.name === GONDOLA_NAME ? 'gondola' : nav.edge.name === LIFT_NAME ? 'lift' : 'in the way'
      else holdWhy = ''
      // the watts the rider gets: what was measured (or typed), less what an empty energy bar will not pay for
      const measured = controls.measured()
      const given = energy && measured.power !== null ? { ...measured, power: energy.allowed(measured.power) } : measured
      // aboard a streetcar or cable car the legs rest: the bar refills as fast as it can (owner, 2026-10-01)
      if (energy && riding) energy.spend(0, dt)
      else if (energy && !hold) energy.spend(Math.max(0, given.power ?? 0), dt)
      if (energyBar && energy) {
        energyBar.fill.style.width = `${Math.round(energy.level * 100)}%`
        energyBar.el.classList.toggle('low', energy.level < 0.25)
        energyBar.el.classList.toggle('bonk', energy.bonked)
      }
      const state = hold && lastState ? { ...lastState, speed: 0, power: riding ? 0 : lastState.power, grade: riding ? 0 : lastState.grade }
        : ride.step(dt, given, opts.device, surface, ground.grade, radius, junction?.ahead ?? Infinity,
          // held behind the car ahead in the rider's lane (none on a descent: the traffic makes way instead) —
          // judged along the strip the rider is WEAVING to, and slowed to swing out in time when that is far across
          (lastLead = lastRider && !hold ? heldBy(lastRider) : null), edge.foot)
      lastState = state
      // held still behind traffic for a while: say how to get out (owner, 2026-09-29: stuck face to face with a car
      // on a narrow street) — a U-turn works from a standstill
      // (after 8 s: behind a STANDING car the squeeze-past comes at 5 s, so the hint only shows for a real standoff)
      const againstCar = performance.now() / 1000 - solidAt < 0.5
      /*
       * NEVER DEADLOCKED (owner, 2026-10-02: "sometimes i get in situations that seem to deadlock still … The only thing
       * I can do is u-turn"). The per-vehicle valve (traffic `leaderFor`) restarts its clock whenever the vehicle holding
       * the rider changes — a truck face on, a car beside, each in turn — so it never ran out. This clock is the rider's:
       * stalled for STALL_LIMIT seconds asking to go (pedalling, or reversing), the standing vehicles round them let them
       * through, at a creep (below).
       */
      const asking = (controls.measured().power ?? 0) > 10 || (controls.measured().power ?? 0) < 0
      // (stalled = not a metre further along, forward or back. SIDEWAYS does not count: standing, the navigator's
      // sidestep edges the rider across the lane looking for a way round, and when that drift reset this clock the
      // valve never opened — the hands-off soak stood 9.6 s face to face with a car in the box, 2026-10-03)
      const along = lastRider && stallFrom
        ? Math.abs((lastRider.at.x - stallFrom.x) * Math.sin(lastRider.heading) + (lastRider.at.z - stallFrom.z) * Math.cos(lastRider.heading))
        : Infinity
      if (hold || !lastRider || !asking || !stallFrom || along > 1) {
        stalled = 0
        stallFrom = lastRider ? { ...lastRider.at } : null
      } else stalled += dt
      if (stalled > STALL_LIMIT && lastRider) {
        let n = traffic.squeezeAround(lastRider)
        // …and the crowd's cyclists round them (not vehicles, so squeezeAround never let one go)
        if (!off.has('cyclistvalve')) for (const w of crowd.all) {
          if (w.kind === 'cycle' && Math.hypot(w.at.x - lastRider.at.x, w.at.z - lastRider.at.z) < 10) { passedCyclists.set(w.id, traffic.time + CYCLIST_PASSED); n++ }
        }
        if (n > 0) hud.note('squeezing through…')
        stalled = 0
      }
      heldStill = !hold && state.speed < 0.3 && (controls.measured().power ?? 0) > 10 && lastRider && (againstCar || traffic.leaderFor(lastRider, weaveShift ?? 0, true)) ? heldStill + dt : 0
      // (face to face with a car against it, there is no waiting it out: say so at once)
      const hintAt = againstCar ? 3 : 8
      if (heldStill > hintAt && heldStill - dt <= hintAt) hud.note(energy ? 'stuck? ↓ below 0 W backs up · U turns you round' : 'stuck? U turns you round')
      /*
       * CARS ARE SOLID (owner, 2026-10-02: "i still can go right through cars if i approach from the front (or often,
       * side), when not at an intersection"). A moving car the rider meets is a crash (traffic.update); one standing or
       * crawling is not, and nothing else stopped the rider riding into it — head on, drifting sideways, downhill. So a
       * step along a street that would put the rider INSIDE such a car is undone, and they stop against it.
       */
      const before = !opts.freeze && !hold && lastRider && !off.has('solid') ? nav.snapshot() : null
      let crossed: number[] = []
      if (!opts.freeze && !hold) { crossed = nav.advance(state.speed * dt, state.speed); simSeconds += dt }
      if (!opts.freeze && !hold && state.reverse) nav.backUp(state.reverse * dt)
      // stopped (held behind a car, or against one): edge sideways round it, slowly (Navigator.sidestep)
      if (!opts.freeze && !hold && lastRider && state.speed < 0.3) nav.sidestep(dt)
      // inside a vehicle the rider was let through: very slowly (the last resort above)
      if (lastRider && traffic.creeping(lastRider.box)) ride.cap(1.5)
      if (before && lastRider && crossed.length === 0) {
        const riderBox = (): ReturnType<typeof boxOf> => {
          const p = nav.smoothed()
          return boxOf(p.point.x, p.point.z, p.heading, opts.device === 'treadmill' ? SIZE.runner : SIZE.bike)
        }
        const blocked = (): ReturnType<typeof traffic.solidAt> | 'cyclist' | null => {
          const b = riderBox()
          // (the PARKED cars too, owner 2026-10-30: "being able to go through parked cars, but not moving cars, is very odd
          // since it is not usually obvious which is which" — they are the traffic's now, `setParked`)
          return traffic.solidAt(lastRider!, b) ?? (cyclistInside(b, lastRider!.box) ? 'cyclist' : null)
        }
        const wall = blocked()
        // into a car: keep the move ACROSS the street and undo only the one along it — the rider slides round it
        if (wall) {
          const moved = nav.snapshot()
          nav.restore({ ...before, offset: moved.offset, offsetTarget: moved.offsetTarget, shown: moved.shown })
          if (blocked()) nav.restore(before)
        }
        if (wall) {
          ride.halt()
          solidAt = performance.now() / 1000
          lastState = { ...state, speed: 0, reverse: 0 }
          // (for the probes: what stopped the rider, and how often)
          const w = ((window as unknown as Record<string, unknown>).__solid ??= { n: 0 }) as Record<string, unknown>
          w.n = (w.n as number) + 1
          w.last = wall === 'cyclist' ? { kind: 'cyclist' } : { kind: wall.transit ?? wall.kind, speed: +wall.speed.toFixed(1), why: wall.why, rel: +Math.cos(wall.heading - nav.heading()).toFixed(2), inBox: !!wall.inBox }
        }
      }
      controls.request(riding ? 0 : state.grade * 100)

      /*
       * Where the rider is DRAWN: round the corner on an arc (Navigator.smoothed), not snapping 90° at the
       * node. The grade and the junction logic stay on the graph position. The height follows the street's
       * own profile, corrected by how much the ground differs between the arc and the centre line — on Nob
       * Hill's cross slopes the arc is metres off the line, and the line's height would float or sink the bike.
       */
      const sm = nav.smoothed()
      const centre = nav.at()
      /*
       * The park's air, on crossing in or out of it (render/photo.ts `setRegionFog`, docs/PARKS.md). Asked
       * of the rider's own position, which is in a loaded tile by definition, and acted on only when the
       * answer CHANGES — the material walk is a few dozen materials and has no business in every frame.
       */
      const nowInPark = parkMap.contains(centre.x, centre.z, TILE)
      if (nowInPark !== inPark) {
        inPark = nowInPark
        setRegionFog(scene, placeAir())
      }
      let at = sm.point
      let heading = sm.heading
      let groundY = sm.lean === 0 ? ground.y
        : ground.y + city.terrain.heightAt(at.x, at.z) - city.terrain.heightAt(centre.x, centre.z)
      /*
       * …and never UNDER the drawn ground (owner, 2026-10-02, Crossover Drive by Fulton: "here, the rider actually goes
       * underground"). The bake grades a street smooth through a rise, and the ground is only ever levelled UP to the
       * streets, so the road is drawn on the ground there — 0.4 m over the profile, measured. Ground within 1.5 m of
       * the street wins; a tunnel's cut, a bored tunnel and a bridge deck are further off and keep their profile.
       */
      // (but on a model's own paved level the profile IS the paving, and the ground under it is sunk out of its way:
      //  the Trocadéro's parvis, where the park's raw ground below put the rider in it to the knees — owner, 2026-11-18)
      const onLevel = !riding && modelLevel !== null && modelLevel(at.x, at.z) !== null
      if (!onLevel) {
        const g = city.terrain.heightAt(at.x, at.z)
        if (!riding && g > groundY && g - groundY < 1.5) groundY = g
      }
      // …and on a park's trail, on the park's own ground, where the trail and its walkers are drawn (#539): the profile is
      // the streets' levelled ground, up to 1.5 m off it over a hill in Golden Gate Park
      if (!riding && !onLevel && nav.edge.foot && nav.edge.kind !== 'steps' && !nav.edge.raised && parkMap.contains(at.x, at.z, TILE)) {
        const raw = city.terrain.rawHeightAt(at.x, at.z)
        if (Math.abs(raw - groundY) < 3) groundY = raw
      }
      // …unless they are on the transit, in which case they are wherever the vehicle is, on its deck
      const onBoard = transit.at
      if (onBoard) {
        at = { x: onBoard.x, z: onBoard.z }
        heading = onBoard.heading
        groundY = onBoard.y
      }
      /*
       * HOW the rider rides it (owner, 2026-10-16): in a streetcar they are inside it, out of sight; on a cable car they
       * stand in the open grip section, off the bike, where they can be seen (sf/trains.ts `PLAYER_SPOT`).
       */
      {
        const kind = transit.aboard?.kind
        if (kind === 'cable') {
          const id = Number(transit.aboard!.id)
          const len = life.transitBodies.find((b) => b.id === `${id}:0`)?.len ?? 8.4
          const spot = len > 8.8 ? PLAYER_SPOT.california : PLAYER_SPOT.powell
          const p = life.carPoint(id, spot.ahead, spot.side)
          if (p) { at = { x: p.x, z: p.z }; heading = p.heading; groundY = p.y }
        }
        rider?.setStanding(kind === 'cable')
        if (kind === 'streetcar' || kind === 'wheel') { if (!riderHidden) { rider?.hide(); riderHidden = true } }
        else if (riderHidden) { rider?.show(); riderHidden = false }
      }
      /*
       * THE TURN ROUND, SHOWN (owner, 2026-10-16: "when arriving at a dead end, you instantly flip around. this is
       * confusing for new users. you should flip, but slow enough to see what's happening"). The navigator reverses at
       * the node, and the drawn point jumps across to the other side of the street (riders keep right): the bike snapped
       * round in one frame. Now a reversal within a few metres starts a U-turn: the bike swings round a half-circle from
       * where it was to where it now is, over 1.6 s, and the camera, which follows the drawn heading, swings with it.
       */
      if (!onBoard && !uTurn && lastDrawn && Math.abs(wrap(heading - lastDrawn.heading)) > 2.4
          && Math.hypot(at.x - lastDrawn.x, at.z - lastDrawn.z) < 8) {
        // which way round: the side the new point lies on, from the old heading (keep right: a left-hand swing)
        const side = (at.x - lastDrawn.x) * Math.cos(lastDrawn.heading) - (at.z - lastDrawn.z) * Math.sin(lastDrawn.heading)
        uTurn = { x: lastDrawn.x, z: lastDrawn.z, heading: lastDrawn.heading, t: 0, sign: side >= 0 ? 1 : -1 }
      }
      if (uTurn) {
        uTurn.t += dt / 1.6
        const k = Math.min(1, uTurn.t), e = k * k * (3 - 2 * k)
        // round the half-circle whose diameter is old point → new point
        const cx = (uTurn.x + at.x) / 2, cz = (uTurn.z + at.z) / 2
        const rx = uTurn.x - cx, rz = uTurn.z - cz
        const a = -uTurn.sign * Math.PI * e, ca = Math.cos(a), sa = Math.sin(a)
        if (k < 1) {
          at = { x: cx + rx * ca - rz * sa, z: cz + rx * sa + rz * ca }
          heading = wrap(uTurn.heading + uTurn.sign * Math.PI * e)
        } else uTurn = null
      }
      /*
       * …and a JUMP across the street eased out (owner, 2026-10-16, the Embarcadero at 37.803194 −122.401006: "we go from
       * having a path on each side of the street, to one down the middle… your bike suddenly jolts toward the middle"). A
       * street mapped as two one-way carriageways meets the same street mapped as one way, and the line ridden steps
       * metres sideways at the node. Any step the motion does not account for (more than half a metre, less than eight,
       * not a U-turn) is carried as an offset that decays over about a second, so the bike drifts across instead.
       */
      if (!onBoard && !uTurn && lastDrawn) {
        const sp = lastState?.speed ?? 0
        const ex = lastDrawn.x + Math.sin(lastDrawn.heading) * sp * dt, ez = lastDrawn.z + Math.cos(lastDrawn.heading) * sp * dt
        const jx = at.x + ease.x - ex, jz = at.z + ease.z - ez, j = Math.hypot(jx, jz)
        if (j > 0.5 && j < 8) { ease.x -= jx; ease.z -= jz }
      }
      if (onBoard || uTurn) { ease.x = 0; ease.z = 0 }
      const decay = Math.exp(-dt * 2.5)
      ease.x *= decay; ease.z *= decay
      if (Math.hypot(ease.x, ease.z) > 0.01) at = { x: at.x + ease.x, z: at.z + ease.z }
      lastDrawn = { x: at.x, z: at.z, heading }
      ;(window as unknown as Record<string, unknown>).__drawn = lastDrawn
      lastAt = at
      lastY = groundY
      if (!frozen) city.update(at.x, at.z)
      // at a station? (not aboard anything)
      if (travel && !transit.aboard) {
        let here: (typeof stations)[number] | null = null
        // (a ferry terminal is a big building out over the water; the street in front of it is 100 m off its centre)
        for (const st of stations) if (Math.hypot(st.x - at.x, st.z - at.z) < (st.line === 'ferry' ? 140 : 70)) { here = st; break }
        travel.at(here, here ? destinations(here, stations) : [], here ? fareFrom(here) : 0)
      }
      // and the tiles to build them from, round wherever is being looked at, a few times a second
      if (now - lastWant > 250) {
        lastWant = now
        const f = frozen ? (held ? held.to : orbit.look) : at
        void wantTiles(f.x, f.z)
        // (the headstones are built when the city's focus comes near the cemetery — the rider, or a held view)
        cemetery?.update(f, performance.now())
        cemeteries?.update(f, performance.now())
      }

      // Everything alive. The traffic and the crowd are told which streets are near so they populate what
      // the rider can see and retire what they cannot, which is what bounds the cost.
      const near: Edge[] = []
      for (const id of city.edgesNear(at.x, at.z)) {
        const e = graph.edges.get(id)
        if (e) near.push(e)
      }
      if (!off.has('life')) {
        // the rider, placed on their STREET (the traffic's graph, not the navigator's ride graph)
        const mapId = nav.mapEdgeId()
        const street = graph.edges.get(mapId)
        const onIt = street ? onEdge(street, at, heading) : null
        const riderNow: RiderNow | null = street && onIt ? {
          at, heading, speed: lastState?.speed ?? 0, edgeId: mapId, s: onIt.s, dir: onIt.dir, grade: nav.elevation().grade, y: nav.elevation().y, turn: nav.requested,
          box: boxOf(at.x, at.z, heading, opts.device === 'treadmill' ? SIZE.runner : SIZE.bike),
        } : null
        lastRider = riderNow
        if (riderNow && !frozen) {
          const room = nav.room
          // the cars BESIDE the rider (`alongside`): the weave may only choose a strip reachable without going through
          // one — it chose one on the far side of a car standing beside the rider, the fence would not let them across,
          // and the rider sat in the junction for the rest of the ride (measured, 2026-10-01)
          const side = off.has('fence') ? { left: -Infinity, right: Infinity } : traffic.alongside(riderNow)
          const reach = { left: Math.max(room.left, side.left), right: Math.min(room.right, side.right) }
          // aiming for the rider's own line — the right-hand side (Navigator `preferShift`) — round whatever stands
          // (last frame's choice, where it is now: the weave holds it rather than dither between two — `weave`)
          // (resting door-clear of the parked cars on the right, not in their row: Navigator `capHome`)
          const parkLine = off.has('parkline') ? null : traffic.parkedLine(riderNow, nav.nudged)
          nav.capHome(parkLine === null ? null : nav.nudged + parkLine - SIZE.bike.wid / 2 - DOOR_CLEAR)
          weaveShift = traffic.weave(riderNow, reach.left, reach.right, nav.preferShift, weaveAt === null || off.has('weavehold') ? null : weaveAt - nav.nudged, off.has('cyclistvalve') ? [] : cyclistBodies(riderNow))
          // steering by hand (fast input): the rider goes where they steer, and is held judged from there
          if (nav.fast && lastAxis !== 0) weaveShift = 0
          weaveAt = weaveShift === null || Math.abs(weaveShift) < 0.05 ? null : nav.nudged + weaveShift
          nav.weaveTo(weaveAt)
          // and never across into the side of a car beside them, however they steer
          if (off.has('fence')) nav.fence(null, null)
          else nav.fence(Number.isFinite(side.left) ? nav.nudged + side.left : null, Number.isFinite(side.right) ? nav.nudged + side.right : null)
        } else nav.capHome(null)
        // the streetcars and cable cars where Life last drew them (render/life.ts `transitBodies`): obstacles to the
        // traffic and the rider; and none of them stops for a rider who is aboard one
        traffic.setTransit(off.has('tramobstacles') ? [] : life.transitBodies)
        life.riderAboard = transit.aboard !== null
        const hits = traffic.update(dt, riderNow ?? at, near)
        // the delivery game: its clock runs with the ride (not while frozen or paused), and it watches the rider
        if (!hold && deliveries) onDelivery(delivery.update(dt, at))
        // very late with the order on board (past the one-star mark): offer the pass, for a few seconds every minute
        const veryLate = !hold && delivery.phase === 'toDropoff' && delivery.job && (delivery.elapsed ?? 0) > Delivery.expected(delivery.job, 6.5 * play.speedup, pkg.region === 'paris') * 1.7
        // the pass, as a button too: a phone has no E (owner, 2026-10-03)
        hud.action(veryLate ? `${delivery.job?.item?.emoji ?? '🍽'} Eat the ${delivery.job?.item?.name ?? 'order'}` : null, () => onDelivery(delivery.eat()))
        observeTick(at)
        if (veryLate && delivery.job) {
          eatHint -= dt
          if (eatHint <= 0) { hud.banner(`${delivery.job.item?.emoji ?? '🍽'} Running very late…`, `${touchScreen() ? 'tap 🍽 below' : 'press E'} to eat the ${delivery.job.item?.name ?? 'order'} — full energy, no pay`, 5000); eatHint = 60 }
        }
        deliveryCard.navigate(delivery.target, { x: at.x, z: at.z, heading }, delivery.elapsed)
        // the two stops on the maps, no route between them
        const job = delivery.phase === 'toPickup' || delivery.phase === 'toDropoff' ? delivery.job : null
        // only the stop to ride to NOW has colour (owner: "show the beacon to where you have to go next"); the pickup,
        // once made, is gone, and the drop-off waits as a small grey 2 until then
        if (minimap) minimap.jobPins = !job ? [] : delivery.phase === 'toPickup'
          ? [{ at: job.pickup, n: 1, next: true }, { at: job.dropoff, n: 2 }]
          : [{ at: job.dropoff, n: 2, next: true }]
        deliveryCard.colour(delivery.phase === 'toDropoff' ? 'dropoff' : 'pickup')
        beacon.update(dt)
        ;(window as unknown as Record<string, unknown>).__traffic = { traffic, rider: riderNow, state: lastState, hold, speedNow: ride.speed }
        lightClock = trafficLevel === 'none' ? lightClock + dt : traffic.time
        lamps?.update(now, city.heads.values(), (node, edge) => signals.aspect(node, edge, lightClock),
          (node, edge) => signals.walk(node, edge, lightClock))
        /*
         * A COLLISION, in a junction (owner, 2026-09-29): not animated. The bike stops dead, the car stops too
         * (sim/traffic.ts), a message says so, and both carry on. In the game proper it costs points.
         */
        // (not while aboard a streetcar or cable car: a car running into it is the tram's collision, not the rider's —
        // owner, 2026-10-01)
        if (hits.length > 0 && now >= graceUntil && transit.aboard === null) {
          graceUntil = now + 4000
          collisions += 1
          ride.halt()
          // topple away from the car: onto the side it is not on
          const hv = hits[0].vehicle
          hitBy = hv
          hitUntil = now + 4000
          const side = Math.sin(heading) * (hv.at.z - at.z) - Math.cos(heading) * (hv.at.x - at.x) > 0 ? 1 : -1
          rider?.tumble(side)
          lastHit = { what: hv.transit ?? hv.kind, speed: hv.speed, why: hv.why ?? null, junction: hits[0].nodeId >= 0, weave: weaveShift }
          const lines = ['Oops!', 'Whoa there!', 'Bonk!', 'Oof!']
          hud.banner(lines[collisions % lines.length], `bumped a ${hv.transit ?? hv.kind}${hits[0].nodeId >= 0 ? ' in the junction' : ''} · ${collisions} this ride`, 2600)
          sfx.bump()
          onDelivery(delivery.collided())
          // and the standing cars round the crash let the rider through at once: the car that hit them has stopped
          // against the queue it was in, and nothing about the rider getting up should mean waiting out the stall valve
          if (riderNow) traffic.squeezeAround(riderNow, 12)
          ;(window as unknown as Record<string, unknown>).__collisions = collisions
          // what happened, for tuning (read by the shot tools): who was going where, under which light
          const log = ((window as unknown as Record<string, unknown>).__collisionLog ??= []) as unknown[]
          for (const h of hits) {
            const v = h.vehicle
            log.push({
              kind: v.kind, turn: v.inBox?.turn, vFrom: v.inBox?.from, vEdge: v.edgeId, vSpeed: +v.speed.toFixed(1),
              riderEdge: riderNow?.edgeId, riderSpeed: +(riderNow?.speed ?? 0).toFixed(1),
              sameArm: v.inBox?.from === riderNow?.edgeId,
              vLight: v.inBox ? signals.aspect(h.nodeId, v.inBox.from, traffic.time) : null,
              riderLight: riderNow && h.nodeId >= 0 ? signals.aspect(h.nodeId, riderNow.edgeId, traffic.time) : null,
              kindAt: h.nodeId >= 0 ? signals.control(h.nodeId).kind : 'street',
              at: [Math.round(h.at.x), Math.round(h.at.z)], vehicleEdge: v.edgeId, riderAt: [Math.round(at.x), Math.round(at.z)],
            })
          }
        }
        crowd.update(dt, at, near, traffic.footprints())
        traffic.setCyclists(crowd.cycleBodies())
        /*
         * …and a PEDESTRIAN (owner, 2026-09-29: "colliding with an NPC is somewhat rare, since they don't cross the
         * street much, but it can happen"): the same tumble and a word of apology. Only riding at some speed — a
         * walker brushing a standing bike is no crash — and the walker simply walks on.
         */
        if (riderNow && !hold && ride.speed > 2 && now >= graceUntil && transit.aboard === null) {
          for (const w of crowd.all) {
            // not the crowd's cyclists: they share the road the rider's way, and catching one up from behind was two
            // crashes in 100 s (measured) — a nuisance, not a hazard
            // (a walker with a dog reaches further: the dog walks a lead's length off: sim/crowd.ts DOG_GAP)
            const reach = w.dog ? 4 : 2.5
            if (w.kind === 'cycle' || Math.abs(w.at.x - at.x) > reach || Math.abs(w.at.z - at.z) > reach) continue
            // (a walker on another level — the street over a tunnel — is not in the way)
            if (Math.abs((w.y ?? nearLevel(city.terrain.heightAt(w.at.x, w.at.z), w.level)) - nav.elevation().y) > 3.5) continue
            /*
             * …or the DOG they walk, or its LEAD strung between them (owner, 2026-11-20: "yes implement dog bump"): the
             * dog where it is drawn (render/dog-walks.ts, wandering about its place), else its place in the crowd, and
             * the lead as the straight line from hand to dog — a bike runs into the line however it hangs.
             */
            let hit: { x: number; z: number } | null = overlap(riderNow.box, boxOf(w.at.x, w.at.z, w.heading, SIZE.runner)) ? w.at : null
            let what = w.kind === 'run' ? 'runner' : 'pedestrian'
            if (!hit && w.dog && w.dogAt) {
              const d = dogs?.where(w.id) ?? { ...w.dogAt, heading: w.heading, hand: [w.at.x, w.at.z] as [number, number] }
              if (overlap(riderNow.box, boxOf(d.x, d.z, d.heading, SIZE.dog))) { hit = d; what = 'dog' }
              else if (segmentHits(riderNow.box, d.hand[0], d.hand[1], d.x, d.z)) {
                hit = { x: (d.hand[0] + d.x) / 2, z: (d.hand[1] + d.z) / 2 }; what = 'dog\'s lead'
              }
            }
            if (!hit) continue
            graceUntil = now + 4000
            collisions += 1
            ride.halt()
            rider?.tumble(Math.sin(heading) * (hit.z - at.z) - Math.cos(heading) * (hit.x - at.x) > 0 ? 1 : -1)
            lastHit = { what, speed: w.speed, why: null, junction: false, weave: weaveShift }
            // (in French in Paris: PARIS_BUGS #265)
            const lines = what.startsWith('dog')
              ? (pkg.region === 'paris' ? ['Mon chien !', 'Attention au chien !', 'Oh là là !'] : ['My dog!', 'Watch the dog!', 'Hey, easy!'])
              : pkg.region === 'paris' ? ['Pardon !', 'Attention !', 'Excusez-moi !'] : ['Sorry!', 'Watch it!', 'Excuse me!']
            hud.banner(lines[collisions % lines.length], `clipped a ${what} · ${collisions} this ride`, 2600)
            sfx.bump()
            onDelivery(delivery.collided())
            ;(window as unknown as Record<string, unknown>).__collisions = collisions
            ;(((window as unknown as Record<string, unknown>).__collisionLog ??= []) as unknown[]).push({ kind: what, riderSpeed: +riderNow.speed.toFixed(1), riderEdge: riderNow.edgeId, walkerEdge: w.edgeId })
            break
          }
        }
        // nothing inside a tunnel is drawn while the camera is outside it: it would show through the hill
        // (and the players on the sports courts near the rider: sim/players.ts)
        const walkers = [...crowd.all.filter((w) => !tunnels.hides(w.edgeId)), ...courtPlayers.update(dt, at, city.courtsNear(at.x, at.z, 160))]
        strangers?.update(dt, walkers, at, city.terrain)
        dogs?.update(dt, walkers, at, city.terrain, strangers?.drawn)
        zoo?.update(dt, at)
        birds?.update(dt, at)
        critters?.update(dt, at)
        const focus = frozen ? (held ? held.to : orbit.look) : at
        // the car parks' parked cars, refreshed once a second round the rider (city/parking.ts)
        parkClock -= dt
        if (parkClock <= 0) { parkClock = 1; const st = city.parkedNear(focus.x, focus.z, 260); life.park(st, city.terrain)
          traffic.setParked(st.filter((p) => Math.hypot(p.x - focus.x, p.z - focus.z) < PARKED_NEAR)) }
        life.balls = courtPlayers.balls
        life.update(dt, traffic.all.filter((v) => !tunnels.hides(v.edgeId)), walkers, at, strangers?.drawn, city.terrain, focus)
        cableRiders?.update(dt, life.transitBodies, focus)
        cafeDiners?.update(dt, focus)
        entertainers?.update(dt, focus)
        buskers?.update(dt, focus)
        marketPeople?.update(dt, focus)
        river?.update(dt, focus)
        for (const b of bay) b.update(dt, focus)
      }
      sky?.update(dt, at)
      aircraft?.update(dt, at)
      eiffelNight?.update(dt)
      beachCrowd?.update(dt)
      // the raised decks (docs/SKYPARKS.md), drained before both layers update: a deck arrives when its
      // landmark's tile streams in, so a one-time hookup at startup would miss every one of them. Trees and
      // shrubs read the same `landmarks.decks` entries.
      if (landmarks && decksPlanted < landmarks.decks.length) {
        for (; decksPlanted < landmarks.decks.length; decksPlanted++) {
          const d = landmarks.decks[decksPlanted]
          // (a bed — a deck whose trees stand close to its edge — is planted edge to edge: render/plants.ts `bedPlanting`)
          if (d.shrubs !== false && plantsOn) plants.addDeck(d.ring, d.y, d.keepOff !== undefined)
          if (d.trees !== false && !off.has('trees')) trees.addDeck(d.ring, d.y, d.keepOff, d.spacing, d.form)
        }
      }
      // the single plants landmarks place (Lombard Street's hydrangeas), the same way: as their tiles stream in
      // (not with the plants off: a named `tree:` species imports the whole tree library as hidden templates — ~55 MB
      // of leaf and bark textures on the phone tier, docs/IOS_MEMORY.md)
      if (landmarks && plantsPlaced < landmarks.plants.length) {
        if (plantsOn) plants.addPlants(landmarks.plants.slice(plantsPlaced))
        plantsPlaced = landmarks.plants.length
      }
      trees.update(camera.position)
      updateLeafMap(camera.position, trees)
      plants.update(camera.position)

      // Chase camera. Both the position and the look-at come from the SAME smoothed heading, so the rider
      // stays put in the frame and the camera swings round behind them through a turn. Deriving the two from
      // different headings — behind on the old one, looking along the new one — swung the rider across the
      // screen and read as the camera zooming in and out at every corner.
      let d = heading - camHeading
      while (d > Math.PI) d -= 2 * Math.PI
      while (d < -Math.PI) d += 2 * Math.PI
      camHeading += d * Math.min(1, dt * 4.5)
      const fx = Math.sin(camHeading)
      const fz = Math.cos(camHeading)
      const high = opts.view === 'high'
      // How far back the camera would like to be, and how far it may actually go before it is inside the
      // building behind the rider. Eased rather than snapped, or every doorway the camera passes makes it
      // jump; eased faster on the way IN than on the way out, because being inside a wall for a moment is
      // worse than a slightly slow recovery.
      if (frozen && held) {
        camera.position.copyFrom(held.from)
        camera.setTarget(held.to)
        city.update(held.to.x, held.to.z)
      } else if (frozen) {
        orbit.tick(dt)
        const l = orbit.look
        l.y = city.terrain.heightAt(l.x, l.z) + 1.5 + orbit.lift
        const e = orbit.eye()
        // never below the ground: under it, everything is the wrong way round and nothing is diagnosable
        e.y = Math.max(e.y, city.terrain.heightAt(e.x, e.z) + 0.6)
        camera.position.set(e.x, e.y, e.z)
        camera.setTarget(new Vector3(l.x, l.y, l.z))
        // the city streams around the focus, so walking the view away does not walk off the built area
        city.update(l.x, l.z)
      }
      /*
       * Aboard, the camera has to clear the vehicle it is riding on. A PCC is fourteen metres long and the
       * chase camera's usual 7.5 m puts the eye inside the saloon, looking at the roof; standing it back
       * behind the car and a little higher makes the ride what it is meant to be — the view from the
       * running board.
       */
      // …except a cable car, which is open: the camera stands off its right side, close and low, where the rider stands
      // in the grip section and the people on the running boards are seen (owner, 2026-10-16)
      const onCable = transit.aboard?.kind === 'cable'
      camSide += ((onCable && !high ? 4.2 : 0) - camSide) * Math.min(1, dt * 3)
      // (and tucked under the trees, a little: the street trees are on the pavement, so the way out of them is toward the
      // middle of the road — but no more than a stride, or a camera that close has the rider at the edge of the frame)
      const centring = -0.85 * nav.sideOffset
      camCentre += ((riding || high ? 0 : !nav.fast ? centring : tucked ? Math.max(-1.2, Math.min(1.2, centring)) : 0) - camCentre)
        * Math.min(1, dt * 1.5)
      // (the room behind for the usual 7.5 m: the tucked camera's is the same wall, nearer)
      const groundCam = !high && !riding && !onCable && !frozen
      const usualRoom = high || riding ? 0 : city.clearBehind(at.x, at.z, -fx, -fz, onCable ? 6.5 : 7.5)
      let through = 0
      if (groundCam) {
        // the usual eye, 3.5 m up behind the rider (where it would stand untucked, so not toward the middle of the road
        // unless the trainer has it there anyway), to the rider's chest
        const off = !nav.fast ? -0.85 * nav.sideOffset : 0
        through = trees.canopyAlong(at.x - fx * usualRoom + fz * off, groundY + 3.5, at.z - fz * usualRoom - fx * off,
          at.x, groundY + 1.3, at.z)
        canopyScore += (Math.min(1, through * 4) - canopyScore) * Math.min(1, dt / 2.5)
        // (and never out on a frame that is itself in the leaves: the score can dip under the line just as the next tree arrives)
        tucked = tucked ? canopyScore > 0.05 || through > 0 : canopyScore > 0.35
      } else { canopyScore = 0; tucked = false }
      // (at a steady rate under a smoothstep, so it starts and ends gently both ways: in over 1.7 s, out over 3)
      camTuck = Math.max(0, Math.min(1, camTuck + (tucked ? 0.6 : -0.33) * dt))
      const tuck = camTuck * camTuck * (3 - 2 * camTuck)
      ;(window as unknown as Record<string, unknown>).__camTuck = { through: +through.toFixed(2), score: +canopyScore.toFixed(2), tucked, tuck: +tuck.toFixed(2) }
      const want = high ? 46 : onCable ? 6.5 : riding ? 22 : 7.5 + (4.6 - 7.5) * tuck
      const room = high || riding ? want : Math.min(usualRoom, want)
      camBack += (room - camBack) * Math.min(1, dt * (room < camBack ? 12 : 3))
      /*
       * The camera rides the hill with the rider, looking at where the ROAD actually goes — from the road's
       * own profile (`nav.elevationAhead`), not from the terrain grid.
       *
       * BUGS.md #207: on a bridge the terrain under the rider is the SEA BED. Measured mid-span on the
       * Golden Gate with `tools/cam-probe.ts`, the eye was at -29 m and the aim at -85 m, a steady pitch of
       * -73° for the whole crossing — the camera staring down through the deck into the bridge's own
       * structure, which is exactly what the owner reported. The deck's height is in the ride edge's
       * profile, where the rider's own height and the trainer's grade already come from.
       *
       * Aboard a streetcar there is no ride edge under the rider, so the terrain is still the best answer
       * there; and the aim is eased, because crossing a junction changes which edge the profile comes from
       * and the step at the node would otherwise flick the view.
       */
      // …and the terrain where there is no profile to read: aboard a streetcar there is no ride edge under
      // the rider at all, and an edge whose heights did not survive the chain would otherwise read as y=0,
      // which in San Francisco's datum is 82 m in the air
      const onProfile = !riding && nav.edge.heights !== undefined
      aimY += ((onProfile ? nav.elevationAhead(12) : city.terrain.heightAt(at.x + fx * 12, at.z + fz * 12)) - aimY)
        * Math.min(1, dt * 6)
      const aheadY = aimY
      // under a passage's vault, and behind the rider along it, the camera drops below the arch
      // (and in a street tunnel, under its vault: the Broadway Tunnel's bores are 4.6 m high, and a camera 3.5 m up
      // cut the vault with its near plane — render/tunnels.ts `headroom`)
      const vault = high ? null : city.passageAt(at.x - fx * camBack, at.z - fz * camBack) ?? city.passageAt(at.x, at.z)
        ?? tunnels.headroom(at.x - fx * camBack, at.z - fz * camBack, camBack) ?? tunnels.headroom(at.x, at.z, 0)
      // (a roof over the path — a canopy, a skyway — is a vault too: at 3.5 m the eye sat in it, #212/#283)
      const roof = high || riding ? null : city.roofOver(at.x - fx * camBack, at.z - fz * camBack) ?? city.roofOver(at.x, at.z)
      const vaultH = vault === null ? roof : roof === null ? vault : Math.min(vault, roof)
      const lift = high ? 34 : onCable ? 2.6 : riding ? 6.5
        : Math.min(3.5 + (2.1 - 3.5) * tuck, vaultH === null ? 3.5 : Math.max(1.9, Math.min(3.5, vaultH - 1.0)))
      camHeight += (lift + groundY - camHeight) * Math.min(1, dt * (vaultH === null ? 4 : 8))
      // (only on the ground, the rider's own speed: not aboard, not from above)
      const felt = high || riding || speedLines === null ? 0 : (lastState?.speed ?? 0)
      camera.fov += ((fpvOn ? FPV.fov - fovFor(0) : 0) + fovFor(felt) - camera.fov) * Math.min(1, dt * 2)
      speedLines?.update(dt, felt)
      // The bike points where it is GOING and leans and steers by how fast that turns (bikePose, below)
      const pose = bikePose(dt, at, heading, onBoard ? 0 : state.speed)
      const wheelCam = transit.aboard?.kind === 'wheel' ? skystar?.cameraAboard() : null
      // first person: at the rider's eyes, once the body is there to look out of
      let dh = pose.heading - fpvHeading
      while (dh > Math.PI) dh -= 2 * Math.PI
      while (dh < -Math.PI) dh += 2 * Math.PI
      fpvHeading += dh * Math.min(1, dt * FPV.turn)
      const eye = firstPerson && !frozen && !high && !riding && !riderHidden
        ? rider?.eyeAt(at, pose.heading, pose.lean, groundY) ?? null : null
      if (!!eye !== fpvOn) {
        fpvOn = !!eye
        rider?.setFirstPerson(fpvOn)
        camera.minZ = fpvOn ? FPV.minZ : 0.9
        if (fpvOn) { fpvHeading = pose.heading; camera.fov = FPV.fov }
      }
      if (eye) {
        camera.position.copyFrom(eye)
        // the road's own grade ahead (the chase camera's aim), and a little below it
        const grade = Math.atan2(aheadY + 1.3 - eye.y, 12)
        camera.rotation.set(-(grade - FPV.pitch), fpvHeading, -FPV.roll * Math.max(-0.35, Math.min(0.35, pose.lean)))
      } else if (!frozen && wheelCam) {
        // up on the wheel: the camera rides beside the gondola, looking out over the Wharf to the bay
        camera.position.copyFrom(wheelCam.eye)
        camera.setTarget(wheelCam.look)
      } else if (!frozen) {
        // (the right of the way the rider faces is (fz, −fx))
        camera.position.set(at.x - fx * camBack + fz * (camSide + camCentre), camHeight, at.z - fz * camBack - fx * (camSide + camCentre))
        // (tucked in, looking a little nearer and lower, so the rider sits in the frame rather than under it)
        const ahead = high ? 26 : 9 - 2 * tuck
        camera.setTarget(new Vector3(at.x + fx * ahead, (high ? 6 : 1.9 - 0.4 * tuck) + aheadY, at.z + fz * ahead))
      }

      // glass and water are view-dependent, so they need the eye every frame; the chase camera is driven by
      // hand, so Babylon has no automatic for it
      landmarks?.update(camera.position)
      statues?.update(camera.position)
      vases?.update(camera.position)
      fountains?.update()
      vr?.follow(camera)
      tunnels.update(camera.position)
      updateEye(scene, camera.position)
      updateShopFronts(camera.position)
      updateCartoonEye(scene, camera.position)
      updateWater(scene, now / 1000, camera.position)
      rain?.update(dt, camera.position)

      rider?.update(dt, at, pose.heading, state.speed, state.crank, pose.lean, state.working, groundY, pose.steer)
      ;(window as unknown as Record<string, unknown>).__pose = { ...pose, navLean: sm.lean, speed: state.speed }
      life.riderShadow(at, pose.heading, groundY)

      opts.platform?.frame()
      // (the corner map is a setting, off by default: not drawn while hidden — it was ~1.5 ms a frame, docs/PERFORMANCE.md)
      if (minimap.isLarge || minimapOn) minimap.draw(at, heading, junction && !junction.passThrough ? rides.nodes.get(junction.nodeId)?.at ?? null : null)

      // a running count of what is actually on screen, which is the only way to tell an empty street from a
      // broken instance buffer: for developers (`?dev=1`); a rider sees only the credit
      frames++
      rideSeconds += dt
      if (label && devTools && frames % 30 === 0) {
        const s = life.stats
        label.textContent = `© OpenStreetMap · ${s.vehicles} vehicles, ${s.people} people, ${trees.count} trees`
          + `, ${signs?.count ?? 0} signs, ${signs?.plaques ?? 0} plaques, ${signs?.named ?? 0} named`
          + `  ·  ${(ground.grade * 100).toFixed(1)}%`
      }
      card?.update(at, heading)
      hud.update(riding ? null : junction, nav.requested, nav.isCommitted, {
        speed: state.speed, power: state.power, distance: nav.travelled,
        street: edge.name, device: opts.device,
      })
    } else if (minimap.isLarge) {
      // [#304 HOOK, 2026-10-17] paused on Dandyhorse the map is shown (src/platform.ts `mapOnPause`): drawn here, since
      // nothing above runs while paused
      minimap.draw(lastAt, camHeading, null)
    }
    landmarks?.drain(START_HOLD && loading ? START_PLACE_MS : LANDMARK_PLACE_MS)
    scene.render()
    // the first frame builds every tile in view at once: its cost is the stutter a new area would bring
    if (marks.firstFrame === undefined) { mark('firstFrame'); firstFrameAt = performance.now() }
    // the loading screen stays until start-up's work is done (START_HOLD), or until the streets round the rider are built
    // (`?starthold=0`); START_HOLD_MS or four seconds at most
    if (loading && START_HOLD) startSteady = city.idle && !landmarks?.queued && peopleDone && inflight === 0 && waiting.length === 0 ? startSteady + 1 : 0
    if (loading && marks.firstFrame !== undefined && ((START_HOLD ? startSteady >= START_STEADY_FRAMES : city.idle)
        || performance.now() - firstFrameAt > (START_HOLD ? START_HOLD_MS : 4000))) {
      mark('streets')
      if (START_HOLD) setBuildBudget(buildMs)
      // (what the loading screen waited for, and when it went: tools/perf/probes/after-load.js)
      const held = { ms: Math.round(performance.now() - firstFrameAt), done: startSteady >= START_STEADY_FRAMES,
        idle: city.idle, landmarks: landmarks?.queued ?? 0, people: peopleDone, tiles: inflight + waiting.length }
      ;(window as unknown as Record<string, unknown>).__startHold = held
      plog('start hold', JSON.stringify(held))
      loading?.hide()
      loading = null
      // the load did not crash (ui/crashguard.ts); and if the last one did, say what was turned down
      ridingNow()
      const recovered = recoveryNote()
      // (once the welcome card is gone: under it, nobody reads it)
      const tell = (): void => { if (welcomeOpen()) setTimeout(tell, 500); else hud.banner('Settings changed', recovered!, 9000) }
      if (recovered) setTimeout(tell, 800)
      // and the welcome screen over the city, gone at the first key (BUGS.md #165)
      // (in tour mode the picker was the welcome: main.ts)
      if (!opts.freeze && !opts.tour) welcomeScreen(src.index?.name ?? opts.city, !nav.fast, !!opts.platform, pkg.region)
      else if (opts.tour) {
        tourFrom = { m: nav.travelled, s: simSeconds }
        hud.banner(guide ? guide.tour.name : 'Free ride', guide ? `${guide.count} stops` : 'ride wherever you like · Esc → Tour to choose one', 6000)
      }
    }
  }
  /*
   * One frame's exception must not end the session. Thrown out of the render loop, it is thrown again on every frame
   * after, and the game stands frozen with nothing on screen to say why (owner, 2026-10-14: a phone frozen a few
   * seconds after boarding a cable car, a traffic bug). It is reported, once per message, and the next frame tries
   * again: a passing fault costs a frame, not the ride.
   */
  const failed = new Set<string>()
  engine.runRenderLoop(() => {
    fitCanvas()
    try {
      frame()
    } catch (e) {
      const msg = e instanceof Error ? e.message : String(e)
      if (!failed.has(msg)) { failed.add(msg); console.error('frame failed:', e) }
      // (still drawn, so the picture is not stuck too)
      try { scene.render() } catch { /* the scene itself is broken: nothing more to do this frame */ }
    }
  })

  // a handle for the Playwright probe in tools/; harmless in production and worth its weight when
  // something is drawing geometry nobody can account for
  ;(window as unknown as { gameReady?: boolean; __scene?: unknown }).__scene = scene
  ;(window as unknown as { __crowd?: unknown; __pkg?: unknown }).__crowd = crowd
  ;(window as unknown as { __pkg?: unknown }).__pkg = pkg
  ;(window as unknown as { __signs?: unknown }).__signs = signs
  // where the rider is drawn and what is under them, for tools/probe-eval.ts
  // `?pick=1`: which building is drawn at a screen point (x, y in CSS pixels) — for tracking down a stray face
  ;(window as unknown as { __pickBuilding?: unknown }).__pickBuilding = (x: number, y: number) => {
    const hit = scene.pick(x, y, (m) => m.isEnabled() && m.isVisible && (m.name.startsWith('b:') || m.name.startsWith('fringe')))
    if (!hit?.hit || !hit.pickedMesh) return null
    const spans = (hit.pickedMesh.metadata?.buildingSpans ?? []) as [number, number][]
    let id = null
    for (const [start, bid] of spans) if (start <= hit.faceId) id = bid
    return { mesh: hit.pickedMesh.name, face: hit.faceId, building: id, at: hit.pickedPoint?.asArray().map((v) => Math.round(v * 10) / 10) }
  }
  ;(window as unknown as { __heightAt?: unknown }).__heightAt = (x: number, z: number) => city.terrain.heightAt(x, z)
  ;(window as unknown as { __waterLevelAt?: unknown }).__waterLevelAt = (x: number, z: number) => city.waterLevelAt(x, z)
  // (debug: the street grade and the raw ground under a point, for the wall and island probes)
  // (debug: the city object itself, for tile and edge inspection from the console)
  ;(window as unknown as { __city?: unknown }).__city = city
  ;(window as unknown as { __groundProbe?: unknown }).__groundProbe = (x: number, z: number) => ({ grade: city.gradeAt(x, z), raw: city.terrain.rawHeightAt(x, z), drape: city.terrain.heightAt(x, z) })
  // the elevation data alone, without the streets' levelling (what a patch lowering a street would have under it)
  ;(window as unknown as { __rawHeightAt?: unknown }).__rawHeightAt = (x: number, z: number) => city.terrain.rawHeightAt(x, z)
  /* how much fine ground is resident, against how many tiles are held: the per-tile terrain's heap report */
  // one point's ground every way it is known: the fine block's step, the elevation, the coarse grid alone (what the
  // depth occluder and the distant ground are built from), and what is drawn (streets levelled) — BUGS.md #240
  let coarseOnly: Terrain | null = null
  ;(window as unknown as Record<string, unknown>).__terrainAt = (x: number, z: number) => {
    coarseOnly ??= new Terrain(city.terrain.coarse)
    return { step: city.terrain.stepIn(tileKey(Math.floor(x / TILE), Math.floor(z / TILE))), raw: city.terrain.rawHeightAt(x, z),
      coarse: coarseOnly.rawHeightAt(x, z), drawn: city.terrain.heightAt(x, z) }
  }
  // the rider's sideways offset, metres right of the line (probes: how often the weave changes its mind)
  ;(window as unknown as Record<string, unknown>).__navOffset = () => nav.nudged
  // the streetcars' and cable cars' boxes this frame (probes: what runs into them)
  ;(window as unknown as Record<string, unknown>).__transitBodies = () => life.transitBodies
  ;(window as unknown as Record<string, unknown>).__terrainStats = () => ({
    blocks: city.terrain.blockCount, tilesHeld: tileLevel.size, coarse: !!city.terrain.coarse,
  })
  // the ride's own clock: seconds the ride model was actually stepped, metres covered, and the speed now
  // (tools/route-movie.ts — the time-lapse keys its frames and its captions off these seconds)
  ;(window as unknown as Record<string, unknown>).__clock = () => ({
    seconds: simSeconds, travelled: nav.travelled, speed: lastState?.speed ?? 0,
  })
  ;(window as unknown as { __ride?: unknown }).__ride = () => ({
    hold: holdWhy, speed: lastState?.speed ?? 0, lead: lastLead, stalled,
    x: lastAt.x, z: lastAt.z, y: lastY, terrain: city.terrain.heightAt(lastAt.x, lastAt.z), edge: nav.mapEdgeId(),
    elevation: nav.elevation().y, limit: ride.limit, surface: nav.edge.surface, foot: nav.edge.foot, grade: lastState?.grade ?? 0,
    junction: nav.next()?.ahead ?? null, speedup: ride.speedup, sim: simSeconds, travelled: nav.travelled,
    collisions, lastHit,
  })
  /*
   * Views (tools/views.ts, views/<city>.json): `__view(from, to)` holds the camera at [lat, lon, metres above
   * the ground there] looking at the same; `__viewHere()` is the current camera as a view entry (V copies it);
   * `__placed()` lists the modelled landmarks with their size, for seeding default views.
   */
  const toLL = (p: { x: number; y: number; z: number }): [number, number, number] => {
    const ll = proj.toLatLon(p)
    const r = (v: number, k: number): number => Math.round(v * k) / k
    return [r(ll.lat, 1e6), r(ll.lon, 1e6), r(p.y - city.terrain.heightAt(p.x, p.z), 10)]
  }
  const fromLL = (v: [number, number, number]): Vector3 => {
    const p = proj.toLocal({ lat: v[0], lon: v[1] })
    return new Vector3(p.x, city.terrain.heightAt(p.x, p.z) + v[2], p.z)
  }
  const w = window as unknown as Record<string, unknown>
  /*
   * STREAM WHERE THE CAMERA IS LOOKING, not only where the rider stands (BUGS.md #220).
   *
   * Holding the camera used to do nothing else, and tile streaming follows the RIDER — so a view a kilometre
   * from the rider photographed the terrain, the landmarks and the skyline, all of which are always drawn,
   * and almost none of the per-tile city: no roads, no kerbs, no furniture, no bridge structures. Worse,
   * `tools/views.ts` waits for `__cityIdle()` first, which was true immediately because nothing near the
   * camera had been requested — the wait CONFIRMED the empty frame instead of catching it. The Golden Gate
   * renders came out cleaner than the owner's own ride for exactly this reason.
   *
   * The rider is deliberately left where they are: streaming round the LOOK POINT is what the picture needs,
   * and moving the rider would drop the route and the tour (see `__jump`).
   */
  const streamAt = (p: Vector3): void => {
    city.update(p.x, p.z)
    trees.update(new Vector3(p.x, 0, p.z))
  }
  w.__view = (from: [number, number, number], to: [number, number, number]) => {
    held = { from: fromLL(from), to: fromLL(to) }
    if (!frozen) { frozen = true; orbit.active = true; debug.frozen(true) }
    streamAt(held.to)
  }
  // the same in local metres, heights above the ground (probes of things the city placed: tools/)
  w.__viewLocal = (from: [number, number, number], to: [number, number, number]) => {
    const v = (q: [number, number, number]): Vector3 => new Vector3(q[0], city.terrain.heightAt(q[0], q[2]) + q[1], q[2])
    held = { from: v(from), to: v(to) }
    if (!frozen) { frozen = true; orbit.active = true; debug.frozen(true) }
    streamAt(held.to)
  }
  // what is drawn at a pixel (tools: finding the mesh behind a visual bug): name, and where it was hit
  /**
   * Go somewhere in this city without reloading (BUGS.md #61): the rider is put on the rideable street nearest
   * the point, the route and the tour are dropped, and the city streams round the new place. Returns false when
   * there is no rideable street near enough, so the caller can fall back to a reload.
   */
  // the owner's 4-pane viewer (tools/viewer.html) frames the game and jumps it with {cdJump:[lat,lon]}
  addEventListener('message', (ev: MessageEvent) => {
    const d = ev.data as { cdJump?: [number, number, number?]; cdLook?: number } | null
    if (ev.source !== window.parent || !d) return
    const j: [number, number, number?] | null = Array.isArray(d.cdJump) ? d.cdJump : typeof d.cdLook === 'number' ? [NaN, NaN, d.cdLook] : null
    if (!j) return
    // (cdLook: turn the frozen view at the same spot, no jump)
    const ok = Number.isNaN(j[0]) ? true : (w.__jump as (a: number, b: number, h?: number) => boolean)(j[0], j[1], j[2])
    // frozen, view only: the camera behind the landing, facing the photo's bearing (VIEW_BACK/UP/AHEAD metres)
    if (ok) {
      const VIEW_BACK = 6, VIEW_UP = 2.5, VIEW_AHEAD = 25
      const at = nav.at(), h = j[2] != null ? j[2] * Math.PI / 180 : nav.heading()
      const fx = Math.sin(h), fz = Math.cos(h)
      ;(w.__viewLocal as (a: number[], b: number[]) => void)(
        [at.x - fx * VIEW_BACK, VIEW_UP, at.z - fz * VIEW_BACK], [at.x + fx * VIEW_AHEAD, 1.5, at.z + fz * VIEW_AHEAD])
    }
    window.parent.postMessage({ cdJumped: ok }, '*')
  })
  w.__jump = (lat: number, lon: number, bearing?: number): boolean => {
    const where = nearestStart({ lat, lon })
    if (!where) return false
    // (sent before the move: the event's position is where the jump was from)
    telemetryEvent('jump', { to: { lat, lon }, aboard: transit.aboard?.kind })
    // off whatever was carrying the rider first: a jump made aboard the gondola or a streetcar left the rider on the
    // vehicle, which then held them where it was for good — the "freeze" on a shift-click on the map (2026-10-02)
    if (transit.aboard) transit.abandon(() => null)
    // and any delivery under way is forfeit, else a jump to the door would complete it
    const forfeit = delivery.forfeit()
    onDelivery(forfeit)
    gondolaFrom = null
    liftUsed = -1
    liftTime = 0
    nav.placeAt(where)
    // a compass bearing (degrees) to face: the viewer's street photo; the nearer of the edge's two directions
    if (bearing != null && Math.cos(nav.heading() - bearing * Math.PI / 180) < 0) nav.turnAround()
    destination = null
    tour = null
    clearRoute()
    // out of a look-around or an observation: frozen, the tiles stream round the old view and the rider stays put, so
    // the jump seemed to take forever and needed an F to get going (owner, 2026-10-29)
    held = null
    if (frozen) comeDown()
    const at = nav.at()
    city.update(at.x, at.z)
    trees.update(new Vector3(at.x, 0, at.z))
    void wantTiles(at.x, at.z)
    landing = { x: at.x, z: at.z, since: performance.now(), said: 0, shown: false }
    hud.banner(forfeit.length ? 'Jumped — delivery forfeit' : 'Jumped', `${lat.toFixed(5)}, ${lon.toFixed(5)} · ${placeName(at)}`)
    return true
  }
  /*
   * GEOCODES (ui/geocode.ts): the camera's pose as eight characters, and back. Going to one puts the rider on the nearest
   * street (as `__jump` does) and holds the camera exactly where the code says, frozen; space rides on from there.
   * A code from the other region, or one outside a mini city's streets, reloads into that region's full city with
   * `?geo=`, which is applied once the game is up.
   */
  function geoHere(): string | null {
    const f = camera.position
    const d = camera.getTarget().subtract(f)
    const ll = proj.toLatLon(f)
    return encodeGeo({ lat: ll.lat, lon: ll.lon, alt: f.y - city.terrain.heightAt(f.x, f.z),
      heading: Math.atan2(d.x, d.z) })
  }
  function geoGo(text: string): string | null {
    const o = proj.toLatLon({ x: 0, z: 0 })
    const here = regionAt(o.lat, o.lon)
    const g = decodeGeo(text, here?.id)
    if (!g) return `not a geocode: ${text.slice(0, 40)}`
    if ('error' in g) return g.error
    const reload = (): null => {
      const q = new URLSearchParams(location.search)
      q.set('city', GEO_HOME[g.region] ?? opts.city)
      q.set('geo', g.code)
      q.delete('at'); q.delete('start')
      location.search = `?${q}`
      return null
    }
    if (g.region !== here?.id) return reload()
    const p = proj.toLocal({ lat: g.lat, lon: g.lon })
    // the rider to the nearest street first (it drops any held view); none near: this mini city has not got the spot
    if (!(w.__jump as (a: number, b: number) => boolean)(g.lat, g.lon) && opts.city !== GEO_HOME[g.region]) return reload()
    // no pitch in the code: look at the ground ahead, GEO_AHEAD metres or GEO_AHEAD_K heights out, whichever is further
    const ground = city.terrain.heightAt(p.x, p.z)
    const from = new Vector3(p.x, ground + g.alt, p.z)
    const ahead = Math.max(GEO_AHEAD, g.alt * GEO_AHEAD_K)
    held = { from, to: new Vector3(p.x + Math.sin(g.heading) * ahead, ground + 1.5, p.z + Math.cos(g.heading) * ahead) }
    if (!frozen) { frozen = true; orbit.active = true; debug.frozen(true) }
    streamAt(held.to)
    hud.banner(g.code, `${g.lat.toFixed(5)}, ${g.lon.toFixed(5)} · ${placeName(p)}`)
    return null
  }
  /*
   * = shows the geocode continuously, top centre (remembered across reloads, for recordings). Big, monospace,
   * white on black, so it survives video compression; refreshed GEO_HUD_MS, not per frame.
   */
  const geoHud = document.createElement('div')
  geoHud.style.cssText = 'position:fixed;left:50%;top:8px;transform:translateX(-50%);z-index:6;padding:3px 10px;border-radius:5px;'
    + 'background:#000c;color:#fff;font:700 18px ui-monospace,Menlo,monospace;letter-spacing:1px;pointer-events:none'
  document.body.appendChild(geoHud)
  let geoShown = false
  try { geoShown = localStorage.getItem('geoHud') === '1' } catch { /* storage off */ }
  const geoTick = (): void => { geoHud.hidden = !geoShown; if (geoShown) geoHud.textContent = `${geoHere() ?? '(outside the regions)'}  ${opts.city}` }
  geoTick()
  setInterval(geoTick, GEO_HUD_MS)
  addEventListener('keydown', (e) => {
    if (e.code !== 'Equal' || e.repeat || welcomeOpen() || (e.target instanceof HTMLElement && e.target.closest('input, textarea, select, [contenteditable]'))) return
    geoShown = !geoShown
    try { localStorage.setItem('geoHud', geoShown ? '1' : '0') } catch { /* storage off */ }
    geoTick()
  })
  w.__pick = (x: number, y: number) => {
    const hit = scene.pick(x, y, (m) => m.isEnabled() && m.isVisible, false, camera)
    return hit?.hit ? { mesh: hit.pickedMesh?.name, at: hit.pickedPoint?.asArray().map((v) => Math.round(v * 10) / 10) } : null
  }
  w.__viewHere = () => {
    const f = camera.position
    const t = camera.getTarget()
    // the target a sensible distance ahead: the orbit's own focus when frozen, else 30 m along the view
    const to = frozen && !held ? { x: orbit.look.x, y: orbit.look.y, z: orbit.look.z }
      : held ? held.to : t
    return { name: '', group: '', from: toLL(f), to: toLL(to) }
  }
  w.__placed = () => landmarks?.placed ?? []
  // the ride graph, for probes (tools/: which ways are rideable where, and at what heights)
  w.__rides = rides
  // the map graph the tiles feed (for the memory tools: tools/heap-jumps.mjs)
  ;(w as unknown as { __mapGraph?: unknown }).__mapGraph = graph
  w.__landmarks = landmarks
  w.__boats = () => [...(river?.positions() ?? []), ...bay.flatMap((b) => b.positions())]
  w.__trains = () => life.trainInfo()
  // the transit (sim/transit.ts): the vehicle simulation and the boarding state, for probing the wiring
  // without a bake — `__life.addStops([{x, z}])` puts a stop on a line that has none
  w.__life = life
  w.__transit = transit
  // (as B does it: the wheel and the gondola have their own boarding)
  w.__board = () => { if (!transit.boardable) return false; transitAction(); return transit.aboard !== null }
  // the prepared tiles, for probing what reached the city (tools/, debugging)
  w.__tiles = prepared.tiles
  // nothing left to stream round the camera's focus (render/city.ts `idle`)
  w.__cityIdle = () => city.idle && !landmarks?.queued
  w.__cityObj = city
  w.__Ray = Ray
  addEventListener('keydown', (e) => {
    if (e.code !== 'KeyV' || (e.target instanceof HTMLElement && e.target.closest('input, textarea, select'))) return
    const text = JSON.stringify((w.__viewHere as () => unknown)())
    void copyText(text).then((ok) => debug.toast(`${ok ? 'view copied' : 'could not copy'} — paste it into views/${opts.city}.json\n${text}`))
  })
  // (from here a tile's landmarks are placed a few a frame, render/landmarks.ts `drain`)
  if (landmarks) landmarks.defer = true
  ;(window as unknown as { gameReady?: boolean }).gameReady = true
  { const g = new URLSearchParams(location.search).get('geo'); if (g) { const why = geoGo(g); if (why) debug.toast(why) } }
  // beacons (src/telemetry.ts): the rider's place for heartbeats, a frame for bug screenshots, and loading is over
  telemetryBake(src.stamp)
  telemetryWorld(() => { const ll = proj.toLatLon(lastAt); return { lat: ll.lat, lon: ll.lon, alt: nav.elevation().y, street: nav.edge.name || undefined } },
    () => scene.render())
  telemetryReady(marks)

  // on Dandyhorse: the session starts ticking now the rider is on the street (src/platform.ts)
  if (opts.platform) {
    const streets = rideOverIds(rides).size
    opts.platform.attach({
      city: opts.city,
      streets,
      where: () => {
        const ll = proj.toLatLon(lastAt)
        return { x: lastAt.x, y: nav.elevation().y, z: lastAt.z, lat: ll.lat, lon: ll.lon, edge: nav.mapEdgeId(), street: nav.edge.name }
      },
      grade: () => lastState?.grade ?? 0,
      // the PHYSICAL speed (the server integrates the session's distance from it): the speedup is the game's
      speed: () => (lastState?.speed ?? 0) / ride.speedup,
      travelled: () => nav.travelled,
      // Babylon's own screenshot, not the canvas: a raw toDataURL comes back blank under WebGPU (INTEGRATION.md §8)
      screenshot: () => Tools.CreateScreenshotAsync(engine, camera, { width: 640, height: 360 }, 'image/jpeg', 0.82).catch(() => null),
      /*
       * [#304 HOOK, 2026-10-17] What the phone offers besides the d-pad, when it can be done now — the same things as
       * the keys B, O and E and the HUD's own buttons — and the map, while paused and on request.
       */
      actions: () => {
        const out: { id: string; label: string }[] = []
        const v = transit.boardable
        if (transit.aboard) out.push({ id: 'transit', label: transit.aboard.kind === 'wheel' ? '🎡 Get off at the bottom' : '🚋 Get off' })
        else if (v) out.push({ id: 'transit', label: v.kind === 'wheel' ? (() => { const r = skystar?.of(v.id); return `${r?.words?.menu ?? '🎡 Ride the'} ${r?.spec.name ?? 'wheel'}` })() : v.kind === 'gondola' ? (pkg.region === 'paris' ? '🚡 Take the funicular' : '🚡 Take the gondola')
          : `🚋 Board the ${v.name ?? (v.kind === 'cable' ? 'cable car' : pkg.region === 'paris' ? 'tram' : 'streetcar')}` })
        const top = !frozen && !transit.aboard ? nearTop(lastAt) : null
        if (observing && frozen) out.push({ id: 'observe', label: '🔭 Come down' })
        else if (top) out.push({ id: 'observe', label: `🔭 ${top.obscura ? 'Look in' : top.skyspace ? 'Sit in' : 'Observe from'} ${top.name.replace(/^the /, '')}` })
        if (delivery.phase === 'toDropoff' && delivery.job && (delivery.elapsed ?? 0) > Delivery.expected(delivery.job, 6.5 * play.speedup, pkg.region === 'paris') * 1.7) {
          out.push({ id: 'eat', label: `${delivery.job.item?.emoji ?? '🍽'} Eat the ${delivery.job.item?.name ?? 'order'}` })
        }
        out.push({ id: 'map', label: minimap.isLarge ? '🗺️ Close the map' : '🗺️ Map' })
        // a tour just finished: what now (first, so they are the big buttons the rider sees)
        if (tourEndOffered) out.unshift({ id: 'end', label: '🏁 End ride' }, { id: 'ride-on', label: '🚲 Keep riding' })
        return out
      },
      act: (id) => {
        if (id === 'transit') transitAction()
        else if (id === 'observe') {
          if (observing && frozen) comeDown()
          else { const o = !frozen && !skystar?.aboard ? nearTop(lastAt) : null; if (o) goUp(o) }
        } else if (id === 'eat') onDelivery(delivery.eat())
        else if (id === 'map') toggleMap()
        else if (id === 'end') { tourEndOffered = false; tourCard?.hide(); endSession() }
        else if (id === 'ride-on') { tourEndOffered = false; tourCard?.hide(); hud.banner('Free ride', 'ride wherever you like') }
      },
      showMap: (on) => { if (on === minimap.isLarge) return false; toggleMap(); return true },
      // [#303 HOOK] the end screen's numbers: the ride and this session's jobs
      record: () => ({ travelled: nav.travelled, deliveries: [...sessionJobs], collisions, imperial: imperialNow(), place: pkg.name,
        ...(opts.tour ? { tours: [...sessionTours] } : {}) }),
    })
  }
}

/**
 * Each city's OPENING VIEW (`game` above): a point on a street and the way to face (radians, 0 north, clockwise).
 * San Francisco: the top of California Street on Nob Hill, by Grace Cathedral, facing east — the cable-car tracks
 * falling away down the hill to the Financial District's towers and the Bay Bridge.
 */
const SHOWCASE_START: Record<string, { lat: number; lon: number; heading: number }> = {
  'san-francisco': { lat: 37.79195, lon: -122.41250, heading: Math.PI / 2 },
}

/**
 * Where the ride starts, before any tile is in: from `?at=`, from `?start=` or the city's own start edge (found
 * on the ride graph through the map edges each ride edge was built from), or the first ride edge.
 */
function startPoint(rides: RideGraph, index: CityIndex, opts: { at?: { lat: number; lon: number }; startEdge?: number }): { x: number; z: number } {
  if (opts.at) return new Projection(index.origin).toLocal(opts.at)
  const onRide = (id: number): { x: number; z: number } | null => {
    const ei = rideEdgeOver(rides, id)
    if (ei < 0) return null
    const c = rideColumns(rides), p = c.pOff[ei] + Math.floor((c.pOff[ei + 1] - c.pOff[ei]) / 2)
    return { x: c.px[p], z: c.pz[p] }
  }
  return (opts.startEdge !== undefined ? onRide(opts.startEdge) : null) ?? onRide(index.start.edgeId)
    ?? rides.edges.values().next().value!.points[0]
}
