#pragma once
// app/ui/stage.hpp — ONE place for whatever comes and goes over the ride, so that never more than one new thing is there (who comes when: turns.hpp).
// Every card, toast and pill, where it goes, and which beats which:
//   standing (always there, each side's line in hudDraw stacks them): the large figures and the next turn top middle (upright: top left), menu and map top right, the leg being ridden top left, the tour's line under it,
//     the small numbers, energy and money bottom left, the ways on bottom middle, U-turn + - bottom right, a way out of a ride or a tower ("get off", "come down") over the ways
//   passing (one at a time, the first of this list that waits; each runs out by itself):
//     BANNER   what just happened       middle        dropped when it had to wait for STALE_S
//     RECEIPT  a delivery paid          top left      its time runs only while it is seen
//     OFFER    the next order           top left      30 s, or taken after 12 s
//     STOP     a tour's stop or sight   bottom left   as the receipt
//     INVITE   board, travel, view      over the ways INVITE_S, then not again at the same place
//     FACT     the landmark near by     bottom left   FACT_S once for each landmark
//   Nothing is cut short but INVITE and FACT: they give way at once. GAP_S lies between two.
//   Apart: a toast answers the rider's own key, so it comes at once (after a banner); it goes beside the cards.
namespace app::stage {
enum Kind { BANNER, RECEIPT, OFFER, STOP, INVITE, FACT, KINDS };
void frame();            // once a frame, before anybody asks
bool ask(Kind k);        // each frame it wants to be seen: true = it is its turn
bool on(Kind k);         // it has the place now
bool invite(const char* words);   // INVITE for one pill: the first of a frame, and only for INVITE_S
}
