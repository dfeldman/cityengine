import { chromium } from 'playwright'
const city=process.argv[2]; const hops=JSON.parse(process.argv[3])
const b = await chromium.launch({ args: ['--use-gl=angle','--use-angle=metal','--ignore-gpu-blocklist','--js-flags=--expose-gc'] })
const p = await b.newPage({ viewport: { width: 390, height: 844 } })
await p.goto(`http://localhost:${process.env.PORT??5310}/dash.html?city=${city}&tier=ultra${process.env.Q?'&'+process.env.Q:''}`)
await p.waitForFunction('window.__marks && window.__marks.firstFrame !== undefined', null, { timeout: 300000 })
for (const [la,lo] of hops){ await p.evaluate(`window.__jump(${la},${lo})`); await p.waitForTimeout(12000) }
await p.evaluate('gc(),gc()')
const r = await p.evaluate(`(()=>{const s=window.__scene;const seen=new Set();const out=[];for(const t of s.textures){const it=t.getInternalTexture&&t.getInternalTexture();if(!it||seen.has(it))continue;seen.add(it);const mb=it.width*it.height*Math.max(1,it.depth||1)*(it.is6Sides?6:1)*4*(it.generateMipMaps?1.33:1)/1048576;out.push([mb, (t.name||t.url||'?').replace(/^.*\\/(?=[^/]+\\/[^/]+$)/,'').slice(0,70)+' '+it.width+'x'+it.height+(it.depth>1?'x'+it.depth:'')+' '+t.getClassName()])}
 out.sort((a,b)=>b[0]-a[0]); const groups=new Map(); for(const [mb,n] of out){const k=n.replace(/[0-9_-]+(?=\\.|\\s)/g,'#').split(' ')[0].replace(/\\/[^/]*$/,'/').slice(0,40); const g=groups.get(k)??[0,0]; g[0]+=mb; g[1]++; groups.set(k,g)}
 const mats=new Map(); for(const m of s.materials){const k=m.getClassName()+':'+(m.name||'').replace(/[0-9]+/g,'#').slice(0,40); mats.set(k,(mats.get(k)??0)+1)}
 return {top:out.slice(0,25).map(x=>x[0].toFixed(1)+' '+x[1]), groups:[...groups].sort((a,b)=>b[1][0]-a[1][0]).slice(0,15).map(([k,[mb,c]])=>mb.toFixed(1)+' MB '+c+'x '+k), mats:[...mats].sort((a,b)=>b[1]-a[1]).slice(0,25).map(([k,c])=>c+' '+k)}})()`)
console.log(r.top.join('\n')); console.log('--groups'); console.log(r.groups.join('\n')); console.log('--materials'); console.log(r.mats.join(' | '))
await b.close()
