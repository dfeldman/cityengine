# A link to each file is enough: the runner takes the contents from there.
import os
import job

for name in os.listdir(job.folder("map")):
    os.link(os.path.join(job.folder("map"), name), os.path.join(job._job["out"], name))
