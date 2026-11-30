# Paula's Revenge - the engineering issue register (source of truth).
# Generates ISSUE_REGISTER.md and issues.json:  python3 docs/engineering/register_data.py
#
# Disposition (what the source shows, checked by reading the code at the audit snapshot e9348ec):
#   CONFIRMED        the observation is true of the current code; a fix is planned
#   CONFIRMED-MEASURE the code pattern is there; whether it is a defect (audible / harmful) is decided by the DSP lab
#                    before any change - several are intentional vintage character
#   PARTIAL          part of the observation holds, part doesn't (see evidence)
#   NOT-REPRODUCED   the current callers can't produce it (see evidence); hardened / tested only
#   NEEDS-RUNTIME    can't be settled by reading: needs ThreadSanitizer / AddressSanitizer / a soak
#   BY-DESIGN        intentional behaviour; documented, an option at most
# Status: OPEN, IN-PROGRESS, FIXED (with commit + evidence), WONTFIX (with reason)
import json, os, sys

SNAP = "e9348ec"
R = []
def I(id, title, prio, where, disp, evidence, plan, gate, status="OPEN", fix=""):
    R.append(dict(id=id, title=title, priority=prio, location=where, disposition=disp, evidence=evidence,
                  plan=plan, gate=gate, status=status, fix=fix))

# ------------------------------------------------------------------ AUDIO ENGINEERING
I("PR-AUD-001", "Blocking audio callback spinlock", "H", "Source/PluginProcessor.cpp:479 processBlock (juce::SpinLock held for the whole render)",
  "CONFIRMED", "processBlock takes `lock` (SpinLock) before rendering and holds it to the end of the block; every GUI edit (withLock) and replaceSong/getStateInformation take the same lock, so a long message-thread hold spins the audio thread. Diagnostics already times the wait (lockAsked/lockGot) but only reports waits above its threshold (see QA-002).",
  "PROGRESS (batch 6): measurement in place (PR-QA-002); the long holders found by a scan of all ~300 withLock bodies were moved out: copying every instrument for sample export, copying blocks for chord conversion, running transient detection for AUTO SLICE, copying the sample for STRETCH, and freeing the old sample (SAMPLE BROWSER into GRANULAR / PAD, BOUNCE, RESAMPLE) - all now outside the lock (copies/compute before, frees after, swaps inside). Remaining: field data from the new hold report. Step 1 (G2): measure - lock-wait histogram in the lab's stress mode. Step 2: move the long holders off the lock (AUD-016 serialization, AUD-018 replacement, AUD-017 recorder). Step 3: try-lock in processBlock with a defined fallback (render silence-safe continuation of the last state is NOT acceptable for a tracker; instead keep the lock but bound every holder to O(edit)). A full immutable-snapshot architecture is the long-term option (PERF-016 prerequisite), not attempted in one change.", "G2")
I("PR-AUD-002", "Callback heap allocation", "H", "Source/PluginProcessor.cpp:437-447 processBlock",
  "CONFIRMED", "prepareToPlay sizes scratch to max(samplesPerBlock, 512); processBlock re-allocates 7 HeapBlocks + vintage + cvBuf when a host delivers a larger block (allowed by some hosts/devices).",
  "Never allocate in processBlock: process an oversized host block in sub-blocks of scratchSize (MIDI split by sample position). Regression test: block larger than prepared, allocation counter must stay 0.", "G2")
I("PR-AUD-003", "Acid post-decimation protection", "H", "Source/engine/AcidSynth.cpp:119-121 render",
  "CONFIRMED-MEASURE", "After the 4x decimator, |o|>1.5 goes through a tanh knee at the base rate. Only active above 1.5 (~+3.5 dBFS internal), so normal levels are untouched; when active it can alias.",
  "Lab: overload sine/two-tone at 48 kHz vs converged reference; count samples above 1.5 on factory presets. Shared fix with DSP-030/031/006/015/024/025 (one 'internal headroom guard', moved inside the oversampled domain or ADAA) only if the lab shows activation on real presets.", "G4")
I("PR-AUD-004", "Acid MIDI capacity mismatch", "H", "Source/engine/AcidSynth.cpp:94,138-141",
  "CONFIRMED", "events.reserve(256) but pushes allowed up to 1024 -> vector can reallocate on the audio thread above 256 queued events.",
  "Shared fixed-capacity event queue (see AUD-010).", "G2")
I("PR-AUD-005", "Acid held-note storage", "M", "Source/engine/AcidSynth.cpp:95,193-205",
  "CONFIRMED", "held.reserve(32); notes are unique (erase-then-push) so at most 128 entries, but anything past 32 reallocates on the audio thread.",
  "Fixed array of 128 note slots (allocation-free, same order semantics). Test: hold 40 notes, release in random order, zero allocations, same output as before.", "G2")
I("PR-AUD-006", "Acid stable sort", "H", "Source/engine/AcidSynth.cpp:219 renderHi",
  "CONFIRMED", "std::stable_sort may call operator new (temporary buffer) - libstdc++/libc++ both do for n>~15. Called every chunk on the audio thread.",
  "Allocation-free stable insertion sort in the shared queue (events arrive almost sorted: O(n)).", "G2")
I("PR-AUD-007", "Lazy FIR initialization", "M", "Source/engine/Oversample.h:21-43 OsFilter::taps()",
  "PARTIAL", "Function-local static: first call computes 96 Kaiser taps (Bessel series) on whichever thread calls first - usually the audio thread on the first note - and takes the static-init guard. std::array: no heap allocation (that part of the observation does not hold).",
  "Compute at static-initialisation time (namespace-scope constant initialised at load) so the audio thread never runs it. Test: taps identical bit-for-bit.", "G2")
I("PR-AUD-008", "Latency clamping", "M", "Source/engine/Mixer.cpp:30-33 slotLatency (kMaxSlotDelay = 16383)",
  "CONFIRMED", "A plug-in reporting > 16383 samples (0.34 s at 48 kHz; e.g. linear-phase/lookahead at 192 kHz) is silently clamped: the track is then misaligned with no warning.",
  "Report the clamp in the UI/diagnostics (latency-exceeded flag per slot); test with a mock effect at, below and above the limit.", "G3")
I("PR-AUD-009", "External MIDI buffer growth", "M", "Source/PluginHost.cpp:88 PluginSynthImpl (midi.ensureSize(8192)); addEvent",
  "CONFIRMED", "juce::MidiBuffer::addEvent grows its storage when 8192 bytes are exceeded within one block (dense CC automation + chords) - an audio-thread allocation.",
  "Check remaining space before addEvent; past the bound keep note-offs/all-notes-off (priority) and count drops in diagnostics.", "G2")
I("PR-AUD-010", "Shared MIDI infrastructure", "H", "BuiltinSynths.cpp (Sub/Granular...), ReeseSynth.cpp, Tg101Synth.cpp, DrumSynth.cpp, RomSynth.cpp, PadSynth, RaveSynth, MorphSynth, CraftySynth.cpp:197-201, HelixSynth.cpp:222",
  "CONFIRMED", "MEASURED (lab rt/events): 1 heap allocation per block in steady state in 10 synths (RAVE 1.5/block); with 1500 note-ons/offs in a block 9 synths are still sounding 4 s later (64: none). Every built-in synth repeats `events.reserve(256)` + `if (events.size() < 1024) push_back` + std::stable_sort. Root cause of AUD-004/006 and the same pattern in ~10 synths. Overflow silently drops events, including note-offs (stuck notes).",
  "One header `EventQueue<T, Cap>`: fixed array, allocation-free stable insertion, release-priority overflow (a note-off/all-off replaces the newest note-on when full), drop counter. Migrate every synth; test each synth at capacity, equal offsets and block edges.", "G2")
I("PR-AUD-011", "Studio FIR shift-register cost", "M", "Source/engine/FxKit.h (Oversampler2x)",
  "CONFIRMED-MEASURE", "Convolution over a history buffer per sample; cost unmeasured.", "Profile in the lab's release benchmark before touching (PERF gate).", "G5")
