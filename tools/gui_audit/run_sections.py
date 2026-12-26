#!/usr/bin/env python3
"""Runs ui2_test's sections, each in a process of its own, and judges them (owner / ChatGPT, 26 Dec 2026, NEW-088).

  run_sections.py <ui2_test> <results folder> [--only a,b,c] [--together] [--repeat N] [--timeout seconds] [--self-test]

One crash ends one section, never the rest. Passed only if every section asked for ran to its end, made checks, failed none and left with
status 0: a crash, a time-out, a missing summary, an unknown name or a run of nothing is a failure. --together: the sections in one process,
in that order (faults that need what an earlier section left behind). --self-test: shows that each kind of failure is caught.
Standard library only; the same on a Mac, Linux and Windows. Exit status: 0 passed, 1 not passed.
"""
import argparse, glob, json, os, re, shutil, subprocess, sys, time

REPORTS = [os.path.expanduser("~/Library/Logs/DiagnosticReports"), "/Library/Logs/DiagnosticReports"]


def crash_reports(program, since, folder, wait):
    """macOS writes its report a little after the crash: wait for it, keep it, and say what matters of it here."""
    if sys.platform != "darwin":
        return
    found, end = [], time.time() + wait
    while time.time() < end:
        found = [f for d in REPORTS for f in glob.glob(os.path.join(d, program + "*")) if os.path.isfile(f) and os.path.getmtime(f) >= since - 1]
        if found:
            time.sleep(1)
            break
        time.sleep(1)
    if not found:
        print("    (macOS wrote no crash report within %d s)" % wait)
    for f in found:
        try:
            shutil.copy(f, folder)
            print("    macOS crash report kept: " + os.path.basename(f))
            body = json.loads(open(f, errors="replace").read().split("\n", 1)[1])
            print("    exception: %s; termination: %s" % (json.dumps(body.get("exception")), json.dumps(body.get("termination"))))
            print("    said by the system: " + json.dumps(body.get("asi"))[:1500])
            images = body.get("usedImages", [])
            threads = [("raised at", body.get("lastExceptionBacktrace") or [])] + [("crashed thread", t.get("frames", [])) for t in body.get("threads", []) if t.get("triggered")]
            for title, frames in threads:
                for i, fr in enumerate(frames[:40]):
                    image = images[fr["imageIndex"]].get("name", "?") if fr.get("imageIndex", -1) < len(images) else "?"
                    print("      %s %2d %s %s + %s" % (title, i, image, fr.get("symbol", hex(fr.get("imageOffset", 0))), fr.get("symbolLocation", "")))
        except Exception as e:  # (the report is kept either way)
            print("    (its text couldn't be summed up: %s)" % e)


