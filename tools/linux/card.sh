#!/usr/bin/env bash
# Runs tools/card.ps1 on Linux, with the same options. Runs setup.sh first if that has not been done.
# Without -Set, cards go into cards/Cloud Magic.mse-set or cards/Cloud UVS.mse-set, to commit and push (public repo).
set -euo pipefail
REPO="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
APP="${SETSMITH_APP:-/opt/setsmith}"
[ -f "$APP/build/linux/ready" ] || "$REPO/tools/linux/setup.sh"
export DOTNET_SYSTEM_GLOBALIZATION_INVARIANT=1 POWERSHELL_TELEMETRY_OPTOUT=1 LC_ALL=C.UTF-8
args=("$@")
if [[ " $* " != *" -Set "* ]]; then
  mkdir -p "$REPO/cards"
  if [[ " $* " == *" -Game uvs "* ]]; then args+=(-Set "$REPO/cards/Cloud UVS.mse-set"); else args+=(-Set "$REPO/cards/Cloud Magic.mse-set"); fi
fi
# A wrong field value opens a message box nobody can click, so stop after a minute.
timeout 60 xvfb-run -a "$APP/build/linux/pwsh/pwsh" -NoProfile -File "$APP/build/linux/tools/card.ps1" "${args[@]}" </dev/null