I("PR-AUD-012", "PhatCrusher latency reporting", "H", "Source/engine/StudioFx2.cpp:~950-985 PhatCrusherFx",
  "CONFIRMED", "MEASURED (lab latency): dry-path impulse at +15 samples, latency() reports 0. Wet path goes through Oversampler2x (kLatency samples); the dry is delayed internally by kLatency to match, but the effect does not override latency(), so the mixer's delay compensation treats it as 0 and the whole track is kLatency samples late vs other tracks.",
  "Override latency() with the measured round trip; lab impulse test proves report == measurement. Same audit for every Oversampler2x user (TapeEcho handles it internally - DSP-047).", "G3")
I("PR-AUD-013", "Return-bus compensation", "H", "Source/engine/Mixer.cpp:213-221 (latency computed) and 319-333 (returns summed)",
  "CONFIRMED", "Return-insert latency is computed into uiTotalLat but the returns are added to the master without delaying the dry tracks (or each other). Built-in return FX with latency (PhatCrusher, plug-ins) arrive late vs the dry.",
  "Delay each return to the slowest return, and the dry sum to match (or delay sends pre-return by the difference). Distinguish musical delay (delay FX time) from processing latency. Lab: mock latent return, null test.", "G3")
I("PR-AUD-014", "Future-block MIDI events", "H", "Source/engine/RomSynth.cpp:302-303 (and ReeseSynth)",
  "NOT-REPRODUCED", "RomSynth handles leftover events after the block and clears them, so an event with offset >= n would fire early. Player only queues events with offset = chunkPos in [0, n) (Player.cpp:2163, synths rendered after the sample loop), so no current caller produces offset >= n. Helix explicitly supports future offsets; Rom/Reese do not - an inconsistent contract.",
  "Write the contract down (PluginSynth.h: offsets are in [0, n)); the shared EventQueue keeps future events for the next block anyway, so all synths behave the same. Test: offsets n-1, n, n+1.", "G3")
I("PR-AUD-015", "Final numerical containment", "H", "Source/PluginProcessor.cpp:570-660 (after preview, monitor, radio)",
  "CONFIRMED", "No finite check on the final output. The Player's output stage soft-clips, but monitor input, preview, radio and hosted plug-ins are summed afterwards; one NaN from a plug-in reaches the device (and poisons recursive filters downstream).",
  "Final containment: replace non-finite samples with 0, count them in diagnostics, reset the offending slot if it persists; also contain at the PluginEffect/PluginSynth boundary. CV buffers checked separately (voltages must stay in range). Test: injected NaN/Inf -> finite output, recovery.", "G2")
I("PR-AUD-016", "Serialization under lock", "H", "Source/PluginProcessor.cpp:663-668 getStateInformation",
  "CONFIRMED", "writeSong(song) - gzip of the whole song including samples - runs while holding the audio SpinLock: the audio thread spins for the whole compression.",
  "Copy the song under the lock (or rely on the message-thread-only-writer invariant, as Autosave does), serialize outside. Measure the hold time before/after on a large song.", "G2")
I("PR-AUD-017", "Recorder lifecycle allocation", "H", "Source/engine/Recorder.cpp / .h",
  "NEEDS-RUNTIME", "Recorder buffer arming/transfer under the shared lock - not yet traced line by line in this pass.", "Trace callers; allocation instrumentation in the lab while arming a long recording during playback.", "G2")
I("PR-AUD-018", "Project replacement lock", "H", "Source/PluginProcessor.cpp:245-275 replaceSong",
  "CONFIRMED", "Under the SpinLock: player.stop, jamAllOff, std::swap(song,...), history.clear() (frees the undo stack - deallocation while the audio thread waits), mixer reset/automation clear, apply(). Old effects/synths are moved out and freed after the lock (good), but history.clear frees inside it.",
  "Move history.clear() and any freeing out of the critical section (swap into a local, destroy after). Measure hold time loading a large project during playback.", "G2")
I("PR-AUD-019", "PPQ tempo error", "H", "Source/PluginHost.h:24 HostPlayHead::getPosition",
  "CONFIRMED", "ppq = samples / rate * current bpm / 60: after a tempo change the whole history is rescaled, so hosted plug-ins see the beat position jump (synced LFOs/delays glitch).",
  "Integrate PPQ: accumulate ppq += n/rate*bpm/60 per block on the audio thread (as Helix already does), reset on seek/start from the tracker's song position. Test: 120->180 BPM, the reported PPQ is continuous.", "G3")
I("PR-AUD-020", "Plugin bus negotiation", "H", "Source/PluginHost.cpp:13-19 PluginEffect ctor, 70-74 PluginSynthImpl",
  "CONFIRMED", "enableAllBuses() turns on sidechain/aux buses, then only channels 0-1 are fed/read; the sidechain input gets silence. A compressor that switches to its external key when that bus is enabled then never compresses; multi-output synths spend CPU on discarded outputs.",
  "Enable only the main buses (stereo, mono fallback), leave aux/sidechain disabled unless routed; test mono/stereo/sidechain layouts with mock processors.", "G3")
I("PR-AUD-021", "Oversized plugin instrument block", "H", "Source/PluginHost.cpp:110-119 PluginSynthImpl::render",
  "NOT-REPRODUCED", "render truncates n to the buffer (maxBlock) leaving the rest of the output untouched. Player::render always splits into kMaxBlock (512) chunks and plug-ins are prepared with that size, so n <= capacity for every current caller.",
  "Harden: loop in sub-blocks (MIDI split by offset) instead of truncating; test an oversized call equals the split render.", "G3")
I("PR-AUD-022", "Hosted transport block offset", "H", "Source/PluginProcessor.cpp:485-491",
  "CONFIRMED", "samples is incremented by n BEFORE rendering, so plug-ins see the END of the block as its start (one block ahead), and it resets to 0 on every start rather than following the song position (pattern jumps, loops, starting mid-song).",
  "Set the playhead at the block start from the tracker's own position (song time), advance after the block; covered together with AUD-019.", "G3")
I("PR-AUD-023", "Async plugin load lifetime", "H", "Source/PluginHost.cpp:460-467",
  "CONFIRMED", "createPluginInstanceAsync completion captures raw `this`; if the PluginHost is destroyed (app quit, editor rebuilt) before an AUv3 finishes loading, the callback writes into freed memory. A stale completion for a superseded request is only filtered at consumption.",
  "Shared alive-token (weak_ptr / shared_ptr<atomic<bool>>) + generation id per slot; drop completions that are stale or after destruction.", "G2")
I("PR-AUD-024", "Bounce tail truncation", "M", "Source/engine/Bounce.cpp:166-174",
  "CONFIRMED", "5-minute cap, 10 s tail cap, and the tail stops after 250 ms below -80 dBFS - a dotted-quarter echo at slow tempos has >250 ms gaps and gets cut. The cap is hit silently.",
  "Tail ends after max(250 ms, longest delay time in use + 100 ms) of silence; report when the 5-minute/10 s caps cut the render. Test: sparse echo with 600 ms gaps survives.", "G3")
I("PR-AUD-025", "Offline latency alignment", "H", "Source/engine/Bounce.cpp:183-188",
  "PARTIAL", "The lead trim uses track latency only (returns/master inserts not included - follows from AUD-013); hosted plug-ins are not told they are rendering offline (setNonRealtime).",
  "After AUD-013, trim by the full graph latency; call setNonRealtime(true) on hosted plug-ins during bounces. Test: live vs offline null.", "G3")
I("PR-AUD-026", "Crafty buffered event latency", "H", "Source/engine/CraftySynth.cpp:164-173 pull, 225-246 render",
  "CONFIRMED", "The core renders 128-frame chunks ahead (CR_INST_FRAMES); an event handled at output sample i only affects the next chunk pulled, so notes land up to 128 frames (2.9 ms) late with jitter, plus the 4-point interpolator's delay.",
  "Render the core in sub-chunks split at event positions (map output offset -> 44.1 kHz frame), or report a fixed latency and delay consistently. Test: note offsets swept across a chunk; onset error <= 1 sample.", "G3")
I("PR-AUD-027", "Helix wavetable lifecycle", "H", "Source/engine/HelixSynth.cpp:263-275 apply()",
  "CONFIRMED", "apply() is reached from setParameter (automation, Player.cpp:282 on the audio thread) and update() (Player::updateSynths, audio thread): it calls engine.collectGarbage() (frees retired tables) and library->requestLoad (mutex + vector + std::string) on the audio thread.",
  "Audio thread only marks the wanted table; a message-thread timer issues requestLoad and collectGarbage. Test: automate the table index during playback with allocation/lock instrumentation.", "G2")
