#include "balloons_geo.h"
#include "balloons.hpp"
namespace bln {
static const geo::balloons::Spec& spec(int w) { return w == 0 ? geo::balloons::BALLON_DE_PARIS : geo::balloons::VASQUE; }
static void take(geo::MeshBuilder& mb, Mesh& o) { o.positions = std::move(mb.positions); o.normals = std::move(mb.normals); o.uvs = std::move(mb.uvs); o.colors = std::move(mb.colors); o.indices = std::move(mb.indices); }
void floatMesh(int which, Mesh& out) { geo::MeshBuilder mb; if (which == 0) geo::balloons::citroenBallonFloat(mb); else geo::balloons::vasqueFloat(mb); take(mb, out); }
void cableMesh(Mesh& out) { geo::MeshBuilder mb; geo::balloons::cableMesh(mb); take(mb, out); }
void where(int which, std::string& id, double& lat, double& lon) { id = spec(which).id; lat = spec(which).lat; lon = spec(which).lon; }
struct Sim::Impl { geo::balloons::Balloon b; Impl(int w, double x, double z, double g) : b(spec(w), x, z, g) {} };
Sim::Sim(int which, double x, double z, double ground) : I(new Impl(which, x, z, ground)) {}
Sim::~Sim() {}
void Sim::update(double dt) { I->b.update(dt); }
double Sim::height() const { return I->b.height(); }
bool Sim::mooredNow() const { return std::fmod(I->b.t, I->b.period()) < I->b.spec.dwell; }
void Sim::place(std::string& name, double& ground, double& moored, double& top) const { name = I->b.spec.name; ground = I->b.by; moored = I->b.spec.moored; top = I->b.spec.top; }
const double* Sim::fm() const { return I->b.fm; }
const double* Sim::cm() const { return I->b.cm; }
}  // namespace bln
