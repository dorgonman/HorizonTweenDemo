# HorizonTween automation coverage

HT-TSK-0025 · Product configuration audit at Demo `14be3b0`, plugin `3cf2dcb`, runtime `2e9bb88`

**Live release gate unverified.** The Demo declares smoke and unit as required. The local Jenkins settings
select their union, while the Azure verification wrapper requests smoke. A controller can override a
parameter, expand a shared template, restrict branches or disable a job. The checkout alone cannot
classify a deployed job as mandatory, advisory or retired.

## Trigger and case matrix

| Route | Declared trigger or input | Local test intent | Live enforcement |
| --- | --- | --- | --- |
| Azure verification | Main, Source, Plugins, Content, `./*.uproject` | `verify-plugin-build.yml` gets automation enabled and `Plugin.SmokeTest.HorizonTween.*` | Unknown |
| Azure Editor | Main, Source, Plugins, `./*.uproject` | Editor build and NuGet templates, no local case selector | Unknown |
| Jenkins root | Controller routing unknown | Standalone test parameter defaults true, product profile selects ci | Unknown |
| Build/Development | Daily SCM poll, controller SCM filters unknown | Standalone test parameter defaults true, product profile selects ci | Unknown |
| Build/Test | Daily SCM poll, controller SCM filters unknown | Standalone test parameter defaults true, product profile selects ci | Unknown |
| Build/Shipping | Daily SCM poll, controller SCM filters unknown | Explicitly sets standalone tests false | Unknown |
| Build/UGSBuild | Artifact producer, controller routing unknown | No local case selector found | Unknown |
| QA/Development | Rerun of packaged Development artifacts | Shared QA wrapper, effective filter unverified | Unknown |
| Release/Publish | Development and UGSBuild upstream jobs | Shared release wrapper, no proof it checks test completeness | Unknown |

Read the two YAML files under `.azure-pipelines`, the Jenkinsfiles under `.jenkins`, the
[product settings](../.jenkins/config.groovy) and the [suite profile](../.kano/kano_cpp_test_config.toml).
The shared template implementations and effective branch policies are outside this snapshot.

The local path fixture matches Source and Plugins on both Azure routes, Content on verification only,
and none of `Config/DefaultGame.ini`, `.kano/kano_cpp_test_config.toml` or
`Build/Script/win64/editor/test.sh` on either route. It models the literal include list using glob
matching. Azure path normalization and controller overrides remain untested. Jenkins polling has no
equivalent product-local path filter in the examined trigger blocks. Actual checkout scope is unknown.

## Reproduction

Run from the Demo root with Python 3.11 or newer. The first command uses synthetic local cases.
The second accepts paired HT-TSK-0011-style Editor manifests from the same binary.

```sh
python Build/Script/contracts/automation_coverage_probe.py
python Build/Script/contracts/automation_coverage_probe.py --manifests editor-smoke-2-manifest.json editor-unit-2-manifest.json
```

The published selector `ci` combines `Plugin.SmokeTest.HorizonTween` and
`Plugin.UnitTests.HorizonTween`, with 600 seconds configured. The archived HT-TSK-0011 UE 5.9
Editor manifests at runtime `2e9bb88` share DLL SHA-256
`11f120955dc0f9d2e02f18150f6a6407861fc0a0855f5584bb36ecdcf966b011`. The 44 smoke and six unit
identities matched discovery, start and successful result sets exactly. Zero skipped, failed or
warning results were present. These are historical local Editor runs. No equivalent Azure or
Jenkins run is established at this Demo revision.

The local probe rejects zero discovery, a skipped case, a missing unit result, a missing unit
launch and a smoke-only set. The omitted archived control is
`Plugin.UnitTests.HorizonTween.Channel.Admission`. It compares against pinned discovery and checks
every required prefix. A case omitted from both discovery and execution while its suite still contains
other cases requires a separate known-good manifest to detect. This fixture does not run in CI.

## Missing evidence

For each route, obtain the controller owner, active or retired flag, branch policy and required-status
binding, the revision-resolved template or library, effective trigger filters and parameters, and a
same-commit job record. Match the resolved test command and discovered IDs to started, skipped and
completed IDs. Inspect zero-test disposition and the downstream publish decision. A green job badge
alone does not establish those facts. No job was triggered and no shared configuration was changed.
