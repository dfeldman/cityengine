// snap/tile_lines.hpp — the lines of one built tile: every mesh, every layer and every list the worker hands over (ride_port.cpp TileOut).
#pragma once
#include "mesh_hash.hpp"

namespace snap {

/** one part of the ground sections and layers (roads, walks, furniture, signs, statues, quays, landmarks ...) */
inline void partLine(Lines& L, const std::string& kind, const gp::Part& p) {
  Hash h;
  h << p.name << p.mat << p.tag << p.key << p.pri << p.special << p.r0 << p.r1 << p.rotor;
  long long n = putArrays(h, p.d);
  if (p.d.hasCol) h.packed(p.d.Col);
  if (p.mesh.is_valid()) n += put(h, *p.mesh.ptr());
  if (p.mm.is_valid()) n += put(h, *p.mm.ptr());
  L.add(kind + p.name + "|" + p.mat + (p.tag.empty() ? "" : "|" + p.tag), n, h);
}

/** the parts in the order they are drawn (the painted layers rely on it) */
inline void orderLine(Lines& L, const std::string& name, const std::vector<gp::Part>& parts) {
  Hash h;
  for (const gp::Part& p : parts) h << p.name << p.mat;
  L.add(name, (long long)parts.size(), h);
}

inline void fineLine(Lines& L, const geo::facade_fine::Set& s) {
  Hash h;
  for (const auto& w : s.walls) h.bytes(&w, sizeof w);  // (floats only)
  for (const auto& c : s.cells) {
    h << c.style;
    for (const auto& p : c.p) h << p.wall << p.kind << p.flags << p.x0 << p.x1 << p.y0 << p.y1 << p.d << p.c[0] << p.c[1] << p.c[2];
  }
  L.add("facade-fine", (long long)s.pieces, h);
}

inline void vegLines(Lines& L, const vp::VegTile& v) {
  std::map<const void*, uint64_t> meshes;  // a tree's mesh is shared by many groups
  for (const vp::Group& g : v.groups) {
    Hash h;
    h << g.name << g.ox << g.oz << g.rb << g.re << g.n << g.tier << g.kind;
    h.packed(g.buf);
    if (g.mesh.is_valid()) {
      auto [it, fresh] = meshes.emplace(g.mesh.ptr(), 0);
      if (fresh) {
        Hash m;
        put(m, *g.mesh.ptr());
        it->second = m.h;
      }
      h << it->second;
    }
    L.add("veg:" + g.name + ":" + std::to_string(g.tier), g.n, h);
  }
  Hash h;
  for (const auto& f : v.fall) h << f.x << f.z << f.r << f.fall;
  L.add("list:leaf-fall", (long long)v.fall.size(), h);
}

/** the plain lists beside the meshes: what the simulations and the furniture of the ride read */
inline void listLines(Lines& L, const TileOut& o) {
  const gp::TileGround& g = o.extra;
  Hash stalls, twos, seats, heads, benches, posts, acts, rocks, rails, waters, lit;
  for (const auto& s : o.stalls) stalls << s.x << s.z << s.heading << s.occupied << s.id << s.kerb;
  for (const auto& s : o.twos) twos << s.x << s.z << s.yaw << s.roll << s.kind << s.look;
  for (const auto& s : g.seats) seats << s.x << s.y << s.z << s.yaw << s.tx << s.ty << s.tz;
  for (const auto& s : g.heads) {
    heads << s.nodeId << s.edgeId << s.facing << s.scale << s.ped;
    for (const auto& p : s.at) heads << p[0] << p[1] << p[2];
  }
  for (const auto& s : g.benches) benches << s.model << s.x << s.z << s.heading;
  for (const auto& s : g.posts) posts << s[0] << s[1] << s[2];
  for (const auto& s : g.entSpots) acts << s.x << s.y << s.z << s.yaw << s.act << s.hot;
  for (const auto& [n, s] : g.boulders) rocks << n << s.rock << s.x << s.y << s.z << s.sx << s.sy << s.yaw;
  for (const auto& r : o.rails) rails << r.id << r.kind << r.cable << r.light << r.funicular << r.disused << r.points;
  for (const auto& p : o.tramStops) rails << p.x << p.z;
  for (const auto& w : o.waters) waters << w.ring << w.level;
  lit << g.lit;
  L.add("list:parked-cars", (long long)o.stalls.size(), stalls);
  L.add("list:two-wheelers", (long long)o.twos.size(), twos);
  L.add("list:cafe-seats", (long long)g.seats.size(), seats);
  L.add("list:signal-heads", (long long)g.heads.size(), heads);
  L.add("list:benches", (long long)g.benches.size(), benches);
  L.add("list:posts", (long long)g.posts.size(), posts);
  L.add("list:entertainers", (long long)g.entSpots.size(), acts);
  L.add("list:boulders", (long long)g.boulders.size(), rocks);
  L.add("list:rails", (long long)o.rails.size(), rails);
  L.add("list:waters", (long long)o.waters.size(), waters);
  L.add("list:lit-junctions", (long long)g.lit.size(), lit);
}

inline Lines tileLines(const TileOut& o) {
  Lines L;
  for (const MeshData& d : o.meshes) {
    Hash h;
    h << d.style << d.level;
    const long long n = putArrays(h, d);
    L.add("house:" + d.style + ":" + std::to_string(d.level), n, h);
  }
  if (o.fine) fineLine(L, *o.fine);
  for (const gp::Part& p : o.extra.parts) partLine(L, "", p);
  orderLine(L, "list:draw-order", o.extra.parts);
  vegLines(L, o.veg);
  listLines(L, o);
  if (!o.extra.error.empty()) L.add("error:" + o.extra.error, 1, Hash());
  return L;
}

}  // namespace snap
