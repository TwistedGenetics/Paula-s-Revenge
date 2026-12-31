#!/usr/bin/env python3
# ACCEPTANCE_REGISTER.md from paula_beta_feedback.json: what is implemented and still without Jamie's word, by the page he meets it on. Every such entry must be here once, or this stops.
#   python3 make_acceptance_register.py
import json
D = {x['id']: x for x in json.load(open('paula_beta_feedback.json'))['items']}
def accepted(x): return x['owner_confirmation'].lower().startswith(('passed', 'confirmed', 'pass', 'appears', 'macos', 'polar', 'triplets'))
OUT = {'Rejected with justification', 'Deferred', 'Blocked', 'Not reproducible', 'Triaged', 'Reproduced', 'Closed'}
WAIT = [k for k, x in D.items() if not accepted(x) and x['status'] not in OUT]
# where it was last proved on a Mac: the whole native test (PW.8's 2370 / 2370, or PW.9's), or only its own sections in a studio build, or not yet
PART = {'PB-046', 'PF-083', 'PB-047', 'PF-020', 'PF-024', 'PF-085'}; NONE = {'PB-043', 'PB-044', 'PB-045', 'PF-084', 'PB-048', 'PB-049', 'PB-050', 'PB-051', 'PF-086', 'PG-047', 'PG-048'}
PAGES = [
 ('First: these four open the way to removing the old skins (PW.8)', [
  ('Mixer strips line up, whatever is loaded in them', 'PG-044'), ('DRAW in the modulation dock has a grid, SNAP and a bend for each slope', 'PF-069'), ('Help > Keyboard Shortcuts opens a list you can search', 'PF-070'), ('Double-click an empty insert: the effects to load', 'PG-045')]),
 ('Pattern', [
  ('Drag a track by its header: the tracks renumber', 'PF-033'), ('The highlight, EDIT and the cursor behave; clicking a note only selects it', 'PB-007 PG-037 PF-003'), ('Tracks and names scroll with 16 tracks; the pages have keys (Alt+arrows)', 'PF-004 PG-042 PF-071'),
  ('LOOP a few lines, move it, double it', 'PF-005'), ('MUTE and SOLO on the header agree with the mixer; the two meters agree', 'PG-008 PB-015'), ('The tracks an instrument plays on are marked', 'PG-033'), ('The red outline while EDIT is on, and its switch', 'PG-038'), ('Commands are easy to enter and read; fades (E3x, EFx) and the reverb throw (%xy) work', 'PF-012 PF-007 PF-013 PB-044')]),
 ('Sequence, blocks and arranger', [
  ('The block list: names, colours, CLEAR, keys', 'PG-001 PG-002 PF-039 PB-030'), ('Sections and markers', 'PG-003 PF-006'), ('Names are easy to type', 'PG-004 PG-006'), ('The arranger: moving, copying, pasting, the lane over the pattern', 'PG-005 PF-001 PF-002 PG-009 PF-014 PF-017'), ('Unused blocks and instruments can be cleared out', 'PF-015 PF-016'), ('A block used elsewhere is marked', 'PG-039')]),
 ('Top of the window and transport', [
  ('PLAY, STOP and SPACE do what you expect', 'PG-011 PG-012 PG-014'), ('HOME, FOLLOW and the transport where you want them', 'PG-040 PG-043 PG-046'), ('PARAMS, EDIT and INSTR FX beside HOME; PHRASES beside TABLE', 'PG-047 PG-048'), ('The clock; no song name in the title bar; the name Twisted Tracker', 'PF-056 PG-035 PF-010'), ('POLAR: the look of the main window, its borders and rows', 'PG-015 PG-023 PG-024 PG-032'), ('The logo: the name moves in colour too', 'PF-084 PB-050')]),
 ('Samples and recording', [
  ('Loading another sample keeps the settings, and starts in its folder', 'PB-011 PG-036 PG-010'), ('The middle line of the waveform', 'PG-029'), ('Part of a sample to a new instrument (Cmd+D)', 'PF-072')]),
 ('Instruments and presets', [
  ('A sampled bass without clicks on a track, POLY and MONO (NOTE RELEASE)', 'PB-048'), ('808 and 909 without clicks', 'PB-005 PB-006'), ('Presets of the built-in synths load and save', 'PF-011'), ('A first GRANULAR no longer holds the window', 'PB-045'), ('PHRASES and VISUALS: every key seen whole', 'PB-043')]),
 ('Tables', [('The TABLE BANK, and a table chosen by a note', 'PF-027'), ('Commands in tables, as in the pattern', 'PF-028')]),
 ('Plug-ins', [
  ("Their own windows open and come back; they keep their settings", 'PF-018 PG-022 PG-025 PG-026'), ('Favourites; deleting one from a slot', 'PB-014 PF-047')]),
 ('Mixer, EQ and effects', [
  ('Eight inserts, four on an instrument; right-click copies, pastes, clears', 'PF-034 PF-037 PF-029'), ('Groups and sends', 'PF-035'), ("Names follow the tracks'", 'PG-030'), ('The EQ page: only the EQ, notes under the mouse, A / B and saved EQs', 'PG-031 PF-036 PF-048'), ('The built-in effects fill the page', 'PG-027 PG-028')]),
 ('Automation', [('Right-click a control to automate it; recorded moves can be seen and edited', 'PF-025 PF-026'), ('Arrow keys stay in the list you are in', 'PB-010')]),
 ('Twisted Drum Lab', [('In time and at once in a real song', 'PB-046'), ('Rolls and fades', 'PF-083'), ("Every lane its own colour, in your scheme", 'PB-047'), ('FOLLOW SONG GROOVE', 'PF-085')]),
 ('Playing and timing', [('What you see is in time with what you hear', 'PF-055'), ('UNDO while it plays: no glitch', 'PB-004')]),
 ('Rendering and bouncing', [('RENDER WAV sounds like the song', 'PB-001'), ('BOUNCE an AU or VST track, three ways', 'PF-032'), ('EXPORT MP3', 'PF-020')]),
 ('Saving, notes and files', [('LOAD: the latest projects', 'PF-086'), ('SAVE asks nothing it needn\'t', 'PB-051'), ('One project after another: no delay', 'PB-049'), ('AUTOSAVE', 'PF-019'), ('Song notes, with their own key, and the file beside a project', 'PF-021 PG-041 PF-052'), ('The app keeps its files where you set them', 'PF-022')]),
 ('Help', [('The manual in HELP, and the PDFs', 'PF-024')]),
]
used = [i for _, r in PAGES for _, ids in r for i in ids.split()]
assert len(used) == len(set(used)), sorted(i for i in used if used.count(i) > 1)
assert set(used) == set(WAIT), (sorted(set(WAIT) - set(used)), sorted(set(used) - set(WAIT)))
def mac(ids):
    ids = set(ids.split()); return 'not yet' if ids <= NONE else 'its own checks' if ids & (PART | NONE) else 'whole test'
done = sum(accepted(x) for x in D.values()); lines = sum(len(r) for _, r in PAGES); o = []
o.append(f'''# Acceptance register, by page
_Generated by make_acceptance_register.py from the feedback register. Not a test to sit down to: **tick a line when you have used it and it was right.** One word to Claude or ChatGPT does it ("mixer page: all fine")._

**{done} entries are accepted already and aren't here.** These {len(WAIT)}, in {lines} lines, are implemented and pass their automated tests; only your word is missing. None is work left to do.

- **On a Mac:** *whole test* = passed in the last full native test it was part of (PW.8, 2370 of 2370; PW.9). *Its own checks* = only its own part was run there. *Not yet* = Linux only.
- If something is wrong, say what you saw. It becomes a correction.
''')
for name, rows in PAGES:
    o.append(f'## {name}\n| Used, and right? | What | On a Mac | Entries |\n|---|---|---|---|'); o += [f"| [ ] | {t} | {mac(ids)} | {', '.join(ids.split())} |" for t, ids in rows]; o.append('')
open('ACCEPTANCE_REGISTER.md', 'w').write('\n'.join(o)); print(done, 'accepted;', len(WAIT), 'waiting in', lines, 'lines')
