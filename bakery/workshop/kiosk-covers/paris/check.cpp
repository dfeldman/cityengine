#include "../../../geo/kiosk_racks.hpp"
#include <cstdio>
int main() { for (double s : {3., 1234., 99871.}) { geo::MeshBuilder m; int n = geo::newskiosk::racks(m, 0, 0, 0, 0, 1, s); printf("%d sheets %zu triangles\n", n, m.indices.size() / 3); } }
