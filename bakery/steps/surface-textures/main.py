# runtime/engine/tools/surf-pack.cpp on the scans of public/traced. Its files have fixed names, one for each size; the game knows them, and checks
# the lengths of the scans, which stand in front of each file.
import subprocess
import job

subprocess.run([job._job["programs"]["surf-pack"], job.folder("scans"), job._job["out"]], check=True)
