# the trailer's camera: put into a COPY of engine/app/film.cpp (only the frozen copy on ml1 gets it). --film-cam=az0,az1,dist0,dist1,up0,up1,aim,ahead,fov : degrees from behind him (0 behind, 180 in front), metres; from the first to the second over the filmed seconds
import sys
t=open(sys.argv[1]).read(); H='static double num('
cam='''static double C[9]; static bool camOn = false;
static void camera(RidePort* r, double dt) {
  static double hx = 0, hz = 0, y = 0; static bool first = true; Camera3D* c = SceneTree::get()->root->cam; const auto p = r->place(); if (!c || !p.ok) return; const double sx = std::sin(p.heading), sz = -std::cos(p.heading), k = first ? 1 : 1 - std::exp(-dt / 1.1), q = first ? 1 : 1 - std::exp(-dt / 0.35);
  hx += (sx - hx) * k; hz += (sz - hz) * k; y += (p.y - y) * q; first = false; const double l = std::max(1e-6, std::hypot(hx, hz)), fx = hx / l, fz = hz / l; const double t = std::clamp((r->hud().sim - F.s0 - O.skip) / std::max(0.1, O.seconds), 0.0, 1.0); auto mix = [&](int i) { return C[i] + (C[i + 1] - C[i]) * t; };
  const double a = mix(0) * M_PI / 180, d = mix(2), up = mix(4), bx = -(fx * std::cos(a) - fz * std::sin(a)), bz = -(fx * std::sin(a) + fz * std::cos(a)); r->freeCamera = true; c->set_fov((float)C[8]); double Y = y + up; const double wx = p.x + bx * d, wz = -p.z + bz * d; { const double g = r->ground(wx, -wz); if (g < y + 3.2) Y = std::max(Y, g + 0.5); }
  c->look_at_from_position(Vector3((float)wx, (float)Y, (float)wz), Vector3((float)(p.x + fx * C[7]), (float)(y + C[6]), (float)(-p.z + fz * C[7])), Vector3(0, 1, 0));
}
'''
i=t.index(H); t=t[:i]+cam+t[i:]
t=t.replace('O.power = o.count("power") > 0;','O.power = o.count("power") > 0; if (o.count("film-cam")) camOn = std::sscanf(o["film-cam"].c_str(), "%lf,%lf,%lf,%lf,%lf,%lf,%lf,%lf,%lf", C, C+1, C+2, C+3, C+4, C+5, C+6, C+7, C+8) == 9;',1)
s='if (++F.sub >= subs)'; assert s in t; t=t.replace(s,'if (camOn) camera(r, step); '+s,1)
open(sys.argv[2],'w').write(t)
