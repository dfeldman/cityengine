#include "tune.hpp"
#include "engine/trace.hpp"
#include "sky_port.h"
#include "quality.h"
#include <algorithm>
#include <cstdlib>
#include <ctime>
#include <godot_cpp/classes/box_mesh.hpp>
#include <godot_cpp/classes/camera3d.hpp>
#include <godot_cpp/classes/os.hpp>
#include <godot_cpp/classes/resource_loader.hpp>
#include <godot_cpp/classes/shader.hpp>
#include <godot_cpp/classes/viewport.hpp>
#include <godot_cpp/classes/world_environment.hpp>
#include <godot_cpp/classes/canvas_layer.hpp>
#include <godot_cpp/classes/color_rect.hpp>
#include <godot_cpp/classes/rendering_server.hpp>
#include <godot_cpp/variant/utility_functions.hpp>
#include "look_port.h"
#include "light_port.h"

using namespace godot;
using namespace geo::daylight;

namespace {
// ---- tunables (the Godot-lit things only: cars, people, GLB trees; every ported shader lights itself) ----
TUNE(float, AMBIENT_SKY_MIX, 0.70f);      // ambient = mix(groundColour, skyColour, this): the hemispheric light the TS shaders average to
TUNE(float, AMBIENT_ENERGY, 1.0f);
TUNE(float, SUN_ENERGY, 1.0f);            // x the largest component of sunColour (the colour is normalised into 0..1)
// Sun shadow map (a Godot-side addition: web Medium has NONE, its shadows are baked multiply polygons, shadows.ts). Mobile-sized.
TUNE(int, SHADOW_SPLITS, 2);            // PSSM 2 splits
TUNE(float, SHADOW_MAX_DIST, 140.0f);     // m: the street the rider is in
TUNE(float, SHADOW_SPLIT1, 0.30f);
TUNE(float, SHADOW_BIAS, 0.05f); TUNE(float, SHADOW_NORMAL_BIAS, 1.2f); TUNE(float, SHADOW_BLUR, 1.0f);
TUNE(int, SHADOW_ATLAS, 2048);
// grade.ts: GRADE (with AO) and GRADE_NO_AO (exposure, saturation, contrast), FILM strengths; GRADE_LAYER sits under the Hud (layer 1)
constexpr float GRADE_AO[3] = {1, 1.04f, 1.03f}, GRADE_NO_AO[3] = {1, 1.04f, 1.03f};
TUNE(float, FILM_VIBRANCE, 0.05f); TUNE(float, FILM_CURVE, 0.38f); TUNE(float, FILM_SPLIT, 0.0f); TUNE(float, FILM_VIGNETTE, 0.12f); TUNE(float, FILM_GRAIN, 0.012f);
TUNE(int, GRADE_LAYER, 0);
// grade.ts:43 FRAGMENT, as written (vUV = SCREEN_UV, gl_FragCoord = FRAGCOORD, time = TIME)
const char* GRADE_SHADER = R"(shader_type canvas_item;
render_mode unshaded;
uniform sampler2D screenTex : hint_screen_texture, filter_nearest;
uniform float exposure = 1.0;
uniform float saturation = 1.0;
uniform float contrast = 1.0;
uniform float vibrance = 0.0;
uniform float curve = 0.0;
uniform float split = 0.0;
uniform float vignette = 0.0;
uniform float grain = 0.0;
float hash(vec2 p) { vec3 q = fract(vec3(p.xyx) * 0.1031); q += dot(q, q.yzx + 33.33); return fract((q.x + q.y) * q.z); }
void fragment() {
  vec3 c = textureLod(screenTex, SCREEN_UV, 0.0).rgb * exposure;
  float l = dot(c, vec3(0.2126, 0.7152, 0.0722));
  c = mix(vec3(l), c, saturation);
  c = (c - 0.5) * contrast + 0.5;
  if (vibrance > 0.0) {
    float mx = max(c.r, max(c.g, c.b)), mn = min(c.r, min(c.g, c.b));
    float lv = dot(c, vec3(0.2126, 0.7152, 0.0722));
    c = mix(vec3(lv), c, 1.0 + vibrance * (1.0 - clamp((mx - mn) * 2.2, 0.0, 1.0)));
  }
  if (curve > 0.0) {
    float lc = clamp(dot(c, vec3(0.2126, 0.7152, 0.0722)), 0.0, 1.0);
    float ls = lc * lc * (3.0 - 2.0 * lc);
    ls = mix(ls, lc, 1.0 - smoothstep(0.0, 0.22, lc));
    c *= mix(1.0, ls / max(lc, 1e-3), curve);
  }
  if (split > 0.0) {
    float ln = clamp(dot(c, vec3(0.2126, 0.7152, 0.0722)), 0.0, 1.0);
    vec3 cool = vec3(-0.018, -0.004, 0.030), warm = vec3(0.028, 0.012, -0.022);
    c += split * mix(cool * (1.0 - ln), warm * ln, smoothstep(0.25, 0.75, ln));
  }
  vec3 over = max(c - 0.85, 0.0);
  c = min(c, 0.85) + over / (1.0 + over * 4.0);
  if (vignette > 0.0) {
    float aspect = SCREEN_PIXEL_SIZE.y / SCREEN_PIXEL_SIZE.x;
    vec2 v = (SCREEN_UV - 0.5) * vec2(aspect, 1.0) / sqrt(aspect * aspect + 1.0) * 2.0;
    c *= 1.0 - vignette * smoothstep(0.35, 1.05, dot(v, v));
  }
  if (grain > 0.0) {
    float g = hash(FRAGCOORD.xy + fract(TIME) * 917.0) + hash(FRAGCOORD.yx * 1.37 + fract(TIME * 1.7) * 571.0) - 1.0;
    c += g * grain * (0.35 + 0.65 * (1.0 - abs(dot(c, vec3(0.333)) * 2.0 - 1.0)));
  }
  COLOR = vec4(clamp(c, 0.0, 1.0), 1.0);
}
)";
bool envOn(const char* k, bool dflt) {
  String v = OS::get_singleton()->get_environment(k);
  if (v.is_empty()) return dflt;
  return !(v == "0" || v == "false");
}
TimeOfDay hourOf(const String& s) { return s == "dawn" ? TimeOfDay::dawn : s == "dusk" ? TimeOfDay::dusk : s == "night" ? TimeOfDay::night : TimeOfDay::day; }
Weather weatherOf(const String& s) { return s == "overcast" ? Weather::overcast : s == "rain" || s == "drizzle" ? Weather::rain : s == "downpour" ? Weather::downpour : Weather::clear; }
// the day's clouds, by the date: San Francisco has its fog bank, Paris more broken cloud. GP_SKY=fair|broken|cirrus|haze|fog asks for one (engine/src/trace.inl skyKind)
void skyOfDay(const std::string& city) {
  static bool mine = false; if (std::getenv("GP_SKY") && !mine) return; mine = true; static const char* const SF[] = {"fair", "fog", "cirrus", "fair", "fog", "haze", "broken"}; static const char* const PARIS[] = {"broken", "fair", "cirrus", "broken", "haze", "fair", "cirrus"};
  const size_t day = (size_t)(std::time(nullptr) / 86400); const char* k = (city.rfind("san", 0) == 0 || city.rfind("sf", 0) == 0 ? SF : PARIS)[(day * 5 + day / 7) % 7];
#ifdef _WIN32
  _putenv_s("GP_SKY", k);
#else
  setenv("GP_SKY", k, 1);
#endif
}
Color toColor(const V3& v) { return Color((float)v.x, (float)v.y, (float)v.z); }  // display-space; Godot linearises light/env colours itself
}  // namespace

