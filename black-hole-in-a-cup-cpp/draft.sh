#!/bin/bash
# draft.sh <frame folder> <out.mp4>: joins frames and sound (ffmpeg only packs)
D="$(cd "$(dirname "$0")" && pwd)"; ffmpeg -y -loglevel error -framerate 30 -start_number 0 -i "$1/f%04d.png" -i "$D/sound.wav" -frames:v 450 -c:v libx264 -preset slow -crf 14 -pix_fmt yuv420p -color_range tv -colorspace bt709 -color_primaries bt709 -color_trc bt709 -vf "scale=out_color_matrix=bt709:out_range=tv" -c:a aac -b:a 256k -movflags +faststart -t 15 "$2" && ffprobe -v error -show_entries stream=codec_type,width,height,nb_frames,duration -of csv=p=0 "$2"
