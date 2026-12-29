import sys,os,json
sys.path.insert(0,'build/live/tripo'); from render import *
K=os.path.expanduser('~/assetkit'); R=json.load(open('build/live/tripo/list.json')); h=json.load(open('build/live/tripo/harvest.json'))
J={m['id']:m for m in json.load(open(K+'/models/sf-models.json'))['models']}
def sheet(ids,out,S=100):
    W=Image.new('RGB',(S*4,(S+11)*len(ids)),'white'); D=ImageDraw.Draw(W)
    for r,i in enumerate(ids):
        y=r*(S+11); D.text((2,y),i,fill='black'); y+=11
        cells=[]
        try:
            p=source(i,R,J); W.paste(view(points(p,50000),J.get(i,{}).get('front','-x'),S,90),(0,y))
        except Exception as e: D.text((2,y+40),str(e)[:16],fill='red')
        d=h[i]['dir']
        if d:
            for k,f in enumerate([f for f in h[i]['imgs'] if f[0].isdigit()][:3]):
                im=Image.open(f'{K}/{d}/{f}').convert('RGB'); im.thumbnail((S,S)); W.paste(im,((k+1)*S,y))
    W.save(out,quality=80)
sheet(sys.argv[2:],sys.argv[1])
