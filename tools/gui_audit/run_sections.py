#!/usr/bin/env python3
"""Runs ui2_test's sections, each in a process of its own, and judges them (owner / ChatGPT, 26 Dec 2026, NEW-088).

  run_sections.py <ui2_test> <results folder> [--only a,b,c] [--together] [--repeat N] [--timeout seconds] [--self-test]

One crash ends one section, never the rest. Passed only if every section asked for ran to its end, made checks, failed none and left with
status 0: a crash, a time-out, a missing summary, an unknown name or a run of nothing is a failure. --together: the sections in one process,
in that order (faults that need what an earlier section left behind). --self-test: shows that each kind of failure is caught.
Every process is classed: passed, crash, exception, timed out, checks failed or incomplete; the last line of each run says how many of each, and
outcomes.json in the results folder has them all, with the program's SHA-256. A crash and a failed check are never the same thing.
Standard library only; the same on a Mac, Linux and Windows. Exit status: 0 passed, 1 not passed.
"""
import argparse, ctypes, glob, hashlib, json, os, re, shutil, subprocess, sys, time

OUTCOMES = []
PROGRESS = os.environ.get("PRV_PROGRESS", "")
STALL = int(os.environ.get("PRV_STALL", "240"))        # (the longest quiet stretch of a healthy run on Linux is under 40 s)
LIMIT_MB = int(os.environ.get("PRV_LIMIT_MB", "3000"))  # (a healthy whole run peaks under 700 MB)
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


def footprint(pid):
    """The Mac's own figure for what a program takes, squeezed and swapped memory included (Activity Monitor's "Memory"). Its resident size leaves those out:
    in preflight 51964168506 a planted program took everything unseen until macOS killed it."""
    if sys.platform != "darwin": return 0
    try:
        b = ctypes.create_string_buffer(1024)  # rusage_info_v0: a 16 byte id, seven 64 bit figures, then ri_phys_footprint
        if ctypes.CDLL("/usr/lib/libproc.dylib").proc_pid_rusage(ctypes.c_int(pid), ctypes.c_int(0), b) != 0: return 0
        mb = int.from_bytes(b.raw[72:80], "little") >> 20
        return mb if mb < 1 << 20 else 0
    except Exception:
        return 0


def resident(pid):
    if sys.platform == "win32": return 0
    return max(footprint(pid), resident_only(pid))


def resident_only(pid):
    try:
        return int(subprocess.run(["ps", "-o", "rss=", "-p", str(pid)], capture_output=True, text=True, timeout=10).stdout.strip() or 0) // 1024
    except Exception:
        return 0


def swapped():
    """The Mac squeezes memory a program doesn't touch, so its own figure can look small while the machine runs out: the swap says so."""
    if sys.platform != "darwin": return 0
    try:
        return int(float(re.search(r"used = ([0-9.]+)M", subprocess.run(["/usr/sbin/sysctl", "-n", "vm.swapusage"], capture_output=True, text=True, timeout=10).stdout)[1]))
    except Exception:
        return 0


def doing(label, log, mb):
    """For whoever watches from outside: one line, always up to date."""
    if not PROGRESS: return
    try:
        with open(log, "rb") as f:
            f.seek(max(0, os.path.getsize(log) - 20000))
            at = re.findall(r"^\s+\[run guard\] (.+?): ", f.read().decode("utf-8", "replace"), re.M)
        with open(PROGRESS + ".new", "w") as f:
            f.write("%s: %s, %d MB, disk %d GB free, %d of %d so far passed" % (label, at[-1] if at else "?", mb, shutil.disk_usage("/").free >> 30, sum(x["kind"] == "passed" for x in OUTCOMES), len(OUTCOMES)))
        os.replace(PROGRESS + ".new", PROGRESS)
    except OSError:
        pass