I("PR-AUD-028", "Helix playing flag", "M", "Source/engine/HelixSynth.cpp:222",
  "CONFIRMED", "transport.playing = true forever; stop/start are never passed, so synced modulation free-runs.", "Pass the tracker's transport (with AUD-019/DSP-027).", "G3")
I("PR-AUD-029", "Granular static scale vectors", "M", "Source/engine/BuiltinSynths.cpp:1069",
  "CONFIRMED", "`static const std::vector<int> scales[6]` is built (heap) the first time a grain spawns with a scale - on the audio thread.", "constexpr arrays. Test: output unchanged.", "G2")
I("PR-AUD-030", "Drum event ordering", "H", "Source/engine/DrumSynth.cpp:120-126",
  "NOT-REPRODUCED", "The queue assumes ascending offsets. Player queues in ascending chunkPos order, so current callers never produce out-of-order events.",
  "Shared EventQueue (stable ordered insert) makes it hold by construction.", "G2")
I("PR-AUD-031", "Drum panic timing", "H", "Source/engine/DrumSynth.cpp:93-96 allNotesOff",
  "CONFIRMED", "allNotesOff ignores its offset (fades every voice from the block start) and leaves already-queued triggers, which then fire after the panic.",
  "Queue the panic as an event at its offset; triggers queued before it are dropped, after it kept. Test mid-block panic.", "G3")
I("PR-AUD-032", "Drum decimator latency", "H", "Source/engine/DrumSynth (and Acid, Tg101, Reese, Rave, Morph oversampled paths)",
  "CONFIRMED", "No built-in synth or effect overrides latency() (only plug-ins do). The 4x decimator delays these synths by ~11.9 output samples (47.5 high-rate samples of a 96-tap FIR) and Oversampler stages by ~24 - drums vs samples on another track are offset by ~0.25-0.5 ms.",
  "Lab measures each synth's onset delay; report it through latency() so the existing instrument alignment (alignInstruments) lines them up. Compatibility: shifts timing by < 0.5 ms; documented.", "G3")
I("PR-AUD-033", "Choppage MIDI overflow", "H", "third_party/choppage/desktop/ChoppageProcessor.cpp:124-133",
  "CONFIRMED", "When midiScratch is full, the loop breaks: every later message in the block is lost, note-offs and pad releases included (stuck pads).",
  "Upstream (Choppage repo): release-priority overflow, then sync.", "G2")
I("PR-AUD-034", "Choppage concurrent session access", "H", "third_party/choppage/desktop/ChoppageProcessor.cpp:119 and src/Session.cpp",
  "NEEDS-RUNTIME", "processBlock reads sess.slot(selected).content while the editor/worker can replace a slot's content; whether the ownership is safe needs TSan.", "Upstream: TSan run of load/edit/play; immutable snapshot publication if a race is shown.", "G2")

