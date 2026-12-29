// app/kits_linux.cpp — a server has no home with the two kits in it: where they are instead
#include <cstdlib>
#include <string>
#include "avatarkit/assets.hpp"
#include "datafs.hpp"
// ENGINE_KITS=<folder with assetkit/ and avatarkit/>: the two kits, which the port looks for in their author's home. Before anything reads a file
static const bool kits = [] {
  const char* e = std::getenv("ENGINE_KITS"); if (!e || !*e) return false; const std::string k = e; setenv("ASSETKIT_DIR", (k + "/assetkit").c_str(), 0); setenv("ASSETKIT", (k + "/assetkit/public").c_str(), 0);
  geo::avatarkit::assetRootRef() = k + "/avatarkit/public/mh/"; geo::avatarkit::mhBaseRef() = k + "/avatarkit/src/body/mhbase.json"; geo::datafs::state().aliases.push_back({k + "/avatarkit", "kits/avatarkit"}); return true;
}();
