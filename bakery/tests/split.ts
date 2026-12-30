/** The checks of test_split.py, which runs this file and shows what it prints: one line a check. */
import { deepStrictEqual as same, ok, throws } from 'node:assert'
import { mkdtempSync, readdirSync, readFileSync, rmSync } from 'node:fs'
import { tmpdir } from 'node:os'
import { dirname, join } from 'node:path'
import { KIT as CITY } from '../lib/bake/city/passes.ts'
import { pass as dropFalse } from '../lib/bake/city/false-links.ts'
import { pass as openShort } from '../lib/bake/city/short-underpasses.ts'
import { type Given, startState, type State } from '../lib/bake/city/state.ts'
import { KIT as FURNITURE } from '../lib/bake/furniture/passes.ts'
import { measuredOf, measuredParts } from '../lib/bake/ground-measured/files.ts'
import { KIT as GROUND } from '../lib/bake/ground-measured/passes.ts'
import { KIT as NAME_PLATES } from '../lib/bake/name-plates/passes.ts'
import { changed, checkOrder, type Change, type Kit } from '../lib/bake/passes.ts'
import { KIT as PLANTS } from '../lib/bake/plants/passes.ts'
import { ROOM, roomUnderStreets, streetsOnTrenchFloor } from '../lib/bake/tunnel-room.ts'
import type { TunnelEdge } from '../lib/bake/tunnels.ts'
import { KIT as SPORTS } from '../lib/bake/sports-grounds/passes.ts'
import { KIT as WALLS } from '../lib/bake/walls/passes.ts'
import { exactText, listText, readList } from '../lib/bake/exact.ts'
import { groundOf, heightOver } from '../lib/bake/ground.ts'
import { isNamedPlace, type NamedNode } from '../lib/bake/named-nodes.ts'
import { namedPlaces } from '../lib/bake/named-places.ts'
import { cityOf, LISTS, partsOf, partText, readPart, type Baked, type ListName } from '../lib/bake/parts.ts'
import { rideFiles } from '../lib/bake/ride-graphs.ts'
import { riverLine } from '../lib/bake/river.ts'
import { cutCity, stampOf } from '../lib/bake/tiles.ts'
import { GroundModel } from '../lib/city-model/ground/ground.ts'
import { type CityPackage, waterLevels } from '../lib/city-model/package.ts'
import { Terrain } from '../lib/city-model/ground/terrain.ts'
import { splitPackage } from '../lib/city-model/tiles/tiles.ts'
import type { CitySpec } from '../lib/bake/map-spec.ts'
import { writeV3 } from '../lib/bake/tile-writer.ts'

const NOTHING = {} as Given
function check(name: string, f: () => void): void {
  try { f(); console.log(`ok ${name}`) } catch (e) { console.log(`FAILED ${name}: ${(e as Error).stack}`) }
}
const bytes = (content: Iterable<string | Uint8Array>): Uint8Array => Buffer.concat([...content].map((c) => (typeof c === 'string' ? Buffer.from(c) : c)))

