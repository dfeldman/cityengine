# Sound: the plan (C++ port only)
Written 2026-12-23. Nothing here is built yet. "Open" marks what has not been checked.

**This replaces the no-new-sound rule** in `CHECKLIST.md:48`, `LOOK-NOTES.md:87` and the comment in `engine/app/sound.hpp`. What stays true: the owner rides to their own music. So the street is quiet by default, mixes with other apps (`platformAudioMix`, already there on iOS), and has its own switch beside the existing "Sounds (short cues)".

## In short
1. **Engine:** grow our own mixer in `engine/app/sound.cpp`. No sound library.
2. **Sources:** recorded samples for nature, cars and the bike; calculated sound for sirens, wheel timing and air; ACE-Step for buskers; a speech model for people (VibeVoice for English; French needs another). All of it goes into one bank file per city, plus a shared one.
3. **Spatial:** left/right, distance, dulling with distance, Doppler, buildings in the way, echo from walls. At most 24 sounds at once.
4. **Variety:** one shared set. A city overrides only five things: voices, sirens, rail, birds, signature sounds.
5. **Order:** bike first, then street, then voices, then city character. Each step ends in a try build, because only the owner's ears can judge it.

## 1. Engine
Today: 55 lines, mono, synthesised notes over `sokol_audio`; with no device it plays into nothing, and the tests read cues and level from that. Keep all of it and add:

| File | Job |
|---|---|
| `engine/app/sound.cpp` | device, stereo out, master level, soft limiter; the old cues become one group |
| `engine/app/sound_mix.hpp` | the voices: position, speed, level, loop, filter, pitch. Pure maths, testable without a device |
| `engine/app/sound_bank.hpp` | reads a bank through `datafs`; unpacks short clips into a 24 MB least-used cache, streams long loops |
| `geo/sound_scene.hpp` | PORT-ONLY: looks at the simulation 5 times a second and decides what should sound. Reads only, never changes the ride |

- Why not miniaudio: its licence and platforms are fine, but we already have the device layer on every platform, and what we need on top is small. Look again if we want true headphone (HRTF) sound; that would be a later switch.
- File format: Ogg Vorbis, mono, about 48 kbit/s. Needs `stb_vorbis` added to `third_party/stb` (not there today).
- The sound thread never waits on the game: the game writes a list of wanted sounds, the mixer picks it up. The present mutex goes.
- Every loop needs a fresh "still wanted" from the scene; without one for 0.5 s it fades out. So nothing can stick on during a ride of hours.

### Making it spatial
Ears are at the rider's head in first person. In the close and far views they stay at the rider and turn with the camera; otherwise the street fades when the camera pulls back.

