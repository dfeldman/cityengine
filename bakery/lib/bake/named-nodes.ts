/** Which points of OpenStreetMap go from `city` to the step named-places: anything with a name that could be a shop or a sight. */
export interface NamedNode { id: number; lat: number; lon: number; tags: Record<string, string> }

export const isNamedPlace = (n: NamedNode): boolean => !!n.tags.name && !!(n.tags.shop || (n.tags.amenity ?? n.tags.tourism))
