#!/usr/bin/env bash
set -eu
dir=$(cd -- "$(dirname -- "$0")" && pwd)
export FEED_NAME=nuget.org
exec bash "$dir/install_game_package.sh" "$@"
