/**
 * GTB procedural audio: jingles, phone/bike sounds, siren and quiet radio loops, all WebAudio, no files.
 * Own AudioContext (src/ui/sfx.ts keeps its context private); honours `?sound=0` like sfx.ts.
 * Everything is safe before a user gesture: one-shots are dropped while the context is not running,
 * siren/radio are remembered and start the moment the context resumes. Nothing throws.
 */
export type JingleKind = 'passed' | 'failed' | 'busted' | 'exhausted' | 'title'

export interface GtbAudio {
  jingle(kind: JingleKind): void
  ring(): void
  textPing(): void
  bell(): void
  horn(): void
  coin(): void
  croissant(): void
  steal(): void
  siren(on: boolean): void
  radio(stationId: string | null): void
  volume(v: number): void
  muted(m: boolean): void
}

/** tunables */
const T = {
  masterGain: 0.8,
  sfxGain: 0.5,
  radioGain: 0.07,
  sirenGain: 0.04,
  lookahead: 0.4,
  tickMs: 100,
  fade: 1.2,
}

const mtof = (m: number) => 440 * Math.pow(2, (m - 69) / 12)
const hash = (s: string) => { let h = 2166136261; for (let i = 0; i < s.length; i++) { h ^= s.charCodeAt(i); h = Math.imul(h, 16777619) } return h >>> 0 }

/** a station pattern: called once per step with the step index and absolute time */
interface Station { step: number; play(c: Ctx, i: number, t: number, out: AudioNode): void }
interface Ctx { a: AudioContext; noise: AudioBuffer }

