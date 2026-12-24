#pragma once
// app/sound_bank.hpp — PORT-ONLY (SOUND.md): the banks tools/sound-bank.py packs. A bank stays in memory as packed Ogg (shared 4.7 MB, a city under 2); loops are unpacked as they play.
// Music and voices come in banks of their own (music-<city>.bank, voices-<lang>.bank), read only while their switch is on; a piece of music may name a file of its own, read when it is wanted.
#include "../../geo/datafs.hpp"
#include "../../geo/json.hpp"
#include "sound_mix.hpp"
#include <map>
#include <string>
namespace snd {
struct Row { std::string id, kind, lang, text, area, file, licence, maker; int group = STREET, off = 0, len = 0, ch = 1; float gain = 1, near = 1, sec = 0; bool loop() const { return kind == "loop" || kind == "piece" || kind == "music"; } };
struct Bank {
  std::shared_ptr<const std::string> bytes; std::vector<Row> rows; std::string name, conf; std::map<std::string, std::vector<int>> takes;   // "crow" -> the rows crow.1, crow.2 …
  static std::shared_ptr<Bank> open(std::shared_ptr<const std::string> b, std::string& err) {
    if (!b || b->size() < 12 || b->compare(0, 8, "CRSB0001")) { err = "not a bank"; return nullptr; }
    uint32_t n = 0; std::memcpy(&n, b->data() + 8, 4); if ((size_t)n + 12 > b->size()) { err = "cut short"; return nullptr; }
    auto out = std::make_shared<Bank>(); out->bytes = b; const geo::Json j = geo::Json::parse(b->substr(12, n)); out->name = j["bank"].s; out->conf = j["conf"].s; const size_t base = 12 + n;
    for (const geo::Json& c : j["clips"].a) {
      Row r; r.id = c["id"].s; r.kind = c["kind"].s; r.lang = c["lang"].s; r.text = c["text"].s; r.area = c["area"].s; r.file = c["file"].s; r.licence = c["licence"].s; r.maker = c["maker"].s; r.ch = (int)c["ch"].num(1); r.gain = (float)c["gain"].num(1); r.near = (float)c["near"].num(1); r.sec = (float)c["sec"].num(0);
      for (int g = 0; g < GROUPS; g++) if (c["group"].s == groupName(g)) r.group = g; const size_t off = base + (size_t)c["off"].num(0), len = (size_t)c["len"].num(0); if (off + len > b->size()) { err = "cut short at " + r.id; return nullptr; } r.off = (int)off; r.len = (int)len;
      out->takes[r.id.substr(0, r.id.rfind('.'))].push_back((int)out->rows.size()); out->rows.push_back(std::move(r));
    }
    return out;
  }
  static std::shared_ptr<Bank> read(const std::string& name, std::string& err) { auto b = std::make_shared<std::string>(); if (!geo::datafs::read("public/sound/" + name + ".bank", *b)) { err = "no public/sound/" + name + ".bank"; return nullptr; } return open(b, err); }
  Clip clip(const Row& r) const { Clip c; c.hold = bytes; c.data = (const unsigned char*)bytes->data() + r.off; c.len = r.len; return c; }
};
}  // namespace snd
