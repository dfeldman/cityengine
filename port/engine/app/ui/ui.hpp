#pragma once
// app/ui/ui.hpp — the interface's drawing and pressing: words at any size from one atlas, rounded panels, icons, buttons, a scrolling area. Everything is given anew each frame, in one draw call (two with a food picture).
// Lengths are framebuffer pixels; u() is one "point", from the short side of the screen, so a phone on its side, upright and a big window read alike.
#include <cstdint>
#include <functional>
#include <string>
#include <vector>
namespace app::ui {
struct Col { uint8_t r, g, b, a; Col with(float k) const { return {r, g, b, (uint8_t)(a * k)}; } };
constexpr Col INK{245, 247, 250, 255}, MUTED{245, 247, 250, 170}, SOLID{24, 29, 38, 246}, LINE{255, 255, 255, 40}, ROW{255, 255, 255, 20}, AMBER{255, 196, 60, 255}, GREEN{52, 210, 122, 255}, RED{255, 93, 115, 255}, LIME{170, 225, 70, 255}, DARK{24, 18, 4, 255};
struct Rect { float x = 0, y = 0, w = 0, h = 0; bool in(float X, float Y) const { return X >= x && Y >= y && X <= x + w && Y <= y + h; } float right() const { return x + w; } float foot() const { return y + h; } float cx() const { return x + w / 2; } float cy() const { return y + h / 2; } };
void frame();                     // once a frame, before anything of it
void flush();                     // what was given so far goes to the renderer: before anybody else draws, and at the end
float u(); bool portrait(); Rect screen();   // screen: less the notch, the home bar and the room for a video; portrait: upright, or so narrow that things stand in one column
Rect whole(); void keepFree(int corner);      // whole: with that room; keepFree: legible.hpp's Corner
float tapSize(float mouse);                      // the least side of what is pressed: `mouse` u() for a mouse, 60 points for a finger
void size(double k);              // the rider's own size of the display, 1 = usual
void opacity(double k); Col panel();   // the panels over the ride
// drawing
void clip(const Rect* r);
void box(const Rect& r, float radius, Col c); void ring(const Rect& r, float radius, float width, Col c);
void line(float x0, float y0, float x1, float y1, float w, Col c); void disc(float cx, float cy, float r, Col c); void rect(float cx, float cy, float w, float h, float turn, Col c);
enum Icon { MENU, MAP, CLOSE, UP, UTURN, STAR, BOLT, CLOCK, CHECK, NEXT, BACK, PLUS, MINUS, ROAD };
void icon(Icon i, float cx, float cy, float size, Col c, float turn = 0);   // turn: radians, clockwise
float width(const std::string& s, float px, bool bold);
float text(float x, float yMid, const std::string& s, float px, bool bold, Col c, int align = -1, float most = 0);   // yMid: the middle of the capitals; align -1 0 1; most: wider is cut with an ellipsis. Returns the width
std::vector<std::string> wrap(const std::string& s, float px, bool bold, float w, size_t lines);
void food(const std::string& emoji, const Rect& r);   // an order's picture; an unknown one is a parcel
// pressing: what was given last lies on top
void modal();                                             // whatever was given before this can no longer be pressed
void hit(const Rect& r, std::function<void()> press, std::function<void()> hover = nullptr);
void scroll(const Rect& view, float* at, float most);     // what is given in `view` slides: a finger, a drag or the wheel
bool pointer(int kind, float x, float y, float a = 0);    // 0 down, 1 up, 2 move, 3 wheel (a), 4 cancelled. True: it was the interface's
bool pressedOn(const Rect& r);                            // a finger or the button is down on it
bool handheld(); bool finger(); void finger(bool on);                      // the last press was a finger's
enum Style { GO, QUIET, PLAIN };
void button(const Rect& r, const std::string& label, const std::string& key, Style s, std::function<void()> press);
void round(float cx, float cy, float r, Icon i, std::function<void()> press);
}
