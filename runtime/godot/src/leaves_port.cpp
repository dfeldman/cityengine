// leaves_port.cpp — see leaves_port.h
#include "leaves_port.h"
using namespace godot;
namespace gp {
namespace lf = geo::leaffall;
double Leaves::sizeOf(const lf::Leaf& l) { static constexpr double S[5] = {0.145, 0.072, 0.105, 0.105, 0.085}; return S[l.kind < 5 ? l.kind : 1] * (0.62 + 0.76 * l.size / 255.0) * LEAF_SCALE; }
Basis Leaves::lying(const lf::Leaf& l) {   // turned about, on the ground's lean, one side a little up
  const double a = l.spin / 255.0 * 6.2831853, tilt = ((l.curl * 7) % 255 / 255.0 - 0.5) * 0.5; Vector3 up((float)(l.nx / 100.0 + tilt * std::sin(a)), 1, (float)(l.nz / 100.0 + tilt * std::cos(a))); up.normalize();
  Vector3 f((float)std::sin(a), 0, (float)std::cos(a)); f = (f - up * f.dot(up)).normalized(); const Vector3 s = up.cross(f); Basis b; b.set_column(0, s); b.set_column(1, up); b.set_column(2, f); return b;
}
void Leaves::write(float* q, const lf::Leaf& l, double x, double y, double z, const Basis& b) {
  const float s = (float)sizeOf(l); const double p[3] = {x, y, z}; for (int i = 0; i < 3; i++) { for (int j = 0; j < 3; j++) q[i * 4 + j] = b.rows[i][j] * s; q[i * 4 + 3] = (float)p[i]; }
  q[12] = (float)l.kind + l.hue / 257.f; q[13] = l.curl / 255.f; q[14] = (float)((l.hue * 31 + l.spin * 17 + l.size) % 251) / 251.f + 0.0013f; q[15] = (float)((l.spin * 5 + l.curl * 3 + l.size) % 251) / 251.f;
}
void Leaves::build(Node3D* root) {
  PackedVector3Array P, N; PackedInt32Array I; constexpr int A = 3, B = 4; for (int j = 0; j <= B; j++) for (int i = 0; i <= A; i++) { P.push_back(Vector3(i / (float)A - 0.5f, 0, j / (float)B - 0.5f)); N.push_back(Vector3(0, 1, 0)); }
  for (int j = 0; j < B; j++) for (int i = 0; i < A; i++) { const int q = j * (A + 1) + i; for (int e : {q, q + 1, q + A + 1, q + 1, q + A + 2, q + A + 1}) I.push_back(e); }
  Array a; a.resize(Mesh::ARRAY_MAX); a[Mesh::ARRAY_VERTEX] = P; a[Mesh::ARRAY_NORMAL] = N; a[Mesh::ARRAY_INDEX] = I; Ref<ArrayMesh> mesh; mesh.instantiate(); mesh->add_surface_from_arrays(Mesh::PRIMITIVE_TRIANGLES, a);
  const auto material = [](const char* path) { Ref<ShaderMaterial> m; m.instantiate(); m->set_shader(ResourceLoader::get_singleton()->load(path)); return m; }; mat = material("res://shaders/port/leaf-ground.gdshader"); dark = material("res://shaders/port/leaf-ground-shadow.gdshader");
  const auto multi = [&](Ref<MultiMesh>& m, int n) { m.instantiate(); m->set_transform_format(MultiMesh::TRANSFORM_3D); m->set_use_colors(false); m->set_use_custom_data(true); m->set_mesh(mesh); m->set_instance_count(n); m->set_visible_instance_count(0); };
  const auto node = [&](const char* name, const Ref<MultiMesh>& m, const Ref<ShaderMaterial>& s) { auto* n = memnew(MultiMeshInstance3D); n->set_name(name); n->set_multimesh(m); n->set_material_override(s); n->set_custom_aabb(AABB(Vector3(-1e5f, -500, -1e5f), Vector3(2e5f, 2000, 2e5f))); n->set_cast_shadows_setting(GeometryInstance3D::SHADOW_CASTING_SETTING_OFF); root->add_child(n); };
  multi(mm, std::max((int)LEAVES_MOST, (int)LEAVES_PHONE)); multi(airM, AIR); node("leaves", mm, mat); node("leaves_dark", mm, dark); node("leaves_air", airM, mat);
}
void Leaves::gather(double x, double z) {
  ax = x; az = z; dirty = false; settle(); shown.clear(); const double R = LEAVES_FAR; const int most = std::min((int)mm->get_instance_count(), gq::cfg().litter ? (int)LEAVES_MOST : (int)LEAVES_PHONE); std::vector<std::pair<double, std::pair<lf::Tile*, std::pair<uint32_t, uint32_t>>>> cells; const int n = (int)std::ceil(R / lf::CELL);
  for (int i = -n; i <= n; i++) for (int j = -n; j <= n; j++) { const double cx = (std::floor(x / lf::CELL) + i + 0.5) * lf::CELL, cz = (std::floor(z / lf::CELL) + j + 0.5) * lf::CELL, d = std::hypot(cx - x, cz - z); if (d > R + 5) continue; const int64_t k = lf::cellKey(cx, cz); for (auto& kv : tiles) { auto it = kv.second.cells.find(k); if (it != kv.second.cells.end()) cells.push_back({d, {&kv.second, it->second}}); } }
  std::sort(cells.begin(), cells.end(), [](const auto& a, const auto& b) { return a.first < b.first; }); for (auto& c : cells) for (uint32_t i = c.second.second.first; i < c.second.second.second && (int)shown.size() < most; i++) { lf::Leaf& l = c.second.first->leaves[i]; if (std::hypot(l.x - x, l.z - z) < R) shown.push_back({l.x, l.z, &l}); }
  PackedFloat32Array B; B.resize((int64_t)mm->get_instance_count() * 16); float* q = B.ptrw(); std::fill(q, q + B.size(), 0.f); for (size_t i = 0; i < shown.size(); i++) { const lf::Leaf& l = *shown[i].l; write(q + i * 16, l, l.x, l.y, l.z, lying(l)); } mm->set_buffer(B); mm->set_visible_instance_count((int)shown.size()); drawn = (long)shown.size();
}
void Leaves::launch(size_t i, double up, double vx, double vz) {
  Shown& s = shown[i]; if (!s.l) return; for (Fly& f : fly) if (!f.on) {
    f = Fly(); f.on = true; f.l = *s.l; f.home = s.l; f.slot = (int)i; f.x = f.l.x; f.y = f.l.y + 0.02; f.z = f.l.z; f.vx = vx; f.vy = up; f.vz = vz; f.a = f.l.spin / 255.0 * 6.283; f.wa = (r() - 0.5) * 14; f.wb = (r() - 0.5) * 18; s.l = nullptr;
    mm->set_instance_transform(f.slot, Transform3D(Basis::from_scale(Vector3(0, 0, 0)), Vector3((float)f.x, (float)f.y - 1, (float)f.z))); return; }
}
void Leaves::land(Fly& f, const std::function<double(double, double)>& ground) {
  const auto h = [&](double x, double z) { return ground(x, z); }; lf::Leaf l = f.l; const double y0 = h(f.x, f.z), lift = f.home ? f.home->y - h(f.home->x, f.home->z) : 0.05; l.x = (float)f.x; l.z = (float)f.z; l.y = (float)(y0 + lift); const double gx = (h(f.x + 0.4, f.z) - y0) / 0.4, gz = (h(f.x, f.z + 0.4) - y0) / 0.4;
  l.nx = (int8_t)(std::clamp(-gx, -1.0, 1.0) * 100); l.nz = (int8_t)(std::clamp(-gz, -1.0, 1.0) * 100); l.spin = (uint8_t)((int64_t)(f.a / 6.2831853 * 255) & 255); f.on = false; if (!f.home || f.slot < 0 || f.slot >= (int)shown.size()) return; *f.home = l; shown[(size_t)f.slot] = {l.x, l.z, f.home};
  float q[16]; write(q, l, l.x, l.y, l.z, lying(l)); Transform3D T; for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) T.basis.rows[i][j] = q[i * 4 + j]; T.origin = Vector3(l.x, l.y, l.z); mm->set_instance_transform(f.slot, T);
}
void Leaves::step(Node3D* root, double dt, double x, double z, bool bike, double bx, double bz, double hx, double hz, double speed, const std::function<double(double, double)>& ground) {
  if (!mm.is_valid()) { if (tiles.empty()) return; build(root); } t += dt; if (dirty || std::hypot(x - ax, z - az) > LEAVES_MOVE) gather(x, z);
  const auto& sun = lk::state().d.sun; for (auto& m : {mat, dark}) m->set_shader_parameter("lfSun", Vector4((float)sun.x, (float)sun.y, (float)sun.z, (float)LEAVES_FAR));
  const double dir = 0.7 + 0.6 * std::sin(t * 0.021), g = std::max(0.0, std::sin(t * 0.37) * std::sin(t * 0.13 + 1) + 0.25 * std::sin(t * 1.7)), w = 0.9 + 2.6 * g, wx = std::cos(dir) * w, wz = std::sin(dir) * w;   // (air_port.h's wind, lower down)
  if (dt > 0) {
    if (bike && speed > 1.2) for (size_t i = 0; i < shown.size(); i++) { const double dx = shown[i].x - bx, dz = shown[i].z - bz; if (dx * dx + dz * dz > 1.7 || !shown[i].l) continue; const double al = dx * hx + dz * hz, si = dx * hz - dz * hx; if (std::fabs(al) > 0.9 || std::fabs(si) > KICK_NEAR || r() > KICK_SHARE * dt * speed * 1.2) continue;
      const double k = std::min(1.0, speed / 8), o = (si < 0 ? -1 : 1) * (0.3 + 0.9 * r()) * k, f = (0.15 + 0.3 * r()) * speed; launch(i, KICK_UP * (0.35 + 0.65 * r()) * (0.4 + 0.6 * k), hx * f + hz * o, hz * f - hx * o); }
    due += GUST_LEAVES * std::max(0.0, g - 0.25) * dt; while (due >= 1) { due -= 1; if (shown.empty()) break; const size_t i = (size_t)(r() * shown.size()) % shown.size(); if (std::hypot(shown[i].x - x, shown[i].z - z) < 16) launch(i, 0.25 + 0.5 * r() * g, wx * (0.5 + 0.5 * r()), wz * (0.5 + 0.5 * r())); }
    dueC += CROWN_LEAVES * (0.4 + g) * dt; if (dueC >= 1) { dueC -= 1; const LeafFall* pick = nullptr; int n = 0; for (auto& kv : trees) for (const LeafFall& q : kv.second) if (q.fall > 0.2 && std::hypot(q.x - x, q.z - z) < 24 && r() * ++n < 1) pick = &q;
      if (pick) for (Fly& f : fly) if (!f.on) { const double a = r() * 6.2831853, d = pick->r * 0.7 * std::sqrt(r()); f = Fly(); f.on = true; f.l = shown.empty() || !shown[0].l ? lf::Leaf{} : *shown[0].l; f.l.hue = (uint8_t)(r() * 110); f.l.curl = (uint8_t)(r() * 255); f.l.size = (uint8_t)(r() * 255); f.x = pick->x + std::cos(a) * d; f.z = pick->z + std::sin(a) * d; f.y = ground(f.x, f.z) + 3.2 + 3 * r(); f.wa = (r() - 0.5) * 5; f.wb = 2 + 5 * r(); break; } }
  }
  int n = 0; PackedFloat32Array B; B.resize(AIR * 16); float* q = B.ptrw(); std::fill(q, q + B.size(), 0.f);
  for (Fly& f : fly) { if (!f.on) continue; f.age += dt; const double k = 1 - std::exp(-2.4 * dt), y = f.y - ground(f.x, f.z), blow = std::min(1.0, 0.25 + y * 0.8); f.vx += (wx * blow + 0.5 * std::sin(f.b + f.age * 2.1) - f.vx) * k; f.vz += (wz * blow + 0.5 * std::cos(f.a + f.age * 1.7) - f.vz) * k; f.vy += (-LEAF_SINK * (0.75 + 0.5 * std::sin(f.age * 4 + f.b)) - f.vy) * k * 1.3;
    f.x += f.vx * dt; f.y += f.vy * dt; f.z += f.vz * dt; f.a += f.wa * dt; f.b += f.wb * dt; const double floor = ground(f.x, f.z) + (f.home ? f.home->y - ground(f.home->x, f.home->z) : 0.06); if ((f.y <= floor && f.vy < 0) || f.age > 14) { land(f, ground); continue; }
    lf::Leaf l = f.l; Basis b = Basis(Vector3(0, 1, 0), (float)f.a) * Basis(Vector3(0.8f, 0, 0.6f), (float)f.b); write(q + n * 16, l, f.x, f.y, f.z, b); q[n * 16 + 15] = 0; n++; }
  if (n || airM->get_visible_instance_count()) { airM->set_buffer(B); airM->set_visible_instance_count(n); }
}
}  // namespace gp
