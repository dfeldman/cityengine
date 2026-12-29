// balloons_port.cpp — see balloons_port.h. Counterpart: render/paris/balloons.ts Balloon (constructor, update) over geo/balloons.hpp (balloons_geo.cpp).
#include "ground_port.h"  // first: the geo headers behind it (see layers_port.cpp)
#include "balloons_port.h"
#include "game/balloon_ride.hpp"
#include "balloons_geo.h"
#include "quality.h"
#include "look_port.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <godot_cpp/classes/mesh_instance3d.hpp>
#include <godot_cpp/classes/node3d.hpp>
#include <godot_cpp/variant/basis.hpp>
#include <godot_cpp/variant/transform3d.hpp>

namespace cityport {
using namespace godot;
namespace {
constexpr double VASQUE_LIT = 0.6;   // the Tuileries balloon after dark: how brightly its foot glows
bool envOn(const char* n) { const char* v = std::getenv(n); return v && *v && std::string(v) != "0"; }
Transform3D xf(const double* m) {  // Babylon row-major (row vectors): the images of the axes are the rows; Godot's Basis takes them as columns
  return Transform3D(Basis(Vector3((real_t)m[0], (real_t)m[1], (real_t)m[2]), Vector3((real_t)m[4], (real_t)m[5], (real_t)m[6]), Vector3((real_t)m[8], (real_t)m[9], (real_t)m[10])), Vector3((real_t)m[12], (real_t)m[13], (real_t)m[14]));
}
}

struct BalloonPort::Impl {
  struct B { int which = 0; std::string id; double x = 0, z = 0; std::string tileKey; std::unique_ptr<bln::Sim> sim; std::unique_ptr<geo::game::BalloonRide> ride; Node3D* root = nullptr; MeshInstance3D *flt = nullptr, *cab = nullptr; bool shown = false; };
  Node3D* parent = nullptr; gp::GroundMats* mats = nullptr; geo::CityData* cd = nullptr;
  bool on = false, log = false, force = false; double TILE = 200, clock = 0; long tris = 0;
  std::vector<B> bs;

