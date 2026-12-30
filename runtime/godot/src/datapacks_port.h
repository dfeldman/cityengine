#pragma once
// DataPacks (runtime/ASSETS.md): mount data-pack zips and set the data root from GDScript (main.gd).
#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/variant/packed_int32_array.hpp>
#include <godot_cpp/variant/packed_string_array.hpp>

namespace godot {
class DataPacks : public RefCounted {
  GDCLASS(DataPacks, RefCounted)
 protected:
  static void _bind_methods();
 public:
  /** The repo root the game's paths start with (pack entries are relative to it). */
  static void set_root(const String& root);
  /** Mount a pack above the others: returns its id, or "" (with the reason printed). */
  static String mount(const String& zip_path);
  /** Off: read only mounted packs (a shipped app, or the pack-only proof runs). */
  static void set_disk_fallback(bool on);
  static PackedStringArray mounted();
  /** The manifest.json text of a zip, without mounting it ("" when unreadable). */
  static String manifest_of(const String& zip_path);
  /** Pack sweep (main.gd --pack-sweep): the ride streams round tile (tx, tz) instead of the rider's until sweep_off. */
  static void sweep_focus(int tx, int tz);
  static void sweep_off();
  /** Every tile of a city, as tx0, tz0, tx1, tz1, ... (public/cities/<city>/v3/index.json `tiles`, read through the packs). */
  static PackedInt32Array city_tiles(const String& city);
};
}  // namespace godot
