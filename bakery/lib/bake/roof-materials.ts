

/** a roof code's colour, where it says one material: tiles, slate, zinc, concrete (flat) */
export function roofKind(code: string | undefined): 'tile' | 'slate' | 'zinc' | 'concrete' | undefined {
  const c = (code ?? '').replace(/0/g, '')
  if (c.length !== 1 && !(c.length === 2 && c[0] === c[1])) return undefined
  return ({ 1: 'tile', 2: 'slate', 3: 'zinc', 4: 'concrete' } as Record<string, 'tile' | 'slate' | 'zinc' | 'concrete'>)[c[0]]
}

/** the roof colours a known roof material gives a pitched roof (a flat one keeps its style's); tune here */
export const ROOF_RGB: Record<'tile' | 'slate' | 'zinc', [number, number, number]> = {
  tile: [0.6, 0.32, 0.23], slate: [0.27, 0.29, 0.33], zinc: [0.56, 0.59, 0.61],
}
