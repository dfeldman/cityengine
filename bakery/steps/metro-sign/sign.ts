/** The word on the Guimard métro entrances: "MÉTROPOLITAIN" in dark Art Nouveau capitals on the amber enamel panel between the two lamp stems. */
import { drawGuimardWord } from './guimard-lettering.ts'

/** the picture's size */
export const W = 1024, H = 200

/**
 * The lettering: drawn letter by letter as paths in Guimard's manner (guimard-lettering.ts) — no font file.
 * Dark green on pale amber, in a pill with transparent corners so the oval rim of the model shows round it.
 */
export function drawSign(ctx: CanvasRenderingContext2D, W: number, H: number): void {
  ctx.clearRect(0, 0, W, H)
  const r = H / 2 - 3
  ctx.beginPath()
  ctx.moveTo(r + 3, 3); ctx.lineTo(W - r - 3, 3); ctx.arc(W - r - 3, H / 2, r, -Math.PI / 2, Math.PI / 2)
  ctx.lineTo(r + 3, H - 3); ctx.arc(r + 3, H / 2, r, Math.PI / 2, Math.PI * 1.5); ctx.closePath()
  ctx.fillStyle = '#e6d48a'
  ctx.fill()
  drawGuimardWord(ctx, 'METROPOLITAIN', r * 0.7, H * 0.12, W - r * 1.4, H * 0.76, '#1f4a3a')
}