# ------------------------------------------------------------------ DSP QUALITY
dsp = [
 ("PR-DSP-001","Oversampling filter quality","H","Source/engine/Oversample.h","CONFIRMED-MEASURE","4x, 96-tap Kaiser (beta 8), cutoff exactly at output Nyquist: the transition band straddles Nyquist, so 20-24 kHz content folds partially.","Lab: measure passband ripple, stopband, alias energy; compare a guard-band design (cutoff ~0.45 fs_out). Changing it changes every oversampled synth slightly: only if the lab shows audible folding.","G4"),
 ("PR-DSP-002","Helix oscillator quality","H","third_party/helix-core/src/Wavetable.cpp, Oscillator.cpp","CONFIRMED-MEASURE","Mipmapped tables with warp-aware selection; interpolation error unmeasured.","Lab spectra over pitch sweeps, FM/PM, warp, unison.","G4"),
 ("PR-DSP-003","Reese pre-oversampling drive","H","Source/engine/ReeseSynth.cpp:367","CONFIRMED-MEASURE","Per-voice tanh at the base rate before the oversampled stage.","Lab: driven Reese spectra; ADAA (first-order tanh) is cheap if needed.","G4"),
 ("PR-DSP-004","Reese fixed DC blocker","M","Source/engine/ReeseSynth.cpp:479","CONFIRMED","0.9995 per sample: corner 3.8 Hz at 48 kHz, 1.8 Hz at 22.05 kHz... 15.3 Hz at 192 kHz (rate-dependent).","Derive from 3.82 Hz physical corner (exact at 48 kHz: bit-identical there). Test response at all rates.","G4"),
 ("PR-DSP-005","Fixed smoothing coefficients","M","Source/engine/ReeseSynth.cpp","CONFIRMED-MEASURE","Wobble/squash smoothing per-sample constants (rate dependent).","Convert to time constants anchored at 48 kHz (identical at 48 kHz).","G4"),
 ("PR-DSP-006","Internal overload protection","M","Source/engine/ReeseSynth.cpp:563 (same lim in Rave 546, Morph 390, Acid, Tg101, MorphFilter 104)","BY-DESIGN","A soft knee from 1.5 to 2.0 - internal headroom protection, not a unity limiter; the master limiter follows.","Document; measured with AUD-003.","G4"),
 ("PR-DSP-007","ROM sample interpolation","H","Source/engine/RomSynth.cpp:180-188","CONFIRMED-MEASURE","Linear interpolation, no pitch-dependent band-limiting.","Lab alias energy vs pitch ratio; optional HQ mode, legacy default.","G4"),
 ("PR-DSP-008","Shared oversampling","M","Oversample.h (4x) / FxKit.h (2x)","CONFIRMED-MEASURE","Two separate FIR implementations.","Consolidate only if equal or better in the lab.","G5"),
 ("PR-DSP-009","DriveFx aliasing","H","Source/engine/Effects.cpp:74-82","CONFIRMED-MEASURE","Base-rate tanh next to intentional bit/rate reduction.","Lab; an optional clean mode only; vintage default kept.","G4"),
 ("PR-DSP-010","EQ coefficient transitions","H","Source/engine/Effects.cpp:381-388 ChannelEqProcessor::process","CONFIRMED","Coefficients are replaced at the block boundary while state is kept (TDF-II): automated gain/freq/Q steps can click; state reset when a band turns on.","Per-sample coefficient interpolation over a block, or SVF topology. Lab: automated sweep transient test.","G4"),
 ("PR-DSP-011","Compressor automation","M","Source/engine/Effects.cpp:107-125 CompressorFx","CONFIRMED","Parameters read per block, hard knee, peak detector; also pow()/log10() per sample (cost).","Smooth threshold/makeup; soft knee option; dB-domain detector to drop per-sample pow.","G4"),
 ("PR-DSP-012","MegaFilter nonlinear feedback","H","Source/engine/mega/Filter.cpp:257-280","CONFIRMED-MEASURE","Feedback estimated linearly before shaping (one-sample-delay style).","Lab vs a bounded Newton solve; keep baseline model.","G4"),
 ("PR-DSP-013","MegaFilter nonlinear aliasing","H","Source/engine/MegaFilter.cpp, mega/Filter.cpp","CONFIRMED-MEASURE","Several base-rate waveshapers.","Lab.","G4"),
 ("PR-DSP-014","MorphFilter state transitions","M","Source/engine/MorphFilter.cpp:56-104","CONFIRMED-MEASURE","Section states carried over model changes.","Lab: rapid model change transient; crossfade if measurable.","G4"),
 ("PR-DSP-015","MorphFilter output protection","M","Source/engine/MorphFilter.cpp:104","CONFIRMED-MEASURE","Same 1.5->2 knee as DSP-006.","With AUD-003.","G4"),
 ("PR-DSP-016","Vast feedback stability","H","Source/engine/StudioFx.cpp:48-113, 174-182","CONFIRMED-MEASURE","Freeze sets damping 0 and feedback 1 on a modulated interpolated network.","Lab: 10-minute freeze soak, bounded energy.","G4"),
 ("PR-DSP-017","Rooms damping","M","Source/engine/StudioFx2.cpp:112","CONFIRMED","One-pole damping coefficient per sample: the physical cutoff moves with the sample rate.","Rate-aware coefficient anchored at 48 kHz; bandwise RT60 at 44.1-192 kHz.","G4"),
 ("PR-DSP-018","Dub feedback above unity","H","Source/engine/StudioFx2.cpp:253","BY-DESIGN","1.1 x feedback by design (self-oscillation); bounded by the soft limiter in the loop.","Lab: prove bounded output and recovery after input stops.","G4"),
 ("PR-DSP-019","Hilbert coefficients and reset","M","Source/engine/FxKit.h:127-155","PARTIAL","reset() clears all section state (`for (auto& c : st) c = {}`) - the 'not reset' part does not hold; fixed coefficients' quadrature error unmeasured.","Lab: quadrature error and sideband rejection vs frequency.","G4"),
 ("PR-DSP-020","Frequency shifter foldback","H","Source/engine/StudioFx2.cpp:728-770","CONFIRMED-MEASURE","An upward shift can pass Nyquist and fold.","Lab sweep; band-limit before shifting if confirmed.","G4"),
 ("PR-DSP-021","Block-dependent meter decay","M","Source/engine/LowEnd.cpp:74","CONFIRMED","peak *= 0.9 per block after 3 s: decay speed depends on block size and rate.","Time-based decay (dB/s). Display-only: no audio change.","G4"),
 ("PR-DSP-022","True-peak and loudness metering","L","Source/engine/LowEnd.cpp","CONFIRMED","Sample peak only.","Optional BS.1770 meter (enhancement).","G6"),
 ("PR-DSP-023","Master limiter transparency","H","Source/engine/Player.cpp:2019-2025 outputStage","CONFIRMED-MEASURE","Instant gain to 0.9/peak with hold + release, then softClip; no lookahead, so transients are clipped by the gain step.","Lab: THD on transients/low frequencies; an optional modern lookahead mode, vintage default.","G4"),
 ("PR-DSP-024","Rave base-rate saturation","H","Source/engine/RaveSynth.cpp:389, 510","CONFIRMED-MEASURE","tanh stages after BLEP oscillators at the base rate.","Lab.","G4"),
 ("PR-DSP-025","MorphSynth drive","H","Source/engine/MorphSynth.cpp:290","CONFIRMED-MEASURE","tanh before the formant filter at the base rate.","Lab; formant accuracy test.","G4"),
 ("PR-DSP-026","Crafty fixed-rate SRC","H","Source/engine/CraftySynth.cpp:229-243","CONFIRMED-MEASURE","44.1 kHz core, 4-point Hermite to the host rate (no band-limiting): images between 22.05 kHz and the output Nyquist.","Lab imaging measurement; polyphase SRC if significant.","G4"),
 ("PR-DSP-027","Helix transport PPQ","M","Source/engine/HelixSynth.cpp:341","CONFIRMED","Own accumulated PPQ, never reset by tracker seeks.","With AUD-019/022/028.","G3"),
 ("PR-DSP-028","Sub waveform morph","H","Source/engine/BuiltinSynths.cpp:401-411","CONFIRMED-MEASURE","asin(sin) triangle and tanh(4 sin) square: not band-limited (harmonics fall fast; at sub frequencies probably far below audibility).","Lab 20-100 Hz purity + full range.","G4"),
 ("PR-DSP-029","Granular linear interpolation","H","Source/engine/BuiltinSynths.cpp:1207-1208","CONFIRMED-MEASURE","Linear grain reads.","Lab.","G4"),
 ("PR-DSP-030","TG101 post-decimation protection","H","Source/engine/Tg101Synth.cpp:244","CONFIRMED-MEASURE","Same as AUD-003.","With AUD-003.","G4"),
 ("PR-DSP-031","Drum post-decimation clipping","M","Source/engine/DrumSynth.cpp:154","CONFIRMED-MEASURE","Hard clamp at +/-2 after decimation.","Lab activation count on factory kits.","G4"),
 ("PR-DSP-032","Choppage slice interpolation","H","third_party/choppage/src/SliceVoice.cpp:44-58","CONFIRMED-MEASURE","Linear read.","Upstream; lab.","G4"),
 ("PR-DSP-033","Choppage distortion","H","third_party/choppage/src/SoundChain.cpp:92-105","CONFIRMED-MEASURE","Base-rate tanh up to +30 dB.","Upstream; lab.","G4"),
 ("PR-DSP-034","Choppage echo transitions","M","third_party/choppage/src/SoundChain.cpp:127-128","CONFIRMED","Integer delay read; a tempo change jumps the read point (click).","Upstream: smoothed fractional read.","G4"),
 ("PR-DSP-035","Crafty approximate math","M","third_party/crafty/dsp/cr_math.h","CONFIRMED-MEASURE","Embedded approximations (exp2/sin/tan/tanh).","Lab error tables; FM-1 keeps them (embedded identity).","G4"),
 ("PR-DSP-036","Crafty wavetable resolution","H","third_party/crafty/dsp/cr_synth.c:464","BY-DESIGN","256-point int16 frames, linear - the FM-1 firmware's format (flash budget).","Lab; a desktop-only HQ option at most, upstream first.","G4"),
 ("PR-DSP-037","Crafty mip transitions","H","third_party/crafty/dsp/cr_synth.c:302-311","CONFIRMED-MEASURE","Discrete mip choice.","Lab glide through boundaries.","G4"),
 ("PR-DSP-038","Crafty modulation aliasing","H","third_party/crafty/dsp/cr_synth.c:536-585","CONFIRMED-MEASURE","Mip chosen from the nominal increment despite FM/PM/sync.","Lab.","G4"),
 ("PR-DSP-039","Crafty reconstruction clipping","H","third_party/crafty/dsp/cr_wt.c:55-56","CONFIRMED","Band-limited rebuild clamps to +/-32767 (Gibbs overshoot of a square/saw clips).","Upstream: per-bank normalisation measured on imports.","G4"),
 ("PR-DSP-040","Crafty ladder feedback","M","third_party/crafty/dsp/cr_filter.c:147-175","BY-DESIGN","Previous-sample feedback with a compensation table (embedded model).","Lab vs implicit reference; keep embedded mode.","G4"),
 ("PR-DSP-041","Crafty quantized FX memory","M","third_party/crafty/dsp/cr_fx.c:199","BY-DESIGN","int16 delay/chorus/reverb memory (FM-1 RAM).","Optional float desktop mode upstream.","G6"),
 ("PR-DSP-042","Choppage slice isolation","H","third_party/choppage/src/SliceVoice.cpp:52-57","PARTIAL","Reads are bounded by the whole buffer; the end fade limits leakage to the interpolation's one-sample read past region end (and any stretch overshoot).","Upstream: clamp reads to the region.","G4"),
 ("PR-DSP-043","Choppage stutter timing","M","third_party/choppage/src/SliceVoice.cpp:70-74","CONFIRMED","head = 0.0 discards the fractional overshoot: repeats drift short by up to one source sample each.","Upstream: head -= windowLen.","G4"),
 ("PR-DSP-044","Akaizer integer processing","L","third_party/choppage/src/Akaizer.cpp","BY-DESIGN","16-bit cyclic stretch is the Akaizer's sound.","Keep.","G6"),
 ("PR-DSP-045","Ensemble saturation","M","Source/engine/StudioFx.cpp:423-424","CONFIRMED-MEASURE","tanh(1.1x) base rate + intentional hiss.","Lab.","G4"),
 ("PR-DSP-046","Space shimmer","M","Source/engine/StudioFx.cpp:200-242","CONFIRMED-MEASURE","Delay-modulation pitch shift.","Lab.","G4"),
 ("PR-DSP-047","Tape Echo latency correction","M","Source/engine/StudioFx.cpp:324","CONFIRMED-MEASURE","Subtracts Oversampler2x::kLatency from the head time.","Lab: impulse proves head time == set time.","G3"),
 ("PR-DSP-048","BBD model accuracy","L","Source/engine/StudioFx2.cpp:303-365","BY-DESIGN","Approximation; no defect claimed.","Research only.","G6"),
 ("PR-DSP-049","GrainFx pitch-shift artifacts","M","Source/engine/StudioFx2.cpp:367-451","CONFIRMED-MEASURE","Windowed delay reads.","Lab.","G4"),
 ("PR-DSP-050","MultiTap mono input","L","Source/engine/StudioFx2.cpp:508","BY-DESIGN","Mono sum feeds the line (anti-phase input cancels).","Document.","G6"),
 ("PR-DSP-051","Through-zero Flanger","M","Source/engine/StudioFx2.cpp:524-573","CONFIRMED-MEASURE","Delayed dry reference; not reported as latency.","Lab impulse; report latency if the dry is delayed.","G3"),
 ("PR-DSP-052","Phaser nonlinear feedback","M","Source/engine/StudioFx2.cpp:576-614","CONFIRMED-MEASURE","Soft-limited feedback.","Lab stability.","G4"),
 ("PR-DSP-053","Rotary model validation","L","Source/engine/StudioFx2.cpp:617-676","CONFIRMED-MEASURE","No defect claimed.","Lab response.","G6"),
 ("PR-DSP-054","AutoFilter modulation","M","Source/engine/StudioFx2.cpp:773-809","CONFIRMED-MEASURE","Cutoff modulation smoothing unmeasured.","Lab.","G4"),
 ("PR-DSP-055","Dimension mono compatibility","M","Source/engine/StudioFx2.cpp:812-850","CONFIRMED-MEASURE","Opposite modulated delays.","Lab mono sum < 100 Hz.","G4"),
]
for d in dsp: I(*d)

