#!/bin/sh
# Plays teaser.txt and looks at it: film/out/film.mkv, a sheet of stills, the last picture.
rm -rf film/out; timeout 200 "dist/Calm Notes.exe" --film film/teaser.txt film/out
ffmpeg -v error -y -i film/out/film.mkv -vf "fps=0.5,scale=500:-1,tile=4x${1:-5}" -frames:v 1 film/out/sheet.png
ffmpeg -v error -y -sseof -6 -i film/out/film.mkv -update 1 -vf scale=1280:-1 film/out/last.png
