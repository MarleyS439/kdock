#!/usr/bin/env bash
# SPDX-License-Identifier: LicenseRef-KDock-Proprietary
#
# KDock installer for distributions without the Arch package.
# Builds the official source code and installs it for the current user only
# (default prefix: ~/.local). It never runs sudo: when build dependencies are
# missing, it prints the command to install them and stops.
#
#   curl -fsSL https://raw.githubusercontent.com/MarleyS439/kdock/main/install.sh | bash
#   curl -fsSL https://raw.githubusercontent.com/MarleyS439/kdock/main/install.sh | bash -s -- --uninstall
#
# Options:
#   --dry-run        show what would be done, change nothing
#   --yes, -y        do not ask for confirmation
#   --uninstall      remove a previous installation made by this script
#   --ref REF        branch or tag to build (default: main)
#   --source DIR     build from a local checkout instead of cloning
#   --prefix DIR     install prefix (default: ~/.local)
#   --help, -h       show this help
set -euo pipefail

REPO_URL="https://github.com/MarleyS439/kdock.git"
REF="main"
PREFIX="${HOME}/.local"
SOURCE_DIR=""
DRY_RUN=0
ASSUME_YES=0
ACTION="install"
work=""

if [ -t 2 ]; then
  C_BLUE=$'\033[1;34m' C_YELLOW=$'\033[1;33m' C_RED=$'\033[1;31m' C_OFF=$'\033[0m'
else
  C_BLUE="" C_YELLOW="" C_RED="" C_OFF=""
fi
say() { printf '%s==>%s %s\n' "$C_BLUE" "$C_OFF" "$*"; }
warn() { printf '%swarning:%s %s\n' "$C_YELLOW" "$C_OFF" "$*" >&2; }
die() { printf '%serror:%s %s\n' "$C_RED" "$C_OFF" "$*" >&2; exit 1; }

usage() {
  cat <<'USAGE'
KDock installer: builds the official source code and installs it for the
current user (default prefix: ~/.local). It never runs sudo.

Usage: install.sh [options]
  --dry-run        show what would be done, change nothing
  --yes, -y        do not ask for confirmation
  --uninstall      remove a previous installation made by this script
  --ref REF        branch or tag to build (default: main)
  --source DIR     build from a local checkout instead of cloning
  --prefix DIR     install prefix (default: ~/.local)
  --help, -h       show this help
USAGE
}

# Prints (dry run) or runs a command.
run() {
  if [ "$DRY_RUN" -eq 1 ]; then
    printf '   [dry-run] %s\n' "$*"
  else
    "$@"
  fi
}

while [ $# -gt 0 ]; do
  case "$1" in
    --dry-run) DRY_RUN=1 ;;
    --yes|-y) ASSUME_YES=1 ;;
    --uninstall) ACTION="uninstall" ;;
    --ref) [ $# -ge 2 ] || die "--ref needs a value"; REF="$2"; shift ;;
    --ref=*) REF="${1#*=}" ;;
    --source) [ $# -ge 2 ] || die "--source needs a value"; SOURCE_DIR="$2"; shift ;;
    --source=*) SOURCE_DIR="${1#*=}" ;;
    --prefix) [ $# -ge 2 ] || die "--prefix needs a value"; PREFIX="$2"; shift ;;
    --prefix=*) PREFIX="${1#*=}" ;;
    --help|-h) usage; exit 0 ;;
    *) die "unknown option: $1 (see --help)" ;;
  esac
  shift
done

