"""The city profile: default <- region chain <- city, merged once here so that the game reads one file.

Objects merge key by key, everything else (lists too) is replaced. Keys that start with "_" are notes and are dropped.
"""
import glob, json, os

import stamp

PORT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
DATA = os.path.join(PORT, "data")


def read(*parts):
    with open(stamp.source(os.path.join(DATA, *parts)), encoding="utf-8") as f:
        return without_notes(json.load(f))


def without_notes(o):
    if isinstance(o, dict):
        return {k: without_notes(v) for k, v in o.items() if not k.startswith("_")}
    return [without_notes(v) for v in o] if isinstance(o, list) else o


def merge(base, own):
    if not (isinstance(base, dict) and isinstance(own, dict)):
        return own
    out = dict(base)
    for k, v in own.items():
        out[k] = merge(base[k], v) if k in base else v
    return out


def region(name):
    """A region with everything it extends; `traits` add up along the chain."""
    own = read("regions", name + ".json")
    parent = own.pop("extends", None)
    if not parent:
        return own
    base = region(parent)
    traits = base.get("traits", []) + [t for t in own.get("traits", []) if t not in base.get("traits", [])]
    out = merge(base, own)
    if traits:
        out["traits"] = traits
    return out


def cities():
    return sorted(os.path.basename(os.path.dirname(p)) for p in glob.glob(os.path.join(DATA, "cities", "*", "city.json")))


def places(city):
    """What is true of single places in this city: every file in its profile folder, side by side."""
    out = {}
    folder = os.path.join(DATA, "cities", city, "profile")
    for name in stamp.names(folder):
        path = os.path.join(folder, name)
        for k, v in read(path).items():
            if k in out:
                raise SystemExit(f"{path}: {k} is already given by another file of this city")
            out[k] = v
    return out


def city_for(name, index):
    """A test map (…-mini) takes the profile of the city whose region its bake names."""
    if name in cities():
        return name
    for c in cities():
        if read("cities", c, "city.json")["region"] == index.get("region"):
            return c
    raise SystemExit(f"{name}: no runtime/data/cities/{name}/city.json and no city of region {index.get('region')}")


def profile(city):
    own = read("cities", city, "city.json")
    out = merge(region(own["region"]), places(city))
    out = merge(out, own.pop("profile", {}))   # the city's own word on any region value
    head = {"city": city, "id": own["region"]}
    for k in ("language", "timeZone"):
        head[k] = own[k]
    return {**head, **out}


def keys_of_others(city, new):
    """Two working copies share public/cities: a key that this copy does not know is the other's, and stays. PROFILE_CLEAN=1 drops them."""
    path = os.path.join(DATA, "..", "..", "public", "cities", city, "post", "profile.json")
    if os.environ.get("PROFILE_CLEAN") or not os.path.exists(path):
        return {}
    with open(path) as f:
        kept = {k: v for k, v in json.load(f).items() if k not in new}
    if kept:
        print(f"  {city}: kept from another working copy: {', '.join(kept)} (PROFILE_CLEAN=1 drops them)")
    return kept


def run(ctx):
    import places as place_lists   # (it imports this module)
    city = city_for(ctx.city, ctx.index)
    new = {**profile(city), "origin": ctx.index["origin"], "places": place_lists.kinds(city)}
    ctx.write("profile.json", {**new, **keys_of_others(ctx.city, new)})
