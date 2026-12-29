cd /Users/OWNER/cityengine/.claude/worktrees/port-traced/port || exit 1
one() { python3 tools/ml1-live.py start paris-centre --at=kiosk --on=rent --no-build --view=1 $2; zsh build/live/kiosk/shots.sh 9 >/dev/null; sleep 60; zsh build/live/kiosk/shots.sh $1; python3 tools/ml1-live.py log --at=kiosk 2>/dev/null | grep -a "FURNCLOSE" | tail -4; python3 tools/ml1-live.py stop --at=kiosk; }
one 3 GP_TIME=day; one 4 GP_TIME=night
python3 -I - <<'P'
from PIL import Image
v=lambda n,k:(lambda im:im.crop((k%2*500,k//2*312,k%2*500+500,k//2*312+312)))(Image.open(f'build/live/kiosk/s{n}-full.jpg'))
S=Image.new('RGB',(1000,936))
for i,(n,k) in enumerate([(0,0),(3,0),(0,1),(3,1),(4,0),(3,3)]): S.paste(v(n,k),(i%2*500,i//2*312))
S.save('build/live/kiosk.jpg',quality=86)
P
