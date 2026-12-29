/**
 * How much the device can hold (BUGS.md #242).
 *
 * The owner, 2026-10-01: the game runs in Xcode's iOS simulator, which enforces no memory limit, and crashes while
 * loading on a real iPhone — a Safari tab is killed at about a gigabyte, all of it counted: the JS heap, every
 * vertex buffer and texture, the canvases behind the sign pages, the framebuffer. The desktop's budget (a 3 GB heap,
 * #177) is not a phone's. `phone` holds less city round the rider and draws it at a lower resolution.
 *
 * `?tier=phone` / `?tier=desktop` override the guess.
 */
export type Tier = 'desktop' | 'phone' | 'ultra'
/**
 * The pixel-ratio cap (perf audit, 2026-11-30): a MacBook's Retina 2x drew 2880x1800 with MSAA and the post chain at ~71 ms of
 * GPU a frame on an M4, ~22 ms at 1x. Owner, 2026-11-30: 1x by default — Auto included. HIGH_DPR (1.5) is no longer used by High:
 * 2026-12-08 it ran at 9 fps, so High is now the "effects on" preset at 1x (game.ts). `?dpr=2` (or any number) overrides both, for photographs and comparisons.
 * Owner, 2026-12-09: 0.87x (a hardware scaling level of ~1.15, three quarters of the pixels): SF is GPU-bound and gained ~3 fps for a
 * slightly softer picture. `?dpr=1` brings back full 1x.
 */
export const DESKTOP_MAX_DPR = 0.87
export const HIGH_DPR = 0.87

export interface TierSettings {
  /** render/city.ts VIEW and MID: the built ring (full tiles out to VIEW + 2) and the massing ring, in tiles */
  view: number
  mid: number
  /** the device pixel ratio the canvas is drawn at, at most (an iPhone's is 3: nine times the pixels of 1) */
  maxDpr: number
  /** screen-space ambient occlusion: two full-resolution render targets */
  ao: boolean
  /** the sign pages' resolution (render/signs.ts TextAtlas): 0.5 is a quarter of the memory */
  textScale: number
  /** the largest a texture from these places is uploaded at (render/texture-cap.ts) */
  textureCaps: { match: RegExp; max: number }[]
  /**
   * And the ceiling for every texture no rule claims — including the ones inside model files, which have
   * no URL to match and so were uncapped entirely. 0 means no general ceiling.
   */
  textureMax: number
  /** how many walkers near the rider get a real avatar body (each its skin, clothes and morph targets) */
  bodies: number
  /** placed models keep a CPU copy of their vertices (only picking reads it: the debug probes) */
  keepGeometry: boolean
  /**
   * Babylon keeps every texture's source bytes (each glTF tree's PNGs, the avatars' morph data) to rebuild the
   * GPU state if the WebGL context is lost. Without it, a lost context reloads the page instead.
   */
  recoverContext: boolean
  /**
   * The memory GOVERNOR (game.ts): every few seconds the page's footprint is ESTIMATED — Safari tells a page
   * nothing about its memory — and the massing ring pulled in when it is over this many MB, grown back when
   * there is room. This one is the WHOLE footprint: the JS heap, every vertex buffer and texture, the
   * canvases, the framebuffer. Null: no governor (the desktop has 3 GB and Chrome's own numbers).
   */
  memoryBudget: number | null
  /**
   * And the JS heap on its own, which on iOS is a separate and much lower ceiling.
   *
   * Owner, 2026-10-20: *"it is very close to the edge already. Result is an instant crash when heap
   * exceeds 384mb."* That is the heap, not the footprint — the ~1 GB figure from 2026-10-01 is the other
   * limit, and both are real. They were being checked as one number, with the heap's 384 applied to an
   * estimate that included every GPU buffer, which is why the rings slammed shut the moment anything
   * loaded. Two limits, two comparisons, and whichever bites first wins.
   */
  heapBudget: number | null
  /** the smallest massing ring the governor may pull in to */
  minMid: number
  /** whole subsystems left out (game.ts `off`: the same names as `?without=`) */
  without: string[]
  /** the distant ground's and coarse occluder's grid, in terrain steps (render/city.ts `setGroundStride`) */
  groundStride: number
  /**
   * Milliseconds a frame may spend building tiles (render/city.ts `setBuildBudget`).
   *
   * Left at 7 everywhere. It is here because it looked like the answer and was not: the live heap on the
   * iOS tier sawtooths between about 250 and 700 MB while riding, and dropping the phone's budget to 2
   * did not move the peak at all (737 MB before, 687 after, with slightly MORE samples over 384). So the
   * churn is not paced by this. `?buildms=` is kept so it can be tried on a real device, where the
   * collector behaves differently from desktop V8's — which, with gigabytes to play with, simply lets
   * rubbish pile up in a way a phone never can.
   */
  buildMs: number
  /** the governor's model of the JS heap that does not shrink with the rings, MB (measured per tier, see below) */
  heapBase: number
  /**
   * Build the avatars' facial expression morph targets (avatarkit `AvatarOptions.expressions`).
   *
   * Babylon wants each expression as a whole set of vertex positions rather than the deltas the kit holds,
   * so every unit is another copy of the entire body — about forty of them, 20 MB measured on this tier,
   * for faces nobody sees from behind a rider on a phone.
   */
  expressions: boolean
}

