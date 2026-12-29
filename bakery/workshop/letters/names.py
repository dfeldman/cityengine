import json,glob,re,sys
for f in sorted(glob.glob('public/landmarks/**/*.json',recursive=True)):
    if re.search('statue|mosaic|fountain|info|cemet|audit',f): continue
    try: d=json.load(open(f))
    except Exception: continue
    L=d if isinstance(d,list) else [x for v in d.values() if isinstance(v,list) for x in v]
    for e in L:
        if isinstance(e,dict) and re.search(sys.argv[1],str(e.get('name','')),re.I):
            o=e.get('osm'); print(f.split('landmarks/')[1][:-5],'|',e.get('name'),'|',e.get('procedural') or e.get('file') or e.get('look') or '-','|',(o or [''])[0] if not isinstance(o,str) else o,'|',e.get('lat',''),e.get('lon',''),'h',e.get('height',''))
