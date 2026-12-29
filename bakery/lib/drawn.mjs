// Runs a script of the checkout that draws in a browser (Playwright), as it is: in the job's copy of the code, with the browser of the job, and
// with no fonts but those of the job's input `fonts`.
//
// How the fonts get in: each page is given a @font-face for every font of the input, under the family it says it belongs to. So `700 48px
// Didot` finds the font of the input before the browser looks among those of the machine. The general names (serif, sans-serif ...) cannot be
// given away like that: in what a canvas or a page is told they are replaced by the fonts of GENERAL. What a script writes on a canvas is
// noted, and after it the browser says which font each sign came from: one of the machine stops the step. (In the clean room of macOS that
// would be the font of boxes, .LastResort: the others are shut.)
import { mkdirSync, readFileSync, readdirSync, writeFileSync } from 'node:fs'
import { createRequire } from 'node:module'
import { join, resolve } from 'node:path'
import { pathToFileURL } from 'node:url'
import { faces } from './font-files.mjs'

export const job = JSON.parse(readFileSync(process.env.JOB, 'utf8'))
/** the job's copy of the checkout; a step starts in its own folder */
export const ROOT = resolve('../../..')

// What the general names stand for on a Mac, and where it takes the signs from that the fonts named before do not have. [family, only these
// signs]. But Chinese: its PingFang has outlines of a kind that no browser takes from a page.
const GENERAL = {
  serif: [['Times New Roman'], ['Songti SC']],
  'sans-serif': [['Helvetica'], ['Lucida Grande', 'U+2190-21FF'], ['Zapf Dingbats', 'U+2700-27BF'], ['Hiragino Sans', 'U+3040-30FF'],
    ['Apple SD Gothic Neo', 'U+1100-11FF,U+AC00-D7AF,U+FF00-FFEF'], ['Noto Sans SC']],
  cursive: [['Apple Chancery'], ['Songti SC'], ['Helvetica']],
  monospace: [['Courier New'], ['Courier']],
}
/** their names in the page: `general sans-serif 0` ... */
const STAND_FOR = Object.fromEntries(Object.entries(GENERAL).map(([g, list]) => [g, list.map((_, i) => `"general ${g} ${i}"`).join(', ')]))
const HOST = 'http://fonts.invalid/'   // (never asked: the page's requests are answered here)

const fonts = new Map()   // address: bytes
let style = ''
if (job.in.fonts) {
  for (const path of readdirSync(job.in.fonts, { recursive: true }).sort()) {
    if (!/\.(ttf|otf|ttc|dfont)$/i.test(path)) continue
    for (const f of faces(readFileSync(join(job.in.fonts, path)))) {
      const url = `${HOST}${fonts.size}.ttf`
      fonts.set(url, f.bytes)
      const face = (family, signs) => `@font-face{font-family:${JSON.stringify(family)};font-weight:${f.weight};font-stretch:${f.stretch};font-style:${f.italic ? 'italic' : 'normal'};src:url(${url})${signs ? `;unicode-range:${signs}` : ''}}\n`
      style += face(f.family)
      for (const [g, list] of Object.entries(GENERAL)) list.forEach(([family, signs], i) => { if (family === f.family) style += face(`general ${g} ${i}`, signs) })
    }
  }
}

