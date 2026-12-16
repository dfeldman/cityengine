#include "datapacks_port.h"

#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

#include "datafs.hpp"

namespace godot {

void DataPacks::_bind_methods() {
  ClassDB::bind_static_method("DataPacks", D_METHOD("set_root", "root"), &DataPacks::set_root);
  ClassDB::bind_static_method("DataPacks", D_METHOD("mount", "zip_path"), &DataPacks::mount);
  ClassDB::bind_static_method("DataPacks", D_METHOD("set_disk_fallback", "on"), &DataPacks::set_disk_fallback);
  ClassDB::bind_static_method("DataPacks", D_METHOD("mounted"), &DataPacks::mounted);
  ClassDB::bind_static_method("DataPacks", D_METHOD("manifest_of", "zip_path"), &DataPacks::manifest_of);
}

void DataPacks::set_root(const String& root) { geo::datafs::setRoot(root.utf8().get_data()); }

String DataPacks::mount(const String& zip_path) {
  std::string err;
  const std::string id = geo::datafs::mount(zip_path.utf8().get_data(), err);
  if (id.empty()) UtilityFunctions::printerr(String("DataPacks: ") + err.c_str());
  return String(id.c_str());
}

void DataPacks::set_disk_fallback(bool on) { geo::datafs::setDiskFallback(on); }

PackedStringArray DataPacks::mounted() {
  PackedStringArray a;
  for (const std::string& s : geo::datafs::mounted()) a.push_back(String(s.c_str()));
  return a;
}

String DataPacks::manifest_of(const String& zip_path) {
  geo::datafs::Pack p; std::string err;
  if (!p.open(zip_path.utf8().get_data(), err)) return String();
  return String::utf8(p.manifest.c_str());
}

}  // namespace godot
