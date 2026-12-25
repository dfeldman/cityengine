#include "tune.hpp"
#include "cars_port.h"
#include "../../geo/carkit/car_ground.hpp"
#include "quality.h"
#include "look_port.h"
#include "blobs_port.h"

#include <unordered_set>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <map>
#include <atomic>
#include <condition_variable>
#include <deque>
#include <mutex>
#include <set>
#include <tuple>
#include <thread>
#include <optional>
#include <string>
#include <vector>

#include <godot_cpp/classes/array_mesh.hpp>
#include <godot_cpp/classes/font.hpp>
#include <godot_cpp/classes/font_variation.hpp>
#include <godot_cpp/classes/label.hpp>
#include <godot_cpp/classes/sub_viewport.hpp>
#include <godot_cpp/classes/viewport_texture.hpp>
#include <godot_cpp/classes/mesh.hpp>
#include <godot_cpp/classes/multi_mesh.hpp>
#include <godot_cpp/classes/multi_mesh_instance3d.hpp>
#include <godot_cpp/classes/shader.hpp>
#include <godot_cpp/classes/shader_material.hpp>
#include <godot_cpp/classes/geometry_instance3d.hpp>
#include <godot_cpp/variant/packed_color_array.hpp>
#include <godot_cpp/variant/packed_float32_array.hpp>
#include <godot_cpp/variant/packed_int32_array.hpp>
#include <godot_cpp/variant/packed_vector2_array.hpp>
#include <godot_cpp/variant/packed_vector3_array.hpp>
#include <godot_cpp/variant/transform3d.hpp>

using namespace godot;
namespace ck = geo::carkit;

