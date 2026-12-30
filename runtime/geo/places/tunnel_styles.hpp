// places/tunnel_styles.hpp — tunnel-styles.json: how the city's own street tunnels look (geo/tunnels.hpp TunnelStyle).
// A tunnel is found by its street's name, or by name and layer where two roadways lie over each other. `portal` names a
// builder of geo/tunnel_portals.hpp; "bare": a mouth without a face.
#pragma once
#include <optional>
#include "places.hpp"

namespace geo::places {
struct TunnelStyles {
  static constexpr const char* KIND = "tunnel-styles";
  using Colour = std::array<double, 3>;
  struct Tunnel {
    std::string street;
    std::optional<double> layer;
    std::string vault, lamps, walks, portal;
    std::optional<double> spring, crown, twin, wallTop;
    std::optional<Colour> wall, vaultColour;
  };
  std::vector<Tunnel> tunnels;
};
inline void parse(TunnelStyles& s, const Json& j) {
  forEach(j, "tunnels", [&](const Json& e) {
    TunnelStyles::Tunnel t;
    take(e, "street", t.street); take(e, "layer", t.layer);
    take(e, "vault", t.vault); take(e, "lamps", t.lamps); take(e, "walks", t.walks); take(e, "portal", t.portal);
    take(e, "spring", t.spring); take(e, "crown", t.crown); take(e, "twin", t.twin); take(e, "wallTop", t.wallTop);
    take(e, "wall", t.wall); take(e, "vaultColour", t.vaultColour);
    s.tunnels.push_back(std::move(t));
  });
}
}  // namespace geo::places
