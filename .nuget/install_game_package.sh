#!/usr/bin/env bash
set -eu
root=$(cd -- "$(dirname -- "$0")/.." && pwd)
if ! command -v powershell.exe >/dev/null; then
    echo 'This Win64 installer requires Windows PowerShell 5.1 on PATH.' >&2
    exit 1
fi
if [[ ${FEED_NAME:-nuget.org} != nuget.org ]]; then
    set -- -Source "$FEED_NAME" "$@"
fi
exec powershell.exe -NoLogo -NoProfile -ExecutionPolicy Bypass -File "$root/install_game_package_from_nuget_org.ps1" "$@"
