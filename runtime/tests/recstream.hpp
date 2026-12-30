// Streams a recorder log (rec.hpp's recLoad keeps every record of a key in memory; the building records are 30 MB of JSON,
// the frontage ones 100+ MB): recEach hands each record of the wanted keys to a callback in file order, one at a time.
#pragma once
#include <functional>
#include <set>
#include "rec.hpp"
#include "old_words.hpp"

namespace geo {

// one pass over the log: fn(key, record) for every record whose "k" is in `keys`
inline void recEach(const std::string& path, const std::set<std::string>& keys, const std::function<void(const std::string&, const Json&)>& fn) {
  std::ifstream f(path);
  std::string line;
  while (std::getline(f, line)) {
    const size_t i = line.find("\"k\":\"");
    if (i == std::string::npos) continue;
    const size_t e = line.find('"', i + 5);
    const std::string k = line.substr(i + 5, e - i - 5);
    if (!keys.count(k)) continue;
    fn(k, Json::parse(oldWords(line)));
  }
}

// hook calls of one record by name prefix: [args, ret] in call order
inline std::vector<std::pair<const Json*, const Json*>> recHooks(const Json& rec, const std::string& name) {
  std::vector<std::pair<const Json*, const Json*>> v;
  for (const Json& h : rec["hooks"].a) if (h[(size_t)0].s == name) v.push_back({&h[(size_t)1], &h[(size_t)2]});
  return v;
}

}  // namespace geo
