#!/usr/bin/env python3
"""Check Jenkins CI suite coverage, shared config loading, and node timeout behavior."""
from __future__ import annotations

import argparse
import os
from pathlib import Path
import re
import shutil
import subprocess
import tempfile
import tomllib


ROOT = Path(__file__).resolve().parents[3]


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--base-root", type=Path, default=ROOT / "Build/Base")
    parser.add_argument("--timeout-behavior", action="store_true")
    args = parser.parse_args()
    profile = tomllib.loads((ROOT / ".kano/kano_cpp_test_config.toml").read_text(encoding="utf-8"))["test"]
    required = profile["required"]
    expected = list(dict.fromkeys(
        part.strip() for name in required if name != "ci"
        for part in profile["suites"][name].split("+") if part.strip()
    ))
    assert profile["suites"]["ci"].split("+") == expected, "CI must cover every required filter exactly once"
    assert required["ci"].strip(), "CI requires an explicit required reason"
    assert not profile.get("skipped", {}).get("ci"), "CI cannot skip required evidence"
    budget = profile["timeout_seconds"]["ci"]
    assert isinstance(budget, int) and 300 <= budget <= 3600, "CI timeout must be bounded"
    config = (ROOT / ".jenkins/config.groovy").read_text(encoding="utf-8")
    assert re.search(r"gauntletTestSuite\s*:\s*'ci'", config), "Jenkins must explicitly select CI"
    loader = args.base_root / "Script/reports/common/load-config.sh"
    command = '''set -euo pipefail
source "$1"
export KANO_CPP_TEST_WORKSPACE_ROOT="$2"
export KANO_CPP_TEST_GLOBAL_CONFIG_PATH="$2/.kano/nonexistent-ci-contract-global.toml"
export KANOBUILD_GAUNTLET_TEST_SUITE=ci
kct_load_effective_config
printf '%s\\n' "$KANOBUILD_GAUNTLET_AUTOMATION_FILTER" "$KANOBUILD_GAUNTLET_TEST_REQUIRED_REASON" "$KANOBUILD_GAUNTLET_TEST_TIMEOUT_SECONDS"
'''
    with tempfile.TemporaryDirectory(prefix="gauntlet-suite-config-") as temp:
        runner = Path(temp) / "load-suite.sh"
        runner.write_bytes(command.encode("utf-8"))
        loaded = subprocess.run(
            [shutil.which("bash") or "bash", runner.as_posix(), loader.as_posix(), ROOT.as_posix()],
            check=True, text=True, stdout=subprocess.PIPE,
        ).stdout.splitlines()
    assert loaded == [profile["suites"]["ci"], required["ci"], str(budget)], "Shared suite loader lost CI policy"
    if args.timeout_behavior:
        node = next((ROOT / "Build/Script").glob("*.Automation/*Test.cs"))
        source = node.read_text(encoding="utf-8")
        start = source.index("private static int GetAutomationBudgetSeconds()")
        opening = source.index("{", start)
        depth = 1
        end = opening + 1
        while depth:
            depth += (source[end] == "{") - (source[end] == "}")
            end += 1
        method = source[start:end]
        with tempfile.TemporaryDirectory(prefix="gauntlet-suite-timeout-") as temp:
            work = Path(temp)
            (work / "Timeout.csproj").write_text(
                '<Project Sdk="Microsoft.NET.Sdk"><PropertyGroup><OutputType>Exe</OutputType>'
                '<TargetFramework>net10.0</TargetFramework><EnableNETAnalyzers>false</EnableNETAnalyzers>'
                '</PropertyGroup></Project>', encoding="utf-8",
            )
            program = '''using System;
using System.Globalization;
class AutomationException : Exception { public AutomationException(string message) : base(message) {} }
static class BudgetOwner {
METHOD
public static int Resolve() => GetAutomationBudgetSeconds();
}
class Program {
static void Main() {
foreach (var item in new (string Raw, int Expected)[] { (null, 300), ("", 300), ("300", 300), ("CI_BUDGET", CI_BUDGET), ("3600", 3600) }) {
Environment.SetEnvironmentVariable("KANOBUILD_GAUNTLET_TEST_TIMEOUT_SECONDS", item.Raw);
if (BudgetOwner.Resolve() != item.Expected) throw new Exception("Suite timeout mismatch");
}
foreach (string raw in new[] { "0", "-1", "3601", "bad", "2147483648", " 900 " }) {
Environment.SetEnvironmentVariable("KANOBUILD_GAUNTLET_TEST_TIMEOUT_SECONDS", raw);
try { BudgetOwner.Resolve(); } catch (AutomationException) { continue; }
throw new Exception("Invalid suite timeout accepted");
}
Console.WriteLine("ok: production Gauntlet timeout behavior");
}
}
'''.replace("METHOD", method).replace("CI_BUDGET", str(budget))
            (work / "Program.cs").write_text(program, encoding="utf-8")
            env = dict(os.environ, DOTNET_CLI_TELEMETRY_OPTOUT="1", DOTNET_NOLOGO="1")
            subprocess.run(["dotnet", "restore", "--source", work.as_posix(), "--verbosity", "quiet"],
                           cwd=work, env=env, check=True)
            subprocess.run(["dotnet", "run", "--no-restore", "--verbosity", "quiet"],
                           cwd=work, env=env, check=True)
    print(f"ok: CI suite covers {len(expected)} required filters with a {budget}-second budget")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
