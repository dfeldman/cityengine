// engine/grid_upload.inl — the height grid's arrays (engine/height_windows.hpp) into their textures: what changed, through one staging buffer. Part of trace.inl.
void traceGrid(const void* owner, const GridView& g) {
  if (headless) return;
  const bool fresh = owner != tgrid; if (fresh) { tgrid = owner; ups.clear(); gridUp = false; }
  for (int l = 0; l < 2; l++) {
    const GridWindowView& w = l ? g.coarse : g.fine; GridWindowView& s = gridSeen[l];
    s.H = w.H; s.C = w.C; s.V = w.V; std::copy(w.mip, w.mip + GRID_LEVELS, s.mip); s.valid = w.valid; if (!owner) continue;
    if (fresh) { ups.push_back({l, {0, 0, GRID_N, GRID_N}}); mipUp[l] = true; continue; }
    for (auto& r : w.dirty) ups.push_back({l, r}); mipUp[l] |= w.mipDirty;
  }
}
/** the grid's changes: through one staging buffer, whole blocks */
static void gridUpload() {
  if (!tgrid || (ups.empty() && !mipUp[0] && !mipUp[1])) return; static std::vector<uint8_t> b; b.clear(); struct Copy { sg_image img; int mip, x, y, layer, w, h, row; size_t at; }; std::vector<Copy> cs;
  auto put = [&](sg_image img, int mip, int layer, const uint8_t* src, int W, int px, GridRect r) { const int w = r.x1 - r.x0, h = r.z1 - r.z0, row = (w * px + 255) & ~255; if (w <= 0 || h <= 0) return; const size_t at = b.size(); b.resize(at + (size_t)row * h); for (int j = 0; j < h; j++) std::memcpy(&b[at + (size_t)j * row], src + ((size_t)(r.z0 + j) * W + r.x0) * px, (size_t)w * px); cs.push_back({img, mip, r.x0, r.z0, layer, w, h, row, at}); };
  for (auto& u : ups) {
    const GridWindowView& g = gridSeen[u.layer]; put(tH.img, 0, u.layer, (const uint8_t*)g.H, GRID_N, 8, u.r); put(tV.img, 0, u.layer, g.V, GRID_N, 4, u.r); put(tC.img, 0, u.layer, (const uint8_t*)g.C, GRID_N, 4, u.r);
    for (int l = 0; l < 5; l++) put(tM.img, l, u.layer, (const uint8_t*)g.mip[l], 512 >> l, 2, {u.r.x0 >> (l + 1), u.r.z0 >> (l + 1), std::max(u.r.x1 >> (l + 1), (u.r.x0 >> (l + 1)) + 1), std::max(u.r.z1 >> (l + 1), (u.r.z0 >> (l + 1)) + 1)});
  }
  for (int w = 0; w < 2; w++) if (mipUp[w]) { const GridWindowView& g = gridSeen[w]; for (int l = 5; l < 10; l++) put(tM.img, l, w, (const uint8_t*)g.mip[l], 512 >> l, 2, {0, 0, 512 >> l, 512 >> l}); mipUp[w] = false; }
  ups.clear(); if (b.empty()) return;
  if (b.size() > stageCap || (stageCap > 4 * STAGE_MIN && b.size() * 4 < stageCap)) { if (stage.id) sg_destroy_buffer(stage); stageCap = std::max(STAGE_MIN, b.size() * 5 / 4) & ~(size_t)255; sg_buffer_desc d{}; d.size = stageCap; d.usage.staging_buffer = true; d.usage.write_transient = true; d.usage.copy_src = true; stage = sg_make_buffer(&d); }
  sg_write_buffer_desc wd{}; wd.src.data = {b.data(), b.size()}; wd.dst.buffer = stage; wd.size = b.size(); sg_write_buffer_transient(&wd);
  for (auto& c : cs) { sg_copy_buffer_to_image_desc d{}; d.src.buffer = stage; d.src.offset = c.at; d.src.bytes_per_row = c.row; d.src.bytes_per_slice = c.row * c.h; d.dst.image = c.img; d.dst.mip_level = c.mip; d.dst.x = c.x; d.dst.y = c.y; d.dst.slice = c.layer; d.size.width = c.w; d.size.height = c.h; d.size.num_slices = 1; sg_copy_buffer_to_image(&d); }
  if (b.capacity() > 2 * STAGE_MIN) std::vector<uint8_t>().swap(b);   // (the first upload is both whole windows, some 60 MB; the later ones are strips)
  gridUp = true;
}
