"""A map in the dress of another city, for a developer who has no map of that city yet: post/as/<city>/{profile,words}.json.

  python3 runtime/tools/postbake.py paris-centre --as montreal
  runtime/build/engine/cityride --ride --city=paris-centre --as=montreal        (or CITY_AS=montreal for any program)

From the other city: its region, its language, and its city.json. From the map: where it lies, its lists of places, what its
profile folder says of single places, and the numbers in MEASURED, which belong to its ground and not to its looks.
"""
from city_profile import merge, places, profile, city_for, read, region
import places as place_lists
from language import words

MEASURED = [("wetBelow",), ("banks", "wildCoast"), ("sound", "ocean")]


def measured(own):
    out = {}
    for *way, last in MEASURED:
        at, to = own, out
        for k in way:
            at, to = at.get(k, {}), to.setdefault(k, {})
        if last in at:
            to[last] = at[last]
    return out


def dressed(city, other):
    look = read("cities", other, "city.json")
    out = merge(region(look["region"]), places(city))
    out = merge(merge(out, look.get("profile", {})), measured(profile(city)))
    return {"city": city, "id": look["region"], "language": look["language"], "timeZone": look["timeZone"], **out}


def run(ctx, other):
    city = city_for(ctx.city, ctx.index)
    ctx.write(f"as/{other}/profile.json", {**dressed(city, other), "origin": ctx.index["origin"], "places": place_lists.kinds(city)})
    ctx.write(f"as/{other}/words.json", words(other, ctx.index))
