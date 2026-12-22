#pragma once
// engine/platform.hpp — what differs between Metal on Apple's systems (platform_apple.mm) and WebGL2 in a browser (platform_web.cpp)
#include <cstdint>
#include <functional>
#include <string>
#include "sokol_gfx.h"
int platformRun();                    // the window's loop (app::step / rendered); returns the exit code
bool platformOffscreen();             // a GPU without a window
void platformPool(const std::function<void()>& f);   // one frame of a loop without a window
sg_environment platformEnvironment();
void platformReady();                 // after sg_setup
bool platformSwapchain(sg_swapchain& s);   // false: no window
bool platformClipZeroOne();           // clip z is 0..w
bool platformRead(sg_image img, int w, int h, uint8_t* rgba);   // of the last committed frame
const char* platformSlang(); bool platformCanBake();
#ifdef __EMSCRIPTEN__
void platformFiles();                 // before app::start: loose files over HTTP
void platformSaved(const std::string& f);   // a picture was written
#endif
