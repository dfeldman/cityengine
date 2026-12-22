// app/speedlines.cpp — ui/speedlines.ts: faint streaks rushing out from the middle, only round the edges of the picture, above some 45 km/h (the view widens in ride_port.cpp). Setting `speedlines`.
#include "app.hpp"
#include "settings.hpp"
#include "ui/ui.hpp"
#include <cmath>
#include <cstdlib>
namespace app {
void speedLines(double dt, double v) {
  struct Streak { float a, r, len, w; }; static std::vector<Streak> streaks; static double strength = 0; auto rnd = [] { return (float)std::rand() / RAND_MAX; };
  constexpr int N = 70; constexpr double FROM = 12.5, FULL = 10; constexpr float MIDDLE = 0.45f, FLAT = 0.8f, ALPHA = 0.3f;
  const double want = settings::get("speedlines", 1.0) > 0 ? std::max(0.0, std::min(1.0, (v - FROM) / FULL)) : 0; strength += (want - strength) * std::min(1.0, dt * 3); if (strength < 0.02) return;
  auto fresh = [&](float r) { return Streak{rnd() * 6.2832f, r, 0.05f + rnd() * 0.12f, 0.6f + rnd() * 1.6f}; }; if (streaks.empty()) for (int i = 0; i < N; i++) streaks.push_back(fresh(rnd()));
  const float W = (float)args().w, H = (float)args().h, cx = W / 2, cy = H * MIDDLE, R = std::hypot(W, H) / 2, k = (float)strength;
  for (Streak& s : streaks) {
    s.r += (float)(dt * (0.5 + v / 18)) * (0.6f + s.r); if (s.r > 1.05f) { s = fresh(0.25f + rnd() * 0.1f); continue; }
    const float fade = std::min(1.f, std::max(0.f, (s.r - 0.32f) / 0.2f)) * std::min(1.f, (1.05f - s.r) / 0.15f); if (fade <= 0) continue; const float c = std::cos(s.a), n = std::sin(s.a) * FLAT, r0 = s.r * R, r1 = (s.r + s.len * (0.5f + k)) * R;
    ui::line(cx + c * r0, cy + n * r0, cx + c * r1, cy + n * r1, s.w * std::max(1.f, ui::u()), ui::Col{255, 255, 255, 255}.with(ALPHA * fade * k));
  }
}
}
