exec(open('build/live/tripo/cs2.py').read().split('def sheet')[0])
exec(open('build/live/tripo/map.py').read())
h=json.load(open('build/live/tripo/harvest.json'))
P={'ashurbanipal':0,'philo-farnsworth':1,'junipero-serra':0,'joseph-strauss':0,'clemenceau':3,'genie-liberte':1,'dewey-victory':0,'sun-yat-sen':2}
W=Image.new('RGB',(400,4*200),'white'); D=ImageDraw.Draw(W)
for k,(i,n) in enumerate(P.items()):
    t=C[i][n]; im=Image.open('build/live/tripo/thumbs/'+hashlib.md5(t.encode()).hexdigest()[:10]+'.jpg').convert('RGB'); im.thumbnail((200,188))
    x,y=200*(k%2),200*(k//2); W.paste(im,(x,y+11)); D.text((x+2,y),i,fill='black')
    f=F[t]; print(i,'|',t[:60],'|',f['by'][:30],'|',f['licence'],'| folder:',h[i]['map'].get('1','')[:40])
W.save('build/live/tripo/z.jpg')
