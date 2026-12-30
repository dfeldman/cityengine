/**
 * A typeface, as a CSS font stack the browser resolves at run time.
 *
 * Deliberately NOT a file path: the flat path renders text with the machine's own font engine, so the same
 * recipe works on any machine that has anything like the face asked for, and the last entry of every stack is
 * a generic that always resolves. (The extruded path still needs absolute paths — Blender has no font
 * fallback — which is why tools/signgen/signs.json keeps its own table.)
 */
export const FACES = {
  /** a classical roman capital: NEIMAN MARCUS, a bank, a museum */
  roman: '"Times New Roman", Times, Georgia, serif',
  /** an engraved, slightly flared capital, cut into stone: SAKS FIFTH AVENUE, an old bank's lintel */
  engraved: 'Copperplate, "Copperplate Gothic Light", "Academy Engraved LET", serif',
  /** a high-contrast didone: a fashion house, a 1920s hotel */
  didone: 'Didot, "Bodoni 72", "Playfair Display", Georgia, serif',
  /** a geometric grotesque: a modern civic building, an airport */
  grotesque: 'Futura, "Century Gothic", "Avenir Next", "Helvetica Neue", sans-serif',
  /** a CONDENSED grotesque: a stadium, a cinema, anything that has to fit a long name on a short wall */
  condensed: '"DIN Condensed", "Arial Narrow", "Helvetica Neue Condensed", "Haettenschweiler", sans-serif',
  /** a heavy sans that fills its line: CHASE CENTER, a supermarket, a 1970s office block */
  block: 'Impact, "Arial Black", "Helvetica Neue", sans-serif',
  /** a slab: a railway company, a warehouse, an industrial name */
  slab: 'Rockwell, "American Typewriter", "Roboto Slab", Georgia, serif',
  /** a formal SCRIPT: macy's, a hotel's signature, a neon in cursive */
  script: '"Snell Roundhand", "Savoye LET", "Apple Chancery", "Brush Script MT", cursive',
  /** a painted brush script: a diner, a soda sign, a 1950s motel */
  brush: '"Brush Script MT", "Bradley Hand", "Snell Roundhand", cursive',
} as const
