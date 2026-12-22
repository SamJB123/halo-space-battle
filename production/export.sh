#!/bin/bash
# Export the exact native range selected in the viewfinder with matching sound.
set -euo pipefail
export PATH="/opt/homebrew/bin:/usr/local/bin:$PATH"
cd "$(dirname "$0")/.."
start=$1
end=$2
destination=$3
size=${4:-HD}
count=$(./build/render --cuts-native | awk 'END{print $2}')
if [ "$start" -lt 0 ] || [ "$end" -gt "$count" ] || [ "$end" -le "$start" ]; then
    echo "Choose a span inside the $count-frame edit." >&2
    exit 1
fi
case $size in
    HD) args=(1920 804 20);;
    UHD) args=(3840 1608 32);;
    *) echo "Use HD or UHD." >&2; exit 1;;
esac
mkdir -p build/exports
work=$(mktemp -d "build/exports/clip.XXXXXX")
name=$(basename "$work")
export RANGE_CLOCK=native
./production/render.sh "${args[@]}" "$start" "$end" "$work/$name.mp4" 0 .47 4096 30000/1001
from=$(((start*8008+2)/5))
until=$(((end*8008+2)/5))
ffmpeg -nostdin -loglevel error -y -i "$work/$name.mp4" -i build/mix.wav -map 0:v -map 1:a -c:v copy \
    -af "atrim=start_sample=$from:end_sample=$until,asetpts=PTS-STARTPTS" -c:a aac -b:a 320k -movie_timescale 240000 \
    -movflags +faststart+negative_cts_offsets+write_colr "$work/export.mp4"
mv "$work/export.mp4" "$destination"
echo "Exported $destination"


