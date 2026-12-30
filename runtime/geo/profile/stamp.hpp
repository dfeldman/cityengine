// profile/stamp.hpp — says in the log which files of the post-bake are missing or older than what they are made from:
// without this a missing list is an empty list, and nobody notices. Reads public/cities/<city>/post/stamp.json, written by
// runtime/tools/postbake/stamp.py (its format is described there). One line a file, once for each city.
// Sources are only looked at where they lie: in a developer's tree, not in the packs or the browser.
#pragma once
#include <cstdint>
#include <cstdio>
#include <exception>
#include <set>
#include <string>
#include <vector>
#include <zlib.h>
#include "datafs.hpp"
#include "json.hpp"
#include "post_files.hpp"

namespace geo {
namespace stamp {

inline uint32_t crcOf(const std::string& text) { return (uint32_t)crc32(0, (const Bytef*)text.data(), (uInt)text.size()); }

/** the number of a source as the script counts it: of a file its text, of a folder (path ends in "/") the names in it */
inline bool number(const std::string& root, const std::string& source, uint32_t& out) {
  std::string text;
  const std::string path = root + "/" + source;
  if (source.back() == '/') {
    const std::string kind = ".json";
    for (const std::string& name : datafs::list(path.substr(0, path.size() - 1))) {
      if (name.size() <= kind.size() || name.compare(name.size() - kind.size(), kind.size(), kind) != 0) continue;
      text += (text.empty() ? "" : "\n") + name;
    }
  } else if (!datafs::read(path, text)) {
    return false;
  }
  out = crcOf(text);
  return true;
}

/** the first source that is not as it was; "" = none. A script that is not there says nothing: a copy for riding has none. */
inline std::string changed(const std::string& root, const Json& from) {
  const std::string data = "runtime/data/";
  for (const auto& [source, was] : from.o) {
    uint32_t now = 0;
    const bool there = number(root, source, now);
    if (there ? was.type != Json::Num || now != (uint32_t)was.n : was.type == Json::Num && source.compare(0, data.size(), data) == 0) return source;
  }
  return "";
}

inline std::vector<std::string> faults(const std::string& root, const std::string& city) {
  const std::string post = postfiles::folder(root, city) + "/";
  std::string text;
  if (!datafs::read(post + "stamp.json", text)) return {"stamp.json is missing: the lists of this city may be empty"};
  std::vector<std::string> out;
  try {
    const Json j = Json::parse(text);
    const Json* files = j.find("files");
    if (!files) return {"stamp.json names no files"};
    const bool developer = datafs::exists(root + "/runtime/data/regions/default.json");
    for (const auto& [name, made] : files->o) {
      datafs::Info info;
      const Json *size = made.find("size"), *from = made.find("from");
      if (!datafs::stat(post + name, info)) out.push_back(name + " is missing");
      else if (size && info.size != (uint64_t)size->n) out.push_back(name + " is not the file the post-bake wrote");
      else if (developer && from) {
        const std::string source = changed(root, *from);
        if (!source.empty()) out.push_back(name + " is outdated: " + source + " changed");
      }
    }
  } catch (const std::exception& e) {
    return {std::string("stamp.json does not parse: ") + e.what()};
  }
  return out;
}

/** the lines, once a run for each city (the caller holds the profile's lock) */
inline void report(const std::string& root, const std::string& city) {
  static std::set<std::string> told;
  if (city.empty() || !told.insert(root + "|" + city).second) return;
  for (const std::string& line : faults(root, city))
    std::fprintf(stderr, "[postbake] %s/post/%s (python3 runtime/tools/postbake.py %s)\n", city.c_str(), line.c_str(), city.c_str());
}

}  // namespace stamp
}  // namespace geo
