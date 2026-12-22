#pragma once
// app/tours.hpp — the guided tours (src/game/tour.ts, src/ui/tour.ts, game.ts:2455-2547): the picker, the way from stop to stop, the stops' and sights' cards, the end. The logic and the data: geo/game/tour.hpp, tours_data.hpp.
#include <string>
namespace godot { class RidePort; }
namespace app {
void toursInit(godot::RidePort* r, const std::string& id);   // each new ride (null: it is going); id: --tour=<id>, "" none. A tour under way goes on in the next ride of the same city
void toursStep(double dt);                                   // once a frame before the menu's drawing: the guide, and its pictures
void toursPick();                                            // opens the picker: the menu's row (toursInit gives it to menu::setTours)
bool toursKey(int key, bool down);                           // sokol's key codes; true: used
bool toursOpen(); std::string toursState();
bool toursEnded();                                           // the tour asked for on the command line is over (a film stops there)
}
