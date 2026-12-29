# beat.py X.wav : tempo and first beat from the onset strength (numpy only)
import sys,wave,numpy as np
w=wave.open(sys.argv[1]); r=w.getframerate(); x=np.frombuffer(w.readframes(-1),np.int16).reshape(-1,2).mean(1)/32768; h=480; n=len(x)//h-4; W=np.hanning(2048)
S=np.array([np.log1p(50*np.abs(np.fft.rfft(W*x[i*h:i*h+2048]))) for i in range(n) if i*h+2048<=len(x)]); o=np.maximum(np.diff(S,axis=0),0).sum(1); o-=np.convolve(o,np.ones(40)/40,'same'); o=np.maximum(o,0); T=np.arange(len(o))*h/r+1024/r
best=max((abs((o*np.exp(-2j*np.pi*T*b/60)).sum())*(1 if 95<=b<=150 else .6),b) for b in np.arange(70,170,.05)); b=best[1]; ph=np.angle((o*np.exp(-2j*np.pi*T*b/60)).sum()); f=(-ph/(2*np.pi)*60/b)%(60/b)
e=[round(20*np.log10(np.sqrt((x[i*r:(i+1)*r]**2).mean())+1e-6)) for i in range(len(x)//r)]; print(sys.argv[1],f'{len(x)/r:.1f}s bpm {b:.2f} first beat {f:.3f} strength {best[0]/o.sum():.2f} dB a second',e)
