#!/bin/bash
# Builds, tests and packages Pianow on Ubuntu 22.04, as root. Meant for a
# container, so the packages also work on older distributions:
#
#   docker run --rm -v "$PWD:/src" -w /src ubuntu:22.04 packaging/linux.sh 1.0.0
#
# The packages end up in dist/.
set -euo pipefail

version=${1:?Usage: packaging/linux.sh VERSION}
root=$(cd "$(dirname "$0")/.." && pwd)
dist=$root/dist
work=$(mktemp -d)

export DEBIAN_FRONTEND=noninteractive
apt-get update -q
apt-get install -qy --no-install-recommends \
  build-essential ca-certificates cmake curl file git libasound2-dev \
  qtbase5-dev xauth xvfb

cmake -S "$root" -B "$work/build" -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_INSTALL_PREFIX=/usr -DPIANOW_VERSION="$version"
cmake --build "$work/build" -j"$(nproc)"
ctest --test-dir "$work/build" --output-on-failure

mkdir -p "$dist"

# Debian package. Its version sorts 1.0.0~beta before 1.0.0.
(cd "$work/build" && cpack -G DEB)
cp "$work"/build/*.deb "$dist/"

# AppImage, with Qt included. The tools are pinned: they end up in what we ship.
fetch() {
  curl -sSfL --retry 3 -o "$work/$1" "$2"
  echo "$3  $work/$1" | sha256sum --check --quiet
  chmod +x "$work/$1"
}
repo=https://github.com/linuxdeploy
fetch linuxdeploy-x86_64.AppImage \
  $repo/linuxdeploy/releases/download/1-alpha-20251107-1/linuxdeploy-x86_64.AppImage \
  c20cd71e3a4e3b80c3483cef793cda3f4e990aca14014d23c544ca3ce1270b4d
fetch linuxdeploy-plugin-qt-x86_64.AppImage \
  $repo/linuxdeploy-plugin-qt/releases/download/1-alpha-20250213-1/linuxdeploy-plugin-qt-x86_64.AppImage \
  15106be885c1c48a021198e7e1e9a48ce9d02a86dd0a1848f00bdbf3c1c92724

# libgpg-error is needed by the included libraries. linuxdeploy expects every
# system to have it, but Debian 13 may not.
DESTDIR=$work/AppDir cmake --install "$work/build"
export APPIMAGE_EXTRACT_AND_RUN=1 # containers have no FUSE
export QMAKE=/usr/bin/qmake
(cd "$work" &&
  LDAI_OUTPUT="$dist/Pianow-$version-linux-x86_64.AppImage" \
  LINUXDEPLOY_OUTPUT_VERSION=$version \
    ./linuxdeploy-x86_64.AppImage --appdir AppDir --plugin qt --output appimage \
    --library /usr/lib/x86_64-linux-gnu/libgpg-error.so.0)

# Both must start. The timeout ends them, so its exit code means success.
starts() {
  local status=0
  xvfb-run -a timeout 5 "$@" || status=$?
  if [ "$status" -ne 124 ]; then
    echo "$1 exited with status $status" >&2
    exit 1
  fi
}
starts "$dist/Pianow-$version-linux-x86_64.AppImage"
apt-get install -qy "$dist"/*.deb
starts /usr/bin/Pianow

# Written as root, but the folder may belong to somebody else.
chown -R --reference="$root" "$dist"
ls -l "$dist"