# ------------------------------------------------------------------ SOFTWARE RELIABILITY
I("PR-SW-001","Unbounded project decompression","H","Source/SongFile.cpp:703-707 readSong","CONFIRMED","GZIPDecompressorInputStream::readIntoMemoryBlock with no limit: a small crafted file inflates to any size (memory exhaustion) before the header is checked.","Read the decompressed stream in pieces up to a cap (e.g. 2 GiB, far above any real song) and check the magic in the first bytes before reading the rest. Fuzz test.","G2")
I("PR-SW-002","Sample payload validation","H","Source/SongFile.cpp:748-754 (instrument data), 1230-1234 (ROM zones)","CONFIRMED","resize(len) (up to 16 M / 64 M samples) happens before checking enough bytes remain; a truncated file allocates up to 128 MB per zone x up to 100000 zones and then reads zeros.","Check len*2 <= remaining bytes before resize; error on truncation. Test truncated/huge-length files.","G2")
I("PR-SW-003","Floating-point deserialization","H","Source/SongFile.cpp:983-995 (CV sources, CV maps) and other readFloat sites","CONFIRMED","CV source volts/low/beats/ADSR and CV map points are read with no finite/range check (most other floats use readFloat(in, lo, hi, def)).","Use the bounded readers; finite + calibrated CV range. Test NaN/Inf/huge values.","G2")
I("PR-SW-004","Autosave success reporting","H","Source/Autosave.h:202-207","CONFIRMED","copyFileTo and moveFileTo results unchecked; ++saves counts a failed move as a success, and a failed move after copying leaves 'previous' == current while the new data sits in .tmp.","Check every step; keep the last good autosave; report failure. Test with a read-only folder.","G2")
I("PR-SW-005","Unlocked project snapshot","H","Source/Autosave.h:192-194","NEEDS-RUNTIME","The copy relies on 'only the message thread writes the song'. No audio-thread writes to *song found in Player.cpp; background workers (stretch, stems, plug-in async) need checking under TSan.","TSan build of the lab stress mode; document the invariant in PluginProcessor.h.","G2")
I("PR-SW-006","Radio worker lifetime","H","Source/RadioHost.cpp:171-175 ~RadioDirectory, 236-243 run","CONFIRMED","Workers capture `this`; the destructor waits at most 2 s, then frees the object while a stalled HTTP fetch still runs and later touches `cs`, `servers`, `lastGood`.","Workers hold a shared_ptr to the state they use (not `this`); destructor cancels; nothing touches freed memory. ASan test with a stalled fetch.","G2")
I("PR-SW-007","Crafty shared scratch","H","third_party/crafty/dsp/cr_wt.c:13","CONFIRMED","`static float re[129], im[129], acc[...]` inside cr_wt_build: two instances building banks on different threads race.","Upstream (FM-1 first): caller-owned scratch; on the FM-1 it stays static (single thread).","G2")

# ------------------------------------------------------------------ QA
I("PR-QA-001","Aliasing reference convergence","H","Tests/EngineTest.cpp:7996-8046 (PRV_ONLY=alias)","CONFIRMED","Renders at 48 and 192 kHz and treats 192 kHz as the alias-free reference without showing convergence.","Lab: 48/96/192/384 kHz progression, independent filtering, convergence reported.","G1")
I("PR-QA-002","Performance diagnostics","H","Source/Diagnostics.cpp","CONFIRMED","Block time and lock wait are recorded, but no percentiles; lock waits below the report threshold disappear; no allocation counts.","Lab benchmark mode: per-block times, p50/p95/p99/p99.9, deadline misses, allocations (operator new hook in the test binary).","G1")
I("PR-QA-003","Aliasing coverage","H","Tests/EngineTest.cpp:7996-8046","CONFIRMED","Three synths, few notes, left channel, one big block.","Lab matrix: all synths, rates, pitches, both channels, realistic blocks.","G4")
I("PR-QA-004","Always-passing assertion","H","Tests/EngineTest.cpp:4320 and 7559","CONFIRMED","`CHECK (... || true)` at 4320 (and a second one at 7559 the audit didn't list) can never fail.","Remove the tautologies after checking the real values; scan for others.","G1")
I("PR-QA-005","Measurement export errors","H","Tests/EngineTest.cpp:7954, 7977, 7991, 8013","CONFIRMED","PRV_DIR used unchecked (null -> crash in string concat? / wrong path), fopen/fwrite failures ignored, exit status 0.","Shared writeRaw() that checks the directory, the write length, and fails the run.","G1")
I("PR-QA-006","CTest integration","M","CMakeLists.txt:395-406","PARTIAL","No enable_testing()/add_test. CI does run the binary directly and a failing exit code does fail the job (bash steps), so failures propagate - but there's no test discovery or per-group results.","enable_testing + add_test per group (PRV_ONLY modes); CI calls ctest --output-on-failure with JUnit output.","G1")
I("PR-QA-007","Transient detection benchmark","M","third_party/choppage/src/TransientDetector.cpp","CONFIRMED","No precision/recall measurement.","Lab: annotated synthetic breaks (licence-free), precision/recall/timing error.","G4")

# ------------------------------------------------------------------ PERFORMANCE
perf = [
 ("PR-PERF-001","Reese envelope caching","M","Source/engine/ReeseSynth.cpp:250-344","CONFIRMED-MEASURE","exp() for invariant coefficients per call.","Profile first (G5).","G5"),
 ("PR-PERF-002","Reese pitch calculations","M","Source/engine/ReeseSynth.cpp:319","CONFIRMED-MEASURE","std::pow per voice per sample for the sub pitch.","Profile first.","G5"),
 ("PR-PERF-003","Inaudible sub oscillator","M","Source/engine/ReeseSynth.cpp:317-330","CONFIRMED","The sub is computed then multiplied by SubLevel even at 0.","Phase-only path at 0 (phase keeps running).","G5"),
 ("PR-PERF-004","Inactive oversampling","M","Source/engine/ReeseSynth.cpp","CONFIRMED-MEASURE","4x path runs with drive 0 (keeps latency constant).","Profile; keep constant latency.","G5"),
 ("PR-PERF-005","ROM invariant calculations","M","Source/engine/RomSynth.cpp:165-275","CONFIRMED-MEASURE","e.g. chordOf(...).size() and sqrt per voice per sample (line 258).","Profile first.","G5"),
 ("PR-PERF-006","Pad glide coefficient","M","Source/engine/PadSynth.cpp:395-590","CONFIRMED-MEASURE","exp per sample.","Profile first.","G5"),
 ("PR-PERF-007","Delay buffer memory","M","Source/engine/Mixer.cpp:22-26, Player.cpp:73-74","CONFIRMED-MEASURE","Preallocated delay lines per slot/track/instrument (kMaxSlotDelay 16383, kMaxTrackDelay 65535, stereo float).","Measure RSS per engine (bounces create extra engines).","G5"),
 ("PR-PERF-008","Zero-delay fast path","M","Source/engine/Player.cpp:2367-2370","CONFIRMED","`sampleDelay[t] > 0 || maxDelay() > 0`: maxDelay is always > 0 (preallocated), so the delay line runs even at delay 0.","Skip when delay is 0 and the line holds no pending history (track the last non-zero delay).","G5"),
 ("PR-PERF-009","Full instrument scans","M","Source/engine/Player.cpp:2087-2150","CONFIRMED-MEASURE","Per-chunk scans of all instrument slots.","Profile first.","G5"),
 ("PR-PERF-010","Muted instrument rendering","M","Source/engine/Player.cpp:2360-2448","BY-DESIGN","Muted instruments keep running so tails/clocks stay right.","Keep; dormant detection only if profiled.","G5"),
 ("PR-PERF-011","Spring invariant feedback","M","Source/engine/StudioFx2.cpp:197","CONFIRMED","std::pow inside the per-sample loop with block-invariant inputs.","Hoist; bit-identical test.","G5"),
 ("PR-PERF-012","Dry/wet trigonometry","L","StudioFx.cpp, StudioFx2.cpp","CONFIRMED-MEASURE","sin/cos equal-power gains per call.","Profile first.","G5"),
 ("PR-PERF-013","PhatCrusher workload","M","Source/engine/StudioFx2.cpp:896-990","CONFIRMED-MEASURE","FIR + nonlinear per sample.","Profile first.","G5"),
 ("PR-PERF-014","Modulation table clearing","L","Source/engine/Modulation.cpp:327","CONFIRMED-MEASURE","memset of full slot tables per chunk.","Profile first.","G5"),
 ("PR-PERF-015","Shared SIMD","M","third_party/helix-core/src/Engine.cpp, Oscillator.cpp:203","CONFIRMED-MEASURE","Helix has a SIMD path only for warp-off/os 1.","Research.","G5"),
 ("PR-PERF-016","Multicore feasibility","L","Player.cpp, Mixer.cpp","CONFIRMED-MEASURE","Single-threaded graph.","After AUD-001; research.","G5"),
 ("PR-PERF-017","Helix/Crafty parameter scans","M","HelixSynth.cpp:251-268, CraftySynth.cpp:145-150","CONFIRMED","setParameter(i) calls apply(), which scans every parameter (skipping unchanged).","Apply only index i on setParameter.","G5"),
 ("PR-PERF-018","Tremolo invariant denominator","L","Source/engine/StudioFx2.cpp:693","CONFIRMED","tanh(sk) recomputed per sample.","Hoist.","G5"),
]
for p in perf: I(*p)

