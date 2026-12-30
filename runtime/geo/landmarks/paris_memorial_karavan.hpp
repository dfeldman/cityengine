// landmarks/paris/defense-famous/works/memorials.ts — perspectiveKaravan (six lighting columns and twelve glass blocks). `// memorials.ts:N` tags.
#pragma once
#include "paris_memorials_common.hpp"

namespace geo {

namespace memorial_karavan_ts {
// memorials.ts:60
constexpr double KARAVAN_C[2] = {-8047.8, 3761.7};
// memorials.ts:61
constexpr double KARAVAN_COLS[6][2] = {{-8091, 3644}, {-8096, 3646}, {-8099, 3648}, {-8103, 3650}, {-8107, 3652}, {-8112, 3654}};
// memorials.ts:62-63
constexpr double KARAVAN_BLOCKS[12][2] = {{-8036.5, 3802}, {-8023, 3795}, {-8057.5, 3759}, {-8043, 3753}, {-8077, 3682}, {-8088, 3660},
                                          {-8080, 3712}, {-8065.5, 3705.5}, {-8101.5, 3666.5}, {-8091, 3689}, {-8047.5, 3780.5}, {-8033.5, 3774}};
// memorials.ts:64
constexpr double KARAVAN_COL_H = 10, KARAVAN_COL_R = 0.8, KARAVAN_BLOCK = 3.1, KARAVAN_BLOCK_H = 2;
constexpr int KARAVAN_BANDS = 9;
}  // namespace memorial_karavan_ts

// memorials.ts:65-84 OSM lit columns and glass blocks, positioned relative to KARAVAN_C; each lifted to its own ground sample.
inline void perspectiveKaravan(MeshBuilder& out, const Fit& fit) {
  using namespace memorial_karavan_ts;
  using namespace memorials_ts;
  for (const auto& w : KARAVAN_COLS) {
    // memorials.ts:67
    const double x = w[0] - KARAVAN_C[0], z = w[1] - KARAVAN_C[1];
    lifted(out, groundAtSpot(fit, x, z), [&]() {
      // memorials.ts:68
      const double bh = KARAVAN_COL_H / KARAVAN_BANDS;
      for (int b = 0; b < KARAVAN_BANDS; b++) {
        // memorials.ts:70
        const bool glass = b % 2 == 1;
        prism(out, x, z, b * bh, (b + 1) * bh, KARAVAN_COL_R, 12, glass ? GLASSGREEN : WHITE, glass ? EMIT : FIXED, KARAVAN_COL_R,
              b == 0 || b == KARAVAN_BANDS - 1);
      }
    });
  }
  for (const auto& w : KARAVAN_BLOCKS) {
    // memorials.ts:77
    const double x = w[0] - KARAVAN_C[0], z = w[1] - KARAVAN_C[1], h = KARAVAN_BLOCK / 2;
    lifted(out, groundAtSpot(fit, x, z), [&]() { block(out, x - h, x + h, z - h, z + h, 0, KARAVAN_BLOCK_H, GLASSGREEN); });
  }
}

}  // namespace geo
