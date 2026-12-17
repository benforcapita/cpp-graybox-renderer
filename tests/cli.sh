#!/bin/sh
set -eu

expect_exit() {
    expected=$1
    shift
    actual=0
    "$@" || actual=$?
    if [ "$actual" -ne "$expected" ]; then
        echo "$*: expected $expected, got $actual" >&2
        exit 1
    fi
}

test "$(./graybox --version)" = "$(git rev-parse HEAD)"
expect_exit 2 ./graybox
expect_exit 2 ./graybox doctor extra

bin=$(mktemp -d)
trap 'rm -f "$bin/ffmpeg" "$bin/bad"; rmdir "$bin"' EXIT
expect_exit 4 ./graybox validate "$bin/missing"
expect_exit 4 ./graybox validate "$bin"
for file in tests/invalid/*.json; do
    expect_exit 3 ./graybox validate "$file" --json > "$bin/bad"
    grep -F "\"path\":\"$(basename "$file" .json)\"" "$bin/bad" >/dev/null
done
expect_exit 6 env PATH="$bin" ./graybox doctor

cat > "$bin/ffmpeg" <<'EOF'
#!/bin/sh
case "$*" in
    -version) exit 0 ;;
    "-hide_banner -encoders")
        echo " V....D libx264rgb  libx264 RGB"
        echo " V....D $encoder  H.264"
        exit "$status" ;;
    *) exit 1 ;;
esac
EOF
chmod +x "$bin/ffmpeg"
export encoder=other status=0
expect_exit 6 env PATH="$bin" ./graybox doctor
encoder=libx264
expect_exit 0 env PATH="$bin" ./graybox doctor
status=1
expect_exit 6 env PATH="$bin" ./graybox doctor
echo "CLI checks passed"
