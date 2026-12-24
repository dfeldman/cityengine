// rooms_only: shop_interiors_test's checks of the photographed rooms alone (they need no golden file)
#define main shop_interiors_main
#include "shop_interiors_test.cpp"
#undef main
int main() { long bad = 0; const long n = roomChecks(bad); std::printf("rooms: %ld checks, %ld bad\n", n, bad); return bad ? 1 : 0; }