// two tiles of 200 m: a street and a pond across their border, a house in each, a slope
const N = 21, STEP = 20
const heights = Array.from({ length: N * N }, (_, i) => (i % N) * 0.37 + Math.floor(i / N) * 0.11)
const tiles: [number, number][] = [[0, 0], [1, 0], [0, 1], [1, 1]]
const box = (x: number, z: number, w: number, d: number): number[] => [x, z, x + w, z, x + w, z + d, x, z + d]
const place = (id: number, name: string, tags: Record<string, string>, lat = 48.001): NamedNode => ({ id, lat, lon: 2.001, tags: { name, ...tags } })
const small = (): Baked => ({
  pkg: {
    id: 'small', name: 'Small', origin: { lat: 48, lon: 2 }, radius: 200, ground: 'dirt', region: 'nowhere', seaLevel: null, box: { x0: 0, x1: 400, z0: 0, z1: 400 },
    start: { edgeId: 7, s: 0 }, attribution: ['x'], baked: '2000-01-01', roundabouts: [],
    edges: [
      { id: 7, a: 1, b: 2, points: [20, 50, 380, 50], heights: [1, 7.03], surface: 'asphalt', width: 8, walk: 2, kind: 'residential', name: 'Long\nStreet' },
      { id: 8, a: 2, b: 3, points: [380, 50, 380, 350], heights: [7.03, 8], surface: 'asphalt', width: 6, walk: 2, kind: 'residential' },
      { id: 9, a: 3, b: 1, points: [380, 350, 20, 350, 20, 50], heights: [8, 2, -0], surface: 'asphalt', width: 6, walk: 2, kind: 'residential' },
    ],
    buildings: [
      { id: 1, ring: box(60, 80, 20, 20), height: 12, levels: 4, style: 'brick', roof: 'flat', roofHeight: 0, roofColour: [1, 0.5, 0.1 + 0.2] },
      { id: 2, ring: box(260, 80, 20, 20), height: 9, levels: 3, style: 'brick', roof: 'flat', roofHeight: 0, roofColour: [1, 1, 1] },
    ],
    areas: [{ kind: 'water', ring: box(150, 120, 100, 40) }, { kind: 'grass', ring: box(300, 200, 40, 40) }],
    rails: [], fringe: [],
    terrain: { x0: 0, z0: 0, step: STEP, cols: N, rows: N, heights, src: 'made up', resM: 30 },
  } as unknown as Baked['pkg'],
  ground: new GroundModel({
    coarse: { x0: 0, z0: 0, step: STEP, cols: N, rows: N, h: heights }, tiles, fineTiles: new Set(['1,0']), fineStep: 4, tile: 200,
    fine: { x0: 0, z0: 0, step: STEP, cols: N, rows: N, h: heights.map((h) => h + 1) },
  }),
  zones: [], riverDrop: 0.5, datumRaw: 31.4,
  handed: {
    namedNodes: [place(4, 'Chez Nous', { amenity: 'cafe', cuisine: 'tea', 'name:zh': '茶' })],
    laidStreets: [], namedBuildings: [], sportsWays: [], landmarkWays: [], waterRings: [], mappedTrees: [10, 10], quayWallsFound: undefined,
  },
})
/** what the steps after `city` make of the small one, but for the named places */
const LEAVES = { trees: [10, 10], plantings: [10, 10, 6, 0, 0], furniture: [], landmarks: [], walls: undefined, quayWalls: undefined, courts: undefined }
/** all files that `city` and the steps after it write */
function written(b: Baked): Map<string, Uint8Array> {
  const files = new Map([...partsOf(b)].map(([f, c]) => [f, bytes(c)]))
  for (const [k, list] of Object.entries(LEAVES)) files.set(LISTS[k as ListName], bytes(partText(list, k)))
  return files.set(LISTS.pois, bytes(listText(namedPlaces(readList(files.get('named-nodes.json')!), b.pkg.origin, []), 'pois')))
}
const reading = (files: Map<string, Uint8Array>) => (f: string): Uint8Array => files.get(f)!
const ALL = Object.keys(LISTS) as ListName[]
/** the files of the tiles, by the given way to the index and the tiles */
function laid(index: Parameters<typeof writeV3>[1], cut: Parameters<typeof writeV3>[2], raw: (x: number, z: number) => number): Map<string, Uint8Array> {
  const dir = mkdtempSync(join(tmpdir(), 'split-'))
  try {
    writeV3(dir, index, cut, { raw, zones: [], datumMsl: 31.4, bake: '' })
    return new Map(readdirSync(join(dir, 'v3')).sort().map((f) => [f, readFileSync(join(dir, 'v3', f))]))
  } finally { rmSync(dir, { recursive: true }) }
}
function fromParts(b: Baked): Map<string, Uint8Array> {
  const read = reading(written(b)), g = groundOf(read('terrain.json'), read('coarse.bin'), read('blocks.bin'))
  const { index, tiles: cut } = cutCity(cityOf(read, ALL), g)
  return laid(index, cut, heightOver(g))
}

