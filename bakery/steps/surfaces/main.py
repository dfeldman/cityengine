import os
import job
import surfaces
from surf import lists


class Context:
    """what surfaces.py asks of the old post-bake"""
    city, v3, post = "", job.folder("map"), job.folder("profile")
    index, write = job.read("map", "index.json"), staticmethod(job.write)


def places(ctx, name):
    return job.read("places", name) if job.has("places") and os.path.exists(os.path.join(job.folder("places"), name)) else []


lists.places = places
surfaces.run(Context)
