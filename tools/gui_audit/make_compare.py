import sys; sys.path.insert(0, "/home/claude/guisnap")
from compare import compose
ref = "/home/claude/gui-ref/"
MAIN = [
 (1, "Title area. Concept: helix logo, TWISTED GENETICS, the gradient PAULA'S REVENGE wordmark, a song-name box with the unsaved dot, a CPU read-out and ?. App: a small helix only (and the app has no live CPU read-out); the title row is taken by buttons; the song name is not shown at 1440x940 (it appears only when there is room, e.g. 3840 wide)."),
 (2, "Toolbar. Concept: a separate file row (NEW LOAD SAVE SAVE AS UNDO REDO SAVE MOD RENDER WAV EXPORT SAMPLES, A- A+). App: HELP..CAPTURE squeezed into the title row; SAVE MOD / RENDER WAV / EXPORT SAMPLES are not on the main window."),
 (3, "Transport row. Concept: spaced, rounded keys, coloured state faces (SONG green, EDIT red, LOOP cyan), TRK box. App: keys touch each other, labels fill the key edge to edge (no padding), FOLLOW and MIXER appended."),
 (4, "Panels. Concept: three padded plates (SEQUENCE / BLOCK / INSTRUMENTS) with gaps and a lit LED title. App: the plates touch, the type is oversized for the plate, and the plates are filled to the edge."),
 (5, "Controls added after the concept (SHOW ALL, ADD, CUT / COPY / PASTE, DUPLICATE, LOOP SELECTION, GRID, NUM -/+, EQ/FX, A4000, 8CH GRIT, REC AUTO, GROOVE, RADIO, AUTOMATION, LIVE, FULL VEL, NOTE-OFFS, CAPTURE...): kept, but they have no designed place, so every panel is crowded."),
 (6, "Lists. Concept: recessed navy wells, tall rows, a 3px colour-A bar on the selection, BREAK as a coral line and tag. App: rows cut off at the well's foot (half a row shows), retro scroll arrows, no BREAK tag."),
 (7, "Track headers. Concept: an LED, 'Track 1', M and S keys, a coloured AUTO bar. App: a filled colour box with the name, an AUTO slider; no LED, no M / S on the header."),
 (8, "A per-track waveform strip (app only) sits between the headers and the pattern; the concept has none."),
 (9, "TRACKS 5-8 page panel (app only) takes ~7% of the width on the right; the concept spends that width on the four tracks."),
 (10, "Spectrum. Concept: discrete bars, colour A to B, white peak caps. App: a filled curve (the app's default spectrum style), so the concept's look never appears unless the user changes the style."),
 (11, "Output row. Concept: models and options as keys, then long segmented L / R meters. App: the meters are two small colour chips after a VOL number box."),
 (12, "Concept has SEP and master VOL sliders (colour-A gradient, white thumb). App: no slider row; SEP exists but lives in a menu (right-click a machine button, or View), master VOL is a number box."),
 (13, "View tabs. Concept: one row with a status read-out (SONG PLAY - LOOP 2 - POS). App: the row runs edge to edge; the status text is cut off ('SKIN: MUT...')."),
]
MAIN_MARKS = [
 (1, "L", .12, .03), (1, "R", .02, .025), (2, "L", .34, .087), (2, "R", .30, .025), (3, "L", .16, .137), (3, "R", .15, .068),
 (4, "L", .07, .185), (4, "R", .07, .106), (5, "R", .22, .38), (6, "L", .21, .26), (6, "R", .10, .272),
 (7, "L", .53, .206), (7, "R", .50, .106), (8, "R", .50, .157), (9, "R", .93, .45), (10, "L", .71, .77), (10, "R", .70, .89),
 (11, "L", .67, .864), (11, "R", .93, .943), (12, "L", .25, .912), (13, "L", .30, .967), (13, "R", .96, .984),
]
for skin, cname in (("mutator", "MUTATOR"), ("polar", "POLAR")):
    compose(ref + f"paulas-revenge-{skin}-skin.png", ref + f"now_{skin}/01_main.png",
            f"ORIGINAL CONCEPT - {cname} (paulas-revenge-{skin}-skin.png)", f"RUNNING APP - {cname}, main window (main e9348ec, 1440x940 @2x)",
            MAIN_MARKS, MAIN, ref + f"compare/{skin}_main.jpg")
# synthesiser page vs the component sheet (no synth-page concept exists)
SYN = [
 (1, "Concept knobs: illuminated rings (MUTATOR colour A with a colour-B modulation arc; POLAR a cyan arc on a dark dome, violet modulation). App: the vintage brass / black knobs of the panel look."),
 (2, "Panel surface: under MUTATOR and POLAR the SUB page is the cream TG SUB-1 vintage panel (EnginePage::lookFor picks the panel by synth, ignoring the skin)."),
 (3, "Section headers: coloured vintage bars (MODE / OSCILLATOR); the concept's section style is the lit-LED title (MUTATOR) or the centred cap title with hairlines (POLAR)."),
 (4, "Keys and switches: vintage lever switches and tabs; the concept's keys, ON / ON-B / REC states and LEDs are not used on the synth pages."),
 (5, "Value read-outs: small text under each knob; the concept uses screen-well value boxes in JetBrains Mono."),
]
SYN_MARKS = [(1, "L", .13, .17), (1, "R", .59, .38), (2, "R", .80, .55), (3, "R", .72, .27), (4, "L", .14, .39), (4, "R", .61, .55), (5, "L", .11, .44), (5, "R", .70, .61)]
for skin, cname in (("mutator", "MUTATOR"), ("polar", "POLAR")):
    compose(ref + "paulas-revenge-skin-components.png", ref + f"now_{skin}/06_synth_sub.png",
            "ORIGINAL CONCEPT - components (paulas-revenge-skin-components.png)", f"RUNNING APP - {cname}, SUB synthesiser page",
            SYN_MARKS, SYN, ref + f"compare/{skin}_synth_sub.jpg")
MIX = [
 (1, "Faders: the concept's sliders (colour-A gradient track, white thumb) / POLAR's metal thumb are not used; the mixer draws a plain vertical line with a flat cap."),
 (2, "Meters: solid coloured bars without segments, scale, or peak indicators."),
 (3, "Strip controls: EQ, insert slots, sends and AUTO are generic keys with '---' placeholders; no send / return / master distinction beyond the label."),
 (4, "No knobs anywhere in the mixer (pan and sends are text boxes); the concept's knob set is not reused."),
]
MIX_MARKS = [(1, "L", .19, .28), (1, "R", .06, .30), (2, "R", .20, .52), (3, "R", .30, .10), (4, "L", .07, .17), (4, "R", .79, .145)]
for skin, cname in (("mutator", "MUTATOR"), ("polar", "POLAR")):
    compose(ref + "paulas-revenge-skin-components.png", ref + f"now_{skin}/02_mixer.png",
            "ORIGINAL CONCEPT - components", f"RUNNING APP - {cname}, mixer", MIX_MARKS, MIX, ref + f"compare/{skin}_mixer.jpg")
