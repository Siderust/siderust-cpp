#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
# shellcheck source=scripts/lib.sh
source "${SCRIPT_DIR}/lib.sh"

MODE="check"
DOCKER_MODE="auto"

usage() {
  cat <<EOF
Usage: $(basename "$0") [--check|--fix] [--docker|--no-docker]

Options:
  --check   Verify formatting and run clang-tidy checks (default)
  --fix     Apply clang-format changes in place, then run clang-tidy checks
  --docker  Run lint inside the Docker lint image
  --no-docker
            Run directly on the host, using host-installed dependencies
  --help    Show this help

Environment:
  SIDERUST_CPP_LINT_IMAGE   Docker image tag to build/use (default: siderust-cpp:lint)
EOF
}

running_in_docker() {
  [[ "${SIDERUST_CPP_LINT_IN_DOCKER:-}" == "1" || -f /.dockerenv ]]
}

docker_mount_root() {
  local mount_root="${REPO_ROOT}"

  if [[ -f "${REPO_ROOT}/.git" ]]; then
    local gitdir
    gitdir="$(sed -n 's/^gitdir: //p' "${REPO_ROOT}/.git" | head -1)"
    if [[ -n "${gitdir}" ]]; then
      local gitdir_abs
      if [[ "${gitdir}" = /* ]]; then
        gitdir_abs="$(realpath -m "${gitdir}")"
      else
        gitdir_abs="$(realpath -m "${REPO_ROOT}/${gitdir}")"
      fi

      while [[ "${gitdir_abs}" != "${mount_root}" && "${gitdir_abs}" != "${mount_root}/"* ]]; do
        local parent
        parent="$(dirname "${mount_root}")"
        if [[ "${parent}" == "${mount_root}" ]]; then
          break
        fi
        mount_root="${parent}"
      done
    fi
  fi

  printf '%s\n' "${mount_root}"
}

run_lint_in_docker() {
  require_cmd docker
  require_cmd realpath

  local image="${SIDERUST_CPP_LINT_IMAGE:-siderust-cpp:lint}"
  local mount_root
  mount_root="$(docker_mount_root)"

  header "Lint: Docker image (${image})"
  docker build -f Dockerfile.lint -t "${image}" .

  local -a docker_flags=(
    --rm
    -e SIDERUST_CPP_LINT_IN_DOCKER=1
    -e CARGO_HOME=/tmp/cargo
    -e HOME=/tmp
    -e "CARGO_TERM_COLOR=${CARGO_TERM_COLOR:-always}"
    -v "${mount_root}:${mount_root}"
    -w "${REPO_ROOT}"
    --user "$(id -u):$(id -g)"
  )

  if [[ -t 1 ]]; then
    docker_flags+=(-t)
  fi

  docker run "${docker_flags[@]}" "${image}" ./scripts/lint.sh --no-docker "--${MODE}"
}

while [[ $# -gt 0 ]]; do
  case "$1" in
    --check)
      MODE="check"
      shift
      ;;
    --fix)
      MODE="fix"
      shift
      ;;
    --docker)
      DOCKER_MODE="always"
      shift
      ;;
    --no-docker)
      DOCKER_MODE="never"
      shift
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

if [[ "${DOCKER_MODE}" == "always" ]] || {
  [[ "${DOCKER_MODE}" == "auto" ]] && ! running_in_docker
}; then
  run_lint_in_docker
  exit 0
fi

require_cmd git
require_cmd cmake
require_cmd clang-format
require_cmd clang-tidy

header "Lint: clang-format (${MODE})"
cpp_like_output="$(git ls-files '*.hpp' '*.cpp')" || {
  fail "Unable to list tracked C++ files"
  exit 1
}
mapfile -t cpp_like_files <<<"${cpp_like_output}"
if [[ ${#cpp_like_files[@]} -eq 1 && -z "${cpp_like_files[0]}" ]]; then
  cpp_like_files=()
fi

if [[ ${#cpp_like_files[@]} -eq 0 ]]; then
  warn "No C++ files found"
else
  if [[ "${MODE}" == "fix" ]]; then
    clang-format -i "${cpp_like_files[@]}"
    ok "Applied clang-format fixes"
  else
    clang-format --dry-run --Werror "${cpp_like_files[@]}"
    ok "clang-format check passed"
  fi
fi

header "Lint: clang-tidy"
ensure_fresh_cmake_build_dir "build" "${REPO_ROOT}"
cmake -S . -B build -G Ninja -DSIDERUST_BUILD_DOCS=OFF -DCMAKE_EXPORT_COMPILE_COMMANDS=ON >/dev/null

cpp_output="$(git ls-files '*.cpp')" || {
  fail "Unable to list tracked C++ source files"
  exit 1
}
mapfile -t cpp_files <<<"${cpp_output}"
if [[ ${#cpp_files[@]} -eq 1 && -z "${cpp_files[0]}" ]]; then
  cpp_files=()
fi

if [[ ${#cpp_files[@]} -eq 0 ]]; then
  warn "No C++ source files found"
  exit 0
fi

for file in "${cpp_files[@]}"; do
  echo "Running clang-tidy on ${file}"
  clang-tidy -p build --warnings-as-errors='*' "${file}"
done
ok "clang-tidy checks passed"
