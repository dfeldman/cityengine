cd /Users/OWNER/cityengine/.claude/worktrees/port-traced/port
D() { python3 -c "
import sys; sys.argv=['x','status','--at=statues']
g={'__file__':'$PWD/tools/ml1-live.py','__name__':'x'}; src=open('tools/ml1-live.py').read().split('if a[0] == ')[0]; exec(compile(src,'l','exec'),g); g['data']('$1')"; }
D paris-centre; ssh ml1.internal 'rm -f /scratch/ce/game/statues/at-paris-centre.tsv*'; zsh build/live/statues-open.sh paris-centre
python3 build/live/statue-shots.py paris-centre build/live/sr7.jpg 48.866520,2.320606,136,8 48.866191,2.322684,209,8 48.864233,2.321251,51,8 48.865104,2.319570,44,8 jean-baptiste-colbert-l-organisateur::2.2 statue-de-valentin-hauy:180
python3 build/live/statue-shots.py paris-centre build/live/sr8.jpg cleopatre-du-belvedere:180 la-grande-ombre-l-ombre statue-de-jean-jaures-courbevoie enfants-du-monde-01
scp -q 'ml1.internal:/scratch/ce/game/statues/at-paris-centre.tsv*' build/live/
python3 tools/ml1-live.py stop --at=statues