  MeshInstance3D* addPart(Node3D* to, const std::string& name, const bln::Mesh& m) {
    geo::MeshBuilder mb; mb.positions = m.positions; mb.normals = m.normals; mb.uvs = m.uvs; mb.colors = m.colors; mb.indices = m.indices;
    if (name == "vasque:float") {   // PORT-ONLY: a round envelope (the builder's bands are flat), and after dark the ring of light, the balloon lit from below by it
      const float night = (float)lk::state().NIGHT; constexpr double CY = 19;   // geo/balloons.hpp vasqueFloat: 8 + 11
      for (size_t i = 0, k = 0; i + 2 < mb.positions.size(); i += 3, k += 4) {
        double* c = &mb.colors[k]; const double x = mb.positions[i], y = mb.positions[i + 1] - CY, z = mb.positions[i + 2], l = std::sqrt(x * x + y * y + z * z);
        if (c[0] > 0.99 && c[2] < 0.3) c[3] = geo::EMIT;   // the flame
        else if (c[0] > 0.94 && c[1] > 0.94 && l > 5) {
          mb.normals[i] = x / l; mb.normals[i + 1] = y / l; mb.normals[i + 2] = z / l;
          if (night > 0.3f) { const double up = std::clamp(0.5 - 0.5 * y / 11, 0.0, 1.0), g = VASQUE_LIT * (0.12 + 0.88 * up * up); c[0] = g; c[1] = g * 0.72; c[2] = g * 0.38; c[3] = 0.42; }
        }
      }
    }
    gp::Part pt; pt.name = name; pt.mat = "cartoonStatic"; pt.tag = "solid"; pt.pri = 0;  // balloons.ts:104 cartoonMaterial(scene), group 3
    pt.d = gp::pack(mb, true); pt.mesh = gp::toMesh(pt.d, false); pt.d = gp::PackedMesh();
    tris += (long)m.indices.size() / 3;
    Node3D* nd = gp::makeNode(pt, mats->get(pt), String(name.c_str()));
    to->add_child(nd);
    return Object::cast_to<MeshInstance3D>(nd);
  }
  void build(B& b) {
    const double ground = cd->heightAt(b.x, b.z);
    b.sim.reset(new bln::Sim(b.which, b.x, b.z, ground));
    b.sim->update(clock);  // the cycle has been running since the ride began (the TS updates every frame; here only when built)
    b.root = memnew(Node3D); b.root->set_name(String(("balloon:" + b.id).c_str())); parent->add_child(b.root);
    bln::Mesh fm, cm; bln::floatMesh(b.which, fm); bln::cableMesh(cm);
    b.flt = addPart(b.root, b.id + ":float", fm); b.cab = addPart(b.root, b.id + ":cable", cm);
    b.shown = true;
    { geo::game::BalloonRide& r = *b.ride; b.sim->place(r.rideName, r.by, r.moored, r.top); r.bx = b.x; r.bz = b.z; r.floor = b.which == 0 ? 0.3 : 2.2; r.offBanner = b.which == 0 ? "Back in the Parc André-Citroën" : "Back in the Tuileries"; }   // balloons.ts:44
    if (log) std::fprintf(stderr, "[balloons] %s built at (%.1f, %.1f) ground %.1f: %ld triangles so far\n", b.id.c_str(), b.x, b.z, ground, tris);
  }
};

BalloonPort::BalloonPort(Node3D* parent, gp::GroundMats* mats, geo::CityData& cd) : I(new Impl()) {
  Impl& m = *I; m.parent = parent; m.mats = mats; m.cd = &cd; m.TILE = cd.TILE; m.log = envOn("GP_BALLOONLOG"); m.force = envOn("GP_BALLOONFORCE");
  m.on = gq::cfg().balloons && !envOn("GP_NOBALLOONS") && !envOn("GP_NOEXTRAS");
  if (!m.on || !geo::profile::isParisLook(*cd.profile)) return;  // game.ts:1821 Paris only
  const geo::Projection pr({cd.index["origin"]["lat"].n, cd.index["origin"]["lon"].n});
  for (int w = 0; w < 2; w++) {
    Impl::B b; b.which = w; double lat, lon; bln::where(w, b.id, lat, lon);
    const auto p = pr.toLocal({lat, lon}); b.x = p.x; b.z = p.z;
    b.tileKey = geo::tileKeyStr(std::floor(p.x / m.TILE), std::floor(p.z / m.TILE));
    b.ride.reset(new geo::game::BalloonRide()); b.ride->rideId = b.id;
    m.bs.push_back(std::move(b));
  }
}
BalloonPort::~BalloonPort() {}
int BalloonPort::count() const { return I ? (int)I->bs.size() : 0; }
geo::game::BoardRide* BalloonPort::ride(int i) { return I && i >= 0 && i < (int)I->bs.size() ? I->bs[(size_t)i].ride.get() : nullptr; }
int BalloonPort::built() const { int n = 0; if (I) for (const auto& b : I->bs) n += b.sim ? 1 : 0; return n; }
long BalloonPort::triangles() const { return I ? I->tris : 0; }
double BalloonPort::height(int i) const { return I && i >= 0 && i < (int)I->bs.size() && I->bs[(size_t)i].sim ? I->bs[(size_t)i].sim->height() : 0; }

void BalloonPort::update(double dt, double x, double z) {
  Impl& m = *I;
  if (!m.on) return;
  m.clock += std::min(dt, 0.25);
  const double range = gq::cfg().balloonRange;
  for (Impl::B& b : m.bs) {
    const bool near = m.force || std::hypot(x - b.x, z - b.z) < range;
    if (!b.sim) {
      if (!near || (!m.force && !m.cd->has(b.tileKey))) continue;  // (its own tile must be loaded: the ground under it is its foot)
      m.build(b);
    } else b.sim->update(std::min(dt, 0.25));
    b.ride->ready = near; b.ride->moved(std::min(dt, 0.25), b.sim->height(), b.sim->mooredNow());
    if (near != b.shown) { b.root->set_visible(near); b.shown = near; }
    if (!near) continue;
    b.flt->set_transform(xf(b.sim->fm())); b.cab->set_transform(xf(b.sim->cm()));
  }
}
}  // namespace cityport
