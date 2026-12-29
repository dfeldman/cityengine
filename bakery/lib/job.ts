/** What a step written in TypeScript needs to know: its inputs, its settings, and where to write. job.py is the same for Python. */
import { closeSync, existsSync, openSync, readFileSync, writeSync } from 'node:fs'
import { resolve } from 'node:path'

const job = JSON.parse(readFileSync(process.env.JOB!, 'utf8')) as { in: Record<string, string>; out: string; params: Record<string, unknown> }

export const params = job.params
/** the folder of each input */
export const inputs = job.in
/** the folder to write to */
export const out = job.out

/** the files of one or more inputs, read when asked for; of the same name in two, the one of the first */
export const reader = (...from: string[]) => (file: string): Uint8Array =>
  readFileSync(resolve(from.map((input) => job.in[input]).find((folder) => existsSync(resolve(folder, file))) ?? job.in[from[0]], file))

/** writes a file of the result from its pieces */
export function write(file: string, content: Iterable<string | Uint8Array>): void {
  const f = openSync(resolve(job.out, file), 'w')
  for (const piece of content) {
    const bytes = typeof piece === 'string' ? Buffer.from(piece) : piece
    for (let at = 0; at < bytes.length;) at += writeSync(f, bytes, at)
  }
  closeSync(f)
}
