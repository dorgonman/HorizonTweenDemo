#!/usr/bin/env python3
"""Read-only HorizonTween release route evidence. Never starts a job."""

import argparse
from fnmatch import fnmatchcase
import json
from pathlib import Path
import re
import tomllib


ROOT = Path(__file__).resolve().parents[3]


def include_list(source, key):
    # Deliberately narrow. Reject unsupported YAML instead of simulating the service.
    section = re.search(rf"^  {key}:\n    include:\n((?:      - [^\n]+\n)+)", source, re.M)
    if not section or re.search(r"^    exclude:", source, re.M):
        raise ValueError(f"Review {key} selector before using this fixture")
    return [line[8:].strip() for line in section[1].splitlines()]


def check_cases(required, discovered, started, results):
    """Check a pinned set as well as nonzero coverage of each required prefix."""
    expected = set(discovered)
    if not expected or any(not any(x.startswith(p + ".") for x in expected) for p in required):
        raise ValueError("empty required suite")
    actual = [case["fullTestPath"] for case in results]
    for names in (discovered, started, actual):
        if len(names) != len(expected) or set(names) != expected:
            raise ValueError("missing, unexpected or duplicate case")
    if any(c["state"] != "Success" or c["errors"] or c["warnings"] for c in results):
        raise ValueError("unsuccessful case")


def check_negative_controls(required, discovered, results):
    unit = next(x for x in discovered if x.startswith(required["unit"] + "."))
    without_unit = [c for c in results if c["fullTestPath"] != unit]
    skipped = [dict(c, state="Skipped") if c["fullTestPath"] == unit else c for c in results]
    for name, reference, launched, rows in (
        ("zero", [], [], []),
        ("skipped", discovered, discovered, skipped),
        ("missing unit result", discovered, discovered, without_unit),
        ("missing unit launch", discovered, [x for x in discovered if x != unit], results),
        ("smoke only", [x for x in discovered if x.startswith(required["smoke"] + ".")], [], []),
    ):
        try:
            check_cases(required.values(), reference, launched, rows)
        except ValueError as error:
            print(f"REJECT {name}: {error}")
            continue
        raise SystemExit(f"False success for {name}")
    print("Omitted unit control", unit)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--manifests", nargs=2, type=Path, metavar=("SMOKE", "UNIT"),
                        help="Paired HT-TSK-0011-style Editor discovery and result manifests")
    args = parser.parse_args()
    profile = tomllib.loads((ROOT / ".kano/kano_cpp_test_config.toml").read_text(encoding="utf-8"))["test"]
    required = {key: profile["suites"][key] for key in profile["required"] if key != "ci"}
    if profile["suites"]["ci"].split("+") != list(required.values()) or profile.get("skipped", {}).get("ci"):
        raise SystemExit("CI does not select the required suites exactly once")
    config = (ROOT / ".jenkins/config.groovy").read_text(encoding="utf-8")
    if not re.search(r"gauntletTestSuite\s*:\s*'ci'", config):
        raise SystemExit("Recheck Jenkins suite routing")
    print("Jenkins ci", profile["suites"]["ci"], profile["timeout_seconds"]["ci"])
    for name in ("azure-pipelines.yml", "editor/azure-pipelines.yml"):
        yaml = (ROOT / ".azure-pipelines" / name).read_text(encoding="utf-8")
        branches, paths = (include_list(yaml, key) for key in ("branches", "paths"))
        selector = re.search(r"^\s*gauntletTestName:\s*'([^']+)'", yaml, re.M)
        print(name, branches, paths, selector[1] if selector else "no local case selector")
        for path in ("Source/HorizonTweenDemo/HorizonTweenDemo.cpp", "Plugins/HorizonTweenPlugin",
                     "Content/Maps/HorizonTweenDemo.umap", "Config/DefaultGame.ini",
                     ".kano/kano_cpp_test_config.toml", "Build/Script/win64/editor/test.sh"):
            print("  local glob", path, any(fnmatchcase(path, p) for p in paths))
    if args.manifests:
        manifests = [json.loads(p.read_text(encoding="utf-8-sig")) for p in args.manifests]
        hashes = [{b["Hash"] for b in m["binaries"] if b["Path"].endswith("UnrealEditor-HorizonTween.dll")}
                  for m in manifests]
        if len(hashes[0]) != 1 or hashes[0] != hashes[1]:
            raise SystemExit("Editor binary mismatch")
        for m in manifests:
            summary = m["result"]
            if not m["accepted"] or m["nativeExit"] or summary["passed"] != len(summary["cases"]) or any(
                summary[key] for key in ("passedWithWarnings", "failed", "notRun", "inProcess")
            ):
                raise SystemExit("Unclean manifest")
            check_cases([], m["discovered"], m["started"], summary["cases"])
        discovered = [x for m in manifests for x in m["discovered"]]
        started = [x for m in manifests for x in m["started"]]
        results = [c for m in manifests for c in m["result"]["cases"]]
        print("Paired Editor manifests", len(discovered), len(started), len(results), *hashes[0])
    else:
        discovered = [p + ".Fixture" for p in required.values()]
        started = discovered[:]
        results = [dict(fullTestPath=x, state="Success", errors=0, warnings=0) for x in started]
        print("Synthetic case controls only")
    check_cases(required.values(), discovered, started, results)
    check_negative_controls(required, discovered, results)


if __name__ == "__main__":
    main()
