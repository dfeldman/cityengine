# Trailer, 25 December (second cut; the draft's note is below)
RESULT: build/live/trailer/out (short 16:9, vertical 9:16, each with -nomusic; splash 27.6 s, 7.9 MB, no sound; splash/ 8 pictures; og.jpg; credits-for-post.txt), draft-720p.mp4 (11.7 MB), sheet.jpg. 30.0 s, -16.2 LUFS, peak -3 dB. Commit 335c0fd6 plus the tree's uncommitted files of 00:50; only film.cpp and ride_port.cpp have the trailer's camera (frozen copy).
IN IT: Golden Gate (golden hour, day), Eiffel Tower (Champ de Mars day and dusk, Pont d'Iena dusk), Powell with a cable car beside the rider, Latin Quarter night, Lombard, Stockton Tunnel splash, newsstand (wide only; tall has bd Saint-Germain in rain), rue des Martyrs, California St.
STAGED: patch2.py can set the rider down 17 m behind a real cable car (GP_FILMWAIT=cable), else none comes by; the car and its ride are the game's own.
LEFT OUT: painted delivery truck on a hill (five HD takes, the painted side never came close; the 640 px take tun/truck had it), Ocean Beach and Embarcadero (empty tarmac), Hyde (no car the same way).
WEAK: Marriott's big red sign on Powell is cropped away (picture enlarged 1.35); a small line of text stood in the tall Latin take, cropped away; an awning is partly readable there; newsstand shot is plain; puddles in the tunnel shine white. First picture of a take can be black: start at 0.3 s or later. For the first seconds the rider wears other clothes (purple).
SPLASHES: 40 s through Stockton (tc/tuncar, 8 a second, sheets of every 9th picture plus two close looks): a bus and cyclists passed, each with its splash under it (tunnel-bus.jpg, tunnel-car.jpg); no car or van came, no splash without a vehicle seen.
MUSIC: ACE-Step piece b (music.sh, 116.15 bpm, body from 8.23 s, 32 beats); chosen by measuring only, nobody has listened. Piece a failed (server error), c not used.
AGAIN: patch.py, patch2.py, freeze.py; q.sh a|b on the rented machine (hd2, v2); fetch.sh hd2/NAME v2/NAME (to ml1, not over the Mac's disk); on ml1 /scratch/ce/keep/trailer-takes: bash see.sh short|vertical|splash [nomusic] (edit2.py, cut.txt); pics.py here (st/ holds its eight pictures).
The draft's old takes (hd, v, pic) are still on ml1 beside the new ones: may be deleted, not done.

# Trailer, 24 December
Files: build/live/trailer/out (videos, splash/, og.jpg), sheet.jpg. Shots shots.txt, order and captions cut.txt.
FAULT that kept out the best shots (seen in every take, in the game's own chase view too, so not the trailer's camera): the Golden Gate's towers are cross beams hanging in the air, no legs (37.8130,-122.4776); the Eiffel Tower does not show from the Champ de Mars (48.8541,2.3006 and 48.8553,2.2990), only small pieces in the sky. Cause not looked for. Mac or ml1 not compared: it may be only this frozen copy.
Left out: Golden Gate, Eiffel, Ocean Beach (empty tarmac), Powell (no cable car came by, a tree in the lens), Chinatown rain at night (walls burnt out), rue Saint-Dominique (real shop names), canal, Champs from above (bare grey ground).
## Again after the repairs (all from runtime/)
1. python3 -I build/live/trailer/patch.py engine/app/film.cpp build/live/trailer/film.cpp     (adds --film-cam to a COPY of film.cpp)
2. python3 tools/ml1-live.py start paris-centre --at=trailer --on=rent --mine=none; … stop --at=trailer; python3 build/live/trailer/freeze.py     (fresh program; from here on no more `start`, that would unfreeze it)
3. zsh build/live/trailer/go.sh still 640x360 4 all; zsh build/live/trailer/look.sh still s.jpg 1 3 1100     (one or some shots: names,with,commas instead of all)
4. zsh build/live/trailer/go.sh hd 1920x1080 30 NAMES sound;  zsh build/live/trailer/go.sh v 1080x1920 30 NAMES;  zsh build/live/trailer/go.sh pic 1920x1080 8 sfnight,sfdawn
5. rsync takes/{hd,v,pic} from the rented machine's /scratch/ce/game/trailer/takes to build/live/trailer/takes (2.7 GB; may be deleted when the cut stands)
6. cd build/live/trailer; python3 -I pills.py; python3 -I pics.py; python3 -I edit.py short|vertical|splash [music.wav]; zsh check.sh
Shots waiting in shots.txt: gg, gglow, eiffel, eiffel2, powell, beach. To cut one in: a line in cut.txt.
## Music
music.sh waits on ml1 (/scratch/ce/trailer-music.sh, log /scratch/ce/trailer-music.log) until no game has run there for 4 minutes, at most 3 h, then makes a.wav and b.wav in /scratch/ce/trailer-music and does `mlmode off`. Then: fetch them, python3 -I edit.py short a.wav; python3 -I edit.py vertical a.wav (writes trailer-short.mp4 and -vertical.mp4; the -nomusic ones stay). Until then trailer-short.mp4 and trailer-vertical.mp4 are the same as -nomusic.
