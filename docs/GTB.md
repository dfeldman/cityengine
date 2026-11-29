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

## The leads — a love story on two wheels

Grand Theft Bicycle is, at heart, a **romance told by two leads**, the way the big crime games' newest chapter is
a modern Bonnie & Clyde. The player rides as **JM** most of the time and as **Zoé** in some chapters (her chapters
are marked ZOÉ; the rider is dressed as her and the HUD says so). The comedy stays loud; the relationship is played
straight. That contrast is the hook: silly city, real feelings.

**Jean-Michel "JM" Pédale**, 34. Former Tour de France *domestique* — a rider whose whole job is to sacrifice
himself for the team leader's win — banned for life for "excessive smugness on a descent". Seven years in a Belgian
gravel commune. Vain about his calves, laconic, says "C'est la vie" to dodge every feeling. His wound: he spent his
life riding for other people's glory and never once chose who to ride for. His arc: from a man who shrugs at
everything to a man who chooses someone — and rides for her.

**Zoé "La Fourche" Benali**, 27. Food courier, ex-BMX junior champion, the fastest rider in Paris and the most
guarded person in it. Deadpan, lowercase energy, roasts everyone, trusts no one, fixes everything alone. Grew up
above her mother's bike-repair shop in Belleville — *Benali Cycles* — which is drowning since Trottinette.ai's
scooters arrived; she secretly owes PAX money (a "bridge loan" to keep the shop open) and he holds it over her.
She keeps a playlist called *do not open*. Her arc: from "i ride alone" to letting someone ride beside her.

**Their chemistry**: she's faster, he's smoother; she's sarcastic, he's smug; both are proud and both are broke.
They meet as rivals, become partners in (bike) crime, fall for each other, are torn apart by her secret, and win
it back together. Dialogue between them should crackle — teasing, competitive, with rare, earned sincere moments.
A **relationship meter** `state.rel.zoe` (−100..100) moves with the player's choices and changes lines and the
ending's flavour (never locks the player out of finishing).

## Story NPCs (each has a distinct voice — keep it)

| id | name | who | voice |
|---|---|---|---|
| `zoe` | **Zoé "La Fourche" Benali** | the co-lead (see above); an NPC when JM is played, the player in ZOÉ chapters | deadpan lowercase, roasts JM's age ("ok boomer-on-a-bike"), sincere only when it costs her something |
| `gerard` | **Tonton Gérard** | JM's uncle, failing bike shop "Gérard Pièces & Rêves" in the Marais | needy, warm, over-optimistic, phones constantly: "Neveu! Let's go to the boulangerie!" Calls JM "my little derailleur". Instantly a Zoé shipper. |
| `brigitte` | **Madame Brigitte Fromage** | crime boss of the Vélib' black market, runs it from a fromagerie | aristocratic, icily polite, every threat a cheese metaphor. Sees through both leads; secretly a romantic ("love, like Roquefort, needs a cave and patience"). |
| `lenteur` | **Inspecteur Hugo Lenteur** | corrupt head of the Brigade Anti-Cycliste | pompous, terrible rhyming traffic-code couplets, obsessed with bells; has a file on Zoé "this thick". |
| `pax` | **Pierre-Alexandre "PAX" de Valmont** | villain, founder of e-scooter unicorn **Trottinette.ai** | TED-talk voice, "disrupt", "synergy"; wants bicycles banned from Paris; holds Zoé's debt; tries to recruit her ("you're a 10x rider, Zoé. He's a 0.5x"). |
| `mime` | **Le Mime** | silent informant | only *stage directions*. Says ONE word, once, in the finale. |
| `josette` | **Mamie Josette** | 82-year-old legendary 1960s bike thief, JM's mentor, knew Zoé's mother | sweet and terrifying; gives love advice like heist advice. |
| `kevin` | **Kevin from Ohio** | lost American tourist | loud, mispronounces everything, thinks JM and Zoé are already married. |
| `doc` | **Docteur Dopage** | back-alley pharmacist | conspiratorial whisper, disclaimers longer than the products; sells "love potion" (it's espresso). |

## The story (main missions, in order; each unlocks the next)

ACT I — RIVALS
1. **Welcome Back, Neveu** (gerard) — JM rides from Gare du Nord to Gérard's. On the way a courier cuts him off,
   steals his line through a corner and his dignity: Zoé (seen, not yet named; a short exchange shouted between
   bikes). Gérard: "that was Zoé Benali. Don't. She'll eat you."
2. **Borrowing Is Not Stealing** (josette) — stealing tutorial. The bike Josette points at turns out to be Zoé's.
   She catches him mid-getaway; the heat (1★) is on both of them; they lose the Brigade together, bickering. She
   lets him keep the bike "as a loan, with interest". Josette knew her mother.
3. **The Cheese Run** (brigitte) — Brigitte's fragile Époisses; Zoé was hired for the same job (Brigitte hires two
   to see who's worth keeping). Half the ride is banter by phone as they race; whoever arrives, Brigitte pays them
   both and makes them partners. A bench by the Seine afterwards: the first real conversation (choices matter).
4. **Ring My Bell** (lenteur) — Lenteur has arrested Zoé (bike-lane crimes, file "this thick"). To spring her JM
   rides Lenteur's bell-inspection route. She's waiting outside the commissariat, pretending she wasn't worried.
5. **Fork in the Road** (zoe) — the street race, then the **night ride**: side by side along the quays at dusk
   (stay close to her while the scene plays). The moment it stops being a rivalry. Tasteful, funny, real.

ACT II — PARTNERS (and something more)
6. **Disruption** (pax) — **ZOÉ chapter.** PAX hires "the duo". Played as Zoé: she steals three rival bikes while JM
   distracts the Brigade (he's on the phone, terribly). PAX corners Zoé alone: the debt. We learn her secret; JM
   doesn't.
7. **The Silent Treatment** (mime) — JM, with the Mime's clues, collects documents proving PAX bribed the council —
   and finds Zoé's name on PAX's payroll. Tail PAX's courier. Doubt. (Choice: confront her by text, or say nothing.)
8. **The Great Vélib' Heist** (brigitte + josette) — the big job, together. Steal the Golden Vélib' from Concorde, 3–4★,
   escape. At the drop, Zoé rides off with it — to PAX, to clear her mother's debt. Heartbreak played straight
   (a quiet ride home; Gérard on the phone, for once not asking for anything).

ACT III — RIDE OR DIE
9. **Critical Mass** (zoe → gerard, kevin) — **opens as a ZOÉ chapter**: she learns PAX will parade the Golden Vélib'
   as the mascot of the Bicycle Prohibition Act and that the shop will be shut anyway; she rides to Benali Cycles
   alone, then texts JM "i messed up". JM's choice (forgive now / make her earn it). Then the rally: every cyclist
   in Paris, followers growing, the two of them leading it.
10. **Le Grand Finale** (pax) — race PAX's scooter fleet to the Hôtel de Ville *together* (Josette lends them a
    tandem). Win by argument and by love, not violence. The Mime's one word. PAX's scooters run flat. JM finally
    rides for someone. Ending flavour by `rel.zoe` (high: they open "Benali & Pédale" together; low: still riding,
    still bickering, still together — "c'est la vie" now means something). Credits; Gérard texts both of them about
    the boulangerie. Completion: 99%.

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
