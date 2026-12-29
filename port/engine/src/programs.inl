// engine/programs.inl — the programs on the card. Many shaders differ only in a switch that changes nothing in them: equal texts share one program and its pipelines. Part of render.cpp, namespace eng.
// Native: a shader's program is made when a pipeline first needs it (LAZY), not when a material names it: shadows of what casts none and forms that no mesh has are never made.
#ifdef __EMSCRIPTEN__
constexpr bool LAZY = false;   // (the browser compiles aside, as soon as a shader is named)
#else
constexpr bool LAZY = true;
#endif
struct Program {
  sg_shader sh{}; int users = 0; uint64_t hash = 0;
  std::map<std::pair<uint64_t, uint64_t>, sg_pipeline> pips;   // by the layout and the target, by the shader's state
};
static std::unordered_map<uint64_t, Program*>& programsMade() { static auto& m = *new std::unordered_map<uint64_t, Program*>; return m; }
static uint64_t programHash(const std::string& vs, const std::string& fs) { return textHash(vs) * 31 + textHash(fs); }
static Program* programShared(uint64_t hash) { const auto it = programsMade().find(hash); return it == programsMade().end() ? nullptr : it->second; }
static Program* programMake(const sg_shader_desc& d, uint64_t hash) {
  Program* p = programShared(hash);
  if (!p) { p = new Program(); p->hash = hash; p->sh = sg_make_shader(&d); if (sg_query_shader_state(p->sh) == SG_RESOURCESTATE_VALID) programsMade()[hash] = p; }
  p->users++; return p;
}
static void programDrop(Program* p) {
  if (!p || --p->users > 0) return;
  for (auto& q : p->pips) sg_destroy_pipeline(q.second);
  sg_destroy_shader(p->sh); const auto it = programsMade().find(p->hash); if (it != programsMade().end() && it->second == p) programsMade().erase(it); delete p;
}
static int64_t pipesHeld = -9;   // the last picture that left something out for want of a pipeline (pipelines.inl)
/** what of a shader goes into its pipelines beside the program */
static uint64_t stateBits(const GpuShader& g) {
  uint64_t b = (uint64_t)g.shadow | (uint64_t)g.canvas << 1 | (uint64_t)g.cull << 2 | (uint64_t)g.zwrite << 4 | (uint64_t)g.ztest << 5 | (uint64_t)g.trans << 6 | (uint64_t)g.blend << 7;
  if (g.stencil) b |= 1ull << 10 | (uint64_t)g.stRead << 11 | (uint64_t)g.stWrite << 12 | (uint64_t)g.stRef << 13 | (uint64_t)g.stCmp << 24;
  return b;
}
