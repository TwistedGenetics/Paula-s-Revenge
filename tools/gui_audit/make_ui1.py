import sys; sys.path.insert(0, "/home/claude/guisnap")
from compare import compose
from PIL import Image
ref = "/home/claude/gui-ref/"; out = "/tmp/ui1final/"
SHEET = [
 (1, "MUTATOR knobs: track, value arc with glow and bright core, colour-B modulation arc with a live dot, a ridged cap lit from inside. Remaining: the concept's cap glow is broader and softer; the rendered ridges are finer."),
 (2, "POLAR knobs: dome, sunken ring, cyan arc with glow, rim dot, three tick dots, violet modulation arc. Remaining: the concept's cyan arc is slightly thicker against a slightly smaller dome."),
 (3, "Sliders: MUTATOR navy slot, A-to-B fill with glow, white thumb; POLAR near-black slot, blue fill, brushed thumb with a lit line. Match."),
 (4, "Keys OFF / ON / ON-B / REC / DISABLED, the BPM box, dropdown and LEDs: same states, colours and type as the sheet. Remaining: the REC dot is a touch larger than the concept's."),
 (5, "Palette and track colours: the hex values are the tokens themselves (drawn from Tokens::make). Remaining: the concept's tile text is slightly brighter."),
 (6, "Titles: the skin name in its own face with glow; MUTATOR's wordmark renders a little larger than the concept's."),
]
SHEET_MARKS = [(1, "L", .08, .17), (1, "R", .08, .17), (2, "L", .57, .17), (2, "R", .57, .17), (3, "L", .17, .28), (3, "R", .69, .28),
               (4, "L", .10, .39), (4, "R", .60, .39), (5, "L", .12, .58), (5, "R", .62, .80), (6, "L", .07, .045), (6, "R", .07, .045)]
compose(ref + "paulas-revenge-skin-components.png", out + "gallery_sheet.png", "ORIGINAL CONCEPT - component sheet",
        "UI-1 - the same sheet rendered by the real components", SHEET_MARKS, SHEET, out + "compare_components.jpg")
MAIN = [
 (1, "Title area as the concept: helix, TWISTED GENETICS, gradient wordmark with glow (POLAR: Barlow, letter-spaced), the song in a key box with the amber unsaved dot, CPU read-out, ? (HELP)."),
 (2, "File row: the concept's keys (SAVE MOD, RENDER WAV, EXPORT SAMPLES are the app's own File commands), then the input group FULL VEL / NOTE-OFFS / CAPTURE (D1). Narrow windows move the least-used keys into MORE."),
 (3, "Transport: the concept's keys and value boxes; MIXER added (D1); TRK moves the cursor to any track (D4)."),
 (4, "Plates as the concept, plus the app's extra controls placed (D1): SHOW ALL in the SEQUENCE title, ADD / NEW / DEL, EDIT menu (cut, copy, paste, duplicate, loop selection), GRID in the BLOCK title, MORE (delete, renumber), EQ/FX."),
 (5, "Lists: screen wells, tall rows, a glowing bar on the selection, BREAK as a hot line and tag. Remaining: the instrument list has less height than the concept's (the extra EQ/FX key row), so POLAR's list type is smaller."),
 (6, "Pattern: bezel, BLK column, headers with LED / name / M S / AUTO bar, track-coloured notes, cursor band, glowing cell cursor, segmented VU per track; the 5-8 panel replaced by the track read-out and TRK (D4). The rows here are demo data drawn by this preview: UI-2 connects the real pattern editor."),
 (7, "Spectrum: bars with white peak caps in the skin's gradient (D3). It shows a real 4096-point analysis of a test signal (kick, snare, detuned saws), so its outline differs from the concept's illustration."),
 (8, "Output row: the app's machines (with A4000) and options (8CH GRIT is the app's name for the concept's CRUNCH), then segmented L / R meters with peak hold."),
 (9, "SEP and master VOL sliders as the concept (D2)."),
 (10, "View row: the app's own view switches as tabs (POLAR angled, a lit foot line on), FOLLOW first as in the concept; the concept's 8 TRK, NAME, HOST PLAY, HOST BPM are not features of the app and are left out. Overflow: MORE."),
]
MAIN_MARKS = [(1, "L", .12, .03), (1, "R", .12, .03), (2, "R", .62, .087), (3, "R", .80, .137), (4, "R", .37, .185), (5, "L", .2, .65), (5, "R", .2, .66),
              (6, "L", .7, .4), (6, "R", .7, .4), (7, "L", .71, .77), (7, "R", .71, .77), (8, "R", .36, .864), (9, "R", .25, .912), (10, "R", .45, .967)]
for n, N in (("mutator", "MUTATOR"), ("polar", "POLAR")):
    compose(ref + f"paulas-revenge-{n}-skin.png", out + f"layout_{n}_1440x940.png", f"ORIGINAL CONCEPT - {N}",
            f"UI-1 - proposed modern layout, rendered ({N}, 1440x940 @2x)", MAIN_MARKS, MAIN, out + f"compare_main_{n}.jpg")
print("done")
