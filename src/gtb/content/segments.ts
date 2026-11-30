/**
 * GTB segments: Strava-style timed stretches of central Paris (the bike game's street races). Par is the "local
 * legend's" time: ~(straight metres × 1.3) / 7.5 m/s, nudged by hand for hills. Pure data.
 */
export interface SegmentDef {
  id: string
  name: string
  start: { lat: number; lon: number }
  end: { lat: number; lon: number }
  /** the legend's time, seconds */
  par: number
  flavour: string
  legend: string
}

export const SEGMENTS: SegmentDef[] = [
  { id: 'grands-augustins', name: 'Quai des Grands-Augustins Time Trial', start: { lat: 48.8537, lon: 2.3456 }, end: { lat: 48.8567, lon: 2.3397 }, par: 94, legend: 'Pépé Chaingang', flavour: 'Booksellers, tourists, and a pigeon who has never once yielded.' },
  { id: 'rivoli', name: 'The Rivoli Drag', start: { lat: 48.8654, lon: 2.3216 }, end: { lat: 48.8582, lon: 2.3470 }, par: 350, legend: 'Mireille Dérailleur', flavour: 'Two kilometres of arcades, buses and bike lane. Do not look at the shop windows.' },
  { id: 'montmartre', name: 'Montmartre Wall (the bit before the stairs)', start: { lat: 48.8836, lon: 2.3325 }, end: { lat: 48.8846, lon: 2.3392 }, par: 110, legend: 'Le Petit Pantani', flavour: 'Rue Lepic is only 6% on paper. Your legs disagree with paper.' },
  { id: 'bastille', name: 'Bastille Roundabout of Doom', start: { lat: 48.8590, lon: 2.3668 }, end: { lat: 48.8470, lon: 2.3740 }, par: 248, legend: 'Gaston Freinage', flavour: 'Down Beaumarchais, round the column, out the other side. Nobody has a priority.' },
  { id: 'champs', name: 'Champs-Élysées Sprint (Tour de France Finish, Rehearsal)', start: { lat: 48.8656, lon: 2.3212 }, end: { lat: 48.8728, lon: 2.2985 }, par: 319, legend: 'Bernard Maillot-Jaune', flavour: 'Cobbles, a slight climb, and a very large arch glaring at you.' },
  { id: 'valmy', name: 'Canal Saint-Martin Towpath Tempo', start: { lat: 48.8690, lon: 2.3640 }, end: { lat: 48.8800, lon: 2.3665 }, par: 214, legend: 'Zazie Écluse', flavour: 'Hipsters, picnics and locks. Overtake with a polite ring.' },
  { id: 'cours-la-reine', name: 'Cours la Reine Cruise Control', start: { lat: 48.8640, lon: 2.3190 }, end: { lat: 48.8644, lon: 2.3010 }, par: 228, legend: 'Madame Vélocité', flavour: 'Flat, shaded, and perfect for pretending you trained.' },
  { id: 'saint-germain', name: 'Boulevard Saint-Germain Slalom (of Tourists)', start: { lat: 48.8505, lon: 2.3470 }, end: { lat: 48.8550, lon: 2.3255 }, par: 285, legend: 'Jean-Paul Sartre-Pédale', flavour: 'Cafés on both sides, existential dread in the middle.' },
  { id: 'trocadero', name: 'Trocadéro to Champ-de-Mars Gawp-Through', start: { lat: 48.8626, lon: 2.2875 }, end: { lat: 48.8555, lon: 2.2985 }, par: 195, legend: 'Kevin Selfie-Stick', flavour: 'Across the bridge, under the tower. Phones will appear in front of you.' },
  { id: 'soufflot', name: 'Rue Soufflot: Panthéon of Pain', start: { lat: 48.8469, lon: 2.3395 }, end: { lat: 48.8462, lon: 2.3464 }, par: 88, legend: 'Victor Hugo Boss', flavour: 'Uphill to the great men. Short, rude, and slightly cobbled.' },
]
