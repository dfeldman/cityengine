# The simple effects, calculated. Loops are built from whole cycles or periodic noise, so they have no seam.
import numpy as np, wave, sys
R=48000; out=sys.argv[1]; rng=np.random.default_rng(7)
def save(n,x,peak=.5):
    x=x/np.max(np.abs(x))*peak
    w=wave.open(f'{out}/{n}.wav','wb'); w.setnchannels(1); w.setsampwidth(2); w.setframerate(R); w.writeframes((x*32767).astype('<i2').tobytes()); w.close()
def noise(sec,shape):                       # periodic noise with a given spectrum
    n=int(sec*R); f=np.fft.rfftfreq(n,1/R); a=shape(np.maximum(f,1))
    return np.fft.irfft(a*np.exp(2j*np.pi*rng.random(len(f))),n)
def band(lo,hi,slope=0): return lambda f: (f/1000)**slope/(1+(lo/f)**4)/(1+(f/hi)**4)
t=lambda s: np.arange(int(s*R))/R
for i in range(6):                          # freewheel pawl: a tick and its small rebound
    u=t(.03); x=np.zeros(len(u))
    for at,g in ((0,1),(.004+.001*rng.random(),.35)):
        v=np.maximum(u-at,0); on=u>=at
        for f,d,a in ((2600,.0035,.5),(4300,.0025,1),(7100,.0015,.6)):
            x+=on*g*a*np.sin(2*np.pi*f*(1+.05*rng.normal())*v)*np.exp(-v/d)
        x+=on*g*.5*rng.normal(size=len(u))*np.exp(-v/.0006)
    save(f'freewheel-click-{i+1}',x)
def horn(freq):                             # frequency per sample -> a hard-driven horn speaker
    p=2*np.pi*np.cumsum(freq)/R; return np.tanh(2.5*(np.sin(p)+.35*np.sin(2*p)+.2*np.sin(3*p)))
save('siren-fr-police',horn(np.where((t(8)%1.0)<.5,435.,580.)))
def whole(f):                               # whole number of cycles over the loop
    c=f.sum()/R; return f*round(c)/c
save('siren-us-wail',horn(whole(650+750*(.5-.5*np.cos(2*np.pi*t(9)/4.5))**.8)))
save('siren-us-yelp',horn(whole(650+750*(.5-.5*np.cos(2*np.pi*t(6)/.3)))))
save('air-past-ears',noise(12,band(40,420,-.6))*(1+.25*np.sin(2*np.pi*t(12)/4)+.15*np.sin(2*np.pi*t(12)/1.5)))
save('tyre-smooth',noise(8,band(250,2600,-.4)))
u=t(4); save('electric-car',sum(a*np.sin(2*np.pi*f*u) for f,a in ((220,.5),(440,.35),(1100,.12),(2200,.05)))+.6*noise(4,band(120,900,-.5))/np.std(noise(4,band(120,900,-.5))))