# ------------------------------------------------------------------ NEW (found while validating; not in the audit)
I("NEW-001","Synth update() allocates on the audio thread","H","Source/engine/Player.cpp:2066 updateSynths -> s->update(in) (every built-in synth)",
  "CONFIRMED","MEASURED (lab rt): 6-9 heap allocations each time a setting changes, every synth. Player::updateSynths runs per chunk on the audio thread and calls update(in): `in.pluginState == lastState` compares a vector every chunk, and on a change `lastState = in.pluginState` (vector copy: allocation) and readBuiltinState(in) (returns a new std::vector). Every GUI knob move on a built-in synth allocates on the audio thread.",
  "Publish parameter changes through the existing setParameter path or a preallocated per-synth value array with a change serial; no vector copies on the audio thread. Test: GUI knob change during playback -> zero audio-thread allocations.","G2")
I("NEW-002","Second always-true assertion","H","Tests/EngineTest.cpp:7559","CONFIRMED","`CHECK (m.isFlat() == false || true)` - same defect class as QA-004, not listed in the audit.","Fixed with QA-004.","G1")

I("NEW-003","One NaN/Inf sample permanently poisons most effects","H","Source/engine/StudioFx.cpp, StudioFx2.cpp, Effects.cpp (recursive state: filters, delay lines, reverbs)",
  "CONFIRMED","Measured (DSP lab `numeric`): after one NaN input sample, 19 of 25 built-in effects output NaN for the rest of the run (never recover); 14 of 25 after one +Inf. Sources of such a sample: a hosted plug-in, an unstable modulation, a bad file. Combined with PR-AUD-015 (no containment), one bad sample can silence a track or the master until the song is reloaded.",
  "Contain at the insert boundary: the mixer checks each slot's output block, replaces non-finite samples with 0 and resets that effect (its state is gone anyway); the same at plug-in boundaries and the final output. Test: lab `numeric` -> every effect recovers within one block.","G2")

I("NEW-004","Helix's retired-table queue had two consumers","H","Source/engine/HelixSynth.cpp apply() and third_party/helix-core/src/Engine.cpp setTable()",
  "CONFIRMED","Engine::retired_ is a single-consumer queue, but collectGarbage() (its consumer) was called both by HelixSynth::apply() on the audio thread and by Engine::setTable() on the table library's worker thread - two threads popping it concurrently.",
  "Only the library worker collects (via setTable); HelixSynth no longer calls collectGarbage.","G2")

I("NEW-005","CRAFTY builds wavetable banks on the audio thread","L","Source/engine/CraftySynth.cpp (cr_inst without defer_tables)",
  "BY-DESIGN","A bank change (knob, automation, matrix) rebuilds the bank inside render (a DFT; 'a few milliseconds' on the FM-1). Measured on the desktop (lab rt, every parameter automated): the slowest automated CRAFTY block is 66-133 us against a 2667 us deadline - far inside the budget, so not a real-time problem at desktop speeds. Crafty's own deferral (defer_tables) is single-threaded by design (it rebuilds in place), so moving it to another thread would need double-buffered banks upstream.",
  "None now; revisit only if field data shows CRAFTY blocks near the deadline.","G5")

