#!/usr/bin/env bash
# SPDX-License-Identifier: LicenseRef-KDock-Proprietary
# Regenerates docs/screenshots/*.png from the built-in sample data, in Breeze
# Light and Breeze Dark, with the English interface and without touching the
# user's own settings or the real Docker host (the screenshot mode always uses
# the sample data).
# Usage: tools/screenshots.sh [path/to/kdock]
set -euo pipefail

repo="$(cd "$(dirname "$0")/.." && pwd)"
bin="${1:-$repo/build/bin/kdock}"
out="$repo/docs/screenshots"
mkdir -p "$out"

if [ ! -x "$bin" ]; then
  echo "kdock binary not found: $bin (build it first)" >&2
  exit 1
fi

pages=(
  "containers:containers"
  "images:images"
  "volumes:volumes"
  "networks:networks"
  "system:system"
  "logs:logs"
)

for scheme in BreezeLight BreezeDark; do
  suffix=$([ "$scheme" = BreezeDark ] && echo "-dark" || echo "")
  tmp="$(mktemp -d)"
  trap 'rm -rf "$tmp"' EXIT
  mkdir -p "$tmp/config" "$tmp/data" "$tmp/cache" "$tmp/runtime"
  chmod 700 "$tmp/runtime"
  {
    cat "/usr/share/color-schemes/$scheme.colors"
    printf '\n[Icons]\nTheme=%s\n' "$([ "$scheme" = BreezeDark ] && echo breeze-dark || echo breeze)"
    printf '\n[General]\nfont=Noto Sans,10,-1,5,400,0,0,0,0,0,0,0,0,0,0,1\nsmallestReadableFont=Noto Sans,8,-1,5,400,0,0,0,0,0,0,0,0,0,0,1\n'
    printf '\n[KDE]\nwidgetStyle=Breeze\n'
  } > "$tmp/config/kdeglobals"

  for entry in "${pages[@]}"; do
    name="${entry%%:*}"
    section="${entry#*:}"
    env -i HOME="$tmp" PATH="$PATH" \
      XDG_CONFIG_HOME="$tmp/config" XDG_DATA_HOME="$tmp/data" XDG_CACHE_HOME="$tmp/cache" XDG_RUNTIME_DIR="$tmp/runtime" \
      XDG_DATA_DIRS="${XDG_DATA_DIRS:-/usr/local/share:/usr/share}" \
      LANG=en_US.UTF-8 LANGUAGE=en LC_ALL=en_US.UTF-8 \
      QT_QPA_PLATFORM=offscreen QT_QPA_PLATFORMTHEME=kde QT_NO_XDG_DESKTOP_PORTAL=1 \
      KDOCK_SCREENSHOT="$out/$name$suffix.png" KDOCK_SCREENSHOT_SECTION="$section" \
      timeout 60 dbus-run-session -- "$bin" >/dev/null 2>&1 </dev/null || true
    if [ -s "$out/$name$suffix.png" ]; then
      echo "$out/$name$suffix.png"
    else
      echo "failed: $name$suffix" >&2
    fi
  done
  rm -rf "$tmp"
  trap - EXIT
done
