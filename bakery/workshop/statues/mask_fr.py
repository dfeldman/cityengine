from PIL import Image,ImageDraw,ImageFilter,ImageChops
P={'fr1':[[9,37],[20,38.5],[33,40],[35.5,37],[39,37.5],[40,41],[50,41],[54,36],[55,30],[58,25],[63,24],[68,28],[70,32],[75,25],[85,13],[95,4],[99,5],[96,17],[92,23],[88,27],[88,31],[83,38],[79,48],[75,53],[74,58],[74,62],[69,68],[63,71],[62.5,77],[58.5,81],[55,85],[53.5,88.5],[49,88.5],[48,86.5],[44,84],[37,80],[36,76],[35.8,73],[32,69],[27,64],[26,58],[23,50],[19,50],[14,46],[14,41],[17,41],[9,39.5]],
'fr2':[[4,31],[15,32],[28,36.5],[33,38],[33,34],[37,34.5],[37,38],[48,39],[52,34],[54,28],[55,22],[62,19],[68,23],[69,26],[76,18],[84,8],[90,3],[93,5],[93,18],[91,23],[85,27],[85,33],[80,45],[78,53],[73.5,55],[76,60],[76,65],[73,71],[67,77],[65,84],[60,90],[57,95],[55,99],[43,99],[44,95],[43,91],[38,86],[35,83],[33.5,79],[32,75],[25,71],[21,65],[20,53],[16,48],[12,44],[9,41],[9,36],[14,35.5],[9,33.5],[4,33]]}
HOLES={'fr1':[[[38.7,71],[45,70],[46,72],[52,70.5],[55.5,72],[55,76],[51.5,80],[49,80],[43,76],[41,74]]],'fr2':[[[40.5,76],[44,75],[47,77],[52,81.5],[51,85],[47,89],[44,87.5],[39,81]],[[59.5,84],[62,83],[58,89],[53.5,94],[53,91],[56,87.5]]]}
for n in P:
    im=Image.open(f'src_{n}.png').convert('RGB'); W,H=im.size
    m=Image.new('L',(W,H),0); d=ImageDraw.Draw(m); sc=lambda q:[(x*W/100,y*H/100) for x,y in q]
    d.polygon(sc(P[n]),fill=255)
    for h in HOLES[n]: d.polygon(sc(h),fill=0)
    r,g,b=im.filter(ImageFilter.GaussianBlur(1.5)).split()
    if n=='fr1': sky=ImageChops.subtract(b,g).point(lambda v:255 if v>14 else 0)
    else: sky=ImageChops.darker(g.point(lambda v:255 if v>165 else 0),ImageChops.subtract(b,r,1,128).point(lambda v:255 if v>120 else 0))
    if n=='fr2': ImageDraw.Draw(sky).polygon(sc([[22,48],[40,50],[50,45],[70,50],[76,62],[66,80],[52,82],[44,74],[30,73],[22,66]]),fill=0)
    m=ImageChops.subtract(m,sky).filter(ImageFilter.MedianFilter(7)).filter(ImageFilter.MinFilter(3)).filter(ImageFilter.GaussianBlur(1.5))
    bb=m.getbbox(); im=im.crop(bb); m=m.crop(bb); o=Image.composite(im,Image.new('RGB',im.size,'white'),m); o.putalpha(m)
    s=int(max(im.size)*1.12); q=Image.new('RGBA',(s,s),(255,255,255,0)); q.paste(o,((s-im.width)//2,(s-im.height)//2)); q=q.resize((1024,1024),Image.LANCZOS)
    al=q.getchannel('A').point(lambda v:0 if v<16 else v); z=Image.composite(q,Image.new('RGBA',q.size,(255,255,255,0)),al.point(lambda v:255 if v else 0)); z.putalpha(al); z.save(f'cut/{n}.png')
sh=Image.new('RGB',(1000,500),(200,90,90))
for i,n in enumerate(P): c=Image.open(f'cut/{n}.png').resize((500,500)); sh.paste(c,(i*500,0),c)
sh.save('cuts2.jpg',quality=85)
