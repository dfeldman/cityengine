// skyline_port.h — the bay's skyline stand-ins seen from San Francisco: downtown Oakland, Emeryville, Berkeley, Burlingame and the Port of Oakland's cranes
// (render/landmarks/sf/far-clusters.ts over geo/far_clusters.hpp; placement from render/landmarks.ts placeSkyline). The TS draws each stand-in shrunk to 80 m from the eye in
// render group 0 under the ground stencil; the Godot ground has no stencil, so here the same angles are kept but the stand-in is pushed out to R = FAR_FRAC x the camera's far plane
// (behind everything the city streams, in front of the dome) and scaled R/d, with the TS's per-stand-in haze (fog uniform per material). Windows light after dark through the cartoon
// material's glass branch (bay/storey uvs). San Francisco's region only. Main thread; nodes are class members (no static Refs).
// Also the package's own skyline (index.json `skyline`, tools/cities.ts: the Golden Gate, the Bay Bridge, Sutro Tower; Paris's towers) for every city, built by
// landmarks_port.cpp buildSkyline, standing where the same-named NEAR entry does and hidden within SKYLINE_SWAP of it (landmarks.ts:1268, 2029); GP_NOSKYLINE=1 kills those.
// Tunables: quality.h farClusters / farClusterMinH; GP_NOFARCLUSTERS=1 kills it; GP_SKYLOG=1 logs each stand-in's anchor; GP_SKYFAR=<frac> overrides FAR_FRAC.
#pragma once
#include <functional>
#include <memory>
#include <string>

namespace godot { class Node3D; class Camera3D; struct Transform3D; }
namespace gp { struct GroundMats; }

namespace cityport {
class SkylinePort {
 public:
  using GroundAt = std::function<double(double, double)>;
  /** `parent` carries the TS frame's z flip; `groundAt` (may be empty) the city's terrain for placeSkyline's foot clamp */
  SkylinePort(godot::Node3D* parent, gp::GroundMats* mats, const std::string& root, const std::string& cityId, GroundAt groundAt);
  ~SkylinePort();
  /** one frame: the camera and its position in the TS frame (z negated) */
  void update(godot::Camera3D* cam, double ex, double ey, double ez);
  int count() const;
  /** the named stand-in's transform under `parent` while it is drawn (render/paris/eiffel-night.ts rides `skyline:Tour Eiffel`); false when it is not */
  bool standIn(const char* name, godot::Transform3D& out) const;
  long triangles() const;
 private:
  struct Impl;
  std::unique_ptr<Impl> I;
};
}  // namespace cityport
