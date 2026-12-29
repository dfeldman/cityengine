#include <gdextension_interface.h>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/godot.hpp>
#include "city_bench.h"
#include "traffic.h"
using namespace godot;
static void init(ModuleInitializationLevel l) { if (l != MODULE_INITIALIZATION_LEVEL_SCENE) return; GDREGISTER_CLASS(CityBench); }
static void term(ModuleInitializationLevel) {}
extern "C" GDExtensionBool GDE_EXPORT citybench_init(GDExtensionInterfaceGetProcAddress p, const GDExtensionClassLibraryPtr lib, GDExtensionInitialization *i) {
  GDExtensionBinding::InitObject o(p, lib, i);
  o.register_initializer(init); o.register_terminator(term);
  o.set_minimum_library_initialization_level(MODULE_INITIALIZATION_LEVEL_SCENE);
  return o.init();
}
