#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(cd "${SCRIPT_DIR}/../../.." && pwd)"
BASE_ROOT="${KANOBUILD_BASE_ROOT:-${PROJECT_ROOT}/Build/Base}"
CONFIG_PATH="${PROJECT_ROOT}/.kano/kano_cpp_test_config.toml"
FIXTURE_PATH="${BASE_ROOT}/Script/contracts/fixtures/gauntlet-test-routing/horizon-tween.toml"
WRAPPER_PATH="${PROJECT_ROOT}/Build/Script/win64/editor/test.sh"
NODE_PATH="${PROJECT_ROOT}/Build/Script/HorizonTweenDemo.Automation/HorizonTweenDemoTest.cs"
AGENTS_PATH="${PROJECT_ROOT}/AGENTS.md"

fail() {
    printf 'FAIL: %s\n' "${1}" >&2
    exit 1
}

[[ -f "${CONFIG_PATH}" ]] || fail "project-local test profile is missing"

GREP_BIN="$(command -v grep)"
TR_BIN="$(command -v tr)"

assert_fixed_line() {
    local expected path label count
    expected="${1}"
    path="${2}"
    label="${3}"
    count="$("${TR_BIN}" -d '\r' < "${path}" | "${GREP_BIN}" -Fxc -- "${expected}" || true)"
    [[ "${count}" == "1" ]] || fail "${label}: expected one exact line, found ${count}"
}

assert_fixed_occurrences() {
    local expected needle path label count
    expected="${1}"
    needle="${2}"
    path="${3}"
    label="${4}"
    count="$("${TR_BIN}" -d '\r' < "${path}" | "${GREP_BIN}" -Fo -- "${needle}" | "${GREP_BIN}" -c '^' || true)"
    [[ "${count}" == "${expected}" ]] || fail "${label}: expected ${expected} occurrences, found ${count}"
}

assert_fixed_text() {
    local expected path label
    expected="${1}"
    path="${2}"
    label="${3}"
    "${TR_BIN}" -d '\r' < "${path}" | "${GREP_BIN}" -Fq -- "${expected}" \
        || fail "${label}"
}

assert_regex_text() {
    local expected path label
    expected="${1}"
    path="${2}"
    label="${3}"
    "${TR_BIN}" -d '\r' < "${path}" | "${GREP_BIN}" -Eiq -- "${expected}" \
        || fail "${label}"
}

assert_suite_resolution() (
    local suite expected_filter expected_reason expected_timeout
    suite="${1}"
    expected_filter="${2}"
    expected_reason="${3}"
    expected_timeout="${4}"

    export KANOBUILD_PROJECT_ROOT="${PROJECT_ROOT}"
    export KANOBUILD_REAL_PROJECT_ROOT="${PROJECT_ROOT}"
    export KANO_CPP_TEST_WORKSPACE_ROOT="${PROJECT_ROOT}"
    export KANOBUILD_GAUNTLET_TEST_SUITE="${suite}"
    export KANO_CPP_TEST_GLOBAL_CONFIG_PATH="${PROJECT_ROOT}/.kano/missing-global-kano-cpp-test-config.toml"
    unset KANOBUILD_KCT_CONFIG_LOADED
    unset KANO_CPP_TEST_CONFIG_TEST_SUITE KANO_CPP_TEST_CONFIG_TEST_FILTER
    unset KANO_CPP_TEST_CONFIG_TEST_REQUIRED_REASON KANO_CPP_TEST_CONFIG_TEST_SKIPPED_REASON
    unset KANO_CPP_TEST_CONFIG_TEST_TIMEOUT_SECONDS KANOBUILD_GAUNTLET_AUTOMATION_FILTER
    unset KANOBUILD_GAUNTLET_TEST_REQUIRED_REASON KANOBUILD_GAUNTLET_TEST_SKIPPED_REASON
    unset KANOBUILD_GAUNTLET_TEST_TIMEOUT_SECONDS

    source "${BASE_ROOT}/Script/common.sh"
    build_load_kano_cpp_test_config

    [[ "${KANO_CPP_TEST_CONFIG_TEST_SUITE:-}" == "${suite}" ]] \
        || fail "${suite} suite key did not resolve"
    [[ "${KANO_CPP_TEST_CONFIG_TEST_FILTER:-}" == "${expected_filter}" ]] \
        || fail "${suite} config filter drifted"
    [[ "${KANOBUILD_GAUNTLET_AUTOMATION_FILTER:-}" == "${expected_filter}" ]] \
        || fail "${suite} runtime filter drifted"
    [[ "${KANO_CPP_TEST_CONFIG_TEST_REQUIRED_REASON:-}" == "${expected_reason}" ]] \
        || fail "${suite} config required reason drifted"
    [[ "${KANOBUILD_GAUNTLET_TEST_REQUIRED_REASON:-}" == "${expected_reason}" ]] \
        || fail "${suite} runtime required reason drifted"
    [[ "${KANO_CPP_TEST_CONFIG_TEST_TIMEOUT_SECONDS:-}" == "${expected_timeout}" ]] \
        || fail "${suite} config timeout drifted"
    [[ "${KANOBUILD_GAUNTLET_TEST_TIMEOUT_SECONDS:-}" == "${expected_timeout}" ]] \
        || fail "${suite} runtime timeout drifted"
    [[ -z "${KANO_CPP_TEST_CONFIG_TEST_SKIPPED_REASON:-}" ]] \
        || fail "${suite} unexpectedly resolved a skipped policy"
)

