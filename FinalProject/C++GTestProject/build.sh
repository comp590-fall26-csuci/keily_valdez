#!/usr/bin/env bash
#
# Configures and builds the project with CMake. Run ./build.sh --help for the options.

set -euo pipefail

PROJECT_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="${BUILD_DIR:-${PROJECT_ROOT}/build}"
readonly PROJECT_ROOT BUILD_DIR

usage() {
  cat <<EOF
Usage: ./build.sh [options]

Configures and builds the library and its unit tests with CMake.

Options:
  -t, --type <type>  Build type: Debug, Release, RelWithDebInfo or MinSizeRel
                     (default: Debug)
  -c, --clean        Delete the build directory first, for a build from scratch
      --clean-only   Delete the build directory and exit without building
  -j, --jobs <n>     Number of parallel build jobs (default: number of CPU cores)
  -h, --help         Show this help and exit

Environment variables:
  BUILD_DIR          Build directory (default: build/ in the project root)
  CMAKE_GENERATOR    CMake generator to use, e.g. "Ninja" (default: CMake's choice).
                     Switching generators requires --clean.
EOF
}

# Prints an error message and exits with a failure status.
die() {
  echo "error: $*" >&2
  exit 1
}

# Prints the number of CPU cores, or 2 if it cannot be determined.
cpu_count() {
  nproc 2>/dev/null || getconf _NPROCESSORS_ONLN 2>/dev/null || echo 2
}

build_type="Debug"
clean=false
clean_only=false
jobs="$(cpu_count)"

while [[ $# -gt 0 ]]; do
  case "$1" in
    -t | --type)
      [[ $# -ge 2 ]] || die "$1 requires a value"
      build_type="$2"
      shift 2
      ;;
    -c | --clean)
      clean=true
      shift
      ;;
    --clean-only)
      clean=true
      clean_only=true
      shift
      ;;
    -j | --jobs)
      [[ $# -ge 2 ]] || die "$1 requires a value"
      jobs="$2"
      shift 2
      ;;
    -h | --help)
      usage
      exit 0
      ;;
    *)
      die "unknown option '$1' (see --help)"
      ;;
  esac
done

case "${build_type}" in
  Debug | Release | RelWithDebInfo | MinSizeRel) ;;
  *) die "unknown build type '${build_type}' (see --help)" ;;
esac
[[ "${jobs}" =~ ^[1-9][0-9]*$ ]] || die "--jobs expects a positive number, got '${jobs}'"

if [[ "${clean}" == true ]]; then
  if [[ -d "${BUILD_DIR}" ]]; then
    # Refuse to delete a directory that CMake did not create, in case BUILD_DIR points somewhere
    # unexpected.
    [[ -f "${BUILD_DIR}/CMakeCache.txt" ]] ||
      die "refusing to delete '${BUILD_DIR}': it is not a CMake build directory"
    echo "==> Removing ${BUILD_DIR}"
    rm -rf "${BUILD_DIR}"
  else
    echo "==> Nothing to remove: ${BUILD_DIR} does not exist"
  fi
fi

if [[ "${clean_only}" == true ]]; then
  exit 0
fi

echo "==> Configuring (${build_type})"
# Single-configuration generators (Makefiles, Ninja) take the build type from CMAKE_BUILD_TYPE.
# Multi-configuration generators (Visual Studio, Xcode) ignore it and use --config below.
cmake -S "${PROJECT_ROOT}" -B "${BUILD_DIR}" -DCMAKE_BUILD_TYPE="${build_type}"

echo "==> Building (${build_type}, ${jobs} parallel jobs)"
cmake --build "${BUILD_DIR}" --config "${build_type}" --parallel "${jobs}"

echo "==> Build finished. Executables are in ${BUILD_DIR}/bin/${build_type}"
