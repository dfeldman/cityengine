#pragma once
// app/ui/turns.hpp — whose turn it is on the stage (stage.hpp), and how long anything may stand there or wait for the rider. No drawing, no clock of its own: tests/hud_test.cpp runs it.
// He rides with his hands full: nothing here waits for an answer. What he opened himself goes away too, for he may have opened it with a wet sleeve.
#include <string>
#include "stage.hpp"
namespace app::stage {
constexpr double GAP_S = 0.6, INVITE_S = 20, FORGET_S = 8;   // GAP_S: between two; FORGET_S: an invitation away for that long is a new one
constexpr double LONGEST_S[KINDS] = {12, 10, 45, 75, INVITE_S + 1, 20};   // by Kind: each runs out by its own clock before this; if one does not, it is taken down here
struct Alone { const char* what; double s; };
constexpr double MENU_S = 180, SUMMARY_S = 60, MAP_S = 180, PAUSE_S = 180, PICKER_S = 120, STATIONS_S = 30, LOOKOUT_S = 300;
constexpr Alone OPENED[] = {{"menu", MENU_S}, {"summary", SUMMARY_S}, {"map", MAP_S}, {"pause", PAUSE_S}, {"tours", PICKER_S}, {"stations", STATIONS_S}, {"lookout", LOOKOUT_S}};   // nobody touches anything for so long: it closes and the ride goes on

struct Turns {
  bool asked[KINDS] = {}, first = true; int owner = -1; double freeAt = 0, since = 0, barred[KINDS] = {}, inviteFrom = 0, inviteSeen = -1e9; std::string inviting;
  void frame(double t) {
    if (owner >= 0 && asked[owner] && t - since > LONGEST_S[owner]) { barred[owner] = t + FORGET_S; owner = -1; freeAt = t; }
    int w = 0; while (w < KINDS && (!asked[w] || t < barred[w])) w++;
    if (owner >= 0 && (!asked[owner] || (owner >= INVITE && w < owner))) { owner = -1; freeAt = t; }
    if (owner < 0 && w < KINDS && t - freeAt >= GAP_S) { owner = w; since = t; }
    for (bool& a : asked) a = false;
    first = true;
  }
  bool ask(Kind k) { asked[k] = true; return owner == k; }
  bool invite(const std::string& s, double t) {
    if (!first) return false;
    first = false; if (inviting != s || t - inviteSeen > FORGET_S) { inviting = s; inviteFrom = -1; } inviteSeen = t;
    if (inviteFrom >= 0 && t - inviteFrom > INVITE_S) return false;
    const bool up = ask(INVITE); if (up && inviteFrom < 0) inviteFrom = t; return up;
  }
};
}  // namespace app::stage
