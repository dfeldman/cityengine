// A ride on a real trainer, through Dandyhorse. Loaded by ride.html only with ?session= (plain script, no build step). The protocol is Dandyhorse's gamekit (libs/gamekit/src: api.ts, session.ts), in short in build/live/notes/trainer.md.
//   trainer -> Dandyhorse's bridge -> server -> getstate -> read()  -> the game (engine/app/trainer.cpp)
//   the game -> tell() -> setstate, once a second -> server -> bridge -> trainer (the grade)
// It never talks to the bridge itself. The page that frames us (?host=) carries the calls: our origin has no cookie there. Nothing here waits for the rider: every card goes by itself.
(() => {
  const STALE_MS = 3000, GRADE_TAU = 2, GRADE_MOST = 20, SAVE_MS = 5000, CALL_MS = 8000, LOST_NOTE_MS = 6000, END_CARD_S = 45, PICTURE_S = [20, 120]
  const q = new URLSearchParams(location.search), id = q.get('session'), host = q.get('host'), framed = host && parent !== self
  const sleep = ms => new Promise(r => setTimeout(r, ms)), log = t => console.log('TRAINER ' + t)
  // ---- calls: through the framing page (Dandyhorse games/citydash/index.html), or straight when we are on its own server
  const open = new Map(); let next = 1
  if (framed) addEventListener('message', e => { if (e.source !== parent || e.origin !== host || e.data?.dh !== 'reply') return; const p = open.get(e.data.id); if (p) { open.delete(e.data.id); p(e.data) } })
  async function call(method, path, body) {
    const text = body === undefined ? undefined : JSON.stringify(body); let r
    if (framed) { const n = next++
      r = await new Promise(done => { open.set(n, done); parent.postMessage({ dh: 'fetch', id: n, method, path, body: text }, host)
        setTimeout(() => { if (open.delete(n)) { parent.postMessage({ dh: 'abort', id: n }, host); done({ error: 'no answer' }) } }, CALL_MS) })
      if (r.error) throw Error(r.error)
    } else { const a = await fetch(path, { method, credentials: 'same-origin', signal: AbortSignal.timeout(CALL_MS), ...(text ? { body: text, headers: { 'Content-Type': 'application/json' } } : {}) }); r = { status: a.status, text: await a.text() } }
    let d = null; try { d = r.text ? JSON.parse(r.text) : null } catch { }
    if (r.status >= 200 && r.status < 300) return d
    throw Object.assign(Error(d?.error?.message ?? 'http ' + r.status), { status: r.status })
  }
  // the keys, when the framing page has the focus and we have not (its half: the 'focus' message)
  if (framed) setInterval(() => { if (!document.hasFocus()) parent.postMessage({ dh: 'focus' }, host) }, 500)
  // ---- the cards: big, short, never a question that must be answered
  const card = document.createElement('div'); card.style.cssText = 'position:fixed;left:50%;top:27vh;transform:translateX(-50%);z-index:20;max-width:80vw;padding:20px 32px;border-radius:20px;background:#121a26e6;color:#eef3f8;font:600 26px/1.35 system-ui,sans-serif;text-align:center;display:none;white-space:pre-line'
  document.body.append(card); let shown = ''
  const show = t => { if (t !== shown) { shown = t; card.textContent = t; card.style.display = t ? 'block' : 'none'; if (t) log('card: ' + t.replace(/\n/g, ' / ')) } }
  // ---- the session
  let start = null, state = null, seen = 0, lastN = null, ended = null, riding = false, grade = 0, now = null, was = null, savedAt = 0, picture = null, pictureAt = PICTURE_S[0] * 1000, rideT0 = 0, save = {}, busy = false, again = false, finishing = false, dist0 = 0
  const turns = [], isEnd = s => s === 'complete' || s === 'discarded' || s === 'deleted', PAD = { left: 1, right: 2, up: 3, down: 4 }, fresh = () => state && Date.now() - seen < STALE_MS
  const city = () => { const c = start?.options?.city ?? q.get('city'); return c && c.startsWith('paris') ? 'paris-centre' : 'san-francisco' }
  const active = () => { if (!state) return 0; const b = state.activeSeconds ?? Math.max(0, (state.elapsed ?? 0) - (state.pausedSeconds ?? 0)); return state.sessionStatus === 'active' ? b + Math.min(STALE_MS, Date.now() - seen) / 1000 : b }
  const done = () => now ? Math.max(0, now.dist - dist0) : 0
  function take(s) {
    state = s; seen = Date.now(); if (isEnd(s.sessionStatus)) return finish(s.sessionStatus)
    const list = s.inputs ?? []; if (lastN === null) lastN = list.reduce((m, a) => Math.max(m, a.n ?? 0), 0)   // (taps from before this page are over)
    for (const a of list) if ((a.n ?? 0) > lastN) { lastN = a.n; if (a.promptId === 'steer' && PAD[a.choice] && s.sessionStatus === 'active') turns.push(PAD[a.choice]) }
  }
  async function poll() {
    let bad = 0; while (!ended) { const t = Date.now(), before = state?.seq ?? -1
      try { take(await call('GET', `/gameapi/getstate?session=${encodeURIComponent(id)}&since=${before}&wait=1`)); if (bad) log('back after ' + bad + ' failed calls'); bad = 0; if (Date.now() - t < 200) await sleep(250) }
      catch (e) { if (e.status === 404 || e.status === 410) return finish('discarded'); if (!bad++) log('getstate: ' + e.message); await sleep(1000) } }
  }
  async function tick() {
    if (ended || !now || finishing) return; if (busy) { again = true; return } busy = true
    const target = state?.sessionStatus === 'paused' || now.paused ? 0 : Math.max(-GRADE_MOST, Math.min(GRADE_MOST, now.grade * 100)); grade += (target - grade) * (1 - Math.exp(-1 / GRADE_TAU)); const g = Math.round(grade * 10) / 10 || 0
    try {
      const r = await call('POST', '/gameapi/setstate', { sessionId: id, timestamp: Date.now() / 1000, ...(start?.deviceType === 'treadmill' ? { incline: Math.max(0, g) } : { grade: g, speed: now.speed }), x: now.x, y: now.y, z: now.z, score: Math.round(done()), route: city(), custom: { street: now.street || null, travelled: Math.round(done()) },
        requestedInput: { promptId: 'steer', prompt: 'Turn', persistent: true, layout: 'dpad', choices: ['left', 'up', 'right', 'down'] } })
      if (isEnd(r?.sessionStatus)) finish(r.sessionStatus)
    } catch (e) { if (e.status === 410 || e.status === 404) finish('discarded') }
    busy = false; if (again) { again = false; tick() }
    if (Date.now() - savedAt > SAVE_MS) keep()
    if (start?.requestedDuration && active() >= start.requestedDuration) over()
  }
  // the same saved form as the old game's, its other cities and streets kept
  function keep() {
    if (!start || !now || !(now.lat || now.lon)) return; savedAt = Date.now(); const c = city(), old = save.cities?.[c] ?? {}, moved = was ? Math.max(0, now.dist - was.dist) : 0; if (was && moved < 1) return; was = now
    save = { ...save, cities: { ...save.cities, [c]: { visited: [], ...old, at: { lat: now.lat, lon: now.lon }, travelled: (old.travelled ?? 0) + moved } } }
    call('PUT', '/gameapi/putsave', { game: start.gameId, variant: start.variant, saveState: save }).catch(() => { })
  }
  async function over() { if (finishing || ended) return; finishing = true; keep(); try { await call('POST', '/gameapi/endsession', { sessionId: id, status: 'complete', stats: { metres: Math.round(done()) } }); finish('complete') } catch (e) { finishing = false; log('endsession: ' + e.message) } }
  function finish(how) {
    if (ended) return; ended = how; log('ended: ' + how); keep(); const s = active(), m = done(), us = start?.unitSystem === 'us'
    if (how !== 'complete') return show('The ride is over')
    if (picture) call('PUT', `/gameapi/sessions/${encodeURIComponent(id)}/image`, { image: picture }).catch(() => { })
    show(`Well ridden\n${us ? (m / 1609.344).toFixed(1) + ' miles' : (m / 1000).toFixed(1) + ' km'} in ${Math.max(1, Math.round(s / 60))} minutes`)
    const shut = () => { call('POST', '/gameapi/endscreen', { sessionId: id }).catch(() => { }); show('The ride is over') }, t0 = Date.now()   // (Dandyhorse holds the picture until we say so, or its 120 s)
    card.style.cursor = 'pointer'; const t = setInterval(async () => { let gone = false; try { gone = !(await call('GET', `/gameapi/endscreen?session=${encodeURIComponent(id)}`)).open } catch (e) { gone = e.status === 404 } if (gone || Date.now() - t0 > END_CARD_S * 1000) { clearInterval(t); shut() } }, 2000); card.onclick = () => { clearInterval(t); shut() }
  }
  // ---- what the start of the game needs to know: ride.html's arguments, once the server has said them
  const ready = (async () => {
    for (let i = 0; i < 4 && !start; i++) try { start = await call('POST', '/gameapi/startsession', { sessionId: id }) } catch (e) { log('startsession: ' + e.message); if (e.status === 404 || e.status === 410 || e.status === 409) { finish('discarded'); break } await sleep(1500) }
    save = start?.saveState && typeof start.saveState === 'object' ? start.saveState : {}; const o = start?.options ?? {}, a = { city: city(), mode: 'trainer', power: 0, game: 'delivery' }
    if (['day', 'dawn', 'dusk', 'night'].includes(o.time)) a.time = o.time
    if (start?.variant === 'tour') { a.game = o.tour === 'free' ? 'free' : 'tour'; if (o.tour && o.tour !== 'free' && o.tour !== 'pick') a.tour = o.tour }
    const kg = +start?.bodyData?.weight; if (kg >= 30 && kg <= 200) a['rider-kg'] = kg
    if (o.traffic === 'none') { a.traffic = 0; a.crowd = 0 }
    log(`start ${start ? 'known' : 'UNKNOWN'} ${JSON.stringify(a)}`); return Object.entries(a).filter(([k]) => !q.has(k)).map(([k, v]) => `--${k}=${v}`)
  })()
  addEventListener('pagehide', keep)
  globalThis.trainer = { ready,
    // each frame: watts, cadence, heart rate (-1: no reading), held (1 paused by the server, 2 over), one turn of the d-pad (1 left 2 right 3 straight 4 round), where the last ride stopped
    read() {
      const f = fresh(), v = k => { const x = f ? state[k]?.actual : null; return Number.isFinite(x) ? x : -1 }, at = save.cities?.[city()]?.at
      if (riding && !ended) show(f && state.sessionStatus === 'paused' ? state.pause?.message || 'Paused' : Date.now() - Math.max(seen, rideT0) > LOST_NOTE_MS ? 'Looking for your trainer.\nThe ride goes on by itself when it is back.' : '')
      return [v('power'), v('cadence'), v('heartRate'), ended ? 2 : f && state.sessionStatus === 'paused' ? 1 : 0, turns.shift() ?? 0, Number.isFinite(at?.lat) ? at.lat : 0, Number.isFinite(at?.lon) ? at.lon : 0, 0]
    },
    tell(o) {
      if (now && o.dist < now.dist - 1) { dist0 -= now.dist - o.dist; was = null } now = o   // (another city: the ride's own count begins anew)
      if (!riding) { riding = true; rideT0 = Date.now(); dist0 = o.dist; if (!ended) { poll(); tick(); setInterval(tick, 1000) } }
      if (Date.now() - rideT0 > pictureAt) { pictureAt += PICTURE_S[1] * 1000; queueMicrotask(() => { try { const c = document.createElement('canvas'); c.width = 640; c.height = 360; c.getContext('2d').drawImage(document.getElementById('canvas'), 0, 0, 640, 360); picture = c.toDataURL('image/jpeg', 0.8) } catch { } }) }   // (at the end of the game's own frame: later the picture is gone)
    },
    look: () => ({ state, now, ended, grade, picture: picture?.length ?? 0, seen: Date.now() - seen, card: shown, start }) }
})()
