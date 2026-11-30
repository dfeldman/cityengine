# GRAND THEFT BICYCLE — Paris

`?gtb=1&city=<paris id>` turns the ride into Grand Theft Bicycle: a parody of a certain open-world crime series,
on a bicycle, in Paris. No human-to-human violence, ever: the "crimes" are bike theft, bike-lane infractions,
illegal croissant smuggling and general insolence. Police "chases" end in a ticket (VERBALISÉ), not a beating.
The tone: loud, self-aware, mocking the big-budget crime game (its sirens, its phone calls from needy cousins,
its "MISSION PASSED" splash, its radio DJs, its wanted stars, its cheat codes, its 100% completion grind).

## How to play

Start the worktree's dev server (`.claude/launch.json` config **gtb**, port 5210) and open
**http://localhost:5210/?city=paris-centre&gtb=1&mode=couch**. A title screen (Continue / New Game / Controls /
Credits) shows over the loading city. **H** (or F1) opens the controls sheet any time.

| key | does |
|---|---|
| ↑ / ↓ | effort (couch mode: watch the energy bar) |
| ← / → | turn at the next junction |
| **L** | interact: start a mission at a beacon, talk to an NPC, steal a parked bike, shop, respray, garage, buy a property (also selects in menus) |
| **Tab** | the Pomme Phone: Contacts, Textos, Codes, Stats (Tab/Esc closes) |
| **`** | phone straight to the Codes tab (type a cheat, Enter) |
| **K** | ring your bell / horn (buy one at Bell-Nation first; Lenteur counts rings) |
| **,** / **.** | radio: previous / next station |
| 1–9 | pick a menu item (shops, garage, retry); 1–4 pick a dialogue choice |
| Space / Enter | advance dialogue; confirm in menus; Esc/Backspace leaves a menu |
| **M** | the big map (blips: missions, NPCs, paint shops, properties) |
| **H** / F1 | controls sheet |

On-screen buttons for touch/mouse: 📱 phone, 📻 next station, 🔔 bell.

URL params: `?gtb=1` (turn the mode on; with `&city=paris-centre`) · `&gtbreset=1` new game (the save is
localStorage `gtb.save.v1`) · `&gtbdone=story1,story2` mark missions passed (jump ahead) · `&gtbtitle=0` skip the
title / `=1` force it (automated browsers skip it by default) · `&gtbavatars=0` primitive NPC figures only,
`=N` raise the avatar-kit body cap (default 4) · `&sound=0` mute GTB audio.

Debug probes: `window.__gtbWorld` (the engine adapter: pos(), heading(), randomStreetPoint(), teleport()…) and
`window.__gtb`: `state` (live save), `start(id)`, `running()`, `pass()`, `fail(reason)`, `setWanted(n)`,
`give(n)`, `exhaust()` (force ÉPUISÉ), `tp(placeId)`, `tpXZ(x,z)`, `target()` (last GPS waypoint),
`ui()` (HUD/dialogue text), `action()` (current L pill), `key(code)` (synthesize a keydown), `bikes()`,
`cops()`, `roadblocks()`, `completion()`, `cheatFlags`, `ambient.start(kind)/current()/cancel()`,
`beats()` (every line/toast with its game time), `pacing.why()/eligible()/call(id)`, `gigs.offer(kind)/current()/at()/engaged()/cancel()`,
`style()`, `mate(who)`, `zoeRide(on)`, `jmAt()`, `hud()`, `perf()`.

Night-of-2026-11-29 probes: `tools/gtb-beats.mjs` (pacing, contact sheet, census, `--lead=zoe`), `tools/gtb-visible-probe.mjs`,
`tools/.cop-shot.mjs` (`BELL=1`, `ROADBLOCK=1`), `tools/.ambient-kinds.mjs`, `tools/.segment-shot.mjs`, `tools/.jm-hub.mjs`,
`tools/.zoe-ride.mjs`, `tools/.map-blips.mjs`, `tools/unstick-probe.mjs`, `tools/.census.mjs`.

Playtest driver: `node tools/gtb-play.mjs <missionId> [--done=story1,story2] [--choice=N] [--steps=N]
[--shot=out.jpg] [--steal] [--noTp] [--q=&extra=params]`. It loads paris-centre fresh, starts the mission, answers
dialogue, presses L at pills and teleports to each GPS target.
(copies of the same driver with per-run tweaks) and `gtb-play-s3.mjs` (real riding, no teleport: `--v=7 --mode=name`,
1000×600 viewport). Needs the :5210 server.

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


## What's in the game

Missions total **61** (10 story + 51 side); all give money, many give respect, and each unlocks via `requires`.

| group | count | what |
|---|---|---|
| Story | 10 | STORY_1 (5) + STORY_2 (5), the outline above; Zoé chapters switch the lead (`ctx.setLead`) |
| Side vol. 1 (`side.ts`) | 15 | Kevin's three sights (Eiffel, Louvre, Notre-Dame) · repeatable Vélo-Taxi, Bike-Lane Vigilante, Croissant Frenzy, Zoé's Delivery Rush · Josette's Long Con → Old School · Gérard's Baguette Run → Tonton's Date · Community Service · Beta Test (PAX) · Clinical Trial (Doc) · Invisible Bike (Mime) |
| Side vol. 2 (`side2.ts`) | 12 | strangers and NPCs: First Edition, Le Cochonnet, 7 Down, Do Not Crease (Zoé), Wrong Turn at Km 31, La Vie en Cargo, Follow the Yellow Umbrella, Faster Than a Bateau, Definitely a Replica, Syndicat des Pigeons (Mime), One Last Climb, Amnistie Vélib' (Lenteur) |
| Side vol. 3 (`side3.ts`) | 16 | sixteen different *rules*: photo safari, no brakes, slow race, speed camera, smelly stealth, traffic dodge, film chase (keep the heat), haggling, mimed treasure hunt, step app, laps, rhythm, hide-and-seek, escort, breakfast run, mixtape (Zoé) |
| Side vol. 4 (`side4.ts`) | 5 | the skill mechanics as missions (`open: true` keeps the free-roam systems running): Stunt Reel (×4 combo), Crowned (a segment crown, Zoé's dare), Crowd Work (lose 2 stars by blending in), Le Critique (3 street stands), Ding Dong (stop 3 officers with a bell) |
| Hangouts (`hangouts.ts`) | 3 (all repeatable) | **Zoé date**: she offers 3 of 7 kinds (sunset, crêpe run, race to the tower, quays + playlist, fix bikes, midnight picnic, BMX trick); dates 5 and 10 are fixed scenes · **Gérard** calls: boulangerie, pétanque, three-hour lunch, the Tour on a bar TV (refuse and his texts get sadder) · **Josette's tea**: an errand (pills, bolt cutters, wool, Raymond, lilies) then a chapter of her five-part 1968 caper. Companion/rider and scene partners (the speaking NPC stands in the shot) support these |

Mission machinery (`core/missions.ts`): steps are polled from the tick; `ctx.companion(who)` puts a story character
riding beside you; scene partners and `cinema.ts` (two-shot / orbit / wide camera, letterbox bars, "Previously on
Grand Theft Bicycle…" recap) frame dialogue; failing a story mission offers **Retry (from here)**; between missions
the HUD shows **Next: <chapter> — giver (place)**; timer/counter lines and a GPS waypoint show on the HUD.

**World and systems**

- **Bikes** (`bikes.ts`, 19): JM's Peugeot, Vélib', rusty Peugeot, Pinarellooo, cargo, fixie, tandem, Golden Vélib',
  Brompton-ish, penny-farthing, bakery bike, BMX, Omafiets, e-bike, recumbent, gravel bike, Leader's yellow bike,
  padlock art bike, tourist rental. Each has speed multiplier, rarity (parked-bike spawn weight), heat and a joke.
  `core/bikes.ts` keeps ~8–12 parked bikes 60–250 m from the rider; **L** steals one (heat by bike). Stolen bikes go
  to **Gérard's garage** (L at his shop: store/swap; ≥5 kept = an achievement).
- **Wanted** (`wanted.ts`, `heat.ts`): 0–5★. Within 25 m the two nearest officers pull up alongside (3 m left/right),
  in the chase camera's view. The Brigade on Segways (count = stars, 6 at 5★) spawns 70–140 m behind
  and chases along your own trail; close + slow = **VERBALISÉ** (fine, bike confiscated, random sub-line). Heat fades
  out of sight. 3★+ roadblocks (CONTRÔLE VÉLO), 4★+ a Brigade drone (slows fading), 5★ a tandem of officers and a
  call from Lenteur. The HUD shows a police readout (`🚓 42 m ⬅️`, nearest officer and bearing).
  Lose the heat: ride out of sight, pay a **paint shop**, buy a new frame number, or cheat.
- **Shops** (18 items): Bell-Nation (9: bell, horn, basket, beret, Bell of Approval, streamers, shades, Marseillaise
  bell, Lycra Lux) · Docteur Dopage (5 boosts: espresso, energy croissant, smoothie, gel, cheese shot) ·
  Repeindre & Rouler (4: three resprays, new plates = −1★), with **4 paint shops** (Batignolles, Bastille, Grenelle,
  Montparnasse).
- **Properties / safehouses** (`estate.ts`, 7): bouquiniste box, Vélib' dock, chambre de bonne, crêpe stand, Gérard's
  shop (needs "The Cheese Run"), péniche, La Défense rooftop. Each earns € per 5 min of play (capped at 12 periods
  banked) and is a safehouse that saves.
- **Easter eggs** (12) in `eastereggs.ts`: walk within 15 m of a hidden spot for a toast, a ride line and €50.
- **Golden croissants**: 50 hidden collectibles (`collectibles.ts`); the RADAR cheat shows them.
- **Radio** (8 stations, `radio.ts`): Radio Baguette, Accordéon Rock FM, Non-Stop Mime Radio, Talk Vélo,
  Trottinette.ai Lifestyle Stream, Radio Classique-ish, K-OHIO 101.5, Radio Amour; a ticker of DJ chatter and ads,
  plus procedural quiet loops. `news.ts` bulletins react to your progress.
- **Ambient street events** (`ambient.ts`, one at a time): tourist asking the way, unlocked Vélib', pigeon ambush,
  blocked bike lane, street race, busker tempo, **food stand** (`content/food.ts`: crêpes, boulangerie, café, ice
  cream, fruit, falafel; L while slow buys; food refills energy, some boosts; below 40% energy a stand comes first),
  **dog** (outrun a yapping dog), **high five** (a fan at the kerb: pass close at a sensible speed), **baguette** (catch one
  a bakery bike dropped: a snack), **manif** (free roam: a demo blocks the street; join the chant or detour), **flash mob**
  (ride through slowly to join), **wedding** (free roam: ring for the newlyweds), **shortcut** (free roam: follow a courier
  for a boost),
    **steal chance** (a bike faster than yours, unlocked outside a café: take it within 25 s and nobody saw, no heat,
  +2 respect; after that the owner is back); plus passer-by shouts.
- **Skill mechanics instead of crashes and bikejackings** (owner, 2026-11-29):
  - **Street gigs** (`core/gigs.ts`, `content/gigs.ts`): 30–120 s jobs from a stranger at the kerb, offered by the pacing
    director in free roam: parcel against the clock, pickpocket chase, lost dog/hat/kid, photo, slipstream a pro,
    sprint a courier, a fragile wedding cake, race a Trottinette.ai scooter, lead a walking tour. L near the giver while slow to accept. `__gtb.gigs.offer(kind)`.
  - **Style combo** (`core/style.ts`): near misses past cars, overtaking other cyclists, close shaves past pedestrians (over 9 m/s is reckless
    and breaks it), slipstreaming cars, holding 9+ m/s; ×1…×8, banked after 4 s idle as € and respect; HUD counter line.
  - **Segments** (`core/segments.ts`, `content/segments.ts`): 10 Strava-style timed stretches; ride through a start
    gate heading for the finish; par ("local legend") and your best (saved in flags); KOM crown; ⏱ map blips.
  - **Bell vs Brigade**: ring a bell (K) at an officer within 6 m and he wobbles to a stop for 3.5 s (a horn: 1.6× both).
  - **Tune-ups** (`content/upgrades.ts`): Gérard's garage sells tyres, chain, gears, wheels (€120–950, +2…5% each, ×1.15
    in all), fitted to JM whatever he rides.
  - **Ride with Zoé / JM** (phone Missions, after story3): whoever isn't leading rides alongside on their own body and
    talks now and then (five minutes together: a heart on her meter); they leave at a mission, a lead switch or 3★.
  - **Today's challenges** (`core/challenges.ts`): three goals a day picked by the date from 10 (gigs, combos, a crown,
    food, the bell, blending in, a steal chance, 5 km, steals), paid when done; the phone's Missions list shows them.
  - **Street cred** (`core/rank.ts`): respect climbs Touriste → Coursier (25: gigs +25%) → Habitué (70: food −30%) →
    Figure du Quartier (140: combos +25%) → Légende de Paris (260: the bell stuns ×2); RANK UP toast; title on the HUD.
  - **Blend in** (`core/hide.ts`): wanted, stopped among 4+ pedestrians, no officer within 40 m: 6 s = a star off.
- **Pacing director** (`core/pacing.ts`): every line and toast is a beat; after ~30 s of nothing it rings a **phone
  call** (`content/calls.ts`, 37: opening wrong numbers, spam, radio quizzes, the commune wanting its spoon back; cast
  calls gated on story progress; job offers that set the GPS to a side mission) or brings the next street event
  forward. Free roam: anything. A mission's untimed ride somewhere (`scope.travel`): calls marked 'any' and the
  travel-safe events (tourist, pigeon) at 1.5× the gap. Timed steps, counters, a companion, or wanted: nothing.
  Measure with `node tools/gtb-beats.mjs [--mission=story1|none] [--secs=300]` (beats, gaps > 30 s, beats/min;
  `__gtb.beats()`, `__gtb.pacing.eligible()/call(id)`).
- **Body** (`body.ts`): couch-mode energy running dry is a **bonk** (power capped, a warning); dry again within 2 min = **ÉPUISÉ** (wake at a hospital, fined, mission fails, energy
  refilled; softened in the tutorial). **Stunt bonus** for big drops at speed (the game has no jumps), once per
  cell.
- **Achievements** (38, `achievements.ts`; the skill mechanics count in flags `n_gigs`, `max_combo`, `n_blend`, `n_food`, `n_chance`, `n_startle`): thefts, busts, story milestones, croissants, Gérard's loan, cheating,
  ÉPUISÉ, distance (marathon, 100 km), bell rings, money, failures, garage.
- **Phone**: Contacts (call or text the NPCs), Textos (inbox, with replies), Codes (cheats), Missions (incl. "Ask around for a street gig": an offer close by, GPS set), Stats (completion,
  money, respect, stats).
- **Completion** shown capped at 99%: 60% story, 25% side missions (hangouts count), 15% croissants.
- **Audio** (`audio.ts`, `content/score.ts`): all procedural WebAudio, no files: jingles, phone, bell/horn, sirens,
  radio loops, and the JM & Zoé love theme (cues love / heist / heartbreak / chase / finale / zoe per mission).
- **Cast visuals**: the player wears the lead's own body (`LOOKS.jm` / `LOOKS.zoe` via `Rider.wear`, not the base game's
  random body); JM is a scene partner in ZOÉ's chapters (phone lines aren't). `avatars.ts` makes story NPCs and the
  companion riders (any cast member, 2 m back, 1.4 m aside) avatar-kit people (pool of 4); `portraits.ts`
  draws SVG dialogue portraits with moods.
- **Save**: automatic to localStorage at every mission passed and at safehouses.

## Cheat codes

Type on the phone's Codes tab (**`**). Using any one earns the *Cheater* achievement.

