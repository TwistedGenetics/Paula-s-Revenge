# Approved POLAR V3 / PW.7 owner handoff — 25 Dec 2026

**Reference only, not an implementation branch.** Jamie approved the designs on 25 Dec 2026. Start implementation from `pw/wp3-storage` at reviewed head `d2dd69d5b29532133e627f62f762665d3a0fcdde`, subject to the brief. This documentation-only branch does not authorise paid CI, packaging, release, merge, or altering the owner testing build.

Read [the complete implementation brief](PAULA_PW7_CLAUDE_IMPLEMENTATION_BRIEF.md) before coding. The six `archive-NN.b64` files together are the exact approved archive (binary stored as text only for connector delivery). The ZIP includes all six standalone interactive HTML references, original detailed V3 design handoff, owner studio results, command/chord screenshot examples, and inner SHA256SUMS.txt. Do not rely on textual description alone. Decode locally, inspect *all* exact HTML references and verify the archive. No need to switch the development working tree to this branch.

From repo root (or equivalent remote-tracking ref):
```sh
git fetch origin design/polar-v3-approved-2026-12-25
python3 - <<'PY'
import base64, hashlib, io, pathlib, subprocess, zipfile
ref = 'FETCH_HEAD'
prefix = 'docs/design/approved-polar-v3-2026-12-25'
parts = [subprocess.check_output(['git','show',f'{ref}:{prefix}/archive-{i:02d}.b64']) for i in range(1,7)]
data = base64.b64decode(b''.join(parts).replace(b'\n',b'').replace(b'\r',b''), validate=True)
assert hashlib.sha256(data).hexdigest() == '39f10d7725f811f95b553164dfb0bbce6da31a85ec7e639f6ce6e3a9c5ca2f7f', "Archive digest mismatch"
out = pathlib.Path('/tmp/paula-pw7-approved-polar')
out.mkdir(parents=True,exist_ok=True)
with zipfile.ZipFile(io.BytesIO(data)) as z:
    assert z.testzip() is None
    for line in z.read('SHA256SUMS.txt').decode().splitlines():
        h, name = line.split('  ',1)
        assert hashlib.sha256(z.read(name)).hexdigest() == h, name
    z.extractall(out)
print(out)
PY
```

Open the extracted HTML at the project viewport sizes in the brief. The archive digest is `39f10d7725f811f95b553164dfb0bbce6da31a85ec7e639f6ce6e3a9c5ca2f7f`. All mockups are visual/interaction only: no actual Paula audio, files, hardware or vendor plug-ins. The original V3 design handoff's proposed-status note is superseded by the owner's approval and the new implementation brief. Preserve the existing native functional behavior, and report any reference mismatch. Do not import prototype demo logic into Paula.
