/**
 * Bone-posing helpers for the rider's mount and dismount (render/rider.ts): after `avatar.update` has posed the
 * body, a leg or an arm is bent to reach a point, and a foot laid flat. Everything works in world space on the
 * kit's bone nodes, as the first-person viewmodel does.
 */
import { Matrix, Node, Quaternion, TransformNode, Vector3 } from '@babylonjs/core/Legacy/legacy'

/** a node's world matrix and its ancestors', freshly, top-down (Babylon's own recompute trusts a cached parent) */
export function refreshDown(n: TransformNode): void {
  const chain: TransformNode[] = []
  for (let p: Node | null = n; p; p = p.parent) if (p instanceof TransformNode) chain.push(p)
  for (let i = chain.length - 1; i >= 0; i--) chain[i].computeWorldMatrix(true)
}

/** a node given this world matrix, by its local rotation only (its joint stays where it is) */
export function setWorld(n: TransformNode, w: Matrix): void {
  const parent = n.parent as TransformNode | null
  const local = parent ? w.multiply(Matrix.Invert(parent.getWorldMatrix())) : w
  const q = new Quaternion()
  local.decompose(undefined, q, undefined)
  if (n.rotationQuaternion) n.rotationQuaternion.copyFrom(q)
  else n.rotationQuaternion = q
}

/** turn a bone about its joint `pivot` so the point `from` (on it or its children) goes to `to` */
export function aimBone(n: TransformNode, pivot: Vector3, from: Vector3, to: Vector3): void {
  const q = new Quaternion()
  Quaternion.FromUnitVectorsToRef(from.subtract(pivot).normalize(), to.subtract(pivot).normalize(), q)
  const r = Matrix.Translation(-pivot.x, -pivot.y, -pivot.z).multiply(Matrix.FromQuaternionToRef(q, new Matrix()))
    .multiply(Matrix.Translation(pivot.x, pivot.y, pivot.z))
  setWorld(n, n.getWorldMatrix().multiply(r))
}

/** where the end joint `c` of the chain a-b-c sits now (world), freshly */
export function jointAt(c: TransformNode, out = new Vector3()): Vector3 {
  refreshDown(c)
  return out.copyFrom(c.getAbsolutePosition())
}

/**
 * Two-bone IK: bend the chain a (hip or shoulder) - b (knee or elbow) - c (ankle or wrist) so c reaches `target`
 * (world; out of reach it is stretched towards), the middle joint bending towards `pole` (a world direction).
 */
export function ik2(a: TransformNode, b: TransformNode, c: TransformNode, target: Vector3, pole: Vector3): void {
  refreshDown(c)
  const S = a.getAbsolutePosition().clone()
  const E0 = b.getAbsolutePosition().clone()
  const C0 = c.getAbsolutePosition().clone()
  const la = Vector3.Distance(S, E0)
  const lb = Vector3.Distance(E0, C0)
  const toT = target.subtract(S)
  const d = Math.max(Math.abs(la - lb) + 1e-3, Math.min((la + lb) * 0.999, toT.length()))
  const dir = toT.normalize()
  const x = (la * la - lb * lb + d * d) / (2 * d)
  const h = Math.sqrt(Math.max(0, la * la - x * x))
  const pl = pole.subtract(dir.scale(Vector3.Dot(pole, dir)))
  if (pl.lengthSquared() < 1e-6) pl.copyFrom(E0.subtract(S).subtract(dir.scale(Vector3.Dot(E0.subtract(S), dir))))
  pl.normalize()
  const E = S.add(dir.scale(x)).addInPlace(pl.scale(h))
  const C = S.add(dir.scale(d))
  aimBone(a, S, E0, E)
  refreshDown(c)
  aimBone(b, E, c.getAbsolutePosition(), C)
  refreshDown(c)
}

/** a foot laid level: the bone turned to `rot` (world rotation of the level foot), `k` of the way from where it is */
export function levelFoot(foot: TransformNode, rot: Quaternion, k: number): void {
  refreshDown(foot)
  const cur = new Quaternion()
  foot.getWorldMatrix().decompose(undefined, cur, undefined)
  const q = Quaternion.Slerp(cur, rot, k)
  const p = foot.getAbsolutePosition()
  setWorld(foot, Matrix.Compose(Vector3.One(), q, p))
  refreshDown(foot)
}

/** smoothstep of x over [a, b] */
export function ramp(x: number, a: number, b: number): number {
  const t = Math.min(1, Math.max(0, (x - a) / (b - a)))
  return t * t * (3 - 2 * t)
}

/** uniform Catmull-Rom through `pts`, at s in [0, 1] */
export function spline(pts: Vector3[], s: number, out = new Vector3()): Vector3 {
  const n = pts.length - 1
  const f = Math.min(n - 1e-6, Math.max(0, s * n))
  const i = Math.floor(f)
  const t = f - i
  const p0 = pts[Math.max(0, i - 1)], p1 = pts[i], p2 = pts[i + 1], p3 = pts[Math.min(n, i + 2)]
  return out.copyFrom(Vector3.CatmullRom(p0, p1, p2, p3, t))
}
