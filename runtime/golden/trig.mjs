// Dumps Math.sin / Math.cos for ~1M arguments as hex bits (arg, sin, cos: 3 x u64 LE per record) to runtime/build/trig.bin.
// Usage: node runtime/golden/trig.mjs [out.bin]            (this Node)
//        node runtime/golden/trig.mjs --chrome [out.bin]   (Chromium via Playwright; same arguments)
// Arguments are deterministic (xorshift), so Node and Chrome dumps are directly comparable.
import fs from 'node:fs';
const args = process.argv.slice(2);
const chrome = args.includes('--chrome');
const out = args.find((a) => !a.startsWith('--')) ?? (chrome ? 'runtime/build/trig_chrome.bin' : 'runtime/build/trig.bin');
const N = 1_000_000;
const code = `(N) => {
  let s = 0x9e3779b97f4a7c15n; const M = (1n << 64n) - 1n;
  const next = () => { s ^= (s << 13n) & M; s ^= s >> 7n; s ^= (s << 17n) & M; return s; };
  const f64 = new Float64Array(1), u64 = new BigUint64Array(f64.buffer);
  const rnd = () => Number(next() >> 11n) / 9007199254740992;
  const P2 = Math.PI / 2;
  const xs = new Float64Array(N);
  for (let i = 0; i < N; i++) {
    const k = i % 5; let x;
    if (k === 0) x = (rnd() * 2 - 1) * 4 * Math.PI;
    else if (k === 1) x = (rnd() * 2 - 1) * 1e-3;
    else if (k === 2) x = (rnd() * 2 - 1) * 1e6;
    else if (k === 3) { const m = Math.round((rnd() * 2 - 1) * 2000); x = m * P2 + (rnd() * 2 - 1) * 1e-6; }
    else { u64[0] = next(); x = f64[0]; if (!isFinite(x)) x = 0.5; }
    xs[i] = x;
  }
  const out = new BigUint64Array(N * 3);
  for (let i = 0; i < N; i++) {
    f64[0] = xs[i]; out[i*3] = u64[0];
    f64[0] = Math.sin(xs[i]); out[i*3+1] = u64[0];
    f64[0] = Math.cos(xs[i]); out[i*3+2] = u64[0];
  }
  return out;
}`;
let buf;
if (!chrome) {
  const out64 = eval(code)(N);
  buf = Buffer.from(out64.buffer);
} else {
  const { chromium } = await import('playwright');
  const b = await chromium.launch();
  const p = await b.newPage();
  const arr = await p.evaluate(`(async()=>{const o=(${code})(${N});const u=new Uint8Array(o.buffer);let s='';for(let i=0;i<u.length;i+=32768)s+=String.fromCharCode.apply(null,u.subarray(i,i+32768));return btoa(s);})()`);
  buf = Buffer.from(arr, 'base64');
  console.log('chrome', await b.version());
  await b.close();
}
fs.mkdirSync(out.replace(/[^/]*$/, '') || '.', { recursive: true });
fs.writeFileSync(out, buf);
console.log('wrote', out, buf.length / 24, 'records');
