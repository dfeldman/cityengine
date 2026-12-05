/**
 * A second look for photographs of the statues tools/paris-statues.ts found none for (owner, 2026-12-04: "if one is missing, it
 * probably is because we couldn't find a good enough picture"). paris-statues.ts asks Wikidata (P18, P373), the work's Commons
 * category, and a NAME search kept only when geotagged near the work; it never asks Commons what is geotagged AT the work.
 * This does: Commons geosearch round the work's point (about.md's Location), keeping a file only when its title shares a word
 * with the work's name or its sculptor's surname (a square's other statues are geotagged there too), largest first.
 *
 * Only folders with an about.md and no photographs are touched: the photos go in as 1.jpg… and about.md's "Images" lines are
 * rewritten to credit them (licence, author, Commons title), the rest of about.md kept. Screen them on the review page as usual.
 * --rejected: instead, the folders whose every photo was rejected on the img2glb review page (models/img2glb/<city>.review.json
 * `photos`): new photos (titles not already in about.md) are added after the old ones, as N+1.jpg…, and credited below them.
 *   node --experimental-strip-types tools/statue-photo-geosearch.ts [--city=paris] [--only=slug,slug] [--dry] [--radius=60] [--rejected]
 */
import { existsSync, readdirSync, readFileSync, writeFileSync } from 'node:fs'
import { resolve } from 'node:path'

const ROOT = resolve(import.meta.dirname, '..')
const arg = (n: string): string | undefined => process.argv.find((a) => a.startsWith(`--${n}=`))?.split('=').slice(1).join('=')
const DIR = resolve(ROOT, '..', 'assetkit', 'statues_to_model', arg('city') ?? 'paris')
const DRY = process.argv.includes('--dry')
const ONLY = arg('only')?.split(',')
const REJECTED = process.argv.includes('--rejected')
const reviewP = resolve(ROOT, '..', 'assetkit', 'models', 'img2glb', `${arg('city') ?? 'paris'}.review.json`)
const rejected: Record<string, string[]> = REJECTED && existsSync(reviewP) ? (JSON.parse(readFileSync(reviewP, 'utf8')) as { photos?: Record<string, string[]> }).photos ?? {} : {}
/** metres round the work's point that Commons is asked about (a photo is geotagged where the camera stood) */
const RADIUS = Number(arg('radius') ?? 60)
/** --text: a Commons file search for the work's whole name (Versailles' photographers title files "Parc de Versailles, <place>,
 *  <work>, <sculptor>"), for folders the geosearch left empty; only Versailles folders unless --anywhere */
const TEXT = process.argv.includes('--text')
const ANYWHERE = process.argv.includes('--anywhere')
/** --force (with --only): search folders that have photos too, adding after them (a model rejected for a wrong photo) */
const FORCE = process.argv.includes('--force') && ONLY !== undefined
/** --anywhere: a geotagged hit outside Versailles must be this close (m) */
const ANYWHERE_GEO_M = 1500
/** single-word subjects the park repeats: these need the sculptor's name in the title too */
/** a painting, a ceiling or a room of the palace, not a statue in the park */
const PAINTING = /google art project|plafond|ceiling|salon|salle|galerie|gallery|nature morte|peinture|painting|tableau|concert|appartement|chambre|cabinet|atget|m[ée]dailler|tapisserie|tapestry/i
const COMMON_SUBJECT = /^(les? |la |l )?(amours?|faune|bacchus|venus|apollon|flore|nymphes?|enfants?|vase|sphinx|hercule|lions?|mercure|diane|junon|jupiter|ceres|pomone|minerve|neptune|silene|antinous|flora|termes?|satyre|hiver|printemps|ete|automne|abondance|europe|afrique|asie|amerique|claude)$/
/** at most this many photos a work */
const MAX_PICS = 4
/** the shorter side, pixels, for a photo to be worth modelling from */
const MIN_PX = 800
/** a photo from the work's category without a statue word in its title still counts when geotagged this close (metres) */
const CAT_GEO_M = 150
const UA = 'cityengine-reference/0.1 (reference photographs for a city model; low volume, serial)'
const NOT_THE_WORK = /plaque|inscription|signature|d[ée]tail|panel|map\b|plan\b|panorama|carte|postcard|engraving|gravure|drawing|dessin|night|nuit|\bbnf\b|gallica|portrait de/i
const STOP = new Set(['statue', 'buste', 'bust', 'monument', 'sculpture', 'fontaine', 'paris', 'jardin', 'square', 'place', 'avec', 'dans', 'pour', 'from', 'with',
  'the', 'des', 'les', 'aux', 'sur', 'par', 'une', 'hommage', 'memoire', 'versailles', 'parc', 'chateau', 'groupe', 'sculpte', 'bronze', 'marbre', 'pierre'])