namespace cityport {
namespace {

// ---- tunables ---------------------------------------------------------------------------------------------------------------
TUNE(int, SEEDS, 4);                       // street-fleet.ts:106 seeds per archetype: each a different shape, i.e. a draw call
// street-fleet.ts:127 FAR_M (70): beyond this from the camera a car is the caller's box stand-in; quality.h carFar
// street-fleet.ts:235 `headlights = NIGHT > 0.3`: the lamps lit (the look is fixed for the run), and after dark (:99 FAR_M_NIGHT) carkit reaches farther: the stand-ins have no lamps
inline bool lightsOn() { return gq::cfg().carLights && lk::state().NIGHT > 0.3; }
#define FAR_M (lightsOn() ? gq::cfg().carFarNight : gq::cfg().carFar)
// how worn the cars are (car-wear.gdshaderinc draws it; its master switch is WEAR_ON there): shares of all private cars; the rest are ordinary
TUNE(double, WEAR_CLEAN, 0.15); TUNE(double, WEAR_DIRTY, 0.20); TUNE(double, WEAR_SHABBY, 0.05);
TUNE(double, WEAR_WORK_MIN, 0.30); TUNE(double, WEAR_WORK_MAX, 0.58);   // taxis, police, buses: dirty from work, but looked after
TUNE(double, POSE_THIN, 60);               // m from the eye: a moving car farther off stands on the ground under its two ends, not under every wheel
TUNE(double, FAR_HYST, 8);                 // street-fleet.ts:131 metres either side of FAR_M before a car changes over
TUNE(double, BOX_HEIGHT, 1.95);            // street-fleet.ts:137 taller than this the stand-in is the bus box
TUNE(double, TURN_RATE, 3.141592653589793);  // street-fleet.ts:176 rad/s a standing car swings round at
TUNE(double, SLIDE_RATE, 4);               // street-fleet.ts:177 m/s across
constexpr double PI = 3.141592653589793;
TUNE(double, BESIDE, 0.34); TUNE(double, BEHIND, 0.12);   // the share of moving cars with a passenger in front, behind
TUNE(int, CAP_SHAPE, 96);                  // instances per shape (near cars only: FAR_M keeps a street well under)
TUNE(int, CAP_WHEELS, 1200);               // instances of the shared wheel mesh
TUNE(bool, SWAP_WINDING, true);            // carkit build() lists a, c, b (Babylon, left-handed); Godot under the (1,1,-1) root flip wants this checked by eye

// ---- the mixes: street-fleet.ts:45 MIX (SF), paris/cars.ts:25 PARIS_CARS.mix ---------------------------------------------------
struct MixRow { const char* arch; int w; const char* livery; };
constexpr MixRow SF_MIX[] = {  // street-fleet.ts:46
  {"sedan", 22, "none"}, {"hatchback", 18, "none"}, {"suv", 18, "none"}, {"coupe", 4, "none"}, {"convertible", 3, "none"}, {"smart", 1, "none"}, {"minivan", 7, "none"},
  {"pickup", 6, "none"}, {"van", 7, "none"}, {"boxtruck", 2, "none"}, {"truckus", 2, "none"}, {"truckus", 1, "delivery"},
  {"stepvan", 2, "delivery"}, {"sedan", 6, "taxi"}, {"minivan", 2, "taxi"},
  {"sedan", 1, "police"}, {"suv", 1, "police"}, {"boxambulance", 1, "ambulance"}, {"firetruck", 1, "fire"},
  {"postvan", 2, "mail"}, {"boxtruck", 2, "delivery"}};
constexpr MixRow PARIS_MIX[] = {  // paris/cars.ts:26
  {"hatchback", 34, "none"}, {"sedan", 14, "none"}, {"van", 14, "none"}, {"minivan", 8, "none"}, {"suv", 6, "none"},
  {"coupe", 2, "none"}, {"smart", 5, "none"}, {"convertible", 1, "none"}, {"boxtruck", 2, "none"}, {"trucheu", 2, "none"}, {"trucheu", 1, "delivery"},
  {"sedan", 5, "taxi"}, {"minivan", 2, "taxi"}, {"hatchback", 1, "taxi"},
  {"hatchback", 1, "police-fr"}, {"van", 1, "police-fr"}, {"van", 1, "ambulance-fr"}, {"firetruck", 1, "fire"},
  {"postvan", 3, "mail-fr"}, {"boxtruck", 3, "delivery"}};
constexpr ck::Rgb TRADE_COLOURS[6][2] = {  // street-fleet.ts:60 TRADE_COLOURS: cab, box
  {{0.1, 0.1, 0.11}, {0.95, 0.85, 0.6}}, {{0.75, 0.08, 0.06}, {0.2, 0.45, 0.8}}, {{0.1, 0.25, 0.55}, {0.96, 0.96, 0.94}},
  {{0.9, 0.45, 0.05}, {0.12, 0.3, 0.18}}, {{0.95, 0.95, 0.94}, {0.7, 0.1, 0.12}}, {{0.1, 0.4, 0.25}, {0.97, 0.9, 0.55}}};
const char* const SF_TRADES[8] = {"BREAD", "FISH", "MILK", "PIZZA", "FLOWERS", "PRODUCE", "MOVING", "ICE CREAM"};  // street-fleet.ts:69
const char* const FR_TRADES[8] = {"PAIN", "POISSON", "FROMAGE", "FLEURS", "PRIMEUR", "BOUCHERIE", "LIVRAISON", "VINS"};  // paris/cars.ts:14
constexpr ck::Rgb VAN_PAINT[] = {{0.92, 0.92, 0.90}, {0.92, 0.92, 0.90}, {0.90, 0.90, 0.88}, {0.93, 0.93, 0.93}, {0.88, 0.88, 0.85}, {0.92, 0.92, 0.90}, {0.62, 0.63, 0.65}, {0.72, 0.73, 0.75}, {0.30, 0.32, 0.34}, {0.10, 0.10, 0.11}, {0.08, 0.13, 0.28}, {0.55, 0.07, 0.07}};   // working vans: mostly white
constexpr ck::Rgb TAXI_PAINT[8] = {  // paris/cars.ts:17
  {0.08, 0.08, 0.09}, {0.08, 0.08, 0.09}, {0.08, 0.08, 0.09}, {0.92, 0.92, 0.9}, {0.92, 0.92, 0.9}, {0.55, 0.56, 0.58}, {0.3, 0.31, 0.33}, {0.12, 0.16, 0.3}};

// street-fleet.ts:112 a well-mixed hash of the id
uint32_t hashId(int n) {
  uint32_t h = (uint32_t)n ^ 0x9e3779b9u;
  h = (h ^ (h >> 16)) * 0x85ebca6bu;
  h = (h ^ (h >> 13)) * 0xc2b2ae35u;
  return h ^ (h >> 16);
}

// the vehicle shader: carkit's material.ts (roles: 0 fixed, 1 paint, 2 paint2, 3 glass, 4 head, 5 tail, 6/7 indicators, 8 reverse, 9/10 beacons, 11 sign, 12 checker, 13 taxi lamp)
// per-instance custom: x = paint (24-bit rgb), y = paint2, z = light bits (1 brake, 2*indicator 0-3, 8 head, 16 reverse, 32 beacon, 64 sign), w = bands*100 + phase
const char* CAR_SHADER = R"(shader_type spatial;
render_mode unshaded, cull_back, fog_disabled;
// lit by shaders/traced.gdshaderinc: lacquer that mirrors the street, panes with a cabin behind them, bright trim
#define TRACED_DONE 1
const float PAINT_COAT = 1.0, GLASS_F0 = 0.09, GLASS_TINT = 0.75, GLASS_BOW_X = 0.22, GLASS_BOW_Y = 0.45, GLASS_BOW_Z = 0.07, SEAT_FRONT = 0.15, SEAT_BACK = -0.75, LAMP_GAIN = 1.6;
#include "res://shaders/port/car-people.gdshaderinc"
varying vec4 vPackA; varying vec4 vPackB;   // (16 varyings is all a stage has, and shdc crashes past them)
#define vLetter vPackA.x
#define vGlass vPackA.y
#define vAO vPackA.z
#define vBands vPackA.w
#define vPainted vPackB.x
#define vChecker vPackB.y
#define vPeople vPackB.z
#define vHead vPackB.w
varying vec3 vToX; varying vec3 vToY; varying vec3 vToZ;
varying vec3 vWPos; varying vec3 vWN;
//LETTERS_DEFINE
uniform float night = 0.0;
#ifdef LETTERS
uniform sampler2D letters : filter_linear;
#endif
varying vec2 vUV2; 
varying vec3 vBase; varying vec3 vEmit; 
varying vec3 vLocal; varying vec3 vLocalN;  varying vec3 vPaint2;
vec3 unpack(float v) { float r = floor(v / 65536.0); float g = floor((v - r * 65536.0) / 256.0); float b = v - r * 65536.0 - g * 256.0; return vec3(r, g, b) / 255.0; }
float flash(float t, float hz) { return step(0.5, fract(t * hz)); }
bool isr(float r, float k) { return abs(r - k) < 0.5; }
void vertex() {
  float role = UV.x;
  vec3 paint = unpack(INSTANCE_CUSTOM.x);
  vec3 paint2 = unpack(INSTANCE_CUSTOM.y);
  float fl = INSTANCE_CUSTOM.z;
  float brake = mod(fl, 2.0);
  float ind = mod(floor(fl / 2.0), 4.0);
  float head = mod(floor(fl / 8.0), 2.0);
  float reverse = mod(floor(fl / 16.0), 2.0);
  float beacon = mod(floor(fl / 32.0), 2.0);
  float signOn = mod(floor(fl / 64.0), 2.0);
  float zb = floor(INSTANCE_CUSTOM.z + 0.5); vPeople = mod(floor(zb / 128.0), 8.0); vHead = mod(floor(zb / 1024.0), 128.0) + 128.0 * floor(zb / 131072.0);   // (cars_real.h put())
  float w = INSTANCE_CUSTOM.w;
  vBands = floor(w) / 100.0;
  float phase = fract(w);
  vLocal = VERTEX; vLocalN = NORMAL; vPaint2 = paint2;
  vWPos = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz; vWN = normalize(mat3(MODEL_MATRIX) * NORMAL);
  vToX = MODEL_MATRIX[0].xyz; vToY = MODEL_MATRIX[1].xyz; vToZ = MODEL_MATRIX[2].xyz;
  vPainted = (isr(role, 1.0) || isr(role, 2.0) || isr(role, 3.0)) ? 1.0 : 0.0;
  vChecker = isr(role, 12.0) ? 1.0 : 0.0;
  vUV2 = UV2;
  vLetter = (isr(role, 14.0) || isr(role, 15.0) || isr(role, 16.0)) ? 1.0 : 0.0;   // lettering: letters.ts, the atlas's alpha cuts the letterforms out of the label's quad
  vAO = mix(1.0, mix(0.62, 1.0, smoothstep(0.08, 0.8, VERTEX.y)), COLOR.a);
  vec3 base = COLOR.rgb;
  vec3 emit = vec3(0.0);
  vGlass = 0.0;
  float blink = flash(TIME + phase, 1.5);
  float strobe = flash(TIME + phase, 2.5);
  bool left = abs(ind - 1.0) < 0.5 || abs(ind - 3.0) < 0.5;
  bool right = abs(ind - 2.0) < 0.5 || abs(ind - 3.0) < 0.5;
  if (isr(role, 1.0)) base = paint;
  else if (isr(role, 2.0)) base = vBands > 10.5 ? paint : paint2;
  else if (isr(role, 3.0)) vGlass = 1.0;
  else if (isr(role, 4.0)) emit = vec3(1.0, 0.96, 0.82) * head * 1.3;
  else if (isr(role, 5.0)) emit = vec3(1.0, 0.04, 0.02) * max(brake * 1.5, head * 0.45);
  else if (isr(role, 6.0)) emit = left ? vec3(1.0, 0.42, 0.0) * blink * 1.25 : vec3(0.0);
  else if (isr(role, 7.0)) emit = right ? vec3(1.0, 0.42, 0.0) * blink * 1.25 : vec3(0.0);
  else if (isr(role, 8.0)) emit = vec3(reverse);
  else if (isr(role, 9.0)) emit = normalize(COLOR.rgb) * beacon * strobe * 1.8;
  else if (isr(role, 10.0)) emit = normalize(COLOR.rgb) * beacon * (1.0 - strobe) * 1.8;
  else if (isr(role, 11.0)) emit = COLOR.rgb * max(signOn, night) * 0.9;
  else if (isr(role, 13.0)) emit = vec3(0.15, 1.0, 0.35) * max(signOn, night) * 1.4;
  else if (isr(role, 15.0)) base = paint;
  else if (isr(role, 16.0)) base = paint2;
  vBase = base; vEmit = emit;
}
void fragment() {
  vec3 base = vBase; float glass = vGlass;
#ifdef LETTERS
  if (vLetter > 0.5 && texture(letters, vUV2).a < 0.5) discard;
#endif
  if (vChecker > 0.5) { vec2 c = floor(vec2(vLocal.z, vLocal.y) / 0.06); base = mod(c.x + c.y, 2.0) < 0.5 ? vec3(0.06) : vec3(0.95); }
  if (vBands > 10.5 && vPainted > 0.5 && abs(vLocalN.y) < 0.6) {
    float H = vBands - 10.0, y = vLocal.y;
    float belt = 0.29 * H;
    if (vLocalN.z > 0.7) { if (y < belt - 0.02) base = vPaint2; }
    else if (y > belt + 0.03 && y < H - 0.42) { glass = 1.0; }
    else if (y >= H - 0.42 && glass > 0.5) { glass = 0.0; }
    else if (y > 0.1 && y < 0.24 * H) { base = vPaint2; glass = 0.0; }
    if (vLocalN.z <= 0.7 && glass < 0.5 && y < belt + 0.03 && vLocal.z > 4.6) base = vPaint2;
  } else if (vBands > 0.5 && vPainted > 0.5 && abs(vLocalN.y) < 0.6 && vLocalN.z < 0.7) {
    float H = vBands, y = vLocal.y;
    bool top = y > 0.71 * H && y < 0.87 * H;
    bool skirt = y > 0.1 && y < 0.27 * H;
    if (top || skirt) { base = vec3(0.8, 0.1, 0.09); glass = 0.0; }
    else if (y >= 0.87 * H && glass > 0.5) { base = vec3(0.7, 0.71, 0.72); glass = 0.0; }
  }
  const vec3 Z = vec3(1.0, 1.0, -1.0);   // (the traced light's frame)
  vec3 p = vWPos * Z, ng = normalize(vWN) * Z, v = normalize(tr_eye - p); if (!FRONT_FACING) ng = -ng;
  vec3 col;
  if (glass > 0.5) {   // a bowed pane that mirrors the street, over what is inside: seats, a dash, and the light of the far windows
    vec3 bow = vec3(vLocal.x * GLASS_BOW_X, (vLocal.y - 1.0) * GLASS_BOW_Y, vLocal.z * GLASS_BOW_Z); vec3 ln = normalize(vLocalN); bow -= ln * dot(bow, ln);
    vec3 n = normalize(ng + (vToX * bow.x + vToY * bow.y + vToZ * bow.z) * Z);
    vec3 e = (tr_eye - p) * Z, d = -normalize(vec3(dot(vToX, e), dot(vToY, e), dot(vToZ, e))), o = vLocal, amb = tr_ambient(p, ng); vec3 inside = vec3(0.012) * amb;
    float hw = 0.78, tx = d.x > 0.0 ? (hw - o.x) / max(d.x, 1e-3) : (-hw - o.x) / min(d.x, -1e-3); vec3 q = o + d * tx;
    if (tx > 0.25 && q.y > 0.95) inside = (tr_ambient(p, normalize(-v + vec3(0.0, 0.25, 0.0))) * 0.42) * smoothstep(0.95, 1.0, q.y);   // clean through and out of the other side
    if (d.y < -0.02) { float t = (0.78 - o.y) / d.y; vec3 s = o + d * t; if (t > 0.0 && t < tx) inside = vec3(0.035, 0.034, 0.034) * amb * (0.6 + 0.4 * tr_noise(s.xz * 9.0)); }
    for (int i = 0; i < 2; i++) {   // the seats' backs and headrests, front row and back row
      float t = ((i == 0 ? SEAT_FRONT : SEAT_BACK) - o.z) / (abs(d.z) < 1e-3 ? 1e-3 : d.z); vec3 s = o + d * t; float x = abs(s.x) - 0.37;
      if (t > 0.02 && t < tx + 0.1 && ((abs(x) < 0.23 && s.y < 1.02) || (abs(x) < 0.12 && s.y < 1.22))) inside = vec3(0.045, 0.043, 0.042) * amb * (0.55 + 0.5 * smoothstep(0.7, 1.2, s.y));
    }
    if (vPeople > 0.5) { float hh = floor(vHead + 0.5); cp_people(o, d, vec3(-CP_SEAT_X, floor(hh / 128.0) * 0.05 + 0.9, mod(hh, 128.0) * 0.05 - 1.0), floor(vPeople + 0.5), fract(0.5 + dot(vPaint2, vec3(3.1, 7.7, 5.3))), amb, tx + 0.1, inside); }
    col = tr_pane(p, ng, n, v, inside * GLASS_TINT + vEmit * tr_unexpose, vec3(1.0), GLASS_F0);
  } else {
    TrMat m = tr_mat(tr_lin(base), 0.45); m.ao = vAO; float hi = max(base.r, max(base.g, base.b)), lo = min(base.r, min(base.g, base.b));
    if (vPainted > 0.5) { m.coat = PAINT_COAT; m.rough = 0.4; m.metal = 0.18; }
    else if (hi > 0.6 && hi - lo < 0.08 && vLetter < 0.5) { m.metal = 0.85; m.rough = 0.28; m.mirror = 0.6; }   // bright trim and alloy wheels
    else if (hi < 0.2) m.rough = 0.8;   // tyres, grilles
    col = tr_lit(m, p, ng, ng, v);
  }
  col += tr_lin(min(vEmit, vec3(1.0))) * tr_unexpose * max(1.0, max(vEmit.r, vEmit.g)) * LAMP_GAIN;
  ALBEDO = tr_air(col, p);
})";

float packRgb(const ck::Rgb& c) {  // 24-bit, float-exact (as PERSON_SHADER's unpack)
  auto b = [](double v) { return (double)std::lround(std::min(1.0, std::max(0.0, v)) * 255.0); };
  return (float)(b(c[0]) * 65536.0 + b(c[1]) * 256.0 + b(c[2]));
}

}  // namespace
}  // namespace cityport
#include "cars_real.h"
/** a second paint for van.gdshaderinc: 1 + six bits a channel */
inline int packTwo(const geo::carkit::Rgb& c) { const auto q = [](double v) { return (int)std::lround(std::clamp(v, 0.0, 1.0) * 63); }; return 1 + q(c[0]) * 4096 + q(c[1]) * 64 + q(c[2]); }
namespace cityport {

// ---- state ------------------------------------------------------------------------------------------------------------------
// ---- the lettering page: carkit render/letters.ts LetterAtlas. One page of CW x CH cells; the text is drawn by Godot's own font (Labels in a transparent SubViewport,
// re-rendered once whenever a cell is added), `aspect` of a label (<= 8) uses the middle aspect * CH px of its cell, the font shrinks until the words fit 94% of that.
struct Letters {
  static constexpr int CW = 1024, CH = 112, PW = 2048, PH = 2048;   // letters.ts:15 LETTER_CELL
  struct Cell { bool ok = false; double u0 = 0, v0 = 0, u1 = 0, v1 = 0; };
  SubViewport* vp = nullptr;
  std::map<std::string, Cell> cells;
  int next = 0;
  static constexpr int COLS = PW / CW, CAPACITY = COLS * (PH / CH);
  void init(Node* parent) {
    vp = memnew(SubViewport); vp->set_name("car_letters");
    vp->set_size(Vector2i(PW, PH)); vp->set_transparent_background(true); vp->set_disable_3d(true);
    vp->set_update_mode(SubViewport::UPDATE_ONCE);
    parent->add_child(vp);
  }
  Ref<Texture2D> texture() const { return vp->get_texture(); }
  /** letters.ts:35 cell: the cell for a label key (`text` U+0001 `aspect`), drawing it the first time; ok=false when the page is full */
  const Cell& cell(const std::string& key) {
    auto it = cells.find(key);
    if (it != cells.end()) return it->second;
    Cell c;
    if (next < CAPACITY) {
      const size_t sep = key.find('\x01');
      const std::string text = key.substr(0, sep);
      double aspect = sep == std::string::npos ? 8 : std::atof(key.c_str() + sep + 1);
      if (!(aspect != 0) || std::isnan(aspect)) aspect = 8;
      const int i = next++;
      const int x0 = (i % COLS) * CW, y0 = (i / COLS) * CH;
      const double aw = std::min((double)CW, CH * aspect);
      Label* lb = memnew(Label);
      lb->set_position(Vector2((float)x0, (float)y0)); lb->set_size(Vector2((float)CW, (float)CH));
      lb->set_horizontal_alignment(HORIZONTAL_ALIGNMENT_CENTER); lb->set_vertical_alignment(VERTICAL_ALIGNMENT_CENTER);
      vp->add_child(lb);
      Ref<FontVariation> fv; fv.instantiate();
      fv->set_base_font(lb->get_theme_font("font")); fv->set_variation_embolden(0.6);   // (letters.ts DEFAULT_LETTER_FONT weight 800)
      lb->add_theme_font_override("font", fv);
      lb->add_theme_color_override("font_color", Color(1, 1, 1, 1));
      int px = (int)std::lround(CH * 0.86);
      const String t = String::utf8(text.c_str());
      while (px > 8 && fv->get_string_size(t, HORIZONTAL_ALIGNMENT_LEFT, -1, px).x > aw * 0.94) px--;
      lb->add_theme_font_size_override("font_size", px);
      lb->set_text(t);
      vp->set_update_mode(SubViewport::UPDATE_ONCE);
      c.ok = true; c.u0 = (x0 + (CW - aw) / 2) / PW; c.u1 = (x0 + (CW + aw) / 2) / PW; c.v0 = (double)y0 / PH; c.v1 = (double)(y0 + CH) / PH;
    }
    return cells.emplace(key, c).first->second;
  }
};

struct CarFleet::Impl {
  struct Shape {
    std::string key;
    Ref<ArrayMesh> mesh;
    Ref<MultiMesh> mm;
    MultiMeshInstance3D* node = nullptr;
    ck::CarLayout layout;
    PackedFloat32Array buf;
    int n = 0, lastN = 0;
  };
  struct Track {
    ck::CarSpec spec;  // sanitized
    std::string key;
    Shape* shape = nullptr;
    ck::Rgb paint{}, paint2{};
    bool beacon = false, sign = false; int trade = -1, real = -1, kit = -1;   // cars_real.h: which body, -1 carkit's
    double phase = 0, bands = 0;
    double x = 0, z = 0, heading = 0;
    std::optional<double> y;
    double grade = 0, spin = 0, steer = 0;
    long seen = 0;
    bool far = true;
    bool shown = false; double shx = 0, shz = 0, shh = 0;  // street-fleet.ts:163 where it is DRAWN while turning round
    bool hasLast = false; ck::Pose last;                    // carkit PoseSmoother
  };
  Node3D* parent = nullptr;
  bool paris = false;
  RealFleet real;
  Ref<Shader> shader;
  Ref<ShaderMaterial> mat;
  std::unique_ptr<Letters> letters;   // null: no lettering (gq carLetters 0)
  Ref<ArrayMesh> wheelMesh;
  Ref<MultiMesh> wheelMM;
  MultiMeshInstance3D* wheelNode = nullptr;
  PackedFloat32Array wheelBuf;
  int wheelN = 0, wheelsMax = 0;
  std::map<std::string, std::unique_ptr<Shape>> shapes;
  std::map<int, Track> tracks;
  long frame = 0;
  double dt = 0.016, camX = 0, camZ = 0;
  bool haveCam = false;
  int nearN = 0, nearMax = 0;
  long wheelCapHits = 0, shapeCapHits = 0;  // near cars not drawn because a pool was full (a stat, to see whether the caps bind at full scale)
  bool lastTall = false;
  float lastPaint[3] = {0.5f, 0.5f, 0.5f};
  bp::Pool* blobs = nullptr;
  bool haveNear = false, nearLetters = false; double nearD = 0, nearX = 0, nearY = 0, nearZ = 0, nearH = 0;   // the GP_CARCAM pick

