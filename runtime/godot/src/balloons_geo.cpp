#include "balloons_geo.h"
#include "balloons.hpp"
namespace bln {
static void take(geo::MeshBuilder& mb, Mesh& o) { o.positions = std::move(mb.positions); o.normals = std::move(mb.normals); o.uvs = std::move(mb.uvs); o.colors = std::move(mb.colors); o.indices = std::move(mb.indices); }
void floatMesh(const geo::balloons::Spec& s, Mesh& out) { geo::MeshBuilder mb; if (s.fireBowl) geo::balloons::vasqueFloat(mb); else geo::balloons::citroenBallonFloat(mb); take(mb, out); }
void cableMesh(Mesh& out) { geo::MeshBuilder mb; geo::balloons::cableMesh(mb); take(mb, out); }
struct Sim::Impl { geo::balloons::Balloon b; Impl(const geo::balloons::Spec& s, double x, double z, double g) : b(s, x, z, g) {} };
Sim::Sim(const geo::balloons::Spec& s, double x, double z, double ground) : I(new Impl(s, x, z, ground)) {}
Sim::~Sim() {}
void Sim::update(double dt) { I->b.update(dt); }
double Sim::height() const { return I->b.height(); }
bool Sim::mooredNow() const { return std::fmod(I->b.t, I->b.period()) < I->b.spec.dwell; }
void Sim::place(std::string& name, double& ground, double& moored, double& top) const { name = I->b.spec.name; ground = I->b.by; moored = I->b.spec.moored; top = I->b.spec.top; }
const double* Sim::fm() const { return I->b.fm; }
const double* Sim::cm() const { return I->b.cm; }
}  // namespace bln
