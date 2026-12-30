// datafs (base/datafs.hpp, runtime/ASSETS.md): a pack built by tools/build-packs.py from real repo files reads back
// byte-equal through the mount table, deflated and stored entries alike; packs win over loose files, newest first;
// with the disk fallback off, only pack entries are readable. Run from the repo root (check.sh does).
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "datafs.hpp"

static int fails = 0, checks = 0;
static void expect(bool ok, const std::string& what) { checks++; if (!ok) { fails++; std::printf("FAIL %s\n", what.c_str()); } }
static std::string disk(const std::string& p) { std::ifstream f(p, std::ios::binary); std::stringstream s; s << f.rdbuf(); return s.str(); }

int main() {
  const std::string dir = "runtime/build/datafs-test";
  std::system(("mkdir -p " + dir).c_str());
  const std::vector<std::string> files = {
    "public/cities/cite-mini/v3/index.json",  // JSON: deflated
    "public/roads/grass.png",                 // PNG: stored
    "runtime/assets/flags/atlas.png",
  };
  std::string listed;
  for (auto& f : files) listed += f + "\n";
  { std::ofstream l(dir + "/list.txt"); l << listed << "GP_FILE public/cities/cite-mini/v3/1_0.json disk 1\n"; }
  const int rc = std::system(("python3 runtime/tools/build-packs.py pack --id t-basic --kind basic --city cite-mini --name T"
                              " --list " + dir + "/list.txt --out " + dir + " > " + dir + "/build.log 2>&1").c_str());
  expect(rc == 0, "build-packs ran");
  { std::ofstream l(dir + "/over.txt"); l << "public/cities/cite-mini/v3/index.json\n"; }
  std::system(("python3 runtime/tools/build-packs.py pack --id t-adv --kind advanced --city cite-mini --name T"
               " --list " + dir + "/over.txt --out " + dir + " >> " + dir + "/build.log 2>&1").c_str());

  using namespace geo::datafs;
  char cwd[4096]; const std::string root = getcwd(cwd, sizeof cwd) ? cwd : ".";
  setRoot(root);
  std::string err;
  expect(mount(dir + "/t-basic.zip", err) == "t-basic", "mount basic: " + err);
  expect(mount(dir + "/t-adv.zip", err) == "t-adv", "mount advanced: " + err);
  expect(mounted().size() == 2 && mounted()[0] == "t-adv", "newest mounted first");

  std::vector<std::string> all = files; all.push_back("public/cities/cite-mini/v3/1_0.json");
  for (auto& f : all) {
    std::string a, b;
    expect(read(root + "/" + f, a), "read absolute " + f);
    expect(read(f, b), "read relative " + f);
    expect(a == disk(f) && b == a, "byte-equal " + f);
  }
  setDiskFallback(false);
  std::string s;
  expect(read("public/roads/grass.png", s) && s == disk("public/roads/grass.png"), "pack-only read");
  expect(!read("public/roads/does-not-exist.png", s), "missing stays missing");
  expect(!exists("README.md") && exists("public/roads/grass.png"), "exists follows the packs when the disk is off");
  setDiskFallback(true);
  expect(exists("runtime/data/buildings/styles.json"), "disk fallback back on");

  // paths: ".." collapsed, kit paths keyed under kits/ (ASSETS.md)
  expect(normalize("a/b/../c") == "a/c" && normalize("/x/./y/../z") == "/x/z" && normalize("p/q") == "p/q", "normalize");
  { std::string rel, kd; const bool out = outsideKey(state(), "/Users/dfeldman/avatarkit/public/../src/x.json", rel, kd);
    expect(!out && rel == "kits/avatarkit/src/x.json" && kd == "/Users/dfeldman/avatarkit/src/x.json", "kit alias: " + rel); }
  { std::string rel, kd; expect(outsideKey(state(), "/opt/elsewhere/f.json", rel, kd) && rel == "/opt/elsewhere/f.json", "outside stays outside"); }
  { std::string rel, kd; expect(!outsideKey(state(), root + "/public/a/../b.json", rel, kd) && rel == "public/b.json", "root-relative with .."); }

  // the browser's way: files by the names that a listing gives them, and without one (the development server) by their paths
  unmountAll(); static std::string asked; const auto get = [](const std::string& n, std::string& o) { asked = n; o = "<" + n + ">"; return true; };
  setFetch(get, true); setListing("all", "12 aa.json a/b.json\n7 bb.png a/c d.png\n5 cc.txt a/b/deep.txt\n9 dd.txt a.txt\n"); setListing("tiles", "3 ee.json a/b/1_2.json");
  { Info i; expect(read(root + "/a/b.json", s) && s == "<aa.json>" && read("a/c d.png", s) && asked == "bb.png" && read("a/b/1_2.json", s) && asked == "ee.json" && read("a.txt", s) && asked == "dd.txt", "read by name");
    expect(stat("a/c d.png", i) && i.size == 7 && stat("a/b/1_2.json", i) && i.size == 3, "sizes of the listing"); asked = ""; expect(!read("a/none.json", s) && !exists("a/b") && asked.empty(), "what no listing has is not asked for");
    expect(list("a") == std::vector<std::string>({"b.json", "c d.png"}) && list("a/b") == std::vector<std::string>({"1_2.json", "deep.txt"}) && list("b").empty(), "folders of the listings"); }
  setListing("tiles", ""); expect(!exists("a/b/1_2.json") && exists("a/b/deep.txt"), "a listing goes");
  setFetch(get, false); setListing("all", "12 a/b.json\n7 a/c d.png\n"); { Info i; expect(read("a/c d.png", s) && asked == "a/c d.png" && stat("a/c d.png", i) && i.size == 7 && read("a/new.json", s) && asked == "a/new.json", "by path"); }

  std::printf("datafs: %d checks, %d failed\n", checks, fails);
  return fails ? 1 : 0;
}
