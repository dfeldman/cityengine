// app/main.cpp — the loops: a sokol_app window, the GPU without a window, or no GPU at all
#include <chrono>
#include <cstdio>
#include <thread>
#include "app.hpp"
#include "render.hpp"
#ifndef ENGINE_NULL
#include "platform.hpp"
#endif
#ifdef __APPLE__
#include <pthread/qos.h>
#endif
int main(int argc, char** argv) {
#ifdef __APPLE__
  pthread_set_qos_class_self_np(QOS_CLASS_USER_INTERACTIVE, 0);   // (or the paced loop drifts onto the slow cores)
#endif
#ifdef __EMSCRIPTEN__
  platformFiles();
#endif
  std::setvbuf(stdout, nullptr, _IOLBF, 1 << 14); app::start(argc, argv); app::Args& a = app::args();
#ifdef __EMSCRIPTEN__
  if (a.mode != app::HEADLESS) return platformRun();   // (returns at once: the browser calls the frames)
#endif
#ifndef ENGINE_NULL
  if (a.mode == app::WINDOW) return platformRun();
  if (a.mode == app::OFFSCREEN && !platformOffscreen()) return 1;
#endif
  eng::renderInit(a.bundle, a.mode == app::HEADLESS);
  auto last = std::chrono::steady_clock::now(); constexpr double FPS_MAX = 60;
  while (true) {
    const auto t = std::chrono::steady_clock::now(); const double dt = std::chrono::duration<double>(t - last).count(); last = t;
    bool on = true; auto frame = [&] { on = app::step(dt); if (!on) return; eng::renderFrame(a.w, a.h, app::now()); app::rendered(); eng::stats.frames++; on = !godot::SceneTree::get()->quitting; };
#ifdef ENGINE_NULL
    frame();
#else
    platformPool(frame);
#endif
    if (!on) break;
    const double left = 1 / FPS_MAX - std::chrono::duration<double>(std::chrono::steady_clock::now() - t).count(); if (left > 0) std::this_thread::sleep_for(std::chrono::duration<double>(left));
  }
  const int c = app::exitCode(); app::stop(); eng::renderShutdown(); std::fflush(stdout); return c;
}
