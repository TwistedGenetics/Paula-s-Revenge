# Paula's Revenge — documentation automation: a lightweight specification (PF-024; for review)

10 December 2026, checkpoint 9. Answers ChatGPT's Checkpoint 8 review s24–s25. The manual carries the app's branding
(Twisted Tracker); the engineering records say Paula's Revenge. **Specification only.** No manual is rewritten now: the full
illustrated manual and the integrated HELP wait until POLAR is substantially final (roadmap Beta 6). Nothing here adds a
CI workflow, a service or other infrastructure.

## 1. What exists today (reused, not replaced)

| Piece | Where | Used for |
|---|---|---|
| In-app HELP text | `README.md` (the HELP page shows it) | the source of the keys table today |
| Manual (HTML → PDF) | `docs/manual/` (`index.html`, `print.html`, `keys.html`, `addendum.html`, `img/`, PDFs) | the current manual, retro screenshots |
| KEYS sheet generator | `tools/make_shortcuts.py` (from README's "## Keys" table) | the shortcut reference, made each release |
| PDF image re-encoder | `tools/pdf_index.py` | keeping the PDF small |
| Real-app screenshots | `tools/gui_audit` (headless renders of the app's own components, any skin, any size; `GA_*` switches) | the screenshots the manual will use |
| Change records | the feedback and engineering registers, the checkpoint reports | what changed in each build |

## 2. Structure

1. **One Markdown file per chapter** in `docs/manual-src/chapters/NN-name.md`, for example `01-getting-started.md`,
   `05-pattern.md`, `09-eq-and-effects.md`, `14-troubleshooting.md`. A chapter starts with a front matter block:
   `id`, `title`, `version` (the build that last changed it) and `features` (the feature IDs it documents: PG-021, PF-007...).
2. **Reusable feature descriptions** live in `docs/manual-src/features/<ID>.md`, one per feature or command. A chapter includes
   them by ID (`{{feature PG-021}}`). One change updates every chapter that uses it.
3. **Shared tables are generated, never typed twice:**
   - the effect-command reference, from the command table in the source (`Source/engine/Commands.*`: names, parameters,
     ranges);
   - the keyboard shortcuts, from README's keys table (`make_shortcuts.py`, as now);
   - the playback models and options, from the AUDIO menu's own entries (`buildAudioModelMenu`).
4. **The in-app HELP** (later, PF-024) opens the same chapters, built to offline HTML in the app's resources. Search is a
   prebuilt index (a JSON word list per chapter). Context help maps a page to a chapter `id` (the PARAMS page opens
   `07-params`). HELP needs no network.

## 3. Screenshots

- **POLAR first:** every screenshot is POLAR unless the chapter is about a skin. Other skins appear only where they differ
  and it matters.
- **Stable identifiers:** each shot has an ID (`shot:eq-page-1440`). A small table, `docs/manual-src/shots.json`, gives for each
  ID the `gui_audit` state that makes it: page, instrument, size and skin. Chapters reference shots by ID only.
- **Generation:** `gui_audit` gains a `GA_MANUAL=<shots.json>` mode that renders the listed shots into
  `docs/manual-src/img/`. It is the same tool, so no new infrastructure. The PG-021 mode added at checkpoint 9
  (`GA_PG021`) is the pattern.
- **Incremental:** a shot is re-rendered only when its state's pages changed. The before/after pixel comparison used for GUI
  changes (evidence `pixel_compare.txt`) finds those. Unchanged shots keep their files, so a one-feature change doesn't
  regenerate the manual.
- Screenshots are made on the development machine or in the existing GUI test step. The step already renders shots for the
  GUI checks, so there is no extra CI job.

## 4. Building the outputs

- `tools/make_manual.py` (to be written with the manual, not now) turns the chapters into:
  - offline HTML, one page per chapter, using the existing `print.html` stylesheet;
  - a PDF, by printing that HTML, as the current PDFs are made, with `pdf_index.py` keeping it small.
  It runs locally, on request.
- **Versioned:** each built manual records the app version and the commit it was built from on its title page. The app's
  HELP shows the manual of its own build, never a newer or older one.

## 5. Change tracking, What's New and owner checklists

- **Change tracking:** a chapter's `version` changes when a feature it lists changes. `make_manual.py --changed <from>` lists
  the chapters whose features changed between two builds, from the feedback register's history and the commits.
- **Build-specific What's New:** made from the feedback register's items that changed status in that build. It gives
  each item's owner wording and the "expected" field in plain words, and goes into the owner-testing build's notes.
- **Incremental owner-testing checklist (the policy of 10 Dec):** the same source. It covers the items new or changed in
  the build and the owner-reported bugs corrected in it, plus the explicit "still to test" items (for Test Build 3,
  PB-002's Delete test). Each gets an expected result. Accepted items are left out unless the build affects them. This
  replaces hand-written checklists.

## 6. Reuse across Twisted Genetics (TG-Development)

The chapter format, the shot table and the What's New / checklist generator are product-neutral, so another product reuses
them by supplying its own chapters, its own `shots.json` and its own register. That reuse would go through TG-Development's
shared architecture, not by copying.

## 7. Order of work (each step for approval; nothing now beyond this specification)

1. Beta 3.1: this specification (done); PF-024 registered (done).
2. Beta 4–5, alongside POLAR work:
   - the What's New and checklist generator from the registers (small, and useful at once for owner builds);
   - `shots.json` and the `GA_MANUAL` mode.
3. Beta 6:
   - chapters written against POLAR's final layouts;
   - `make_manual.py`;
   - the integrated searchable HELP;
   - the PDF.
4. Release candidate: a final screenshot refresh (everything rendered once), and a check that the documentation matches the
   build.

## 8. As built (PW.13, 29 Dec 2026)

`docs/manual-src/chapters/*.md` and `diagrams/*.svg` are the one source. `tools/make_docs.sh <ui2_test>` photographs the app with a song made for the manual (`manual_shots.inl`, `manual_song.inl`), reads the command table and the shortcuts out
of that same build, and `tools/make_manual.py` makes HELP's `help.zip`, the web page and three PDFs. It stops if a marked control isn't in the picture, a shortcut or command isn't in the app, or something cancelled is described.
Not built: What's New and checklists made from the registers (s5). Runs by hand, on Linux; no workflow was added.
