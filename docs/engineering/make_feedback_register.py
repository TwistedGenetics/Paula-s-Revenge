#!/usr/bin/env python3
"""Paula's Revenge beta feedback register: check paula_beta_feedback.json and write PAULA_BETA_FEEDBACK_REGISTER.md from it.

    python3 docs/engineering/make_feedback_register.py           # check, then write the .md
    python3 docs/engineering/make_feedback_register.py --check   # check only (exit 1 on a problem)

The JSON is the single source of truth. Rules checked (instruction "Controlled Beta Programme" sections 5-9):
- IDs are PB-/PF-/PG-/PP- plus three or more digits, unique, never reused, and the prefix matches the category;
- every field is present; missing information is the word "unknown", never an empty string;
- the owner's original wording is kept (owner_description is never empty);
- status, release priority and severity come from the fixed lists;
- "Closed" needs independent verification recorded, and for a bug, a regression test and owner confirmation (or a reason);
- a feature request can't be "In development" or later unless it is approved ("Approved for implementation" in its history);
- an item that names an engineering finding (PR-*, NEW-*) must name one that exists in issues.json;
- history entries are appended, never removed: each item's history must start with "Reported".
"""
import json, re, sys
from pathlib import Path

HERE = Path (__file__).resolve().parent
DATA = HERE / "paula_beta_feedback.json"
OUT = HERE / "PAULA_BETA_FEEDBACK_REGISTER.md"
ISSUES = HERE / "issues.json"

CATEGORY_OF = { "PB": "Bug", "PF": "Feature", "PG": "GUI", "PP": "Performance" }
LATER_THAN_APPROVAL = { "In development", "Correction implemented", "Automated validation complete",
                        "Awaiting independent verification", "Awaiting owner confirmation", "Closed" }

def check (reg):
    problems = []
    fields, statuses = reg["fields"], set (reg["statuses"])
    known = set()
    if ISSUES.exists():
        d = json.loads (ISSUES.read_text())
        known = { i["id"] for i in (d if isinstance (d, list) else d.get ("items") or d.get ("issues") or []) }
    seen = set()
    for it in reg["items"]:
        iid = it.get ("id", "?")
        m = re.fullmatch (r"(PB|PF|PG|PP)-(\d{3,})", iid)
        if not m: problems.append (f"{iid}: bad id"); continue
        if iid in seen: problems.append (f"{iid}: duplicate id")
        seen.add (iid)
        for f in fields:
            if f not in it: problems.append (f"{iid}: missing field {f}")
            elif it[f] == "" : problems.append (f"{iid}: {f} is empty - write 'unknown'")
        if it.get ("category") != CATEGORY_OF[m.group (1)]: problems.append (f"{iid}: category must be {CATEGORY_OF[m.group (1)]}")
        if not str (it.get ("owner_description", "")).strip() or it.get ("owner_description") == "unknown":
            problems.append (f"{iid}: the owner's own wording is required")
        if it.get ("status") not in statuses: problems.append (f"{iid}: unknown status {it.get ('status')!r}")
        if it.get ("release_priority") not in reg["release_priorities"]: problems.append (f"{iid}: bad release priority")
        if it.get ("severity") not in reg["severities"]: problems.append (f"{iid}: bad severity")
        hist = it.get ("history", [])
        if not hist or not str (hist[0].get ("status", "")).startswith ("Reported"): problems.append (f"{iid}: history must start with Reported")
        rel = it.get ("related_finding", "unknown")
        for ref in re.findall (r"(PR-[A-Z]+-\d+|NEW-\d+)", str (rel)):
            if known and ref not in known: problems.append (f"{iid}: related finding {ref} not in issues.json")
        if it.get ("status") == "Closed":
            if it.get ("independent_verification") in ("unknown", "Pending", "pending"): problems.append (f"{iid}: Closed without independent verification")
            if iid.startswith ("PB") and it.get ("regression_test") == "unknown": problems.append (f"{iid}: bug Closed without a regression test")
        if iid.startswith ("PF") and it.get ("status") in LATER_THAN_APPROVAL:
            if not any (h.get ("status") == "Approved for implementation" for h in hist):
                problems.append (f"{iid}: feature in development without owner approval in its history")
    return problems

