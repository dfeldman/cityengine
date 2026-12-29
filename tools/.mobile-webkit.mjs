import { webkit, devices } from 'playwright'
const city=process.argv[2]
const b = await webkit.launch()
const ctx = await b.newContext({ ...devices['iPhone 13'] })
const p = await ctx.newPage()
p.on('pageerror', e => console.log('PAGEERR', String(e.stack||e).slice(0,400)))
p.on('console', m => { if (m.type()==='error') console.log('err', m.text().slice(0,250)) })
p.on('crash', () => console.log('CRASH'))
const t0=Date.now()
await p.goto(`http://localhost:${process.env.PORT??5200}/dash.html?city=${city}${process.env.Q?'&'+process.env.Q:''}`)
for (let i=0;i<Number(process.env.SECS??60)/5;i++){ await p.waitForTimeout(5000)
 const s=await p.evaluate('JSON.stringify({tier: window.__tier, m: window.__marks && Object.keys(window.__marks).filter(k=>!k.endsWith("MB")).slice(-2), t: document.body.innerText.slice(0,90).replace(/\\n/g," ")})').catch(e=>'eval fail '+e)
 console.log(((Date.now()-t0)/1000|0)+'s', s) }
await b.close()
