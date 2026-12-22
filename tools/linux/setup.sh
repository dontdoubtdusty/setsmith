#!/usr/bin/env bash
# Gets Setsmith ready to make cards on Linux (Claude cloud sessions; Ubuntu 24.04, run as root).
# Builds the exe, the template data and Linux copies of the PowerShell tools, all in the git-ignored build/.
# The Windows scripts stay the source: they are copied and adjusted here, never edited. Finished steps are skipped.
# Usage: tools/linux/setup.sh   then   tools/linux/card.sh -Game magic -CardFile card.txt [-Art art.png]
set -euo pipefail

REPO="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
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

# Libraries, fonts tool, virtual display and image tools.
install_packages() {
  dpkg -s libwxgtk3.2-dev libboost-regex-dev libhunspell-dev libgdiplus xvfb python3-pil fontconfig ninja-build cmake g++ >/dev/null 2>&1 && return
  apt-get update -qq
  DEBIAN_FRONTEND=noninteractive apt-get install -y -qq libwxgtk3.2-dev libboost-regex-dev libhunspell-dev \
    pkg-config libgdiplus xvfb python3-pil fontconfig ninja-build cmake g++ >/dev/null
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
  [ -f "$PACK/.ready" ] && return
  [ -d "$PACK/.git" ] || git clone -q --filter=blob:none --no-checkout --shallow-since=2025-06-01 "$PACK_URL" "$PACK"
  local dirs=(fonts data/dictionaries)
  local p; for p in magic.mse-game magic-m15.mse-style magic-m15-{mainframe-planeswalker,mainframe-tokens,saga,mainframe-dfc,adventure,altered,showcase-etched-foil,treasure-maps}.mse-style \
    magic-{blends,modules,default-image,mainframe-extras,pride,watermarks}.mse-include magic-mana-{large,small}.mse-symbol-font; do dirs+=("data/$p"); done
  git -C "$PACK" sparse-checkout set --cone "${dirs[@]}"
  git -C "$PACK" checkout -q "$PACK_COMMIT"
  # libgdiplus ignores the transparency of RGB and palette PNGs, which turns the frames black.
  python3 "$HERE/rgba.py" "$PACK/data/magic-modules.mse-include"
  mkdir -p ~/.fonts/setsmith
  find "$PACK/fonts" "$REPO/templates/fonts" -iname '*.[to]tf' -exec cp {} ~/.fonts/setsmith/ \; 2>/dev/null || true
  fc-cache -f
  touch "$PACK/.ready"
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

install_packages
# The compile and the downloads do not depend on each other.
build_exe & exe=$!
install_pwsh
fetch_pack
build_data
wait $exe
echo "Setsmith is ready: tools/linux/card.sh"
