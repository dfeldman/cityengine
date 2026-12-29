// engine/shader_log.inl — ENGINE_SHADERLOG=FILE: what each shader and each pipeline took to make, and when. Part of render.cpp, namespace eng.
// Lines: "shader KEY milliseconds seconds-since-start letters-of-the-fragment-program", "pipeline KEY milliseconds seconds". tools/shader_report.py adds them up.
// ENGINE_COLD=TAG (Metal): other names for the entry points, so that the system's own cache does not know the programs: a first start again.
static FILE* shaderLogFile() { static FILE* f = [] { const char* p = std::getenv("ENGINE_SHADERLOG"); return p && *p ? std::fopen(p, "w") : nullptr; }(); return f; }
static void shaderLog(const char* what, const char* key, double took, size_t letters) {
  FILE* f = shaderLogFile(); if (!f) return; static const double begun = eng::wallS();
  std::fprintf(f, "%s %s %.2f %.2f %zu\n", what, key, took, eng::wallS() - begun, letters); std::fflush(f);
}
static const char* coldTag() { static const char* t = std::getenv("ENGINE_COLD"); return t; }
/** the program with its entry point main0 renamed */
static std::string coldText(std::string s) {
  const std::string from = " main0(", to = std::string(" main0") + coldTag() + "(";
  for (size_t i = 0; (i = s.find(from, i)) != s.npos; i += to.size()) s.replace(i, from.size(), to);
  return s;
}
