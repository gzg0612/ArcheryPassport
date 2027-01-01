#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
cmake --preset macos-arm64 "$@"
cmake --build --preset macos-arm64
ctest --preset macos-arm64 --no-tests=error

app=build/macos-arm64/ArcheryPassport.app
bin="$app/Contents/MacOS/ArcheryPassport"
[[ "$(lipo -archs "$bin")" == arm64 ]]
codesign --verify --strict "$app"
otool -L "$bin" | awk 'NR > 1 && $1 !~ /^\/(System\/Library|usr\/lib)\// {
  print "External dependency:", $1; exit 1
}'

mkdir -p dist
stage=$(mktemp -d "$PWD/build/dmg.XXXXXXXX")
trap 'rm -rf "$stage"' EXIT
ditto "$app" "$stage/ArcheryPassport.app"
ln -s /Applications "$stage/Applications"
dmg=dist/ArcheryPassport-arm64.dmg
hdiutil create -ov -format UDZO -fs HFS+ -volname ArcheryPassport -srcfolder "$stage" "$dmg"
hdiutil verify "$dmg"
shasum -a 256 "$dmg"
