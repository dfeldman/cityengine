# GRAND THEFT BICYCLE — Paris

`?gtb=1&city=<paris id>` turns the ride into Grand Theft Bicycle: a parody of a certain open-world crime series,
on a bicycle, in Paris. No human-to-human violence, ever: the "crimes" are bike theft, bike-lane infractions,
illegal croissant smuggling and general insolence. Police "chases" end in a ticket (VERBALISÉ), not a beating.
The tone: loud, self-aware, mocking the big-budget crime game (its sirens, its phone calls from needy cousins,
its "MISSION PASSED" splash, its radio DJs, its wanted stars, its cheat codes, its 100% completion grind).

## How to play

Start the worktree's dev server (`.claude/launch.json` config **gtb**, port 5210) and open
**http://localhost:5210/?city=paris-centre&gtb=1&mode=couch**

| key | does |
|---|---|
| ↑ / ↓ | effort (couch mode: watch the energy bar) |
| ← / → | turn at the next junction |
| **L** | interact: start a mission at a yellow beacon, talk to an NPC, steal a parked bike, shop, respray |
| **Tab** | the Pomme Phone: contacts, texts, cheats, stats |
| **K** | ring your bell (buy one at Bell-Nation first) |
| **,** / **.** | radio station |
| **`** | phone (cheats) |
| 1–4 | dialogue choices · Space/Enter advances |
| M | the big map (blips: missions, NPCs, paint shops) |

URL extras: `&gtbreset=1` new game (save is localStorage `gtb.save.v1`) · `&gtbdone=story1,story2` mark missions
passed (jump ahead) · `&sound=0`.

Debug probes: `window.__gtb` (state, start(id), pass(), fail(), setWanted(n), give(n), tp(placeId), tpXZ(x,z),
target(), ui()) and `window.__gtbWorld`. Playtest driver: `node tools/gtb-play.mjs <missionId> --done=…`.

## The hero

**Jean-Michel "JM" Pédale**, 34. Former Tour de France domestique, banned for life for "excessive smugness on a
descent". Spent seven years in a Belgian gravel-cycling commune. Comes back to Paris with one bike, no money and a
debt to his uncle. Laconic, vain about his calves, says "C'est la vie" when anything goes wrong. The player.

## Story NPCs (each has a distinct voice — keep it)

| id | name | who to JM | voice |
|---|---|---|---|
| `gerard` | **Tonton Gérard** | uncle; runs a failing bike shop "Gérard Pièces & Rêves" in the Marais | needy, warm, over-optimistic, phones constantly: "Neveu! Let's go to the boulangerie!" Owes money to everyone. Calls JM "my little derailleur". |
| `brigitte` | **Madame Brigitte Fromage** | crime boss of the Vélib' black market, runs it from a fromagerie | aristocratic, icily polite, every threat is a cheese metaphor ("Some men age like Comté. Others like milk."). Calls JM "Monsieur Pédale". |
| `lenteur` | **Inspecteur Hugo Lenteur** | corrupt head of the Brigade Anti-Cycliste | pompous, writes terrible traffic-code poetry, blackmails JM into "favours"; obsessed with the bell (a bike without a bell is "anarchy"). |
| `zoe` | **Zoé "La Fourche"** | rival food-delivery courier, later ally | deadpan Gen Z, lowercase energy, roasts JM's age ("ok boomer-on-a-bike"), secretly the best rider in Paris. |
| `pax` | **Pierre-Alexandre "PAX" de Valmont** | the villain: founder of e-scooter unicorn **Trottinette.ai** | tech-bro TED-talk voice, says "disrupt", "synergy", "mobility-as-a-lifestyle"; plans to have bicycles banned from Paris and replace them with subscription scooters. |
| `mime` | **Le Mime** | silent informant | dialogue is only stage directions in *italics*: *pretends to be trapped in a box marked "INFORMATION"*. Never speaks. Once, at the very end, says one word. |
| `josette` | **Mamie Josette** | 82-year-old legendary 1960s bike thief, JM's mentor | sweet grandmother voice, terrifying competence, offers biscuits and lock-picking lessons in the same sentence. |
| `kevin` | **Kevin from Ohio** | lost American tourist | loud, enthusiastic, mispronounces everything ("Champs-Uh-Lees"), always lost, always grateful, gives terrible tips. |
| `doc` | **Docteur Dopage** | back-alley pharmacist | conspiratorial whisper, sells "energy croissants" and "legal-ish" espresso; disclaimers longer than the products. |

## The story (main missions, in order; each unlocks the next)

1. **Welcome Back, Neveu** (gerard) — ride from the start to Gérard's shop. Tutorial: GPS, the phone.
2. **Borrowing Is Not Stealing** (josette) — steal your first bike (a parked one marked on the map) and lose the
   1-star heat. Tutorial: stealing, wanted stars, losing the cops.
3. **The Cheese Run** (brigitte) — timed delivery of a "very fragile" Époisses from her fromagerie across town.
   Brake too hard and the cheese is "bruised" (mission fails).
4. **Ring My Bell** (lenteur) — Lenteur catches JM with no bell; to avoid a ticket, ride a checkpoint route and
   "inspect" bike lanes (ring the bell at cars parked in them).
5. **Fork in the Road** (zoe) — street race against Zoé through checkpoints. Lose or win, she respects you either way
   (win: more respect; lose: she roasts you).
6. **Disruption** (pax) — PAX pitches you a job: steal three rival bikes for his "research". Ends with the reveal
   of his plan (the Bicycle Prohibition Act, to be signed at the Hôtel de Ville).
7. **The Silent Treatment** (mime) — follow the Mime's directions (stage directions as clues) to collect three
   documents proving PAX bribed the council.
8. **The Great Vélib' Heist** (brigitte + josette) — steal the legendary Golden Vélib' from a "secure" dock; 4-star
   heat; escape.
9. **Critical Mass** (gerard + zoe + kevin) — rally the city's cyclists: ride a long route past landmarks; each
   checkpoint adds riders to the parade.
10. **Le Grand Finale** (pax) — race PAX's scooter fleet to the Hôtel de Ville before the act is signed. The Mime
    says his one word. Credits. "100% COMPLETION" remains unreachable on purpose (the tracker ends at 99%).

## Side activities

- **Steal any bike** — parked bikes appear along streets; press **L** next to one to steal it. Every bike has a name,
  a speed multiplier and a joke. Stealing gives wanted heat.
- **Wanted stars (★–★★★★★)** — the Brigade Anti-Cycliste on Segways. Get far enough and out of sight for long enough
  and the heat fades. Caught = **VERBALISÉ** (fined, bike confiscated). Or duck into a **Repeindre & Rouler**
  (paint shop) to lose the heat instantly for €.
- **Side quests** from the story NPCs and random strangers.
- **Golden croissants** — 50 hidden collectibles.
- **Vélo-taxi** fares (tourists with opinions), **Bike-lane vigilante**, **Croissant frenzy** (timed collection).
- **Radio** — stations as a ticker of DJ chatter and ads (R to change station).
- **The phone** (Tab) — contacts, texts, cheat codes.
- **Shops** — "Bell-Nation" (bells, horns, baskets, berets), Docteur Dopage (boosts).
- **Save** — automatic, to localStorage, at every mission passed and safehouse.
- **Stats** — 99% completion forever.

## Code layout

`src/gtb/` — the whole game. `src/gtb/api.ts` is the contract every part codes against. Content is data:
`src/gtb/content/*.ts`. The engine adapter (`src/gtb/world.ts`) is the only file that knows game.ts internals.
