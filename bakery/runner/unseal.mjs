// Opens a sealed file of assetmgr's bucket: node unseal.mjs IN OUT, with the key in ASSETMGR_SEAL_KEY.
// "AMSL", version 1, key id (4), nonce (12), the encrypted bytes, tag (16); AES-256-GCM, the first 9 bytes are signed too.
import { createDecipheriv, createHash } from 'node:crypto';
import { readFileSync, writeFileSync } from 'node:fs';

const [, , from, to] = process.argv;
const key = (process.env.ASSETMGR_SEAL_KEY ?? '').trim();
const fail = (why) => { console.error(why); process.exit(1); };
if (!/^[0-9a-f]{64}$/i.test(key)) fail('ASSETMGR_SEAL_KEY is not a key of 64 hex digits');
const secret = Buffer.from(key, 'hex');
const b = readFileSync(from);
if (b.length < 37 || b.toString('latin1', 0, 4) !== 'AMSL' || b[4] !== 1) fail('not a sealed file');
if (!createHash('sha256').update('assetmgr-key-id').update(secret).digest().subarray(0, 4).equals(b.subarray(5, 9))) fail('sealed with another key');
const d = createDecipheriv('aes-256-gcm', secret, b.subarray(9, 21));
d.setAAD(b.subarray(0, 9));
d.setAuthTag(b.subarray(b.length - 16));
try {
  writeFileSync(to, Buffer.concat([d.update(b.subarray(21, b.length - 16)), d.final()]));
} catch {
  fail('damaged, or sealed with another key');
}
