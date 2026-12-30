// v8_fma.hpp — V8_MADD(a, b, c) = a*b + c as V8's arm64 ieee754.cc computes it (one rounding). Native: the plain expression, which the
// callers' local `clang fp contract(on)` fuses. Wasm has no fused multiply-add, so clang splits it there and jsSin/jsAtan2/jsExp... differ
// from node by 1 ulp in ~0.4% of calls. -DGEO_EXACT_FMA asks for std::fma instead: bit-exact, but software fma makes those calls ~15x
// slower (sin 6 -> 75 ns under node), so only the tests define it.
#pragma once
#include <cmath>
#if defined(GEO_EXACT_FMA) && (defined(__EMSCRIPTEN__) || defined(__x86_64__))  // (x86: g++ tests against arm64 goldens, with -mfma)
#define V8_MADD(a, b, c) std::fma((a), (b), (c))
#else
#define V8_MADD(a, b, c) ((a) * (b) + (c))
#endif