  // the geometry of one body (or the wheel): carkit build() -> ArrayMesh. Positions/normals/colours as built, the role in UV.x; lettering quads (labelIds >= 0) left out
  Ref<ArrayMesh> toMesh(const ck::GeometryData& g) {
    PackedVector3Array P, N; PackedColorArray C; PackedVector2Array U, U2; PackedInt32Array I;
    const size_t nv = g.positions.size() / 3;
    // each label's 0-1 UVs into its cell of the lettering page (fleet.ts:136 meshFrom: v from the canvas top); a label with no cell (page full) reads the page's empty corner
    std::vector<const Letters::Cell*> cells;
    if (letters) for (const std::string& k : g.labels) cells.push_back(&letters->cell(k));
    for (size_t t = 0; t + 2 < nv; t += 3) {
      const int lid = (int)g.labelIds[t];
      if (lid >= 0 && !letters) continue;  // (lettering: gq carLetters 0)
      const int base = (int)P.size();
      for (size_t k = 0; k < 3; k++) {
        const size_t i = t + k;
        P.push_back(Vector3(g.positions[i * 3], g.positions[i * 3 + 1], g.positions[i * 3 + 2]));
        N.push_back(Vector3(g.normals[i * 3], g.normals[i * 3 + 1], g.normals[i * 3 + 2]));
        C.push_back(Color(g.colors[i * 4], g.colors[i * 4 + 1], g.colors[i * 4 + 2], g.colors[i * 4 + 3]));
        U.push_back(Vector2(g.roles[i], 0));
        const Letters::Cell* lc = lid >= 0 ? cells[(size_t)lid] : nullptr;
        if (lc && lc->ok) U2.push_back(Vector2((float)(lc->u0 + g.uvs[i * 2] * (lc->u1 - lc->u0)), (float)(lc->v1 - g.uvs[i * 2 + 1] * (lc->v1 - lc->v0))));
        else U2.push_back(Vector2(0, 0));
      }
      if (SWAP_WINDING) { I.push_back(base); I.push_back(base + 2); I.push_back(base + 1); }  // carkit's own (a, c, b)
      else { I.push_back(base); I.push_back(base + 1); I.push_back(base + 2); }
    }
    Array arr; arr.resize(Mesh::ARRAY_MAX);
    arr[Mesh::ARRAY_VERTEX] = P; arr[Mesh::ARRAY_NORMAL] = N; arr[Mesh::ARRAY_COLOR] = C; arr[Mesh::ARRAY_TEX_UV] = U; arr[Mesh::ARRAY_TEX_UV2] = U2; arr[Mesh::ARRAY_INDEX] = I;
    Ref<ArrayMesh> am; am.instantiate();
    am->add_surface_from_arrays(Mesh::PRIMITIVE_TRIANGLES, arr); am->park();
    am->surface_set_material(0, mat);
    return am;
  }
  void makeNode(const char* name, const Ref<ArrayMesh>& mesh, int cap, Ref<MultiMesh>& mm, MultiMeshInstance3D*& node) {
    mm.instantiate(); mm->set_transform_format(MultiMesh::TRANSFORM_3D); mm->set_use_colors(false); mm->set_use_custom_data(true);
    mm->set_mesh(mesh); mm->set_instance_count(cap); mm->set_visible_instance_count(0);
    mm->set_custom_aabb(AABB(Vector3(-20000, -500, -20000), Vector3(40000, 2000, 40000)));
    node = memnew(MultiMeshInstance3D); node->set_name(name); node->set_multimesh(mm);
    node->set_cast_shadows_setting(GeometryInstance3D::SHADOW_CASTING_SETTING_OFF);
    node->set_visible(false);
    parent->add_child(node);
  }
  // carkit buildBody + build() on one worker thread (pure C++); the main thread makes the mesh and node of one finished shape a frame (Godot resources: main thread only)
  struct Job { std::string key; ck::CarSpec spec; };
  struct JobDone { std::string key; ck::CarLayout layout; ck::GeometryData geo; };
  std::mutex mu; std::condition_variable cv; std::deque<Job> jobs; std::deque<JobDone> doneQ; std::set<std::string> pending;
  std::thread worker; std::atomic<bool> stop{false};
  void startWorker() {
    worker = std::thread([this]() {
      for (;;) {
        Job j;
        { std::unique_lock<std::mutex> g(mu); cv.wait(g, [&] { return stop.load() || !jobs.empty(); }); if (stop.load()) return; j = std::move(jobs.front()); jobs.pop_front(); }
        ck::BuildResult r = ck::buildBody(j.spec);
        JobDone d; d.key = j.key; d.layout = r.layout; d.geo = r.body.build();
        std::lock_guard<std::mutex> g(mu); doneQ.push_back(std::move(d));
      }
    });
  }
  void stopWorker() { { std::lock_guard<std::mutex> g(mu); stop = true; } cv.notify_all(); if (worker.joinable()) worker.join(); }
  Shape* adoptShape(JobDone& d) {
    auto sh = std::make_unique<Shape>();
    sh->key = d.key;
    sh->layout = d.layout;
    sh->mesh = toMesh(d.geo);
    makeNode(("car_" + std::to_string(shapes.size())).c_str(), sh->mesh, CAP_SHAPE, sh->mm, sh->node);
    sh->buf.resize((int64_t)CAP_SHAPE * 16);
    Shape* p = sh.get();
    shapes[d.key] = std::move(sh);
    return p;
  }
  void drainShapes() {  // one finished body a frame
    JobDone d; bool have = false;
    { std::lock_guard<std::mutex> g(mu); if (!doneQ.empty()) { d = std::move(doneQ.front()); doneQ.pop_front(); have = true; } }
    if (have) { adoptShape(d); pending.erase(d.key); }
  }
  Shape* shapeFor(const std::string& key, const ck::CarSpec& spec) {  // carkit Fleet.add: the shape for this spec, built once (null while its build is on the worker: the caller draws the stand-in)
    auto it = shapes.find(key);
    if (it != shapes.end()) return it->second.get();
    if (pending.insert(key).second) { { std::lock_guard<std::mutex> g(mu); jobs.push_back({key, spec}); } cv.notify_one(); }
    return nullptr;
  }
  Shape* shapeFor(Track& t) { return shapeFor(t.key, t.spec); }

