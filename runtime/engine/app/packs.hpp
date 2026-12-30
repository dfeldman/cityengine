#pragma once
// app/packs.hpp — the data packs (runtime/ASSETS.md; packs.gd in the Godot build): index.json -> the wanted packs after what they require -> user://packs/<id>.zip.part
// -> size and sha256 checked -> renamed to <id>.zip. An installed pack is replaced only by a verified one. Main thread; the bytes arrive on another.
// The browser reads loose files over HTTP and has no packs: there a download fails with those words.
#include <string>
#include <vector>
namespace app::packs {
extern const char* const INDEX_URL;        // --pack-index= wins
std::string dir();                         // user://packs
std::vector<std::string> installed();      // zip files, shared first, then basic, then advanced: the order to mount them in
std::string installedText();               // "id version, ..."
bool haveCity(const std::string& city);    // that city's basic pack is installed
void download(const std::string& indexUrl, const std::vector<std::string>& ids);   // an id, or "city:<city>" for its basic pack
bool busy(); void step();                  // step: once a frame while busy
bool ok(); std::string message();          // after busy: the outcome; while busy: the progress
}