cd "${PROJECT_ROOT}"

[[ -f "${FIXTURE_PATH}" ]] || fail "canonical Tween routing fixture is missing"
expected_routing_config=$'[test.suites]\nsmoke = "Plugin.SmokeTest.HorizonTween"\nunit = "Plugin.UnitTests.HorizonTween"\n\n[test.required]\nsmoke = "Tween smoke is a required release lane"\nunit = "Tween unit tests protect interpolation behavior"\n\n[test.timeout_seconds]\nsmoke = 300\nunit = 300'
fixture_routing_config="$("${TR_BIN}" -d '\r' < "${FIXTURE_PATH}")"
[[ "${fixture_routing_config}" == "${expected_routing_config}" ]] \
    || fail "canonical Tween routing fixture drifted"
python - "${CONFIG_PATH}" "${FIXTURE_PATH}" <<'PY_BASELINE'
import sys
import tomllib
from pathlib import Path
project = tomllib.loads(Path(sys.argv[1]).read_text(encoding="utf-8"))
canonical = tomllib.loads(Path(sys.argv[2]).read_text(encoding="utf-8"))
for section in ("suites", "required", "timeout_seconds"):
    project["test"][section].pop("ci", None)
assert project == canonical, "Existing smoke/unit routing differs from the canonical fixture"
PY_BASELINE
python "${SCRIPT_DIR}/ci_gauntlet_suite_contract_test.py" --base-root "${BASE_ROOT}"
if "${GREP_BIN}" -Eq '^[[:space:]]*(default|full)[[:space:]]*=' "${CONFIG_PATH}"; then
    fail "project-local test profile defines a default or full suite"
fi
if "${GREP_BIN}" -Fq '[test.skipped]' "${CONFIG_PATH}"; then
    fail "project-local test profile defines skipped policy"
fi
if "${GREP_BIN}" -Fq '[coverage' "${CONFIG_PATH}"; then
    fail "project-local test profile defines coverage policy"
fi

bash -n "${WRAPPER_PATH}" "${BASH_SOURCE[0]}"

set +e
wrapper_output="$(KANOBUILD_GAUNTLET_TEST_SUITE=smoke bash "${WRAPPER_PATH}" unexpected-positional-argument 2>&1)"
wrapper_status=$?
set -e
[[ "${wrapper_status}" == "64" ]] \
    || fail "wrapper positional argument returned ${wrapper_status}, expected 64"
[[ "${wrapper_output,,}" == *"does not accept positional arguments"* ]] \
    || fail "wrapper positional rejection is not diagnostic"

set +e
wrapper_output="$(unset KANOBUILD_GAUNTLET_TEST_SUITE; bash "${WRAPPER_PATH}" 2>&1)"
wrapper_status=$?
set -e
[[ "${wrapper_status}" == "64" ]] \
    || fail "wrapper missing suite returned ${wrapper_status}, expected 64"