const norm = (s: string): string => s.normalize('NFD').replace(/[̀-ͯ]/g, '').toLowerCase().replace(/[^a-z0-9]+/g, ' ').trim()
const words = (s: string): string[] => norm(s).split(' ').filter((w) => w.length >= 4 && !STOP.has(w) && !/^\d+$/.test(w))

let last = 0
async function fetchWait(url: string): Promise<Response> {
  for (let n = 0; ; n++) {
    const wait = last + 1300 - Date.now()
    if (wait > 0) await new Promise((ok) => setTimeout(ok, wait))
    last = Date.now()
    const r = await fetch(url, { headers: { 'User-Agent': UA } })
    if (r.status !== 429 && r.status < 500) return r
    if (n >= 3) return r
    await new Promise((ok) => setTimeout(ok, 5000 * 3 ** n))
  }
}
interface Pic { title: string; url: string; w: number; h: number; licence: string; author: string; d: number }
async function near(lat: number, lon: number): Promise<Pic[]> {
  const q = new URLSearchParams({ action: 'query', format: 'json', generator: 'geosearch', ggscoord: `${lat}|${lon}`, ggsradius: String(RADIUS), ggsnamespace: '6',
    ggslimit: '100', prop: 'imageinfo|coordinates', iiprop: 'url|size|mime|extmetadata', iiurlwidth: '1600', iiextmetadatafilter: 'LicenseShortName|Artist', colimit: '100' })
  const r = await fetchWait(`https://commons.wikimedia.org/w/api.php?${q}`)
  if (!r.ok) return []
  const j = await r.json() as { query?: { pages?: Record<string, { title: string; coordinates?: { lat: number; lon: number }[]; imageinfo?: { thumburl?: string; url: string; width: number; height: number; mime: string; extmetadata?: Record<string, { value: string }> }[] }> } }
  const out: Pic[] = []
  for (const p of Object.values(j.query?.pages ?? {})) {
    const i = p.imageinfo?.[0], c = p.coordinates?.[0]
    if (!i || !/jpeg|png/.test(i.mime) || Math.min(i.width, i.height) < MIN_PX) continue
    const d = c ? Math.hypot((c.lon - lon) * 73287, (c.lat - lat) * 111320) : RADIUS
    out.push({ title: p.title.replace(/^File:/, ''), url: i.thumburl ?? i.url, w: i.width, h: i.height, licence: i.extmetadata?.LicenseShortName?.value ?? '?',
      author: (i.extmetadata?.Artist?.value ?? '').replace(/<[^>]+>/g, '').trim().slice(0, 80), d })
  }
  return out
}

/** a Commons category's photos (the --rejected mode's first source: paris-statues.ts took only four of them) */
async function inCategory(cat: string, lat: number, lon: number): Promise<Pic[]> {
  const q = new URLSearchParams({ action: 'query', format: 'json', generator: 'categorymembers', gcmtitle: `Category:${cat}`, gcmtype: 'file', gcmlimit: '100',
    prop: 'imageinfo|coordinates', colimit: '100', iiprop: 'url|size|mime|extmetadata', iiurlwidth: '1600', iiextmetadatafilter: 'LicenseShortName|Artist' })
  const r = await fetchWait(`https://commons.wikimedia.org/w/api.php?${q}`)
  if (!r.ok) return []
  const j = await r.json() as { query?: { pages?: Record<string, { title: string; coordinates?: { lat: number; lon: number }[]; imageinfo?: { thumburl?: string; url: string; width: number; height: number; mime: string; extmetadata?: Record<string, { value: string }> }[] }> } }
  return Object.values(j.query?.pages ?? {}).flatMap((p) => {
    const i = p.imageinfo?.[0]
    if (!i || !/jpeg|png/.test(i.mime) || Math.min(i.width, i.height) < MIN_PX) return []
    const c = p.coordinates?.[0]
    return [{ title: p.title.replace(/^File:/, ''), url: i.thumburl ?? i.url, w: i.width, h: i.height, licence: i.extmetadata?.LicenseShortName?.value ?? '?',
      author: (i.extmetadata?.Artist?.value ?? '').replace(/<[^>]+>/g, '').trim().slice(0, 80), d: c ? Math.hypot((c.lon - lon) * 73287, (c.lat - lat) * 111320) : Infinity }]
  })
}

