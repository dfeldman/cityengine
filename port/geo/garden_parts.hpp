// garden_parts.hpp — the ONE table of garden parts (owner, 2026-12-23: "a library of garden parts ... and reuse it in various places"). A laying rule (garden_kit.hpp) asks
// for a KIND that suits its STYLE and stands at its PLACE; it never names a species. How to add a part: build/live/notes/garden.md.
#pragma once
#include <vector>
namespace geo { namespace garden {
enum Kind : int { ROCK = 0, SHINGLE, PAD, REED, GROUND, FERN, FLOWER, SHRUB, DOME, ACCENT, TREE, /* still empty: */ POT, PLANTER, BENCH, STATUE, FOUNTAIN, KINDS };
enum Style : unsigned { JAPANESE = 1, ENGLISH = 2, WOODLAND = 4, ALPINE = 8, FORMAL = 16, ANY = 31 };
enum Where : unsigned { WATER = 1, EDGE = 2, BANK = 4, OPEN = 8, PAVED = 16 };   // in the water, at its edge (to 1 m), on the bank behind, away from water, on paving
enum Light : unsigned { SUN = 1, SHADE = 2, BOTH = 3 };
/** model: a species of the plant kit; "rock:" + a species of the rock library; "tree:" + one of the tree library; "kit:pad" a mesh of our own.
 *  h0..h1 its height, m (a pad: its breadth); spread: half its breadth as a share of the height; tone: how far its brightness may stray (not drawn yet: instances carry no colour);
 *  variants: how many of the kit's models are used (each is a draw call a cell and level); level: the level of detail it starts at; far: drawn to, m; tris: at level 0 */
struct Part { const char* name; const char* model; Kind kind; unsigned styles; double h0, h1; unsigned where, light; double spread, tone0, tone1; int variants, level; double far; int tris; };
inline const std::vector<Part>& parts() {
  static const std::vector<Part> T = {
    // rocks: the tea garden's five (two of five mossy)
    {"mossy boulder", "rock:mossy", ROCK, ANY, 0.32, 1.3, EDGE | BANK | WATER, SHADE, 0.75, 0.85, 1.1, 5, 0, 200, 1480},
    {"mossy boulder, broad", "rock:mossy", ROCK, JAPANESE | ENGLISH | WOODLAND, 0.4, 1.0, EDGE | BANK | WATER, SHADE, 0.75, 0.85, 1.1, 5, 0, 200, 1480},
    {"grey boulder", "rock:grey", ROCK, JAPANESE | ALPINE | ENGLISH, 0.3, 1.2, EDGE | BANK | WATER, BOTH, 0.75, 0.9, 1.1, 4, 0, 200, 1280},
    {"lichen boulder", "rock:lichen", ROCK, JAPANESE | ALPINE | WOODLAND, 0.3, 1.1, EDGE | BANK, BOTH, 0.75, 0.9, 1.1, 4, 0, 200, 1300},
    {"dark boulder", "rock:dark", ROCK, JAPANESE | WOODLAND, 0.3, 1.0, EDGE | WATER, SHADE, 0.75, 0.9, 1.1, 4, 0, 200, 1300},
    {"river pebble", "rock:river", SHINGLE, ANY, 0.05, 0.15, EDGE, BOTH, 0.9, 0.85, 1.2, 4, 2, 45, 80},
    // in and at the water
    {"lily pad", "kit:pad", PAD, ANY, 0.26, 0.5, WATER, BOTH, 0.5, 0.85, 1.15, 1, 0, 110, 11},
    {"reeds", "reeds", REED, ANY, 0.95, 1.6, WATER | EDGE, BOTH, 0.25, 0.9, 1.1, 4, 0, 160, 98},
    {"cattail", "cattail", REED, ENGLISH | WOODLAND | JAPANESE, 0.95, 1.5, WATER | EDGE, SUN, 0.2, 0.9, 1.1, 3, 0, 160, 390},
    {"water iris", "japanese_iris", REED, JAPANESE | ENGLISH | WOODLAND, 0.7, 1.0, EDGE, SUN, 0.35, 0.9, 1.1, 3, 0, 110, 700},
    // the floor
    {"mondo grass", "mondo_grass", GROUND, JAPANESE | ENGLISH | WOODLAND, 0.22, 0.42, EDGE | BANK, SHADE, 0.7, 0.85, 1.1, 4, 0, 80, 70},
    {"deer grass", "deer_grass", GROUND, ENGLISH | ALPINE | WOODLAND, 0.4, 0.75, EDGE | BANK | OPEN, SUN, 0.6, 0.9, 1.1, 3, 0, 110, 46},
    {"tussock", "meadow_tussock", GROUND, ENGLISH | ALPINE, 0.35, 0.8, EDGE | BANK | OPEN, SUN, 0.5, 0.9, 1.1, 4, 0, 110, 46},
    {"heather", "heather", GROUND, JAPANESE | ALPINE, 0.31, 0.6, BANK | OPEN, SUN, 0.7, 0.9, 1.1, 4, 0, 110, 72},
    {"fern", "fern", FERN, JAPANESE | ENGLISH | WOODLAND, 0.55, 1.05, EDGE | BANK, SHADE, 0.7, 0.9, 1.1, 5, 0, 130, 24},
    {"bracken", "bracken", FERN, JAPANESE | WOODLAND, 0.6, 1.2, BANK, SHADE, 0.55, 0.9, 1.1, 4, 0, 130, 42},
    // flowers at the bank
    {"arum lily", "calla_lily", FLOWER, WOODLAND | ENGLISH, 0.6, 1.0, EDGE | BANK, SHADE, 0.4, 0.95, 1.05, 3, 0, 110, 340},
    {"agapanthus", "agapanthus", FLOWER, WOODLAND, 0.6, 1.0, BANK | OPEN, SUN, 0.4, 0.95, 1.05, 3, 0, 110, 250},
    {"day iris", "japanese_iris", FLOWER, ENGLISH | JAPANESE, 0.65, 0.95, EDGE | BANK, SUN, 0.35, 0.95, 1.05, 3, 0, 110, 700},
    // shrubs
    {"azalea", "azalea", SHRUB, JAPANESE | ENGLISH | WOODLAND, 0.5, 0.95, BANK | OPEN, BOTH, 0.65, 0.9, 1.1, 4, 0, 160, 414},
    {"rhododendron", "rhododendron", SHRUB, JAPANESE | ENGLISH | WOODLAND, 1.2, 2.2, BANK | OPEN, SHADE, 0.55, 0.9, 1.1, 4, 0, 180, 655},
    {"mountain pine", "mugo_pine", SHRUB, JAPANESE | ALPINE, 0.72, 1.8, BANK | OPEN, SUN, 0.6, 0.9, 1.1, 4, 0, 180, 456},
    {"creeping juniper", "juniper_scrub", SHRUB, JAPANESE | ALPINE, 0.6, 1.2, BANK | OPEN, SUN, 0.8, 0.9, 1.1, 4, 0, 180, 579},
    {"hydrangea", "hydrangea", SHRUB, ENGLISH, 0.9, 1.5, BANK | OPEN, SHADE, 0.6, 0.9, 1.1, 4, 0, 160, 386},
    {"red dogwood", "dogwood", SHRUB, ENGLISH, 1.0, 1.7, EDGE | BANK, BOTH, 0.5, 0.9, 1.1, 3, 0, 160, 736},
    {"flax", "nz_flax", SHRUB, WOODLAND, 1.0, 1.9, EDGE | BANK, SUN, 0.5, 0.9, 1.1, 4, 0, 180, 48},
    {"willow scrub", "willow_scrub", SHRUB, ENGLISH, 1.2, 2.0, EDGE | BANK, SUN, 0.5, 0.9, 1.1, 3, 0, 180, 826},
    {"clipped dome", "karikomi", DOME, JAPANESE | FORMAL, 0.6, 1.1, BANK | OPEN, BOTH, 0.8, 0.9, 1.1, 3, 0, 180, 2444},
    // what one looks at
    {"cloud pine", "niwaki", ACCENT, JAPANESE, 2.6, 4.6, BANK, SUN, 0.45, 0.95, 1.05, 4, 0, 200, 0},
    {"red maple", "red_japanese_maple", ACCENT, JAPANESE | ENGLISH | WOODLAND, 3.4, 4.8, BANK, BOTH, 0.5, 0.95, 1.05, 3, 0, 200, 0},
    // trees leaning over the water
    {"weeping willow", "tree:willow", TREE, ENGLISH, 8, 11, BANK, SUN, 0.3, 0.95, 1.05, 3, 0, 300, 3600},
    {"alder (birch)", "tree:birch", TREE, WOODLAND | ENGLISH, 7, 11, BANK, BOTH, 0.22, 0.95, 1.05, 3, 0, 300, 0},
    {"black pine", "tree:black_pine", TREE, JAPANESE | ALPINE, 6, 10, BANK, SUN, 0.25, 0.95, 1.05, 3, 0, 300, 0},
  };
  return T;
}
/** the parts of a kind for a style at a place, as indices into parts() */
inline std::vector<int> choose(Kind k, unsigned style, unsigned where, double maxH = 1e9) {
  std::vector<int> r; const auto& T = parts(); for (size_t i = 0; i < T.size(); i++) if (T[i].kind == k && (T[i].styles & style) && (T[i].where & where) && T[i].h0 <= maxH) r.push_back((int)i); return r;
}
} }
