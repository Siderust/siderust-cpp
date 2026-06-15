#!/usr/bin/env bash
set -euo pipefail

QTTY_CPP_VERSION="${QTTY_CPP_VERSION:-0.4.5}"
TEMPOCH_CPP_VERSION="${TEMPOCH_CPP_VERSION:-0.5.4}"
SIDERUST_PACKAGE_BASE_URL="${SIDERUST_PACKAGE_BASE_URL:-https://siderust.org}"

tmp_dir="$(mktemp -d)"
cleanup() {
  rm -rf "${tmp_dir}"
}
trap cleanup EXIT

run_privileged() {
  if [[ "$(id -u)" -eq 0 ]]; then
    "$@"
  elif command -v sudo >/dev/null 2>&1; then
    sudo "$@"
  else
    echo "This installer needs root privileges or sudo to install system packages." >&2
    return 1
  fi
}

download() {
  local url="$1"
  local output="$2"
  echo "Downloading ${url}"
  curl -fsSL "${url}" -o "${output}"
}

if command -v apt-get >/dev/null 2>&1 && command -v dpkg >/dev/null 2>&1; then
  qtty_pkg="${tmp_dir}/qtty-cpp_${QTTY_CPP_VERSION}_amd64.deb"
  tempoch_pkg="${tmp_dir}/tempoch-cpp_${TEMPOCH_CPP_VERSION}_amd64.deb"
  download "${SIDERUST_PACKAGE_BASE_URL}/apt/qtty-cpp_${QTTY_CPP_VERSION}_amd64.deb" "${qtty_pkg}"
  download "${SIDERUST_PACKAGE_BASE_URL}/apt/tempoch-cpp_${TEMPOCH_CPP_VERSION}_amd64.deb" "${tempoch_pkg}"
  run_privileged apt-get install -y --no-install-recommends "${qtty_pkg}" "${tempoch_pkg}"
elif command -v rpm >/dev/null 2>&1; then
  qtty_pkg="${tmp_dir}/qtty-cpp-${QTTY_CPP_VERSION}-1.x86_64.rpm"
  tempoch_pkg="${tmp_dir}/tempoch-cpp-${TEMPOCH_CPP_VERSION}-1.x86_64.rpm"
  download "${SIDERUST_PACKAGE_BASE_URL}/rpm/qtty-cpp-${QTTY_CPP_VERSION}-1.x86_64.rpm" "${qtty_pkg}"
  download "${SIDERUST_PACKAGE_BASE_URL}/rpm/tempoch-cpp-${TEMPOCH_CPP_VERSION}-1.x86_64.rpm" "${tempoch_pkg}"
  if command -v dnf >/dev/null 2>&1; then
    run_privileged dnf install -y "${qtty_pkg}" "${tempoch_pkg}"
  elif command -v yum >/dev/null 2>&1; then
    run_privileged yum install -y "${qtty_pkg}" "${tempoch_pkg}"
  else
    run_privileged rpm -Uvh "${qtty_pkg}" "${tempoch_pkg}"
  fi
else
  echo "Unsupported package manager. Install qtty-cpp and tempoch-cpp manually, then pass their prefix through CMAKE_PREFIX_PATH if needed." >&2
  exit 1
fi
