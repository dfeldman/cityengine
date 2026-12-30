"""For the steps that still use the modules of runtime/tools/postbake: points them at the job's inputs. Goes when postbake.py goes.

`data` is the input with the files of runtime/data; it holds one single city, so nobody has to say which.
"""
import os
import job

try:
    import city_profile
    city_profile.DATA = job.folder("data")
except ImportError:   # (a step that does not need it)
    city_profile = None


def city():
    (name,) = os.listdir(os.path.join(job.folder("data"), "cities"))
    return name


def index():
    return job.read("map", "index.json")