# ------------------------------------------------------------------ FIXES (status + evidence; commit hashes in WORKLOG.md)
FIXES = {
 "PR-QA-004": "Tautology removed: CHECK (fxParamText (Vast, 10, p) == \"NEBULA\"). Real value probed first (NEBULA). Mutation proof: expecting ABYSS makes the check FAIL (evidence/qa004_mutation.txt). Full scan of EngineTest.cpp for `|| true`, CHECK(true), self-comparisons: none left.",
 "NEW-002": "CHECK (m.isFlat() == false) (probed value: false); mutation to `== true` fails (evidence/qa004_mutation.txt).",
 "PR-QA-005": "exportDir() checks PRV_DIR is a folder; writeF32() checks fopen, the fwrite count and fclose; any failure prints FAIL and the analysis mode exits 1. Evidence: unset -> 1, missing folder -> 1, unwritable (/proc) -> 1, good folder -> 0 with 12 files (evidence/qa005_qa006.txt).",
 "PR-QA-006": "enable_testing(); ctest tests engine.all (label engine) and engine.helix/tg101/ring/studio (label quick). CI runs `ctest -L engine --output-on-failure --output-junit` and uploads the XML. Build steps already use pipefail. Evidence: a mutated check makes `ctest -R engine.studio` report Failed; restored -> Passed.",
 # ---- batch 3 (G2 part 1): event queues, containment, update() allocations, file parsing, autosave
 "PR-AUD-010": "Source/engine/EventQueue.h: EventQueue<T, 1024> (fixed array, stable insertion sort, release-priority overflow, drop counter) replaces std::vector + reserve + std::stable_sort in all 12 built-in synths (Sub, Grain, Acid, Reese, Rave, Tg101, Pad, Morph, Rom, Crafty, Helix, Drum). Lab before/after: steady-state allocations 1500 -> 0 per 1500 blocks in every synth (RAVE 2248 -> 0); 1500 note-ons/offs in a block: 9 synths stuck -> 0, allocations -> 0. Output bit-identical: all 150 spectra renders (10 synths x 3 notes x 5 rates) and all block-size comparisons match the baseline byte for byte. Tests: engine `audit` group (queue unit checks, 11 synths x 1500 events, no stuck notes) + ctest lab.gate.",
 "PR-AUD-004": "Fixed with PR-AUD-010 (fixed capacity: no reserve/cap mismatch).",
 "PR-AUD-006": "Fixed with PR-AUD-010 (allocation-free stable insertion sort; lab: 0 allocations).",
 "PR-AUD-005": "NoteStack (EventQueue.h): fixed 128-entry key stack replaces the std::vector held lists in Acid, Sub, Reese, Tg101 (and Tg101's latched chord). Unit checks in the engine `audit` group; output bit-identical (spectra).",
 "PR-AUD-030": "Hardened by construction: DrumSynth::render now sorts its queue (stable). Test: hits queued backwards render identically to hits queued in order.",
 "PR-AUD-031": "allNotesOff(offset) is queued at its offset (Event.panic) and handled in order with the hits around it. Test: hit at 0, panic at 2400, hit at 3600 -> sound before, silence between, sound after.",
 "PR-AUD-007": "OsFilter taps are a namespace-scope constant computed when the program loads (kOsFilterTaps), not on first use on the audio thread. Lab: taps and every oversample measurement unchanged; spectra bit-identical.",
 "PR-AUD-029": "Grain scales are a static constexpr table. Also the CHORD tables of ROM, RAVE, MORPH (function-local static std::vector arrays, built on first use) -> ChordTable.h constexpr, and RAVE's per-note std::vector copy -> std::array (RAVE allocated ~1.5 times per block). Lab first-block allocations: MORPH/ROM 62 -> 0, RAVE 90 -> 0.",
 "NEW-001": "BuiltinStateCache (BuiltinSynths.h): the settings copy and values are kept in storage made up front (8 KB / 256 values); update() no longer allocates. All 12 synths. Lab: allocations on a settings change 6-9 -> 0 in every synth.",
 "NEW-003": "Numeric.h containNonFinite (bit test: safe under any FP flags). MixerEngine::runInserts contains the input of every insert chain and the output of every effect; an effect that produces NaN/Inf is reset and counted (nonFiniteEvents). Test (engine `audit`): every built-in effect on a track insert, one NaN then one Inf in the input: output always finite and still sounding 300 blocks later (before: lab baseline, 19/25 effects NaN for good).",
 "PR-AUD-015": "Containment at the boundaries: each insert chain and effect (NEW-003), hosted plug-in instrument output (PluginSynthImpl::render), and the final output in processBlock after preview/monitor/radio (counted in nonFiniteOut), CV buffers too. Engine test as NEW-003.",
 "PR-SW-001": "readSong unpacks in 64 KB pieces after checking the 4-byte magic, refusing past 5 GiB (readSongLimited for tests). Before/after (Tests/FileTest.cpp, run against the snapshot's SongFile.cpp too): 8 MB-padded song under a 1 MB limit: loaded -> refused; not-a-song + 64 MB zeros: 64.8 ms (all unpacked) -> 0.01 ms. Residual: a hostile file can still make it allocate up to the 5 GiB cap.",
 "PR-SW-002": "Sample lengths are believed only as far as the bytes remaining (instrument data, the right side, ROM zones); a cut-short file still loads with what's there (as before), the right side padded to the left's length. Before/after: a 20 KB file claiming 16 M samples allocated 16,777,216 samples -> 10,009 max; a cut-short sample gave 1000 (700 zeros) -> 300. My first version read the remaining-bytes count before the length (argument evaluation order) and read 2 samples too many; the test caught it.",
 "PR-SW-003": "finiteIn() for CV sources (volts, low, beats, ADSR), CV maps (non-finite points dropped), CV full scale and gate volts (std::clamp passes NaN through), ROM root cents. Before/after: NaN volts / Inf beats -> loaded as NaN/Inf -> defaults.",
 "PR-SW-004": "AutosaveFile.h writeAutosave(): every step checked (folder, write + size check, copy to the spare, move into place, info file); the last good autosave survives any failure; failures counted (savesFailed). Tests: good saves rotate correctly; folder-is-a-file fails; a blocked replacement fails with the last good autosave intact and no .tmp left.",
 # ---- batch 4 (G2 part 2): the processor's own real-time contract
 "PR-AUD-002": "processBlock renders a host block longer than prepared in prepared-size pieces (an AudioBuffer referring to the host's channels, MIDI moved into a MidiBuffer sized in prepareToPlay); the old grow-the-scratch path only runs before prepareToPlay. Tests/ProcessorTest.cpp (the real PaulaProcessor, headless): a 2048-sample block after preparing for 256 - snapshot: heap grew 196,608 bytes during the block; now 0 bytes, 0 operator-new calls, output identical sample for sample to 256-sample blocks.",
 "PR-AUD-016": "getStateInformation on the message thread (the only writer of the song) packs without the audio lock; from any other thread it copies under the lock and packs outside it. ProcessorTest: state saved while another thread holds the audio lock for 1500 ms - snapshot 1525 ms (waited), now 34 ms.",
 "PR-AUD-018": "history.clear() (freeing the undo stack) moved after the locked section of replaceSong; the audio thread never touches History (no reference from Player, Mixer or processBlock). No automated timing test: the change moves one call out of the critical section.",
 # ---- batch 5 (G2 part 3): plug-in MIDI and loading, Helix tables, radio worker
 "PR-AUD-009": "A hosted plug-in instrument's events go into a fixed EventQueue<RawMidi, 1024> (release priority, as the built-in synths) and are copied into a MidiBuffer sized for a full queue in the constructor; events past the block wait for the next one. ProcessorTest with a stand-in plug-in, 1500 note-ons + 1500 note-offs in one block: snapshot - heap grew 15,408 bytes in the block and a note queued at 600 reached the plug-in at position 600 of a 512 block; now - 0 bytes, 1024 events delivered, 0 notes left on, the note arrives in the next block at 88. Trade-off: past 1024 events in one block, note-ons are dropped (counted) rather than allocating.",
 "PR-AUD-023": "Background plug-in loads: completions capture a shared `alive` flag (false once the PluginHost is destroyed) and a per-slot generation (bumped by each new request and by a synchronous load), so a late or superseded completion does nothing; the scan thread's completion is guarded the same way. Review-only: exercising createPluginInstanceAsync needs a real AUv3; counted in staleAsyncLoads.",
 "PR-AUD-027": "The audio thread no longer asks the table library for anything: table settings go into atomics, the instrument's settings into a try-locked mailbox; one shared dispatcher thread passes the requests on every 5 ms; retired tables are freed by the library worker (Engine::setTable). waitTables() flushes the dispatcher first. Lab (new: frees counted too, automation of every parameter, 3 passes): snapshot HELIX freed memory 18 times on the audio thread while automated; now 0 allocations, 0 frees. Own-table tests (engine `helix` group) pass. Also NEW-004.",
 "NEW-004": "Fixed with PR-AUD-027: collectGarbage is no longer called from HelixSynth.",
 "PR-SW-006": "The radio directory's background fetches hold a shared State (servers, lock, last server, alive, running) and a shared_ptr to the network (RadioNetSwitch::inner is shared) instead of `this`; a fetch stops trying servers once the directory has gone. ProcessorTest: a network that hangs 3 s; the directory and the network switch are destroyed while the fetch is stuck; the fetch completes later touching only what it owns (1 request, then it stops). (A sanitizer build would show the snapshot's use-after-free; not run yet.)",
 # ---- batch 6 (G2 part 4): the audio lock
 "PR-QA-002": "Partly (the lock): Diagnostics counts every audio-thread wait for the song lock in a histogram (<0.01, 0.05, 0.1, 0.25, 0.5, 1, 5 ms, longer) - previously only waits over 1 ms - and records every withLock hold over 0.5 ms with its caller's file:line (std::source_location), both in the diagnostics report. ProcessorTest: 20 blocks -> 20 histogram entries; a 3 ms hold is recorded at its exact line. Block-time percentiles and allocation counts are in the DSP lab (rt); per-processor CPU in the app is still open.",
 # ---- batch 7: upstream fixes synced, PHAT CRUSHER latency
 "PR-AUD-033": "Fixed upstream in Choppage 0.17.3 (commit 0442d41), synced into third_party/choppage (0.17.3): addMidiKeepingReleases (Engine.h) - a full block's MIDI list still takes note-offs / all-notes-off in place of the newest note-on; desktop processor (and Paula's patched copy, merged by hand) and the MPC plugin. Choppage tests: core 170/170 (new unit checks), MPC app 213/213; the MPC plugin source compiles against the SDK.",
 "PR-DSP-043": "Fixed upstream in Choppage 0.17.3: SliceVoice carries the head's overshoot into the next repeat (head -= windowLen). Test: a 16-repeat stutter of a 1001-sample region at rate 0.7 lasted 1441 samples before, 1431 now (exact 1430; the last sample is the block that ends it).",
 "PR-SW-007": "Fixed upstream in Crafty Synth 0.22 (commit e3303c7), synced into third_party/crafty: cr_wt_build_s takes a caller-owned cr_wt_scratch_t; every cr_inst has its own; the FM-1 keeps cr_wt_build (one shared space, one thread), unchanged. Crafty host tests all ok (inst_test under ASan/UBSan); new check: all nine factory banks built both ways are bit-identical.",
 "PR-AUD-012": "PhatCrusherFx::latency() returns Oversampler2x::kLatency (15). Engine `audit` test: the same click on two tracks, PHAT CRUSHER (dry only) on one - before: two clicks 15 samples apart (latency() 0, mixer total 0); after: one click at full height (latency() 15, mixer total 15). Lab latency: dry path 15, reported 15; removed from the gate's known gaps, so the gate now holds it. Compatibility: in a song with PHAT CRUSHER on a track, the other tracks are now delayed 15 samples (0.3 ms) to line up - which is the fix.",
 "PR-AUD-013": 'Mixer: every return is delayed (returnAlign) up to the slowest return, and the dry sum waits for that too (dryAlign), so sends and dry come out together; MixerEngine::totalLatency() includes the returns. Engine `audit` test testAuditReturnAlign: a track sent at 1.0 to a return with PHAT CRUSHER (dry only) - before: two clicks 15 samples apart (peak 0.4); after: one click, total latency 15. Evidence: evidence/return_align_before_after.txt.',
 "PR-AUD-024": 'Bounce tail: rendering stops after a full second below -90 dB (was a quarter second), capped at 20 s; BounceResult.rangeCut / tailCut say when a bounce was cut short. Test testAuditBounceAlign: a 700 ms unsynced DELAY echo - before the bounce ended at 0.71 s (echo lost), after 9.81 s with the echo and its repeats. Evidence: evidence/bounce_align_before_after.txt.',
 "PR-AUD-025": "Stems from a bounce with FX are each delayed (Player::stemAlign, allocated only for offline renders) so they line up with the master: tracks by returns + master latency, returns by master latency; the lead trim is the whole graph's latency (Player::latencySamples); hosted plug-ins are told setNonRealtime(true) in the offline factories. Test testAuditBounceAlign: a click through a late return and a late master - before: two clicks; after: one, first at sample 5 with the 30-sample delay trimmed. Evidence: evidence/bounce_align_before_after.txt.",
 "PR-AUD-019": "One musical timeline: Player computes the song position (ppq from the sequence position, the beat tempo) at the start of every 512-sample chunk and hands it to a TransportListener (the plug-in host's play head) and to each rack synth (PluginSynth::transport). HostPlayHead reports that ppq, the bar start, seconds and samples from it - no more sample count scaled by today's tempo. ProcessorTest: chunkTransport(6.5 beats, 120, playing, 48 kHz) -> ppq 6.5, bar 4.0, 156000 samples; stop -> not playing. Engine test testAuditTimeline: started at line 8 the first chunk is at 2.000 beats (old: 0); across a tempo change F FA the worst step error is 0 (the old play head was off by up to 2 beats).",
 "PR-AUD-022": 'With AUD-019: the position is the start of the chunk being rendered (it was the end - samples added before rendering) and it follows the song (start mid-song, pattern jumps, loops) instead of resetting to 0. Test testAuditTimeline (first chunk at the start position; continuity across chunks).',
 "PR-AUD-028": "HelixSynth::transport sets the engine's playing flag from the song's transport (was true for ever). Test testAuditTimeline: after stop the synth is told playing = false.",
 "PR-DSP-027": "Helix gets the song's ppq every chunk (HelixSynth::transport) instead of counting its own beats, so seeks, loops and tempo changes reach its synced modulation. Test testAuditTimeline.",
 "PR-AUD-032": "Measured on the filters (testAuditSynthLatency): the Decimator delays a synth event by 11 output samples (events start on phase 0: (47.5 - 3) / 4 = 11.125), the Oversampler round trip by 23. ACID, TG101 and DRUM (all 4x through a Decimator) report latency() 11; SUB and REESE (the DRIVE always through an Oversampler) report 23 - constants kDecimatorLatency / kOversamplerLatency in Oversample.h, checked against the measurement. RAVE and MORPH do not oversample (checked), so nothing to report. End to end: a click sample with an ACID in the song came out at sample 5 before (the ACID 11 behind it), at 16 after (+11: lined up). Sound unchanged; only the other tracks' timing moves (<= 0.48 ms, only in songs using these synths). Evidence: evidence/synth_latency_before_after.txt.",
 "PR-AUD-026": "CraftySynth::pull renders the core only up to the next event (or the block's end), rounded down to its 4-frame control step (CR_CTRL), instead of always 128 frames ahead. Test testAuditCraftyTiming (offsets swept 0..511): onset after the offset was 2..121 samples before (spread 119), 1..6 after (spread 5 - the core's own 4-frame resolution, so the register's <= 1 sample target isn't reachable without running its envelopes fast). A 2 s chord rendered in blocks of 512 and 37 is bit-identical (sound unchanged). CPU (lab rt): mean 13.5-14.0 us before, 13.7-15.1 after - within noise. Evidence: evidence/crafty_timing_before_after.txt. Carried into Crafty Synth's own plugins in Crafty 0.23 (8e6baa1): the AU / VST3 the same way (spread 119 -> 5 samples, plugin_test); the MPC (already split at events) now renders whole control steps and keeps the rest, so its modulation no longer runs fast at each event (a split chord differed by up to 275/32767, now bit-identical; mpc_test). Synced (instruments.json pin).",
 "PR-AUD-020": "PluginEffect / PluginSynthImpl call mainBusesOnly(): disableNonMainBuses(), then the first layout the plug-in accepts of stereo/stereo, mono/stereo, mono/mono (an instrument's input left off); enableAllBuses() is gone. ProcessorTest with mock plug-ins - a compressor that keys off its sidechain when that bus is on: before sidechain on, output 0.000 (shut); after sidechain off, 0.250 (its internal key). A mono-only effect: 1 in, 1 out, both sides fed. A 4-output instrument: before 8 channels rendered, after 2. Evidence: evidence/bus_layout_before_after.txt.",
}
for r in R:
    if r["id"] in FIXES: r["status"] = "FIXED"; r["fix"] = FIXES[r["id"]]

