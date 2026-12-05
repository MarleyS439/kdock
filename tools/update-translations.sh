#!/usr/bin/env bash
# SPDX-License-Identifier: LicenseRef-KDock-Proprietary
# Extracts every i18n string from the C++ and QML sources into po/kdock.pot
# and merges it into each po/<lang>/kdock.po. Translate the new or fuzzy
# entries afterwards and check with: msgfmt -c --statistics -o /dev/null po/<lang>/kdock.po
set -euo pipefail

repo="$(cd "$(dirname "$0")/.." && pwd)"
cd "$repo"
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT

version="$(sed -n 's/^project(kdock VERSION \([0-9.]*\) .*/\1/p' CMakeLists.txt)"
common=(--from-code=UTF-8 --add-comments=TRANSLATORS --sort-by-file --package-name=kdock --package-version="$version"
        --msgid-bugs-address=https://github.com/MarleyS439/kdock/issues --copyright-holder=MarleyS439)
# shellcheck disable=SC2054 # commas are part of the xgettext keyword specs
keywords=(-ki18n:1 -ki18nc:1c,2 -ki18np:1,2 -ki18ncp:1c,2,3
          -kki18n:1 -kki18nc:1c,2 -kki18np:1,2 -kki18ncp:1c,2,3
          -kxi18n:1 -kxi18nc:1c,2 -kxi18np:1,2 -kxi18ncp:1c,2,3
          -kI18N_NOOP:1 -kI18NC_NOOP:1c,2)

find src -name '*.cpp' -o -name '*.h' | LC_ALL=C sort > "$tmp/cpp.list"
find src -name '*.qml' | LC_ALL=C sort > "$tmp/qml.list"

xgettext "${common[@]}" -C --kde "${keywords[@]}" -f "$tmp/cpp.list" -o "$tmp/cpp.pot"
xgettext "${common[@]}" -L JavaScript -ki18n:1 -ki18nc:1c,2 -ki18np:1,2 -ki18ncp:1c,2,3 \
    -kxi18n:1 -kxi18nc:1c,2 -kxi18np:1,2 -kxi18ncp:1c,2,3 -f "$tmp/qml.list" -o "$tmp/qml.pot"
msgcat --use-first "$tmp/cpp.pot" "$tmp/qml.pot" -o po/kdock.pot
sed -i "1s/.*/# Translation template for KDock./; s/^# Copyright (C) YEAR MarleyS439/# Copyright (C) 2026 MarleyS439/" po/kdock.pot
sed -i 's/^"Content-Type: text\/plain; charset=CHARSET\\n"/"Content-Type: text\/plain; charset=UTF-8\\n"/' po/kdock.pot

for po in po/*/kdock.po; do
  msgmerge --quiet --update --backup=none --previous "$po" po/kdock.pot
  printf '%s: ' "$po"
  msgfmt -c --statistics -o /dev/null "$po"
done
