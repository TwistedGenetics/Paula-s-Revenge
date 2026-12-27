#!/usr/bin/env python3
"""PW.8 review E03: an archive restored after the samples' folder has gone. Usage: restore_test.py <prv_project_test>
One process makes it, the folder is deleted, another process (another home folder) opens it. Python's own zip and wave readers,
not Paula's, then look for each WAV's samples inside the files."""
import numpy as np
import os, sys, struct, wave, math, random, shutil, subprocess, tempfile, zipfile, zlib, hashlib
exe = os.path.abspath(sys.argv[1]); root = tempfile.mkdtemp(prefix="e03-"); lib, out, there, home = (os.path.join(root, d) for d in ("my samples", "out", "another place", "another home"))
for d in (lib, out, there, home): os.mkdir(d)
random.seed(8); pcm = {}
for k, name in enumerate(("amen.wav", "kick.wav", "stab.wav")):
    v = [int(26000 * math.exp(-i / (4000 + 3000 * k)) * (math.sin(i * (0.03 + 0.04 * k)) * 0.7 + random.uniform(-.3, .3))) for i in range(22050)]
    pcm[name] = struct.pack("<%dh" % len(v), *v)
    with wave.open(os.path.join(lib, name), "wb") as w: w.setnchannels(1); w.setsampwidth(2); w.setframerate(44100); w.writeframes(pcm[name])
ok = True
def say(good, text):
    global ok; ok = ok and good; print(("ok   " if good else "FAIL ") + text)
def run(*a): r = subprocess.run([exe, *a], capture_output=True, text=True, env=dict(os.environ, HOME=home)); print("     " + r.stdout.strip().replace("\n", "\n     ")); return r.returncode == 0
say(run("e03make", lib, out), "collected from three WAV files")
z = os.path.join(there, "copy.zip"); shutil.copy(os.path.join(out, "Restore.zip"), z); os.remove(os.path.join(out, "Restore.zip"))
def holds(blob, want):   # every sample, in order, within one 16-bit step (an import scales by 32767 / 32768): in the unpacked song's big-endian words
    v = np.frombuffer(want, "<i2").astype(np.int32)
    try: raw = zlib.decompressobj(47).decompress(blob)
    except zlib.error: return False
    for odd in (0, 1):
        w = np.frombuffer(raw[odd:len(raw) - (len(raw) - odd) % 2], ">i2").astype(np.int32); at = np.arange(max(0, len(w) - len(v) + 1))
        for k in range(1, 40):
            at = at[np.abs(w[at + k] - v[k]) <= 1]
        if any(np.max(np.abs(w[a:a + len(v)] - v)) <= 1 for a in at): return True
    return False
with zipfile.ZipFile(z) as f:
    names = f.namelist(); print("     in it: " + ", ".join(n + " (" + str(f.getinfo(n).file_size) + ")" for n in names)); say(f.testzip() is None, "Python's zip reader: every file whole")
    say(not any(n.lower().endswith(".wav") for n in names), "no loose WAV files, as the owner saw")
    song = f.read(next(n for n in names if n.endswith(".prv")))
    for name, want in pcm.items():
        i = next((n for n in names if n.endswith(".prvi") and os.path.splitext(name)[0].upper() in n.upper()), None)
        say(bool(holds(song, want)), "%s: all %d samples are in the .prv" % (name, len(want) // 2))
        say(i is not None and bool(holds(f.read(i), want)), "%s: all of them are in its .prvi too" % name)
        say(not holds(song, want[::-1]), "  control: other sound of the same length isn't found")
shutil.rmtree(lib); say(not os.path.exists(lib), "the samples' folder deleted")
say(run("e03open", z, there), "opened by another process, with another home folder")
h = lambda p: hashlib.sha256(open(p, "rb").read()).hexdigest()
a, b, c = (h(os.path.join(d, n)) for d, n in ((out, "before.f32"), (there, "after.f32"), (there, "prvi.f32"))); loud = max(abs(x[0]) for x in struct.iter_unpack("<f", open(os.path.join(there, "after.f32"), "rb").read()))
say(a == b and loud > .1, "it plays the same, sample for sample (peak %.2f)" % loud); say(a == c, "the .prvi files alone give the same sound")
shutil.rmtree(root); print("PASSED" if ok else "FAILED"); sys.exit(0 if ok else 1)