[ "$(id -u)" -ne 0 ] || die "do not run this installer as root; it installs KDock for your user only"
case "$PREFIX" in /*) ;; *) PREFIX="$PWD/$PREFIX" ;; esac
PREFIX="${PREFIX%/}"
STATE_DIR="$PREFIX/share/kdock"
MANIFEST="$STATE_DIR/install_manifest.txt"

confirm() {
  [ "$ASSUME_YES" -eq 1 ] && return 0
  [ "$DRY_RUN" -eq 1 ] && return 0
  if [ -r /dev/tty ] && [ -w /dev/tty ]; then
    printf '%s [Y/n] ' "$1" > /dev/tty
    local answer=""
    read -r answer < /dev/tty || true
    case "$answer" in ""|y|Y|yes|YES|s|S|sim) return 0 ;; *) return 1 ;; esac
  fi
  die "no terminal to ask for confirmation; run again with --yes"
}

refresh_desktop_caches() {
  command -v update-desktop-database >/dev/null 2>&1 && run update-desktop-database -q "$PREFIX/share/applications" 2>/dev/null || true
  command -v gtk-update-icon-cache >/dev/null 2>&1 && [ -f "$PREFIX/share/icons/hicolor/index.theme" ] && run gtk-update-icon-cache -q -t "$PREFIX/share/icons/hicolor" 2>/dev/null || true
  command -v kbuildsycoca6 >/dev/null 2>&1 && run kbuildsycoca6 --noincremental >/dev/null 2>&1 || true
}

# ---------------------------------------------------------------- uninstall
uninstall() {
  if [ ! -f "$MANIFEST" ]; then
    say "KDock is not installed in $PREFIX by this script (no $MANIFEST). Nothing to do."
    return 0
  fi
  say "Removing KDock from $PREFIX"
  while IFS= read -r file || [ -n "$file" ]; do
    [ -n "$file" ] || continue
    case "$file" in "$PREFIX"/*) ;; *) warn "skipping path outside the prefix: $file"; continue ;; esac
    if [ -e "$file" ] || [ -L "$file" ]; then
      run rm -f -- "$file"
    fi
  done < "$MANIFEST"
  run rm -f -- "$MANIFEST"
  run rmdir -- "$STATE_DIR" 2>/dev/null || true
  refresh_desktop_caches
  if [ "$DRY_RUN" -eq 1 ]; then
    say "Dry run finished: nothing was changed."
  else
    say "KDock was removed."
  fi
}

# ------------------------------------------------------------ dependencies
detect_distro() {
  local id="" like=""
  if [ -r /etc/os-release ]; then
    # shellcheck disable=SC1091
    id="$(. /etc/os-release && echo "${ID:-}")"
    # shellcheck disable=SC1091
    like="$(. /etc/os-release && echo "${ID_LIKE:-}")"
  fi
  case " $id $like " in
    *" arch "*|*" archlinux "*|*" cachyos "*|*" endeavouros "*|*" manjaro "*) echo arch ;;
    *" debian "*|*" ubuntu "*) echo debian ;;
    *" fedora "*|*" rhel "*) echo fedora ;;
    *" opensuse "*|*" suse "*|*" opensuse-tumbleweed "*) echo opensuse ;;
    *) echo unknown ;;
  esac
}

print_dep_commands() {
  local distro="$1"
  echo
  echo "Install the build dependencies with the command for your distribution, then run this installer again:"
  echo
  case "$distro" in
    arch)
      echo "  sudo pacman -S --needed git base-devel cmake extra-cmake-modules ninja gettext qt6-base qt6-declarative kirigami qqc2-desktop-style kcoreaddons ki18n kdbusaddons kstatusnotifieritem kiconthemes kwindowsystem breeze-icons"
      echo
      echo "  (On Arch Linux you can also install the ready-made package from https://github.com/MarleyS439/kdock/releases/latest)"
      ;;
    debian)
      echo "  sudo apt install git g++ cmake extra-cmake-modules ninja-build gettext qt6-base-dev qt6-declarative-dev libkirigami-dev libkf6coreaddons-dev libkf6i18n-dev libkf6dbusaddons-dev libkf6statusnotifieritem-dev libkf6iconthemes-dev libkf6windowsystem-dev qml6-module-org-kde-kirigami qml6-module-org-kde-desktop qml6-module-qtquick-controls qml6-module-qtquick-layouts qml6-module-qtquick-templates qml6-module-qtqml-workerscript"
      echo
      echo "  (KDE Frameworks 6.8 or newer is required: Debian 13, Ubuntu 25.04 or newer, KDE neon.)"
      ;;
    fedora)
      echo "  sudo dnf install git gcc-c++ cmake extra-cmake-modules ninja-build gettext qt6-qtbase-devel qt6-qtdeclarative-devel kf6-kirigami-devel kf6-qqc2-desktop-style kf6-kcoreaddons-devel kf6-ki18n-devel kf6-kdbusaddons-devel kf6-kstatusnotifieritem-devel kf6-kiconthemes-devel kf6-kwindowsystem-devel"
      ;;
    opensuse)
      echo "  sudo zypper install git gcc-c++ cmake kf6-extra-cmake-modules ninja gettext-tools qt6-base-devel qt6-declarative-devel kf6-kirigami-devel kf6-qqc2-desktop-style kf6-kcoreaddons-devel kf6-ki18n-devel kf6-kdbusaddons-devel kf6-kstatusnotifieritem-devel kf6-kiconthemes-devel kf6-kwindowsystem-devel"
      ;;
    *)
      echo "  Install: git, a C++20 compiler, CMake >= 3.22, Extra CMake Modules >= 6.8, gettext,"
      echo "  Qt >= 6.6 (Base, Declarative) and the KDE Frameworks >= 6.8 development files for"
      echo "  Kirigami, CoreAddons, I18n, DBusAddons, StatusNotifierItem, IconThemes, WindowSystem,"
      echo "  plus the qqc2-desktop-style runtime."
      ;;
  esac
  echo
}

# Quick checks for the tools; CMake then checks the Qt/KDE libraries precisely.
check_tools() {
  local missing=()
  command -v git >/dev/null 2>&1 || [ -n "$SOURCE_DIR" ] || missing+=(git)
  command -v cmake >/dev/null 2>&1 || missing+=(cmake)
  command -v c++ >/dev/null 2>&1 || command -v g++ >/dev/null 2>&1 || command -v clang++ >/dev/null 2>&1 || missing+=("C++ compiler")
  command -v msgfmt >/dev/null 2>&1 || missing+=("gettext (msgfmt)")
  command -v ninja >/dev/null 2>&1 || command -v make >/dev/null 2>&1 || missing+=("ninja or make")
  if [ ${#missing[@]} -gt 0 ]; then
    printf '%s\n' "${missing[@]}"
    return 1
  fi
  if command -v cmake >/dev/null 2>&1; then
    local v
    v="$(cmake --version | sed -n 's/^cmake version \([0-9]*\.[0-9]*\).*/\1/p')"
    if [ -n "$v" ] && [ "$(printf '%s\n3.22\n' "$v" | sort -V | head -n1)" != "3.22" ]; then
      echo "cmake >= 3.22 (found $v)"
      return 1
    fi
  fi
  return 0
}