void SkyPort::_bind_methods() {
  ClassDB::bind_method(D_METHOD("set_city", "v"), &SkyPort::set_city);
  ClassDB::bind_method(D_METHOD("get_city"), &SkyPort::get_city);
  ClassDB::bind_method(D_METHOD("build"), &SkyPort::build);
  ClassDB::bind_method(D_METHOD("get_shadows"), &SkyPort::get_shadows);
  ADD_PROPERTY(PropertyInfo(Variant::STRING, "city"), "set_city", "get_city");
}

void SkyPort::build() {
  if (built) return;
  built = true;
  const String hour = OS::get_singleton()->get_environment("GP_TIME"), wx = OS::get_singleton()->get_environment("GP_WEATHER");
  skyOfDay(std::string(city.utf8().get_data()));
  lk::state() = ride(std::string(city.utf8().get_data()), hourOf(hour), weatherOf(wx), envOn("GP_FOG", true));
  const State& s = lk::state();
  const Dome d = geo::daylight::dome(s); lk::setLight(s, hour.utf8().get_data(), gq::cfg().fogMul);

  // the dome: a box centred on the camera (sky.ts SKY_RADIUS), the sky shader pins it to the far plane. `flip` is the TS frame's one z flip (bjs-common.gdshaderinc).
  flip = memnew(Node3D); flip->set_name("skyflip"); flip->set_scale(Vector3(1, 1, -1)); add_child(flip);
  domeNode = memnew(MeshInstance3D); domeNode->set_name("dome");
  Ref<BoxMesh> bm; bm.instantiate(); bm->set_size(Vector3(1, 1, 1));
  domeNode->set_mesh(bm);
  domeNode->set_scale(Vector3(1, 1, 1) * (float)SKY_RADIUS);
  domeNode->set_custom_aabb(AABB(Vector3(-1, -1, -1) * 1e4f, Vector3(2, 2, 2) * 1e4f));
  domeNode->set_cast_shadows_setting(GeometryInstance3D::SHADOW_CASTING_SETTING_OFF);
  mat.instantiate();
  mat->set_shader(ResourceLoader::get_singleton()->load("res://shaders/port/sky.gdshader"));
  mat->set_shader_parameter("zenith", lk::v3(d.zenith));
  mat->set_shader_parameter("horizon", lk::v3(d.horizon));
  mat->set_shader_parameter("sunDir", lk::v3(d.sunDir));
  mat->set_shader_parameter("sunColour", lk::v3(d.sunColour));
  mat->set_shader_parameter("night", (float)d.night);
  mat->set_shader_parameter("time", 0.0f);
  mat->set_shader_parameter("cover", (float)d.cover);
  mat->set_shader_parameter("shade", lk::v3(d.shade));
  domeNode->set_surface_override_material(0, mat);
  flip->add_child(domeNode);
  if (envOn("GP_NOSKY", false)) domeNode->set_visible(false);  // A/B for the dome's GPU cost

  // the sun: TS direction (z north-positive) -> Godot (z negated); a light shines down its own -Z
  sun = memnew(DirectionalLight3D); sun->set_name("Sun");
  const Vector3 dir((float)s.d.sun.x, (float)s.d.sun.y, -(float)s.d.sun.z);
  sun->set_basis(Basis::looking_at(dir.normalized(), Vector3(0, 1, 0)));
  const float mx = (float)std::fmax(s.d.sunColour.x, std::fmax(s.d.sunColour.y, s.d.sunColour.z));
  sun->set_color(Color((float)s.d.sunColour.x / mx, (float)s.d.sunColour.y / mx, (float)s.d.sunColour.z / mx));
  sun->set_param(Light3D::PARAM_ENERGY, SUN_ENERGY * mx);
  shadows_on = envOn("GP_SHADOWS", false) && !envOn("GP_NOSHADOWS", false);
  if (shadows_on) {
    sun->set_shadow(true);
    sun->set_shadow_mode(DirectionalLight3D::SHADOW_PARALLEL_2_SPLITS);
    sun->set_param(Light3D::PARAM_SHADOW_MAX_DISTANCE, SHADOW_MAX_DIST);
    sun->set_param(Light3D::PARAM_SHADOW_SPLIT_1_OFFSET, SHADOW_SPLIT1);
    sun->set_param(Light3D::PARAM_SHADOW_BIAS, SHADOW_BIAS);
    sun->set_param(Light3D::PARAM_SHADOW_NORMAL_BIAS, SHADOW_NORMAL_BIAS);
    sun->set_param(Light3D::PARAM_SHADOW_BLUR, SHADOW_BLUR);
    RenderingServer::get_singleton()->directional_shadow_atlas_set_size(SHADOW_ATLAS, true);
  }
  add_child(sun);

  // ambient + fog + clear colour (scene.clearColor = fogColour, game.ts:603; scene.fogDensity = DAYLIGHT.fogDensity * PBR_FOG, :613 -- for Godot-lit meshes)
  env.instantiate();
  env->set_background(Environment::BG_COLOR);
  env->set_bg_color(toColor(s.d.fogColour));
  env->set_ambient_source(Environment::AMBIENT_SOURCE_COLOR);  // not SKY: it made the walls black (main.tscn history)
  const V3 g = s.d.groundColour, k = s.d.skyColour;
  env->set_ambient_light_color(Color((float)(g.x + (k.x - g.x) * AMBIENT_SKY_MIX), (float)(g.y + (k.y - g.y) * AMBIENT_SKY_MIX), (float)(g.z + (k.z - g.z) * AMBIENT_SKY_MIX)));
  env->set_ambient_light_energy(AMBIENT_ENERGY);
  env->set_fog_enabled(s.d.fogDensity > 0);
  env->set_fog_light_color(toColor(s.d.fogColour));
  env->set_fog_density((float)(pbrFogDensity(s) * gq::cfg().fogMul));
  env->set_fog_sun_scatter(0.0f);
  night = d.night; post();
  if (const char* ex = std::getenv("GP_EXPOSURE")) {  // (test aid) linear tonemap at this exposure: dims the frame so HDR (>1) emitters can be told from clipped ones
    env->set_tonemapper(Environment::TONE_MAPPER_LINEAR); env->set_tonemap_exposure((float)std::atof(ex));
  }
  WorldEnvironment* we = memnew(WorldEnvironment); we->set_name("WorldEnvironment"); we->set_environment(env); add_child(we);
  UtilityFunctions::print("SKY city=", city, " hour=", hour.is_empty() ? String("day") : hour, " weather=", wx.is_empty() ? String("clear") : wx, " sun=(", s.d.sun.x, ",", s.d.sun.y, ",", s.d.sun.z, ") fog=", s.d.fogDensity, " cover=", d.cover, " shadows=", shadows_on);
}