/**
 * The estimate's model, measured in Chromium at an iPhone viewport on the phone tier (BUGS.md #242): the JS heap is
 * a base that does not shrink with the rings (the index, the ride graphs, the code — 46 MB of it the dev server's
 * module source) plus a cost per tile held; the GPU side is Babylon's own record of every buffer and texture
 * (render/heap.ts `gpuMB`). Rings 1,3 held 99 tiles at 450 MB of heap, rings 1,6 255 tiles at 551 MB.
 *
 * `HEAP_PER_TILE_MB` was re-checked on the ultra tier on 2026-10-20 and still fits the near rings (0.69 MB a
 * tile measured, against 0.65 here); the far massing tiles are cheaper than that, so the model is
 * conservative out there, which is the right direction for something deciding what to drop.
 *
 * `phone` was re-measured the same way on 2026-10-20: rings 1,3 (99 tiles) retained 304 MB and rings 1,5
 * retained 329, so its base is about 240 — down from 386, which is the morph targets and Babylon's CPU
 * vertex copies coming out. `desktop` is left at the old figure on purpose: it runs no governor
 * (`memoryBudget` and `heapBudget` are both null there), so nothing reads it.
 */
export const HEAP_BASE_MB = 386
export const HEAP_PER_TILE_MB = 0.65
export const GPU_PER_TILE_MB = 0.47

