// water_kind.h — which water the city lies on, for shaders/water-body.gdshaderinc: 0 the Seine, 1 the Bay, and how high its surface stands (all that lies higher is a pond or a canal). Set by the boats' fleet (boats_port.cpp), read by whoever draws water.
#pragma once
#include <atomic>
namespace cityport { inline std::atomic<float> WATER_BAY{0.f}, WATER_TOP{1e5f}; }