  // street-fleet.ts:233 spawn: which spec a vehicle gets, from its id alone
  void spawn(const geo::sim::Vehicle& v, Track& t) {
    const uint32_t h = hashId(v.id);
    const int seed = 1 + (int)(h % SEEDS);
    ck::CarSpec spec;
    std::string livery = "none";
    if (v.kind == geo::sim::VehicleKind::Bus) {
      // Muni's livery, or RATP's in Paris (paris/cars.ts:36 bus)
      spec = ck::randomSpec("bus", seed, paris ? "ratp" : "transit");
      livery = paris ? "ratp" : "transit";
    } else {
      const MixRow* mix = paris ? PARIS_MIX : SF_MIX;
      const int nmix = paris ? (int)(sizeof PARIS_MIX / sizeof PARIS_MIX[0]) : (int)(sizeof SF_MIX / sizeof SF_MIX[0]);
      // (the sim says which cars are taxis; no convertibles on the move: PARKED_ONLY, street-fleet.ts:82)
      auto ok = [&](const MixRow& m) { return (std::string(m.livery) == "taxi") == v.taxi && std::string(m.arch) != "convertible"; };
      int total = 0;
      for (int i = 0; i < nmix; i++) if (ok(mix[i])) total += mix[i].w;
      int x = (int)((h >> 8) % (uint32_t)total);
      const MixRow* pick = nullptr;
      for (int i = 0; i < nmix; i++) { if (!ok(mix[i])) continue; if (!pick) pick = &mix[i]; x -= mix[i].w; if (x < 0) { pick = &mix[i]; break; } }
      if (static const bool trucks = std::getenv("GP_TRUCKS") != nullptr; trucks && !v.taxi) { static const MixRow T[] = {{"boxtruck", 1, "delivery"}, {"stepvan", 1, "delivery"}, {"truckus", 1, "delivery"}, {"trucheu", 1, "delivery"}}; pick = &T[(h >> 8) % 4]; }   // (test: every car a delivery, to look at their sides)
      livery = pick->livery;
      spec = ck::randomSpec(pick->arch, seed, livery);
      if (livery != "none") {  // the region's dress (street-fleet.ts:73 SF_DRESS, paris/cars.ts:33 dress)
        const auto trade = [&](const char* const* trades) {  // street-fleet.ts:65 tradeDress
          const ck::Rgb* tc = TRADE_COLOURS[(h >> 14) % 6];
          t.trade = ((int)spec.seed + (int)((h >> 10) & 1) * SEEDS) % 8; spec.text = trades[t.trade];
          spec.paint = tc[0]; spec.paint2 = tc[1];
        };
        if (paris) {
          if (livery == "taxi") { const ck::Rgb& c = TAXI_PAINT[(h >> 12) % 8]; spec = ck::applyLivery(spec, "taxi-paris"); spec.paint = c; spec.paint2 = c; }
          else if (livery == "fire") spec.text = "POMPIERS";
          else if (livery == "delivery") trade(FR_TRADES);
        } else if (livery == "delivery") trade(SF_TRADES);
      }
      // a plain car keeps the colour the traffic sim gave it; a livery is its own (street-fleet.ts:251)
      if (livery == "none") { spec.paint = {v.colour[0], v.colour[1], v.colour[2]}; if (spec.archetype == "van" || spec.archetype == "truckus" || spec.archetype == "trucheu" || spec.archetype == "boxtruck" || spec.archetype == "stepvan") spec.paint = VAN_PAINT[(h >> 13) % (sizeof VAN_PAINT / sizeof VAN_PAINT[0])]; }
      if (livery.find("police") != std::string::npos || livery.find("ambulance") != std::string::npos || livery.find("fire") != std::string::npos) t.beacon = (h >> 20) % 3 == 0;
      if (livery == "taxi") t.sign = (h >> 16) % 2 == 0;  // half the taxis are for hire
    }
    t.spec = ck::sanitize(spec);
    t.key = ck::shapeKey(t.spec);
    if (gq::cfg().carModels && real.on()) t.real = RealFleet::pick(v.kind == geo::sim::VehicleKind::Bus ? "bus" : t.spec.archetype, livery, paris, h);
    t.kit = t.real >= 0 ? RealFleet::kit(t.real, livery) : -1;
    t.paint = spec.paint; t.paint2 = spec.paint2;
    t.bands = livery == "transit" ? t.spec.height : livery == "ratp" ? t.spec.height + 10 : 0;  // fleet.ts:84
    t.phase = (double)(h % 66) / 100.0;  // fleet.ts:87 (Math.random() * 0.66 there)
  }