| code | effect |
|---|---|
| BAGUETTE | +€250 |
| FROMAGE | +€1000 |
| LAISSEZMOI | clear wanted |
| ALLSTARS | five stars |
| TOURDEFRANCE | 1.6× speed, 60 s |
| PEDALER | 1.3× speed, 120 s |
| GRAVITY | 1.2× speed, 30 s |
| GOLDENBOY | Golden Vélib' |
| PENNY | penny-farthing |
| VELIB | Vélib' |
| MAMIE | rusty Peugeot and a clean slate (wanted 0) |
| RADAR | croissant radar |
| DINGDING | bell mania |
| JETPACK | "This is a bicycle game." (does nothing) |

## Tests

`npx vitest run --dir tests tests/gtb-*.test.ts` (a bare vitest scans worktrees and is very slow):
`gtb-runtime` (engine with fakes), `gtb-wanted` (stars, cops, busting), `gtb-ambient` (street events),
`gtb-properties` (income, purchase), `gtb-achievements` (achievements and news).

## Code layout

`src/gtb/` is the whole game. `api.ts` is the contract every part codes against; content is data in `content/`; only
`world.ts` knows `game.ts` internals. GTB plugs into the engine as a game mode (docs/GAME-MODES.md): `mode.ts` is its
GameMode, made by the registry line in `src/game/games.ts`, and answers `world.ts`'s deps from the ModeHost.

