#!/usr/bin/env bash
# Gets Setsmith ready to make cards on Linux (Claude cloud sessions; Ubuntu 24.04, run as root).
# Works in a copy of the repo at /opt/setsmith (SETSMITH_APP), outside the session's clone, so a cloud environment's
# setup script can prepare it once and later sessions start from the saved result (tools/linux/README.md).
# Builds the exe, the template data and Linux copies of the PowerShell tools there.
# The Windows scripts stay the source: they are copied and adjusted here, never edited. Finished steps are skipped, and after
# a code change only the changed files are compiled.
# Usage: tools/linux/setup.sh   then   tools/linux/card.sh -Game magic -CardFile card.txt [-Art art.png]
set -euo pipefail

CLONE="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
REPO="${SETSMITH_APP:-/opt/setsmith}"
HERE="$REPO/tools/linux"
WORK="$REPO/build/linux"
PACK="$WORK/pack"
PACK_URL=https://github.com/MagicSetEditorPacks/M15-Magic-Pack
# June 2025: the newest pack version that every patch in make-slim-data.ps1 matches. Later ones do not.
PACK_COMMIT=c5941f6
# 7.2 is the last PowerShell whose System.Drawing still runs on Linux.
PWSH_VERSION=7.2.24
export DOTNET_SYSTEM_GLOBALIZATION_INVARIANT=1 POWERSHELL_TELEMETRY_OPTOUT=1
mkdir -p "$WORK"
rm -f "$WORK/ready"

# Runs one step and prints how long it took.
step() { local t=$SECONDS; "$1"; echo "  $1: $((SECONDS - t)) s"; }

# Copies the clone over the work copy. Compares contents, so unchanged files keep their date and are not compiled again.
copy_repo() {
  rsync -rlpc --delete --exclude=/build --exclude=/.git --exclude=/cards --exclude=/out "$CLONE/" "$REPO/"
}

# Libraries, fonts tool, virtual display and image tools.
install_packages() {
  dpkg -s rsync libwxgtk3.2-dev libboost-regex-dev libhunspell-dev libgdiplus xvfb python3-pil fontconfig ninja-build cmake g++ >/dev/null 2>&1 && return
  apt-get update -qq
  DEBIAN_FRONTEND=noninteractive apt-get install -y -qq libwxgtk3.2-dev libboost-regex-dev libhunspell-dev \
    rsync pkg-config libgdiplus xvfb python3-pil fontconfig ninja-build cmake g++ >/dev/null
}

# PowerShell, with its Linux image support switched on.
install_pwsh() {
  [ -x "$WORK/pwsh/pwsh" ] && return
  mkdir -p "$WORK/pwsh"
  curl -fsSL "https://github.com/PowerShell/PowerShell/releases/download/v$PWSH_VERSION/powershell-$PWSH_VERSION-linux-x64.tar.gz" | tar xz -C "$WORK/pwsh"
  python3 - "$WORK/pwsh/pwsh.runtimeconfig.json" <<'PY'
import json, sys
p = sys.argv[1]; d = json.load(open(p))
d["runtimeOptions"].setdefault("configProperties", {})["System.Drawing.EnableUnixSupport"] = True
json.dump(d, open(p, "w"), indent=1)
PY
  chmod +x "$WORK/pwsh/pwsh"
}

# Compiles build/setsmith.
build_exe() {
  cmake -S "$REPO" -B "$REPO/build" -G Ninja -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_PROJECT_setsmith_INCLUDE="$HERE/compat.cmake" >"$WORK/cmake.log" 2>&1 || { tail -5 "$WORK/cmake.log"; exit 1; }
  ninja -C "$REPO/build" >"$WORK/build.log" || { grep -m5 error: "$WORK/build.log"; exit 1; }
}

# Downloads only the packages and fonts Setsmith uses from the M15 pack.
fetch_pack() {
  [ -f "$PACK/.ready" ] && [ -d "$PACK/Magic - Fonts" ] && return
  [ -d "$PACK/.git" ] || git clone -q --filter=blob:none --no-checkout --shallow-since=2025-06-01 "$PACK_URL" "$PACK"
  local dirs=("Magic - Fonts" data/dictionaries)
  local p; for p in magic.mse-game magic-m15.mse-style magic-m15-{mainframe-planeswalker,mainframe-tokens,saga,mainframe-dfc,adventure,altered,showcase-etched-foil,treasure-maps}.mse-style \
    magic-{blends,modules,default-image,mainframe-extras,pride,watermarks}.mse-include magic-mana-{large,small}.mse-symbol-font; do dirs+=("data/$p"); done
  git -C "$PACK" sparse-checkout set --cone "${dirs[@]}"
  git -C "$PACK" checkout -q "$PACK_COMMIT"
  # libgdiplus ignores the transparency of RGB and palette PNGs, which turns the frames black.
  python3 "$HERE/rgba.py" "$PACK/data/magic-modules.mse-include"
  touch "$PACK/.ready"
}

# Installs the card fonts for this user, with kerning off because it misplaces letters on Linux (the "Ve" in a title).
install_fonts() {
  mkdir -p ~/.fonts/setsmith
  find "$PACK/Magic - Fonts" -maxdepth 1 -iname '*.[to]tf' -exec cp -u {} ~/.fonts/setsmith/ \;
  find "$REPO/templates/fonts" -iname '*.[to]tf' -exec cp -u {} ~/.fonts/setsmith/ \;
  mkdir -p ~/.config/fontconfig/conf.d
  printf '%s\n' '<?xml version="1.0"?><!DOCTYPE fontconfig SYSTEM "fonts.dtd">' \
    '<fontconfig><match target="font"><edit name="fontfeatures" mode="append"><string>kern off</string></edit></match></fontconfig>' \
    > ~/.config/fontconfig/conf.d/90-setsmith-no-kerning.conf
  fc-cache
}

# Copies the PowerShell tools and builds the template data with them.
build_data() {
  rm -rf "$WORK/tools"; cp -r "$REPO/tools" "$WORK/tools"
  ln -sfn "$REPO/data" "$WORK/data"; ln -sfn "$REPO/templates" "$WORK/templates"
  python3 "$HERE/adapt.py" "$WORK/tools" "$REPO/build/setsmith"
  local stamp; stamp="$(cat "$REPO"/tools/make-*.ps1 "$HERE"/*.py <(find "$REPO/templates" -type f -exec md5sum {} + | sort) | md5sum)"
  if [ "$(cat "$WORK/data.stamp" 2>/dev/null)" != "$stamp" ]; then
    "$WORK/pwsh/pwsh" -NoProfile -File "$WORK/tools/make-slim-data.ps1" -Source "$PACK/data" -Output "$REPO/build/data" >"$WORK/data.log" 2>&1 \
      || { tail -5 "$WORK/data.log"; exit 1; }
    echo "$stamp" >"$WORK/data.stamp"
  fi
  mkdir -p ~/.setsmith; ln -sfn "$REPO/build/data" ~/.setsmith/data
}

step install_packages
step copy_repo
# The compile and the downloads do not depend on each other.
step build_exe & exe=$!
step install_pwsh
step fetch_pack
step install_fonts
step build_data
wait $exe
touch "$WORK/ready"
echo "Setsmith is ready in $SECONDS s: tools/linux/card.sh"
