#!/bin/bash
# on ml1: see.sh short|vertical|splash : makes it, measures it, 60 small pictures to /tmp/s.jpg
cd /scratch/ce/keep/trailer-takes; python3 edit2.py $1 $2 || exit 1; f=out/trailer-$1${2:+-$2}.mp4; ffprobe -v error -show_entries stream=codec_name,width,height,duration -of csv=p=0 $f; ffmpeg -hide_banner -i $f -af ebur128=peak=true,silencedetect=n=-45dB:d=0.4 -f null - 2>&1 | grep -E "^ +(I|Peak):|silence_start" | tail -4
S=179:101; T=6x10; R=2; [ $1 = vertical ] && { S=89:158; T=12x3; R=1.2; }; [ $1 = splash ] && R=1.6; ffmpeg -v error -y -i $f -vf "fps=$R,scale=$S,tile=$T" -frames:v 1 -q:v 4 /tmp/s.jpg
