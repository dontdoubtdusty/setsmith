#!/usr/bin/env bash
# Runs tools/card.ps1 on Linux, with the same options. Run tools/linux/setup.sh first.
# Without -Set, cards go into out/Cloud Magic.mse-set or out/Cloud UVS.mse-set (git-ignored).
set -euo pipefail
REPO="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
export DOTNET_SYSTEM_GLOBALIZATION_INVARIANT=1 POWERSHELL_TELEMETRY_OPTOUT=1 LC_ALL=C.UTF-8
args=("$@")
if [[ " $* " != *" -Set "* ]]; then
  mkdir -p "$REPO/out"
  if [[ " $* " == *" -Game uvs "* ]]; then args+=(-Set "$REPO/out/Cloud UVS.mse-set"); else args+=(-Set "$REPO/out/Cloud Magic.mse-set"); fi
fi
# A wrong field value opens a message box nobody can click, so stop after a minute.
timeout 60 xvfb-run -a "$REPO/build/linux/pwsh/pwsh" -NoProfile -File "$REPO/build/linux/tools/card.ps1" "${args[@]}" </dev/null