[[ "${wrapper_output,,}" == *"no default"* && "${wrapper_output,,}" == *"suite"* ]] \
    || fail "wrapper missing-suite diagnostic does not state that no default exists"

for rejected_suite in full invalid; do
    set +e
    wrapper_output="$(KANOBUILD_GAUNTLET_TEST_SUITE="${rejected_suite}" bash "${WRAPPER_PATH}" 2>&1)"
    wrapper_status=$?
    set -e
    [[ "${wrapper_status}" == "64" ]] \
        || fail "wrapper ${rejected_suite} suite returned ${wrapper_status}, expected 64"
    [[ "${wrapper_output,,}" == *"${rejected_suite}"* \
        && "${wrapper_output,,}" == *"smoke"* \
        && "${wrapper_output,,}" == *"unit"* ]] \
        || fail "wrapper ${rejected_suite} suite rejection is not diagnostic"
done

[[ -f "${BASE_ROOT}/Script/common.sh" ]] || fail "Build/Base common.sh is missing: ${BASE_ROOT}"
assert_suite_resolution \
    smoke \
    "Plugin.SmokeTest.HorizonTween" \
    "Tween smoke is a required release lane" \
    300
assert_suite_resolution \
    unit \
    "Plugin.UnitTests.HorizonTween" \
    "Tween unit tests protect interpolation behavior" \
    300

assert_fixed_line \
    'KANOBUILD_GAUNTLET_ENABLE_COVERAGE="${KANOBUILD_GAUNTLET_ENABLE_COVERAGE:-true}"' \
    "${WRAPPER_PATH}" \
    "wrapper coverage default"
assert_fixed_line 'export KANOBUILD_GAUNTLET_TEST_SUITE' "${WRAPPER_PATH}" "validated suite export"
assert_fixed_line 'build_run_gauntlet_test' "${WRAPPER_PATH}" "zero-argument Gauntlet invocation"
assert_fixed_occurrences 1 'build_run_gauntlet_test' "${WRAPPER_PATH}" "Gauntlet invocation cardinality"
if "${GREP_BIN}" -Fq '$@' "${WRAPPER_PATH}"; then
    fail "wrapper still forwards positional arguments"
fi
if "${GREP_BIN}" -Fq 'ExecCmds' "${WRAPPER_PATH}" "${NODE_PATH}"; then
    fail "product wrapper or Gauntlet node still owns an ExecCmds command"
fi

assert_fixed_line $'\t\t\tAppConfig.CommandLine += " -FORCELOGFLUSH";' \
    "${NODE_PATH}" \
    "FORCELOGFLUSH append"
assert_fixed_line $'\t\t\tAppConfig.CommandLine += " " + AdditionalCommandLine;' \
    "${NODE_PATH}" \
    "AdditionalCommandLine append"
assert_fixed_line $'\t\t\tAppConfig.CommandLine += " " + AdditionalCommandLine2;' \
    "${NODE_PATH}" \
    "AdditionalCommandLine2 append"
assert_fixed_occurrences 1 'AppConfig.CommandLine += " -FORCELOGFLUSH";' \
    "${NODE_PATH}" \
    "FORCELOGFLUSH append cardinality"
assert_fixed_occurrences 1 'AppConfig.CommandLine += " " + AdditionalCommandLine;' \
    "${NODE_PATH}" \
    "AdditionalCommandLine append cardinality"
assert_fixed_occurrences 1 'AppConfig.CommandLine += " " + AdditionalCommandLine2;' \
    "${NODE_PATH}" \
    "AdditionalCommandLine2 append cardinality"
assert_fixed_occurrences 1 'Config.MaxDuration = GetAutomationBudgetSeconds();' "${NODE_PATH}" "resolved suite timeout"
assert_fixed_occurrences 1 'Config.MaxDuration' "${NODE_PATH}" "Gauntlet timeout assignment cardinality"

assert_fixed_text \
    'KANOBUILD_GAUNTLET_TEST_SUITE=smoke ./Build/Script/win64/editor/test.sh' \
    "${AGENTS_PATH}" \
    "AGENTS.md does not document the explicit smoke wrapper command"
assert_fixed_text \
    'KANOBUILD_GAUNTLET_TEST_SUITE=unit ./Build/Script/win64/editor/test.sh' \
    "${AGENTS_PATH}" \
    "AGENTS.md does not document the explicit unit wrapper command"
