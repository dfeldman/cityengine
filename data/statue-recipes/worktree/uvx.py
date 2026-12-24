import numpy as np,xatlas
d=np.load(__import__('os').environ.get('UVDIR','/scratch/bh')+'/uv_in.npz'); a=xatlas.Atlas(); a.add_mesh(d['v'].astype(np.float32),d['f'].astype(np.uint32)); c=xatlas.ChartOptions(); p=xatlas.PackOptions(); p.resolution=int(d['t']); p.padding=3; p.bilinear=True
a.generate(c,p); vm,ix,uv=a[0]; assert len(ix)==len(d['f']); np.save(__import__('os').environ.get('UVDIR','/scratch/bh')+'/uv_out.npy',uv[ix].reshape(-1,2))