  // ---- parked cars: static, from the tile's stalls (street-fleet.ts:423 park) ----
  struct Parked {
    ck::CarSpec spec; std::string key; ck::Rgb paint{};
    geo::Stall st; int real = -1; double phase = 0;
    Shape* shape = nullptr;
    bool placed = false;
    Transform3D body; std::vector<Transform3D> wheels;   // placed once: the body, and each wheel in the body's frame at rest
    float packedPaint = 0;
  };
  std::map<long, std::vector<Parked>> parked;
  int parkedNowN = 0;
  void makeParked(Parked& p, const geo::Stall& s) {
    static const ck::Rgb PARKED_PAINT[] = {{0.92, 0.92, 0.9}, {0.92, 0.92, 0.9}, {0.6, 0.61, 0.62}, {0.72, 0.73, 0.75}, {0.12, 0.12, 0.13}, {0.12, 0.12, 0.13},
      {0.35, 0.36, 0.38}, {0.55, 0.1, 0.1}, {0.15, 0.22, 0.42}, {0.7, 0.7, 0.66}, {0.3, 0.33, 0.3}};   // street-fleet.ts:68
    p.st = s;
    const uint32_t h = hashId((int)(uint32_t)(int64_t)s.id);
    const MixRow* mix = paris ? PARIS_MIX : SF_MIX;
    const int nmix = paris ? (int)(sizeof PARIS_MIX / sizeof PARIS_MIX[0]) : (int)(sizeof SF_MIX / sizeof SF_MIX[0]);
    static const std::set<std::string> NOT_PARKED{"boxtruck", "truckus", "trucheu", "stepvan", "firetruck", "boxambulance", "bus", "schoolbus"};   // street-fleet.ts:65
    auto ok = [&](const MixRow& m) { return std::string(m.livery) == "none" && !NOT_PARKED.count(m.arch); };
    int total = 0;
    for (int i = 0; i < nmix; i++) if (ok(mix[i])) total += mix[i].w;
    int x = (int)((h >> 8) % (uint32_t)total);
    const MixRow* pick = nullptr;
    for (int i = 0; i < nmix; i++) { if (!ok(mix[i])) continue; if (!pick) pick = &mix[i]; x -= mix[i].w; if (x < 0) { pick = &mix[i]; break; } }
    ck::CarSpec spec = ck::randomSpec(pick->arch, 1 + (int)(h % SEEDS), "none");
    if (std::string(pick->arch) != "convertible") spec.paint = PARKED_PAINT[(h >> 4) % (sizeof PARKED_PAINT / sizeof PARKED_PAINT[0])];   // a convertible keeps its loud colour
    if (std::string(pick->arch) == "van") spec.paint = VAN_PAINT[(h >> 13) % (sizeof VAN_PAINT / sizeof VAN_PAINT[0])];
    p.spec = ck::sanitize(spec); p.key = ck::shapeKey(p.spec); p.paint = spec.paint; p.packedPaint = packRgb(p.paint); p.phase = (double)(h % 97) / 100.0;
    if (gq::cfg().carModels && real.on()) p.real = RealFleet::pick(pick->arch, "none", paris, h);
  }
  void placeParked(Parked& p, const ck::HeightFn& groundAt) {
    const ck::CarLayout& L = p.real >= 0 ? real.body[p.real].L : p.shape->layout;
    const geo::Stall& s = p.st;
    const ck::HeightFn ground = s.y ? ck::HeightFn([&](double x, double z) { return *s.y + (s.grade ? *s.grade : 0) * ((x - s.x) * s.ux + (z - s.z) * s.uz); }) : groundAt;   // a kerb bay's car on its street's profile (parking.ts Stall.y)
    const ck::GroundPose g = ck::groundPose(L, s.x, s.z, s.heading, ground);
    if (static const char* fl = std::getenv("GP_FLOAT"); fl) if (const double gy = groundAt(s.x, s.z); std::fabs(g.y - gy) > 0.7) std::fprintf(stderr, "FLOAT parked %.0f at %.1f %.1f y %.2f ground %.2f own %.2f grade %.3f\n", (double)s.id, s.x, s.z, g.y, gy, s.y ? *s.y : NAN, s.grade ? *s.grade : NAN);
    const Basis B = Basis(Vector3(0, 1, 0), (float)g.yaw) * Basis(Vector3(1, 0, 0), (float)g.pitch) * Basis(Vector3(0, 0, 1), (float)g.roll);
    p.body = Transform3D(B, Vector3((float)g.x, (float)g.y, (float)g.z));
    p.wheels.clear(); if (p.real >= 0) { p.placed = true; return; }
    for (size_t k = 0; k < L.wheels.size(); k++) {
      const ck::WheelSlot& ws = L.wheels[k];
      const Basis wb = Basis(Vector3(0, 1, 0), (float)(ws.side < 0 ? PI : 0)) * Basis::from_scale(Vector3((float)ws.width, (float)ws.radius, (float)ws.radius));
      const Transform3D wl(wb, Vector3((float)ws.x, (float)(ws.y - (k < g.drops.size() ? g.drops[k] : 0)), (float)ws.z));
      p.wheels.push_back(p.body * wl);
    }
    p.placed = true;
  }

