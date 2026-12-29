import sys,struct,collections
b=open(sys.argv[1],'rb').read();p=4
for c in range(20):
    p+=20
    for l in range(3):
        nv,ni=struct.unpack_from('<2I',b,p);p+=8;v=[struct.unpack_from('<5f4b4B2f',b,p+36*i) for i in range(nv)];p+=36*nv;ix=struct.unpack_from('<%dI'%ni,b,p);p+=4*ni
        if c not in(17,3,8):continue
        k=collections.Counter();e=collections.Counter()
        up={}
        def f(x):
            up.setdefault(x,x)
            while up[x]!=x:x=up[x]
            return x
        pos=[tuple(round(a*2500) for a in q[:3]) for q in v]
        for t in range(0,ni,3):
            q=v[ix[t]];k['wheel' if q[11] else {17:'glass',27:'skin',28:'lamp'}[q[9]]]+=1
            r=[pos[ix[t+j]] for j in range(3)]
            up[f(r[0])]=f(r[1]);up[f(r[1])]=f(r[2])
            if not q[11]:
                for j in range(3):e[tuple(sorted((r[j],r[(j+1)%3])))]+=1
        print(c,l,dict(k),'rim edges',sum(x==1 for x in e.values()),'odd',sum(x>2 for x in e.values()),'pieces',len({f(x) for x in list(up)}))
