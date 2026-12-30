// lmT17 dispatch: has/build over the SF long-tail builders agent lmT17 ported. Wired once into landmarks_test.cpp and landmarks_port.cpp.
#pragma once
#include <functional>
#include <string>
#include <unordered_map>
#include "sf_lmt17_minor.hpp"
#include "sf_lmt17_pagoda.hpp"
#include "sf_lmt17_misfit.hpp"
#include "sf_lmt17_a.hpp"
#include "sf_lmt17_ti.hpp"
#include "sf_lmt17_sealions.hpp"
#include "sf_lmt17_margot.hpp"
#include "sf_lmt17_pier27.hpp"
#include "sf_lmt17_ignatius.hpp"
#include "sf_lmt17_tenth.hpp"
#include "sf_lmt17_sh.hpp"
#include "sf_lmt17_portsmouth.hpp"

namespace geo {
namespace sf_lmt17 {

using Fn = void (*)(MeshBuilder&, const Fit&);
inline const std::unordered_map<std::string, Fn>& tbl() {
  using namespace geo::sf_lmt17_minor_ts;
  static const std::unordered_map<std::string, Fn> T = {
    {"admissionDayColumn", &admissionDayColumn}, {"bolivarPedestal", &bolivarPedestal}, {"volunteersPedestal", &volunteersPedestal},
    {"diSuveroSeaChange", &diSuveroSeaChange}, {"eliassonSeeingSpheres", &eliassonSeeingSpheres}, {"goetheSchillerPedestal", &goetheSchillerPedestal},
    {"halleckPedestal", &halleckPedestal}, {"holocaustMemorial", &holocaustMemorial}, {"dancingSpritesFountain", &dancingSpritesFountain},
    {"tartarugheFountain", &tartarugheFountain}, {"pioneerMonumentPedestal", &pioneerMonumentPedestal}, {"prayerbookCross", &prayerbookCross},
    {"rickeyDoubleL", &rickeyDoubleL}, {"rickeyTwoOpenRectangles", &rickeyTwoOpenRectangles}, {"serraBallast", &serraBallast},
    {"doughboyRock", &doughboyRock}, {"hearstFountain", &hearstFountain}, {"pinkTriangleMemorial", &pinkTriangleMemorial},
    {"sugimotoPointOfInfinity", &sugimotoPointOfInfinity},
    {"peacePagoda", &sf_lmt17_pagoda_ts::peacePagoda}, {"loveBlocks", &sf_lmt17_misfit_ts::loveBlocks}, {"wheresTheBall", &sf_lmt17_misfit_ts::wheresTheBall},
    {"parkTowerTransbay", &sf_lmt17_a_ts::parkTowerTransbay}, {"aquariumOfTheBay", &sf_lmt17_a_ts::aquariumOfTheBay},
    {"tiBuildingOne", &sf_lmt17_ti_ts::tiBuildingOne}, {"tiHangar", &sf_lmt17_ti_ts::tiHangar}, {"seaLionFloats", &sf_lmt17_sealions_ts::seaLionFloats},
    {"theMargot", &sf_lmt17_margot_ts::theMargot}, {"metreon_135_fourth", &sf_lmt17_margot_ts::metreon_135_fourth},
    {"pier27Plaza", &sf_lmt17_pier27_ts::pier27Plaza}, {"saintIgnatiusChurch", &sf_lmt17_ignatius_ts::saintIgnatiusChurch}, {"mission1390", &sf_lmt17_tenth_ts::mission1390},
    {"musicConcourse", &sf_lmt17_sh_ts::musicConcourse}, {"portsmouthSquareDeck", &sf_lmt17_portsmouth_ts::portsmouthSquareDeck}, {"empressOfChina", &sf_lmt17_portsmouth_ts::empressOfChina},
  };
  return T;
}
inline bool has(const std::string& key) { return tbl().count(key) != 0; }
inline bool build(const std::string& key, MeshBuilder& out, const Fit& fit) {
  auto it = tbl().find(key);
  if (it == tbl().end()) return false;
  it->second(out, fit);
  return true;
}

}  // namespace sf_lmt17
}  // namespace geo
