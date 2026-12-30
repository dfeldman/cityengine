This project is a bicycling game with realistic worlds
representing San Francisco and Paris (both including some 
suburbs).

It includes terrain, roads, NPCs, cars, plants, and 
buildings. You will spend most time writing code to 
render buildings, especially specific unique buildings.

Layout: README.md. runtime/ is the game (C++), bakery/ the
bake, tools/ one-off tools. All work is on master, in this
checkout; src/ is the old game, soon deleted. Small config
files shared by game and bake go to runtime/data. Avatars,
cars, animals, plants and rocks were once libraries: keep each
apart in the runtime.

Open work is in todo/, one file per subproject, no central
list. Move done lines to the same file name in todo/done/.
todo/IN-PROGRESS.md says what is being worked on and what is
half done, some of it for weeks. Update your entry when you
start, pause or finish.
docs/archive is out of date: do not work from it.

No binaries in Git (pictures, models, sounds, data blobs):
they are assets (assetmgr, indexes/). Downloads go to cache/.

No loose notes files (handovers, reports, findings, briefs).
A helper's handover is its final message. What must last goes
into the project's file in todo/, or the doc that exists for
the subject. A new .md needs a subject none of them covers.

No git submodules: if another repository is needed, a script
makes an explicit symlink to it.

Use minimal tokens. Photos are expensive: tinyres to find
the shot, lowres to take it. Grep first, then read only the
lines needed; tail long output.

Delegate to the `helper` agent (Haiku for routine work, 
Sonnet or Opus for advanced coding, try to keep
under 100k context). One task per helper: message it only to
correct or finish that task. For anything new, start a fresh
one, with the handover in its prompt. Run long jobs in the background 
using the jobs system to avoid polling.

When context passes 150k, or the task changes, remind the
owner to clear. Build with tunable constants so you can adjust
rather than rewrite. No more than 30 turns without user input
unless given permission.
