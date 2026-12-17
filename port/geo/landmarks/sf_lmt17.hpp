// lmT17 dispatch: has/build over the SF long-tail builders agent lmT17 ported. Wired once into landmarks_test.cpp and landmarks_port.cpp.
#pragma once
#include <functional>
#include <string>
#include <unordered_map>
#include "sf_lmt17_minor.hpp"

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
