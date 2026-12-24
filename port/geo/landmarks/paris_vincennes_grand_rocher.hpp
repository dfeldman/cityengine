// landmarks/paris/vincennes/grand-rocher.ts — Le Grand Rocher de Vincennes: a faux-rock mass from IGN's lidar height grid, and rockField (shared with the zoo's
// Belvedere and the Bois' rock builders). Complete line-by-line port; `// grand-rocher.ts:N` tags. Names live in geo::grand_rocher_ts.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <vector>

#include "../jsnum.hpp"
#include "fit.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "paris_museums_enframe.hpp"
#include "paris_venues_bowl.hpp"

namespace geo {
namespace grand_rocher_ts {

using enframe::EN;
using enframe::Frame;

// grand-rocher.ts:20 OSM's outline, metres east/north of the lidar centre
inline const std::vector<EN> RING = {{-49, 7}, {-29, 14}, {-14, 28}, {-4, 38}, {0, 26}, {6, 20}, {12, 23}, {14, 29}, {16, 28}, {19, 25}, {21, 18}, {24, 11}, {28, -3}, {22, -17}, {23, -21}, {22, -25}, {17, -49}, {-7, -51}, {-9, -39}, {-20, -27}, {-38, -23}, {-40, -22}};
inline const std::string A = "0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ+-=";
// grand-rocher.ts:23-28
constexpr double E0 = -50, N0 = 38, STEP = 2, SINK = 3, EDGE_K = 0.45;
inline const Rgb ROCK = hex("#7d7b7a"), STREAK = hex("#5b5756"), RUST = hex("#84766b"), MOSS = hex("#747468"), LEDGE = hex("#777869");
constexpr double STREAK_F = 0.22, RUST_F = 0.06, LEDGE_NY = 0.8, MOSS_H = 7;
// grand-rocher.ts:31 the height grid
inline const std::vector<std::string> HF = {
  "0000000000000000000000000000000000000000",
  "00000000000000000000003d0000000000000000",
  "0000000000000000000003330000000000000000",
  "0000000000000000000033330000000000000000",
  "0000000000000000000333334000000000000000",
  "0000000000000000003333333000000030000000",
  "0000000000000000033333333000000093000000",
  "00000000000000003333333333000000b8000000",
  "000000000000000333333333333000cca9800000",
  "00000000000000333333333333333cdcb9830000",
  "0000000000000333333333333333ddee97420000",
  "00000000000033333oqro33333333dda94320000",
  "0000000000033333pAECAxvsr33iida985202000",
  "000000003333333mvEEGHEBtrpnkjea895330000",
  "000003333333333uAHGHIFDxrpokjf9776320000",
  "000383333333333ACHHIKMEzxrokjga777222000",
  "0bba9333333i33pAKONNSSSIBuplhed377320000",
  "0ccb33b3333i3szGPQQSSSSOCsqlhgfd87700000",
  "00dd333333hiuBHPSSSX+-SMBrqljihea7630000",
  "00ffhi3333ijuGINSSY+--ZMAqpnmjfc87633000",
  "00gghih3333lnEKQSXX+-=+Nvrqpoie887752000",
  "000hii3333lllwJQTYXZ-=WGusqqoc9887750000",
  "000hiilnopnmlrHNSXXZ-+TDAxuuqca557760000",
  "000hikpsutqmmmsGNTXYZVLFDCAyqca367763000",
  "0000knrswvqmmmksGPVUSMGGGEBzqb9267630000",
  "0000jmrtvvqmkk3dvIMMIFGKJHBzsb7367600000",
  "0000loruuuokjhfdcqtlrEJMKJAvqh9566500000",
  "00000lpponkhffdcbbcclwINLJHvkhd777630000",
  "00000dilkhfecccbbbbbgrCLKIGykhfa87a30000",
  "0000029dfcbba99aaaabcnvHIGxpjhfc87b3b000",
  "000007035787668899abbelvwpmkjhffd7333000",
  "0000000003402058889aabeijjjjjigfea333000",
  "000000000000000567889dfhiiiiihgfda830000",
  "00000000000000003567aeghhihhhggfdb970000",
  "00000000000000000557af3gggggggffdc960000",
  "00000000000000000057aefggggffffeda970000",
  "000000000000000000068eefeeeeeeeeca970000",
  "000000000000000000007dededdddddcba900000",
  "000000000000000000000bccccccbbbaa9900000",
  "0000000000000000000009aaa33999a9a9800000",
  "000000000000000000000389a333888898700000",
  "0000000000000000000003789877876665500000",
  "0000000000000000000000668666776655000000",
  "0000000000000000000000554336333345000000",
  "0000000000000000000000533333000000000000",
  "0000000000000000000000000000000000000000"};

// grand-rocher.ts:82 A faux-rock mass from a lidar height grid (rows north -> south, one character a cell, STEP m apart from (e0, n0))
inline void rockField(MeshBuilder& out, const Frame& F, const std::vector<std::string>& hf, double e0, double n0) {
  const double tag = surfaceTag("rock");
  const int rows = (int)hf.size(), cols = (int)hf[0].size();
  auto raw = [&](int i, int j) -> double { return (j < 0 || j >= rows || i < 0 || i >= cols) ? 0 : (double)(int)A.find(hf[j][i]); };
  auto H = [&](int i, int j) -> double {
    const double h = raw(i, j);
    if (h <= 0) return -SINK;
    return (raw(i - 1, j) != 0 && raw(i + 1, j) != 0 && raw(i, j - 1) != 0 && raw(i, j + 1) != 0) ? h : h * EDGE_K;
  };
  auto P = [&](int i, int j) -> V3 { return F.p(e0 + i * STEP, n0 - j * STEP, H(i, j)); };
  auto colour = [&](const V3& a, const V3& b, const V3& c, int i, double ha) -> Rgb {
    const double u[3] = {b[0] - a[0], b[1] - a[1], b[2] - a[2]}, v[3] = {c[0] - a[0], c[1] - a[1], c[2] - a[2]};
    const double n[3] = {u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0]};
    const double ny = std::fabs(n[1]) / jsOr1(jsHypot({n[0], n[1], n[2]}));
    if (ny > LEDGE_NY && ha < 40) return enframe::tone(LEDGE, 0.96 + enframe::hash(i, ha) * 0.08);
    const double s = enframe::hash(i * 3.1, 7), steep = 1 - ny;
    Rgb c0 = enframe::tone(ROCK, 0.92 + enframe::hash(i, std::floor(ha / 6)) * 0.14);
    if (s < STREAK_F) c0 = enframe::mix(c0, STREAK, steep * (0.2 + enframe::hash(i, 2) * 0.15));
    else if (s > 1 - RUST_F) c0 = enframe::mix(c0, RUST, steep * 0.5);
    return ha < MOSS_H ? enframe::mix(MOSS, c0, ha / MOSS_H) : c0;
  };
  auto tri = [&](const V3& a, const V3& b, const V3& c, int i, double ha) { bowl_ts::quadN(out, {{a, b, c, c}}, {0, 1, 0}, colour(a, b, c, i, ha), tag); };
  for (int j = 0; j + 1 < rows; j++) {
    for (int i = 0; i + 1 < cols; i++) {
      const double h00 = H(i, j), h10 = H(i + 1, j), h01 = H(i, j + 1), h11 = H(i + 1, j + 1);
      if (jsMax(jsMax(h00, h10), jsMax(h01, h11)) <= 0) continue;
      const V3 p00 = P(i, j), p10 = P(i + 1, j), p01 = P(i, j + 1), p11 = P(i + 1, j + 1);
      const double ha = (h00 + h10 + h01 + h11) / 4;
      if (std::fabs(h00 - h11) < std::fabs(h10 - h01)) { tri(p00, p10, p11, i, ha); tri(p00, p11, p01, i, ha); }
      else { tri(p00, p10, p01, i, ha); tri(p10, p11, p01, i, ha); }
    }
  }
}

// grand-rocher.ts:77
inline void grandRocher(MeshBuilder& out, const Fit& fit) { rockField(out, enframe::registerRing(RING, fit), HF, E0, N0); }

}  // namespace grand_rocher_ts

inline void grandRocher(MeshBuilder& out, const Fit& fit) { grand_rocher_ts::grandRocher(out, fit); }

}  // namespace geo
