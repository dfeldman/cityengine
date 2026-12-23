// letters3d_hook.hpp — the show kit's stroke letters (landmarks/paris_palaces_showfront.hpp lay()) give way to real typefaces where the game has set this hook
// (godot/src/letters_port.cpp); null in the tests, which compare with the TypeScript.
#pragma once
#include <functional>
#include <string>
#include "models.hpp"
namespace geo { namespace letters3d {
struct Line { double h, width, wide, th, d, tag; bool both; Rgb c; };   // cap height, length on the wall, a letter's width against its height, stroke, how proud, alpha, seen from behind too
inline bool (*layHook)(MeshBuilder& out, const std::u32string& text, const Line& o, const std::function<V3(double, double, double)>& map, const std::function<V3(double)>& normal) = nullptr;
}}
