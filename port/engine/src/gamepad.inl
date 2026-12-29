// engine/gamepad.inl — reading a game pad: the browser's way, Apple's, or none. What its buttons do is the game's (app/gamepad.cpp)
#ifdef __EMSCRIPTEN__
#include <emscripten/html5.h>
Pad platformPad() {
  Pad p; if (emscripten_sample_gamepad_data() != EMSCRIPTEN_RESULT_SUCCESS) return p; const int n = emscripten_get_num_gamepads();
  for (int i = 0; i < n; i++) { EmscriptenGamepadEvent g; if (emscripten_get_gamepad_status(i, &g) != EMSCRIPTEN_RESULT_SUCCESS || !g.connected) continue; p.on = true; for (int k = 0; k < 16 && k < g.numButtons; k++) p.b[k] = p.b[k] || g.digitalButton[k]; if (g.numAxes > 0 && std::fabs(g.axis[0]) > std::fabs(p.x)) p.x = (float)g.axis[0]; if (g.numButtons > 7) { p.lt = std::max(p.lt, (float)g.analogButton[6]); p.rt = std::max(p.rt, (float)g.analogButton[7]); } }
  return p;
}
#elif !defined(__APPLE__)
Pad platformPad() { return {}; }   // (a server)
#else
#import <GameController/GameController.h>
Pad platformPad() {
  Pad p; @autoreleasepool { for (GCController* c in [GCController controllers]) { GCExtendedGamepad* g = c.extendedGamepad; if (!g) continue; p.on = true;
    const bool b[16] = {(bool)g.buttonA.pressed, (bool)g.buttonB.pressed, (bool)g.buttonX.pressed, (bool)g.buttonY.pressed, (bool)g.leftShoulder.pressed, (bool)g.rightShoulder.pressed, false, false, (bool)g.buttonOptions.pressed, (bool)g.buttonMenu.pressed, (bool)g.leftThumbstickButton.pressed, (bool)g.rightThumbstickButton.pressed, (bool)g.dpad.up.pressed, (bool)g.dpad.down.pressed, (bool)g.dpad.left.pressed, (bool)g.dpad.right.pressed};
    for (int k = 0; k < 16; k++) p.b[k] = p.b[k] || b[k]; if (std::fabs(g.leftThumbstick.xAxis.value) > std::fabs(p.x)) p.x = g.leftThumbstick.xAxis.value; p.lt = std::max(p.lt, (float)g.leftTrigger.value); p.rt = std::max(p.rt, (float)g.rightTrigger.value); } }
  return p;
}
#endif
