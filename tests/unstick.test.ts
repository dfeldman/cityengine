import { describe, expect, it } from 'vitest'

// controls.ts adds window listeners; give node a minimal event target
const g = globalThis as unknown as Record<string, unknown>
const listeners: Record<string, ((e: unknown) => void)[]> = {}
g.addEventListener ??= (t: string, f: (e: unknown) => void) => { (listeners[t] ??= []).push(f) }
const press = (code: string) => { for (const f of listeners.keydown ?? []) f({ code, shiftKey: false, preventDefault() {} }) }

describe('stuck behind a car (controls.ts blocked)', async () => {
  const { LocalControls } = await import('../src/controls.ts')
  const { REVERSE_WATTS } = await import('../src/sim/ride.ts')
  it('one ↓ backs up when blocked, one ↑ gives the power back; otherwise 15 W steps', () => {
    const c = new LocalControls(() => 'bike')
    let blocked = false
    c.blocked = () => blocked
    press('ArrowDown')
    expect(c.measured().power).toBe(165)
    blocked = true
    press('ArrowDown')
    expect(c.measured().power).toBe(REVERSE_WATTS)
    press('ArrowUp')
    expect(c.measured().power).toBe(165)
  })
})
