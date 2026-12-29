# on ml1, in /scratch/ce/keep/trailer-takes: python3 edit2.py short|vertical|splash : cuts hd2|v2/<shot>/f%04d.jpg by cut.txt (order|shot|first second|beats in short, 0 = not|small line|title|splash yes/no), hard cuts on the beat of b.wav
import os, subprocess, sys
kind=sys.argv[1]; V=kind=='vertical'; S=kind=='splash'; T='v' if V else 'h'; src='v2' if V else 'hd2'; BEAT=60/116.15; FIRST=float(os.environ.get('FIRST','8.23')); BODY=32
C=[l.rstrip('\n').split('|') for l in open('cut.txt') if l.strip() and l[0]!='#']; 
for c in C: c[2]=c[2].split('/')[-1 if V else 0]; c[3]=c[3].split('/')[-1 if V else 0]
C=[c for c in C if (c[6]=='y' if S else int(c[3])>0)]

W,H=(1080,1920) if V else (1920,1080); X=0.45; SL=3.9; ENDB=8; A=[]; F=[]; n=0
def inp(*a):
    global n
    A.extend(a); n+=1; return n-1
GRADE='scale=in_color_matrix=bt601:out_color_matrix=bt709:in_range=full:out_range=tv,format=yuv420p,eq=gamma=1.13:contrast=1.03:saturation=1.06'
def crop(c):
    q=c[8] if V and len(c)>8 else c[7] if not V and len(c)>7 else ''
    if not q: return ''
    w,x,y=map(float,q.split(',')); return f'crop={int(W*w/2)*2}:{int(H*w/2)*2}:{int(W*x)}:{int(H*y)},scale={W}:{H}:flags=lanczos,setsar=1,'
seg=[]; at=[]; fr=0; beats=0
for i,c in enumerate(C):
    if S: N=round(SL*30)
    else: beats+=int(c[3]); N=round(beats*BEAT*30)-fr
    at.append(fr/30); fr+=N; L=N/30
    k=inp('-framerate','30','-start_number',str(1+int(float(c[2])*30)),'-i',f'{src}/{c[1]}/f%04d.jpg'); F.append(f'[{k}:v]trim=end_frame={N},setpts=PTS-STARTPTS,{crop(c)}{GRADE},fps=30,settb=1/30[r{i}]'); last=f'r{i}'
    def over(pic,a,b):
        global last
        p=inp('-loop','1','-framerate','30','-t',f'{L:.3f}','-i',f'text/{pic}-{T}.png'); F.append(f'[{p}:v]format=rgba,fade=in:st={a:.2f}:d=0.2:alpha=1,fade=out:st={b:.2f}:d=0.2:alpha=1[t{p}];[{last}][t{p}]overlay=format=auto:shortest=0:eof_action=pass,format=yuv420p,settb=1/30[o{p}]'); last=f'o{p}'
    if i==0 and not S: over('title',.15,L-.25)
    elif c[5]: over(c[1],.1,L-.3)
    seg.append(last)
if not S:
    N=round((beats+ENDB)*BEAT*30)-fr; e=inp('-loop','1','-framerate','30','-t',f'{N/30:.3f}','-i',f'text/end-{T}.png'); F.append(f'[{e}:v]format=yuv420p,fps=30,settb=1/30,fade=in:st=0:d=0.2[end]'); tot=(fr+N)/30
    F.append(''.join(f'[{s}]' for s in seg+['end'])+f'concat=n={len(seg)+1}:v=1:a=0,format=yuv420p[vout]')
else:
    cur=seg[0]; t=SL
    for i,s in enumerate(seg[1:]): F.append(f'[{cur}][{s}]xfade=transition=fade:duration={X}:offset={t-X:.3f}[x{i}]'); cur=f'x{i}'; t+=SL-X
    F.append(f'[{cur}]split[pa][pb];[pa]trim=start={X},setpts=PTS-STARTPTS,settb=1/30[ma];[pb]trim=duration={X},setpts=PTS-STARTPTS,settb=1/30[mb];[ma][mb]xfade=transition=fade:duration={X}:offset={t-2*X:.3f},scale=1280:720:flags=lanczos,format=yuv420p[vout]'); tot=t-X
M=['-map','[vout]']
if not S:
    a=[]
    for i,c in enumerate(C):
        w=f'hd2/{c[1]}/s.wav'
        if os.path.exists(w):
            d=float(subprocess.run(['ffprobe','-v','error','-show_entries','format=duration','-of','csv=p=0',w],capture_output=True,text=True).stdout or 0); L=int(c[3])*BEAT; pic=len([f for f in os.listdir(f'hd2/{c[1]}') if f[0]=='f' and f.endswith('.jpg')])/30; sk=max(0,d-pic-.1)+float(c[2])
            k=inp('-ss',f'{sk:.2f}','-t',f'{L:.3f}','-i',w); ms=int(at[i]*1000); F.append(f'[{k}:a]aformat=sample_rates=48000:channel_layouts=stereo,loudnorm=I=-20:TP=-3,aresample=48000,afade=in:d=0.06,afade=out:st={L-.08:.3f}:d=0.08,adelay={ms}|{ms}[s{i}]'); a.append(f'[s{i}]')
    mus='nomusic' not in sys.argv
    if a: F.append(''.join(a)+f'amix=inputs={len(a)}:normalize=0,loudnorm=I={-22 if mus else -16}:TP=-2,aresample=48000[st]')
    if mus:
        need=beats+4; m1=BODY*BEAT; rest=(need-BODY)*BEAT; k=inp('-i','b.wav'); j=inp('-i','b.wav'); b0=FIRST+(BODY-(need-BODY))*BEAT   # body once, then its last beats again, which run into the piece's own ending
        F.append(f'[{k}:a]atrim=start={FIRST}:duration={m1:.4f},asetpts=PTS-STARTPTS,aresample=48000[m1];[{j}:a]atrim=start={b0:.4f}:duration={rest+3.8:.4f},asetpts=PTS-STARTPTS,aresample=48000[m2];[m1][m2]concat=n=2:v=0:a=1,loudnorm=I=-16:TP=-2,aresample=48000[mu]'); F.append('[mu][st]amix=inputs=2:normalize=0:duration=longest[mx]' if a else '[mu]anull[mx]')
    F.append(f'[{"mx" if mus else "st"}]loudnorm=I=-16:TP=-1.5:LRA=11,aresample=48000,apad,atrim=duration={tot:.3f},afade=out:st={tot-.8:.2f}:d=0.8[aout]'); M+=['-map','[aout]','-c:a','aac','-b:a','192k']
out='out/trailer-'+kind+('-nomusic' if 'nomusic' in sys.argv else '')+'.mp4'; os.makedirs('out',exist_ok=True)
q=['-crf','25','-maxrate','2300k','-bufsize','4600k'] if S else ['-crf','18','-maxrate','16M','-bufsize','32M']
r=subprocess.run(['nice','-n','15','ffmpeg','-v','error','-y',*A,'-filter_complex',';'.join(F),*M,'-c:v','libx264','-preset','slow','-threads','8',*q,'-pix_fmt','yuv420p','-colorspace','bt709','-color_primaries','bt709','-color_trc','bt709','-r','30','-t',f'{tot:.3f}','-movflags','+faststart',out],capture_output=True,text=True)
print(out,f'{tot:.1f}s',os.path.getsize(out)//1000 if os.path.exists(out) else '-',r.stderr[-500:])
