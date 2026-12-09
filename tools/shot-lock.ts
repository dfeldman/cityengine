// One shot at a time on this machine: two headless browsers rendering the city at once crash each other, and several
// agents shoot at once. shotLock() waits for tools/cache/shot.lock (holds the pid; a dead holder's lock is taken over)
// and releases it when the process exits. SHOT_LOCK=0 skips it.
//
// Waiters queue first-come-first-served: each takes a ticket in tools/cache/shot-queue/ and only tries the lock when its
// ticket is the oldest live one. (A bare 2 s poll let a fresh process take the lock while older waiters slept.)
// Every hold is logged to tools/cache/shot-lock.log: start time, pid, seconds waited, seconds held, argv.
import { appendFileSync, mkdirSync, openSync, readFileSync, readdirSync, unlinkSync, writeSync, closeSync } from 'node:fs'
import { resolve } from 'node:path'

const DIR = resolve(import.meta.dirname, 'cache')
const LOCK = resolve(DIR, 'shot.lock')
const QUEUE = resolve(DIR, 'shot-queue')
const LOG = resolve(DIR, 'shot-lock.log')
const POLL_MS = 500
const WAIT_MS = Number(process.env.SHOT_LOCK_WAIT_MS ?? 45 * 60_000)

const alive = (pid: number) => { try { process.kill(pid, 0); return true } catch (e) { return (e as { code?: string }).code === 'EPERM' } }
const rm = (f: string) => { try { unlinkSync(f) } catch {} }

/** Live tickets, oldest first; dead holders' tickets are swept. Names are <ms, 15 digits>-<pid>. */
function tickets(): string[] {
  let names: string[] = []
  try { names = readdirSync(QUEUE) } catch {}
  return names.sort().filter((n) => {
    const pid = Number(n.split('-')[1])
    if (pid && alive(pid)) return true
    rm(resolve(QUEUE, n))
    return false
  })
}

export async function shotLock(): Promise<void> {
  if (process.env.SHOT_LOCK === '0') return
  mkdirSync(QUEUE, { recursive: true })
  const t0 = Date.now()
  const mine = `${String(t0).padStart(15, '0')}-${process.pid}`
  closeSync(openSync(resolve(QUEUE, mine), 'w'))
  const argv = process.argv.slice(2).join(' ')
  let told = false
  for (;;) {
    const q = tickets()
    if (q[0] === mine || !q.includes(mine)) {
      try {
        const fd = openSync(LOCK, 'wx')
        writeSync(fd, `${process.pid} ${argv}\n`)
        closeSync(fd)
        rm(resolve(QUEUE, mine))
        const got = Date.now()
        const waited = ((got - t0) / 1000).toFixed(0)
        if (told) console.error(`got the shot lock after ${waited} s`)
        process.on('exit', () => {
          try { if (readFileSync(LOCK, 'utf8').startsWith(`${process.pid} `)) unlinkSync(LOCK) } catch {}
          try { appendFileSync(LOG, `${new Date(got).toISOString()}\tpid ${process.pid}\twait ${waited}s\thold ${((Date.now() - got) / 1000).toFixed(0)}s\t${argv.slice(0, 200)}\n`) } catch {}
        })
        for (const s of ['SIGINT', 'SIGTERM'] as const) process.on(s, () => process.exit(130))
        return
      } catch (e) {
        if ((e as { code?: string }).code !== 'EEXIST') { rm(resolve(QUEUE, mine)); throw e }
      }
      let held = ''
      try { held = readFileSync(LOCK, 'utf8') } catch { continue }
      const pid = Number(held.split(' ')[0])
      if (!pid || !alive(pid)) { rm(LOCK); continue }
      if (!told) { console.error(`waiting for the shot lock, held by ${held.trim().slice(0, 120)}`); told = true }
    } else if (!told) {
      console.error(`waiting for the shot lock: ${q.indexOf(mine)} ahead in the queue`); told = true
    }
    if (Date.now() - t0 > WAIT_MS) { rm(resolve(QUEUE, mine)); throw new Error(`shot lock not reached after ${WAIT_MS / 60000} min`) }
    await new Promise(r => setTimeout(r, POLL_MS))
  }
}
