import { chromium } from 'playwright'
const city=process.argv[2]; const hops=JSON.parse(process.argv[3]); const pat=process.argv[4]
const b = await chromium.launch({ args: ['--use-gl=angle','--use-angle=metal','--ignore-gpu-blocklist'] })
const p = await b.newPage({ viewport: { width: 390, height: 844 } })
await p.goto(`http://localhost:${process.env.PORT??5310}/dash.html?city=${city}&tier=ultra${process.env.Q?'&'+process.env.Q:''}`)
await p.waitForFunction('window.__marks && window.__marks.firstFrame !== undefined', null, { timeout: 300000 })
for (const [la,lo] of hops){ await p.evaluate(`window.__jump(${la},${lo})`); await p.waitForTimeout(12000) }
const r = await p.evaluate(`(()=>{const s=window.__scene;const re=new RegExp(${JSON.stringify(pat)});const out=new Map();
for(const t of s.textures){if(!re.test(t.name||'')&&!re.test(t.url||''))continue; const users=s.materials.filter(m=>m.getActiveTextures&&m.getActiveTextures().includes(t)); for(const m of users){const ms=s.meshes.filter(x=>x.material===m||(x.material&&x.material.subMaterials&&x.material.subMaterials.includes(m))); const k=String(t.name||t.url||"?").slice(-40)+' | mat '+m.name+' | '+ms.length+' meshes: '+ms.slice(0,3).map(x=>{let a=x,ch=[];for(let i=0;i<4&&a;i++){ch.push(a.name);a=a.parent}return ch.join('<')+(x.isEnabled()?'':' (disabled)')+(x.metadata?' md:'+JSON.stringify(x.metadata).slice(0,60):'')}).join(' ;; '); out.set(k,1)}
 if(!users.length) out.set(String(t.name||t.url||"?").slice(-40)+' | NO MATERIAL', 1)}
return [...out.keys()].slice(0,25)})()`)
console.log(r.join('\n')); await b.close()
