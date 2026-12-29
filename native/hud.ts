// Minimal native HUD on Babylon GUI (no DOM): speed, trip distance, fps, a toast line,
// and left/right steer zones for touch. Sizes are tunable constants.
declare const BABYLON: any

export const HUD = {
  speedFont: 40,     // px, speed readout
  smallFont: 15,     // px, secondary lines
  margin: 14,        // px from screen edge
  steerZone: 0.33,   // fraction of screen width on each side that steers when held
  idealWidth: 420,   // GUI units across the screen: sizes above are in these 'points'
  safeTop: 54,       // points kept clear at the top (status bar / notch)
}

export interface Hud {
  update(s: { kmh: number; km: number; fps: number; note?: string }): void
  steer(): number // -1 left, 0, +1 right — from held touch zones
  toast(msg: string, ms?: number): void
}

export function makeHud(scene: any): Hud {
  const GUI = BABYLON.GUI
  const ui = GUI.AdvancedDynamicTexture.CreateFullscreenUI('hud', true, scene)
  ui.idealWidth = HUD.idealWidth
  const C = GUI.Control
  const text = (size: number, h: number, v: number) => {
    const t = new GUI.TextBlock()
    t.color = 'white'; t.fontSize = size; t.outlineWidth = 4; t.outlineColor = '#000a'
    t.textHorizontalAlignment = h; t.textVerticalAlignment = v
    t.horizontalAlignment = h; t.verticalAlignment = v
    t.resizeToFit = true; t.paddingTop = t.paddingLeft = t.paddingRight = HUD.margin
    if (v === C.VERTICAL_ALIGNMENT_TOP) t.top = HUD.safeTop
    ui.addControl(t); return t
  }
  const speed = text(HUD.speedFont, C.HORIZONTAL_ALIGNMENT_CENTER, C.VERTICAL_ALIGNMENT_TOP)
  const trip = text(HUD.smallFont, C.HORIZONTAL_ALIGNMENT_LEFT, C.VERTICAL_ALIGNMENT_TOP)
  const perf = text(HUD.smallFont, C.HORIZONTAL_ALIGNMENT_RIGHT, C.VERTICAL_ALIGNMENT_TOP)
  const note = text(HUD.smallFont, C.HORIZONTAL_ALIGNMENT_CENTER, C.VERTICAL_ALIGNMENT_BOTTOM)
  note.paddingBottom = HUD.margin * 2
  let toastUntil = 0
  // touch steering: hold the left/right third of the screen
  let held = 0
  const zone = (x: number) => {
    const w = scene.getEngine().getRenderWidth()
    return x < w * HUD.steerZone ? -1 : x > w * (1 - HUD.steerZone) ? 1 : 0
  }
  scene.onPointerObservable.add((p: any) => {
    const T = BABYLON.PointerEventTypes
    if (p.type === T.POINTERDOWN || (p.type === T.POINTERMOVE && held)) held = zone(scene.pointerX)
    else if (p.type === T.POINTERUP) held = 0
  })
  return {
    update(s) {
      speed.text = `${Math.round(s.kmh)} km/h`
      trip.text = `${s.km.toFixed(2)} km`
      perf.text = `${s.fps.toFixed(0)} fps`
      if (Date.now() > toastUntil) note.text = s.note ?? ''
    },
    steer: () => held,
    toast(msg, ms = 3000) { note.text = msg; toastUntil = Date.now() + ms },
  }
}

// Native canvas has no system fonts: register the TTFs that ship in the Playground's Scripts/
// under the family names the game and Babylon GUI ask for. Await before any text is drawn.
export async function loadFonts(): Promise<void> {
  const N = (globalThis as any)._native?.Canvas
  if (!N?.loadTTF) return
  const get = (u: string) => BABYLON.Tools.LoadFileAsync(u, true) as Promise<ArrayBuffer>
  const [sans, serif] = await Promise.all([get('app:///Scripts/Arimo-Regular.ttf'), get('app:///Scripts/Tinos-Regular.ttf')])
  for (const f of ['Arial', 'Helvetica', 'sans-serif', 'system-ui', 'Inter', 'monospace']) N.loadTTF(f, sans)
  for (const f of ['serif', 'Times New Roman', 'Georgia']) N.loadTTF(f, serif)
}
