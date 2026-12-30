#pragma once
// app/ui/jobs.hpp — the delivery game as the player meets it (src/ui/delivery-card.ts, game.ts onDelivery): the offer's card, the leg being ridden, the receipt, the money; and the session's tally for the end of the ride.
#include <string>
#include <vector>
#include "ride_port.h"
#include "ui.hpp"
namespace app::jobs {
struct Done { std::string emoji, what, from, to; int stars = 0; double dollars = 0, seconds = 0; enum { DELIVERED, EATEN, SPOILED, FORFEIT } how = DELIVERED; };
struct Session { double metres = 0, seconds = 0; int collisions = 0; std::vector<Done> done; };   // it lives on over a restart of the ride
Session& session();
void init(godot::RidePort* r);                    // each new ride
void step(const godot::RidePort::Hud& h, double dt);
double earned(); int delivered();                 // in this city, kept
float height(const godot::RidePort::Hud& h, bool shown, bool way); void draw(const godot::RidePort::Hud& h, float x, float y, float w);   // the card that is up: an offer, the receipt, the leg being ridden (way: it says itself how far and in what direction; not when the large figures do)
void confetti();
std::string far(double metres, bool imperial); std::string clock(double seconds); std::string money(double v);
}
