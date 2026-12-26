"""PW.7: the approved POLAR references, rendered in a real browser at the owner's sizes (docs/design/approved-polar-v3-2026-12-25/reference).
   python3 tools/polar_reference/render_reference.py <out> [size ...] [--only name,...]
Every state is reached by the page's own buttons. Barlow Condensed (Resources/fonts) must be installed for the browser: it is the face the page asks for."""
import sys, pathlib
from playwright.sync_api import sync_playwright
REF = pathlib.Path(__file__).resolve().parents[2] / "docs/design/approved-polar-v3-2026-12-25/reference"
V3 = "Paula_POLAR_Widescreen_POC_v3.html"
A = lambda a: ("act", a)
STATES = {
 "home": [], "home_playing": [A("play:song")], "home_recording": [A("play:song"), A("edit-mode")], "home_edit": [A("edit-mode")],
 "focus_sequence": [("area", "sequence")], "focus_arranger": [("area", "arranger")], "focus_block": [("area", "block")], "focus_instruments": [A("instrument:02")],
 "showall": [A("showall")], "pattern_focus": [A("homefocus")], "automation": [A("toggle:automation")], "notes": [A("notes")], "menu": [A("menu")], "inst_more": [A("inst-more")],
 "rec_options": [("ctx", "edit-mode")], "load_kinds": [A("loadinstrument")],
 "params": [A("page:params")], "synth": [A("page:synth")], "sample": [("inst", "01"), A("page:sample")], "host": [("inst", "03"), A("page:host")], "fx": [A("page:fx")], "fx2": [A("page:fx"), A("slot:1")], "fx_host": [A("page:fx"), A("slot:3")],
 "synth_focus": [A("page:synth"), A("focus")], "synth_dock_closed": [A("page:synth"), A("collapse")], "synth_popup": [A("page:synth"), ("inspect", "cut")],
 "mixer": [A("mixer")], "mixer_mod": [A("mixer"), A("collapse")], "mixer_full": [A("mixer"), A("mixmode:full")], "mixer_faders": [A("mixer"), A("mixmode:faders")], "mixer_16": [A("mixer"), A("mix-width:16")], "groups": [A("page:groups")],
 "eq": [A("mixer"), A("mixeq:T1")], "matrix": [A("matrix")], "table": [A("page:table")], "table_bank": [A("page:table"), A("table-view:TABLE BANK")], "radio": [A("page:radio")], "radio_playing": [A("page:radio"), A("radio-play")],
 "browser": [A("loadinstrument"), A("load-kind:SAMPLE")], "browser_synths": [A("loadinstrument"), A("load-kind:BUILT-IN SYNTH")], "browser_plugins": [A("loadinstrument"), A("load-kind:AU/VST")], "browser_saved": [A("loadinstrument"), A("load-kind:SAVED INSTRUMENT")],
 "load_ask": [A("loadinstrument"), A("load-kind:SAMPLE"), A("browser-load")], "fxpicker": [A("page:fx"), A("fx-picker-open")],
 "sampling": [A("loadinstrument"), A("load-kind:RECORD")], "sampling_armed": [A("loadinstrument"), A("load-kind:RECORD"), A("sample-trigger:THRESHOLD"), A("sample-record")],
 "sampling_recording": [A("loadinstrument"), A("load-kind:RECORD"), A("sample-record")], "sampling_done": [A("loadinstrument"), A("load-kind:RECORD"), A("sample-record"), A("sample-stop")],
}
OTHER = {"direct_radio": "Paula_POLAR_V3_Radio_Preview.html", "direct_trackfx": "Paula_POLAR_V3_Track_FX_Preview.html", "direct_commands": "Paula_POLAR_V3_Effect_Commands_Preview.html", "direct_chords": "Paula_POLAR_V3_Chord_Picker_Preview.html", "v2_home": "Paula_POLAR_Widescreen_POC_v2.html"}
def main():
    a = sys.argv[1:]; only = None
    if "--only" in a: i = a.index("--only"); only = a[i + 1].split(","); del a[i:i + 2]
    out = pathlib.Path(a[0]); out.mkdir(parents=True, exist_ok=True); sizes = a[1:] or ["1280x800", "1440x940", "1920x1080", "2056x1224"]
    with sync_playwright() as p:
        b = p.chromium.launch(executable_path="/usr/bin/google-chrome")
        for size in sizes:
            w, h = map(int, size.split("x")); pg = b.new_page(viewport={"width": w, "height": h})
            for name, steps in list(STATES.items()) + [(k, None) for k in OTHER]:
                if only and name not in only: continue
                pg.goto((REF / (OTHER[name] if steps is None else V3)).as_uri())
                for kind, v in steps or []:
                    if kind == "act": pg.locator(f'[data-act="{v}"]').first.dispatch_event("click")
                    if kind == "ctx": pg.locator(f'[data-act="{v}"]').first.click(button="right")
                    if kind == "area": pg.evaluate("a=>{const e=document.querySelector(`[data-area=${a}]`);e.dispatchEvent(new MouseEvent('click',{bubbles:true}))}", v)
                    if kind == "inst": pg.locator("[data-inst]").select_option(v)
                    if kind == "inspect": pg.locator(f'[data-inspect="{v}"]').first.dispatch_event("click")
                pg.wait_for_timeout(120); pg.screenshot(path=str(out / f"{name}_{size}.png"))
            pg.close(); print(size, "done")
main()
