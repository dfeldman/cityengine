// traffic/side.hpp — on which side of the street one drives. Everything that lies "to the right" because traffic keeps right asks here.
//
// Lateral places in the simulation are KERB coordinates: metres from the middle of the street towards the kerb one keeps to, + there, - towards the oncoming
// lane. sideSign (+1 keeps right, -1 keeps left) turns them into metres to the RIGHT of the way one looks, and back: the same factor. At +1 nothing changes, to the last bit.
// The sign reaches the simulation as RideGraph::side, set once from the profile (traffic.side); the city's own building steps read profile->traffic.side.
#pragma once
#include <string>
#include "tune.hpp"

namespace geo {
namespace side {

TUNE(int, DRIVE_SIDE, 0);   // tests: 0 what the profile says, 1 all keep right, -1 all keep left (TUNE_side_DRIVE_SIDE=-1)

inline double sideSign(const std::string& word) { return DRIVE_SIDE != 0 ? (DRIVE_SIDE < 0 ? -1.0 : 1.0) : word == "left" ? -1.0 : 1.0; }

/** the turn across the oncoming lane (left where one keeps right), and the short one round the near corner. T: ride::Turn */
template <class T> T acrossTurn(double sign) { return sign > 0 ? T::Left : T::Right; }
template <class T> T nearTurn(double sign) { return sign > 0 ? T::Right : T::Left; }

/** `p` moved `kerb` metres towards the kerb of one who looks along `cosH, sinH` (heading 0 = +z, growing to +x) */
template <class P> P towardsKerb(double sign, P p, double cosH, double sinH, double kerb) { const double r = sign * kerb; return {p.x + cosH * r, p.z - sinH * r}; }

/** town::bays' sides (1 the right, 2 the left as the line runs), chosen for traffic that keeps right */
inline int kerbBits(double sign, int bits) { return sign > 0 ? bits : ((bits & 1) << 1) | ((bits & 2) >> 1); }

}  // namespace side
}  // namespace geo
