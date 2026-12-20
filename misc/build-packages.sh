#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR=$(realpath "$(dirname "${BASH_SOURCE[0]}")")
PROJECT_DIR="$(dirname "$SCRIPT_DIR")"
BUILD_DIR="${PROJECT_DIR}/build"
PACKAGES_DIR="${BUILD_DIR}/packages"

BUILD_PACMAN=false
BUILD_DEB=false
BUILD_RPM=false
BUILD_FLATPAK=false
EXPLICIT=false

usage() {
    cat <<EOF
Usage: $(basename "$0") [OPTIONS]

Options:
  -p, --pacman    Build only the Pacman package (Arch Linux)
  -d, --deb       Build only the DEB package (Debian/Ubuntu)
  -r, --rpm       Build only the RPM package (Fedora)
  -f, --flatpak   Build only the Flatpak package
  -h, --help      Show this help message

With no options, all packages are built.
Options can be combined, e.g.: $(basename "$0") -p -d
EOF
}

while [[ $# -gt 0 ]]; do
    case "$1" in
        -p|--pacman)  BUILD_PACMAN=true;  EXPLICIT=true; shift ;;
        -d|--deb)     BUILD_DEB=true;     EXPLICIT=true; shift ;;
        -r|--rpm)     BUILD_RPM=true;     EXPLICIT=true; shift ;;
        -f|--flatpak) BUILD_FLATPAK=true; EXPLICIT=true; shift ;;
        -h|--help)    usage; exit 0 ;;
        *) echo "Unknown option: $1" >&2; usage; exit 1 ;;
    esac
done

if [[ "$EXPLICIT" == false ]]; then
    BUILD_PACMAN=true
    BUILD_DEB=true
    BUILD_RPM=true
    BUILD_FLATPAK=true
fi

build_pacman() {
    echo "Building Pacman package..."
    docker build \
        -f "./archlinux/local/build-pacman.Dockerfile" \
        -t kisel-pacman \
        "${PROJECT_DIR}"

    docker run --rm -v "${PACKAGES_DIR}:/output" kisel-pacman \
        sh -c "cp /home/builder/kisel-*.pacman /output/"
}

build_deb() {
    echo "Building DEB package..."
    docker build \
        -f "./debian/build-deb.Dockerfile" \
        -t kisel-deb \
        "${PROJECT_DIR}"

    docker run --rm -v "${PACKAGES_DIR}:/output" kisel-deb \
        sh -c "cp /src/build/kisel-*.deb /output/"
}

build_rpm() {
    echo "Building RPM package..."
    docker build \
        -f "./fedora/build-rpm.Dockerfile" \
        -t kisel-rpm \
        "${PROJECT_DIR}"

    docker run --rm -v "${PACKAGES_DIR}:/output" kisel-rpm \
        sh -c "cp /src/build/kisel-*.rpm /output/"
}

build_flatpak() {
    echo "Building Flatpak package..."
    cmake -S "${PROJECT_DIR}" -B "${BUILD_DIR}" -G Ninja -DCMAKE_BUILD_TYPE=Release && \
    cmake --build "${BUILD_DIR}" --target flatpak-package
}

cd "$SCRIPT_DIR"
mkdir -p "$BUILD_DIR"
rm -fR "$PACKAGES_DIR"
mkdir -p "$PACKAGES_DIR"

$BUILD_PACMAN  && build_pacman
$BUILD_DEB     && build_deb
$BUILD_RPM     && build_rpm
$BUILD_FLATPAK && build_flatpak

cd "$PACKAGES_DIR"
sudo chown "${USER}:${USER}" ./kisel-* 2>/dev/null || true

echo "Packages built successfully:"
ls
