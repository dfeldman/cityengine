// landmark_extruded.hpp — landmarks.ts:1964 loadSignModel, realised for the native port: a `type: 'extruded'` sign is the GLB tools/signgen baked (Blender text, extruded,
// optionally with bulbs); here runtime/tools/sign-extruded.mjs bakes that GLB into runtime/assets/signs/ext-<name>.bin and this places it like the TS does (the mesh at the
// sign's x, y, z, turned by its heading, scaled with the host; the GLB faces +z, its front at z = 0, its depth behind). The lettering is plain geometry; the bulbs carry the EMIT tag.
#pragma once
#include "tune.hpp"
#include <cmath>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>
#include "mesh_builder.hpp"
#include "js_trig.hpp"

namespace geo {
namespace landmark_extruded {

TUNE(double, EMIT_KIND, 0.5);     // mesh_builder / bridge_structures EMIT: the vertex alpha the lit materials read as "glows at night"
TUNE(bool, MIRROR_X, true);       // glTF is right-handed, the TS frame left-handed: the GLB's x runs the other way (set false if a shot reads backwards)

/** the file name a spec's `model` ("signs/ghirardelli.glb") bakes to */
inline std::string assetOf(const std::string& model) {
  std::string n = model;
  const size_t s = n.rfind('/'); if (s != std::string::npos) n = n.substr(s + 1);
  const size_t d = n.rfind('.'); if (d != std::string::npos) n = n.substr(0, d);
  return "ext-" + n + ".bin";
}

/** Appends the baked sign in `bytes` to `o`, placed at (p.x, p.y, p.z) turned by p.heading and scaled by `scale`. Returns the triangle count, 0 for a bad file. */
inline long append(const std::string& bytes, const PlacedSign& p, double scale, MeshBuilder& o) {
  const unsigned char* d = (const unsigned char*)bytes.data(); size_t at = 0; const size_t n = bytes.size();
  if (n < 8 || std::memcmp(d, "EXT1", 4) != 0) return 0;
  uint32_t np; std::memcpy(&np, d + 4, 4); at = 8;
  const double s = jsSin(p.heading), c = jsCos(p.heading);
  long tris = 0;
  auto pad4 = [](size_t k) { return (k + 3) & ~(size_t)3; };
  for (uint32_t pi = 0; pi < np; pi++) {
    if (at + 40 > n) return tris;
    const bool emissive = d[at] != 0, wide = d[at + 1] != 0; const double rgb[3] = {d[at + 2] / 255.0, d[at + 3] / 255.0, d[at + 4] / 255.0};
    uint32_t nv, ni; float mn[3], mx[3];
    std::memcpy(&nv, d + at + 8, 4); std::memcpy(&ni, d + at + 12, 4); std::memcpy(mn, d + at + 16, 12); std::memcpy(mx, d + at + 28, 12);
    at += 40;
    const int16_t* q = (const int16_t*)(d + at); at += pad4((size_t)nv * 6);
    const int8_t* oct = nullptr; if (!emissive) { oct = (const int8_t*)(d + at); at += pad4((size_t)nv * 2); }
    const unsigned char* ix = d + at; at += pad4((size_t)ni * (wide ? 4 : 2));
    if (at > n) return tris;
    // model frame -> the host's frame: (x mirrored), scaled, turned by the heading about y, put at the sign's place
    auto put = [&](double x, double y, double z, double& X, double& Y, double& Z) {
      if (MIRROR_X) x = -x;
      X = p.x + (x * c + z * s) * scale; Y = p.y + y * scale; Z = p.z + (-x * s + z * c) * scale;
    };
    auto turn = [&](double x, double y, double z, double& X, double& Y, double& Z) {
      if (MIRROR_X) x = -x;
      X = x * c + z * s; Y = y; Z = -x * s + z * c;
    };
    const uint32_t base = (uint32_t)o.vertexCount();
    std::vector<double> nrm((size_t)nv * 3, 0.0);
    for (uint32_t v = 0; v < nv; v++) {
      double l[3];
      for (int k = 0; k < 3; k++) l[k] = mn[k] + ((double)q[v * 3 + k] + 32768.0) / 65535.0 * ((double)mx[k] - (double)mn[k]);
      double X, Y, Z; put(l[0], l[1], l[2], X, Y, Z);
      o.positions.insert(o.positions.end(), {X, Y, Z});
      o.uvs.insert(o.uvs.end(), {0.0, 0.0});
      o.colors.insert(o.colors.end(), {rgb[0], rgb[1], rgb[2], emissive ? EMIT_KIND : 0.0});
      if (!emissive) {  // octahedral decode
        double x = oct[v * 2] / 127.0, y = oct[v * 2 + 1] / 127.0, z = 1 - std::fabs(x) - std::fabs(y);
        if (z < 0) { const double ox = (1 - std::fabs(y)) * (x >= 0 ? 1 : -1), oy = (1 - std::fabs(x)) * (y >= 0 ? 1 : -1); x = ox; y = oy; }
        const double len = std::sqrt(x * x + y * y + z * z); if (len > 0) { x /= len; y /= len; z /= len; }
        turn(x, y, z, nrm[v * 3], nrm[v * 3 + 1], nrm[v * 3 + 2]);
      }
    }
    auto id = [&](uint32_t i) -> uint32_t { if (wide) { uint32_t k; std::memcpy(&k, ix + (size_t)i * 4, 4); return k; } uint16_t k; std::memcpy(&k, ix + (size_t)i * 2, 2); return k; };
    if (emissive) {  // no stored normals: smooth them from the faces
      for (uint32_t i = 0; i + 2 < ni; i += 3) {
        const uint32_t a = id(i), b = id(i + 1), e = id(i + 2);
        const double* P = &o.positions[(size_t)base * 3];
        const double ux = P[b * 3] - P[a * 3], uy = P[b * 3 + 1] - P[a * 3 + 1], uz = P[b * 3 + 2] - P[a * 3 + 2];
        const double wx = P[e * 3] - P[a * 3], wy = P[e * 3 + 1] - P[a * 3 + 1], wz = P[e * 3 + 2] - P[a * 3 + 2];
        const double nx = uy * wz - uz * wy, ny = uz * wx - ux * wz, nz = ux * wy - uy * wx;
        for (uint32_t v : {a, b, e}) { nrm[v * 3] += nx; nrm[v * 3 + 1] += ny; nrm[v * 3 + 2] += nz; }
      }
    }
    for (uint32_t v = 0; v < nv; v++) {
      double* N = &nrm[v * 3]; const double len = std::sqrt(N[0] * N[0] + N[1] * N[1] + N[2] * N[2]);
      if (len > 0) { N[0] /= len; N[1] /= len; N[2] /= len; } else { N[0] = s; N[1] = 0; N[2] = c; }
      o.normals.insert(o.normals.end(), {N[0], N[1], N[2]});
    }
    // winding: the drawn order's (b - a) x (c - a) points ALONG the face normal in the host frame
    for (uint32_t i = 0; i + 2 < ni; i += 3) {
      uint32_t a = id(i), b = id(i + 1), e = id(i + 2);
      const double* P = &o.positions[(size_t)base * 3];
      const double ux = P[b * 3] - P[a * 3], uy = P[b * 3 + 1] - P[a * 3 + 1], uz = P[b * 3 + 2] - P[a * 3 + 2];
      const double wx = P[e * 3] - P[a * 3], wy = P[e * 3 + 1] - P[a * 3 + 1], wz = P[e * 3 + 2] - P[a * 3 + 2];
      const double* A = &nrm[a * 3]; const double* B = &nrm[b * 3]; const double* E = &nrm[e * 3];
      const double facing = (uy * wz - uz * wy) * (A[0] + B[0] + E[0]) + (uz * wx - ux * wz) * (A[1] + B[1] + E[1]) + (ux * wy - uy * wx) * (A[2] + B[2] + E[2]);
      if (facing < 0) std::swap(b, e);  // (drawn the other way round from MeshBuilder::quad's rule: the host frame's z is negated on the way to Godot, a shot reads it)
      o.indices.insert(o.indices.end(), {base + a, base + b, base + e});
      tris++;
    }
  }
  return tris;
}

}  // namespace landmark_extruded
}  // namespace geo