| file | does |
|---|---|
| `index.ts` | entry point: `startGtb`, returns the runtime ticked each frame and offered every keydown |
| `api.ts` | types: GtbWorld, GtbUi, GtbState, MissionDef, NpcId, BikeDef, ShopItem, CheatDef, … |
| `mode.ts` | the GameMode (src/game/mode.ts): loads the rest in `start()`, builds the world from the ModeHost |
| `world.ts` | engine adapter (GtbWorld) built from the ModeHost by mode.ts |
| `markers.ts` | every mesh GTB adds (beacons, NPCs, bikes, cops…) from primitives |
| `markers-demo.*`, `audio-demo.*` | standalone demo pages for markers and audio |
| `avatars.ts` | avatar-kit bodies for story NPCs and Zoé's rider (pooled, `?gtbavatars`) |
| `audio.ts` | procedural WebAudio: jingles, siren, radio loops, score |
| `core/engine.ts` | runtime: mission runner, NPC hubs, shops, garage, paint, phone, cheats, radio, retry, Next objective, police readout, `__gtb` |
| `core/runtime.ts` | wires real UI, markers, wanted, bikes, audio and content into the engine |
| `core/state.ts` | default state, save/load, `?gtbreset` / `?gtbdone` |
| `core/missions.ts` | mission scope and `MissionCtx` (steps, beacons, companion, lead) |
| `core/dialogue.ts` | speaker looks, blocking/ride lines, DialogueTree walker |
| `core/cinema.ts` | cutscene camera, letterbox, "Previously on…" recap |
| `core/wanted.ts` | stars and the Brigade on Segways, busting |
| `core/heat.ts` | roadblocks, drone, tandem at high stars |
| `core/bikes.ts` | parked-bike spawning and theft |
| `core/ambient.ts` | random street events and shouts |
| `core/body.ts` | ÉPUISÉ and stunt bonus |
| `core/estate.ts` | properties and Easter eggs |
| `core/pacing.ts` | the pacing director: after a quiet stretch, a phone call or a street event |
| `core/gigs.ts` | short street gigs (parcel, pickpocket, lost, photo, slipstream, sprint) |
| `core/style.ts` | the style combo (near misses, close shaves, slipstream, speed) |
| `core/segments.ts` | timed segments, the legend's ghost, bests and crowns |
| `core/hide.ts` | blending into a crowd to lose stars |
| `core/rank.ts` | street-cred titles and their perks |
| `ui/index.ts` | HUD, dialogue, splash, menus, phone, stats, toasts, radio ticker |
| `ui/title.ts` | title screen, controls sheet (H), credits |
| `ui/portraits.ts` | SVG character portraits; `portraits-demo.*`, `demo.*` are demo pages |
| `content/story1.ts`, `story2.ts` | the ten story missions |
| `content/side.ts`, `side2.ts`, `side3.ts` | 15 + 12 + 16 side missions |
| `content/hangouts.ts` | Zoé dates, Gérard's invitations, Josette's tea |
| `content/npcs.ts` | the nine NPCs: looks, hub dialogues, texts, phone lines |
| `content/bikes.ts`, `shop.ts`, `cheats.ts`, `achievements.ts` | bikes, shop items, cheat codes, achievements |
| `content/properties.ts`, `eastereggs.ts`, `collectibles.ts` | safehouses, hidden spots, 50 croissants |
| `content/radio.ts`, `news.ts`, `score.ts` | stations, progress-aware news, love-theme score data |
| `content/side4.ts` | 5 side missions on the skill mechanics (`open: true`) |
| `content/calls.ts`, `gigs.ts`, `food.ts`, `segments.ts`, `upgrades.ts` | phone calls, gig givers, food stands, segments, Gérard's tune-ups |
| `content/places.ts`, `flavour.ts` | named places (shared lat/lon), busted/exhausted/loading/quip lines |

