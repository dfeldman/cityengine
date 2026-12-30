// app/main.cpp — the loops: a sokol_app window, the GPU without a window, or no GPU at all
#include <chrono>
#include <cstdio>
#include <string>
#include <thread>
#include <unistd.h>
#include "app.hpp"
#include "film.hpp"
#include "render.hpp"
#ifndef ENGINE_NULL
#include "platform.hpp"
#include "window.hpp"
#endif
#ifdef __APPLE__
#include <pthread/qos.h>
#endif
#if !defined(__EMSCRIPTEN__) && (defined(__APPLE__) || defined(__GLIBC__))
#include <csignal>
#include <execinfo.h>
static void onCrash(int sig) {   // where it happened, into the log: read the offsets with `nm -C` or atos
  void* at[40]; const int n = backtrace(at, 40); dprintf(2, "\nCRASH signal %d\n", sig); backtrace_symbols_fd(at, n, 2); signal(sig, SIG_DFL); raise(sig);
}
#define ON_CRASH() for (int s : {SIGSEGV, SIGBUS, SIGFPE, SIGILL, SIGABRT}) signal(s, onCrash)
#else
#define ON_CRASH()
#endif
namespace app { extern bool rush, resting; }   // loading.cpp
#if defined(__linux__) && !defined(ENGINE_NULL) && !defined(__ANDROID__)
void gpuTime(bool begin);   // platform_linux.cpp, ENGINE_GPUTIME=1
#else
static void gpuTime(bool) {}
#endif
int main(int argc, char** argv) {
  ON_CRASH();
#ifdef __APPLE__
  pthread_set_qos_class_self_np(QOS_CLASS_USER_INTERACTIVE, 0);   // (or the paced loop drifts onto the slow cores)
#endif
#ifndef ENGINE_NULL
  app::window::attach();
#endif
#ifdef __EMSCRIPTEN__
  platformFiles();
#endif
  std::setvbuf(stdout, nullptr, _IOLBF, 1 << 14); app::start(argc, argv); app::Args& a = app::args();
#ifdef __EMSCRIPTEN__
  if (a.mode != app::HEADLESS) return app::window::run();   // (returns at once: the browser calls the frames)
#endif
#ifndef ENGINE_NULL
  if (a.mode == app::WINDOW) return app::window::run();
  if (a.mode == app::OFFSCREEN && !platformOffscreen()) return 1;
#endif
  eng::renderInit(a.bundle, a.mode == app::HEADLESS);
  auto last = std::chrono::steady_clock::now(); constexpr double FPS_MAX = 60;
  while (true) {
    const auto t = std::chrono::steady_clock::now(); const double dt = std::chrono::duration<double>(t - last).count(); last = t;
    bool on = true; auto frame = [&] { on = app::step(dt); if (!on) return; constexpr int RUSH_DRAW = 20; const bool draw = !app::film::between() && !(app::rush && eng::stats.frames % RUSH_DRAW); if (draw) { gpuTime(true); eng::renderFrame(a.w, a.h, app::now()); gpuTime(false); } app::rendered(); eng::stats.frames++; on = !godot::SceneTree::get()->quitting; };
#ifdef ENGINE_NULL
    frame();
#else
    static const bool acts = std::getenv("ENGINE_DO") || std::getenv("ENGINE_PAD"); if (a.mode == app::OFFSCREEN || acts) app::window::drive();   // (free rider: a headless ride can be steered by a script too)
      // (works with the screen locked, when a window gets no frames)
    platformPool(frame);
#endif
    if (!on) break;
    if (a.uncap) continue;
#ifdef __linux__   // tools/ml1-live.py, several games on one card: one that waits for its next step leaves the card to the others; one that waits for tiles takes them in as fast as it can and draws little
    constexpr double REST_FPS = 5; constexpr auto RUSH_NAP = std::chrono::milliseconds(4), LOOK = std::chrono::milliseconds(20);
    if (app::rush) { std::this_thread::sleep_for(RUSH_NAP); continue; }
    if (app::resting) { static const std::string cmd = std::string(std::getenv("ENGINE_LIVE")) + "/cmd"; while (std::chrono::steady_clock::now() - t < std::chrono::duration<double>(1 / REST_FPS) && access(cmd.c_str(), F_OK)) std::this_thread::sleep_for(LOOK); continue; }
#endif
    // to a deadline in short sleeps, awake for the last of it: one long sleep overran by 4-8 ms
    const auto due = t + std::chrono::microseconds((int64_t)(1e6 / (a.cap > 0 ? std::min(a.cap, FPS_MAX) : FPS_MAX))); while (due - std::chrono::steady_clock::now() > std::chrono::microseconds(1500)) std::this_thread::sleep_for(std::chrono::microseconds(500)); while (std::chrono::steady_clock::now() < due) {}
  }
  const int c = app::exitCode(); app::stop(); eng::renderShutdown(); std::fflush(stdout); return c;
}
