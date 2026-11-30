/** GTB core runtime wiring: the real UI, markers, wanted, bike theft, audio and content into createRuntimeWith (engine.ts). */
import type { GtbWorld } from '../api.ts'
import { PHONE_CALLS } from '../content/calls.ts'
import type { GtbRuntime } from '../index.ts'
import { createUi } from '../ui/index.ts'
import { createMarkers } from '../markers.ts'
import { createAudio } from '../audio.ts'
import { createWanted } from './wanted.ts'
import { createBikeTheft } from './bikes.ts'
import { loadState } from './state.ts'
import { createRuntimeWith } from './engine.ts'
import { NPCS } from '../content/npcs.ts'
import { STORY_1 } from '../content/story1.ts'
import { STORY_2 } from '../content/story2.ts'
import { SIDE } from '../content/side.ts'
import { SIDE_2 } from '../content/side2.ts'
import { SIDE_3 } from '../content/side3.ts'
import { SIDE_4 } from '../content/side4.ts'
import { HANGOUTS } from '../content/hangouts.ts'
import { STRANGERS } from '../content/strangers.ts'
import { ZOE_SIDE } from '../content/zoe-side.ts'
import { BIKES, STARTER_BIKE } from '../content/bikes.ts'
import { SHOP_ITEMS } from '../content/shop.ts'
import { RADIO } from '../content/radio.ts'
import { CHEATS } from '../content/cheats.ts'
import { CROISSANTS } from '../content/collectibles.ts'
import { BUSTED_LINES, STRANGER_LINES, MISSION_PASSED_QUIPS } from '../content/flavour.ts'

export function createRuntime(world: GtbWorld): GtbRuntime {
  let storage: Storage | null = null
  try { storage = window.localStorage } catch { /* blocked */ }
  const { state, fresh } = loadState(storage, location.search, STARTER_BIKE)
  const ui = createUi()
  const markers = createMarkers(world)
  const wanted = createWanted(world, markers, state, ui)
  const bikes = createBikeTheft(world, markers, state)
  return createRuntimeWith(world, {
    ui, markers, wanted, bikes, state, fresh, storage, audio: createAudio(),
    content: {
      missions: [...STORY_1, ...STORY_2, ...SIDE, ...SIDE_2, ...SIDE_3, ...SIDE_4, ...HANGOUTS, ...STRANGERS, ...ZOE_SIDE], npcs: NPCS, bikes: BIKES, starterBike: STARTER_BIKE, shop: SHOP_ITEMS,
      radio: RADIO, cheats: CHEATS, croissants: CROISSANTS, busted: BUSTED_LINES, stranger: STRANGER_LINES, quips: MISSION_PASSED_QUIPS, calls: PHONE_CALLS,
    },
  })
}