check_docker() {
  if ! command -v docker >/dev/null 2>&1; then
    warn "the docker command was not found. KDock needs Docker at runtime (package docker, docker.io, docker-ce or moby-engine, depending on the distribution)."
  elif ! timeout 10 docker info >/dev/null 2>&1; then
    warn "Docker is installed but not reachable right now. Start the service (sudo systemctl start docker) and make sure your user may use it (docker group or rootless Docker); see the README."
  fi
}

# ------------------------------------------------------------------ install
install_kdock() {
  local distro missing mode=""
  distro="$(detect_distro)"
  [ "$DRY_RUN" -eq 1 ] && mode=", dry run: nothing will be changed"
  say "KDock installer (prefix: $PREFIX$mode)"

  if ! missing="$(check_tools)"; then
    warn "missing build tools:"
    while IFS= read -r item; do printf '   - %s\n' "$item" >&2; done <<< "$missing"
    print_dep_commands "$distro"
    if [ "$DRY_RUN" -eq 1 ]; then
      say "Dry run: stopping here because of missing tools."
      return 0
    fi
    exit 1
  fi
  say "Build tools found."
  check_docker

  if [ -f "$MANIFEST" ]; then
    say "An existing installation was found; it will be updated."
  fi
  confirm "Build KDock and install it into $PREFIX?" || die "cancelled"

  local src build
  if [ "$DRY_RUN" -eq 1 ]; then
    work="/tmp/kdock-install.XXXXXX"
  else
    work="$(mktemp -d "${TMPDIR:-/tmp}/kdock-install.XXXXXX")"
    trap 'rm -rf -- "$work"' EXIT
  fi
  build="$work/build"

  if [ -n "$SOURCE_DIR" ]; then
    src="$(cd "$SOURCE_DIR" && pwd)"
    [ -f "$src/CMakeLists.txt" ] || die "$src does not look like a KDock checkout"
    say "Using the local source in $src"
  else
    src="$work/src"
    say "Downloading KDock ($REF)"
    run git clone --quiet --depth 1 --branch "$REF" "$REPO_URL" "$src"
  fi

  local generator=()
  command -v ninja >/dev/null 2>&1 && generator=(-G Ninja)

  say "Configuring"
  if ! run cmake -S "$src" -B "$build" "${generator[@]}" \
      -DCMAKE_BUILD_TYPE=Release \
      -DCMAKE_INSTALL_PREFIX="$PREFIX" \
      -DBUILD_TESTING=OFF; then
    warn "CMake could not find every library KDock needs (see the messages above)."
    print_dep_commands "$distro"
    exit 1
  fi

  say "Building"
  run cmake --build "$build" --parallel

  say "Installing into $PREFIX"
  if [ -f "$MANIFEST" ]; then
    # Remove files from the previous version that the new one no longer installs.
    run cp -- "$MANIFEST" "$work/previous_manifest.txt"
  fi
  run cmake --install "$build"
  run mkdir -p "$STATE_DIR"
  run cp -- "$build/install_manifest.txt" "$MANIFEST"
  if [ "$DRY_RUN" -eq 0 ] && [ -f "$work/previous_manifest.txt" ]; then
    while IFS= read -r old || [ -n "$old" ]; do
      case "$old" in "$PREFIX"/*) ;; *) continue ;; esac
      grep -Fxq -- "$old" "$MANIFEST" || rm -f -- "$old"
    done < "$work/previous_manifest.txt"
  fi
  refresh_desktop_caches

  if [ "$DRY_RUN" -eq 1 ]; then
    say "Dry run finished: nothing was changed."
    return 0
  fi
  say "KDock is installed. Open it from the application menu or run: $PREFIX/bin/kdock"
  case ":$PATH:" in
    *":$PREFIX/bin:"*) ;;
    *) warn "$PREFIX/bin is not in your PATH; add it to run 'kdock' from a terminal." ;;
  esac
  echo "   To remove it: curl -fsSL https://raw.githubusercontent.com/MarleyS439/kdock/main/install.sh | bash -s -- --uninstall"
}

case "$ACTION" in
  uninstall)
    confirm "Remove KDock from $PREFIX?" || die "cancelled"
    uninstall
    ;;
  install) install_kdock ;;
esac