def run(exe, names, folder, label, timeout, extra=None, quiet=False, limit_mb=LIMIT_MB):
    """One process. Returns (passed, checks, failed, words)."""
    os.makedirs(folder, exist_ok=True)
    log = os.path.join(folder, re.sub(r"[^A-Za-z0-9_.-]+", "_", label) + ".txt")
    env = dict(os.environ, UI2_ONLY=",".join(names), **(extra or {}))
    began, status = time.time(), None
    with open(log, "wb") as f:
        p = subprocess.Popen([exe, os.path.join(folder, "pictures")], stdout=f, stderr=subprocess.STDOUT, env=env)
        # (26 Dec 2026, preflight 51951890448: the machine stopped answering and took every log with it) the program is ended before it can do that
        size, moved, stopped, memory, looked = 0, time.time(), "", 0, 0
        while status is None:
            try:
                status = p.wait(0.2)
                break
            except subprocess.TimeoutExpired:
                pass
            now = time.time()
            n = os.path.getsize(log)
            if n != size: size, moved = n, now
            if now - looked >= 0.5:
                looked, m = now, resident(p.pid)
                memory = max(memory, m)
                doing(label, log, m)
                if m > limit_mb: stopped = "it took %d MB of memory (limit %d)" % (m, limit_mb)
                elif swapped() > 4000: stopped = "the machine was running out of memory (over 4 GB swapped out; the program itself: %d MB)" % m
                elif shutil.disk_usage(folder).free < 2 << 30: stopped = "the disk was nearly full"
            if n > 100 << 20: stopped = "it wrote more than 100 MB of log"
            if now - began > timeout: stopped = "TIMED OUT after %d s" % timeout
            elif now - moved > STALL: stopped = "TIMED OUT: nothing new said for %d s" % STALL
            if stopped:
                if sys.platform == "darwin":  # (what it is doing: every thread's stack, by the system's own tool)
                    try:
                        subprocess.run(["/usr/bin/sample", str(p.pid), "2", "-mayDie", "-file", log[:-4] + ".hang.txt"], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, timeout=40)
                    except Exception as e:
                        print("    (no sample: %s)" % e)
                p.kill()
                try:
                    p.wait(20)
                except subprocess.TimeoutExpired:
                    print("    (it could not be ended)")
                break
    text = open(log, errors="replace").read()
    summary = re.search(r"^(\d+) / (\d+) PASSED \(UI2_ONLY=.*?\)( - (\d+) FAILED)?\s*$", text, re.M)
    done = re.findall(r"^SECTION (.+): COMPLETE, (\d+) checks, (\d+) failed\s*$", text, re.M)
    whole = re.search(r"^SECTIONS (\d+) / (\d+) COMPLETE\s*$", text, re.M)
    fails = re.findall(r"^  FAIL.*$", text, re.M)
    checks = int(summary[2]) if summary else len(re.findall(r"^  PASS", text, re.M)) + len(fails)
    why = []
    if status is None: why.append(stopped)
    elif status != 0: why.append("exit status %s" % status)
    if summary is None: why.append("no summary (it stopped early)")
    if [d[0] for d in done] != list(names): why.append("%d of %d sections complete" % (len(done), len(names)))
    if not whole or whole[1] != whole[2] or int(whole[1]) != len(names): why.append("the plan was not finished")
    if any(int(d[1]) == 0 for d in done) or checks == 0: why.append("no checks were made")
    if fails or (summary and summary[1] != summary[2]): why.append("%d checks failed" % len(fails))
    if not why: kind = "passed"
    elif status is None: kind = "timed out" if stopped.startswith("TIMED OUT") else "too much taken"
    elif "ABNORMAL END - std::terminate (an uncaught exception" in text: kind = "exception"
    elif status in (-9, 137): kind = "killed by the system"
    elif status < 0 or status >= 128 or "ABNORMAL END" in text: kind = "crash"
    elif summary is None: kind = "incomplete"
    else: kind = "checks failed"
    at = re.findall(r"^ui2_test: in section: (.*?)\s*$", text, re.M)
    OUTCOMES.append({"label": label, "kind": kind, "section": at[-1] if at else ((re.findall(r"^\s+\[run guard\] (.+?): ", text, re.M) or [""])[-1] if summary is None else ""),
                     "status": status, "memory_mb": memory, "seconds": round(time.time() - began, 1), "raised": len(re.findall(r"^\s*EXCEPTION RAISED", text, re.M)), "why": "; ".join(why)})
    took = time.time() - began
    if not quiet:
        print("%-9s %-34s %4d checks  %5.1f s  %4d MB%s" % ("PASSED" if not why else "NOT PASSED", label[:34], checks, took, memory, "" if not why else "  - " + kind.upper() + ": " + "; ".join(why)))
        for l in fails: print("  " + l[:1200])
        for l in re.findall(r"^\s*(NOT RUN.*)$", text, re.M): print("    " + l[:200])
        for l in re.findall(r"^\s*((?:\[(?:COVERED|WINDOW)\]|EXTENDED ).*)$", text, re.M): print("    " + l[:900])   # (NEW-093: a click another window took, and whose)
        if status is None or summary is None:
            m = re.search(r"^.*(EXCEPTION RAISED|ABNORMAL END).*$", text, re.M)
            print("\n".join("    | " + l[:240] for l in (text[max(0, m.start() - 1500):][:9000] if m else text[-3500:]).split("\n")))
            hang = log[:-4] + ".hang.txt"
            if os.path.exists(hang):
                print("    what it was doing when it was stopped (sample):")
                print("\n".join("    | " + l[:200] for l in open(hang, errors="replace").read().split("Call graph:")[-1].split("\n")[:90]))
            if status is not None: crash_reports(os.path.basename(exe), began, folder, 20)
        elif "EXCEPTION RAISED" in text:
            print("\n".join("    | " + l[:240] for l in text[text.index("EXCEPTION RAISED"):][:6000].split("\n")))
        sys.stdout.flush()
    return (not why, checks, len(fails), "; ".join(why))


