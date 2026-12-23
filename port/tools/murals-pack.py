#!/usr/bin/env python3
"""murals-pack.py — build/murals/NN.png -> public/murals/NN.webp (long side 1024, short side 1024 or 683)."""
import os; from PIL import Image
P = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); D = os.path.dirname(P) + '/public/murals'; os.makedirs(D, exist_ok=True); t = 0
for f in sorted(os.listdir(P + '/build/murals')):
    if not f.endswith('.png'): continue
    im = Image.open(f'{P}/build/murals/{f}').convert('RGB'); s = 1024 / max(im.size); im = im.resize((round(im.width * s), round(im.height * s)), Image.LANCZOS); o = f'{D}/{f[:-4]}.webp'; im.save(o, quality=82); t += os.path.getsize(o)
print(len(os.listdir(D)), 'murals', round(t / 1e6, 1), 'MB')
