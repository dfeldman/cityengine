"""The words of a city: its language (runtime/data/languages/<lang>/) with the city's own over it, merged into post/words.json.

A language is a folder of small files, one per subject: shop-names.json becomes the key shopNames. language.json may hold
{"extends": "fr"}. A city adds runtime/data/cities/<city>/words/*.json (whatever the language) and words/<lang>/*.json (only when
that language, or one that extends it, is spoken).
A city in another language, for a trial, without touching the city:
  python3 runtime/tools/postbake/language.py CITY LANG OUT     writes OUT/public/cities/CITY/post/words.json
 Objects merge, lists are replaced; {"insert": [[index, word], ...]} puts words
into the list below it, each at that index of the finished list (the order decides which shop gets which name).
"""
import json, math, os, sys

import stamp
from city_profile import DATA, city_for, profile, read


def subject(path):
    first, *rest = os.path.splitext(os.path.basename(path))[0].split("-")
    return first + "".join(w.capitalize() for w in rest)


def folder(*parts):
    where = os.path.join(DATA, *parts)
    return {subject(name): read(where, name) for name in stamp.names(where)}


def merge(base, own):
    if isinstance(own, dict) and set(own) == {"insert"}:
        out = list(base or [])
        for at, word in own["insert"]:
            out.insert(at, word)
        return out
    if isinstance(own, dict):
        base = base if isinstance(base, dict) else {}
        return {**base, **{k: merge(base.get(k), v) for k, v in own.items()}}
    return own


def chain(lang):
    """The language after those it extends."""
    if not os.path.isdir(os.path.join(DATA, "languages", lang)):
        raise SystemExit(f"no runtime/data/languages/{lang}")
    parent = folder("languages", lang).get("language", {}).get("extends")
    return (chain(parent) if parent else []) + [lang]


def grid(own, index):
    """Where the squares of the shop names are counted from."""
    if own:
        return own
    lat, lon = (index["origin"][k] for k in ("lat", "lon"))
    return {"lat": lat, "lon": lon, "metresPerLat": 110990, "lonScale": math.cos(math.radians(lat))}


def words(city, index, language=None):
    place = profile(city)
    if language:
        place["language"] = language
    langs = chain(place["language"])
    out = {}
    for lang in langs:
        out = merge(out, folder("languages", lang))
    for lang in [None] + langs:
        out = merge(out, folder("cities", city, "words", *([lang] if lang else [])))
    out.pop("language", None)
    out["shopGrid"] = grid(out.get("shopGrid"), index)
    # a quarter's second language (Chinatown): only its invented shop names
    quarters = out.setdefault("quarterInvented", {})
    for district in place.get("shopDistricts", []):
        lang = district.get("lang")
        if lang and lang not in quarters and os.path.isdir(os.path.join(DATA, "languages", lang)):
            quarters[lang] = folder("languages", lang).get("shopInvented", {})
    return {"language": place["language"], **out}


def run(ctx):
    ctx.write("words.json", words(city_for(ctx.city, ctx.index), ctx.index))


if __name__ == "__main__":
    name, language, out = sys.argv[1:4]
    post = os.path.join("public/cities", name, "post")
    with open(os.path.join(DATA, "../../public/cities", name, "v3/index.json"), encoding="utf-8") as f:
        merged = words(name, json.load(f), language)
    os.makedirs(os.path.join(out, post), exist_ok=True)
    with open(os.path.join(out, post, "words.json"), "w", encoding="utf-8") as f:
        json.dump(merged, f, ensure_ascii=False)
