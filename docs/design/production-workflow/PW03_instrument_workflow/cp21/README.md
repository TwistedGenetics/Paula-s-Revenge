# CP21 - instrument workflow screenshots (POLAR)

- `before_*` - the pre-CP21 app (pw/programme 0b504d2's gui_audit, GA_MACFB): PARAMS (filter LOW / OFF) and a modulated effect,
  at 1024 x 700, 1280 x 800, 1440 x 940, 2560 x 1440. The INSTRUMENTS panel in the PARAMS shots is the "before" for item 41's key row.
- `after_*` - the same scenes with CP21's final code (792dbcb): VOLUME with OUT (two rows at 1280 / 1440 / 2560, one row at 1024), POLY / MONO in
  the VOL ENVELOPE header, SOLO beside LOOP.
- `cp21_item28_mono_params_1440.png` - MONO on (item 28); `cp21_item29_out_params_1440.png` - OUT at -6.0 DB (item 29);
  `cp21_item41_solo_1024.png` / `_1440.png` - instrument 01 soloed: its row says SOLO, the others dimmed, SOLO lit (item 41);
  `cp21_item57_replace_with_1440.png` - REPLACE - KEEP SETTINGS: what with; `cp21_item57_replaced_tg101_1440.png` - after: 01 is the TG 101 with
  VOL 33 kept (item 57); `cp21_item32_auto_env_1440.png` - a new ENV on 01's FILTER on AUTO: 01 (item 32).
- Taken on Linux (Xvfb + openbox) by gui_audit and ui2_test's instrumentWorkflow group; native screenshots come with the next authorised build.
