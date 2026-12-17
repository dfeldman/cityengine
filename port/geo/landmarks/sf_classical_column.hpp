// landmarks/sf/experiments/kit-demo.ts — the four kit_classicalColumn_* rows: the shared classicalColumn() builder (column.hpp,
// column.ts) dressed by an order. Line-by-line; `// kit-demo.ts:N` tags.
#pragma once
#include <string>
#include "kit.hpp"

namespace geo {
namespace sf_classical_column_ts {  // file-local TS names (kit-demo.ts)
constexpr Rgb STONE{0.86, 0.84, 0.78};  // kit-demo.ts:54
constexpr Rgb TRIM{0.94, 0.93, 0.88};   // kit-demo.ts:55
inline double FACE_S() { return M_PI; }  // kit-demo.ts:52

// kit-demo.ts:354-357 — the four rows, one per order; `flutes` is on for the fluted orders, not the Tuscan.
struct Row { std::string key; ColumnOrder order; bool flutes; };
inline const Row* rowFor(const std::string& key) {
  static const Row ROWS[] = {
    {"kit_classicalColumn_tuscan", ColumnOrder::tuscan, false},          // :354
    {"kit_classicalColumn_doric", ColumnOrder::doric, true},             // :355
    {"kit_classicalColumn_ionic", ColumnOrder::ionic, true},             // :356
    {"kit_classicalColumn_corinthian", ColumnOrder::corinthian, true},   // :357
  };
  for (const Row& r : ROWS) if (r.key == key) return &r;
  return nullptr;
}

inline bool has(const std::string& key) { return rowFor(key) != nullptr; }

// Builds one classical column kit row; false when the key is not one of the four.
inline bool build(const std::string& key, MeshBuilder& out, const Fit& /*fit*/) {
  const Row* r = rowFor(key);
  if (!r) return false;
  ColumnOpts o;
  o.order = r->order;                    // :354-357 order
  o.tier = ColumnTier::near;             // tier: 'near'
  o.heading = FACE_S();                  // heading: FACE_S
  o.flutes = r->flutes;                  // flutes: true (the fluted orders)
  o.trim = TRIM;                         // trim: TRIM
  classicalColumn(out, 0, 0, 0, 9, 0.7, STONE, o);  // :354-357 classicalColumn(out, 0, 0, 0, 9, 0.7, STONE, {...})
  return true;
}

}  // namespace sf_classical_column_ts
}  // namespace geo