| Effect | How | Step |
|---|---|---|
| Left/right | equal-power pan, plus up to 0.6 ms delay to the far ear | 1 |
| Distance | -6 dB per doubling from a near distance per sound (person 1.5 m, car 4 m, train 10 m); dropped below a floor | 1 |
| Air | low-pass that closes with distance | 1 |
| Doppler | pitch from the closing speed: passing cars, sirens, trains | 2 |
| Behind a building | about 3 times a second per sound, points along the line to it are asked of `FreeWorld::blocks` (`geo/ride/free_world.hpp`, the camera's own question): duller and quieter. Open: its cost at 24 sounds | 2 |
| Street echo | rays left and right give wall distance: two short delays. Strong in a narrow street, none in a park, a long tail in tunnels and under bridges | 5 |
| Headphones (HRTF) | later, a switch | - |

**24 voices:** bike 4, background beds 4, people 4, everything else 12. When full, the quietest makes way, and only for something clearly louder.

## 2. What makes a sound
| Sound | Triggered by (exists unless noted) | Made from |
|---|---|---|
| Freewheel clicks | `RideState.coasting` + speed; clicks = wheel turns x notches (about 80 a second at 25 km/h) | recorded single clicks, timing calculated |
| Chain, pedalling | `working`, `crank` | recorded loop, pitch from cadence |
| Tyres | speed + surface: asphalt, concrete, cobblestone, gravel, dirt, brick, wood | one loop per group: smooth, rough, loose, wood |
| Bumps | setts and kerbs, timed by distance travelled; rail crossings and stairs need a small hook | 4-5 recorded thumps and rattles |
| Brakes | `braking` | recorded; soft hiss, a rare squeal |
| Air past the ears | speed squared, plus headwind if there is one | calculated noise |
| Wind in trees | trees near + slow gusts | recorded |
| Cars | nearest 6 `Vehicle`s: speed, kind | recorded pass-by and idle loops: car, van, bus/lorry, motorbike, electric |
| Horns | a car `waiting` behind something for some seconds; rarely a distant one | recorded, 5-6 horns |
| Sirens | mostly far off and out of sight, every 4-10 minutes; now and then a police car, ambulance or fire engine that is really there (its livery must be passed on from `cars_port`) | calculated |
| Dogs | `Walker.dog`: a bark when the rider passes close, a yelp and bark when bumped | recorded: small, medium, large |
| Shouts when hit | `Bump`; the words are the ones `bumpBanner` already shows, so voice and caption agree | generated speech |
| Overheard talk | walkers in pairs and groups, cafe terraces, queues | generated speech |
| Crowd murmur | number of people within 40 m | recorded, no clear words |
| Buskers | `Busk.what`: guitar, accordion, trumpet (their code is written but not yet confirmed in a picture, `TODO.md`); other acts get claps and laughter | Recorded clips first (group "Buskers" in `data/sound/sources.json`: guitar, classical guitar, violin, accordion, saxophone, trumpet, banjo, drums, hang drum); ACE-Step for what is missing |
| Birds | `Flock` species and mode; wing clatter on `alarm`; song from trees by hour of day | recorded |
| Fountains, waterfalls | `water_features` jets and sheets: loudness from height and width. OSM fountains and `painted_water` pools need a position list | recorded: trickle, fountain, heavy fall |
| Sea, river | nearest shore | recorded |
| Other bikes' bells | NPC cyclist passing the rider or a walker | recorded, 5 bells |
| Trains, trams, cable cars | `TrainInfo`: speed, `wait`, kind; bell on leaving a stop | recorded; motor whine calculated |
| Boats, aircraft, church bells | boats, `Heli`/`Jet`, the hour at known churches | recorded |

**The rider's own bell:** a key and a gamepad button, and it rings by itself when someone is in the way, since hands are usually off.

### Talk you can overhear
bikenyc does it with lines written for the game and computer-made voices. For us:
- At 25 km/h the rider is within earshot for about 3 seconds. So passing remarks are **one line of at most 3 s**, started when the speaker is about 12 m ahead. Longer two-person talk plays only at terraces, stops and red lights.
- The voice hangs on the walker's id and body, so one person keeps one voice. A child gets a child's voice or stays silent.
- Start with **150 lines per city, 12 voices**, plus 6 readings of each shout. No line returns within 45 minutes, and at most one remark every 20 s or so.
- Lines are tagged by place (cafe, park, stop, museum, rain, evening), so people talk about where they are. They are written as text in `data/sound/lines-<city>.json`: the owner reads and edits them before any voice is made.
- Optional caption at the foot of the screen, off by default (the idea in `LOOK-NOTES.md`).

## 3. Where the audio comes from
**Recorded** (nature, animals, bike, cars, water, rail, crowds)
- **Freesound**, CC0 and CC BY only, picked by hand on the site. We do not build on its API: commercial use of that is negotiated separately. This is also bikenyc's source, under the same two licences.
- **Sonniss GDC bundles**, for cars and city: free to use inside a game, no credit needed. The raw sounds may not be passed on and may not train AI. So the originals stay out of git, and players get a packed bank, not loose files. Open: read the licence once more against our public download packs before using them.
- **Birds:** Freesound first. xeno-canto only one recording at a time: many there are non-commercial.
- **Our own phone** for what nobody has: BART, a cable car's bell and cable hum, this bike's own freewheel.

**Generated on ml1**
- **Buskers, ACE-Step:** solo instrument, no singing, loops of about 40 s, 3 pieces per instrument. Guitar is shared; accordion and trumpet are made per city. Its licence is MIT; its own README warns that a result can come out too close to an existing song, so each piece is listened to. Prompts never name an artist or a song. An older tune must be out of copyright.
- **People, English: VibeVoice** (looked at on ml1 today). The code is MIT. It runs at about the speed of speech: 150 lines with 3 takes each is about 25 minutes of machine time.
  - It speaks in the voice of a sample. ml1 has five English demo voices and one Indian English one, and `~/ml1-voices` is empty. Twelve voices need more samples: made-up voices from a model that builds a voice out of a written description (what bikenyc did), or friends who agree. Never a real person without a yes.
  - Its README says it can add background music unasked, more so after "Hello" or "Welcome to", or when the sample has music. So leave out the sample marked `bgm` and check every take.
  - Open: whether the demo voices and the model's weights may be used in a public release, and whether the sound carries a hidden mark.
- **People, French: not VibeVoice as it stands.** Its notes speak of English and Chinese, and there is no French voice on ml1. First candidate: Qwen3-TTS (Apache 2.0; French, English, Spanish, Chinese and Italian are on its list). Its VoiceDesign model (1.7B) makes a voice from a written description. To keep a person's voice the same over many lines: design it once, save that clip, then let the Base model read every line in it (their README's own method). No real person is copied, and it could do the English voices too. Open: how good its French sounds, whether it fits ml1's 12 GB card (guides say 2-8 GB; its own page gives no figure), hidden marks. **Try 10 French lines before writing 150.**
- Both change ml1's mode, which stops a running 3D batch. All sound goes in one session, and only when that machine is free.

