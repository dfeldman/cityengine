/**
 * Makes a building from every outline that is a way: style, height, roof, form of the footprint, name. Writes the line that says which
 * rule styled it.
 *
 * Takes: campusWays, proj, shipModels, isPart, outlines, superseded, ownerOf, relOwnerOf, raiseTo, capTo, buildingWays, classify,
 *   recordOf, ringOfWay, withLevels, tallest, inferredCount, audit.
 * Leaves: buildings, raisedOutlines, named.
 */
import { chooseStyle } from '../../../../src/city/facade.ts'
import { packPoints } from '../../../../src/city/package.ts'
import { type RingForm, ringForm, thresholds } from '../../../../src/city/ring-forms.ts'
import getBuildingParamsFromOSMTags from '../../../../src/vendor/streets-gl/osm/getBuildingParamsFromOSMTags.ts'
import { centroid, hasHeightTag, taggedLevels } from '../../../../tools/heights.ts'
import type { OsmWay } from '../../../../tools/overpass.ts'
import { reportRingForms } from '../building-reports.ts'
import { noShopsFor, roofFor, styleFor, withRoofMaterial, worthNaming } from '../building-tags.ts'
import { area, ccw } from '../rings.ts'
import type { Given, State } from './state.ts'

export function pass(s: State, given: Given): void {
  const { spec } = given
  /*
   * A part with no height inside a LOW building that was measured (APUR, Paris). Parts skip the survey (it measures
   * the whole building) and fell to the neighbour guess: the Gare du Pont de l'Alma's two flat station roofs, mapped
   * as `building:part=roof` multipolygons round their kiosks, stood as 28 m Haussmann blocks on the quai Branly where
   * APUR measures 4 m (owner, 2026-12-04: "really 1-story flat shed-like structures"). Under LOW_MEASURED_TOP the
   * survey's top is the part's top: nothing in a 4 m building is 28 m. A roof part nobody measured is a canopy at
   * ROOF_PART_TOP rather than a guessed tenement; either way the canopy rule below makes it a slab.
   */
  const LOW_MEASURED_TOP = 7, ROOF_PART_TOP = 4.5
  const outlineById = new Map(s.outlines.map((w) => [w.id, w]))
  const partTop = (w: OsmWay): number | undefined => {
    if (!s.isPart(w.tags) || hasHeightTag(w.tags) || w.tags.min_height !== undefined || w.tags['building:min_level'] !== undefined) return undefined
    const o = s.ownerOf.get(w.id) ?? outlineById.get(s.relOwnerOf.get(w.id) ?? -1)
    const rec = spec.region === 'paris' && o?.geometry && s.recordOf ? s.recordOf(o.geometry) as { height?: number } | null : null
    if (rec?.height && rec.height >= 2.5 && rec.height <= LOW_MEASURED_TOP) return rec.height
    return w.tags['building:part'] === 'roof' ? ROOF_PART_TOP : undefined
  }
  s.buildings = []
  s.raisedOutlines = new Set<number>()
  /*
   * The footprint-form scan (src/city/ring-forms.ts, PLAN §Soon.0): which buildings the slot kit cannot
   * express, so the queue routes them to from-scratch modelling (LADDER §3c treatment 4+) instead of
   * flattening them into the kit. A stage of the classifier rather than a script somebody remembers to run:
   * it costs nothing per building and needs no photograph, which is what makes it affordable across the
   * hundreds the owner expects in future cities.
   *
   * Scored ONCE PER OUTLINE and cached. A building:part is dressed as its owner (see below) and must be
   * flagged as its owner too — an outline the bake replaces with its parts never becomes a PackedBuilding at
   * all, so a flag that lived only on outlines would miss exactly the towers that most need it.
   */
  const FORM = thresholds(spec.ringForms)
  const formOf = new Map<number, RingForm | null>()
  const formed: { id: number; name: string; h: number; f: RingForm }[] = []
  let formScanned = 0
  // named buildings worth a name plate on the street (item K), gathered as they are packed — plus the
  // outlines replaced by their parts, which carry the name the parts do not (Saint-Louis-en-l'Île)
  s.named = []
  for (const w of s.outlines) {
    if (!s.superseded.has(w.id) || !w.tags.name || !worthNaming(w.tags) || !w.geometry) continue
    s.named.push({ id: w.id, tags: w.tags, ring: ccw(w.geometry.slice(0, -1).map((g) => s.proj.toLocal(g))) })
  }
  /*
   * A building ON a hospital, university or college campus that the neighbourhood mix dressed as a HOME — a
   * walk-up, a Victorian, an Edwardian flat — is dressed as the campus's instead: the institutional style and no
   * shopfronts (Mount Zion's ward blocks were sfapartment with bay stacks, 2026-10-04). Every other style stands:
   * the Academy of Art's old hotels and Golden Gate University's brick are what they look like. Only buildings
   * big enough to be a ward or a lab block — 400 m² and up — with no amenity of their own (a car park stays a
   * car park) and never one tagged as a home: the old houses a campus has swallowed stay houses. On SCHOOL grounds
   * the same, dressed `stucco` (below) rather than institutional: 103 school buildings were walk-ups (2026-10-04).
   */
  const campuses = s.campusWays.filter((c) => c.geometry && c.geometry.length >= 4 && /^(hospital|university|college|school)$/.test(c.tags?.amenity ?? '')).map((c) => {
    const r = c.geometry!.map((g) => s.proj.toLocal(g))
    const xs = r.map((q) => q.x), zs = r.map((q) => q.z)
    return { r, amenity: c.tags.amenity, x0: Math.min(...xs), x1: Math.max(...xs), z0: Math.min(...zs), z1: Math.max(...zs) }
  })
  const HOME = /^(house|residential|apartments|detached|semidetached_house|terrace|dormitory|garage|garages|shed)$/
  const HOME_STYLE = new Set<string>(['sfapartment', 'tenement', 'victorian', 'edwardian', 'aptclassical', 'aptbrick', 'aptmed', 'aptmodern', 'aptluxe'])
  let campusDressed = 0
  let bigNonHomes = 0
  const campusAmenity = (t: Record<string, string>, r: { x: number; z: number }[], style: string): Record<string, string> => {
    if (campuses.length === 0 || !HOME_STYLE.has(style) || t.amenity || HOME.test(t.building ?? '') || area(r) < 400) return t
    const c = centroid(r)
    for (const k of campuses) {
      if (c.x < k.x0 || c.x > k.x1 || c.z < k.z0 || c.z > k.z1) continue
      let inside = false
      for (let i = 0, j = k.r.length - 1; i < k.r.length; j = i++) {
        const a = k.r[i], b = k.r[j]
        if ((a.z > c.z) !== (b.z > c.z) && c.x < ((b.x - a.x) * (c.z - a.z)) / (b.z - a.z) + a.x) inside = !inside
      }
      if (inside) { campusDressed++; return { ...t, amenity: k.amenity } }
    }
    return t
  }
  for (const w of s.buildingWays) {
    if (!w.geometry || w.geometry.length < 4) continue
    const ring = w.geometry.slice(0, -1).map((g) => s.proj.toLocal(g))  // OSM closes the ring; we do not
    // (a landmark's own tiny outline stays: Ville-d'Avray's Fontaine du Roi is 4 x 3 m, and dropping it dropped its model)
    if (ring.length < 3 || (area(ring) < 12 && !s.shipModels.has(w.id))) continue
    const top = partTop(w)
    const own = s.withLevels(top === undefined ? w.tags : { 'roof:shape': 'flat', ...w.tags, height: top.toFixed(1) }, ring, w.id)
    if (own.inferred) s.inferredCount++
    const p = getBuildingParamsFromOSMTags(own.tags) as {
      buildingLevels?: number; buildingHeight?: number; buildingMinHeight?: number
      buildingFacadeMaterial?: string; buildingRoofType?: string; buildingRoofHeight?: number
      buildingRoofDirection?: number
    }
    const ccwRing = ccw(ring)
    /*
     * A part is dressed as its BUILDING, not as itself. Each part choosing its own style put a brick
     * lump on the side of a Haussmann block — an overhang, a bay, a stair tower, each one a different
     * building to the style picker. The owner's tags and the owner's seed decide, and the height that
     * decides feasibility is the tallest part's, so a glass tower and its podium stay one building.
     */
    const owner = s.ownerOf.get(w.id)
    /*
     * The owner's level count: the mapper's if they gave one, else the tallest part's (the parts ARE the
     * building's height), and only failing both a guess.
     */
    const ownerTags = !owner ? undefined
      : taggedLevels(owner.tags) !== undefined || owner.tags.height !== undefined ? owner.tags
      : s.tallest.has(owner.id) ? { ...owner.tags, 'building:levels': String(s.tallest.get(owner.id)) }
      : s.withLevels(owner.tags, s.ringOfWay(owner)).tags
    const ownerP = owner ? getBuildingParamsFromOSMTags(ownerTags!) as typeof p : undefined
    // a region that knows its own city says what the building is (src/city/building-types.ts): SF's Victorians,
    // lofts and towers from height, lot and district where OSM says only building=yes
    const ownerRing = owner ? s.ringOfWay(owner) ?? ring : ring
    const kind = s.classify?.(owner
      ? { record: s.recordOf?.(ownerRing.map((q) => s.proj.toLatLon(q))) ?? undefined, tags: owner.tags, ring: ownerRing, height: ownerP!.buildingHeight, levels: ownerP!.buildingLevels ?? s.tallest.get(owner.id),
          lat: w.geometry[0].lat, lon: w.geometry[0].lon, id: owner.id, area: area(ownerRing) }
      : { record: s.recordOf?.(w.geometry) ?? undefined, tags: w.tags, ring, height: p.buildingHeight, levels: p.buildingLevels, lat: w.geometry[0].lat, lon: w.geometry[0].lon, id: w.id, area: area(ring) }) ?? null
    const styleChosen = kind ? styleFor(owner?.tags ?? w.tags, () => kind.style) : owner
      ? styleFor(owner.tags, () => chooseStyle({ levels: ownerP!.buildingLevels ?? s.tallest.get(owner.id),
        height: ownerP!.buildingHeight, material: ownerP!.buildingFacadeMaterial ?? p.buildingFacadeMaterial,
        building: owner.tags.building }, spec.styles, owner.id))
      : styleFor(w.tags, () => chooseStyle(
        { levels: p.buildingLevels, height: p.buildingHeight, material: p.buildingFacadeMaterial,
          building: w.tags.building },
        spec.styles, w.id))
    const dressTags = campusAmenity(owner?.tags ?? w.tags, ownerRing, styleChosen)
    // (a school is not an `institution` — the city's schools are various — but a school dressed as a HOME is wrong
    //  everywhere: San Francisco's public schools are stucco and concrete, Spanish or Moderne, so stucco it is)
    /*
     * And a BIG building whose own tags say it is not a home — a store, an office, a phone exchange, a school building
     * off its grounds — that the mix dressed as one: Office Depot on Geary, Marin City's shopping centre, the AT&T
     * exchanges were 60-metre walk-ups with bay stacks (census of house-styled buildings over 1 500 m², 2026-10-04).
     * Shops and offices take the plain modern block; the institutions stucco without shopfronts.
     */
    const ownTags = owner?.tags ?? w.tags
    const bigNonHome = HOME_STYLE.has(styleChosen) && area(ownerRing) >= 1500
      ? /^(retail|commercial|supermarket|office|kiosk)$/.test(ownTags.building ?? '') || ownTags.shop ? 'shop'
        : /^(school|utility|civic|public|government|hospital|university|college|sports_centre|sports_hall)$/.test(ownTags.building ?? '') ? 'institution' : null
      : null
    const styleId = bigNonHome === 'shop' ? 'bauhaus' : bigNonHome === 'institution' ? 'stucco'
      : dressTags === ownTags ? styleChosen
      : dressTags.amenity === 'school' ? 'stucco' : styleFor(dressTags, () => styleChosen)
    if (bigNonHome) bigNonHomes++
    const formKey = owner?.id ?? w.id
    if (!formOf.has(formKey)) {
      const fh = (owner ? ownerP!.buildingHeight : p.buildingHeight) ?? 0
      if (fh >= FORM.minHeight) formScanned++
      const f = ringForm(ownerRing, fh, FORM)
      formOf.set(formKey, f)
      if (f) formed.push({ id: formKey, name: (owner?.tags ?? w.tags).name ?? '—', h: fh, f })
    }
    const form = formOf.get(formKey) ?? undefined
    /*
     * The audit row: which rule gave this building its look. Without it a systematically wrong style — every
     * residential tower drawn as a glass office block — can only be found by riding past one (user,
     * 2026-09-22). With it, `docs/<city>-archetypes.csv` groups the whole city by rule.
     */
    s.audit.push([owner?.id ?? w.id, w.geometry[0].lat.toFixed(6), w.geometry[0].lon.toFixed(6),
      Math.round((owner ? ownerP!.buildingHeight : p.buildingHeight) ?? 0), Math.round(area(ownerRing)),
      kind?.district ?? '', kind?.archetype ?? '', kind ? kind.rule : 'chooseStyle',
      styleId, styleId !== (kind?.style ?? styleId) ? 'overridden' : '',
      // and whether the slot kit can express this building's form at all (LADDER §3c): the column the queue
      // reads to route a building to from-scratch modelling. Appended, so the readers that index by
      // position (tools/sf-rules.ts, tools/review-page.ts) are untouched.
      form ? `${form.fired}:${form[form.fired]}` : ''].join(','))
    const raised = s.raiseTo.get(w.id)
    const tall = raised !== undefined && raised > (p.buildingHeight ?? 0)
    const capped = s.capTo.get(w.id)
    const low = capped !== undefined && capped < (p.buildingHeight ?? Infinity)
    /*
     * Mark the buildings whose storeys we GUESSED. Every building leaves the bake with a height, so nothing
     * downstream can otherwise tell a surveyed twelve metres from an invented one — and a refacing entry that
     * counted the floors in a photograph should be allowed to correct the invention while never touching the
     * survey (src/render/prepare.ts).
     */
    // (a whole building raised by its tags — not a part, a bridge or a canopy: grounded below if nothing holds it up)
    if (!w.tags['building:part'] && !/^(roof|carport|shelter|gazebo|bridge)$/.test(w.tags.building ?? '')
      && (w.tags['building:min_level'] !== undefined || w.tags.min_height !== undefined)) s.raisedOutlines.add(w.id)
    s.buildings.push({
      id: w.id,
      ring: packPoints(ccwRing),
      style: styleId,
      // a raised outline's own level count would fight its new height, so the height decides
      levels: tall || low ? undefined : p.buildingLevels,
      height: tall ? raised : low ? capped : p.buildingHeight,
      /*
       * A `building=roof` (or carport, shelter, gazebo) at the ground is a CANOPY — a petrol station's, a shelter's, a market roof — with no walls
       * under it (the raised ones are dropped above, `canopy`). Drawn from the ground it was a walled house: two of the
       * Palace of Fine Arts' stood beside the hall as a 21 m tenement (2026-10-05). So: a half-metre roof slab at the
       * top, nothing under it.
       */
      minHeight: (/^(roof|carport|shelter|gazebo)$/.test(w.tags.building ?? '') || w.tags['building:part'] === 'roof') && (p.buildingHeight ?? 0) > 1.5
        ? Math.max(p.buildingMinHeight ?? 0, (tall ? raised! : low ? capped! : p.buildingHeight!) - 0.5)
        : p.buildingMinHeight,
      ...withRoofMaterial(roofFor(top === undefined ? w.tags : { 'roof:shape': 'flat', ...w.tags }, p, styleId, ccwRing, w.id), spec.region === 'paris' ? s.recordOf?.(w.geometry) as { roofMat?: string } | null : null),
      ...(own.inferred ? { levelsInferred: true as const } : {}),
      ...(kind ? { archetype: kind.archetype } : {}),
      ...(kind?.wall ? { wall: kind.wall } : {}),
      ...(form ? { form } : {}),
      ...(noShopsFor(dressTags) || bigNonHome === 'institution' ? { noShops: true } : {}),
      // a part of a building whose outline its parts replace: that outline's id (a church's towers and apse
      // are the church, for its quick dress: render/prepare.ts)
      ...(s.ownerOf.has(w.id) && s.superseded.has(s.ownerOf.get(w.id)!.id) ? { partOf: s.ownerOf.get(w.id)!.id }
        : s.relOwnerOf.has(w.id) && s.superseded.has(s.relOwnerOf.get(w.id)!) ? { partOf: s.relOwnerOf.get(w.id)! } : {}),
    })
    if (w.tags.name && worthNaming(w.tags)) s.named.push({ id: w.id, tags: w.tags, ring: ccwRing })
  }
  console.log(`  ${campusDressed} buildings dressed as their hospital / university / college / school campus`)
  console.log(`  ${bigNonHomes} big shops, offices and institutions no longer dressed as homes`)
  console.log(`  ${s.buildings.length} buildings`)
  reportRingForms(formScanned, formed, FORM)
}