if __name__ == "__main__":
    here = os.path.dirname(os.path.abspath(__file__))
    with open(os.path.join(here, "issues.json"), "w") as f: json.dump({"snapshot": SNAP, "issues": R}, f, indent=1)
    from collections import Counter
    disp = Counter(r["disposition"] for r in R); stat = Counter(r["status"] for r in R)
    audit = [r for r in R if r["id"].startswith("PR-")]
    L = ["# Engineering issue register", "",
         f"Source of truth: `docs/engineering/register_data.py` (generates this file and `issues.json`). Audit snapshot `{SNAP}`; every item was checked against the source at that commit, which is where this branch starts.", "",
         f"Audit items: **{len(audit)}** (all 121 IDs kept). New items found while checking: **{len(R) - len(audit)}**.", "",
         "| Disposition | Count |", "|---|---|"] + [f"| {k} | {v} |" for k, v in sorted(disp.items())] + ["",
         "| Status | Count |", "|---|---|"] + [f"| {k} | {v} |" for k, v in sorted(stat.items())] + ["",
         "Dispositions: CONFIRMED (true of the code, fix planned) · CONFIRMED-MEASURE (pattern present; the DSP lab decides whether it's a defect) · PARTIAL · NOT-REPRODUCED (no current caller can trigger it; hardened only) · NEEDS-RUNTIME (sanitizer / soak) · BY-DESIGN (intended character).", "",
         "## Summary", "", "| ID | Title | Pri | Disposition | Gate | Status |", "|---|---|---|---|---|---|"]
    for r in R: L.append(f"| [{r['id']}](#{r['id'].lower()}) | {r['title']} | {r['priority']} | {r['disposition']} | {r['gate']} | {r['status']} |")
    L.append("")
    for r in R:
        L += [f"## {r['id']}", "", f"**{r['title']}** · priority {r['priority']} · {r['disposition']} · gate {r['gate']} · **{r['status']}**", "",
              f"- **Location (verified):** `{r['location']}`", f"- **Evidence:** {r['evidence']}", f"- **Plan:** {r['plan']}"]
        if r["fix"]: L.append(f"- **Fix:** {r['fix']}")
        L.append("")
    open(os.path.join(here, "ISSUE_REGISTER.md"), "w").write("\n".join(L))
    print(len(R), "items;", dict(disp), dict(stat))
