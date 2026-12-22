#pragma once
// app/settings.hpp — what the game remembers between visits: user://settings.json, native and web. Main thread only. A dot in a key goes one object down: "graphics.scale" is {"graphics": {"scale": ...}}.
// Keys in use: city, power, hidden (display, 0/1), dev (panel, 0/1), view ("chase" / "first"), graphics.* (switches 0/1 and the render scale), place.<city>.x / .z / .heading (the TS frame's metres, radians).
//   mode ("couch" / "trainer"), deliveries (0/1), units ("auto" / "kmh" / "mph"), hud.* (the display's parts, size, opacity, places), steering, controls, touch, earned.<city>, delivered.<city>; the menu's table: ui/options.hpp
// A test run, --headless and --offscreen never read or write it: get gives the default, set does nothing. An option on the command line wins (the caller asks for the option first).
#include <string>
namespace godot { class RidePort; }
namespace app::settings {
void init(bool on);   // on: reads the file
std::string get(const std::string& key, const std::string& def); double get(const std::string& key, double def);
void set(const std::string& key, const std::string& v); void set(const std::string& key, double v); void erase(const std::string& key);   // written WRITE_AFTER_S later
void flush();         // written now, when something changed: at exit, in the background, page hidden
void step();          // once a frame
// the rider's place
void resumeFrom(bool wanted);              // false (--fresh): start where the city starts
void ride(godot::RidePort* r);             // once a frame while riding: back to the saved place first, then keeps it up to date
void keepPlace(godot::RidePort* r);        // now
}
