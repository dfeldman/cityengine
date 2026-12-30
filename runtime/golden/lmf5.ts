// lmF5: the last placed SF builders with no port (runtime/geo/landmarks/sf_lmf5.hpp). Rows: key -> builder; landmarks.ts supplies the fit set.
import { TIERA_6 } from '../../src/render/landmarks/sf/districts/tierA-6.ts'
import { ODDITIES } from '../../src/render/landmarks/sf/oddities.ts'
import { MARKET_MID } from '../../src/render/landmarks/sf/districts/market-mid.ts'
import { MARKET_UPPER } from '../../src/render/landmarks/sf/market-upper.ts'
import { CIVIC_1 } from '../../src/render/landmarks/sf/districts/civic-1.ts'
import { MANUAL_1 } from '../../src/render/landmarks/sf/districts/manual-1.ts'

export const LF5: Record<string, (out: any, fit: any) => void> = {
  goldenGateValleyLibrary: TIERA_6.goldenGateValleyLibrary,
  landsEndLookout_250216260: ODDITIES.landsEndLookout_250216260,
  lottasFountain: MARKET_MID.lottasFountain,
  powellTurntable: MARKET_MID.powellTurntable,
  mu_208345091: MARKET_UPPER.mu_208345091,
  mu_208795260: MARKET_UPPER.mu_208795260,
  mu_219072560: MARKET_UPPER.mu_219072560,
  mu_240219341: MARKET_UPPER.mu_240219341,
  nationalMaritimeMuseum: CIVIC_1.nationalMaritimeMuseum,
  notreDameDesVictoires: CIVIC_1.notreDameDesVictoires,
  saintMarysChineseMission: CIVIC_1.saintMarysChineseMission,
  operaPlazaBlock: MANUAL_1.operaPlazaBlock,
  operaPlazaTower: MANUAL_1.operaPlazaTower,
}

// wall-fountain.ts (Paris): the entry's `kit` {kind, p} rides in the fit (runtime/geo/landmarks/paris_lmf5_wall_fountain.hpp)
import { wallFountain as lf5WallFountain } from '../../src/render/landmarks/paris/wall-fountain.ts'
export const LF5_WF: [string, (m: any, f: any) => void, any[]][] = [['wallFountain', (m, f) => lf5WallFountain(m, f, f.kit), [
  ...['niche', 'pilaster', 'arch', 'mascaron', 'portico'].flatMap((kind) => [1, 2, 3, 4].flatMap((p) => [
    { hx: 1.4, hz: 0.6, height: 4.2, kit: { kind, p } }, { hx: 2.2, hz: 0.8, height: 5.5, grade: 0.4, kit: { kind, p } }])),
  { hx: 1.4, hz: 0.6, height: 4.2 }, { hx: 0.9, hz: 0.5, height: 2.6, kit: { kind: 'arch' } }]]]
