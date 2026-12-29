import job, postbake
import places
from city_profile import read

city = postbake.city()
home = read("cities", city, "city.json")
for kind in places.kinds(city):
    data = read("cities", city, "places", kind + ".json")
    places.check(kind + ".json", data, home)
    job.write(kind + ".json", data)
