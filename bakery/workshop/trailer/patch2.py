# more of the trailer's camera, frozen copy only: GP_FILMWAIT=cable|truck starts the pictures when such a car is just ahead of the rider (his speed then follows the cable car's). python3 -I patch2.py film.cpp ride_port.cpp(in) ride_port.cpp(out)
import sys
f=sys.argv[1]; t=open(f).read()
i=t.index('namespace app'); t=t[:i]+'extern "C" { double film_car[5]; }\n'+t[i:]
a='const double per = O.speed / O.fps;'; assert a in t; t=t.replace(a,'const double per = filmWait() ? 0.1 : O.speed / O.fps;',1)
a='double before(RidePort* r, double dt) {'; assert a in t
t=t.replace(a,'''static bool filmWait() { static const bool w = std::getenv("GP_FILMWAIT") != nullptr; return w && O.skip > 1e8; }
static void filmLook(RidePort* r, double t) {
  static double skip = O.skip; if (!std::getenv("GP_FILMWAIT")) return; if (skip < 1e8 && O.skip == skip && t < 0.5) { O.skip = 1e9; return; } if (!filmWait() || t < skip) return;
  const auto p = r->place(); const double dx = film_car[1] - p.x, dz = film_car[3] - p.z, fx = std::sin(p.heading), fz = std::cos(p.heading), on = dx * fx + dz * fz, side = std::fabs(dx * fz - dz * fx), same = std::sin(film_car[4]) * fx + std::cos(film_car[4]) * fz; const bool cable = std::getenv("GP_FILMWAIT")[0] == 'c';
  const bool met = film_car[0] > 0 && on > (cable ? 5 : 8) && on < (cable ? 20 : 34) && side < 7 && std::fabs(same) > 0.9 && r->hud().speed > 2.5;
  if (met || t > 420) { O.skip = t; if (met && cable && same > 0) O.kmh = 17; say("FILM met %d: %.0f m on, %.1f m aside, same way %.1f, after %.0f s", {(int64_t)met, on, side, same, t}); }
}
'''+a,1)
a='if (t >= O.skip) {'; assert a in t; t=t.replace(a,'filmLook(r, t); '+a,1); open(f,'w').write(t)
s=open(sys.argv[2]).read(); a='      { static const bool LOG = std::getenv("GP_TRAMLOG") != nullptr; static long n'; assert s.count(a)==1
s='extern "C" double film_car[5];\n'+s.replace(a,'      { static const char* fw = std::getenv("GP_FILMWAIT"); if (fw) { double* q = film_car; q[0] = fw[0] == \'c\' ? (m.trams && m.trams->nearestCar(q[1], q[2], q[3], q[4])) : (m.cars && m.cars->nearestCar(q[1], q[2], q[3], q[4])); } }\n'+a,1); open(sys.argv[3],'w').write(s)
