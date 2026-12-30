#pragma once
// app/pills.hpp — the buttons over the ride: a pill of words that a click or a tap presses (transit.cpp draws them, transit and viewpoints use them)
#include <functional>
#include <string>
#include <vector>
namespace app::pills {
enum Style { AMBER, DARK };                                   // hud.ts .sr-transit / .sr-action
void begin(bool show);                                        // once a frame, before the pills are given; show: the display is on (K)
void add(const std::string& words, Style s, std::function<void()> press, bool wayOut = false);   // over the ways on. An invitation takes its turn (ui/stage.hpp); wayOut: always there, or a finger could not get off again
void card(const std::string& title, const std::string& sub, const std::vector<std::pair<std::string, std::function<void()>>>& rows);   // in the middle; each row a button
void fade(float a);                                           // black over everything
bool over(float x, float y);                                  // true: a press there would be one
bool press(float x, float y);                                 // true: a pill or the card was there
bool touch();                                                 // the last press was a finger's (the words say "tap")
void touched(bool finger);
}
