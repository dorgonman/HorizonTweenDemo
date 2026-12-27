#!/bin/bash
set -e

export FEED_NAME="https://nexus.horizonia.vpnplus.to/repository/nuget-hosted/"
dir=$(cd -- "$(dirname -- "$0")" && pwd)
exec bash "$dir/install_game_package.sh" "$@"
