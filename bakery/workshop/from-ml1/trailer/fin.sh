cd /scratch/ce/keep/trailer-takes; for k in short vertical splash; do bash see.sh $k; cp /tmp/s.jpg /tmp/s-$k.jpg; done; bash see.sh short nomusic
python3 pics2.py; ls -la out out/splash | awk '{print $5,$9}' | tr '\n' ';'
ffmpeg -v error -y -i out/trailer-short.mp4 -vf scale=1280:720:flags=lanczos -c:v libx264 -preset slow -crf 23 -maxrate 3400k -bufsize 6800k -c:a copy -movflags +faststart out/draft-720p.mp4; stat -c %s out/draft-720p.mp4; echo ALLDONE
