# Production Workflow item 45 (PW12, PF-051) — BUGS & REQUESTS: package report

Date: 24 Dec 2026 · Branch `pw/mod-v4` (code `7976d8c`) · Brief: docs/tasks/PRODUCTION_WORKFLOW_PROGRAMME_2026-12-17.md s16 (PW12) · Concepts: docs/design/production-workflow/PW12_illustrated_feedback/original/. Linux only; nothing built natively.

## 1. What was implemented

It extends PF-022's app-wide notebook; it does not replace it. SONG NOTES is unchanged and kept separate.
- **The tab** is renamed from FEEDBACK - ALL SONGS to **BUGS & REQUESTS**, and the Help menu item to **Bugs & Requests...**. Whatever was written before stays as it is, and COPY ALL and the text export (**EXPORT TEXT**) are kept.
- **Numbered entries across kinds:** BUG 001, FEATURE 002, GUI 003 ... Each starts with SEVERITY (optional). A BUG asks for WHAT HAPPENED, STEPS TO MAKE IT HAPPEN, EXPECTED and ACTUAL; a FEATURE or GUI asks for a DESCRIPTION. The cursor is put at the title.
  - A **session line** records the date, build, computer, skin and song. It is written again only when one of those changes, so several entries share one header.
- **Images:**
  - **Adding:** ADD IMAGE (PNG / JPEG); a file dropped on the notebook; a pasted screenshot (Cmd / Ctrl+V when the clipboard holds an image and no text: the Mac through NSPasteboard, Windows through the "PNG" format or a 24 / 32-bit DIB); **CAPTURE** (this window, with the notebook out of the picture for that moment).
  - **Where they go:** to the entry the cursor is in. With no entry yet, a new BUG is started.
  - **Storage:** files in "Feedback Images" beside the notebook, named by the entry and never reused (BUG_001_1.png). They are referenced by an IMAGE: line and never put in a song.
  - **Checks before anything is decoded:** at most 25 MB, and at most 12,000 pixels a side, read from the PNG / JPEG header (so a small file claiming an enormous picture is refused). The file must also decode. WebP is said to be unreadable on this computer, since JUCE has no decoder for it.
  - **Shown at the right:** a thumbnail, the name, **VIEW** (full size over the notebook; a click or Esc closes it) and **REMOVE** (out of the entry; the file is moved to "Removed", never deleted).
  - **Memory:** thumbnails are made on demand and cached up to 24, and the cache is cleared when the notebook closes.
- **EXPORT FEEDBACK ZIP** writes Twisted_Tracker_Feedback.zip to the Desktop. It contains:
  - Feedback.txt, where each IMAGE: line names the image as it is in the ZIP;
  - Report_Metadata.json: build, computer, skin, song, and every entry with its images;
  - Images/<ID>_<Title>[_n].<ext>, for example Images/BUG_001_Mixer.png.

  **The ZIP is read back and compared file by file before the export reports success**; one that doesn't read back is deleted. Nothing is uploaded or sent.

## 2. Tests (Linux, idle)

- **ui2_test 1972 / 1972** (evidence `docs/engineering/evidence/pw_item45_2026-12-24/ui2_full_linux.log`). The new `item45` section has 4 checks:
  - the tab name, the earlier text kept, numbering across kinds under one session line, and a BUG's fields;
  - images: a PNG file, a dropped JPEG and a CAPTURE at the window's size; a broken file, WebP and a 50,000 x 50,000 header are refused, said, and nothing is attached;
  - the strip follows the cursor, VIEW and Esc work, REMOVE keeps the file in Removed, and the thumbnails stay bounded;
  - the ZIP: 4 files, Feedback.txt naming the images, the metadata's 3 entries, and the images byte for byte.
- The `dpi` section's PF-022 checks are updated to the numbered format (+ BUG now writes "BUG 001" under a session line). Nothing is removed.
- **NOT RUN:** pasting from the clipboard. It is native code (Source/mac/ClipboardImage.mm, Source/ClipboardImage.cpp for Windows) and is not compiled on Linux. It is first built and tried in the next authorised native build.
- The engine is unchanged by this package (ctest 43 / 43 at D still holds).

## 3. Decisions (engineering, within the brief)

- **Annotation** (arrows, boxes, circles, text, with the originals preserved) is left as the brief's "separately staged extension". It stays on the register as PF-051's remaining part.
- **REMOVE never deletes** an image file; it moves it to Removed. The owner deletes it if wanted.
- **The notebook stays one text file**, so the entries are plain lines; whatever was written before is untouched. An old "[BUG]" note is not renumbered.

## 4. Build readiness

It goes with the next consolidated candidate (PW.5 + MOD-V4 + item 45), which waits on the owner's build authorisation (MOD_V4_D_PACKAGE_REPORT.md s6). It adds nothing to the estimate.

**Owner checklist (new):**

| # | Do this | Expected |
|---|---|---|
| 1 | Help > Bugs & Requests | The tab is BUGS & REQUESTS and earlier text is kept |
| 2 | Press + BUG, + FEATURE and + GUI | Numbered entries under one session line |
| 3 | Take a screenshot to the clipboard, put the cursor in BUG nnn and press Cmd+V | It is attached and shown at the right |
| 4 | Drop a PNG on the notebook; press CAPTURE | Both attach to the cursor's entry |
| 5 | Press VIEW, then REMOVE | Full size, then gone from the entry |
| 6 | EXPORT FEEDBACK ZIP, then open the ZIP | Feedback.txt, Report_Metadata.json and Images/... named by entry |
