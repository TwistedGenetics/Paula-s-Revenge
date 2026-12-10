# Twisted Tracker (repo: Paula-s-Revenge) — rules for Claude

Roles (docs/engineering/GOVERNANCE.md): Jamie approves · ChatGPT writes the instructions and reviews · Claude implements and never accepts its own work.

## Start of every chat
1. Read STATUS.md, TASK.md if it exists, and the summary and open items of the latest checkpoint report named in STATUS.md.
   Open nothing else until the task needs it.
2. TASK.md rules apply to the current task only. If TASK.md conflicts with this file, an outstanding instruction or an
   approved specification, stop and ask Jamie.

## Continuity (set by ChatGPT, the engineering authority)
- The engineering docs on GitHub are the authoritative project record. STATUS.md only indexes them; where they disagree, the docs win.
- A new chat resumes from the latest documented checkpoint. It never restarts development.
- A new chat never permits dropping outstanding instructions or tasks, repeating completed experiments, changing approved
  specifications or promoting unapproved experimental algorithms.
- Outstanding instructions, owner approvals, restrictions, acceptance criteria and unresolved findings carry over through every wrap and restart.

## Reading budget (docs/engineering holds 11,000+ lines)
- Never read a register whole. Search it for the ID you need (`grep -n "PB-008" docs/engineering/*.md`):
  ISSUE_REGISTER.md (1,400 lines), PAULA_BETA_FEEDBACK_REGISTER.md, WORKLOG.md, STATUS_REGISTER.md, ENGINEERING_ISSUE_REGISTER.md.
- Read only the current checkpoint report (named in STATUS.md), not the earlier ones.
- Don't open docs/engineering/evidence/ unless the task asks for evidence.
- For a failed build, fetch only the failure (`gh run view <id> --log-failed`) and filter to the error lines. Never read whole CI logs.

## Standing rules
- Heritage DSP Protection (docs/engineering/HERITAGE_DSP_POLICY.md) is mandatory: the 8-bit and Akai engines' vintage character
  (aliasing, quantisation, imaging, reduced bandwidth) is intentional. Never remove or "modernise" it without Jamie's approval.
- Ships as a standalone app, not as a VST3/AU plug-in (it can still host plug-ins). Mac and Windows build side by side on pushes
  to main, integration/** and release/** (and tags).
- Changes only to docs/** or *.md start no build. A `[skip ci]` commit at the tip of a push skips the build for the whole push,
  so push code commits first, on their own.
- Another session may be working on the same branch: `git pull --rebase` before every push.
- Keep replies short. Show diffs or targeted edits, never whole files.
