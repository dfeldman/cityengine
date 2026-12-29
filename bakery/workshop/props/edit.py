p='build/live/props/fit.py'; s=open(p).read()
a="h = float(h); tris = int(tris)"; assert a in s
s=s.replace(a,"h = float(h); tris = int(y[1]) if len(y) > 1 else int(tris)",1).replace("yaw = ((float(y[0]) if y else 180)","yaw = ((float(y[0]) if y and y[0] else 180)",1)
s=s.replace("NAME:huny|trel[:YAW]","NAME:huny|trel[:YAW[:TRIANGLES]]",1); open(p,'w').write(s)
