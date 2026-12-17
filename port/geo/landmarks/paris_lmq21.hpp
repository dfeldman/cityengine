// lmQ21 dispatch: one has/build pair over the builders agent lmQ21 ported (grands, ...). Wired once into landmarks_test.cpp and
// landmarks_port.cpp. A header is added below only after it compiles and its golden key resolves.
#pragma once
#include <functional>
#include <string>
#include <unordered_map>
#include "paris_grands.hpp"
#include "paris_batch2_fronts.hpp"
#include "paris_batch4_bois.hpp"
#include "paris_minor_quarter.hpp"
#include "paris_defense_figurative_west.hpp"

namespace geo {
namespace lmq21 {

using Fn = void (*)(MeshBuilder&, const Fit&);
inline const std::unordered_map<std::string, Fn>& tbl() {
  static const std::unordered_map<std::string, Fn> T = {
    {"printempsMain", &geo::printempsMain}, {"printempsWest", &geo::printempsWest}, {"galeriesHomme", &geo::galeriesHomme},
    {"galeriesMaison", &geo::galeriesMaison}, {"printempsNorth", &geo::printempsNorth}, {"samaritaine", &geo::samaritaine},
    {"samaritaineRivoli", &geo::samaritaineRivoli},
    {"tenonGate", &geo::tenonGate}, {"trousseauGate", &geo::trousseauGate}, {"rothschildGate", &geo::rothschildGate}, {"debreGate", &geo::debreGate},
    {"fochGate", &geo::fochGate}, {"carmesChurch", &geo::carmesChurch},
    {"grandeCascade", &geo::grandeCascade}, {"petiteCascade", &geo::petiteCascade}, {"chaletDesIles", &geo::chaletDesIles}, {"kiosqueEmpereur", &geo::kiosqueEmpereur},
    {"daumesnilTemple", &geo::daumesnilTemple}, {"tourAuxFigures", &geo::tourAuxFigures}, {"rothschildChateau", &geo::rothschildChateau}, {"rothschildRocks", &geo::rothschildRocks},
    {"ceinturePavilion", &geo::ceinturePavilion}, {"extensionDrums", &geo::extensionDrums}, {"bergeresCupolas", &geo::bergeresCupolas}, {"tourBoucry", &geo::tourBoucry},
    {"aubervilliersWarehouse", &geo::aubervilliersWarehouse}, {"aubervilliersShed", &geo::aubervilliersShed}, {"puteauxCemetery", &geo::puteauxCemetery}, {"valDeGraceCloitre", &geo::valDeGraceCloitre},
    {"defenseTindaro", &geo::defenseTindaro}, {"defenseIkaria", &geo::defenseIkaria}, {"defenseColosse", &geo::defenseColosse}, {"defenseQuatreTetes", &geo::defenseQuatreTetes},
    {"defenseTelephone", &geo::defenseTelephone}, {"defenseConnaissance", &geo::defenseConnaissance}, {"defenseBronzeVoyageur", &geo::defenseBronzeVoyageur},
    {"defenseBeauTemps", &geo::defenseBeauTemps}, {"defenseEnvol", &geo::defenseEnvol}, {"defensePoire", &geo::defensePoire}, {"defenseSerpent", &geo::defenseSerpent},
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

}  // namespace lmq21
}  // namespace geo
