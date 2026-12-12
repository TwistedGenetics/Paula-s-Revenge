<!-- ChatGPT's independent engineering review of Checkpoint 13, relayed by Jamie in the session on 12 Dec 2026 (14:44), saved word for word -->
Checkpoint 13 — Independent Engineering Review and Test Build 5 Preparation

Checkpoint 13 at commit 1f56971 has been reviewed.

Provisional engineering acceptance is granted for NEW-037, NEW-038 and PG-025, subject to native validation and owner confirmation.

The shared PluginEditorArea / PluginHost::Presenter architecture is accepted in principle.

Decisions

1. Retain the collapsible KNOBS AND AUTO section on the instrument plugin page.
2. Retain EDIT opening the embedded instrument plugin page in POLAR.
3. Retain the shared editor hosting system for instrument and effects plugins.
4. Retain the real VST3 and Apple AU integration tests. Do not disable these to reduce testing time.
5. Retain detached plugin windows in front of the application. Validate multi-monitor operation, full-screen operation, application switching and window focus.

Embedded editor workspace

The current FX editor area of approximately 823 x 256 at 1440 x 940 is likely too restrictive for many commercial plugins.

Improve the usable native editor workspace within the existing POLAR pages.

Investigate collapsible nonessential controls and a reversible expanded plugin-editor view.

Preserve access to all existing controls, including macros, LEARN, modulation and signal-path information.

Maintain the approved visual design and existing normal page layout.

Never stretch or crop native third-party plugin interfaces.

Do not introduce a wider interface redesign.

NEW-039 — AUv3 instrument loading

Investigate and correct the newly registered AUv3 instrument loading failure.

Reuse the existing asynchronous FX plugin loading mechanism wherever practical.

Preserve processor ownership, MIDI routing, instrument settings, automation and song compatibility.

Validate cancellation, replacement, stale callbacks, failed loading and application shutdown.

If this requires a significant architecture migration, defer it rather than introducing unnecessary risk into Test Build 5.

Regression and delivery

Retain all 1,082 GUI checks, deterministic tests and 152 heritage reference renders.

Extend the tests for any further corrections.

Do not weaken test coverage or claim native validation from Linux-only results.

Prepare one consolidated Beta 3.1 Test Build 5 candidate.

Preserve Test Build 4 as a fallback.

Continue autonomously through the remaining approved implementation and validation work. Do not stop for routine decisions or intermediate progress reports.

Retain existing budget restrictions, packaging approval requirements, Music Production Protection and all engineering safeguards.

No separate build for individual corrections.

Proceed.
