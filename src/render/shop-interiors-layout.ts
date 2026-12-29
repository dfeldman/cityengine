/**
 * SHOP INTERIORS: the contract between the painter (tools/shop-interiors/render.ts) and the facade shader
 * (render/shop-interiors.ts, facade-material.ts SHOP_IM).
 *
 * Each trade is two layers of a texture array. The ROOM layer is a pre-projected box: the room seen from a point
 * K⁻¹ room-depths in front of its shopfront, so a point p of the box (x, y in −1..1 across its width and height,
 * z 0..1 into its depth) is at image 0.5 + 0.5 · p.xy / (1 + K · p.z). The shader intersects the eye ray with the
 * same box and reads that one texel: one fetch, exact for the walls, floor and ceiling (props inside are as seen
 * from the shopfront's middle). The FRONT layer is a cut-out at MID_D metres in (the counter, the display, the
 * front tables), orthographic and alpha, so the nearest things slide against the room as the rider passes.
 *
 * One sheet per region, LAYER_PX cells, SHEET_COLS a row: trade i's room is cell 2i, its front 2i + 1.
 */

/** the room, metres: across the shopfront, floor to ceiling, front to back */
export const ROOM_W = 5.0
export const ROOM_H = 3.4
export const ROOM_D = 6.0
/** the painter's eye: K room-depths' reciprocal in front of the glass (K 1.4: the back wall fills 42% of the cell) */
export const ROOM_K = 1.4
/** the front cut-out's plane, metres behind the glass, and how high it reaches (its layer spans 0..MID_H) */
export const MID_D = 1.1
export const MID_H = ROOM_H
/** texels a side, and cells a row of the sheet */
export const LAYER_PX = 512
export const SHEET_COLS = 8

export type ShopRegion = 'paris' | 'sf'

/** each region's trades, in layer order; the shader takes the index (0..23) */
export const TRADES: Record<ShopRegion, readonly string[]> = {
  paris: ['boutique', 'boulangerie', 'patisserie', 'cafe', 'bistrot', 'restaurant', 'asian', 'tabac', 'pharmacie', 'opticien',
    'epicerie', 'fleuriste', 'librairie', 'mode', 'galerie', 'cafe-zinc', 'salon-the', 'coffee-shop', 'caviste', 'office', 'hall-lobby', 'hall-mall', 'home-cuisine', 'home-salon', 'home-chambre'],
  sf: ['boutique', 'coffee', 'diner', 'taqueria', 'chinese', 'pizza', 'corner', 'pharmacy', 'laundromat', 'bakery', 'bar', 'books',
    'gallery', 'coffee-mod', 'smoke', 'optician', 'liquor', 'office', 'hall-lobby', 'hall-mall', 'home-kitchen', 'home-living', 'home-bedroom'],
}

/** trades from here on are flats, not shops: no sign ever names one, and the shader lights and curtains them as homes */
/** the office room, for the odd lit office pane upstairs (and agencies, banks at street level) */
export const OFFICE: Record<ShopRegion, number> = { paris: TRADES.paris.indexOf('office'), sf: TRADES.sf.indexOf('office') }
/** the two halls (lobby, then mall), behind a tall glazed ground storey; never drawn by the shopfront odds (weight 0) */
export const HALL: Record<ShopRegion, number> = { paris: TRADES.paris.indexOf('hall-lobby'), sf: TRADES.sf.indexOf('hall-lobby') }
/** a hall's box, metres (tools/shop-interiors/halls.ts builds in these) */
export const HALL_W = 12, HALL_H = 8.5, HALL_D = 15
export const HOME0: Record<ShopRegion, number> = { paris: TRADES.paris.indexOf('home-cuisine'), sf: TRADES.sf.indexOf('home-kitchen') }

/**
 * How often each trade turns up behind a shopfront nobody named (weights, the same order as TRADES; office 3, the halls 0). Paris's ground floors
 * are mostly food and fashion; a third of San Francisco's are cafés and restaurants.
 */
export const TRADE_MIX: Record<ShopRegion, readonly number[]> = {
  // …the last three a flat at street level now and then (kitchen, salon, bedroom: about 1 in 9)
  paris: [10, 6, 3, 4, 7, 6, 4, 3, 3, 2, 4, 2, 2, 8, 3, 4, 2, 3, 3, 3, 0, 0, 3, 4, 2],
  // most of San Francisco's ground-floor windows are people's flats (kitchen, living room, bedroom: about 3 in 5)
  sf: [10, 5, 3, 4, 4, 3, 5, 2, 2, 2, 3, 2, 2, 4, 2, 1, 4, 3, 0, 0, 26, 32, 14],
}

/** a trade that comes in several rooms: a named shop picks one by its name, so it keeps it */
const VARIANTS: Record<ShopRegion, Record<string, string[]>> = {
  paris: { cafe: ['cafe', 'cafe-zinc', 'salon-the'] },
  sf: { coffee: ['coffee', 'coffee-mod'] },
}

