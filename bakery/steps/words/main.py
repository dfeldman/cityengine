import job, postbake
from language import words

job.write("words.json", words(postbake.city(), postbake.index()))
