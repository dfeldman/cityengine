import type { BikeDef } from '../api.ts'

export const STARTER_BIKE = 'jm-peugeot'

export const BIKES: BikeDef[] = [
  { id: 'jm-peugeot', name: "JM's Old Peugeot", blurb: 'Seven years in a Belgian commune and it still rides true. Smells of regret and chain oil.', speed: 1.0, frame: '#c9b27c', accent: '#2b4a8c', value: 120, rarity: 0, heat: 0 },
  { id: 'velib', name: "Vélib'", blurb: 'Green, heavy, and legally the property of the city. Pedal harder; the bike is not on your side.', speed: 0.85, frame: '#3fae4a', accent: '#d8d8d8', value: 60, rarity: 10, heat: 1 },
  { id: 'rusty-peugeot', name: 'Rusty Peugeot', blurb: 'Abandoned since 1994. The rust is structural now.', speed: 0.78, frame: '#8a5a3a', accent: '#5a3a24', value: 25, rarity: 6, heat: 1 },
  { id: 'carbon-pinarellooo', name: 'Pinarellooo Carbonissimo', blurb: 'Costs more than Gérard\'s shop. Weighs less than its own lock. Owner is a dentist.', speed: 1.3, frame: '#1a1a22', accent: '#e8203c', value: 3000, rarity: 2, heat: 2 },
  { id: 'cargo-bike', name: 'Cargo Bike', blurb: 'Child seat included, child not included. Steers like a sofa.', speed: 0.8, frame: '#e0a43a', accent: '#6b3d1a', value: 400, rarity: 4, heat: 1 },
  { id: 'fixie', name: 'Fixie Hipster Special', blurb: 'No brakes, no gears, no regrets. Comes with a beard attached (not really).', speed: 1.1, frame: '#f2ece0', accent: '#ff5a8a', value: 350, rarity: 5, heat: 1 },
  { id: 'tandem', name: 'Tandem', blurb: 'Rides solo, sadly. The back seat judges you.', speed: 0.9, frame: '#d94f4f', accent: '#f2d34a', value: 500, rarity: 2, heat: 1 },
  { id: 'golden-velib', name: 'The Golden Vélib\'', blurb: 'Solid-ish gold paint. Brigitte wants it, the city wants it, your calves want it.', speed: 1.5, frame: '#f5c518', accent: '#fff2a8', value: 3000, rarity: 0, heat: 4 },
  { id: 'brompton', name: 'Brompton-ish Folder', blurb: 'Folds neatly. Also folds under pressure, just like its owner.', speed: 0.95, frame: '#2f6fd0', accent: '#e8e8e8', value: 900, rarity: 3, heat: 1 },
  { id: 'penny-farthing', name: 'Penny-Farthing', blurb: '1880s technology, 2020s attitude. The fall is a long way down.', speed: 0.9, frame: '#7a3b1e', accent: '#d8b45a', value: 700, rarity: 1, heat: 1 },
  { id: 'bakery-bike', name: 'Bakery Delivery Bike', blurb: 'Smells of fresh bread. Every pigeon in Paris is now your enemy.', speed: 0.85, frame: '#e9d8b0', accent: '#b5651d', value: 180, rarity: 4, heat: 1 },
  { id: 'bmx-streamers', name: "Kid's BMX with Streamers", blurb: 'Plastic tassels add +0 speed and +100 dignity loss. Stolen from a seven-year-old, who stares.', speed: 0.95, frame: '#ff6a3d', accent: '#35c8ff', value: 40, rarity: 4, heat: 2 },
  { id: 'omafiets', name: 'Dutch Omafiets', blurb: 'Upright, unhurried, unbothered. Has a basket, a bell and opinions about your posture.', speed: 0.75, frame: '#1f1f1f', accent: '#b0402f', value: 220, rarity: 4, heat: 1 },
  { id: 'e-bike', name: 'E-Bike "Basically Cheating"', blurb: 'The motor does the work, you take the credit. Purists are tutting audibly.', speed: 1.25, frame: '#3a3f4a', accent: '#6cf0a8', value: 1800, rarity: 3, heat: 2 },
  { id: 'recumbent', name: 'Recumbent', blurb: 'Ride lying down at knee-height to every lorry. Very comfortable, very brave.', speed: 1.05, frame: '#6a3aa8', accent: '#f0e84a', value: 1200, rarity: 1, heat: 1 },
  { id: 'gravel-bike', name: 'Gravel Bike (from a Belgian commune)', blurb: 'Smells of damp wool and communal porridge. JM misses it terribly.', speed: 1.15, frame: '#7a8a5a', accent: '#c8a060', value: 1100, rarity: 2, heat: 1 },
  { id: 'yellow-jersey-bike', name: "The Leader's Yellow Bike", blurb: 'Borrowed from a Tour leader mid-stage. He is somewhere behind, shouting in three languages.', speed: 1.4, frame: '#ffd817', accent: '#111111', value: 2800, rarity: 1, heat: 3 },
  { id: 'padlock-art-bike', name: 'Padlock Art Bike', blurb: 'Covered in love padlocks from the bridge. Weighs a tonne, clanks like a prisoner.', speed: 0.75, frame: '#b0b8c0', accent: '#e83a6a', value: 90, rarity: 2, heat: 2 },
  { id: 'tourist-rental', name: 'Tourist Rental "Fat Tire"', blurb: 'Bright basket, map in a plastic sleeve, and a bell that only plays La Marseillaise.', speed: 0.9, frame: '#e84a8a', accent: '#ffe66a', value: 150, rarity: 6, heat: 1 },
]
