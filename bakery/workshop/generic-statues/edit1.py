import re
def sub(f,prs):
    s=open(f).read()
    for a,b in prs:
        assert s.count(a)==1,(f,s.count(a),a[:70]); s=s.replace(a,b)
    open(f,'w').write(s)
sub('geo/statues.hpp',[
('#include "landmarks/models.hpp"\n','#include "landmarks/models.hpp"\n#include "letters3d.hpp"\n'),
('  V3 at{0, 0, 0};  // parts only: its foot [across, up, forward]\n','  V3 at{0, 0, 0};  // parts only: its foot [across, up, forward]\n  double rim = 0, deep = 0;  // (port, generic fountains) a basin: the wall\'s thickness and the depth inside; 0 = solid\n'),
('  std::vector<std::pair<double, double>> clear;\n};','  std::vector<std::pair<double, double>> clear;\n  std::vector<std::string> text; std::array<double, 4> textAt{0, 0, 0, 0};  // (port, generic library) the name cut on the front: lines; [height of the block\'s middle, front face z, widest line, letter height]\n};'),
('  if (j.has("at")) g.at = arr3(j["at"]);\n','  if (j.has("at")) g.at = arr3(j["at"]);\n  if (j.has("rim")) { g.rim = j["rim"].n; g.deep = j["deep"].n; }\n'),
('  if (j.has("clear")) for (const Json& v : j["clear"].a) e.clear','  if (j.has("text")) { for (const Json& v : j["text"].a) e.text.push_back(v.s); for (size_t i = 0; i < 4; i++) e.textAt[i] = j["textAt"][i].n; }\n  if (j.has("clear")) for (const Json& v : j["clear"].a) e.clear'),
('  if (tilt[0] == 0 && tilt[1] == 0) {\n','''  if (g.rim > 0) {  // an open basin: the rim's top, the wall inside, the floor
    const std::vector<P2> in = ring({tp[0] - 2 * g.rim, tp[1] - 2 * g.rim}, 0); const double t = y0 + h, f = t - g.deep;
    for (size_t i = 0; i < m; i++) {
      const size_t j = (i + 1) % m; const double mx = in[i].x + in[j].x, mz = in[i].z + in[j].z, l = std::max(1e-6, std::hypot(mx, mz));
      pb.quad({{P(r1[i].x, t, r1[i].z), P(r1[j].x, t, r1[j].z), P(in[j].x, t, in[j].z), P(in[i].x, t, in[i].z)}}, {0, 1, 0}, UVQ, shadec(col, 0.98), 0);
      pb.quad({{P(in[i].x, f, in[i].z), P(in[j].x, f, in[j].z), P(in[j].x, t, in[j].z), P(in[i].x, t, in[i].z)}}, {-mx / l, 0, -mz / l}, UVQ, shadec(col, 0.8), 0);
    }
    Ring cap; for (size_t i = in.size(); i-- > 0;) cap.push_back({in[i].x + ox, in[i].z + oz});
    capPolygonWithHoles(pb, {cap}, f, shadec(col, 0.55), 0); return;
  }
  if (tilt[0] == 0 && tilt[1] == 0) {
'''),
('    block(pb, -w / 2 - 0.18, w / 2 + 0.18, -d / 2 - 0.18, d / 2 + 0.18, py + h - 0.35, py + h, shadec(stone, 0.95));\n  }\n','''    block(pb, -w / 2 - 0.18, w / 2 + 0.18, -d / 2 - 0.18, d / 2 + 0.18, py + h - 0.35, py + h, shadec(stone, 0.95));
  }
  if (!e.text.empty()) {  // the name, cut into the front and darkened
    namespace l3 = geo::letters3d; const l3::Font& f = l3::font("engraved"); l3::Look k; k.face = k.side = shadec(stone, 0.3); k.d0 = 0; k.d1 = 0.003;
    const double lh = e.textAt[3], step = lh * 1.7; double v = e.textAt[0] + step * ((double)e.text.size() - 1) / 2 - lh / 2;
    for (const std::string& t : e.text) { const auto c = l3::cps(t); const double nat = l3::length(f, c, 0.06) * lh, hh = nat > e.textAt[2] ? lh * e.textAt[2] / nat : lh;
      l3::line(pb, f, c, hh, 0.06, 0, k, [&](double u, double y, double d) -> V3 { return {-u, v + y, e.textAt[1] + 0.002 + d}; }); v -= step; }
  }
'''),
('{"silver", {0.7, 0.72, 0.74, 1, 0.3}},','{"silver", {0.7, 0.72, 0.74, 1, 0.3}},\n    // the generic library\'s four looks (runtime/assets/statue-models-generic.json; "gs-": the model\'s grey picture stays, as its crevices; statue_lit.h adds the weather)\n    {"gs-green", {0.30, 0.50, 0.42, 0.10, 0.75}}, {"gs-bronze", {0.26, 0.19, 0.13, 0.45, 0.5}}, {"gs-marble", {0.80, 0.78, 0.73, 0, 0.5}}, {"gs-stone", {0.62, 0.57, 0.47, 0, 0.9}}, {"gs-steel", {0.55, 0.56, 0.57, 0.8, 0.35}},'),
])
sub('geo/fountain_pieces.hpp',[
('enum Kind { Jet, Arc, Sheet, Lip, Foam } kind','enum Kind { Jet, Arc, Sheet, Lip, Foam, Pool } kind'),
('double height = 0, r = 0,','double w = 0, d = 0;  // Pool: a flat water of w x d (sides >= 3: round), for the generic basins\n  double height = 0, r = 0,'),
('      else continue;\n','      else if (k == "pool") { p.kind = Piece::Pool; p.at = p3(q["at"]); p.w = q["w"].n; p.d = q["d"].n; p.sides = q.has("sides") ? (int)q["sides"].n : 4; }\n      else continue;\n'),
('    if (q.kind == Piece::Jet) {','''    if (q.kind == Piece::Pool) {
      const int N = q.sides; const double c = 1 / std::cos(TAU / 2 / N);
      const auto P = [&](int i) -> P3 { const double a = (i + 0.5) / N * TAU; return {q.at[0] + jsSin(a) * c * q.w / 2, q.at[1], q.at[2] + jsCos(a) * c * q.d / 2}; };
      for (int i = 0; i < N; i++) { const P3 a = P(i), b = P(i + 1); quad({q.at, a, b, b}, {UV{0, 0}, UV{a[0] - q.at[0], a[2] - q.at[2]}, UV{b[0] - q.at[0], b[2] - q.at[2]}, UV{b[0] - q.at[0], b[2] - q.at[2]}}, 1, 0.3); }
    } else if (q.kind == Piece::Jet) {'''),
])
sub('godot/src/statues_port.cpp',[
('  for (const char* r : {"sf", "paris"}) {','  for (const char* r : {"sf", "paris", "generic"}) {'),
('readList(name + "-statues-img2glb.json", S.entries); break; }','readList(name + "-statues-img2glb.json", S.entries); if (!envOn("GP_NOGENSTAT")) readList(name + "-statues-generic.json", S.entries); break; }'),
('          if (metal.is_valid()) mi->set_material_override(metal);\n','''          if (metal.is_valid() && job->metal.rfind("gs-", 0) == 0 && !fl::off() && mi->get_mesh().is_valid()) {   // the generic library: one of four looks over the model's own grey picture
            const gs::Shader* s = gs::shaderFor(job->metal); const Ref<BaseMaterial3D> bm = mi->get_mesh()->get_surface_count() ? mi->get_mesh()->surface_get_material(0) : Ref<Material>();
            Ref<ShaderMaterial> gm = sl::material(bm.is_valid() ? bm->get_texture(BaseMaterial3D::TEXTURE_ALBEDO) : Ref<Texture2D>(), false, Color((float)s->r, (float)s->g, (float)s->b), (float)s->metallic, (float)s->roughness);
            gm->set_shader_parameter("patina", job->metal == "gs-green" ? 1.f : job->metal == "gs-bronze" ? 2.f : job->metal == "gs-steel" ? 0.f : 3.f); mi->set_material_override(gm);
          } else if (metal.is_valid()) mi->set_material_override(metal);
'''),
])
sub('godot/src/statue_lit.h',[
('uniform float mirror = 0.0;\\n"','uniform float mirror = 0.0;\\nuniform float patina = 0.0;\\n"'),
('  t += "  vec3 n = normalize(tN)','''  // patina (the generic library): 1 green copper with dark runs, 2 brown bronze with green in the hollows, 3 stone with rain runs and dark ledges
  t += "  float mt = metal;\\n  if (patina > 0.5) { float up = normalize(tN).y, run = tr_noise(vec2((tW.x + tW.z) * 14.0, tW.y * 1.3)) * 0.65 + tr_noise(vec2((tW.x - tW.z) * 37.0, tW.y * 5.0)) * 0.35, cav = clamp(1.0 - t.r * 2.2, 0.0, 1.0);\\n"
    "    if (patina < 1.5) t.rgb *= mix(vec3(0.42, 0.36, 0.33), vec3(1.0), smoothstep(0.25, 0.6, run + max(up, 0.0) * 0.4));\\n"
    "    else if (patina < 2.5) { float g = smoothstep(0.55, 0.8, run + cav * 0.35 + max(up, 0.0) * 0.12); t.rgb *= mix(vec3(1.0), vec3(0.95, 2.0, 2.4), g * 0.7); mt *= 1.0 - g; }\\n"
    "    else t.rgb *= mix(vec3(0.5, 0.49, 0.46), vec3(1.0), smoothstep(0.18, 0.55, run + 0.18 - max(up - 0.5, 0.0) * 0.35)); }\\n";
  t += "  vec3 n = normalize(tN)'''),
('rough); m.metal = metal; m.mirror = mirror * metal;','rough); m.metal = mt; m.mirror = mirror * mt;'),
])
sub('godot/src/extras_port.cpp',[
('      for (geo::fountains::Spec& s : geo::fountains::parseManifest(text)) {','''      std::vector<geo::fountains::Spec> specs = geo::fountains::parseManifest(text);
      if (!envOn("GP_NOGENSTAT")) try { for (auto& s : geo::fountains::parseManifest(geo::cityReadFile(root + "/public/landmarks/" + n + "-fountains-generic.json"))) specs.push_back(std::move(s)); } catch (...) {}   // the generic library's water; its basins are statue entries without a model
      for (geo::fountains::Spec& s : specs) {'''),
])
