#!/usr/bin/env bash
#
# Builds the project and runs its unit tests. Run ./run_tests.sh --help for the options.

set -euo pipefail

PROJECT_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="${BUILD_DIR:-${PROJECT_ROOT}/build}"
readonly PROJECT_ROOT BUILD_DIR
export BUILD_DIR  # build.sh must use the same build directory

usage() {
  cat <<EOF
Usage: ./run_tests.sh [options] [-- <arguments for the test runner>]

Builds the project (only what changed) and runs the GoogleTest suite. The exit status
is 0 if every test passed.

Options:
  -t, --type <type>      Build type to test (default: Debug)
  -f, --filter <filter>  Run only the tests matching a GoogleTest filter, for example
                         'Fraction*' or '*Roman*:-*RoundTrip*' (':' separates patterns,
                         a leading '-' excludes)
      --slow             Also run the slow tests, which are skipped by default
      --ctest            Run the tests through CTest instead of the test executable
      --no-build         Run the tests without building first
  -h, --help             Show this help and exit

Arguments after '--' are passed to the test executable (or to ctest with --ctest):
  ./run_tests.sh -- --gtest_list_tests                 list the tests without running them
  ./run_tests.sh -- --gtest_shuffle --gtest_repeat=3   run 3 times in random order
  ./run_tests.sh -- --gtest_also_run_disabled_tests    include DISABLED_ tests
  ./run_tests.sh -- --gtest_output=xml:report.xml      write a JUnit-style XML report
  ./run_tests.sh --ctest -- --parallel 4 -R Roman      pass options to ctest

Environment variables:
  BUILD_DIR              Build directory (default: build/ in the project root)
EOF
}

# Prints an error message and exits with a failure status.
die() {
  echo "error: $*" >&2
  exit 1
}

build_type="Debug"
filter=""
use_ctest=false
build_first=true
runner_args=()

while [[ $# -gt 0 ]]; do
  case "$1" in
    -t | --type)
      [[ $# -ge 2 ]] || die "$1 requires a value"
      build_type="$2"
      shift 2
      ;;
    -f | --filter)
      [[ $# -ge 2 ]] || die "$1 requires a value"
      filter="$2"
      shift 2
      ;;
    --slow)
      # Read by the slow tests themselves (see tests/math_utils_test.cpp).
      export TOOLKIT_RUN_SLOW_TESTS=1
      shift
      ;;
    --ctest)
      use_ctest=true
      shift
      ;;
    --no-build)
      build_first=false
      shift
      ;;
    -h | --help)
      usage
      exit 0
      ;;
    --)
      shift
      runner_args=("$@")
      break
      ;;
    *)
      die "unknown option '$1' (see --help)"
      ;;
  esac
done

if [[ "${use_ctest}" == true && -n "${filter}" ]]; then
  die "--filter selects tests of the test executable; with --ctest use '-- -R <regex>' instead"
fi

if [[ "${build_first}" == true ]]; then
  bash "${PROJECT_ROOT}/build.sh" --type "${build_type}"
fi

# Assemble the command in an array so that arguments containing spaces or '*' are passed through
# unchanged.
if [[ "${use_ctest}" == true ]]; then
  # --build-config selects the configuration with multi-configuration generators (Visual Studio).
  command=(ctest --test-dir "${BUILD_DIR}" --build-config "${build_type}" --output-on-failure)
else
  test_executable="${BUILD_DIR}/bin/${build_type}/toolkit_tests"
  [[ -f "${test_executable}" || -f "${test_executable}.exe" ]] ||
    die "test executable not found in ${BUILD_DIR}/bin/${build_type}; build it first"
  command=("${test_executable}")
  if [[ -n "${filter}" ]]; then
    command+=("--gtest_filter=${filter}")
  fi
fi
if [[ ${#runner_args[@]} -gt 0 ]]; then
  command+=("${runner_args[@]}")
fi

echo "==> Running: ${command[*]}"
# exec replaces this script with the test runner, so its exit status becomes the script's.
exec "${command[@]}"