/** the glow and the grade, as gq::cfg() has them now: at the start, and again when a setting changes */
void SkyPort::post() {
  if (env.is_null()) return;
  // post: bloom on the bright things only. Colours are tuned in display space and left alone (no tonemap curve); glow reads the linear HDR buffer, so only emitters that
  // end above the threshold bloom: night lamps (additive pools), lit windows (room*1.1), lit signs (x1.25), headlamps. Day threshold sits above the brightest daytime
  // albedo; at night the whole scene is dark so the threshold drops towards the lit windows' level.
  const gq::Cfg& q = gq::cfg(); env->set_glow_enabled(q.glow != 0);
  { eng::TraceOpts& t = eng::traceOpts(); constexpr double RAY_NEAR = 30; constexpr int RAY_NEAR_STEPS = 40; t.shadows = q.rayFar ? q.rayShadows : std::min(q.rayShadows, 2); t.shadowPx = q.rayShadowPx; t.mirrors = q.rayMirrors; t.mirrorReach = q.rayMirrorFar ? q.rayMirrorReach : std::min(q.rayMirrorReach, RAY_NEAR); t.mirrorSteps = q.rayMirrorFar ? q.rayMirrorSteps : std::min(q.rayMirrorSteps, RAY_NEAR_STEPS); t.probes = q.rayBounce != 0; t.scans = q.rayScans != 0; t.scanPx = q.rayScanPx; t.lamps = q.rayLamps != 0; t.lampsMost = q.rayLamps > 1 ? q.rayLamps : 1000; t.lean = q.rayLean != 0; t.glass = q.rayGlass; t.skyPx = q.raySkyPx; t.grass = q.grass < 2 ? 1 : q.grassNear == 0 ? 1 : 2; }
  if (q.glow) {
    for (int i = 0; i < 7; i++) env->set_glow_level(i, (q.glowLevels >> i) & 1 ? 1.0f : 0.0f);
    env->set_glow_normalized(true);
    env->set_glow_intensity((float)q.glowIntensity);
    env->set_glow_strength((float)q.glowStrength);
    env->set_glow_bloom((float)q.glowBloom);
    env->set_glow_blend_mode(Environment::GLOW_BLEND_MODE_SCREEN);
    env->set_glow_hdr_bleed_threshold((float)(q.glowThreshold + (q.glowThresholdNight - q.glowThreshold) * std::clamp(night, 0.0, 1.0)));
    env->set_glow_hdr_bleed_scale((float)q.glowRamp);
  }
  // grade.ts colourGrade (game.ts:3497 postStack): the TS picture's last pass, in display space after every shader and the bloom. A canvas
  // pass under the HUD reads the finished (sRGB) 3D frame, so the arithmetic is the TS fragment's as written. Without it lawns at night
  // came out ~3x too bright and grey-gold paving stayed grey where the web's saturation + vibrance + warm split turn it tan (2026-12-19).
  if (grade) grade->set_visible(q.grade > 0);
  if (q.grade > 0) {
    const bool ao = q.grade > 1;
    if (gm.is_null()) { Ref<Shader> gs; gs.instantiate(); gs->set_code(String(GRADE_SHADER)); gm.instantiate(); gm->set_shader(gs); }
    gm->set_shader_parameter("exposure", 1.0f);   // grade.ts:23 GRADE / :29 GRADE_NO_AO
    gm->set_shader_parameter("saturation", ao ? GRADE_AO[1] : GRADE_NO_AO[1]);
    gm->set_shader_parameter("contrast", ao ? GRADE_AO[2] : GRADE_NO_AO[2]);
    gm->set_shader_parameter("vibrance", q.film ? FILM_VIBRANCE : 0.0f);       // grade.ts:39 FILM
    gm->set_shader_parameter("curve", 0.0f);
    gm->set_shader_parameter("split", q.film ? FILM_SPLIT : 0.0f);
    gm->set_shader_parameter("vignette", q.vignette ? FILM_VIGNETTE : 0.0f);
    gm->set_shader_parameter("grain", q.grain ? FILM_GRAIN : 0.0f);
    if (!grade) {
      CanvasLayer* gl = memnew(CanvasLayer); gl->set_name("Grade"); gl->set_layer(GRADE_LAYER);
      ColorRect* gr = memnew(ColorRect); gr->set_name("GradeRect");
      gr->set_anchors_preset(Control::PRESET_FULL_RECT); gr->set_mouse_filter(Control::MOUSE_FILTER_IGNORE); gr->set_material(gm);
      gl->add_child(gr); add_child(gl); grade = gr;
    }
  }
}

void SkyPort::_process(double delta) {
  if (!built) return;
  t += delta;
  mat->set_shader_parameter("time", (float)t);  // sky.ts:323 domeMat time = the real seconds since the sky was made
  Viewport* vp = get_viewport();
  Camera3D* cam = vp ? vp->get_camera_3d() : nullptr;
  if (cam) flip->set_global_position(cam->get_global_position());  // infiniteDistance: the dome rides with the camera
}