def main():
    a = argparse.ArgumentParser()
    a.add_argument("exe"); a.add_argument("folder"); a.add_argument("--only", default=""); a.add_argument("--together", action="store_true")
    a.add_argument("--repeat", type=int, default=1); a.add_argument("--timeout", type=int, default=600); a.add_argument("--self-test", action="store_true")
    a.add_argument("--except", dest="without", default="")
    a.add_argument("--share", default="1/1", help="2/3: the second of three equal shares of the sections")
    o = a.parse_args()
    exe = os.path.abspath(o.exe)
    listed = subprocess.run([exe, "--list"], capture_output=True, text=True, timeout=120)
    names = [l.strip() for l in listed.stdout.split("\n") if l.strip()]
    if listed.returncode != 0 or len(names) < 60:
        print("NOT PASSED: ui2_test --list gave %d sections, status %d\n%s" % (len(names), listed.returncode, listed.stdout[-2000:])); return 1
    if o.self_test:
        first = names[0]
        tests = [("a good section passes", [first], {}, "passed"), ("an unknown name", ["noSuchSection"], {}, "incomplete"), ("no name at all", [], {}, "incomplete"),
                 ("an exception", [first], {"UI2_PLANT_THROW": first}, "exception"), ("a section that checks nothing", [first], {"UI2_PLANT_EMPTY": first}, "checks failed"),
                 ("a crash", [first], {"UI2_PLANT_END": "access"}, "crash"), ("abort", [first], {"UI2_PLANT_END": "abort"}, "crash"), ("std::terminate", [first], {"UI2_PLANT_END": "terminate"}, "crash"),
                 ("a run that never ends", [first], {"UI2_PLANT_END": "hang"}, "timed out"), ("400 MB taken where 200 are allowed", [first], {"UI2_PLANT_END": "memory"}, "too much taken"),
                 ("a run killed from outside", [first], {"UI2_PLANT_END": "killed"}, "killed by the system" if os.name == "posix" else "crash"),
                 ("a run that floods its log", [first], {"UI2_PLANT_END": "flood"}, "too much taken")]
        good = True
        for i, (what, n, extra, want) in enumerate(tests):
            got = run(exe, n, os.path.join(o.folder, "self_test"), "%d" % i, 5 if want == "timed out" else 120, extra, True, 200 if extra.get("UI2_PLANT_END") == "memory" else LIMIT_MB)
            right = got[0] == (want == "passed") and OUTCOMES[-1]["kind"] == want
            good &= right
            print("%s  self-test: %s -> %s" % ("ok  " if right else "BAD ", what, "passed" if got[0] else "not passed, " + OUTCOMES[-1]["kind"] + " (" + got[3] + ")"))
        print("SELF-TEST " + ("PASSED" if good else "NOT PASSED")); return 0 if good else 1
    if o.only:
        names = [n.strip() for n in o.only.split(",") if n.strip()]
    names = [x for x in names if x not in o.without.split(",")]
    k, n = (int(x) for x in o.share.split("/"))
    if not 1 <= k <= n: print("NOT PASSED: no such share"); return 1
    names = names[k - 1::n]
    if not names or o.repeat < 1:
        print("NOT PASSED: nothing to run"); return 1
    ran = good = checks = failed = 0
    bad = []
    for r in range(o.repeat):
        for group in ([names] if o.together else [[n] for n in names]):
            label = ("together" if o.together else group[0]) + (" #%d" % (r + 1) if o.repeat > 1 else "")
            ok, c, f, why = run(exe, group, o.folder, label, o.timeout)
            ran += 1; good += ok; checks += c; failed += f
            if not ok: bad.append(label + ": " + why)
    print("\n%d checks, %d failed, in %d processes" % (checks, failed, ran))
    for b in bad: print("NOT PASSED: " + b)
    kinds = [x["kind"] for x in OUTCOMES]
    print("outcomes: " + ", ".join("%d %s" % (kinds.count(k), k) for k in sorted(set(kinds))))
    with open(os.path.join(o.folder, "outcomes.json"), "w") as f:
        json.dump({"program": exe, "sha256": hashlib.sha256(open(exe, "rb").read()).hexdigest(), "runs": OUTCOMES}, f, indent=1)
    print("SECTIONS %d / %d PASSED" % (good, ran))
    return 0 if good == ran else 1


if __name__ == "__main__":
    sys.exit(main())
