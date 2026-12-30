// engine/pipelines.inl — the pipeline of a shader for a vertex layout, an instance layout and a target. Part of render.cpp, namespace eng.
/** the pipeline of a shader for a vertex layout, an instance layout and a target */
/** Metal makes a pipeline in 0.05 to 9 s: aside, several at a time, while the picture goes on without what it draws (as the browser does it). False: not there yet */
static bool pipelineAside(Program* p, const std::pair<uint64_t, uint64_t>& at, const sg_pipeline_desc& d) {
#ifdef ENGINE_PIPES_ASIDE
  static auto& late = *new std::map<std::pair<uint64_t, std::pair<uint64_t, uint64_t>>, uint64_t>;   // -> its number at the platform
  const auto key = std::make_pair(p->hash, at); auto i = late.find(key);
  if (i == late.end()) {
    if (!eng::pipesAside || shaderNow) return true;
    i = late.emplace(key, platformPipelineStart()).first; sg_destroy_pipeline(sg_make_pipeline(&d));   // (it only begins: platform_apple.mm rps)
  }
  if (!platformPipelineDone(i->second)) { pipesHeld = frameNo; return false; }
  platformPipelineTake(i->second); late.erase(i);
#endif
  return true;
}
struct Target { sg_pixel_format color, depth; int samples; };
static sg_pipeline pipelineOf(GpuShader* g, const Surface* s, int inst, bool mirror, const Target& t, bool wait = true) {   // inst: bit 0 colours, bit 1 custom data; wait false: {} while it is made aside
  uint64_t k = (uint64_t)inst | (uint64_t)mirror << 2 | (uint64_t)t.color << 3 | (uint64_t)t.depth << 11 | (uint64_t)t.samples << 19; if (s) { uint64_t mask = 0; for (int i = 0; i < Surface::N_ATTR; i++) mask |= (uint64_t)(s->off[i] >= 0) << i; k |= mask << 24 | (uint64_t)s->wide << 40 | (uint64_t)(s->ni == 0) << 41; }
  auto it = g->pips.find(k); if (it != g->pips.end()) return it->second;
  if (!shaderReal(g)) return {};
  const auto at = std::make_pair(k, stateBits(*g)); if (const auto have = g->prog->pips.find(at); have != g->prog->pips.end()) return g->pips[k] = have->second;
  sg_pipeline_desc d{}; d.shader = g->sh; d.color_count = 1; d.colors[0].pixel_format = t.color; d.depth.pixel_format = t.depth; d.sample_count = t.samples; if (g->shadow) { d.cull_mode = SG_CULLMODE_NONE; d.depth.bias = -2; d.depth.bias_slope_scale = -1.6f; } d.face_winding = mirror ? SG_FACEWINDING_CCW : SG_FACEWINDING_CW; d.cull_mode = g->canvas || g->shadow || g->cull == 0 ? SG_CULLMODE_NONE : g->cull == 1 ? SG_CULLMODE_BACK : SG_CULLMODE_FRONT;   // (a mirrored mesh winds the other way: said here, so FRONT_FACING stays true for its outside)
  if (g->canvas) { d.layout.attrs[0].format = SG_VERTEXFORMAT_FLOAT2; }
  else {
    static const sg_vertex_format F[] = {SG_VERTEXFORMAT_FLOAT3, SG_VERTEXFORMAT_SHORT4N, SG_VERTEXFORMAT_UBYTE4N, SG_VERTEXFORMAT_FLOAT2, SG_VERTEXFORMAT_FLOAT2, SG_VERTEXFORMAT_FLOAT4, SG_VERTEXFORMAT_FLOAT4, SG_VERTEXFORMAT_FLOAT4, SG_VERTEXFORMAT_SHORT4N, SG_VERTEXFORMAT_FLOAT4};
    bool def = false; const int istride = 48 + (inst & 1 ? 16 : 0) + (inst & 2 ? 16 : 0);
    for (size_t i = 0; i < g->attrs.size(); i++) {
      auto& a = d.layout.attrs[i]; const int q = g->attrs[i];
      if (q < Surface::N_ATTR) { if (s->off[q] >= 0) { a.buffer_index = 0; a.offset = s->off[q]; a.format = F[q]; } else { def = true; a.buffer_index = 2; a.offset = q == Surface::COL ? 0 : 16; a.format = SG_VERTEXFORMAT_FLOAT4; if (F[q] == SG_VERTEXFORMAT_FLOAT2) a.format = SG_VERTEXFORMAT_FLOAT2; if (F[q] == SG_VERTEXFORMAT_FLOAT3) a.format = SG_VERTEXFORMAT_FLOAT3; } }
      else if (q < 13) { a.buffer_index = 1; a.offset = (q - 10) * 16; a.format = SG_VERTEXFORMAT_FLOAT4; }
      else { const bool have = q == 13 ? inst & 1 : inst & 2; a.format = SG_VERTEXFORMAT_FLOAT4; if (have) { a.buffer_index = 1; a.offset = q == 13 ? 48 : 48 + (inst & 1 ? 16 : 0); } else { def = true; a.buffer_index = 2; a.offset = q == 13 ? 0 : 16; } }
    }
    d.layout.buffers[0].stride = s->stride; d.layout.buffers[1].stride = istride; d.layout.buffers[1].step_func = SG_VERTEXSTEP_PER_INSTANCE; if (def) { d.layout.buffers[2].stride = 32; d.layout.buffers[2].step_func = SG_VERTEXSTEP_PER_INSTANCE; d.layout.buffers[2].step_rate = 1 << 24; }
    d.index_type = s->ni == 0 ? SG_INDEXTYPE_NONE : s->wide ? SG_INDEXTYPE_UINT32 : SG_INDEXTYPE_UINT16;
    d.depth.write_enabled = g->zwrite && g->ztest; d.depth.compare = g->ztest ? SG_COMPAREFUNC_GREATER_EQUAL : SG_COMPAREFUNC_ALWAYS;   // reverse z
    if (g->stencil) { auto& z = d.stencil; z.enabled = true; z.ref = (uint8_t)g->stRef; z.read_mask = 255; z.write_mask = g->stWrite ? 255 : 0; z.front.compare = z.back.compare = g->stCmp; z.front.pass_op = z.back.pass_op = g->stWrite ? SG_STENCILOP_REPLACE : SG_STENCILOP_KEEP; z.front.fail_op = z.back.fail_op = z.front.depth_fail_op = z.back.depth_fail_op = SG_STENCILOP_KEEP; }
  }
  if (g->trans || (g->canvas && g->blend == 0 && t.color == LDR)) { auto& b = d.colors[0].blend; b.enabled = !g->canvas || true; b.src_factor_rgb = g->blend == 2 ? SG_BLENDFACTOR_DST_COLOR : SG_BLENDFACTOR_SRC_ALPHA; b.dst_factor_rgb = g->blend == 0 ? SG_BLENDFACTOR_ONE_MINUS_SRC_ALPHA : g->blend == 1 ? SG_BLENDFACTOR_ONE : SG_BLENDFACTOR_ZERO; b.src_factor_alpha = SG_BLENDFACTOR_ZERO; b.dst_factor_alpha = SG_BLENDFACTOR_ONE; }
  if (g->canvas) { auto& b = d.colors[0].blend; b.enabled = t.color != HDR; b.src_factor_rgb = SG_BLENDFACTOR_SRC_ALPHA; b.dst_factor_rgb = SG_BLENDFACTOR_ONE_MINUS_SRC_ALPHA; b.src_factor_alpha = SG_BLENDFACTOR_ONE; b.dst_factor_alpha = SG_BLENDFACTOR_ONE_MINUS_SRC_ALPHA; }
  if (!wait && !pipelineAside(g->prog, at, d)) return {};
  const double pipeAt = ms(); const sg_pipeline p = sg_make_pipeline(&d); slow.pipe += ms() - pipeAt; shaderLog("pipeline", hex(g->key).c_str(), ms() - pipeAt, (size_t)g->chars); slow.pipes++; if (sg_query_pipeline_state(p) != SG_RESOURCESTATE_VALID) std::fprintf(stderr, "engine: a pipeline of shader %d failed\n", g->id); return g->pips[k] = g->prog->pips[at] = p;
}
