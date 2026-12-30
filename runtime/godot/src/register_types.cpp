#include <gdextension_interface.h>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/godot.hpp>
#include "city_port.h"
#include "datapacks_port.h"
#include "ride_port.h"
#include "sky_port.h"
#include "statues_port.h"
#include "rotors_port.h"
using namespace godot;
static void init(ModuleInitializationLevel l) { if (l != MODULE_INITIALIZATION_LEVEL_SCENE) return; GDREGISTER_CLASS(DataPacks); GDREGISTER_CLASS(CityPort); GDREGISTER_CLASS(RidePort); GDREGISTER_CLASS(SkyPort); GDREGISTER_CLASS(StatueGltfExt); GDREGISTER_CLASS(StatuePool); GDREGISTER_CLASS(RotorSpin); }
static void term(ModuleInitializationLevel l) { if (l == MODULE_INITIALIZATION_LEVEL_SCENE) statueGltfExtRelease(); }
extern "C" GDExtensionBool GDE_EXPORT cityport_init(GDExtensionInterfaceGetProcAddress p, const GDExtensionClassLibraryPtr lib, GDExtensionInitialization *i) {
  GDExtensionBinding::InitObject o(p, lib, i);
  o.register_initializer(init); o.register_terminator(term);
  o.set_minimum_library_initialization_level(MODULE_INITIALIZATION_LEVEL_SCENE);
  return o.init();
}