/** files a Commons search for `q` finds */
async function byText(q: string, lat: number, lon: number): Promise<Pic[]> {
  const u = new URLSearchParams({ action: 'query', format: 'json', generator: 'search', gsrsearch: q, gsrnamespace: '6', gsrlimit: '50',
    prop: 'imageinfo|coordinates', colimit: '50', iiprop: 'url|size|mime|extmetadata', iiurlwidth: '1600', iiextmetadatafilter: 'LicenseShortName|Artist' })
  const r = await fetchWait(`https://commons.wikimedia.org/w/api.php?${u}`)
  if (!r.ok) return []
  const j = await r.json() as { query?: { pages?: Record<string, { title: string; coordinates?: { lat: number; lon: number }[]; imageinfo?: { thumburl?: string; url: string; width: number; height: number; mime: string; extmetadata?: Record<string, { value: string }> }[] }> } }
  return Object.values(j.query?.pages ?? {}).flatMap((p) => {
    const i = p.imageinfo?.[0]
    if (!i || !/jpeg|png/.test(i.mime) || Math.min(i.width, i.height) < MIN_PX) return []
    const c = p.coordinates?.[0]
    return [{ title: p.title.replace(/^File:/, ''), url: i.thumburl ?? i.url, w: i.width, h: i.height, licence: i.extmetadata?.LicenseShortName?.value ?? '?',
      author: (i.extmetadata?.Artist?.value ?? '').replace(/<[^>]+>/g, '').trim().slice(0, 80), d: c ? Math.hypot((c.lon - lon) * 73287, (c.lat - lat) * 111320) : Infinity }]
  })
}

