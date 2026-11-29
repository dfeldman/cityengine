/**
 * Named places for Grand Theft Bicycle. Every one is snapped to the nearest rideable street at runtime, so a
 * lat/lon on a building or in a square is fine. paris-centre's origin is 48.8605, 2.332 (the Louvre); the baked
 * box runs from La Défense in the west to about Nation in the east.
 *
 * Content files may add their own places inline as {lat, lon}; put any place used by two files here.
 */
import type { LatLon } from '../api.ts'

export const PLACES: Record<string, LatLon & { name: string }> = {
  // the story's homes
  start: { name: 'Gare du Nord', lat: 48.8809, lon: 2.3553 },
  gerardShop: { name: "Gérard Pièces & Rêves (Marais)", lat: 48.8576, lon: 2.3606 },
  fromagerie: { name: 'Fromagerie Brigitte (Saint-Germain)', lat: 48.8530, lon: 2.3330 },
  commissariat: { name: 'Brigade Anti-Cycliste HQ (Île de la Cité)', lat: 48.8545, lon: 2.3470 },
  zoeSpot: { name: 'Canal Saint-Martin', lat: 48.8710, lon: 2.3655 },
  paxHQ: { name: 'Trottinette.ai Campus (La Défense)', lat: 48.8920, lon: 2.2380 },
  mimeCorner: { name: 'Place du Tertre (Montmartre)', lat: 48.8865, lon: 2.3408 },
  josetteFlat: { name: "Mamie Josette's (Belleville)", lat: 48.8722, lon: 2.3770 },
  kevinSpot: { name: 'Trocadéro', lat: 48.8626, lon: 2.2875 },
  docAlley: { name: 'Pharmacie Dopage (Pigalle)', lat: 48.8822, lon: 2.3372 },

  // landmarks
  hotelDeVille: { name: 'Hôtel de Ville', lat: 48.8565, lon: 2.3518 },
  notreDame: { name: 'Notre-Dame', lat: 48.8530, lon: 2.3499 },
  louvre: { name: 'Louvre', lat: 48.8611, lon: 2.3358 },
  concorde: { name: 'Place de la Concorde', lat: 48.8656, lon: 2.3212 },
  arc: { name: 'Arc de Triomphe', lat: 48.8738, lon: 2.2950 },
  /** the top of the Champs by the Arc (the 'arc' point snaps into the Étoile tunnel) */
  etoile: { name: 'Arc de Triomphe (top of the Champs)', lat: 48.8728, lon: 2.2985 },
  madeleine: { name: 'La Madeleine', lat: 48.8700, lon: 2.3245 },
  parcMonceau: { name: 'Parc Monceau', lat: 48.8796, lon: 2.3088 },
  champs: { name: 'Champs-Élysées', lat: 48.8698, lon: 2.3078 },
  eiffel: { name: 'Eiffel Tower', lat: 48.8584, lon: 2.2945 },
  invalides: { name: 'Les Invalides', lat: 48.8567, lon: 2.3125 },
  bastille: { name: 'Bastille', lat: 48.8532, lon: 2.3692 },
  republique: { name: 'République', lat: 48.8674, lon: 2.3637 },
  opera: { name: 'Opéra Garnier', lat: 48.8720, lon: 2.3316 },
  pantheon: { name: 'Panthéon', lat: 48.8462, lon: 2.3464 },
  luxembourg: { name: 'Jardin du Luxembourg', lat: 48.8462, lon: 2.3372 },
  montparnasse: { name: 'Tour Montparnasse', lat: 48.8421, lon: 2.3219 },
  sacreCoeur: { name: 'Sacré-Cœur', lat: 48.8867, lon: 2.3431 },
  pompidou: { name: 'Centre Pompidou', lat: 48.8606, lon: 2.3522 },
  halles: { name: 'Les Halles', lat: 48.8625, lon: 2.3470 },
  orsay: { name: "Musée d'Orsay", lat: 48.8600, lon: 2.3266 },
  grandeArche: { name: 'Grande Arche', lat: 48.8926, lon: 2.2361 },
  gareDeLyon: { name: 'Gare de Lyon', lat: 48.8443, lon: 2.3743 },
  placeVosges: { name: 'Place des Vosges', lat: 48.8556, lon: 2.3655 },
  moulinRouge: { name: 'Moulin Rouge', lat: 48.8841, lon: 2.3322 },
  pontNeuf: { name: 'Pont Neuf', lat: 48.8572, lon: 2.3413 },
  stMichel: { name: 'Saint-Michel', lat: 48.8534, lon: 2.3441 },

  // paint shops (lose the heat) and safehouses
  paintBatignolles: { name: 'Repeindre & Rouler — Batignolles', lat: 48.8832, lon: 2.3212 },
  paintBastille: { name: 'Repeindre & Rouler — Bastille', lat: 48.8510, lon: 2.3730 },
  paintGrenelle: { name: 'Repeindre & Rouler — Grenelle', lat: 48.8505, lon: 2.2930 },
  paintMontparnasse: { name: 'Repeindre & Rouler — Montparnasse', lat: 48.8395, lon: 2.3300 },
  // shops
  bellNation: { name: 'Bell-Nation (Rue de Rivoli)', lat: 48.8590, lon: 2.3460 },
}
