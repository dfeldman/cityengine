// find.cpp — where is it? For pictures (tools/live.py): "who bird_ 300" lists the drawn things near the camera whose node's name holds a word; "look who=bird_heron nth=0 dist=2" keeps the camera on one of them.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include "app.hpp"
#include "ride_port.h"
#include <godot_cpp/classes/camera3d.hpp>
using namespace godot;
namespace app {
namespace {
struct Seen { std::string name; Vector3 at; float away, size; };
constexpr float PART_FAR = 4000;
/** a word's _ also stands for a space ("Pier_39_sea") */
bool matches(const std::string& n, const std::string& w) { for (size_t i = 0; i + w.size() <= n.size(); i++) { size_t k = 0; while (k < w.size() && (n[i + k] == w[k] || (w[k] == '_' && n[i + k] == ' '))) k++; if (k == w.size()) return true; } return false; }
bool holds(const std::string& n, const std::string& w) { size_t a = 0; while (a <= w.size()) { const size_t e = std::min(w.find('|', a), w.size()); if (e > a && matches(n, w.substr(a, e - a))) return true; a = e + 1; } return w.empty(); }
void walk(const Node* n, const std::string& word, const Vector3& eye, float r, bool in, std::vector<Seen>& out) {
  const Node3D* q = dynamic_cast<const Node3D*>(n); if (q && !q->vis) return; in = in || (!word.empty() && holds(n->name, word)) || word.empty();
  auto add = [&](const Vector3& at, float size) { const float d = (at - eye).length(); if (d < r) out.push_back({n->name, at, d, size}); };
  if (in) {
    if (const auto* mm = dynamic_cast<const MultiMeshInstance3D*>(n)) { if (mm->mm.is_valid()) { const AABB b = mm->mm->mesh.is_valid() ? mm->mm->mesh->get_aabb() : AABB(); const Vector3 c = b.position + b.size * 0.5f; for (int i = 0; i < mm->mm->shown(); i++) { const Transform3D t = mm->get_global_transform() * mm->mm->get_instance_transform(i); if (t.basis.get_column(1).length() > 1e-4f) add(t.xform(c), (t.basis.xform(b.size)).length()); } } }
    else if (const auto* mi = dynamic_cast<const MeshInstance3D*>(n)) { if (mi->mesh.is_valid()) { const AABB b = mi->mesh->get_aabb(); const float s = b.size.length(); if (s > 0) add(mi->get_global_transform().xform(b.position + b.size * 0.5f), s); } }
  }
  for (const Node* k : n->kids) walk(k, word, eye, r, in, out);
}
std::vector<Seen> find(const std::string& word, const Vector3& eye, float r) { std::vector<Seen> v; walk(SceneTree::get()->root, word, eye, r, false, v); std::sort(v.begin(), v.end(), [](const Seen& a, const Seen& b) { return a.away < b.away; }); return v; }
Vector3 eyeOf(RidePort* r) { const auto& L = r->lookCam; if (L.on) return Vector3((float)L.x, std::isnan(L.y) ? 0.f : (float)L.y, (float)-L.z); Viewport* v = SceneTree::get()->root; Camera3D* c = v ? v->get_camera_3d() : nullptr; return c ? c->get_global_position() : Vector3(); }
std::string follow; int nth = 0; Vector3 last; bool have = false;
}  // namespace
/** "word radius": every kind of drawn thing near, with how many and where the nearest one is */
void who(RidePort* r, const std::string& spec) {
  char w[200] = ""; float rad = 300; std::sscanf(spec.c_str(), "%199s %f", w, &rad); const Vector3 e = eyeOf(r); Vector3 flat = e; std::map<std::string, std::pair<int, Seen>> by;
  for (auto& s : find(std::string(w) == "*" ? "" : w, flat, rad)) { auto it = by.find(s.name); if (it == by.end()) by[s.name] = {1, s}; else it->second.first++; }
  std::printf("WHO %s %.0f m round %.0f,%.0f: %zu kinds\n", w, rad, e.x, -e.z, by.size()); for (auto& [n, v] : by) std::printf("  %-34s %4d  x=%.1f y=%.1f z=%.1f  %.0f m, size %.1f\n", n.c_str(), v.first, v.second.at.x, v.second.at.y, -v.second.at.z, v.second.away, v.second.size); std::fflush(stdout);
}
void followNamed(const std::string& word, int n) { follow = word; nth = n; have = false; }
/** each frame, before the ride moves its camera */
void followStep(RidePort* r) {
  if (follow.empty() || !r || !r->lookCam.on) return; auto& L = r->lookCam; auto v = find(follow, have ? last : eyeOf(r), PART_FAR); if (v.empty()) return; const Seen& s = v[have ? 0 : std::min((size_t)nth, v.size() - 1)];
  last = s.at; have = true; L.x = s.at.x; L.z = -s.at.z; L.y = s.at.y;
}
}  // namespace app
