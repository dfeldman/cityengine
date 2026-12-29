This project is a bicycling game with realistic worlds
representing San Francisco (including some suburbs) 
and Paris (including La Defense, excluding eastern edge). It runs in the browser with BabylonJS.

It includes terrain, roads, NPCs, cars, plants, and 
buildings. You will spend most time writing code to 
render buildings, especially specific unique buildings.

Use minimal tokens. Photos are expensive: tinyres to find
the shot, lowres to take it. Grep first, then read only the
lines needed; tail long output.

Delegate to the `helper` agent (Haiku for routine work, kept
under 100k context). One task per helper: message it only to
correct or finish that task. For anything new, start a fresh
one with the handover note. Run long jobs in the background;
never poll.

When context passes 150k, or the task changes, remind the
owner to clear. Build with tunable constants so you can adjust
rather than rewrite. No more than 30 turns without user input
unless given permission.
