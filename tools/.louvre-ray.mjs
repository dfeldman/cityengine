import { chromium } from 'playwright'
import { readFileSync, writeFileSync } from 'node:fs'
const [X0,X1,Z0,Z1] = (process.env.BOX ?? '-1000,450,-220,460').split(',').map(Number)
const ride = JSON.parse(readFileSync('/Users/dfeldman/cityengine/public/cities/paris-centre/v3/ride-bike.json','utf8'))
const edges = []
for (const e of ride.edges) { const p=[]; for (let i=0;i<e.points.length;i+=2) p.push([e.points[i],e.points[i+1]])
  if (e.tunnel || e.bore) continue
  if (p.some(([x,z])=>x>X0&&x<X1&&z>Z0&&z<Z1)) edges.push({ id:e.id, name:e.name??'', kind:e.kind??'', bridge:!!e.bridge, p }) }
console.log(edges.length, 'edges')
const b = await chromium.launch({ args: ['--use-gl=angle','--use-angle=metal','--ignore-gpu-blocklist'] })
const page = await b.newPage({ viewport:{width:480,height:300} })
page.on('pageerror', e=>console.log('threw', e.message.slice(0,120)))
await page.goto('http://localhost:5200/dash.html?city=paris-centre&freeze=1&without=life')
await page.waitForFunction('window.gameReady === true', null, { timeout: 240000 })
const out = []
for (let x=X0; x<=X1; x+=150) for (let z=Z0; z<=Z1; z+=150) { console.log('tile',x,z, out.length);
  await page.evaluate(([x,z])=>window.__viewLocal([x+40,70,z+40],[x,0,z]), [x,z])
  await page.waitForTimeout(400)
  await page.waitForFunction('window.__cityIdle && window.__cityIdle()', null, { timeout: 12000 }).catch(()=>{})
  const mine = edges.filter(e=>e.p.some(([a,c])=>a>=x-75&&a<x+75&&c>=z-75&&c<z+75));
  const r = await page.evaluate(([es, x, z]) => {
    const S = window.__scene, T = window.__city.terrain, B = window.BABYLON
    const V = S.meshes[0].position.constructor
    const Ray = S.createPickingRay(0,0,null,null).constructor
    const SKIP = new Set(['ground','sky','birds','skyline','grassShells','grassCards','farmass','water','rotor','pathsoft','areas','markings','road','street','shadow','ivy','flatroad','metrosigns','signs','roadsigns','fringe','fringe-roof','trees','plants','courts','riderBike','sign','wallace-water','player','npc','crowd','cars','traffic','lamps','litter','leaves']); const skip = { test: (n) => SKIP.has(n.split(/[:_. ]/)[0]) }
    const hits = []; const rej = window.__rej ?? (window.__rej = new Set())
    for (const e of es) for (let i=1;i<e.p.length;i++) {
      const [ax,az]=e.p[i-1],[bx,bz]=e.p[i]; const len=Math.hypot(bx-ax,bz-az); if (len<0.1) continue
      for (let t=0;t<len;t+=1.5){ const px=ax+(bx-ax)*t/len, pz=az+(bz-az)*t/len
        if (px<x-75||px>=x+75||pz<z-75||pz>=z+75) continue
        const g=T.heightAt(px,pz); const dx=(bx-ax)/len, dz=(bz-az)/len
        for (const h of [0.3, 1.0, 2.0]) {
          const ray=new Ray(new V(px,g+h,pz), new V(dx,0,dz), Math.min(1.5,len-t)+0.3)
          const pk=S.pickWithRay(ray, m=>{ if(!(m.isEnabled() && m.isVisible)) return false; if (skip.test(m.name)) { rej.add(m.name.split(/[:_. ]/)[0]); return false } return true })
          if (pk && pk.hit) { hits.push([e.id, Math.round(px), Math.round(pz), pk.pickedMesh.name.slice(0,50), h]); break }
        } } }
    return hits }, [mine, x, z])
  out.push(...r)
}
console.log('rejected prefixes', JSON.stringify(await page.evaluate(()=>[...window.__rej])))
await b.close()
const agg = new Map()
for (const [id,x,z,m] of out) { const k=id+'|'+m; const a=agg.get(k)??{n:0,x,z}; a.n++; agg.set(k,a) }
const nm = new Map(edges.map(e=>[e.id,e]))
const lines=[...agg].sort((a,b)=>b[1].n-a[1].n).map(([k,a])=>{const [id,m]=k.split('|'); const e=nm.get(Number(id)); return `${id}\t${e.kind}\t${e.name}\t${e.bridge?'BR':''}\t${a.n}\t${m}\t@${a.x},${a.z}`})
writeFileSync(process.env.OUT ?? '/private/tmp/claude-501/s/772031382833/scratchpad/rayhits.txt', lines.join('\n'))
console.log(lines.length, 'hit groups')