/**
 * A shop's trade from its name (a real sign, or an invented one: shopnames.ts) or its OSM tag, if the bake kept one.
 * Word stems, first match wins; −1 when nothing says (the shader then picks from TRADE_MIX).
 */
const WORDS: Record<ShopRegion, [RegExp, string][]> = {
  paris: [
    [/boulang|bakery|\bpain\b|fournil|baguette|^paul$/i, 'boulangerie'], [/p[âa]tiss|chocolat|macaron|confis|pastry|confectionery/i, 'patisserie'],
    [/bar[- ]tabac|\bzinc\b/i, 'cafe-zinc'], [/\btabac\b|tobacco|newsagent|\bpmu\b|\bpresse\b|maison de la presse/i, 'tabac'],
    [/pharma|chemist/i, 'pharmacie'], [/opti(que|cien|cian)|lunet|krys|afflelou/i, 'opticien'],
    [/coffee|espresso|torr[ée]fact|roaster|\bbarista/i, 'coffee-shop'], [/cavist|\bcaves?\b|\bvins?\b|\bwine\b|nicolas|alcohol|spirits|whisk|champagne/i, 'caviste'],
    [/fleuris|\bfleurs?\b|florist/i, 'fleuriste'], [/salon de th|\btea\b|\bth[ée]\b/i, 'salon-the'], [/galer|galler|antiq/i, 'galerie'],
    [/librair|\blivres?\b|\bbooks?\b|bouquin|papeter|stationery/i, 'librairie'],
    [/sushi|japon|ramen|\bpho\b|chinois|chinese|\bthai\b|vi[eê]t|\bwok\b|asia|cor[ée]e|korea|noodle|japanese|vietnamese/i, 'asian'],
    [/[ée]picer|fromag|primeur|boucher|traiteur|\bdeli\b|cheese|butcher|greengrocer|supermarket|convenience|franprix|monop|carrefour/i, 'epicerie'],
    [/caf[ée]|\bbar\b|\bpub\b/i, 'cafe'], [/bistr|brasser|cr[êe]per|bouillon/i, 'bistrot'],
    [/restaurant|pizz|trattoria|cuisine|\btable\b|gastro|grill|fast_food|burger/i, 'restaurant'],
    [/agence|immobili|\bbanque\b|assurance|cabinet|notaire|avocat|bureau|estate_agent|\bbank\b|insurance|office/i, 'office'],
    [/\bmode\b|chaussure|boutique|clothes|shoes|fashion|bijou|jewel|maroquin|\bbags?\b|horlog|watch/i, 'mode'],
  ],
  sf: [
    [/coffee|caf[ée]|espresso|roast|\btea\b|boba/i, 'coffee'], [/diner|breakfast|pancake|grill|burger|fast_food/i, 'diner'],
    [/taco|taquer|burrito|mexic|cantina/i, 'taqueria'], [/dim sum|chinese|\bwok\b|noodle|dumpling|asian|sushi|\bthai\b|\bpho\b|ramen|japanese|vietnamese|korean/i, 'chinese'],
    [/pizz/i, 'pizza'], [/pharm|\bdrugs?\b|chemist|\brx\b/i, 'pharmacy'],
    [/liquor|\bwine\b|spirits|alcohol|bottle shop|beverage/i, 'liquor'], [/market|grocery|\bdeli\b|convenience|corner|\bmart\b|supermarket/i, 'corner'], [/laund|washeteria|\bwash\b|cleaners|dry_cleaning/i, 'laundromat'],
    [/baker|bagel|donut|pastry|patisserie|confectionery/i, 'bakery'], [/\bbar\b|\bpub\b|tavern|saloon|brew|lounge/i, 'bar'],
    [/\bbooks?\b|comic|records|stationery/i, 'books'], [/galler|art space|\bart\b|antiq/i, 'gallery'],
    [/smoke|tobacco|\bvape\b|cigar|head shop/i, 'smoke'], [/optic|eyewear|vision|optometr|spectacle/i, 'optician'],
    [/realty|real estate|\bbank\b|insurance|\blaw\b|attorney|accountant|\btax\b|estate_agent|office|credit union/i, 'office'],
    [/restaurant|kitchen|bistro|cuisine/i, 'diner'], [/outfitter|shoes|jewel|clothes|boutique|fashion/i, 'boutique'],
  ],
}

export function tradeOf(region: ShopRegion, name: string, tag = ''): number {
  const list = TRADES[region]
  for (const s of [tag, name]) {
    if (!s) continue
    for (const [re, t] of WORDS[region]) {
      if (!re.test(s)) continue
      const v = VARIANTS[region][t]
      if (!v) return list.indexOf(t)
      let h = 0
      for (const ch of name) h = (h * 31 + ch.charCodeAt(0)) | 0
      return list.indexOf(v[Math.abs(h) % v.length])
    }
  }
  return -1
}

/** the sheet cell of trade t's room (front = +1) */
export function cellOf(t: number, front: boolean): { col: number; row: number } {
  const i = 2 * t + (front ? 1 : 0)
  return { col: i % SHEET_COLS, row: Math.floor(i / SHEET_COLS) }
}