**Calculated:** sirens, air, motor whine, the existing cues. The Paris police siren is two notes, 435 and 580 Hz (Bruitparif). Open: the pairs for fire, SAMU and gendarmerie. San Francisco: wail and yelp sweeps, and the fire engine's air horn.

**Bookkeeping:** `data/sound/sources.json` has one row per clip: file, maker, link, licence, what we changed. `tools/sound-bank.py` refuses a clip without a row, trims, evens out the loudness, encodes, writes the bank and feeds the credits page.

## 4. Variety without a mess
One table: shared defaults, and each city names only what differs.

| | Shared | San Francisco | Paris |
|---|---|---|---|
| Voices | - | English, some Spanish and Chinese | French, some tourist English |
| Sirens | - | wail, yelp, air horn | two-tone |
| Rail | wheels, brakes | cable car bell and cable, streetcar, BART | tram gong, Metro door signal and rumble |
| Birds | pigeon, sparrow, crow, duck | gulls | blackbird, swifts in summer, magpie |
| Signature | bike, cars, dogs, water, wind | foghorn, sea lions at Pier 39, surf | church bells, cafe cups, accordion |

- Birds sound by **group** (about 10), not one by one for all 41 plumages.
- Variety comes from **3-6 takes of each sound**, never the same twice running, with pitch +-4 % and level +-2 dB. That does more than a bigger library.
- Beds follow place, not map area: big street, side street, park, waterside, square. Two fade into each other at most.
- A new city works on day one with shared sounds only.

**Size:** shared about 6 MB. Each city about 7 MB: voices 3, busker loops 3 (music needs 96 kbit/s), the rest 1. Both cities together about 20 MB; ceiling 25. On a phone that is 13 MB for one city, in the packs `shared` and `<city>-basic`.

**Keeping it bearable for hours**
| Sound | At most |
|---|---|
| Horn near the rider | one in 40 s |
| Siren | one in 4 minutes |
| Dog | one in 30 s, the same dog once |
| Remark | one in 20 s |
| Own bell by itself | one in 8 s |

All of them are `TUNE` constants. A car stuck behind the rider honks once, politely, then never again.

## 5. Settings
A "Sound" page: Street sounds (off, quiet, normal), and levels for Bike, Traffic, People, Nature, Music (buskers), Short cues. Captions for talk. Paused game or window in the background: fade out.

## 6. Steps
| Step | What | Done when |
|---|---|---|
| 1. Bike | mixer, bank, tool, settings; clicks, tyres, chain, brakes, air, bumps | owner rides asphalt, setts and gravel with eyes shut and can tell which is which |
| 2. Street | cars, horns, beds, birds, water, wind, dogs, bells; Doppler, buildings in the way | a passing car is heard from behind, on the right side, before it is seen |
| 3. People | 10-line French test and the voices first; shouts, then the lines for both cities, murmur | owner has approved the lines and the voices |
| 4. City | buskers, sirens, rail, church bells, foghorn, sea lions | somebody listening can name the city |
| 5. Finish | street echo, tunnels, iOS and web, size, credits page | limits below hold on all of them |

Step 1 is worth having by itself: the bike is heard all the time.

**Checks a machine can do** (extend `RIDE-SOUND` in `report.cpp`): a `--sound-out=ride.wav` that writes the mix of a test ride; no clipping, no silence, no loop left on, never over 24 voices, cooldowns kept; unit tests for pan, distance and Doppler; a 2 hour hands-off soak with steady memory. Mixer under 3 % of one core on the Mac, under 5 % on the phone. **Whether it sounds good, only listening tells.**

**Risks:** French voices; too few English ones; clicks and seams in loops; a browser plays nothing before the first click; Bluetooth headphones lag, which shows on bumps first.

## 7. For the owner to decide
1. On by default? Suggested: yes, on "quiet".
2. Tone of the remarks: everyday, or funny like the shop names? Suggested: mostly everyday, one in five funny.
3. Swearing when hit? Suggested: no.
4. Can you record a few things by phone (the bike's freewheel, cable car, BART)?
5. Voices: is it enough if they are fine for private use now, with licences settled before a public release?
6. Size: is 13 MB more per phone download fine, or should voices and buskers go in the optional advanced pack?