const GENERAL_NAME = /(["'])[^"']*\1|(?<![\w-])(sans-serif|serif|monospace|cursive)(?![\w-])/g
/** a list of fonts without general names */
const pinned = (text) => text.replace(GENERAL_NAME, (all, _, general) => (general ? STAND_FOR[general] : all))

/** a page: only in its lists of fonts, which end at the end of the attribute (so a text may say "serif", and have apostrophes) */
const pinnedPage = (html) => html.replace(/font(?:-family)?\s*:[^;}<>"]+/g, (list) => pinned(list).replaceAll('"', "'"))

/** what runs in the page before the script's own code: a canvas gets its fonts as `pinned` says, and what is written on it is noted */
function watch({ names, source, flags }) {
  const pattern = new RegExp(source, flags), pinned = (text) => text.replace(pattern, (all, _, general) => (general ? names[general] : all))
  const P = CanvasRenderingContext2D.prototype, font = Object.getOwnPropertyDescriptor(P, 'font')
  const written = (window.__written = new Map())
  Object.defineProperty(P, 'font', { ...font, set(v) { font.set.call(this, pinned(v)) } })
  for (const name of ['fillText', 'strokeText', 'measureText']) {
    const own = P[name]
    P[name] = function (text, ...rest) {
      const f = font.get.call(this)
      if (!written.has(f)) written.set(f, new Set())
      for (const c of String(text)) written.get(f).add(c)
      return own.call(this, text, ...rest)
    }
  }
}

/** which fonts of the machine were used, by what the browser itself says */
async function strangers(page) {
  await page.evaluate(() => {
    for (const [font, signs] of window.__written ?? []) for (const c of signs) {
      const e = document.createElement('span')
      e.style.font = font; e.textContent = c; e.title = `${font.split(', "general')[0]}: ${c}`
      document.body.append(e)
    }
    for (const e of document.querySelectorAll('body *:not([title])')) e.title = `${getComputedStyle(e).fontFamily.slice(0, 80)}: ${e.textContent.trim().slice(0, 40)}`
  })
  const cdp = await page.context().newCDPSession(page), out = new Set()
  await cdp.send('DOM.enable'); await cdp.send('CSS.enable')
  const { root } = await cdp.send('DOM.getDocument', { depth: -1 })
  const { nodeIds } = await cdp.send('DOM.querySelectorAll', { nodeId: root.nodeId, selector: 'body *' })
  for (const nodeId of nodeIds) {
    const { fonts } = await cdp.send('CSS.getPlatformFontsForNode', { nodeId })
    for (const f of fonts) {
      if (f.isCustomFont) continue
      const { node } = await cdp.send('DOM.describeNode', { nodeId })
      out.add(node.attributes[node.attributes.indexOf('title') + 1])
    }
  }
  await cdp.detach()
  return [...out]
}

process.env.PLAYWRIGHT_BROWSERS_PATH = job.browser
const { chromium } = createRequire(join(ROOT, 'x.js'))('playwright')
const launch = chromium.launch.bind(chromium)
const found = new Set()
chromium.launch = async (options) => {
  const browser = await launch(options)
  const newPage = browser.newPage.bind(browser)
  browser.newPage = async (o) => {
    const page = await newPage(o)
    await page.route('**/*', (r) => {
      const body = fonts.get(r.request().url())
      return body ? r.fulfill({ body, contentType: 'font/ttf', headers: { 'access-control-allow-origin': '*' } }) : r.abort()
    })
    const setContent = page.setContent.bind(page), close = page.close.bind(page)
    page.setContent = async (html, more) => {
      if (page.__drawn) for (const s of await strangers(page)) found.add(s)
      page.__drawn = true
      await setContent(pinnedPage(html), more)
      await page.evaluate(watch, { names: STAND_FOR, source: GENERAL_NAME.source, flags: GENERAL_NAME.flags })
      if (style) await page.addStyleTag({ content: style })
      const bad = await page.evaluate(async () => (await Promise.all([...document.fonts].map((f) => f.load().then(() => '', () => f.family)))).filter(Boolean))
      if (bad.length) throw new Error(`fonts the browser does not take: ${bad.join(', ')}`)
      await page.evaluate(() => document.fonts.ready)
    }
    page.close = async (...a) => { for (const s of await strangers(page)) found.add(s); return close(...a) }
    return page
  }
  const close = browser.close.bind(browser)
  browser.close = async () => {
    for (const c of browser.contexts()) for (const p of c.pages()) for (const s of await strangers(p)) found.add(s)
    return close()
  }
  return browser
}

/** fonts the script names that are no input: taken as not installed. Without it the clean room's font of boxes stands in for one that this Mac
 * has (the name is known, the file is shut), takes every sign that gets as far as it, and the step stops. */
export function absent(...families) {
  const [any] = fonts.keys()
  for (const f of families) style += `@font-face{font-family:${JSON.stringify(f)};src:url(${any});unicode-range:U+10FFFF}`
}

/** runs it as one would from the top of the checkout */
export async function run(script, ...args) {
  const before = process.cwd(), path = join(ROOT, script)
  process.chdir(ROOT)
  process.argv = [process.argv[0], path, ...args]
  await import(pathToFileURL(path))
  process.chdir(before)
  if (found.size) throw new Error(`written with fonts of this machine, which are no input (a font named there that the step does not read: pin it, or say \`absent\`):\n${[...found].join('\n')}`)
}

/** a folder the script expects to be there */
export function make(place) { mkdirSync(join(ROOT, place), { recursive: true }); return join(ROOT, place) }

/** the files of a folder of the checkout that the script wrote, all or those that fit */
export function take(place, fits = /./) {
  const folder = join(ROOT, place), names = readdirSync(folder).filter((n) => fits.test(n))
  if (!names.length) throw new Error(`nothing was written to ${place}`)
  for (const n of names) writeFileSync(join(job.out, n), readFileSync(join(folder, n)))
}
