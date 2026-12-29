// ultra tier, hop the rider around; per hop: retained JS heap, external (ArrayBuffer) bytes, GPU vb/ib/tex, meshes
import { chromium } from 'playwright'
const city=process.argv[2]
const PL={'paris-centre':[[48.8606,2.3376],[48.8584,2.2945],[48.8738,2.2950],[48.8530,2.3499],[48.8462,2.3371],[48.8867,2.3431],[48.8656,2.3212]],
'san-francisco':[[37.7955,-122.3937],[37.8024,-122.4058],[37.7599,-122.4148],[37.7793,-122.4193],[37.8087,-122.4098],[37.7880,-122.4075]]}[city]
const b = await chromium.launch({ args: ['--use-gl=angle','--use-angle=metal','--ignore-gpu-blocklist','--js-flags=--expose-gc'] })
const p = await b.newPage({ viewport: { width: 390, height: 844 } })
const cdp = await p.context().newCDPSession(p)
await p.goto(`http://localhost:${process.env.PORT??5310}/dash.html?city=${city}&tier=ultra${process.env.Q?'&'+process.env.Q:''}`)
await p.waitForFunction('window.__marks && window.__marks.firstFrame !== undefined', null, { timeout: 300000 })
const M=`(()=>{const s=window.__scene;let tex=0,nt=0;const seen=new Set();for(const t of s.textures){const it=t.getInternalTexture&&t.getInternalTexture();if(!it||seen.has(it))continue;seen.add(it);nt++;tex+=it.width*it.height*Math.max(1,it.depth||1)*(it.is6Sides?6:1)*4*(it.generateMipMaps?1.33:1)}let vb=0,ib=0,cpu=0;const sb=new Set();for(const ge of s.geometries){for(const k of ge.getVerticesDataKinds()){const v=ge.getVertexBuffer(k);const bb=v?.getBuffer();if(bb&&!sb.has(bb)){sb.add(bb);vb+=bb.capacity||0}const d=v?.getData?.();if(d&&d.byteLength)cpu+=d.byteLength}const ix=ge.getIndices(false,true);if(ix)ib+=ix.byteLength??ix.length*4}return [s.meshes.length,s.materials.length,nt,tex/1048576|0,vb/1048576|0,ib/1048576|0,cpu/1048576|0]})()`
const row=async(tag)=>{await p.evaluate('gc(),gc()');const u=await cdp.send('Runtime.getHeapUsage');const g=await p.evaluate(M);
 const tot=u.usedSize/1048576+(u.backingStorageSize??0)/1048576+g[3]+g[4]+g[5]
 console.log(`${tag.padEnd(8)} heap ${u.usedSize/1048576|0} ext ${(u.backingStorageSize??0)/1048576|0} | meshes ${g[0]} mats ${g[1]} tex ${g[2]}/${g[3]}MB vb ${g[4]} ib ${g[5]} cpuVtx ${g[6]} | SUM ${tot|0}`);return tot}
let mx=await row('start')
for (const [la,lo] of PL){ await p.evaluate(`window.__jump(${la},${lo})`); await p.waitForTimeout(Number(process.env.HOP??12)*1000); mx=Math.max(mx,await row(`${la.toFixed(3)}`)) }
console.log(`${city} ${process.env.Q??''} MAX SUM ${mx|0}`)
await b.close()
