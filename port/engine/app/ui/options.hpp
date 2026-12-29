#pragma once
// app/ui/options.hpp — every setting of the menu, one table (src/ui/settings.ts SETTING_DEFS), and what the graphics ones do to the ride: gq::cfg() before it starts, or at once.
// Saved by settings.hpp. "graphics.<name>" is a number: -1 auto (what the quality preset has), 0 off, 1 on, or a level; graphics.quality, .time and .weather are words. "hud.<name>": the parts of the display 0/1, size, opacity, position and order_at.
// An option on the command line (--quality, --q.*, --view, --traffic, --crowd, GP_TIME, GP_WEATHER, GP_FOG) wins. A test reads no settings, so it gets the preset untouched.
#include <functional>
namespace geo { struct Profile; }
#include <string>
#include <vector>
namespace godot { class RidePort; class SkyPort; }
namespace app::options {
void script(const std::string& fieldValue);   // the script's "q field=value": a graphics field, at once
struct Choice { double v; const char* s; std::string label; };   // s: the setting is a word
struct Option { std::string key; const char *group, *label; std::vector<Choice> choices; bool ride = false; std::function<void()> now; std::function<std::string()> autoIs; int def = 0; };   // ride: from the next start of the ride; now: puts it into effect
std::vector<Option>& all(); const std::vector<const char*>& groups();
int at(const Option& o); void set(const Option& o, int i); std::string shown(const Option& o);
void bind(godot::RidePort* r, godot::SkyPort* s);   // the running ride
void configure();                         // before a ride starts, no worker running
void started();                           // after its start
bool pending();                           // something changed that waits for the restart
int crowd(int usual); int traffic(int usual);
void tick(double dt, double cpuMs, bool playing);   // the resolution on Auto: down when the GPU cannot keep 60 a second, up again when it can
double scaleNow();
bool hud(const char* name);                // "hud.<name>": this part of the display is on
const std::vector<std::string>& hudPresets(); int hudPreset(); void setHudPreset(int i);   // -1: the rider's own mix
void videoRoom();   // "hud.video" to the display
int units();   // the setting: -1 as the city has it, 0 km/h, 1 mph
bool imperial(const geo::Profile& city); bool clock(const std::string& mode);
}