## Known gaps

No `TODO` comments exist in `src/gtb`. Limits visible in the code:

- Paris only (paris-centre); the SF city has no GTB content.
- The Brigade chases along the rider's trail, with no routing; it is simple, not smart.
- The game has no jumps, so the stunt bonus only reads steep drops.
- JETPACK is a joke code with no effect (on purpose). DINGDING rings without a bell and stops the Brigade further and longer.
- At most 4 avatar-kit bodies exist at once; extra NPCs fall back to primitive figures.
- Street events in missions only on untimed travel legs (and in `open` missions), and only the travel-safe kinds
  (tourist, pigeon, vendor, dog, high five, baguette).
- The Brigade officers are primitive figures, not avatar-kit bodies (the pool of 4 goes to the cast).
- The ride bot (`tools/gtb-ride-bot.mjs`) passes stories 1, 2, 7 and side4 Le Critique / Stunt Reel / Crowned; it fails
  story 3 in some runs (it rides into pedestrians: a crash, which fairly bruises the cheese; ghost traffic doesn't cover walkers), 5 (drifts off the ride-along), 6 (steals any bike while the
  objective says "Steal"), 8 (can't lose 3★), and Crowd Work / Ding Dong need a real rider.
- A stolen bike sells at its full value in Gérard's garage; property income and fines are untuned for the new income.
