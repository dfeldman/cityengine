#include "../geo/earcut.hpp"
#include <cstdio>
#include <cmath>

static void pr(const std::vector<uint32_t>& t) {
    for (size_t i = 0; i < t.size(); i++) printf(i ? ",%u" : "%u", t[i]);
    printf("\n");
}
static void ring(std::vector<double>& d, int n, double cx, double cy, double ro, double ri) {
    for (int k = 0; k < n; k++) {
        double a = 2 * M_PI * k / n, r = (k % 2) ? ri : ro;
        d.push_back(std::round((cx + r * std::cos(a)) * 100) / 100);
        d.push_back(std::round((cy + r * std::sin(a)) * 100) / 100);
    }
}
int main() {
    pr(geo::earcut({0,0,10,0,10,10,0,10,3,3,3,6,6,6,6,3}, {4}));
    std::vector<double> d; ring(d, 40, 0, 0, 100, 40); ring(d, 8, -40, 0, 12, 6); ring(d, 6, 40, 10, 15, 8);
    pr(geo::earcut(d, {40, 48}));
    std::vector<double> e; ring(e, 120, 0, 0, 100.37, 61.13); ring(e, 10, -40, 0, 12, 6); ring(e, 10, 40, 10, 15, 8); ring(e, 12, 0, 30, 9.1, 5.3);
    pr(geo::earcut(e, {120, 130, 140}));
}
