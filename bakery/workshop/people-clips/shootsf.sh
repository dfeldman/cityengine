O=/private/tmp/claude-501/s/488744139080/scratchpad/riders2; R=/scratch/ce/game/people/film
$O/l start san-francisco --on=ml1 --size=1600x1000 > $O/startsf.log 2>&1; tail -2 $O/startsf.log
$O/l go 37.7925,-122.4092 | tail -1; X="x=246 z=-56"
$O/l shot $O/sf1.jpg "$X car=28 bearing=140 dist=2.6 up=1.3 aim=.8" "$X car=28 bearing=265 dist=2.8 up=.9 aim=.75" "$X car=28 bearing=35 dist=2.6 up=1.3 aim=.8" "$X car=28 bearing=75 dist=1.2 up=1.35 aim=1.05" --w=1600 | tail -1
ssh -n ml1.internal "mkdir -p $R; rm -f $R/*"; $O/l do "look off" "wait 1" "shot $R/a.png" "wait .3" "key h" "wait 1.5" "shot $R/b.png" "wait .3" "key h" "wait 1.5" "shot $R/c.png" "wait .3" | tail -1; mkdir -p $O/filmsf; rsync -a --delete ml1.internal:$R/ $O/filmsf/
python3 $O/film.py $O/sfn.jpg "$X car=23 bearing=90 dist=5 up=1.2 aim=.9 fov=30" dt=.10 frac=.5 hfrac=.95 lead=.8
python3 $O/film.py $O/sf15.jpg "$X car=23 bearing=90 dist=15 up=1.6 aim=.9 fov=14" dt=.10 frac=.5 hfrac=.95 lead=.8
$O/l shot $O/sf2.jpg "$X car=29 bearing=90 dist=5 up=1.2 aim=.9" "$X car=13 bearing=60 dist=4 up=1.4 aim=.8" "$X car=25 bearing=60 dist=5 up=1.4 aim=1" --w=1500 | tail -1
$O/l go 37.8078,-122.4155 | tail -1
$O/l shot $O/sf3.jpg "ll=37.8078,-122.4155 car=24 bearing=60 dist=4 up=1.6 aim=.8" "ll=37.8078,-122.4155 car=24 bearing=150 dist=7 up=1.8 aim=.8" --w=1400 | tail -1
$O/l do "env GP_TIME=night" "wait 1" "until idle=1" "wait 3" | tail -1
$O/l shot $O/sf4.jpg "ll=37.8078,-122.4155 car=24 bearing=60 dist=4 up=1.6 aim=.8" "ll=37.8078,-122.4155 car=28 bearing=140 dist=2.8 up=1.3 aim=.8" --w=1400 | tail -1
$O/l stop | tail -1
