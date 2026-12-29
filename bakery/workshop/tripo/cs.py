import sys,json,hashlib,os; sys.path.insert(0,'build/live/tripo'); from render import *
K=os.path.expanduser('~/assetkit'); R=json.load(open('build/live/tripo/list.json')); J={m['id']:m for m in json.load(open(K+'/models/sf-models.json'))['models']}
C=json.load(open('build/live/tripo/cand.json')); F=json.load(open('build/live/tripo/info.json'))
def thumbs(i): return [(t,p) for t in C.get(i,[]) for p in ['build/live/tripo/thumbs/'+hashlib.md5(t.encode()).hexdigest()[:10]+'.jpg'] if os.path.exists(p)]
def sheet(ids,out,S=80):
    W=Image.new('RGB',(S*5,(S*2+11)*len(ids)),'white'); D=ImageDraw.Draw(W)
    for r,i in enumerate(ids):
        y=r*(S*2+11); D.text((2,y),i,fill='black'); y+=11
        p=source(i,R,J); front=J.get(i,{}).get('front') or (R[i]['extra'] or {}).get('model',{}).get('front','-x')
        try:
            pts=points(p,30000); W.paste(view(pts,front,S),(0,y)); W.paste(view(pts,front,S,90),(0,y+S))
        except Exception as e: D.text((2,y+30),str(e)[:12],fill='red')
        for k,(t,f) in enumerate(thumbs(i)[:8]):
            im=Image.open(f).convert('RGB'); im.thumbnail((S,S-9)); x=S*(1+k%4); yy=y+S*(k//4); W.paste(im,(x,yy)); D.text((x+1,yy+S-10),str(k+1),fill='black')
    W.save(out,quality=80)
sheet(sys.argv[2:],sys.argv[1])
