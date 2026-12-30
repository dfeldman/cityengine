/**
 * Hand-written data of this map's place that lies outside runtime/data: the input `hand` of a step, with the paths of the checkout. A file of
 * another place is not there. $JOB is read when somebody asks, not before: the modules of city-model are also imported where there is no job.
 */
import { readFileSync } from 'node:fs'
import { resolve } from 'node:path'

let folder: string | undefined

export const hand = (...path: string[]): string =>
  resolve(folder ??= (JSON.parse(readFileSync(process.env.JOB!, 'utf8')) as { in: Record<string, string> }).in.hand, ...path)
