#!/bin/bash
# Bazarish project (c) 2026
# Builds, tests and packs bazarish-catalog for Debian 13: build.sh <out-dir>.
set -euo pipefail
umask 022

readonly kOut=$1
readonly kJobs=${BAZARISH_JOBS:-4}
readonly kBuild=build-deb
readonly kArch=$(dpkg --print-architecture)
readonly kPackage=bazarish-catalog
readonly kStage=$kBuild/stage

# A release tag, or dev with a commit count so that apt takes a later build for newer.
if tag=$(git describe --tags --exact-match 2>/dev/null); then
    if [[ ! $tag =~ ^v[0-9]+\.[0-9]+\.[0-9]+$ ]]; then
        echo "a release tag is v and three numbers, as in v1.2.3: $tag" >&2
        exit 1
    fi
    readonly kVersion=${tag#v}
else
    readonly kVersion=0~dev.$(git rev-list --count HEAD)+$(git rev-parse --short HEAD)
fi

cmake -S . -B "$kBuild" -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build "$kBuild" -j"$kJobs"
ctest --test-dir "$kBuild" -j"$kJobs" --output-on-failure

rm -rf "$kStage"
install -D -m 0755 "$kBuild/$kPackage" "$kStage/usr/lib/$kPackage/$kPackage"
strip --strip-unneeded "$kStage/usr/lib/$kPackage/$kPackage"
install -D -m 0644 "packaging/$kPackage.service" "$kStage/usr/lib/systemd/system/$kPackage.service"
install -D -m 0644 README.md "$kStage/usr/share/doc/$kPackage/README.md"
install -D -m 0644 LICENSE "$kStage/usr/share/doc/$kPackage/LICENSE"
install -D -m 0644 packaging/THIRD-PARTY-NOTICES.txt "$kStage/usr/share/doc/$kPackage/THIRD-PARTY-NOTICES.txt"

# dpkg-shlibdeps reads the package name from a control file beside the binaries.
readonly kProbe=$kBuild/shlibs
rm -rf "$kProbe"
mkdir -p "$kProbe/debian"
printf 'Source: %s\n\nPackage: %s\nArchitecture: any\n' "$kPackage" "$kPackage" > "$kProbe/debian/control"
readonly kPrograms=$PWD/$kStage/usr/lib/$kPackage
libraries=$(cd "$kProbe" && dpkg-shlibdeps -O "$kPrograms"/* | sed -n 's/^shlibs:Depends=//p')

mkdir -p "$kStage/DEBIAN"
cat > "$kStage/DEBIAN/control" <<CONTROL
Package: $kPackage
Version: $kVersion
Architecture: $kArch
Maintainer: Bazarish <gusto@bazari.sh>
Depends: adduser, systemd, $libraries
Section: net
Priority: optional
Homepage: https://bazarish.org
Description: Bazarish catalog node
 Keeps the whole catalog of public Bazarish bots and groups, checks every
 listing, reconciles it with other nodes and answers searches over I2P.
CONTROL
for script in postinst prerm postrm; do
    install -m 0755 "packaging/deb/$kPackage/$script" "$kStage/DEBIAN/$script"
done
mkdir -p "$kOut"
dpkg-deb --root-owner-group --build "$kStage" "$kOut/${kPackage}_${kVersion}_${kArch}.deb"
