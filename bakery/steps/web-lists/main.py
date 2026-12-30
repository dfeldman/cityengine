import job
from declared import WEB, join, rules, stop_at

INDEX = "runtime/build/web/index.txt"   # the list of names that the web version had before: the paths of the step `web` take its place
maps, errors, all, own = job.read("maps", "maps.json"), [], set(), {}
files = rules(join(job.folder("made"), job.folder("rest")), maps, WEB)
for m, _, keys in files.everything(errors):
    for k, (home, _) in keys.items():
        (own.setdefault(m, set()) if home == "city" else all).add(k)
all.discard(INDEX)
start = {m: [k for k in files.start_list(m, errors) if k != INDEX] for m in maps}
errors += [f"{m}: asked for at the start, but in no list: {k}" for m in maps for k in start[m] if k not in all | own[m]]
stop_at(errors)
job.write("web.json", {"all": sorted(all), "maps": {m: {"files": sorted(own[m] - all), "start": start[m]} for m in maps}})
