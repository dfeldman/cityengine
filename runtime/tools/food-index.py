#!/usr/bin/env python3
"""tools/food-index.py: public/food/index.json (what food_port.h reads) from build/live/food/orders.txt: an order's name, or its emoji, or * -> a model. A model that is not there gives its stand-in."""
import json, os
P = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'); D = P + '/../public/food'; o = []
STAND = {'macarons': 'eclairs', 'cookies': 'eclairs', 'dimsum': 'noodle-box', 'oysters': 'lobster-bag', 'seafood-tower': 'lobster-bag', 'lobster': 'lobster-bag', 'pita': 'burrito', 'tacos': 'burrito', 'breadbowl': 'cocotte', 'escargots': 'cocotte', 'sushi': 'bag-paper'}
BAD = set(open(D + '/redo.txt').read().split()) if os.path.exists(D + '/redo.txt') else set()
for l in open(P + '/build/live/food/orders.txt', encoding='utf8'):
    if l.startswith('#') or '|' not in l: continue
    k, m = (x.strip() for x in l.rstrip('\n').split('|')[:2]); m = m if m not in BAD and os.path.exists(f'{D}/{m}.glb') else STAND.get(m, 'bag-paper'); o.append({'order': k, 'file': m + '.glb'})
if not any(x['order'] == '*' for x in o): o.append({'order': '*', 'file': 'bag-paper.glb'})
json.dump({'orders': o}, open(D + '/index.json', 'w', encoding='utf8'), ensure_ascii=False, indent=0); print(len(o), 'orders,', len({x['file'] for x in o}), 'models')
