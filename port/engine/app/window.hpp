#pragma once
// app/window.hpp — the game's side of the window: what engine/src/platform.hpp calls back
#include <string>
struct sapp_event;
namespace app::window {
void attach();                        // first of all: what the platform may ask of the game (eng::Host)
int run();                            // the window's loop; the exit code
void drive();                         // the script and the pad in a loop without a window
void leave();                         // the game asks to end
void onEvent(const sapp_event* e);    // window_events.cpp
void script();                        // window_script.cpp, once a frame
void padStep();                       // gamepad.cpp, once a frame
#if defined(__APPLE__) && !defined(ENGINE_IOS)
void macMenuBar(); void macKeyPress(const std::string& arg);   // mac.mm
#endif
}
