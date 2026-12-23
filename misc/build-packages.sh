#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR=$(realpath "$(dirname "${BASH_SOURCE[0]}")")
PROJECT_DIR="$(dirname "$SCRIPT_DIR")"
BUILD_DIR="${PROJECT_DIR}/build"
PACKAGES_DIR="${BUILD_DIR}/packages"

BUILD_PACMAN_LOCAL=false
BUILD_PACMAN_RELEASE=false
BUILD_DEB=false
BUILD_RPM=false
BUILD_FLATPAK=false
EXPLICIT=false

usage() {
    cat <<EOF
Usage: $(basename "$0") [OPTIONS]

Options:
  -p, --pacman           Build only the Pacman package (local build)
  -P, --pacman-release   Build only the Pacman package (release build)
  -d, --deb              Build only the DEB package (Debian/Ubuntu)
  -r, --rpm              Build only the RPM package (Fedora)
  -f, --flatpak          Build only the Flatpak package
  -h, --help             Show this help message

With no options, all packages are built.
Options can be combined, e.g.: $(basename "$0") -p -d
EOF
}

while [[ $# -gt 0 ]]; do
    case "$1" in
        -p|--pacman)         BUILD_PACMAN_LOCAL=true;   EXPLICIT=true; shift ;;
        -P|--pacman-release) BUILD_PACMAN_RELEASE=true; EXPLICIT=true; shift ;;
        -d|--deb)            BUILD_DEB=true;            EXPLICIT=true; shift ;;
        -r|--rpm)            BUILD_RPM=true;            EXPLICIT=true; shift ;;
        -f|--flatpak)        BUILD_FLATPAK=true;        EXPLICIT=true; shift ;;
        -h|--help)           usage; exit 0 ;;
        *) echo "Unknown option: $1" >&2; usage; exit 1 ;;
    esac
done

if [[ "$EXPLICIT" == false ]]; then
    BUILD_PACMAN_LOCAL=true
    BUILD_PACMAN_RELEASE=true
    BUILD_DEB=true
    BUILD_RPM=true
    BUILD_FLATPAK=true
fi

build_pacman_local() {
    echo "Building Pacman package (local)..."
    local out="${PACKAGES_DIR}/pacman-local"
    mkdir -p "$out"

    docker build \
        -f "./archlinux/local/build-pacman.Dockerfile" \
        -t kisel-pacman-local \
        "${PROJECT_DIR}"

    docker run --rm -v "${out}:/output" kisel-pacman-local \
        sh -c "cp /home/builder/kisel-*.pacman /output/"
}

build_pacman_release() {
    echo "Building Pacman package (release)..."
    local out="${PACKAGES_DIR}/pacman-release"
    mkdir -p "$out"

    docker build \
        -f "./archlinux/build-pacman.Dockerfile" \
        -t kisel-pacman-release \
        "${PROJECT_DIR}"

    docker run --rm -v "${out}:/output" kisel-pacman-release \
        sh -c "cp /home/builder/kisel-*.pacman /output/"
}

build_deb() {
    echo "Building DEB package..."
    local out="${PACKAGES_DIR}/deb"
    mkdir -p "$out"

    docker build \
        -f "./debian/build-deb.Dockerfile" \
        -t kisel-deb \
        "${PROJECT_DIR}"

    docker run --rm -v "${out}:/output" kisel-deb \
        sh -c "cp /src/build/kisel-*.deb /output/"
}

build_rpm() {
    echo "Building RPM package..."
    local out="${PACKAGES_DIR}/rpm"
    mkdir -p "$out"

    docker build \
        -f "./fedora/build-rpm.Dockerfile" \
        -t kisel-rpm \
        "${PROJECT_DIR}"

    docker run --rm -v "${out}:/output" kisel-rpm \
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

$BUILD_PACMAN_LOCAL   && build_pacman_local
$BUILD_PACMAN_RELEASE && build_pacman_release
$BUILD_DEB            && build_deb
$BUILD_RPM            && build_rpm
$BUILD_FLATPAK        && build_flatpak

cd "$PACKAGES_DIR"
sudo chown -R "${USER}:${USER}" . 2>/dev/null || true

echo "Packages built successfully:"
find . -type f | sort