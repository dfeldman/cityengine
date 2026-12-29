# shoot.py out.jpg CITY LOG [names ...]: each sign from the street before it, at the place the game's own log gives (all seen in LOG)
import re,sys,subprocess,math,json
out,city,log=sys.argv[1:4]; pats=[p.lower() for p in sys.argv[4:]]; V=[]; S={}
for l in open(log,errors='replace'):
    m=re.search(r"\[letters\] (.*) #(\d+) (\w+) '(.*)' placed x=(\S+) y=(\S+) z=(\S+) over_street=(\S+) .*face=(\S+)",l)
    if m and (m[2]=='0'): S[m[1]]=(m[3],)+tuple(map(float,(m[5],m[6],m[7],m[8],m[9])))
for r in json.load(open('assets/signs/letters.json'))['signs']:   # (not placed yet: from the row)
    q=r['parts'][0]; y=q.get('y',14)
    if r['city'][:5]!=city[:5]: S.pop(r['name'],None); continue
    if r['name'] not in S: la,lo=r['at']; o=(37.793,-122.412) if city[0]=='s' else (48.8605,2.332); S[r['name']]=(q['kind'],(lo-o[1])*111319.5*math.cos(math.radians(o[0])),0,(la-o[0])*111319.5,y,r['face'])
for n,(k,x,y,z,o,f) in S.items():
    if pats and not any(p in n.lower() for p in pats): continue
    d=max(13,o*1.6+6); up=1.7; b=f+(40 if k=='blade' else 14)
    if o>60: d,up=130,o*.8
    elif k=='roof' and o>6: d,up=60,o+4
    O={'The Fillmore':dict(b=f-35,d=26),'Oracle Park':dict(b=f+25,d=45,up=6),'Huntington Hotel':dict(d=75,up=38,b=f+20),'Hotel Whitcomb':dict(b=f-30,d=34),'Zénith':dict(d=30,b=f+15),'Théâtre Mogador':dict(b=f-30,d=22),'Tommy\'s Joynt':dict(b=f+35),'Amoeba Music':dict(b=f-30),'Original Joe\'s':dict(b=f-35)}.get(n,{}); b,d,up=O.get('b',b),O.get('d',d),O.get('up',up)
    V.append(f"x={x:.1f} z={z:.1f} bearing={b%360:.0f} dist={d:.0f} up={up:.1f} aim={o+(3 if k=='blade' else 1):.1f} fov=50"); print(len(V)-1,n,flush=True)
    if n=='Huntington Hotel': V.append(f"x={x:.1f} z={z:.1f} bearing={(f+205)%360:.0f} dist=45 up={o+6:.1f} aim={o+1:.1f} fov=50"); print(len(V)-1,n,'from behind')
for i in range(0,len(V),12): subprocess.run(['python3','tools/ml1-live.py','shot',out if i==0 else out.replace('.jpg',f'_{i//12}.jpg'),*V[i:i+12],'--at=letters','--w=1200'])
