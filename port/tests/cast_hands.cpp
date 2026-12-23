// prints the cast: who, tags, height, clothes, and how the hands lie at rest (for geo/cast_riding.hpp)
#include <cstdio>
#include <fstream>
#include <sstream>
#include "cast.hpp"
using namespace geo::cast;
int main() { std::ifstream i("assets/people/cast.bin", std::ios::binary); std::stringstream s; s << i.rdbuf(); Cast C; if (!C.load(s.str())) { std::printf("%s\n", C.error.c_str()); return 1; }
 for (auto& c : C.clips) std::printf("clip %s kind %d frames %d secs %.2f stride %.2f\n", c.name.c_str(), c.kind, c.frames, c.secs, c.stride);
 for (int k = 0; k < BONES; k++) std::printf("ref %d %.3f %.3f %.3f\n", k, C.ref[k].x, C.ref[k].y, C.ref[k].z);
 int n = 0; for (auto& P : C.people) { std::printf("%2d %-24s tags '%s' h %.2f male %.0f age %.2f leg %.3f arm %.3f hipw %.3f hipy %.3f wear", n++, P.name.c_str(), P.tags.c_str(), P.height, P.male, P.age, len(P.joint[14] - P.joint[13]) + len(P.joint[15] - P.joint[14]), len(P.joint[7] - P.joint[6]) + len(P.joint[8] - P.joint[7]), P.joint[13].x, P.joint[13].y); for (auto& w : P.wear) std::printf(" %d(%.2f %.2f %.2f)", (int)w.type, w.c[0], w.c[1], w.c[2]); std::printf("\n");
   if (n < 4) for (int h : {8, 12}) { Vec lo{9, 9, 9}, hi{-9, -9, -9}; int c = 0; Vec mean; const Vec f = norm(P.joint[h] - P.joint[h - 1]); std::vector<float> al; for (auto& v : P.lod[0].v) if (v.bone[0] == h && v.w[0] > 200) { Vec p = Vec{v.p[0], v.p[1], v.p[2]} - P.joint[h]; lo = {std::min(lo.x, p.x), std::min(lo.y, p.y), std::min(lo.z, p.z)}; hi = {std::max(hi.x, p.x), std::max(hi.y, p.y), std::max(hi.z, p.z)}; mean = mean + p; c++; al.push_back(dot(p, f)); } std::printf("   hand %d at %.3f %.3f %.3f forearm %.2f %.2f %.2f n %d lo %.3f %.3f %.3f hi %.3f %.3f %.3f\n", h, P.joint[h].x, P.joint[h].y, P.joint[h].z, f.x, f.y, f.z, c, lo.x, lo.y, lo.z, hi.x, hi.y, hi.z);
      // the hand seen along its own axes
      for (int b = 0; b < 12; b++) { float a0 = b * .016f, y0 = 9, y1 = -9, z0 = 9, z1 = -9; int m = 0; const Vec X = f, Z = norm(Vec{0, 0, 1} - X * X.z), Y = cross(Z, X); for (auto& v : P.lod[0].v) if (v.bone[0] == h) { Vec p = Vec{v.p[0], v.p[1], v.p[2]} - P.joint[h]; const float a = dot(p, X); if (a < a0 || a >= a0 + .016f) continue; m++; y0 = std::min(y0, dot(p, Y)); y1 = std::max(y1, dot(p, Y)); z0 = std::min(z0, dot(p, Z)); z1 = std::max(z1, dot(p, Z)); } std::printf("     %.3f n%d Y %.3f..%.3f Z %.3f..%.3f\n", a0, m, y0, y1, z0, z1); } }
 } }
