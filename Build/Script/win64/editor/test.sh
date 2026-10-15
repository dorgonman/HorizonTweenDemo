#!/usr/bin/env bash
# HorizonTweenDemo - Win64 editor gauntlet test runner
set -euo pipefail

if (( $# > 0 )); then
    printf 'error: HorizonTween Gauntlet test wrapper does not accept positional arguments\n' >&2
    exit 64
fi

case "${KANOBUILD_GAUNTLET_TEST_SUITE:-}" in
    smoke|unit|ci)
        ;;
    "")
        printf 'error: KANOBUILD_GAUNTLET_TEST_SUITE is required; there is no default suite\n' >&2
        exit 64
        ;;
    *)
        printf "error: rejected KANOBUILD_GAUNTLET_TEST_SUITE value '%s'; expected smoke, unit, or ci\n" "${KANOBUILD_GAUNTLET_TEST_SUITE}" >&2
        exit 64
        ;;
esac

export KANOBUILD_GAUNTLET_TEST_SUITE

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
source "${SCRIPT_DIR}/../../../../Build/Base/Script/common.sh"

HOST_PLATFORM="${HOST_PLATFORM:-Win64}"
TARGET_PLATFORM="${TARGET_PLATFORM:-Win64}"
TARGET_CONFIGURATION="${TARGET_CONFIGURATION:-Development}"
KANOBUILD_GAUNTLET_BUILD_KIND="${KANOBUILD_GAUNTLET_BUILD_KIND:-Editor}"
KANOBUILD_GAUNTLET_TEST_BUILD_PATH="${KANOBUILD_GAUNTLET_TEST_BUILD_PATH:--build=editor}"
KANOBUILD_GAUNTLET_ENABLE_COVERAGE="${KANOBUILD_GAUNTLET_ENABLE_COVERAGE:-true}"

export HOST_PLATFORM TARGET_PLATFORM TARGET_CONFIGURATION
export KANOBUILD_GAUNTLET_BUILD_KIND KANOBUILD_GAUNTLET_TEST_BUILD_PATH KANOBUILD_GAUNTLET_ENABLE_COVERAGE

build_run_gauntlet_test