  void wheelFlush() {
    wheelMM->set_buffer(wheelBuf);
    wheelMM->set_visible_instance_count(wheelN);
    wheelNode->set_visible(wheelN > 0);
  }
};

namespace {
inline void putXf(float* d, const Transform3D& x, float c0, float c1, float c2, float c3) {
  const Basis& b = x.basis;
  d[0] = b.rows[0][0]; d[1] = b.rows[0][1]; d[2] = b.rows[0][2]; d[3] = x.origin.x;
  d[4] = b.rows[1][0]; d[5] = b.rows[1][1]; d[6] = b.rows[1][2]; d[7] = x.origin.y;
  d[8] = b.rows[2][0]; d[9] = b.rows[2][1]; d[10] = b.rows[2][2]; d[11] = x.origin.z;
  d[12] = c0; d[13] = c1; d[14] = c2; d[15] = c3;
}
inline double wrapPi(double d) { while (d > PI) d -= PI * 2; while (d < -PI) d += PI * 2; return d; }
// carkit pose.ts ackermann: the left and right front wheel angles for a bicycle-model steer angle (positive = right)
inline void ackermann(const ck::CarLayout& L, double steer, double& left, double& right) {
  const double a = std::max(-L.maxSteer, std::min(L.maxSteer, steer));
  if (std::fabs(a) < 1e-5) { left = right = a; return; }
  const double turn = L.wheelbase / std::tan(std::fabs(a));
  const double inner = std::atan(L.wheelbase / (turn - L.track / 2)), outer = std::atan(L.wheelbase / (turn + L.track / 2));
  if (a > 0) { left = outer; right = inner; } else { left = -inner; right = -outer; }
}
}  // namespace

/** a car's wear for RealFleet::put(): the same car always gets the same, parked or moving */
static int wearOf(double phase, float paint, int body, bool work, bool paris) {
  const uint32_t h = hashId((int)std::lround(phase * 100) * 7919 + (int)paint + body * 131); const double u = (h % 1000) / 1000.0, t = ((h >> 12) % 1000) / 1000.0, bad = 1 - WEAR_SHABBY, dirty = bad - WEAR_DIRTY;
  const double w = work ? WEAR_WORK_MIN + (WEAR_WORK_MAX - WEAR_WORK_MIN) * t : u < WEAR_CLEAN ? 0.09 * t : u < dirty ? 0.24 + 0.26 * t : u < bad ? 0.56 + 0.22 * t : 0.88 + 0.12 * t;
  return (paris ? 1 : 0) + 2 * (int)std::lround(std::clamp(w, 0.0, 1.0) * 63) + (work ? 128 : 0);
}

CarFleet::CarFleet(Node3D* parent, bool paris) : I(new Impl) {
  I->parent = parent; I->paris = paris;
  const bool letters = gq::cfg().carLetters != 0;
  { String code = CAR_SHADER; I->shader.instantiate(); I->shader->set_code(letters ? code.replace("//LETTERS_DEFINE", "#define LETTERS") : code); }
  I->mat.instantiate(); I->mat->set_shader(I->shader);
  if (letters) { I->letters.reset(new Letters()); I->letters->init(parent); I->mat->set_shader_parameter("letters", I->letters->texture()); }
  I->mat->set_shader_parameter("night", (float)lk::state().NIGHT);
  lk::apply(I->mat);   // carkit CarLook from the ride's daylight (street-fleet.ts passes the game's SkyLook)
  ck::realShapes = true;
  ck::wheelSides = gq::cfg().wheelSides;
  I->wheelMesh = I->toMesh(ck::buildWheel().build());
  I->makeNode("car_wheels", I->wheelMesh, CAP_WHEELS, I->wheelMM, I->wheelNode);
  I->wheelBuf.resize((int64_t)CAP_WHEELS * 16);
  I->startWorker(); if (gq::cfg().carModels) I->real.sidesFile = std::getenv("GP_NOSIDES") ? "" : I->paris ? "sides-fr.webp" : "sides-sf.webp", I->real.start(geo::datafs::root(), I->paris ? FR_TRADES : SF_TRADES); else I->real.stage = -1;
}
CarFleet::~CarFleet() { I->stopWorker(); }

void CarFleet::begin(double dt, double camX, double camZ, bool have) {
  Impl& m = *I;
  m.frame++; m.dt = dt; m.camX = camX; m.camZ = camZ; m.haveCam = have;
  m.nearN = 0; m.wheelN = 0; m.haveNear = false;
  m.drainShapes(); if (!m.real.up && m.real.ready(m.parent) && m.real.vanMat.is_valid()) m.real.vanMat->set_shader_parameter("wear_paris", m.paris ? 1.0f : 0.0f); m.real.begin(); m.real.view.at(m.parent);
  for (auto& kv : m.shapes) kv.second->n = 0;
}

bool CarFleet::nearestCar(double& x, double& y, double& z, double& heading) const { if (!I->haveNear) return false; x = I->nearX; y = I->nearY; z = I->nearZ; heading = I->nearH; return true; }
bool CarFleet::tall() const { return I->lastTall; }
const float* CarFleet::paint() const { return I->lastPaint; }
int CarFleet::shapes() const { return (int)I->shapes.size(); }
int CarFleet::nearNow() const { return I->nearN; }
int CarFleet::nearMax() const { return I->nearMax; }
long CarFleet::capHits() const { return I->wheelCapHits + I->shapeCapHits; }
int CarFleet::wheelsMax() const { return I->wheelsMax; }
int CarFleet::wheelsNow() const { return I->wheelN; }

// street-fleet.ts:300 update, one vehicle
bool CarFleet::draw(geo::sim::Vehicle& v, const ck::HeightFn& groundAt) {
  Impl& m = *I;
  auto ins = m.tracks.try_emplace(v.id);
  Impl::Track& t = ins.first->second;
  if (ins.second) {  // a new vehicle: its spec, and where it was (street-fleet.ts:309)
    m.spawn(v, t);
    const double d0 = m.haveCam ? std::hypot(v.at.x - m.camX, v.at.z - m.camZ) : 0;
    t.x = v.at.x; t.z = v.at.z; t.heading = v.heading; t.y = v.y; t.far = d0 > FAR_M;
  }
  t.seen = m.frame;
  if (t.real >= 0 && !m.real.up) { if (!m.real.on()) t.real = -1; else return false; }
  if (t.real >= 0 && t.spec.length != m.real.body[t.real].length) { const auto& b = m.real.body[t.real]; t.spec.length = b.length; t.spec.width = b.width; t.spec.height = b.height; v.size = geo::sim::Size{b.length, b.width}; }
  const double dt = m.dt;
  // the footprint drawn, for the traffic sim's boxes (collisions, being held behind it): sim/traffic.ts `size`  (street-fleet.ts:340)
  if (!v.size) v.size = geo::sim::Size{t.spec.length, t.spec.width};
  m.lastTall = t.spec.height > BOX_HEIGHT;
  m.lastPaint[0] = (float)t.paint[0]; m.lastPaint[1] = (float)t.paint[1]; m.lastPaint[2] = (float)t.paint[2];
  // a jump while (nearly) standing: draw it swinging round from where it was, not snapping (street-fleet.ts:318, BUGS.md #250)
  {
    double dh = wrapPi(v.heading - (t.shown ? t.shh : t.heading));
    const double fx = t.shown ? t.shx : t.x, fz = t.shown ? t.shz : t.z;
    const double jump = std::hypot(v.at.x - fx, v.at.z - fz);
    if (!t.shown && v.speed < 1.5 && (std::fabs(dh) > 0.6 || jump > 1.5)) { t.shown = true; t.shx = t.x; t.shz = t.z; t.shh = t.heading; }
    if (t.shown) {
      const double step = std::max(-TURN_RATE * dt, std::min(TURN_RATE * dt, dh));
      t.shh += step;
      const double k = jump > 1e-6 ? std::min(1.0, (SLIDE_RATE * dt) / jump) : 1;
      t.shx += (v.at.x - t.shx) * k; t.shz += (v.at.z - t.shz) * k;
      if (std::fabs(dh - step) < 0.02 && jump * (1 - k) < 0.05) t.shown = false;
    }
  }
  const double px = t.shown ? t.shx : v.at.x, pz = t.shown ? t.shz : v.at.z;
  const double poseHeading = t.shown ? t.shh : v.heading;
  const double ds = std::hypot(v.at.x - t.x, v.at.z - t.z);
  // near or far (FAR_M), with hysteresis
  const double dc = m.haveCam ? std::hypot(px - m.camX, pz - m.camZ) : 0;
  const double reach = t.real >= 0 && gq::cfg().carReach > 0 ? std::max(gq::cfg().carReach, FAR_M * (double)REAL_FAR) : FAR_M * (t.real >= 0 ? (double)REAL_FAR : 1.0); t.far = t.far ? dc > reach - FAR_HYST : dc > reach + FAR_HYST;
  auto done = [&](bool drawn) {
    t.x = v.at.x; t.z = v.at.z; t.heading = v.heading; t.y = v.y;
    return drawn;
  };
  // street-fleet.ts:379 the blob under it, from the carkit's own spec (length, width, height), near or far, within BLOB_M of the camera (gq blobRange)
  if (m.blobs && m.blobs->on() && dc < gq::cfg().blobRange) m.blobs->push(px, pz, poseHeading, t.spec.length, t.spec.width, t.spec.height, groundAt);
  if (t.far) { t.hasLast = false; return done(false); }
  const size_t nw = 6;  // (the most wheels a body has; checked against the pool before the layout is known)
  if (t.real < 0 && m.wheelN + (int)nw > CAP_WHEELS) { m.wheelCapHits++; return done(false); }
  if (t.real < 0) {
    if (!t.shape) t.shape = m.shapeFor(t);
    if (!t.shape) return done(false);   // its body is still on the worker
    if (t.shape->n >= CAP_SHAPE) { m.shapeCapHits++; return done(false); }
  }
  const ck::CarLayout& L = t.real >= 0 ? m.real.body[t.real].L : t.shape->layout;

  // ---- the pose (street-fleet.ts:350) ----
  ck::Pose pose;
  std::vector<double> drops;
  if (v.y) {
    // on a raised edge (a bridge deck, a ramp) the deck's own grade, from the heights the sim gives it frame to frame, smoothed (street-fleet.ts:359)
    if (v.slope) t.grade = *v.slope; else if (t.y && ds > 0.05) t.grade += (std::max(-0.2, std::min(0.2, (*v.y - *t.y) / ds)) - t.grade) * std::min(1.0, dt * 4);
    pose = ck::slopePose(px, *v.y, pz, poseHeading, t.grade);
    drops.assign(L.wheels.size(), 0.0);
    t.hasLast = false;
  } else if (t.real >= 0 && ((gq::cfg().carThin > 0 && dc >= gq::cfg().carThin) || dc >= POSE_THIN)) {   // a thin body far off: the ground under its two ends says enough
    const double c = std::cos(poseHeading), s = std::sin(poseHeading), h = L.wheelbase / 2, a = groundAt(px + s * h, pz + c * h), b = groundAt(px - s * h, pz - c * h); pose = ck::slopePose(px, (a + b) / 2, pz, poseHeading, (a - b) / (2 * h)); t.hasLast = false;
  } else {
    // on the ground, but hardly rolled, and on the street's own profile (street-fleet.ts:366-410)
    const ck::HeightFn ground = ck::carGround(px, pz, poseHeading, t.spec.length, v.level, v.slope, groundAt);   // carkit/car_ground.hpp
    // carkit Car.place with dt: groundPose, eased by PoseSmoother (tau POSE_TAU), the wheels dropped from where the body IS
    ck::GroundPose g = ck::groundPose(L, px, pz, poseHeading, ground);
    if (t.hasLast && dt > 0) {
      ck::Pose e = t.last; ck::easePose(e, g, dt, (v.at.x - t.x) * std::sin(poseHeading) + (v.at.z - t.z) * std::cos(poseHeading)); g.y = e.y; g.pitch = e.pitch; g.roll = e.roll;   // carkit/car_ground.hpp
      g.drops = ck::wheelDrops(L, g, ground);
    }
    t.last = g; t.hasLast = true;
    pose = g; drops = g.drops;
    t.grade = 0;
  }
  if (static const char* fl = std::getenv("GP_FLOAT"); fl) {   // (test aid) cars that stand off the ground (deck: their street is raised there), each every 60 frames
    static std::map<long, double> said; const double gy = groundAt(px, pz), now = (double)m.frame; if (std::fabs(pose.y - gy) > 0.7 && (!said.count((long)v.id) || now - said[(long)v.id] > 60)) { said[(long)v.id] = now;
      std::fprintf(stderr, "FLOAT car %ld %s edge %.0f s %.1f at %.1f %.1f y %.2f ground %.2f level %.2f deck %.2f pitch %.2f speed %.1f lane %.1f\n", (long)v.id, v.inBox ? "turning" : "driving", (double)v.edgeId, v.s, px, pz, pose.y, gy, v.level ? *v.level : NAN, v.y ? *v.y : NAN, pose.pitch, v.speed, v.lane); }
  }
  // the front wheels follow the path's curvature (street-fleet.ts:411), the wheels turn (carkit Car.drive)
  if (ds > 0.05) {
    const double dh = wrapPi(v.heading - t.heading);
    t.steer += (ck::steerForCurvature(L, dh / ds) - t.steer) * std::min(1.0, dt * 6);
  }
  t.spin = std::fmod(t.spin + v.speed * dt / L.wheels[0].radius, PI * 2);
  // light state (street-fleet.ts:421-428)
  const geo::sim::Turn* turn = v.inBox ? &v.inBox->turn : (v.next && (v.waiting || v.speed < 4)) ? &v.next->turn : nullptr;
  const int ind = turn && *turn == geo::sim::Turn::Left ? 1 : turn && *turn == geo::sim::Turn::Right ? 2 : 0;
  int bits = (v.waiting ? 1 : 0) + ind * 2 + (lightsOn() ? 8 : 0) + (t.beacon ? 32 : 0) + (t.sign ? 64 : 0);
  const float w = (float)(std::floor(t.bands * 100 + 0.5) + t.phase);

  // ---- the instances: the body (Ry * Rx * Rz = Babylon's RotationYawPitchRoll), then each wheel (fleet.ts:321) ----
  const Basis B = Basis(Vector3(0, 1, 0), (float)pose.yaw) * Basis(Vector3(1, 0, 0), (float)pose.pitch) * Basis(Vector3(0, 0, 1), (float)pose.roll);
  const Transform3D body(B, Vector3((float)pose.x, (float)pose.y, (float)pose.z));
  // who is in it: a driver always, now and then somebody beside or behind (the car's own number says)
  { const double a = (hashId((int)v.id + 7001) % 1000) / 1000.0; bits += 128 + (a < BESIDE ? 256 : 0) + (a > 1 - BEHIND ? 512 : 0); }
  if (t.real >= 0) m.real.put(t.real, dc, body, packRgb(t.paint), t.steer, t.spin, bits, t.real >= NREAL ? packTwo(t.real == NREAL + geo::vans::STEPVAN ? t.paint : t.paint2) : t.real == CITYBUS ? (m.paris ? 2 : 1) : t.kit == NREAL + geo::vans::KIT_POLICE ? 3 : 0, t.phase, t.trade, wearOf(t.phase, packRgb(t.paint), t.real, t.kit >= 0 || t.real >= AMBULANCE, m.paris));
  if (t.real < 0 && t.shape) { const double H = L.max[1]; const bool cab = H > 1.75; bits += 1024 * std::clamp((int)std::lround((L.frontAxleZ - (cab ? 0.35 : 1.05) + 1) / 0.05), 0, 127) + 131072 * std::clamp((int)std::lround((std::min(H - 0.25, cab ? 1.55 : 1.18) - 0.9) / 0.05), 0, 63);   // (where the driver's head is)
    Impl::Shape& sh = *t.shape; putXf(sh.buf.ptrw() + (int64_t)sh.n * 16, body, packRgb(t.paint), packRgb(t.paint2), (float)bits, w); sh.n++; }
  if (t.kit >= 0) m.real.put(t.kit, dc, m.real.onRoof(t.real, body), packRgb(t.sign ? (m.paris ? ck::Rgb{0.15, 0.85, 0.30} : ck::Rgb{1.0, 0.93, 0.70}) : (m.paris ? ck::Rgb{0.90, 0.12, 0.10} : ck::Rgb{0.62, 0.60, 0.52})), 0, 0, bits, 0, t.phase);   // (free or taken, by its sign)
  double steerL, steerR; ackermann(L, t.steer, steerL, steerR);
  float* wd = m.wheelBuf.ptrw();
  if (t.real < 0) for (size_t k = 0; k < L.wheels.size() && m.wheelN < CAP_WHEELS; k++) {
    const ck::WheelSlot& ws = L.wheels[k];
    const double st = ws.steers ? (ws.side < 0 ? steerL : steerR) : 0;
    const Basis wb = Basis(Vector3(0, 1, 0), (float)(st + (ws.side < 0 ? PI : 0))) * Basis(Vector3(1, 0, 0), (float)(ws.side < 0 ? -t.spin : t.spin))
                     * Basis::from_scale(Vector3((float)ws.width, (float)ws.radius, (float)ws.radius));
    const Transform3D wl(wb, Vector3((float)ws.x, (float)(ws.y - (k < drops.size() ? drops[k] : 0)), (float)ws.z));
    putXf(wd + (int64_t)m.wheelN * 16, body * wl, 0, 0, 0, 0);
    m.wheelN++;
  }
  { const bool lt = t.spec.text && !t.spec.text->empty(); const double d = std::hypot(pose.x - m.camX, pose.z - m.camZ);
    if (!m.haveNear || (lt && !m.nearLetters) || (lt == m.nearLetters && d < m.nearD)) { m.haveNear = true; m.nearLetters = lt; m.nearD = d; m.nearX = pose.x; m.nearY = pose.y; m.nearZ = pose.z; m.nearH = pose.yaw;
      if (static const bool say = std::getenv("GP_CARCAM") != nullptr; say) { static double last = -9; const double now = Time::get_singleton()->get_ticks_msec() / 1000.0; if (now - last > 2) { last = now; std::fprintf(stderr, "CARCAM id %d %s body %d trade %d bits %d far %.0f at %.0f,%.1f,%.0f sides %d\n", (int)v.id, t.spec.text ? t.spec.text->c_str() : "-", t.real, t.trade, bits & 127, d, pose.x, pose.y, pose.z, (int)m.real.sidesTex.is_valid()); } } } }
  m.nearN++;
  return done(true);
}

void CarFleet::parkTile(long tile, const std::vector<geo::Stall>& stalls) {
  Impl& m = *I;
  auto& v = m.parked[tile];
  v.clear();
  for (const geo::Stall& s : stalls) { if (!s.occupied) continue; v.emplace_back(); m.makeParked(v.back(), s); }
}
void CarFleet::unparkTile(long tile) { I->parked.erase(tile); }
std::vector<geo::Stall> CarFleet::parkedNear(double x, double z, double r) const {
  // city.ts:2260 the tiles in the TS's order (dz outer, dx inner: the traffic's parked Map keeps first-seen order and solidAt answers the first match), each tile's stalls in stallsIn order
  std::vector<std::tuple<long, long, const std::vector<Impl::Parked>*>> tiles;
  for (auto& kv : I->parked) { const long tx = (long)std::floor((kv.first + 50001) / 100003.0); tiles.emplace_back(kv.first - tx * 100003L, tx, &kv.second); }
  std::sort(tiles.begin(), tiles.end(), [](const auto& a, const auto& b) { return std::get<0>(a) != std::get<0>(b) ? std::get<0>(a) < std::get<0>(b) : std::get<1>(a) < std::get<1>(b); });
  std::vector<geo::Stall> out;
  for (auto& t : tiles) for (const Impl::Parked& p : *std::get<2>(t)) if (std::hypot(p.st.x - x, p.st.z - z) < r) out.push_back(p.st);
  return out;
}
int CarFleet::parkedNow() const { return I->parkedNowN; }
int CarFleet::parkedTotal() const { int n = 0; for (auto& kv : I->parked) n += (int)kv.second.size(); return n; }

void CarFleet::setBlobs(bp::Pool* p) { I->blobs = p; }

void CarFleet::drawParked(const ck::HeightFn& groundAt, double focusX, double focusZ) {
  Impl& m = *I;
  m.parkedNowN = 0;
  // life.ts:510 a blob under every parked car within BLOB_M of the focus (4.6 by 1.9, 1.5 tall: the TS lays one size for all)
  if (m.blobs && m.blobs->on()) {
    const double B = gq::cfg().blobRange;
    for (auto& kv : m.parked) for (const Impl::Parked& p : kv.second) if (!p.st.works && std::hypot(p.st.x - focusX, p.st.z - focusZ) < B) m.blobs->push(p.st.x, p.st.z, p.st.heading, 4.6, 1.9, 1.5, groundAt);
  }
  if (!m.haveCam) return;
  const double R = gq::cfg().parkedRange, R2 = R * R;
  for (auto& kv : m.parked) for (Impl::Parked& p : kv.second) {
    const double dx = p.st.x - m.camX, dz = p.st.z - m.camZ;
    if (dx * dx + dz * dz > R2 || p.st.works) continue;   // (works: geo/works.hpp stand there, no car)
    if (p.real >= 0) {
      if (!m.real.up) { if (!m.real.on()) p.real = -1; continue; }
      if (!p.placed) m.placeParked(p, groundAt);
      if (static const bool log = std::getenv("GP_CARLOG") != nullptr; log && dx * dx + dz * dz < 14400) { static std::unordered_set<const void*> told; if (told.insert(&p).second) std::fprintf(stderr, "PARKED x=%.1f z=%.1f heading %.0f body %d wear %d\n", p.st.x, p.st.z, p.st.heading * 57.29578, p.real, wearOf(p.phase, p.packedPaint, p.real, p.real >= AMBULANCE, m.paris) / 2 % 64); }
      m.real.put(p.real, std::sqrt(dx * dx + dz * dz), p.body, p.packedPaint, 0, p.phase * 6, 0, 0, p.phase, -1, wearOf(p.phase, p.packedPaint, p.real, p.real >= AMBULANCE, m.paris)); m.parkedNowN++; continue;
    }
    if (!p.shape) { p.shape = m.shapeFor(p.key, p.spec); if (!p.shape) continue; }   // its body is still on the worker
    Impl::Shape& sh = *p.shape;
    if (sh.n >= CAP_SHAPE) { m.shapeCapHits++; continue; }
    if (m.wheelN + (int)p.shape->layout.wheels.size() > CAP_WHEELS) { m.wheelCapHits++; continue; }
    if (!p.placed) m.placeParked(p, groundAt);
    putXf(sh.buf.ptrw() + (int64_t)sh.n * 16, p.body, p.packedPaint, p.packedPaint, 0, 0);
    sh.n++;
    float* wd = m.wheelBuf.ptrw();
    for (const Transform3D& w : p.wheels) { putXf(wd + (int64_t)m.wheelN * 16, w, 0, 0, 0, 0); m.wheelN++; }
    m.parkedNowN++;
  }
}

void CarFleet::end() {
  Impl& m = *I;
  for (auto& kv : m.shapes) {
    Impl::Shape& s = *kv.second;
    if (s.n > 0 || s.lastN > 0) {
      s.mm->set_buffer(s.buf);
      s.mm->set_visible_instance_count(s.n);
      s.node->set_visible(s.n > 0);
    }
    s.lastN = s.n;
  }
  m.wheelFlush(); m.real.end();
  m.nearMax = std::max(m.nearMax, m.nearN);
  m.wheelsMax = std::max(m.wheelsMax, m.wheelN);
  for (auto it = m.tracks.begin(); it != m.tracks.end();) {  // gone from the traffic: gone from the street (street-fleet.ts:442)
    if (it->second.seen != m.frame) it = m.tracks.erase(it); else ++it;
  }
}

}  // namespace cityport
