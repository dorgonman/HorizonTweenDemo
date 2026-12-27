#!/usr/bin/env bash
set -eu
root=$(cd -- "$(dirname -- "$0")" && pwd)
exec bash "$root/.nuget/install_game_package_from_nuget_org.sh" "$@"
