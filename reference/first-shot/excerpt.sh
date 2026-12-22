#!/bin/bash
# Picture may run at either cadence. First and last are always 25 fps edit boundaries.
set -euo pipefail
file=$1
first=$2
last=$3
output=$4
track=${5:-build/mix.wav}
rate=$(ffprobe -v error -select_streams v:0 -show_entries stream=avg_frame_rate -of csv=p=0 "$file")
case "$rate" in
    25/1) a=$first; b=$last; start=$((first*1920)); end=$((last*1920));;
    30000/1001)
        a=$(((first*1200+500)/1001)); b=$(((last*1200+500)/1001))
        start=$(((a*8008+2)/5)); end=$(((b*8008+2)/5));;
    *) echo "Unexpected rate $rate" >&2; exit 1;;
esac
frames=$(ffprobe -v error -select_streams v:0 -show_entries stream=nb_frames -of csv=p=0 "$file")
test "$frames" -eq "$((b-a))"
trim="atrim=start_sample=$start:end_sample=$end,asetpts=PTS-STARTPTS"
if [ "$first" -gt 0 ]; then trim="$trim,afade=t=in:ns=11520"; fi
if [ "$last" -lt 7724 ]; then trim="$trim,afade=t=out:ss=$((end-start-32640)):ns=32640"; fi
ffmpeg -v error -nostdin -y -i "$file" -i "$track" -map 0:v -map 1:a -c:v copy -c:a aac -b:a 320k \
  -af "$trim" -movflags +faststart -metadata title="Halo Space Battle  ·  ${output##*/}" "$output"
ffprobe -v error -show_entries stream=codec_name,duration,nb_frames,width,height -of csv "$output"