def run(exe, names, folder, label, timeout, extra=None, quiet=False):
    """One process. Returns (passed, checks, failed, words)."""
    os.makedirs(folder, exist_ok=True)
    log = os.path.join(folder, re.sub(r"[^A-Za-z0-9_.-]+", "_", label) + ".txt")
    env = dict(os.environ, UI2_ONLY=",".join(names), **(extra or {}))
    began, status = time.time(), None
    with open(log, "wb") as f:
        p = subprocess.Popen([exe, os.path.join(folder, "pictures")], stdout=f, stderr=subprocess.STDOUT, env=env)
        try:
            status = p.wait(timeout)
        except subprocess.TimeoutExpired:
            if sys.platform == "darwin":  # (where it hangs: every thread's stack, by the system's own tool)
                subprocess.run(["/usr/bin/sample", str(p.pid), "3", "-file", log[:-4] + ".hang.txt"], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
            p.kill()
            p.wait()
    text = open(log, errors="replace").read()
    summary = re.search(r"^(\d+) / (\d+) PASSED \(UI2_ONLY=.*?\)( - (\d+) FAILED)?\s*$", text, re.M)
    done = re.findall(r"^SECTION (.+): COMPLETE, (\d+) checks, (\d+) failed\s*$", text, re.M)
    whole = re.search(r"^SECTIONS (\d+) / (\d+) COMPLETE\s*$", text, re.M)
    fails = re.findall(r"^  FAIL.*$", text, re.M)
    checks = int(summary[2]) if summary else len(re.findall(r"^  PASS", text, re.M)) + len(fails)
    why = []
    if status is None: why.append("TIMED OUT after %d s" % timeout)
    elif status != 0: why.append("exit status %s" % status)
    if summary is None: why.append("no summary (it stopped early)")
    if [d[0] for d in done] != list(names): why.append("%d of %d sections complete" % (len(done), len(names)))
    if not whole or whole[1] != whole[2] or int(whole[1]) != len(names): why.append("the plan was not finished")
    if any(int(d[1]) == 0 for d in done) or checks == 0: why.append("no checks were made")
    if fails or (summary and summary[1] != summary[2]): why.append("%d checks failed" % len(fails))
    took = time.time() - began
    if not quiet:
        print("%-9s %-34s %4d checks  %5.1f s%s" % ("PASSED" if not why else "NOT PASSED", label[:34], checks, took, "" if not why else "  - " + "; ".join(why)))
        for l in fails: print("  " + l[:1200])
        for l in re.findall(r"^\s*(NOT RUN.*)$", text, re.M): print("    " + l[:200])
        if status is None or summary is None:
            m = re.search(r"^.*(EXCEPTION RAISED|ABNORMAL END).*$", text, re.M)
            print("\n".join("    | " + l[:240] for l in (text[max(0, m.start() - 1500):][:9000] if m else text[-3500:]).split("\n")))
            crash_reports(os.path.basename(exe), began, folder, 20 if status is not None else 1)
        elif "EXCEPTION RAISED" in text:
            print("\n".join("    | " + l[:240] for l in text[text.index("EXCEPTION RAISED"):][:6000].split("\n")))
        sys.stdout.flush()
    return (not why, checks, len(fails), "; ".join(why))


def main():
    a = argparse.ArgumentParser()
    a.add_argument("exe"); a.add_argument("folder"); a.add_argument("--only", default=""); a.add_argument("--together", action="store_true")
    a.add_argument("--repeat", type=int, default=1); a.add_argument("--timeout", type=int, default=600); a.add_argument("--self-test", action="store_true")
    o = a.parse_args()
    exe = os.path.abspath(o.exe)
    listed = subprocess.run([exe, "--list"], capture_output=True, text=True, timeout=120)
    names = [l.strip() for l in listed.stdout.split("\n") if l.strip()]
    if listed.returncode != 0 or len(names) < 60:
        print("NOT PASSED: ui2_test --list gave %d sections, status %d\n%s" % (len(names), listed.returncode, listed.stdout[-2000:])); return 1
    if o.self_test:
        first = names[0]
        tests = [("a good section passes", [first], {}, True), ("an unknown name", ["noSuchSection"], {}, False), ("no name at all", [], {}, False),
                 ("an exception", [first], {"UI2_PLANT_THROW": first}, False), ("a section that checks nothing", [first], {"UI2_PLANT_EMPTY": first}, False),
                 ("a crash", [first], {"UI2_PLANT_END": "access"}, False), ("abort", [first], {"UI2_PLANT_END": "abort"}, False), ("std::terminate", [first], {"UI2_PLANT_END": "terminate"}, False)]
        good = True
        for i, (what, n, extra, want) in enumerate(tests):
            got = run(exe, n, os.path.join(o.folder, "self_test"), "%d" % i, o.timeout, extra, True)
            good &= got[0] == want
            print("%s  self-test: %s -> %s" % ("ok  " if got[0] == want else "BAD ", what, "passed" if got[0] else "not passed (" + got[3] + ")"))
        print("SELF-TEST " + ("PASSED" if good else "NOT PASSED")); return 0 if good else 1
    if o.only:
        names = [n.strip() for n in o.only.split(",") if n.strip()]
    if not names or o.repeat < 1:
        print("NOT PASSED: nothing to run"); return 1
    ran = good = checks = failed = 0
    bad = []
    for r in range(o.repeat):
        for group in ([names] if o.together else [[n] for n in names]):
            label = ("together" if o.together else group[0]) + (" #%d" % (r + 1) if o.repeat > 1 else "")
            ok, c, f, why = run(exe, group, o.folder, label, o.timeout * (len(group) if o.together else 1))
            ran += 1; good += ok; checks += c; failed += f
            if not ok: bad.append(label + ": " + why)
    print("\n%d checks, %d failed, in %d processes" % (checks, failed, ran))
    for b in bad: print("NOT PASSED: " + b)
    print("SECTIONS %d / %d PASSED" % (good, ran))
    return 0 if good == ran else 1


if __name__ == "__main__":
    sys.exit(main())
