/** The métro stations of Paris that signs point the way to: select ones, not all. */
export interface Station { name: string; line: 'ferry' | 'metro'; lat: number; lon: number }

export const PARIS_STATIONS: Station[] = [
  { name: 'Châtelet', line: 'metro', lat: 48.85840, lon: 2.34750 },
  { name: 'Concorde', line: 'metro', lat: 48.86560, lon: 2.32120 },
  { name: 'Charles de Gaulle – Étoile', line: 'metro', lat: 48.87380, lon: 2.29500 },
  { name: 'Trocadéro', line: 'metro', lat: 48.86310, lon: 2.28700 },
  { name: 'Bir-Hakeim (Tour Eiffel)', line: 'metro', lat: 48.85390, lon: 2.28940 },
  { name: 'Opéra', line: 'metro', lat: 48.87110, lon: 2.33160 },
  { name: 'Gare du Nord', line: 'metro', lat: 48.88090, lon: 2.35530 },
  { name: 'Anvers (Sacré-Cœur)', line: 'metro', lat: 48.88280, lon: 2.34410 },
  { name: 'République', line: 'metro', lat: 48.86750, lon: 2.36370 },
  { name: 'Bastille', line: 'metro', lat: 48.85310, lon: 2.36910 },
  { name: 'Nation', line: 'metro', lat: 48.84830, lon: 2.39580 },
  { name: 'Gare de Lyon', line: 'metro', lat: 48.84430, lon: 2.37400 },
  { name: "Place d'Italie", line: 'metro', lat: 48.83100, lon: 2.35550 },
  { name: 'Montparnasse – Bienvenüe', line: 'metro', lat: 48.84290, lon: 2.32120 },
  { name: 'Porte Maillot (Bois de Boulogne)', line: 'metro', lat: 48.87800, lon: 2.28250 },
]
