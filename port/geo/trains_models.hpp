// The train models of each region's stock, by kind and variant: the TS `RegionStock` (sf/trains.ts SF_STOCK,
// paris/trains.ts PARIS_STOCK) as the C++ stock numbers it (sim/trains.hpp stockSF / stockParis: the kind index is
// TrainKind's (0 rail, 1 metro, 2 tram, 3 cable, 4 light, 5 gondola), the variant index is TrainKind.variants').
// `hasHead`/`hasTail` say whether the TS variant defines head and tail builders: life.ts:736 uses the head for car 0
// and the tail for the last car, when the variant has them, else the middle car's model.
#pragma once
#include <optional>
#include <vector>

#include "paris_trains.hpp"
#include "sf_trains.hpp"

namespace geo {

struct TrainModel { Build mid, head, tail; bool hasHead = false, hasTail = false; };
using TrainModels = std::vector<std::vector<TrainModel>>;   // [kind][variant]

inline TrainModel modelOf(const Build& mid) { TrainModel m; m.mid = mid; return m; }
inline TrainModel modelOf(const paris_trains_ts::Cars& c) { TrainModel m; m.mid = c.mid; m.head = c.head; m.tail = c.tail; m.hasHead = m.hasTail = true; return m; }

// sf/trains.ts SF_STOCK (kinds 0 rail, 2 tram, 3 cable, 4 light, 5 gondola; there is no SF metro)
inline TrainModels sfTrainModels() {
  using namespace sf_trains_ts;
  TrainModels m(6);
  {  // rail: Caltrain's KISS cars, a cab at each end
    TrainModel t;
    t.mid = kiss(false); t.head = kiss(true); t.tail = turned(kiss(true)); t.hasHead = t.hasTail = true;
    m[0].push_back(t);
  }
  {  // tram: the F-line, the PCC in each livery (variant i = PCC_LIVERIES[i]), then Milan's Peter Witt
    for (size_t i = 0; i < 6; i++) m[2].push_back(modelOf(pcc(PCC_LIVERIES()[i])));
    m[2].push_back(modelOf(Build(peterWitt)));
  }
  {  // cable: the Powell car, the California car
    m[3].push_back(modelOf(Build(cableCar)));
    m[3].push_back(modelOf(Build(californiaCar)));
  }
  m[4].push_back(modelOf(Build(muniLRV)));     // light: the Muni Metro LRV
  m[5].push_back(modelOf(Build(gondolaCabin)));  // gondola: Salesforce Park's cabin
  return m;
}

// paris/trains.ts PARIS_STOCK (kinds 0 rail, 1 metro, 2 tram, 5 gondola; the variants in V's order)
inline TrainModels parisTrainModels() {
  using namespace paris_trains_ts;
  TrainModels m(6);
  {  // rail: the Z 2N (variant 0), then inOui, Ouigo, Francilien, MI09, Regiolis
    TrainModel z;
    z.mid = rerCar;
    z.head = [](MeshBuilder& o) { rerCar(o); lamps(o, 11.95, 0.95, 0.9, LAMP); };
    z.tail = [](MeshBuilder& o) { rerCar(o); lamps(o, -11.95, 0.95, 0.9, RED); };
    z.hasHead = z.hasTail = true;
    m[0].push_back(z);
    m[0].push_back(modelOf(tgv(INOUI)));
    m[0].push_back(modelOf(tgv(OUIGO)));
    m[0].push_back(modelOf(unit(FRANCILIEN)));
    TrainModel mi;
    mi.mid = mi09(std::nullopt);
    mi.head = mi09(LAMP);
    mi.tail = turned(mi09(RED));
    mi.hasHead = mi.hasTail = true;
    m[0].push_back(mi);
    m[0].push_back(modelOf(unit(REGIOLIS)));
  }
  {  // metro: the MP 73 on the viaducts, lamps at its ends
    TrainModel t;
    t.mid = metroCar;
    t.head = [](MeshBuilder& o) { metroCar(o); lamps(o, 7.45, 0.75, 0.8, LAMP); };
    t.tail = [](MeshBuilder& o) { metroCar(o); lamps(o, -7.45, 0.75, 0.8, RED); };
    t.hasHead = t.hasTail = true;
    m[1].push_back(t);
  }
  {  // tram: the Citadis, a cab at each end
    TrainModel t;
    t.mid = citadisMid;
    t.head = [](MeshBuilder& o) { citadisCab(o); };
    t.tail = turned([](MeshBuilder& o) { citadisCab(o, RED); });
    t.hasHead = t.hasTail = true;
    m[2].push_back(t);
  }
  m[5].push_back(modelOf(Build(funicularCabin)));  // gondola: the Montmartre funicular's cabin
  return m;
}

}  // namespace geo
