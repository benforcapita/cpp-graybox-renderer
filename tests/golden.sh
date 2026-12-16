#!/bin/sh
set -eu

scene="$PWD/scenes/placeholder.json"
bin="$PWD/graybox"
check="$PWD/build/test-manifest"
tmp=$(mktemp -d)
trap 'find "$tmp" -depth -delete' EXIT
expect() {
    expected=$1
    shift
    status=0
    "$@" || status=$?
    if [ "$status" -ne "$expected" ]; then
        echo "$*: expected $expected, got $status" >&2
        exit 1
    fi
}

"$bin" validate "$scene" --strict
"$bin" info "$scene"
"$bin" doctor
if command -v shasum >/dev/null; then
    shasum -a 256 -c tests/golden/SHA256SUMS >/dev/null
else
    sha256sum -c tests/golden/SHA256SUMS >/dev/null
fi
for pass in guide wire depth ids; do
    for frame in 0 24 47 48 72 95 96 114 131; do
        "$bin" still "$scene" --frame "$frame" --pass "$pass" --out "$tmp/still.png" --force >/dev/null
        cmp "tests/golden/$pass-$frame.png" "$tmp/still.png"
    done
done
echo '36 full-size goldens matched (four passes, nine frames each)'
"$bin" still "$scene" --shot 2 --at middle --out "$tmp/middle.png"
cmp tests/golden/guide-72.png "$tmp/middle.png"
expect 5 "$bin" still "$scene" --frame 2 --out "$tmp/middle.png"
cmp tests/golden/guide-72.png "$tmp/middle.png"
expect 2 "$bin" still "$scene" --shot 0
expect 2 "$bin" render "$scene" --start 131 --frames 2
expect 2 "$bin" render "$scene" --no-png --no-mp4

cd "$tmp"
"$bin" still "$scene" --frame 48 --scale 0.5
"$bin" still "$scene" --frame 48 --scale 0.5 --overlay
base=renders/placeholder-rooftop
test "$(ffprobe -v error -show_entries stream=width,height -of csv=p=0 "$base/v001/still_f000048.png")" = "960,540"
if cmp -s "$base/v001/still_f000048.png" "$base/v002/still_f000048.png"; then exit 1; fi
"$bin" sheet "$scene" --out sheet.png
test "$(ffprobe -v error -show_entries stream=width,height -of csv=p=0 sheet.png)" = "1440,894"

render() { "$bin" render "$scene" --scale 0.25 "$@"; }
render --out full
expect 5 render --out full
render --out repeat
render --out parallel --threads 4
render --shot 2 --out shot
render --start 45 --frames 6 --out cut --mp4
for other in repeat parallel; do diff -rq full/frames "$other/frames"; done
for other in shot cut; do
    for path in "$other"/frames/guide/*.png; do cmp "$path" "full/${path#*/}"; done
done
test "$(find shot -name '*.png' | wc -l)" -eq 48
test "$(find cut -name '*.png' | wc -l)" -eq 6
test -f cut/frames/guide/frame_000045.png
test -f cut/frames/guide/frame_000050.png
"$check" "$scene" cut 45 50
"$bin" encode cut/frames/guide --fps 24 --out 'cut sample.mp4'
test "$(ffprobe -v error -show_entries stream=nb_frames -of csv=p=0 'cut sample.mp4')" = 6
echo 'Serial, repeat, threaded, shot and cut-crossing sequences matched'

expect 6 env PATH="$tmp" "$bin" render "$scene" --mp4 --start 0 --frames 1 --out failed
test -s failed/frames/guide/frame_000000.png
grep -q INCOMPLETE failed/manifest.json
"$bin" render "$scene" --mp4 --no-png --out video
test ! -d video/frames
"$check" "$scene" video 0 131
movie=video/placeholder-rooftop-guide.mp4
ffprobe -v error -show_entries stream=codec_name,codec_type,width,height,pix_fmt,avg_frame_rate,nb_frames,duration -of default=nw=1 "$movie" > probe
cat probe
test "$(grep -c '^codec_type=' probe)" -eq 1
for value in codec_type=video codec_name=h264 width=1920 height=1080 pix_fmt=yuv420p \
             avg_frame_rate=24/1 nb_frames=132 duration=5.500000; do
    grep -Fxq "$value" probe
done
echo 'Video, failure recovery and golden checks passed'
