O=/private/tmp/claude-501/s/488744139080/scratchpad/riders2; R=/scratch/ce/game/people/film
$O/l start ${CITY:-paris-centre} --on=ml1 --size=1600x1000 $EXTRA > $O/start.log 2>&1; tail -2 $O/start.log
$O/l go ${GO:-48.8603,2.3326} | tail -1
X="x=${XX:-44} z=${ZZ:--22}"
$O/l shot $O/${N:-k}1.jpg "$X car=28 bearing=140 dist=2.6 up=1.3 aim=.8" "$X car=28 bearing=265 dist=2.8 up=.9 aim=.75" "$X car=28 bearing=35 dist=2.6 up=1.3 aim=.8" "$X car=28 bearing=180 dist=1.5 up=1.2 aim=.8" --w=1600 | tail -1
ssh -n ml1.internal "mkdir -p $R; rm -f $R/*"; $O/l do "look off" "wait 1" "shot $R/a.png" "wait .3" "key h" "wait 1.5" "shot $R/b.png" "wait .3" "key h" "wait 1.5" "shot $R/c.png" "wait .3" | tail -1; rsync -a --delete ml1.internal:$R/ $O/film/; ls $O/film
[ -n "$JOG" ] && for i in 1 2; do python3 $O/film.py $O/jog$i.jpg "$X car=29 bearing=$((60+i*30)) dist=5 up=1.2 aim=.9 fov=30" dt=.09 frac=.5 hfrac=.95 lead=.8; done
[ -n "$MORE" ] && $O/l shot $O/${N:-k}2.jpg "$X car=29 bearing=30 dist=5 up=1.5 aim=1" "$X car=29 bearing=90 dist=6 up=1.5 aim=1" "ll=48.8603,2.3326 bearing=120 dist=14 up=2 aim=1.2" "ll=48.8603,2.3326 bearing=300 dist=14 up=2 aim=1.2" --w=1400 | tail -1
$O/l stop | tail -1
