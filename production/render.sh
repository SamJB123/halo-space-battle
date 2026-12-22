#!/bin/bash
# Bounds are 25 fps edit marks unless RANGE_CLOCK=native is set.
# Native spans are half-open intervals in 30000/1001 exposures.
set -euo pipefail
width=$1; height=$2; samples=$3; first=$4; end=$5; output=$6
testmode=${7:-0}
shutter=${8:-0.47}
shadows=${9:-4096}
rate=${10:-25}
case "$rate" in
    30000/1001)
        if [ "${RANGE_CLOCK:-edit}" != native ]; then
            first=$(((first*1200+500)/1001)); end=$(((end*1200+500)/1001))
        fi;;
    25) ;;
    *) echo "Use 25 or 30000/1001" >&2; exit 1;;
esac
name=$(basename "$output")
format=rgba
case "$name" in
    *.mov) format=rgba64le; enc=(-c:v prores_ks -profile:v 3 -pix_fmt yuv422p10le -bsf:v prores_metadata=color_primaries=bt709:color_trc=bt709:colorspace=bt709 -movflags +write_colr);;
    *.mp4) enc=(-c:v libx264 -preset veryfast -crf 14 -pix_fmt yuv420p -movflags +faststart);;
    *) echo "Expected an MP4 or MOV filename" >&2; exit 1;;
esac
./build/render "$width" "$height" "$samples" "$testmode" "$first" "$end" 1 "$shutter" "$shadows" "$rate" "$format" 2>"build/$name.log" | ffmpeg -nostdin -v error -y -f rawvideo -pixel_format "$format" -video_size "${width}x${height}" -framerate "$rate" -i pipe: -vf scale=out_color_matrix=bt709 -color_primaries bt709 -color_trc bt709 -colorspace bt709 "${enc[@]}" "$output"
tail -1 "build/$name.log"

