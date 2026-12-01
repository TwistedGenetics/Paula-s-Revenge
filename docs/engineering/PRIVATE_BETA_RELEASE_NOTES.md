# Paula's Revenge 1.01.0-beta.1 — Private Beta 1: release notes and provenance

**Not accepted yet.** This candidate waits for independent review (PB-6) and the owner's approval (PB-7). It is not a public release.

## Exact source

| Item | Value |
|---|---|
| Branch | `release/private-beta-1` |
| Built commit | `a9ab385` — on top of `d07652b` (build label `beta.1`) and `44643d4` (`engineering-audit` checkpoint submitted for review) |
| What `a9ab385` adds | the CI fix for the soak test harness (cherry-picked from `engineering-audit` `b738f8a`); no application code |
| Version shown | DIAGNOSTICS: `1.01.0-beta.1 (commit a9ab385…)`; the app's version number stays 1.01.0 |
| Instruments | CRAFTY 0.25 `ab4ef0b`, CHOPPAGE 0.17.5 `16ec3b0`, HELIX 0.5.5 `00fa808` |
| DSP | reference implementations; `PRV_DSP_BLEP_OSC`, `PRV_DSP_CRAFTY_SRC`, `PRV_DSP_DRIVE_OS4` off |
| Provenance note | `a9ab385` was cherry-picked here with committer "Claude" (author Jamie); not rewritten, to avoid a force-push |

Later commits on `engineering-audit` after `44643d4` are documentation only (this file and the other beta reports) unless the release
branch is updated; the reviewer should check `git log 44643d4..release/private-beta-1` shows only `d07652b` and `a9ab385`.

## Packages (CI run 46693060009 — green)

| Package | Artifact | Size | SHA-256 of the artifact download (GitHub's digest) |
|---|---|---|---|
| macOS Universal (arm64 + x86_64) `.app` + INSTALL.txt | `PaulasRevenge-macOS` | 52 829 083 bytes | `322f89c9cdba25326304d4d49a4a46da2588538b2559a2842f357e3f3e66ad8c` |
| Windows x64 + INSTALL.txt | `PaulasRevenge-Windows` | 21 971 145 bytes | `ae8fa71e5d2120156746a73009363ac4163b44a22ac2990106de204498522587` |

- Download: the run's page → *Artifacts* (GitHub sign-in needed). Artifacts expire on 1 March 2027.
- The digests above are GitHub's SHA-256 of each artifact as downloaded (the outer zip). Engineering could not download the artifacts to
  hash the inner `PaulasRevenge-*.zip` (the download host is outside this environment's network allowance). Check after download:
  `shasum -a 256 PaulasRevenge-macOS.zip` (macOS) / `Get-FileHash PaulasRevenge-Windows.zip` (Windows) against the table.
- In that run: engine tests on macOS and Windows 5 / 5 each (files.robustness, app.processor, instruments.integration, beta.journeys,
  engine.all); macOS **ad-hoc signed, not notarised** ("No Developer ID secrets"); Windows **unsigned**, **ASIO included** (the SDK
  downloaded from steinberg.net).
- No GitHub Release was created: the release job runs only for `main`; publishing is also refused from this environment, and a public
  release would conflict with the private-beta requirement (B-1).

## Tag (for the owner — tag pushes are refused from this environment)

```
git fetch origin
git tag -a v1.01.0-beta.1 a9ab385 -m "Paula's Revenge 1.01.0-beta.1 (Private Beta 1)"
git push origin v1.01.0-beta.1
```

The repository is public, so the tag will be public too; create it after deciding B-1. Pushing the tag starts a CI build (no release:
that job is for `main` only).

## What is new against `main` (`e9348ec`)

- 63 audit corrections (register), including three P0s found while preparing this beta: a failed save could delete the song (NEW-019);
  a cut-short project file opened silently and could be saved over (NEW-020); long takes at 88.2 kHz and above reopened wrong (NEW-021).
- Instruments updated: CRAFTY 0.21 → 0.25, CHOPPAGE 0.17.2 → 0.17.5 (corrections only); CRAFTY notes and arp steps on time at any buffer
  size (owner audition).
- DIAGNOSTICS names the exact build; plug-in delay beyond compensation is reported.
- No interface change: MUTATOR, POLAR, the 21 other skins, workflows and shortcuts are as on `main`; CHOPPAGE looks the same.

## Not in this build

`INSTALL.txt` in the macOS package gives only the Terminal (`xattr`) route; the per-app **Open Anyway** route (System Settings > Privacy
& Security) is added on `engineering-audit` after the build and is in OWNER_TESTING_GUIDE §1. It goes into the next candidate build.

## Known issues

[PRIVATE_BETA_KNOWN_ISSUES.md](PRIVATE_BETA_KNOWN_ISSUES.md). Install and first launch: `INSTALL.txt` in each package and
[OWNER_TESTING_GUIDE.md](OWNER_TESTING_GUIDE.md) §1.