check('numbers and text come back exactly', () => {
  const list = [0.1 + 0.2, 5e-324, 1.7976931348623157e308, 9e14 + 1, -0, 0, 'a\n],\n"é\u2028', '', null, true, [], {}, { a: [-0, 1], b: { c: -0 } }]
  const back = readList<unknown>(bytes(listText(list, 'x')))
  same(back, list)
  ok(Object.is(back[4], -0) && Object.is(back[5], 0) && Object.is((back[12] as { b: { c: number } }).b.c, -0))
})
check('what JSON loses is an error that says where', () => {
  for (const [bad, says] of [[NaN, 'NaN'], [Infinity, 'Infinity'], [new Map(), 'Map'], [new Set(), 'Set'], [new Float32Array(1), 'Float32Array'], [() => 0, 'function'], [1n, 'bigint']] as const) {
    throws(() => exactText({ a: [1, { b: bad }] }, 'edges[3]'), new RegExp(`edges\\[3\\]\\.a\\[1\\]\\.b is .*${says}`))
  }
  throws(() => exactText([1, undefined], 'x'), /x\[1\] is undefined/)
  throws(() => exactText(new Array(2), 'x'), /x\[0\] is undefined/)
  same(exactText({ a: undefined, b: 1 }, 'x'), '{"b":1}')
})
check('long lists, empty lists, broken lists', () => {
  const long = Array.from({ length: 300000 }, (_, i) => i / 7), b = bytes(listText(long, 'x'))
  ok([...listText(long, 'x')].length > 1)
  same(readList(b), long)
  same(readList(bytes(listText([], 'x'))), [])
  throws(() => readList(b.subarray(0, 1000)), /breaks off/)
  throws(() => readList(bytes(listText([1, 2], 'x')).subarray(0, 6)), /breaks off/)
})
check('the parts of a city come back; absent stays absent, empty stays empty', () => {
  const b = small(), city = cityOf(reading(written(b)), ALL)
  for (const k of ALL) if (k !== 'pois') same(city[k], (k in LEAVES ? LEAVES : b.pkg as Partial<CityPackage>)[k as 'trees'], k)
  same(city.pois.map((p) => [p.name, p.kind, p.tag]), [['Chez Nous', 'food', 'cafe:tea']])
  same([readPart(bytes(partText(undefined, 'x'))), readPart(bytes(partText([], 'x'))), readPart(bytes(partText([null], 'x')))], [undefined, [], [null]])
  ok(!('courts' in city) && !('walls' in city) && city.fringe!.length === 0 && Object.is(city.edges[2].heights![2], -0))
  same([city.id, city.seaLevel, city.riverDrop, city.datumRaw, city.start], ['small', null, 0.5, 31.4, { edgeId: 7, s: 0 }])
})
check('a part nobody listed is an error', () => {
  const b = small();
  (b.pkg as unknown as Record<string, unknown>).kites = [1]
  throws(() => written(b), /kites/)
})
check('the ground comes back, also from a file that shares its memory', () => {
  const b = small(), files = written(b), pool = Buffer.concat([Buffer.alloc(8), files.get('blocks.bin')!]).subarray(8)
  const g = groundOf(files.get('terrain.json')!, files.get('coarse.bin')!, pool), at = heightOver(g)
  same(g.blocks, b.ground.blocks)
  same(g.coarse, b.pkg.terrain)
  for (let x = -30; x < 450; x += 7.3) for (let z = -30; z < 450; z += 6.1) same(at(x, z), b.ground.heightAt(x, z))
})
check('ground that Int16 cannot hold, or that the package does not have, is an error', () => {
  const b = small()
  b.ground.blocks.get('0,0')!.dm[5] = NaN
  throws(() => written(b), /tile 0,0 has the height NaN/)
  const c = small()
  c.pkg.terrain = { ...c.pkg.terrain!, heights: heights.map((h) => h + 1) }
  throws(() => written(c), /different coarse ground/)
})
check('the tiles are those of the package itself, and what is in them', () => {
  const b = small(), files = fromParts(b), ground = new Terrain(b.pkg.terrain)
  const [pond] = waterLevels(b.pkg.areas.slice(0, 1), (x, z) => ground.heightAt(x, z), b.riverDrop)
  const pois = namedPlaces(b.handed.namedNodes, b.pkg.origin, [])
  const { index, tiles: cut } = splitPackage({ ...b.pkg, ...LEAVES, pois }, (_, a) => (a.kind === 'water' ? pond : undefined), b.ground.blocks)
  same([...files], [...laid({ ...index, tiles: [] }, [...cut.values()], (x, z) => b.ground.heightAt(x, z))])
  same([...files.keys()], ['0_0.json', '0_1.json', '1_0.json', '1_1.json', 'index.json', 'terrain.bin'])
  const at = (n: string): Record<string, unknown[]> & { terrain: { step: number } } => JSON.parse(Buffer.from(files.get(n)!).toString())
  same(['0_0.json', '1_0.json', '0_1.json', '1_1.json'].map((n) => at(n).buildings.length), [1, 1, 0, 0])
  same(['0_0.json', '1_0.json'].map((n) => at(n).terrain.step), [20, 4])
  same(at('index.json').tiles.map((t) => (t as { edges: number }).edges), [2, 2, 1, 2])
})
check('the stamp says whether a file changed', () => {
  const a = fromParts(small()), again = fromParts(small()), b = small()
  b.pkg.buildings[1].height = 9.5
  same(stampOf(a), stampOf([...again].reverse()))
  ok(stampOf(a) !== stampOf(fromParts(b)))
})
check('named places: once in 40 m, no long names, Chinese ones in half of their quarter', () => {
  const shop = { shop: 'tea', 'name:zh': '茶' }, all = [place(2, 'A', shop), place(3, 'B', shop), place(4, 'B', shop), place(5, 'x'.repeat(27), shop), place(6, 'A', shop, 48.1), place(7, 'C', { tourism: 'museum' })]
  ok(!isNamedPlace(place(1, '', shop)) && !isNamedPlace(place(1, 'Bench', { natural: 'tree' })) && all.every(isNamedPlace))
  const quarter = [[48, 2], [48, 2.002], [48.002, 2.002], [48.002, 2]]
  same(namedPlaces(all, { lat: 48, lon: 2 }, [quarter]).map((p) => p.name), ['茶', 'B', 'A', 'C'])
})
check('ride graphs: both, the same twice, and none of the parts changed on the way', () => {
  const read = reading(written(small())), city = cityOf(read, ['edges', 'buildings']), before = JSON.stringify(city)
  const go = (): [string, string][] => [...rideFiles(city, small().pkg.terrain!, { gardenWalks: false })].map(([f, c]) => [f, Buffer.from(bytes(c)).toString('hex')])
  const one = go()
  same(one.map(([f]) => f), ['bike', 'run'].flatMap((m) => ['json', 'bin', 'side.json'].map((e) => `ride-${m}.${e}`)))
  same(go(), one)
  same(JSON.stringify(city), before)
  ok(JSON.parse(Buffer.from(one[0][1], 'hex').toString()).edges.length > 0)
})
check('a river follows the middle of its water between its bridges', () => {
  const span = (x: number, name: string) => ({ id: x, name, ring: [x, -60, x + 10, -60, x + 10, 60, x, 60] })
  const pkg = { areas: [{ kind: 'water', ring: box(-600, -50, 1200, 100) }], bridges: [span(200, 'East'), span(-200, 'West'), span(0, 'Side')] } as unknown as Parameters<typeof riverLine>[0]
  const { points, bridges } = riverLine(pkg, /Side/)
  same(bridges, ['West', 'East'])
  ok(points.length > 100 && points.every((v, i) => i % 2 === 0 || Math.abs(v) <= 1))
  throws(() => riverLine({ ...pkg, bridges: [] }), /0 bridges/)
})

