#pragma once
// app/ui/glance.hpp — what is read in one look from 1 m: the speed, what is left (or done), the next turn. Large figures on a dark plate, each with a small word under it.
#include <string>
#include "ride_port.h"
#include "ui.hpp"
namespace app::glance {
struct Figure { std::string v, unit; };                       // the figure, and what it is
struct Look { Figure speed, way; bool turn = false; float angle = 0; bool round = false; Figure ahead; std::string street; float w = 0, h = 0, turnW = 0, turnFull = 0; };   // turnW: the place kept for a turn, turnFull: what this one takes with its street's name, if there is room
/** `left`: metres to the end of a tour, < 0: none. The turn comes with the first look and stays until it is ridden */
Look measure(godot::RidePort* ride, const godot::RidePort::Hud& h, double left);
void numbers(const Look& l, float x, float y);               // speed and way, l.w x l.h
void turn(const Look& l, float x, float y, float w);         // arrow, distance, then the street; as high as the numbers
bool says(const Look& l);                                    // what is left stands here: the order's card need not say it too
std::string state();                                         // for the scripted test: the turn on show, " turn=<metres>,<degrees>,<street>" or " turn=no"
/** the small ones: watts, cadence, heart, distance, time. Drawn with `x` its left and `foot` its bottom; the width, 0: none is on */
float small(godot::RidePort* ride, const Look& l, float x, float foot, float most);
}