export function createAudio(): GtbAudio {
  let a: AudioContext | null = null
  let noise: AudioBuffer | null = null
  let master: GainNode | null = null
  let sfx: GainNode | null = null
  let radioBus: GainNode | null = null
  let vol = 1
  let mute = typeof location !== 'undefined' && new URLSearchParams(location.search).get('sound') === '0'
  let wantSiren = false
  let wantRadio: string | null = null
  let sirenTimer: ReturnType<typeof setInterval> | null = null
  let sirenNext = 0
  let sirenGainNode: GainNode | null = null
  let radioCur: { id: string; out: GainNode; timer: ReturnType<typeof setInterval>; i: number; next: number } | null = null

  const safe = <A extends unknown[]>(f: (...x: A) => void) => (...x: A): void => { try { f(...x) } catch { /* never throw */ } }
  const live = (): AudioContext | null => (a && a.state === 'running' && !mute ? a : null)
  const applyVol = () => { if (master && a) master.gain.setTargetAtTime(mute ? 0 : T.masterGain * vol, a.currentTime, 0.02) }

  function ensure(): void {
    if (a || typeof AudioContext === 'undefined') return
    a = new AudioContext()
    master = a.createGain(); master.connect(a.destination)
    sfx = a.createGain(); sfx.gain.value = T.sfxGain; sfx.connect(master)
    radioBus = a.createGain(); radioBus.gain.value = T.radioGain; radioBus.connect(master)
    const n = a.createBuffer(1, a.sampleRate, a.sampleRate), d = n.getChannelData(0)
    for (let i = 0; i < d.length; i++) d[i] = Math.random() * 2 - 1
    noise = n
    applyVol()
    a.addEventListener('statechange', () => { if (a?.state === 'running') safe(resync)() })
  }
  function resume(): void { try { ensure(); if (a && a.state !== 'running') void a.resume().catch(() => {}) } catch { /* */ } }
  if (typeof window !== 'undefined') {
    for (const ev of ['pointerdown', 'keydown', 'touchstart']) window.addEventListener(ev, safe(resume), { passive: true })
  }
  function resync(): void { applyVol(); startSiren(); startRadio() }

  // ---------- primitives ----------
  function tone(f: number, t: number, len: number, g: number, type: OscillatorType = 'triangle', o: { slide?: number; cutoff?: number; detune?: number; attack?: number; out?: AudioNode; sustain?: boolean } = {}): void {
    if (!a) return
    const osc = a.createOscillator(), v = a.createGain()
    osc.type = type
    osc.frequency.setValueAtTime(f, t)
    if (o.slide) osc.frequency.exponentialRampToValueAtTime(o.slide, t + len)
    if (o.detune) osc.detune.value = o.detune
    const at = o.attack ?? 0.008
    v.gain.setValueAtTime(0, t)
    v.gain.linearRampToValueAtTime(g, t + at)
    if (o.sustain) v.gain.setValueAtTime(g, t + len * 0.8)
    v.gain.exponentialRampToValueAtTime(0.0001, t + len)
    let node: AudioNode = osc
    if (o.cutoff) { const fl = a.createBiquadFilter(); fl.type = 'lowpass'; fl.frequency.setValueAtTime(o.cutoff * 0.4, t); fl.frequency.linearRampToValueAtTime(o.cutoff, t + Math.min(0.08, len / 2)); osc.connect(fl); node = fl }
    node.connect(v).connect(o.out ?? sfx!)
    osc.start(t); osc.stop(t + len + 0.05)
  }
  function burst(t: number, len: number, g: number, freq: number, q: number, out?: AudioNode, type: BiquadFilterType = 'bandpass'): void {
    if (!a || !noise) return
    const s = a.createBufferSource(), f = a.createBiquadFilter(), v = a.createGain()
    s.buffer = noise; s.loop = true
    f.type = type; f.frequency.value = freq; f.Q.value = q
    v.gain.setValueAtTime(0, t); v.gain.linearRampToValueAtTime(g, t + 0.01); v.gain.exponentialRampToValueAtTime(0.0001, t + len)
    s.connect(f).connect(v).connect(out ?? sfx!)
    s.start(t); s.stop(t + len + 0.05)
  }
  /** run a one-shot only when the context is live; `fn` gets the start time */
  const shot = (fn: (t: number) => void) => safe(() => { resume(); const c = live(); if (c) fn(c.currentTime + 0.03) })

  // ---------- one-shots ----------
  const playJingle = (kind: JingleKind): void => shot((t) => {
    switch (kind) {
      case 'passed': {
        // brass stabs: G major fanfare, then accordion-ish detuned chord
        const seq: [number, number, number][] = [[67, 0, 0.14], [67, 0.18, 0.14], [67, 0.36, 0.14], [72, 0.54, 0.5], [71, 1.08, 0.2], [72, 1.32, 0.18]]
        for (const [m, at, len] of seq) {
          tone(mtof(m), t + at, len, 0.22, 'sawtooth', { cutoff: 2600, attack: 0.02 })
          tone(mtof(m - 12), t + at, len, 0.12, 'sawtooth', { cutoff: 1500, attack: 0.02 })
        }
        for (const m of [67, 71, 74, 79]) for (const d of [-9, 9]) tone(mtof(m), t + 1.6, 0.95, 0.07, 'sawtooth', { detune: d, cutoff: 1800, attack: 0.05, sustain: true })
        break
      }
      case 'failed': {
        const seq: [number, number, number][] = [[58, 0, 0.45], [57, 0.5, 0.45], [56, 1.0, 0.45], [55, 1.5, 1.4]]
        seq.forEach(([m, at, len], i) => {
          const last = i === 3
          tone(mtof(m), t + at, len, 0.25, 'sawtooth', { cutoff: 900, attack: 0.05, slide: last ? mtof(m - 3) : mtof(m) * 0.97 })
          tone(mtof(m) * 1.003, t + at, len, 0.12, 'square', { cutoff: 700, attack: 0.05, slide: last ? mtof(m - 3) : undefined })
        })
        break
      }
      case 'busted': {
        for (let i = 0; i < 4; i++) tone(i % 2 ? 660 : 880, t + i * 0.34, 0.3, 0.2, 'square', { cutoff: 3000 })
        const s = t + 1.5
        tone(90, s, 0.18, 0.5, 'sine', { slide: 40 })
        burst(s, 0.08, 0.4, 900, 0.8)
        break
      }
      case 'exhausted': {
        for (let i = 0; i < 4; i++) { const b = t + i * 0.9; tone(55, b, 0.18, 0.5, 'sine', { slide: 40 }); tone(50, b + 0.2, 0.2, 0.35, 'sine', { slide: 38 }) }
        tone(41, t, 3.6, 0.2, 'sawtooth', { cutoff: 160, attack: 0.5, sustain: true })
        break
      }
      case 'title': {
        tone(55, t, 1.6, 0.6, 'sine', { slide: 30 })
        burst(t, 1.2, 0.4, 400, 0.5)
        tone(mtof(43), t, 2.2, 0.2, 'sawtooth', { cutoff: 700, detune: 8 })
        tone(mtof(43), t, 2.2, 0.2, 'sawtooth', { cutoff: 700, detune: -8 })
        tone(220, t + 0.8, 1.6, 0.12, 'sawtooth', { slide: 1760, cutoff: 3500, attack: 0.3 })
        break
      }
    }
  })()

  const ring = shot((t) => {
    const mel = [76, 72, 79]
    for (let r = 0; r < 2; r++) mel.forEach((m, i) => tone(mtof(m), t + r * 1.2 + i * 0.16, 0.14, 0.18, 'square', { cutoff: 4000 }))
  })
  const textPing = shot((t) => { tone(1568, t, 0.12, 0.2, 'sine'); tone(2093, t + 0.1, 0.3, 0.2, 'sine') })
  const bell = shot((t) => {
    for (const at of [0, 0.14]) for (const [r, g] of [[1, 1], [2.76, 0.6], [5.4, 0.4], [8.93, 0.2]]) tone(2200 * r, t + at, 0.7, 0.07 * g, 'sine', { attack: 0.002 })
  })
  const horn = shot((t) => {
    tone(330, t, 0.35, 0.3, 'square', { slide: 250, cutoff: 1400 })
    tone(335, t, 0.35, 0.2, 'sawtooth', { slide: 255, cutoff: 1400 })
    tone(500, t + 0.4, 0.3, 0.25, 'square', { slide: 700, cutoff: 1600 })
  })
  const coin = shot((t) => { tone(988, t, 0.08, 0.2, 'square'); tone(1319, t + 0.08, 0.35, 0.2, 'square', { sustain: true }) })
  const croissant = shot((t) => { [72, 76, 79, 84, 88, 91].forEach((m, i) => tone(mtof(m), t + i * 0.07, 0.35, 0.14, 'triangle')) })
  const steal = shot((t) => { [0, 0.18, 0.36].forEach((at, i) => { tone(mtof([50, 50, 47][i]), t + at, 0.12, 0.35, 'triangle', { attack: 0.002 }); burst(t + at, 0.03, 0.1, 1800, 2) }) })

  // ---------- siren ----------
  function startSiren(): void {
    const c = live()
    if (!wantSiren || !c || sirenTimer) return
    sirenGainNode = c.createGain(); sirenGainNode.gain.value = T.sirenGain; sirenGainNode.connect(master!)
    sirenNext = c.currentTime + 0.05
    const tick = () => {
      const c2 = a; if (!c2 || !sirenGainNode) return
      while (sirenNext < c2.currentTime + T.lookahead) {
        tone(960, sirenNext, 0.34, 0.8, 'square', { out: sirenGainNode, cutoff: 2500 })
        tone(770, sirenNext + 0.4, 0.34, 0.8, 'square', { out: sirenGainNode, cutoff: 2500 })
        sirenNext += 0.8
      }
    }
    tick(); sirenTimer = setInterval(safe(tick), T.tickMs)
  }
  function stopSiren(): void {
    if (sirenTimer) { clearInterval(sirenTimer); sirenTimer = null }
    if (sirenGainNode && a) { const g = sirenGainNode; g.gain.setTargetAtTime(0, a.currentTime, 0.05); setTimeout(() => { try { g.disconnect() } catch { /* */ } }, 600) }
    sirenGainNode = null
  }
  const siren = (on: boolean): void => safe(() => { wantSiren = on; if (on) { resume(); startSiren() } else stopSiren() })()

  // ---------- radio ----------
  const pick = <T2,>(arr: T2[], i: number) => arr[i % arr.length]
  function stationFor(id: string): Station | null {
    const kinds: Record<string, string> = { baguette: 'musette', accordeon: 'musette', mime: 'silence', talkvelo: 'talk', trottinette: 'techno', classique: 'satie', kohio: 'banjo' }
    const style = kinds[id] ?? pick(['musette', 'techno', 'satie', 'banjo', 'talk'], hash(id))
    const pl = (m: number, t: number, len: number, g: number, out: AudioNode, type: OscillatorType = 'triangle', cutoff?: number) => tone(mtof(m), t, len, g, type, { out, cutoff })
    switch (style) {
      case 'silence': return null
      case 'musette': { // waltz, 3 steps per bar, 168 bpm-ish
        const chords = [[62, 66, 69], [62, 66, 69], [55, 59, 62], [57, 61, 64]]
        const melody = [74, 76, 78, 76, 74, 69, 71, 73, 74, 71, 69, 67]
        return { step: 0.36, play: (_c, i, t, out) => {
          const bar = Math.floor(i / 3) % 4, beat = i % 3, ch = chords[bar]
          if (beat === 0) pl(ch[0] - 12, t, 0.3, 0.5, out, 'triangle')
          else for (const m of ch) for (const d of [-8, 8]) tone(mtof(m), t, 0.28, 0.12, 'sawtooth', { out, detune: d, cutoff: 1500 })
          if (beat === 0 || i % 6 === 4) tone(mtof(melody[Math.floor(i / 1.5) % melody.length]), t, 0.45, 0.2, 'sawtooth', { out, detune: 7, cutoff: 2000, attack: 0.03 })
        } }
      }
      case 'techno': return { step: 0.125, play: (c, i, t, out) => {
        if (i % 4 === 0) tone(110, t, 0.15, 0.7, 'sine', { out, slide: 40 })
        if (i % 4 === 2) burst(t, 0.04, 0.12, 8000, 1, out, 'highpass')
        if (i % 2 === 1) tone(mtof(pick([33, 33, 36, 31], i >> 3)), t, 0.1, 0.25, 'sawtooth', { out, cutoff: 500 + 700 * ((i % 16) / 16) })
        void c
      } }
      case 'satie': { // 3/4, very slow, D major / G major
        const bars = [{ b: 38, c: [66, 69, 74] }, { b: 43, c: [71, 74, 78] }]
        const mel = [78, 76, 74, 73, 71, 73, 74, 78]
        return { step: 0.9, play: (_c, i, t, out) => {
          const bar = Math.floor(i / 3) % 2, beat = i % 3, B = bars[bar]
          if (beat === 0) pl(B.b, t, 2.4, 0.4, out, 'sine')
          else for (const m of B.c) pl(m, t, 1.8, 0.14, out, 'sine')
          if (beat === 0 && Math.floor(i / 3) % 2 === 0) pl(mel[Math.floor(i / 6) % mel.length], t + 0.05, 2.2, 0.2, out, 'sine')
        } }
      }
      case 'banjo': return { step: 0.17, play: (_c, i, t, out) => {
        const roll = [0, 2, 1, 2, 0, 2, 1, 2]
        const chs = [[55, 59, 62], [55, 59, 62], [60, 64, 67], [62, 66, 69]]
        const ch = chs[Math.floor(i / 8) % 4]
        const m = ch[roll[i % 8]] + (roll[i % 8] === 0 ? -12 : 0)
        tone(mtof(m), t, 0.22, 0.3, 'sawtooth', { out, cutoff: 3000, attack: 0.002 })
        tone(mtof(m + 12), t, 0.1, 0.15, 'square', { out, cutoff: 2500, attack: 0.002 })
      } }
      default: return { step: 0.35, play: (_c, i, t, out) => { // talk murmur
        if (hash(id + i) % 3 === 0) return
        burst(t, 0.1 + (hash(id + 'x' + i) % 20) / 100, 0.5, 400 + (hash(id + 'y' + i) % 900), 3, out)
      } }
    }
  }
  function stopRadio(): void {
    const r = radioCur; if (!r) return
    radioCur = null
    clearInterval(r.timer)
    if (a) r.out.gain.setTargetAtTime(0, a.currentTime, T.fade / 3)
    setTimeout(() => { try { r.out.disconnect() } catch { /* */ } }, T.fade * 1500)
  }
  function startRadio(): void {
    const c = live()
    if (!c || !wantRadio) { return }
    if (radioCur?.id === wantRadio) return
    stopRadio()
    const id = wantRadio
    const st = stationFor(id)
    if (!st) return // silence: literally nothing
    const out = c.createGain(); out.gain.value = 0; out.connect(radioBus!)
    out.gain.setTargetAtTime(1, c.currentTime, T.fade / 3)
    const ctxo: Ctx = { a: c, noise: noise! }
    const r = { id, out, i: 0, next: c.currentTime + 0.1, timer: 0 as unknown as ReturnType<typeof setInterval> }
    const tick = safe(() => {
      while (r.next < c.currentTime + T.lookahead) { st.play(ctxo, r.i++, r.next, out); r.next += st.step }
    })
    tick(); r.timer = setInterval(tick, T.tickMs)
    radioCur = r
  }
  const radio = (id: string | null): void => safe(() => { wantRadio = id; if (id === null) stopRadio(); else { resume(); startRadio() } })()

  return {
    jingle: safe(playJingle), ring, textPing, bell, horn, coin, croissant, steal, siren, radio,
    volume: safe((v: number) => { vol = Math.max(0, Math.min(1, v)); applyVol() }),
    muted: safe((m: boolean) => { mute = m; applyVol(); if (m) { stopSiren(); stopRadio() } else { startSiren(); startRadio() } }),
  }
}
