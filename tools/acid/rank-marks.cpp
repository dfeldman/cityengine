// Triangles and build time of every landmark on its real outline (round 8). First rank-marks.py OUT; then, in the repository:
//   clang++ -std=c++17 -O1 -w -Iruntime/base -Iruntime/geo -Iruntime/tests tools/acid/rank-marks.cpp -lz -o OUT/rank; OUT/rank < OUT/marks.tsv | sort -rn | head -60
#include <chrono>
#include <iostream>
#include <sstream>
#include "../../runtime/tests/compare.hpp"
#include "../../runtime/godot/src/landmarks_port.cpp"
int main() { std::string l; while (std::getline(std::cin, l)) { std::vector<std::string> f; std::stringstream s(l); std::string w; while (std::getline(s, w, '\t')) f.push_back(w); f.resize(13);
  lmk::Input i; i.proc = f[2]; i.haussmann = f[0] == "paris"; const auto num = [&](int k, bool& has, double& v) { if (f[k] != "-") has = true, v = std::stod(f[k]); }; bool sc = false;
  num(3, i.hasFront, i.front); num(4, i.hasRotate, i.rotateDeg); num(5, i.hasSize, i.sx); num(6, i.hasSize, i.sz); num(7, i.hasHeight, i.height); num(8, sc, i.scale); i.buildingHeight = std::stod(f[9]); i.drape = f[10] == "1";
  std::stringstream r(f[12]); double v; while (r >> v) i.ring.push_back(v); i.hasRing = !i.ring.empty(); i.atPoint = !i.hasRing && i.hasSize; lmk::Output o; const auto t = std::chrono::steady_clock::now(); bool ok = false;
  try { ok = lmk::build(i, [](double, double) { return 7.; }, o); } catch (const std::exception& e) { std::fprintf(stderr, "%s: %s\n", f[2].c_str(), e.what()); }
  size_t n = o.indices.size() / 3; for (const auto& q : o.rotors) n += q.indices.size() / 3; const size_t c = o.close ? o.close->indices.size() / 3 : 0;
  double b[4] = {1e9, 1e9, -1e9, -1e9}, y0 = 1e9, y1 = -1e9; for (size_t k = 0; k + 2 < o.positions.size(); k += 3) { b[0] = std::min(b[0], o.positions[k]); b[2] = std::max(b[2], o.positions[k]); y0 = std::min(y0, o.positions[k + 1]); y1 = std::max(y1, o.positions[k + 1]); b[1] = std::min(b[1], o.positions[k + 2]); b[3] = std::max(b[3], o.positions[k + 2]); }   // (as placed, ground 7, its point 0,0)
  std::printf("%zu\t%zu\t%.0f ms\t%s\t%s\t%s\t%s\t%.0f..%.0f,%.0f..%.0f\t%.1f..%.1f\n", n + c, c, std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t).count(), ok ? "ok" : "NOT BUILT", f[0].c_str(), f[2].c_str(), f[1].c_str(), b[0], b[2], b[1], b[3], y0, y1); std::fflush(stdout); } }