check('the measured ground comes back, with lidar and without', () => {
  const s = {
    ext: { west: 1, east: 2, south: 3, north: 4 }, fineBox: { south: 1, west: 2, north: 3, east: 4 }, tx0: -40, tz0: -40, cols: 2, rows: 3, fx0: 0, fz0: 0, fcols: 3, frows: 2,
    skylineGround: [0.1 + 0.2], terrainCredit: 'a survey', heights: [1 / 3, -0, 2, 3, 4, NaN], fine: Float64Array.from([1 / 7, 2, 3, 4, 5, 6]), lidarPosts: Uint8Array.from([1, 0, 0, 1, 1, 0]),
  } as unknown as State
  const small = { id: 'small', centre: { lat: 0.1 + 0.2, lon: 1 / 3 } } as unknown as CitySpec
  for (const lidarPosts of [s.lidarPosts, null]) {
    const files = new Map([...measuredParts(small, { ...s, lidarPosts })].map(([f, c]) => [f, bytes(c)]))
    const { place, given: { inFineGrid, ...given } } = measuredOf(reading(files))
    same([place, given], [small, { ...s, lidarPosts }])
    ok(inFineGrid!(0, 0) && !inFineGrid!(-0.1, 0))
    files.set('fine.bin', files.get('fine.bin')!.subarray(8))
    throws(() => measuredOf(reading(files)), /not as long as/)
  }
})

