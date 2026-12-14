<!-- written by Tests/Tb6Inventory.cpp (prv_tb6_inventory) from the code: do not edit by hand -->
# Paula's Revenge - Test Build 6: modulation destination matrix

32 modulators (D8), 8 routes each (256). Every source reaches every destination: a route is (destination, control, amount -1 .. 1 of the control's range), whatever the source.

| Destination / source | LFO | FOLLOWER | STEPPER | RANDOM | KEY | VELOCITY | MACRO | ENV | MSEG | 
|---|---|---|---|---|---|---|---|---|---|
| Built-in effect controls (M) in any slot | yes | yes | yes | yes | yes | yes | yes | yes | yes | 
| Plug-in parameters in any slot | yes | yes | yes | yes | yes | yes | yes | yes | yes | 
| Track VOLUME / SEND A / SEND B (x0 .. x2) | yes | yes | yes | yes | yes | yes | yes | yes | yes | 

(The table's rows are destinations; read "yes" as: a modulator of that source can be routed there.)

- Effect slots: 246 (3 inserts each: tracks 1-16, 2 returns, the master, 63 instruments); built-in effect controls offered as targets: 203 across the built-in effects.
- A MACRO is a source (its knob, moved by hand or by its automation lane), not a destination of the modulators.
- Instrument MACRO knobs (4 each, 4 routes) route to the same effect controls.
- Not targets: a control marked **set** or **hidden** in FX_CAPABILITY_MATRIX.md (the GATE's mode and steps).
- A FOLLOWER or ENV follows a track's notes / level; a factory FX preset's modulators load only into free modulators (WP10).
