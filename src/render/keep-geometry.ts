/**
 * Whether a placed model keeps a CPU copy of its vertices once they are on the GPU (src/tier.ts `keepGeometry`, BUGS.md #242).
 * Only picking reads them — `__pick` and the probes in tools/ — and a context restore re-uploads from them, so the desktop
 * (which restores lost contexts) keeps them; a phone, where the landmarks' copies alone were ~70 MB of the JS heap, drops them.
 * Landmarks, and the library models — trees, plants, vases (docs/MAP-MEMORY.md) — all go by this.
 */
let KEEP_GEOMETRY = true
export function setKeepGeometry(keep: boolean): void { KEEP_GEOMETRY = keep }
export function keepGeometry(): boolean { return KEEP_GEOMETRY }
