// balloons_geo — port/geo/balloons.hpp behind plain types (its own translation unit, as skyline_geo / landmarks_port: geo/landmarks/kit.hpp clashes with ground_port.h's geo headers).
#pragma once
#include <cstdint>
#include <memory>
#include <string>
#include <vector>
namespace bln {
struct Mesh { std::vector<double> positions, normals, uvs, colors; std::vector<uint32_t> indices; };
/** which: 0 = the Ballon de Paris, 1 = the Vasque */
void floatMesh(int which, Mesh& out);
void cableMesh(Mesh& out);
void where(int which, std::string& id, double& lat, double& lon);
class Sim {
 public:
  Sim(int which, double x, double z, double ground);
  ~Sim();
  void update(double dt);
  double height() const;
  bool mooredNow() const;   // at the ground, boardable
  void place(std::string& name, double& ground, double& moored, double& top) const;
  /** Babylon row-major matrices: the rising part (sway, move) and the cable (scale, move) */
  const double* fm() const;
  const double* cm() const;
 private:
  struct Impl; std::unique_ptr<Impl> I;
};
}  // namespace bln
