/*
 * EXPERIMENTAL VR (owner, 2026-12-10): Babylon's own WebXR experience, offered only in Chrome and only when the
 * browser says an immersive-vr session is possible. Babylon puts its "enter VR" button in the bottom-right corner;
 * nothing else changes for anyone without a headset. `?vr=0` turns it off.
 *
 * The headset is carried by the game's own camera: every frame the XR camera moves by however far the flat camera
 * moved, and turns by however far it turned (yaw only — pitch and roll stay the head's own), so the rider's head
 * movements are kept and the ride carries them along. First person (H) is the view to ride in; the chase camera
 * works too but floats you behind the rider.
 */
import type { Scene } from '@babylonjs/core/scene'
import type { Camera } from '@babylonjs/core/Cameras/camera'
import { Vector3, Quaternion } from '@babylonjs/core/Maths/math.vector'

export const VR = {
  /** near/far planes for the XR camera, m (first person's near plane: the shoulders are ~0.4 m off) */
  minZ: 0.3,
  maxZ: 1400,
  /** how much of the flat camera's turning the headset follows (0 = only your head turns you) */
  yawFollow: 1,
}

export interface VrHandle {
  /** true while a headset session is running */
  readonly active: boolean
  /** carry the headset along with the flat camera; call once a frame after the camera is placed */
  follow(flat: Camera): void
}

function isChrome(): boolean {
  const brands = (navigator as unknown as { userAgentData?: { brands?: { brand: string }[] } }).userAgentData?.brands
  if (brands) return brands.some((b) => b.brand === 'Google Chrome' || b.brand === 'Chromium')
  const ua = navigator.userAgent
  return /Chrome\//.test(ua) && !/Edg\/|OPR\/|SamsungBrowser/.test(ua)
}

const yawOf = (cam: Camera): number => {
  const d = cam.getDirection(Vector3.Forward())
  return Math.atan2(d.x, d.z)
}

/** resolves null where VR is not on offer (not Chrome, no WebXR, no headset runtime, or `?vr=0`) */
export async function setupVr(scene: Scene): Promise<VrHandle | null> {
  if (new URLSearchParams(location.search).get('vr') === '0') return null
  const xr = (navigator as unknown as { xr?: { isSessionSupported(mode: string): Promise<boolean> } }).xr
  if (!xr || !isChrome()) return null
  try {
    if (!(await xr.isSessionSupported('immersive-vr'))) return null
  } catch { return null }

  // (loaded only here, so nobody without a headset pays for it)
  const { WebXRDefaultExperience } = await import('@babylonjs/core/XR/webXRDefaultExperience')
  const { WebXRState } = await import('@babylonjs/core/XR/webXRTypes')
  const helper = await WebXRDefaultExperience.CreateAsync(scene, {
    // 'local': the head starts at the origin, so the first frame can put it straight at the rider's eyes
    uiOptions: { sessionMode: 'immersive-vr', referenceSpaceType: 'local' },
    disableTeleportation: true,
    disablePointerSelection: true,
    disableNearInteraction: true,
    disableHandTracking: true,
    ignoreNativeCameraTransformation: true,
  })
  const xrCam = helper.baseExperience.camera
  xrCam.minZ = VR.minZ
  xrCam.maxZ = VR.maxZ

  let active = false
  let last: { pos: Vector3, yaw: number } | null = null
  helper.baseExperience.onStateChangedObservable.add((s) => {
    active = s === WebXRState.IN_XR
    last = null
  })

  const yawQ = new Quaternion()
  const tmpQ = new Quaternion()
  return {
    get active() { return active },
    follow(flat: Camera) {
      if (!active) return
      const pos = flat.globalPosition
      const yaw = yawOf(flat)
      if (!last) {
        // the first frame: the head at the flat camera's eye, facing the way it faces
        xrCam.position.copyFrom(pos)
        Quaternion.RotationYawPitchRollToRef(yaw * VR.yawFollow, 0, 0, xrCam.rotationQuaternion)
        last = { pos: pos.clone(), yaw }
        return
      }
      xrCam.position.addInPlace(pos.subtract(last.pos))
      let dy = yaw - last.yaw
      while (dy > Math.PI) dy -= 2 * Math.PI
      while (dy < -Math.PI) dy += 2 * Math.PI
      if (dy !== 0 && VR.yawFollow > 0) {
        // a world-space turn about the head itself (WebXRCamera moves its reference space to match)
        Quaternion.RotationAxisToRef(Vector3.Up(), dy * VR.yawFollow, yawQ)
        yawQ.multiplyToRef(xrCam.rotationQuaternion, tmpQ)
        xrCam.rotationQuaternion.copyFrom(tmpQ)
      }
      last.pos.copyFrom(pos)
      last.yaw = yaw
    },
  }
}