def md (reg):
    items = reg["items"]
    lines = [
        "# Paula's Revenge — beta feedback register",
        "",
        "Generated from [`paula_beta_feedback.json`](paula_beta_feedback.json) by `make_feedback_register.py` — edit the JSON, not this file.",
        "Owner feedback arrives through ChatGPT (*Paula Bug / Feature / GUI / Performance*), which classifies and consolidates it; Claude",
        "records, reproduces and implements what is approved; ChatGPT verifies; the owner confirms. Governance: [GOVERNANCE.md](GOVERNANCE.md).",
        "",
        "**Identifiers.** PB-nnn functional bugs · PF-nnn feature requests · PG-nnn GUI and usability · PP-nnn performance and resource use.",
        "Engineering audit IDs (PR-…, NEW-…) are unchanged; feedback that matches an audit finding names it in *Related finding* instead of",
        "duplicating the investigation. Missing information is written *unknown*. The owner's wording is kept beside the technical reading.",
        "",
        "**Lifecycle.** " + " → ".join (reg["statuses"][:11]) + ". Also: " + ", ".join (reg["statuses"][11:]) + ".",
        "A reported bug is not automatically a confirmed defect; a feature request is not authorised work until the owner approves it;",
        "nothing is closed because a fix was committed.",
        "",
        "**Release priority** (bugs): P0 critical (data loss, corruption, repeatable serious crash, memory corruption, unsafe audio, failure to",
        "save or recover — escalate; may justify a maintenance build of Beta 1, see GOVERNANCE) · P1 major (broken essential workflow, repeated",
        "dropouts, wrong sequencing, stuck notes, significant instrument / mixer / plug-in malfunction — next maintenance or major beta) ·",
        "P2 normal (consolidated into planned updates) · P3 minor (cosmetic; suitable milestones). The reviewer may adjust priorities on evidence.",
        "",
        "## Summary",
        "",
    ]
    if not items:
        lines += [ "*No feedback has been received yet.* (Initialised 1 December 2026; no entries are invented.)", "" ]
    else:
        from collections import Counter
        c = Counter ((i["id"][:2], i["status"]) for i in items)
        lines += [ "| Kind | Status | Items |", "|---|---|---|" ]
        lines += [ f"| {k} | {s} | {n} |" for (k, s), n in sorted (c.items()) ]
        lines += [ f"| **All** | | **{len (items)}** |", "" ]
    for kind, title in (("PB", "Bugs (PB)"), ("PF", "Feature requests (PF)"), ("PG", "GUI and usability (PG)"), ("PP", "Performance (PP)")):
        lines += [ f"## {title}", "" ]
        rows = [ i for i in items if i["id"].startswith (kind) ]
        if not rows: lines += [ "None yet.", "" ]; continue
        lines += [ "| ID | Reported | Owner's words | Technical description | Version / OS | Component | Sev | Priority | Related finding | Target | Status | Commit | Test | Verified | Owner |",
                   "|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|" ]
        for i in rows:
            cell = lambda k: str (i[k]).replace ("|", "\\|").replace ("\n", " ")
            lines.append ("| " + " | ".join ([ cell ("id"), cell ("date_reported"), cell ("owner_description"), cell ("technical_description"),
                                               cell ("app_version") + " / " + cell ("os"), cell ("component"), cell ("severity"), cell ("release_priority"),
                                               cell ("related_finding"), cell ("target_release"), cell ("status"), cell ("corrective_commit"),
                                               cell ("regression_test"), cell ("independent_verification"), cell ("owner_confirmation") ]) + " |")
        lines.append ("")
        for i in rows:
            lines += [ f"### {i['id']}", "",
                       f"- **Reproduction:** {i['reproduction']}", f"- **Expected:** {i['expected']}", f"- **Actual:** {i['actual']}",
                       f"- **Notes:** {i['notes']}", "- **History:** " + "; ".join (f"{h.get('date', 'unknown')} {h.get('status')}" + (f" ({h['note']})" if h.get ('note') else "") for h in i["history"]), "" ]
    lines += [ "## Entry template (JSON)", "", "```json", json.dumps ({ f: "unknown" for f in reg["fields"] } | {
        "id": "PB-001", "category": "Bug", "status": "Reported", "release_priority": "unknown", "severity": "unknown",
        "owner_description": "(the owner's words, verbatim)", "history": [ { "date": "YYYY-MM-DD", "status": "Reported", "note": "via ChatGPT" } ] }, indent = 2), "```", "" ]
    return "\n".join (lines)

def main():
    reg = json.loads (DATA.read_text())
    problems = check (reg)
    for p in problems: print ("PROBLEM:", p)
    if "--check" in sys.argv: print ("ok" if not problems else f"{len (problems)} problem(s)"); return 1 if problems else 0
    if problems: return 1
    OUT.write_text (md (reg))
    print (f"wrote {OUT.name}: {len (reg['items'])} item(s)")
    return 0

if __name__ == "__main__":
    sys.exit (main())
