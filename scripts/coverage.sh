#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
# shellcheck source=scripts/lib.sh
source "${SCRIPT_DIR}/lib.sh"

BUILD_DIR="build-coverage"
PARALLEL_LEVEL="${CMAKE_BUILD_PARALLEL_LEVEL:-2}"
COVERAGE_THRESHOLD="${SIDERUST_CPP_COVERAGE_THRESHOLD:-90}"

usage() {
  cat <<EOF
Usage: $(basename "$0") [--build-dir DIR] [--parallel N] [--threshold PERCENT]
EOF
}

while [[ $# -gt 0 ]]; do
  case "$1" in
    --build-dir)
      BUILD_DIR="$2"
      shift 2
      ;;
    --parallel)
      PARALLEL_LEVEL="$2"
      shift 2
      ;;
    --threshold)
      COVERAGE_THRESHOLD="$2"
      shift 2
      ;;
    --help|-h)
      usage
      exit 0
      ;;
    *)
      fail "Unknown argument: $1"
      usage
      exit 1
      ;;
  esac
done

ensure_repo_root
require_cmd cmake
require_cmd ninja
require_cmd ctest
require_cmd gcovr

header "Configure: coverage (${BUILD_DIR})"
ensure_fresh_cmake_build_dir "${BUILD_DIR}" "${REPO_ROOT}"
cmake -S . -B "${BUILD_DIR}" -G Ninja \
  -DSIDERUST_BUILD_DOCS=OFF \
  -DSIDERUST_CPP_BUILD_EXAMPLES=OFF \
  -DSIDERUST_CPP_BUILD_BENCHES=OFF \
  -DCMAKE_BUILD_TYPE=Debug \
  -DCMAKE_CXX_FLAGS="--coverage" \
  -DCMAKE_EXE_LINKER_FLAGS="--coverage"

header "Build: coverage tests"
CMAKE_BUILD_PARALLEL_LEVEL="${PARALLEL_LEVEL}" cmake --build "${BUILD_DIR}" --target test_siderust

header "Test: coverage"
find "${BUILD_DIR}" -name '*.gcda' -delete
ctest --test-dir "${BUILD_DIR}" --output-on-failure -L siderust_cpp
find "${BUILD_DIR}/CMakeFiles" -path '*/CompilerId*/*' \( -name '*.gcno' -o -name '*.gcda' \) -delete

header "Coverage: gcovr"
mkdir -p coverage_html
gcovr "${BUILD_DIR}" \
  --root . \
  --gcov-object-directory "${BUILD_DIR}" \
  --filter 'include/siderust/.*' \
  --exclude "${BUILD_DIR}/.*" \
  --exclude 'siderust/.*' \
  --exclude 'tests/.*' \
  --exclude 'examples/.*' \
  --xml \
  --output coverage.xml \
  --fail-under-line "${COVERAGE_THRESHOLD}"

gcovr "${BUILD_DIR}" \
  --root . \
  --gcov-object-directory "${BUILD_DIR}" \
  --filter 'include/siderust/.*' \
  --exclude "${BUILD_DIR}/.*" \
  --exclude 'siderust/.*' \
  --exclude 'tests/.*' \
  --exclude 'examples/.*' \
  --html-details \
  --output coverage_html/index.html

ok "Coverage is at or above ${COVERAGE_THRESHOLD}%"