let looked = 0, gained = 0
for (const slug of readdirSync(DIR).sort()) {
  if (ONLY && !ONLY.includes(slug)) continue
  const dir = resolve(DIR, slug), aboutP = resolve(dir, 'about.md')
  if (!existsSync(aboutP)) continue
  const have = readdirSync(dir).filter((f) => /\.(jpe?g|png|webp)$/i.test(f))
  if (TEXT && !ANYWHERE && !/Versailles/.test(readFileSync(aboutP, 'utf8'))) continue
  if (REJECTED ? !have.length || !have.every((f) => rejected[slug]?.includes(f)) : have.length && !FORCE) continue
  const about = readFileSync(aboutP, 'utf8')
  const loc = about.match(/Location: .*?\((-?[\d.]+), (-?[\d.]+)\)/)
  if (!loc) continue
  const name = about.match(/^# (.+)/)?.[1] ?? slug
  const artist = about.match(/- Sculptor: ([^,\n]+)/)?.[1] ?? ''
  const keys = new Set([...words(name), ...(artist ? words(artist.split(/[;&]/)[0]).slice(-1) : [])])
  looked++
  if (!keys.size) continue
  const cat = REJECTED ? about.match(/Images, from Category:([^\n:]+?)(?: and a geotagged search)?:\n/)?.[1] : undefined
  const fresh = (p: Pic): boolean => !NOT_THE_WORK.test(p.title) && !about.includes(`"${p.title}"`)
  // (a category's photos are the work's own; spread through it, largest first within each quarter, as paris-statues.ts does)
  // (the category is often the PERSON's or the PLACE's, not the work's — Chopin's scores, the Trocadéro from the Eiffel Tower — so a
  //  photo must name the work, and say it is a statue or be geotagged at it)
  const JUNK = /btv1b|litograf|lithograph|masque|tarentelle|score|partition|manuscri|letter|lettre|\bavenue\b|\brue\b|arr[êe]t|\bbus\b|bo[îi]te|\bmetro\b|station/i
  const MONUMENT = /statue|monument|buste|bust|sculpt|bronze|marbre|marble|memorial|m[ée]morial|stele|st[èe]le|fontaine|fountain/i
  const fromCat = cat ? (await inCategory(cat, Number(loc[1]), Number(loc[2]))).filter((p) => fresh(p) && words(p.title).some((w) => keys.has(w))
    // (and is geotagged near it: untagged category photos turned out to be the same man's bust in Opio, London or Quito)
    && p.d < CAT_GEO_M && !JUNK.test(p.title)) : []
  const step = Math.max(1, Math.floor(fromCat.length / MAX_PICS))
  // (--text: the title holds the whole name, and the sculptor's surname too when the name is a single word — the park has
  //  several Bacchus and Faunes)
  const surname = artist ? norm(artist.split(/[;&]/)[0]).split(' ').pop() ?? '' : ''
  const textPics = TEXT ? (await byText(`${name} ${/Versailles/.test(about) ? 'Versailles' : surname}`, Number(loc[1]), Number(loc[2])))
    .filter((p) => fresh(p) && !JUNK.test(p.title) && ` ${norm(p.title)} `.includes(` ${norm(name)} `)
      // (no distance test: many park statues are copies, and the photos of the originals, in the Louvre ("MR …"), are as good)
      && !PAINTING.test(p.title)
      // (outside Versailles a work has casts elsewhere: geotagged near it, or untagged with Paris in the title)
      && (/Versailles/.test(about) || p.d < ANYWHERE_GEO_M || (p.d === Infinity && /paris/.test(norm(p.title))))
      && (words(name).length >= 2 || (surname.length > 2 && norm(p.title).includes(surname))
        || (norm(name).length >= 6 && !COMMON_SUBJECT.test(norm(name)) && /versailles|\bmr \d/.test(norm(p.title)))))
    .slice(0, MAX_PICS) : []
  if (TEXT && !textPics.length) continue
  const pics = TEXT ? textPics : fromCat.length ? fromCat.filter((_, i) => i % step === 0).slice(0, MAX_PICS)
    // (a second look after rejections wants the title to say it is the work, not the avenue named after the same man)
    : (await near(Number(loc[1]), Number(loc[2]))).filter((p) => fresh(p) && words(p.title).some((w) => keys.has(w)) && (!REJECTED || (MONUMENT.test(p.title) && !JUNK.test(p.title)))).sort((a, b) => a.d - b.d).slice(0, MAX_PICS)
  if (!pics.length) continue
  console.log(`${pics.length} ${slug}: ${pics.map((p) => `${p.title} (${p.d.toFixed(0)} m)`).join(' | ').slice(0, 220)}`)
  if (DRY) { gained++; continue }
  const used: string[] = []
  const first = REJECTED || FORCE ? Math.max(0, ...have.map((f) => Number(f.match(/^(\d+)\./)?.[1] ?? 0))) : 0
  let k = first
  for (const p of pics) {
    const file = `${++k}.${/png/i.test(p.url) ? 'png' : 'jpg'}`
    const r = await fetchWait(p.url)
    if (!r.ok) { k--; continue }
    writeFileSync(resolve(dir, file), Buffer.from(await r.arrayBuffer()))
    used.push(`  - \`${file}\`: "${p.title}" (Wikimedia Commons), ${p.licence}${p.author ? `, ${p.author}` : ''}`)
  }
  if (k === first) continue
  gained++
  if (REJECTED || (FORCE && have.length)) {
    // (after the old, rejected ones: their lines stay, so the review page's rejections still name the right files)
    const m = about.match(/- Images, from[^\n]*\n(?:  - [^\n]*\n)*/)
    const add = `  - (added ${new Date().toISOString().slice(0, 10)}, ${TEXT ? 'Commons title search, --force' : cat ? `more of Category:${cat}` : `Commons geosearch within ${RADIUS} m`}, the earlier photos ${FORCE ? 'gave a wrong model' : 'all rejected in review'})\n${used.join('\n')}\n`
    writeFileSync(aboutP, m ? about.replace(m[0], m[0] + add) : about.replace(/\n\n\*\*Model prompt/, `\n- Images:\n${add}\n**Model prompt`))
    continue
  }
  const block = TEXT ? `- Images, from a Commons title search for the work's name (tools/statue-photo-geosearch.ts --text):\n${used.join('\n')}\n`
    : `- Images, from a Commons geosearch within ${RADIUS} m of the work (title shares a word with its name or sculptor; tools/statue-photo-geosearch.ts):\n${used.join('\n')}\n`
  writeFileSync(aboutP, /- Images, from[^\n]*\n(?:  - [^\n]*\n)*/.test(about) ? about.replace(/- Images, from[^\n]*\n(?:  - [^\n]*\n)*/, block) : about.replace(/\n\n\*\*Model prompt/, `\n${block}\n**Model prompt`))
}
console.log(`${looked} folders with no photos looked at; ${gained} ${DRY ? 'would gain' : 'gained'} photos`)