export const TIERS: Record<Tier, TierSettings> = {
  /*
   * 2026-12-08 headful audit (docs/PERF-PLAN.md phase 1; owner: an M4 Air is the fastest machine anyone plays on, so no tier
   * for hardware that does not exist): Auto went 13.8 -> 24.5 fps with rings 1,5 and no AO/shadows/bloom (`ao: false` gates all
   * three, game.ts). They come back with Settings -> Graphics (each on) or the High quality choice. minMid 5 = mid, so the
   * governor (which desktop does not run anyway) has no ring to shed. Was view 3, mid 6, ao true, minMid 6.
   */
  desktop: { view: 1, mid: 5, maxDpr: DESKTOP_MAX_DPR, ao: false, textScale: 1, textureCaps: [], textureMax: 0, bodies: 10, keepGeometry: true, recoverContext: true, memoryBudget: null, heapBudget: null, minMid: 5, without: [], groundStride: 1, buildMs: 7, heapBase: 386, expressions: true },
  /*
   * ULTRA (owner, 2026-10-01: "iOS Safari only supports up to 384 MB"): every iPhone and iPad. The city is the
   * streets, the buildings of the rider's own tile in full, simple massing two tiles out, the landmarks' skyline,
   * the cars — no plants, no street trees, no crowd, no furniture, no signs; the canvas at 1x, the textures small,
   * the ground meshes on a 40 m grid. Substantial sacrifices, by design: a game that runs (BUGS.md #243).
   * The grade pass came back 2026-10-14 (owner: "aliasing on mobile is really bad"): it carries the FXAA, the only
   * antialiasing there is once anything draws off-screen, for ~10 MB and ~0.7 ms (docs/PERFORMANCE.md).
   */
  ultra: { view: 0, mid: 2, maxDpr: 1, ao: false, textScale: 0.35,
    textureCaps: [{ match: /\/(sftrees|trees|plants|palms|mh)\//, max: 256 }, { match: /\/facades\//, max: 1024 }],
    textureMax: 1024, bodies: 0,
    keepGeometry: false, recoverContext: false, memoryBudget: 900, heapBudget: 300, minMid: 1,
    expressions: false,
    /*
     * 'signs' is the text atlas (render/signs.ts); 'signplates' the buildings' name plates
     * (render/sign-plates.ts), which are a DynamicTexture each and were measured at 110 MB.
     *
     * 'beachcrowd' because it is gated by its own name rather than by 'crowd': the sand had eight kit
     * bodies on it on a tier that had asked for `bodies: 0` and no crowd at all. The cable cars' passengers
     * follow 'crowd' now (game.ts), so they need no name here.
     *
     * The second line (2026-12-19, the owner: Paris, and SF after a while, killed by Safari again) is the systems
     * that arrived after October, each gated by its own name, none of them on this list — the same mistake as the
     * name plates. Measured riding at an iPhone viewport (docs/IOS_MEMORY.md, "December"): 'carkit' is a 2048²
     * letters texture (21 MB) for plates on cars, 'twowheelers' builds full kit bodies to ride them, 'boulders' ~100
     * PBR materials with three maps each, 'roadsigns' and 'flags' a DynamicTexture atlas each; 'zoo', 'birds',
     * 'critters' and 'aircraft' are model libraries loaded as the rider moves.
     */
    without: ['plants', 'trees', 'crowd', 'beachcrowd', 'furniture', 'signs', 'signplates', 'fountains',
              'courts', 'rain',
              'carkit', 'twowheelers', 'boulders', 'roadsigns', 'flags', 'zoo', 'birds', 'critters', 'aircraft'],
    groundStride: 2,
    buildMs: 7,
    /*
     * Re-measured 2026-10-20, production build, Chromium at an iPhone viewport, retained after a forced
     * collection — which is the only number worth fitting to, since live heap wanders by a hundred
     * megabytes depending on when V8 last felt like collecting:
     *
     *     rings 0,1   217 MB        rings 0,2   228 MB        rings 0,4   242 MB
     *
     * So the part that does NOT shrink with the rings is about 210 MB, and the ring term sits on top.
     * The old figure here was 150, from before the morph targets and Babylon's CPU vertex copies were
     * dropped — stale in the dangerous direction: it had the governor believing there was 60 MB of room
     * that did not exist, on a device that is killed at 384.
     *
     * LEFT AT 210 THOUGH IT IS NOW PESSIMISTIC. Later the same day, the beach loungers and cable car
     * passengers stopped being built on this tier and the orphaned morph managers were disposed, and a
     * harder measurement became possible: forcing a collection every ~120 ms for five minutes of riding,
     * so garbage never gets a chance to pile up, the floor is 138–185 MB with 60–63 tiles held, never
     * once over 300. Fitted to that, this would be about 110.
     *
     * It stays at 210 deliberately. The owner's crash is not explained yet, the error of being too high
     * is a view that closes in sooner than it needs to, and the error of being too low is a dead tab.
     * Move it when a phone has gone a few kilometres without dying, not before.
     */
    heapBase: 210 },
  phone: { view: 1, mid: 5, maxDpr: 1, ao: false, textScale: 0.5,
    // the vegetation libraries' and the avatar kit's images: leaf atlases, barks, skins, clothes
    textureCaps: [{ match: /\/(sftrees|trees|plants|palms|mh)\//, max: 512 }, { match: /\/facades\//, max: 2048 }], textureMax: 2048, bodies: 4, keepGeometry: false, recoverContext: false, memoryBudget: 1000, heapBudget: 600, minMid: 3, without: [], groundStride: 1, buildMs: 7,
    // measured 2026-10-20: rings 1,3 (99 tiles) retained 304 MB, rings 1,5 retained 329 — see above
    heapBase: 240, expressions: false },
}

/** The tier asked for, or the one this device looks like: phones and tablets are `phone`. */
export function detectTier(asked: string | null): Tier {
  if (asked === 'phone' || asked === 'desktop' || asked === 'ultra') return asked
  const ua = navigator.userAgent
  // an iPad asks for the desktop site and calls itself a Mac — but a Mac has no touch screen
  const ios = /iPhone|iPad|iPod/.test(ua) || (navigator.platform === 'MacIntel' && navigator.maxTouchPoints > 1)
  /*
   * Every phone gets the `ultra` tier, iOS and Android alike.
   *
   * Android used to get `phone`, on the reasoning that Chrome allows more than Safari's 384 MB a tab. It
   * does, but measured 2026-10-21 that tier runs at about 1.37 GB against the 1000 MB budget it declares,
   * and the governor cannot get under it because `minMid: 3` floors how far the rings can close. So the
   * tier Android was being given is one that does not fit its own budget on a desktop, let alone a phone.
   *
   * Owner, 2026-10-21: *"I'd be happy to apply the iphone limits to android and call it a day... if we
   * ever have android users, they'll be on older devices that need the ios-level low limits anyway."*
   * `phone` stays as the Medium setting somebody can choose by hand; nothing is given it automatically.
   */
  return ios || /Android/.test(ua) ? 'ultra' : 'desktop'
}
