# python3 -I edit.py short|vertical|splash [music.wav] : cuts takes/<hd|v>/<shot>/f%04d.jpg by cut.txt, crossfades, chyrons, title, end card; street sound from s.wav (horizontal takes)
import os, subprocess, sys
os.chdir(os.path.dirname(os.path.abspath(__file__))); kind=sys.argv[1]; music=sys.argv[2] if len(sys.argv)>2 else None
C=[l.strip('\n').split('|') for l in open('cut.txt') if l.strip() and l[0]!='#']; V=kind=='vertical'; S=kind=='splash'
if not S: C=[c for c in C if c[3]=='y']
W,H=(1080,1920) if V else (1920,1080); L=5.0 if S else 3.6; X=0.45; END=4.5 if S else 3.8; T='v' if V else 'h'; src='v' if V else 'hd'
A=[]; F=[]; n=0; seg=[]
def inp(*a):
    global n
    A.extend(a); n+=1; return n-1
GRADE='scale=in_color_matrix=bt601:out_color_matrix=bt709:in_range=full:out_range=tv,format=yuv420p,eq=gamma=1.13:contrast=1.03:saturation=1.05'
for i,c in enumerate(C):
    k=inp('-framerate','30','-start_number',str(1+int(float(c[2])*30)),'-t',str(L),'-i',f'takes/{src}/{c[1]}/f%04d.jpg'); F.append(f'[{k}:v]trim=duration={L},setpts=PTS-STARTPTS,{GRADE},format=yuv420p,fps=30,settb=1/30[r{i}]'); last=f'r{i}'
    def over(pic,a,b):
        global last
        p=inp('-loop','1','-framerate','30','-t',str(L),'-i',f'text/{pic}-{T}.png'); F.append(f'[{p}:v]format=rgba,fade=in:st={a:.2f}:d=0.35:alpha=1,fade=out:st={b:.2f}:d=0.35:alpha=1[t{p}];[{last}][t{p}]overlay=format=auto,format=yuv420p,settb=1/30[o{p}]'); last=f'o{p}'
    if i==0: over('title',.2,2.4)
    elif c[5]: over(c[1],.45,L-.95)
    seg.append(last)
e=inp('-loop','1','-framerate','30','-t',str(END),'-i',f'text/end-{T}.png'); F.append(f'[{e}:v]format=yuv420p,fps=30,settb=1/30[end]'); seg.append('end')
cur=seg[0]; t=L
for i,s in enumerate(seg[1:]):
    F.append(f'[{cur}][{s}]xfade=transition=fade:duration={X}:offset={t-X:.3f}[x{i}]'); cur=f'x{i}'; t+=(END if s=='end' else L)-X
if S:   # the loop: the end card goes over into the first picture's first half second, which is cut off the front
    F.append(f'[{cur}]split[pa][pb];[pa]trim=start={X},setpts=PTS-STARTPTS,settb=1/30[ma];[pb]trim=duration={X},setpts=PTS-STARTPTS,settb=1/30[mb];[ma][mb]xfade=transition=fade:duration={X}:offset={t-2*X:.3f}[lo]'); cur='lo'; t-=X
F.append(f'[{cur}]'+('scale=1280:720:flags=lanczos,' if S else '')+'format=yuv420p[vout]'); M=['-map','[vout]']; a=[]
if not S:
    for i,c in enumerate(C):
        w=f'takes/hd/{c[1]}/s.wav'
        if os.path.exists(w): sk=max(0,float(subprocess.run(['ffprobe','-v','error','-show_entries','format=duration','-of','csv=p=0',w],capture_output=True,text=True).stdout or 0)-6.1)+float(c[2]); k=inp('-ss',f'{sk:.2f}','-t',str(L),'-i',w); st=int(i*(L-X)*1000); F.append(f'[{k}:a]aformat=sample_rates=48000:channel_layouts=stereo,afade=in:d={X},afade=out:st={L-X}:d=0.45,adelay={st}|{st}[a{i}]'); a.append(f'[a{i}]')
    if a: F.append(''.join(a)+f'amix=inputs={len(a)}:normalize=0,'+('loudnorm=I=-24:TP=-3,' if music else '')+'aresample=48000[st]')
    if music: k=inp('-t',f'{t:.2f}','-i',music); F.append(f'[{k}:a]aformat=sample_rates=48000:channel_layouts=stereo,loudnorm=I=-15:TP=-2,aresample=48000[mu]'+(';[mu][st]amix=inputs=2:normalize=0:duration=first[mx]' if a else ';[mu]anull[mx]'))
    if a or music: F.append(f'[{"mx" if music else "st"}]loudnorm=I=-14:TP=-1.5:LRA=11,aresample=48000,apad,atrim=duration={t:.2f},afade=out:st={t-1.5:.2f}:d=1.5[aout]'); M+=['-map','[aout]','-c:a','aac','-b:a','192k']
out='out/'+{'short':'trailer-short','vertical':'trailer-vertical','splash':'trailer-splash'}[kind]+('' if S or music else '-nomusic')+'.mp4'
q=['-crf','24','-maxrate','2600k','-bufsize','5200k'] if S else ['-crf','18','-maxrate','16M','-bufsize','32M']
r=subprocess.run(['nice','-n','15','ffmpeg','-v','error','-y',*A,'-filter_complex',';'.join(F),*M,'-c:v','libx264','-preset','slow','-threads','4',*q,'-pix_fmt','yuv420p','-colorspace','bt709','-color_primaries','bt709','-color_trc','bt709','-r','30','-t',f'{t:.3f}','-movflags','+faststart',out],capture_output=True,text=True)
print(out,f'{t:.1f}s',r.stderr[-600:])
