# depth.py FILE YAW HEIGHT ... : depth in metres of a thinned mesh once turned (fit.py puts standing parts over their middle with it)
import json, math, struct, sys, numpy as np
for f, y, h in zip(*[iter(sys.argv[1:])] * 3):
    b = open(f, 'rb').read(); L = struct.unpack('<I', b[12:16])[0]; j = json.loads(b[20:20 + L]); a = j['accessors'][j['meshes'][0]['primitives'][0]['attributes']['POSITION']]; v = j['bufferViews'][a['bufferView']]
    p = np.frombuffer(b, '<f4', a['count'] * 3, 28 + L + v.get('byteOffset', 0) + a.get('byteOffset', 0)).reshape(-1, 3); t = math.radians(float(y)); print(round(float(np.ptp(math.sin(t) * p[:, 0] - math.cos(t) * p[:, 2]) * float(h) / np.ptp(p[:, 1])), 3))
