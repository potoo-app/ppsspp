#!/bin/bash
# Puts what Potoo downloads into one archive: the Mac app, the framework for iPhone and iPad, the reader for a
# build host and the files all of them need.
#
#   potoo/pack.sh MAC_BUILD IOS_BUILD ARCHIVE
set -euo pipefail

here=$(cd "$(dirname "$0")" && pwd)
mac=$1 ios=$2 archive=$3
folder=$(mktemp -d)
trap 'rm -rf "$folder"' EXIT

find_one() {
	local found
	found=$(find "$1" -name "$2" -type "$3" | head -1)
	[ -n "$found" ] || { echo "$2 isn't in $1" >&2; exit 1; }
	echo "$found"
}

mkdir -p "$folder/host" "$folder/mac" "$folder/ios/PPSSPP.framework"
cp -R "$here/../assets" "$folder/assets"

cp -R "$(find_one "$mac" PPSSPP.app d)" "$folder/mac/"
codesign --force --sign - "$folder/mac/PPSSPP.app/Contents/Frameworks/libpotoo-ppsspp.dylib"
codesign --force --sign - --options runtime --entitlements "$here/mac/PPSSPP.entitlements" "$folder/mac/PPSSPP.app"

reader=$folder/host/potoo-reader
cp "$(find_one "$mac" potoo-reader f)" "$reader"
cp "$(find_one "$mac" libpotoo-ppsspp.dylib f)" "$folder/host/"
for path in $(otool -l "$reader" | awk '/LC_RPATH/ { found = 1 } found && $1 == "path" { print $2; found = 0 }'); do
	install_name_tool -delete_rpath "$path" "$reader"
done
install_name_tool -add_rpath @executable_path "$reader"
codesign --force --sign - "$folder/host/libpotoo-ppsspp.dylib" "$reader"

framework=$folder/ios/PPSSPP.framework
cp "$(find_one "$ios" libpotoo-ppsspp.dylib f)" "$framework/PPSSPP"
strip -x "$framework/PPSSPP"
install_name_tool -id @rpath/PPSSPP.framework/PPSSPP "$framework/PPSSPP"
cp "$here/ios/Info.plist" "$framework/Info.plist"
plutil -convert binary1 "$framework/Info.plist"
codesign --force --sign - "$framework"

tar -czf "$archive" -C "$folder" assets host ios mac