assert_regex_text \
    'no[[:space:]]+(implicit[[:space:]]+)?`?default`?.*`?full`?[[:space:]]+(suite|lane)' \
    "${AGENTS_PATH}" \
    "AGENTS.md does not state that no default or full lane exists"
assert_regex_text \
    'positional.*(reject|unsupported|not accepted|does not accept)' \
    "${AGENTS_PATH}" \
    "AGENTS.md does not document positional rejection"
assert_regex_text \
    '(shared (Gauntlet )?router|Build/Base).*(owns|owner of).*(routing|Automation command)' \
    "${AGENTS_PATH}" \
    "AGENTS.md does not document shared routing ownership"
# The recorded evidence must follow the current sources instead of a constant
# that silently rots: the adopted Build/Base revision is the pinned submodule
# revision, and the lane case counts are the registered automation cases.
ADOPTED_BASE_SHA="$(git -C "${BASE_ROOT}" rev-parse HEAD 2>/dev/null || true)"
[[ -n "${ADOPTED_BASE_SHA}" ]] || fail "adopted Build/Base revision could not be resolved"
assert_fixed_text \
    "${ADOPTED_BASE_SHA}" \
    "${AGENTS_PATH}" \
    "AGENTS.md does not record the adopted Build/Base SHA"
lane_evidence="$(python - "${PROJECT_ROOT}" <<'PY_LANE_EVIDENCE'
import re
import sys
from pathlib import Path

project_root = Path(sys.argv[1])
tests_root = project_root / "Plugins/HorizonTweenPlugin/Source/HorizonTween/Private/Tests"
pattern = re.compile(r'"(Plugin\.(?:SmokeTest|UnitTests)\.HorizonTween[^"]*)"')
macro = re.compile(r'IMPLEMENT_(?:SIMPLE_)?AUTOMATION_TEST')
smoke, unit = set(), set()
for path in sorted(tests_root.glob("*.cpp")):
    text = re.sub(r'(?m)^[ \t]*//.*$', '', path.read_text(encoding="utf-8", errors="replace"))
    for block in re.split(r'\)\s*;', text):
        if not macro.search(block):
            continue
        for match in pattern.finditer(block):
            name = match.group(1)
            (smoke if name.startswith("Plugin.SmokeTest.") else unit).add(name)
if not smoke or not unit:
    raise SystemExit("FAIL: the Tween plugin no longer registers both required lanes")
print(f"{len(smoke)}/{len(smoke)} {len(unit)}/{len(unit)}")
PY_LANE_EVIDENCE
)" || fail "Tween lane evidence could not be derived from the plugin sources"
read -r smoke_evidence unit_evidence <<< "${lane_evidence}"
assert_fixed_text \
    "${smoke_evidence}" "${AGENTS_PATH}" \
    "AGENTS.md does not record the ${smoke_evidence} smoke evidence"
assert_fixed_text \
    "${unit_evidence}" "${AGENTS_PATH}" \
    "AGENTS.md does not record the ${unit_evidence} unit evidence"

if "${TR_BIN}" -d '\r' < "${AGENTS_PATH}" | "${GREP_BIN}" -Fqx './Build/Script/win64/editor/test.sh'; then
    fail "AGENTS.md still documents a bare wrapper default"
fi
if "${GREP_BIN}" -Eq 'KANOBUILD_GAUNTLET_TEST_SUITE=(default|full)' "${AGENTS_PATH}"; then
    fail "AGENTS.md documents a default or full semantic suite"
fi
if "${GREP_BIN}" -Fq 'HUP-BUG-0018' "${AGENTS_PATH}"; then
    fail "AGENTS.md still contains the HUP-BUG-0018 waiting gate"
fi
if "${GREP_BIN}" -Eq 'EXTRA_PARAMETERS|AUTOMATION_TEST_FILTER|KANOBUILD_GAUNTLET_AUTOMATION_FILTER|ExecCmds|Automation RunTests' \
    "${AGENTS_PATH}"; then
    fail "AGENTS.md still documents raw test routing"
fi

printf 'ok: HorizonTween Gauntlet routing contract\n'
