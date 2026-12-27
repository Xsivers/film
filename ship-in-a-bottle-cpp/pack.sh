#!/bin/bash
# pack.sh <folder with f0000.png ... f0449.png> <out.mp4> [crf] [shift]   (ffmpeg only packs the finished frames and joins the sound)
# The loop starts at scene frame SHIFT (33): film frame n = scene frame (n + 33) mod 450. Picture and sound are turned together; sound.wav stays in scene time.
cd "$(dirname "$0")" || exit 1
S=${4:-33}; A=$((S*1600)); Q=${3:-14}
[ "$S" = 0 ] && S=450 && A=720000
ffmpeg -v error -y -framerate 30 -start_number 0 -i "$1/f%04d.png" -i sound.wav -filter_complex "
[0:v]split=2[p][q];[p]trim=start_frame=$S:end_frame=450,setpts=PTS-STARTPTS[v0];[q]trim=start_frame=0:end_frame=$S,setpts=PTS-STARTPTS[v1];
[v0][v1]concat=n=2:v=1:a=0,scale=out_color_matrix=bt709:out_range=tv,format=yuv420p[v];
[1:a]asplit=2[r][s];[r]atrim=start_sample=$A:end_sample=720000,asetpts=PTS-STARTPTS[a0];[s]atrim=start_sample=0:end_sample=$A,asetpts=PTS-STARTPTS[a1];
[a0][a1]concat=n=2:v=0:a=1[a]" -map "[v]" -map "[a]" -frames:v 450 -c:v libx264 -preset slow -crf $Q -profile:v high -threads 4 \
  -color_primaries bt709 -color_trc bt709 -colorspace bt709 -color_range tv -c:a aac -b:a 320k -ar 48000 -t 15 -movflags +faststart "$2"
ffprobe -v error -show_entries stream=codec_name,width,height,nb_frames,duration,r_frame_rate,sample_rate -of csv=p=0 "$2"