// ---- the passes of `city` and of the steps cut out of it
const BAKERY = join(import.meta.dirname, '..')
const json = (file: string) => JSON.parse(readFileSync(join(BAKERY, file), 'utf8'))
const KITS: Record<string, Kit> = { 'ground-measured': GROUND, city: CITY, plants: PLANTS, walls: WALLS, furniture: FURNITURE, 'name-plates': NAME_PLATES, 'sports-grounds': SPORTS }
const orderOf = (step: string): string[] => json(`steps/${step}/step.json`).params.passes.default
const ORDER = orderOf('city')
/** `s.field` in the code of a pass */
const FIELD = String.raw`(?<!(?<!\.\.)\.|[\w$])s\.`

/** what a recipe says to a step, with what it extends: as runner/recipes.py merges it */
type Said = { passes?: string[]; 'pass-changes'?: Record<string, Change[]> }
function changesOf(name: string, step: string): Said {
  const own = json(`recipes/${name}.json`), said: Said = own.params?.[step] ?? {}, base = own.extends ? changesOf(own.extends, step) : {}
  return { ...base, ...said, 'pass-changes': { ...base['pass-changes'], ...said['pass-changes'] } }
}
check('the passes fit together, in the standard order and in every recipe', () => {
  for (const [step, kit] of Object.entries(KITS)) {
    checkOrder(kit, orderOf(step))
    for (const f of readdirSync(join(BAKERY, 'recipes'))) {
      const own = changesOf(f.replace('.json', ''), step)
      try { checkOrder(kit, changed(own.passes ?? orderOf(step), own['pass-changes'] ?? {})) } catch (e) { throw new Error(`${f}, ${step}: ${(e as Error).message}`) }
    }
  }
})
check('the table and the comment on top say what a pass takes and leaves', () => {
  const used = new Set<string>()
  const fields = new Set<string>([...Object.keys(startState()), ...Object.values(KITS).flatMap((k) => [...k.given, ...Object.values(k.passes).flatMap((p) => p.leaves)])])   // (some passes have an `s` of their own in a small corner)
  for (const [step, kit] of Object.entries(KITS)) for (const [name, { takes, leaves, load }] of Object.entries(kit.passes)) {
    const file = join(BAKERY, 'lib/bake', step, /import\('(.*)'\)/.exec(String(load))![1])
    used.add(file)
    const text = readFileSync(file, 'utf8'), end = text.indexOf('*/'), head = text.slice(0, end)
    // (with the helpers beside it that take the whole state)
    const code = [text.slice(end), ...[...text.matchAll(/from '(\.\.\/(?!relief)[\w-]+\.ts)'/g)].map((m) => join(dirname(file), m[1])).filter((f) => /\(s: State/.test(readFileSync(f, 'utf8'))).map((f) => readFileSync(f, 'utf8'))].join('\n')
    const said = (word: string): string[] => (head.match(new RegExp(`\\* ${word}: ([^.]*)\\.`))?.[1] ?? '').split(/[\s,*]+/).filter(Boolean)
    same(said('Takes'), takes, `${name}, comment: takes`)
    same(said('Leaves'), leaves, `${name}, comment: leaves`)
    same([...new Set([...code.matchAll(new RegExp(`${FIELD}(\\w+)`, 'g'))].map((m) => m[1]).filter((f) => fields.has(f)))].sort(), [...takes, ...leaves].sort(), `${name}: all it uses`)
    for (const f of leaves) ok(new RegExp(`^s\\.${f} = `).test(code.slice(code.search(new RegExp(`${FIELD}${f}\\b`)))), `${name} uses ${f} before it sets it`)
  }
  // (and no pass stands about that no table has)
  for (const step of Object.keys(KITS)) for (const f of readdirSync(join(BAKERY, 'lib/bake', step))) if (!['passes.ts', 'state.ts', 'files.ts', 'stages.json'].includes(f)) ok(used.has(join(BAKERY, 'lib/bake', step, f)), `${step}/${f} is in no table`)
})
check('an order that cannot work is an error that says why', () => {
  const some = (...c: unknown[]): string[] => changed(ORDER, { '1-city': c as Change[] })
  throws(() => checkOrder(CITY, some({ after: 'osm', add: ['tress'] })), /there is no pass tress/)
  throws(() => checkOrder(CITY, some({ after: 'osm', add: ['ways'] })), /ways takes proj, which no pass before it leaves \(place leaves it\)[^]*ways is named twice/)
  throws(() => checkOrder(CITY, some({ drop: ['fringe'] })), /package takes fringe, .*\(fringe leaves it\)/)
  throws(() => checkOrder(CITY, some({ drop: ['ground-model'] })), /the finished city takes shipped/)
  throws(() => checkOrder(CITY, []), /the finished city takes ways/)
  throws(() => checkOrder(CITY, some({ drop: ['short-underpasses'] }, { after: 'tunnels', add: ['short-underpasses'] })), /short-underpasses has to come after sunk-tunnel-mouths/)
  throws(() => checkOrder(CITY, some({ after: 'false-links', add: ['lids-over-underpasses'] })), /short-underpasses has to come after lids-over-underpasses/)
  throws(() => some({ after: 'nowhere', add: [] }), /there is no pass nowhere in the list/)
  throws(() => some({ drop: ['cuts', 'cuts'] }), /there is no pass cuts in the list/)
  for (const bad of [{ add: ['trees'] }, { drop: 'trees' }, { drop: ['trees'], after: 'osm' }, 'trees', null]) throws(() => some(bad), /is none of after\/add, drop, replace\/with/)
  throws(() => some({ after: 'survey', add: ['lidar'] }), /there is no pass survey in the list/)   // (it is another step's now)
  throws(() => checkOrder(PLANTS, ['place', 'trees', 'lidar']), /there is no pass lidar/)
})
check('a short road tunnel is opened; a road up to a footbridge goes, one beside another road stays', () => {
  const street = (id: number, a: number, b: number, x: number, heights: number[], more: object = {}): object => ({ id, a, b, points: [x, 0, x + 40, 0], heights, kind: 'residential', ...more })
  const s = startState()
  s.kept = [street(1, 1, 2, 0, [5, 5]), street(2, 2, 3, 40, [9, 9], { tunnel: true, layer: -1 }), street(3, 3, 4, 80, [7, 7]),
    street(4, 4, 5, 120, [7, 7]), street(5, 5, 6, 160, [12, 12], { kind: 'footway', foot: true, bridge: true }),
    street(6, 9, 10, 200, [3, 3], { tunnel: true, bore: true })] as unknown as State['kept']
  openShort(s, NOTHING); dropFalse(s, NOTHING)
  same(s.kept.map((e) => [e.id, e.tunnel ?? false, e.layer, e.heights]), [[1, false, undefined, [5, 5]], [2, false, undefined, [5, 7]], [3, false, undefined, [7, 7]], [5, false, undefined, [12, 12]], [6, true, undefined, [3, 3]]])
})
check('a recipe adds, drops and replaces passes', () => {
  same(changed(['a', 'b', 'c'], { x: [{ after: 'a', add: ['x', 'y'] }, { drop: ['b'] }, { replace: 'c', with: ['d'] }, { after: 'd', add: ['e'] }] }), ['a', 'x', 'y', 'd', 'e'])
  same(changed(['a'], { '2-map': [{ after: 'x', add: ['y'] }], '1-city': [{ after: 'a', add: ['x'] }] }), ['a', 'x', 'y'])   // (by name: the city's first)
  checkOrder(CITY, changed(ORDER, { x: [{ drop: ['sea-walks'] }] }))
})
check('a street tunnel gets its room under a street over it: only down, the mouths stay, in slopes', () => {
  const points = [...Array(41).keys()].flatMap((i) => [10 * i, 0]), flat = (h: number): number[] => Array(41).fill(h)
  const bore = (): TunnelEdge => ({ id: 1, a: 1, b: 2, points, heights: flat(0), tunnel: true, bore: true, layer: -1, kind: 'primary', width: 6, walk: 0 }) as unknown as TunnelEdge
  // a street along it from 100 to 250 m, 3 m over its road
  const over = { id: 2, a: 3, b: 4, points: [100, 0, 250, 0], heights: [3, 3], kind: 'primary', width: 8, walk: 1 } as unknown as TunnelEdge
  const none = (): boolean => false, sea = (): number => 0
  const e = bore()
  same(roomUnderStreets([e, over], sea, none), 1)
  const h = e.heights!
  same([h[0], h[40]], [0, 0])
  for (let i = 10; i <= 25; i++) ok(3 - h[i] >= ROOM - 0.02, `${h[i]} at ${10 * i} m`)
  for (let i = 1; i <= 40; i++) ok(h[i] <= 0 && Math.abs(h[i] - h[i - 1]) <= 1.21, `a step of ${h[i] - h[i - 1]} at ${10 * i} m`)
  // nothing over it that is final here; a street high enough; a bore whose level a slab gives; ground laid later counts
  const free = bore(), high = bore(), slab = Object.assign(bore(), { lid: 3 }), sunk = bore()
  same([roomUnderStreets([free], () => 1, none), roomUnderStreets([high, { ...over, heights: [9, 9] } as TunnelEdge], sea, none), roomUnderStreets([slab, over], sea, none)], [0, 0, 0])
  same(roomUnderStreets([sunk], () => 5, (x) => x > 150 && x < 200), 1)
  ok(sunk.heights!.every((v) => v <= 0 && v >= -0.31))
})
check('a street in a trench before a tunnel lies on its floor, never under it, and the mouth with it', () => {
  const way = (id: number, a: number, b: number, x: number, heights: number[], more: object): TunnelEdge =>
    ({ id, a, b, points: heights.flatMap((_, i) => [x + 10 * i, 0]), heights, kind: 'primary', width: 6, walk: 0, ...more }) as unknown as TunnelEdge
  const made = (): TunnelEdge[] => [way(1, 1, 2, -50, [0, 0, 0, 0, 0, 0], {}), way(2, 2, 3, 0, [0, -1, -1, 0, 2, 4], { layer: -1 }), way(3, 3, 4, 50, [4, 4, 4, 4], { tunnel: true, bore: true, layer: -1 })]
  // a trench 1.2 m deeper at each point, and less deep at the mouth
  const dug = (x: number): number => x < 0 ? 0 : x < 45 ? -0.12 * x : -3, e = made()
  same(streetsOnTrenchFloor(e, dug), 1)
  same(e.map((w) => w.heights), [[0, 0, 0, 0, 0, 0], [0, -1.2, -2.4, -3.6, -4.2, -3].map((v, i) => Math.min(v, [0, -1, -1, 0, 2, 4][i])), [-3, -0.67, 1.67, 4]])
  // the ground climbs with the street (no trench was dug): nothing moves
  const f = made()
  same([streetsOnTrenchFloor(f, (x) => x < 0 ? 0 : [0, -1, -1, 0, 2, 4][Math.min(5, Math.round(x / 10))]), f[1].heights], [0, [0, -1, -1, 0, 2, 4]])
})
check('a street beside a mouth is not over the tunnel, and the finished road gets no steeper than 12 % or than it was', () => {
  const points = [...Array(41).keys()].flatMap((i) => [10 * i, 0]), falls = [...Array(41).keys()].map((i) => i < 5 ? -0.9 * i : i < 36 ? -3.6 : -0.9 * (40 - i))
  const bore = { id: 1, a: 1, b: 2, points, heights: falls.map((v) => v / 2), tunnel: true, bore: true, layer: -1, kind: 'primary', width: 6, walk: 0 } as unknown as TunnelEdge
  const street = (x0: number, x1: number, z: number, h: number): TunnelEdge => ({ id: 2, a: 3, b: 4, points: [x0, z, x1, z], heights: [h, h], kind: 'primary', width: 8, walk: 1 }) as unknown as TunnelEdge
  same(roomUnderStreets([bore, street(-50, 20, 5, 0)], () => 0, () => false), 0)
  same(roomUnderStreets([bore, street(30, 60, 0, 3.1)], () => 0, () => false), 1)
  const h = bore.heights!
  ok(h[4] < falls[4] / 2 - 0.2)
  for (let i = 1; i <= 40; i++) ok(Math.abs(h[i] - h[i - 1]) <= 1.21, `a step of ${h[i] - h[i - 1]} at ${10 * i} m`)
})
