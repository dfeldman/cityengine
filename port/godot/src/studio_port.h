// studio_port.h — one thing on a plain ground under the game's own sky, light and materials, for quick pictures (tools/ml1-live.py studio): a landmark, a statue with its pedestal, a boat, a person.
// It takes the ride's place in the scene when GP_STUDIO=1 (app.cpp startRide): no tiles, streets, traffic, crowd, far city or shop rooms are loaded. What it draws comes from the same builders
// (ground_port.h lmParts, statues_port, boats_own, cast_port) and GroundMats, and stands in the same trace grid.
#pragma once
#include <godot_cpp/classes/node3d.hpp>
#include <memory>
#include <string>
namespace godot {
class StudioPort : public Node3D {
  GDCLASS(StudioPort, Node3D)
 public:
  StudioPort(); ~StudioPort();
  void start(const std::string& repo, const std::string& city);
  /** the next thing: "landmark:cityHall bearing=90 dist=120 up=3 aim=25 fov=50 ground=paving|grass|water person=1 level=near|mid|far at=x,z". Only keys: the same thing from elsewhere */
  bool set(const std::string& spec);
  std::string state() const;      // "ready=1 stage=3 shown=3 …": shown = stage once the thing, its light grid and its models are in
  void _process(double delta) override;
  struct Impl;
 protected:
  static void _bind_methods() {}
 private:
  std::unique_ptr<Impl> I;
};
namespace studio {
bool on();                        // GP_STUDIO=1
StudioPort*& now();
}
}  // namespace godot
