# SOMA Laboratory COSMOS — research for a software emulation

Gathered 24 Nov 2026. Sources are listed at the end. **[M]** = official manual, **[F]** = official FAQ/specs,
**[R]** = magazine reviews. Where sources disagree it is flagged.

SOMA has never published the actual DSP algorithm, so the hardware facts below are certain, but the
"how to build it" section is an informed reconstruction, not a copy of SOMA's code.

---

## 1. What it is

- A "drifting memory station designed to work with meditative states through music" [M]. In practice
  it is a stereo long-delay / looper / reverb box with **no loop points**: "there is no endpoint of the
  loop because there is no loop in the traditional sense" [F].
- Inspired by **Frippertronics** (Fripp & Eno's two-tape-machine loop) [M][R].
- Designer: Vlad Kreimer, SOMA Laboratory. Released March 2021 (manual v1.0 03/2021; current EN manual v1.3).
- Needs an external source; desktop unit with large foot-operated buttons [M].

## 2. The core mechanism (the important bit)

From the manual and FAQ:

- "Cosmos works with delay lines." The data in the delays is shifted relative to each other, and data
  is also exchanged between the delay lines [F].
- The drift comes from "a **mathematical shift based on the relationships between large prime numbers**
  (the size of all delay lines are different primes)", plus an **asynchronous LFO** and modulation by
  "**a slowly changing chaotic signal**" [M].
- It is described as "a looper, but without an intrusive, repetitive loop" [M]. Reviews explain the result:
  multiple loops are recorded at different lengths at the same time, so their playback offset grows over
  time and the pattern effectively never repeats [R].
- Left and right inputs feed **different delay groups**. A single (mono) input is duplicated to both [M].
- When switching algorithms, "the contents of the sound memory are transferred to the next algorithm and
  begin to be processed in a new way" [M]. The buffer survives algorithm changes.
- Total sound memory: **44.7 s** [M][F]. At 48 kHz that is ≈ 2,145,600 samples (mono), so it is
  probably one shared RAM pool carved into prime-length lines.

## 3. Audio specs

| Item | Value |
|---|---|
| Sample rate / bits | 48 kHz, 24-bit converters, 32-bit float internal processing [M] |
| Converters / op-amps | Cirrus Logic / Burr-Brown [M] |
| Frequency response | 10 Hz – 22 kHz [F] |
| Memory | 44.7 s [F] |
| Inputs | stereo 1/4" TS/TRS, 50 kΩ, min 0.35 Vpp [F] |
| Outputs | balanced stereo, max 11.3 Vpp; headphones 10.4 Vpp [F] |
| Other | USB flash-drive port for firmware only, 12 V DC. No MIDI, CV, expression or footswitch jacks [M][R] |

## 4. Algorithms — 4 types × 3 variations (12-position selector)

"The larger the dot, the longer the delay" [M].

| Type | Var 1 | Var 2 | Var 3 | Notes |
|---|---|---|---|---|
| **Two Delays** | ≈ 2.5 s | ≈ 9.5 s | ≈ 22 s | two delay lines "constantly shifting relative to each other" [M] |
| **Four Delays** | ≈ 2.5 s | ≈ 8.5 s | ≈ 11.5 s | four lines, same principle [M] |
| **Giant Reverb** | Huge hall | Super-huge hall | Insanely-super-huge hall | "echo in a hall several kilometers in size". Long early reflections are audible as discrete echoes before blending [M][R] |
| **Granular** | small delay + grains | medium | large + an extra **central** granular delay | "asynchronous granular stereo-delay". Grains are random, asynchronous segments [M][R] |

The times are the **total repetition times** and are **fixed**: they can't be adjusted or synced [M][R].

## 5. Controls

### Knobs
| Control | Behaviour |
|---|---|
| **IN** | Input gain. A red LED shows A/D clipping [M]. |
| **BLUR** | *Delay modes:* cross-feedback between the delay lines, so content gradually blurs. It is **destructive**: turning it back down doesn't restore the original [M][R]. *Granular:* modulates grain position with **noise**. *Reverb:* no effect. |
| **DRIFT** | *Delay modes:* modulates the **stereo panorama** of the delay lines with an asynchronous LFO whose frequency is itself modulated by a slow chaotic signal. *Granular:* modulates grain positions the same way. *Reverb:* no effect [M]. |
| **DRIVE** | "Gentle distortion, similar to a guitar overdrive" [M]. ⚠ Happy Mag claims a later firmware turned it into a pitch shifter; no other source confirms this. |
| **SUP / COM** | One bipolar knob [M]. **Left half (zero to mid):** *suppressor*, where new input ducks the recorded material (louder input means more suppression, like a sidechain ducker), so new playing replaces old. **Right half (mid to max):** *compressor*, keyed from the sum of recorded and incoming signal, so quiet parts rise and the noise floor comes up. The exact middle is noisy because of the analogue control circuits; the manual says to avoid it but that it can "add spice". (The manual's own labels are confusing: it marks the suppressor as fully on at the middle.) |
| **FB** | Feedback into the delay input. Below 1.0 the sound fades, at 1.0 it holds, above 1.0 it grows. Recommended "slightly less than 1.0" [M]. |
| **MIX** | Dry/wet; usually at noon [M]. |
| **OUT** | Output level [M]. |

### Footswitch buttons
| Button | Behaviour |
|---|---|
| **HPF** | High-pass with 3 fixed cutoffs, plus off. Hold HPF + REVERSE to cycle [M]. Placement in the loop isn't documented, but it is most likely in the feedback path, Frippertronics-style. |
| **LPF** | Low-pass with 3 fixed cutoffs, plus off. Hold LPF + REVERSE [M]. |
| **ERASE** | *Algorithms 1–6:* erases at the current buffer position, so you hear the result immediately. *Algorithms 7–12:* erases somewhere inside the complex buffer system, so you don't hear it immediately [F]. Fragments survive and reappear later [R]. **ERASE + RECORD** clears all memory. |
| **REVERSE** | Like reversing a tape direction. Affects both the existing buffer and new material [F]. It also acts as SELECT for secondary functions. |
| **RECORD** | Enables writing. When off, the stored sound keeps playing and being processed ("good for soloing over recorded sounds"). It has four modes (hold RECORD + REVERSE): off, group 1, group 2, all groups (the main mode) [M]. **Hold for more than 5 s in the delay algorithms** for half-speed playback, an octave down. Hold again to return [M]. |

### Meters
Green = OK, yellow = max clean level, red = **internal limiter active**. The manual says a constant red is
not corruption but a "soft, tape-like overdrive" usable as an effect [M].

## 6. Character notes for the emulation

- **Algorithm switching artefacts are intentional.** The FAQ says there are more than 100 places where
  clicks could occur, masked with **3–180 ms fades and crossfades**. Fast switching "gently damages the sound
  similar to mechanically damaged tape", and the small soft gaps are "glueing points of buffers" [F].
  Emulate this with short crossfades and tiny dropouts when the selector moves.
- No bit-crush or deliberate lo-fi. It is clean 48 kHz/24-bit; the dirt comes from Drive, the limiter, the
  compressor's noise floor, and the noise at the SUP/COM midpoint [M][R].
- Stereo movement (Drift) and cross-feedback smearing (Blur) are the signature sounds. Reviewers describe it
  as "drowsy", "smeared", "lusher", things that "drift apart, get loose, stumble around" [R].
- Results can't be reproduced exactly: the modulation is chaotic and the prime lengths never realign [R].
- Works best with pads, voice and sparse material. Rhythmic input becomes chaotic [R].
- Criticisms worth fixing in a plugin: no undo, fixed filters, no sync, the manual is essential to use it, and
  it can run away into walls of noise [R].

## 7. Firmware variants (optional extra modes)
- **Main firmware** (Cosmos_M1.x): everything above.
- **Rhythmic firmware** (COSMOS_R1.x): a conventional tempo-based looper with 9 straight and polyrhythmic
  patterns [F][R].
- **Quad**: two units in parallel for four outputs [M].

---

## 8. Suggested DSP design for the plugin (reconstruction)

This is my proposal, built on the facts above.

**Memory and delay lines**
- Use a single float pool of about 44.7 s × sample rate, split into N prime-length circular buffers per
  algorithm. Pick primes so each variation's *combined* repeat time matches the table (2.5 / 9.5 / 22 s and
  2.5 / 8.5 / 11.5 s). For example, Two-Delay var 3 could use two co-prime lines of about 10.3 s and 11.7 s,
  with lengths that are primes near those values in samples.
- "Shifting relative to each other": each line reads at a slowly modulated offset, a fractional read head
  driven by the async LFO plus chaos. Because the lengths are co-prime, the lines' phase relationship never
  repeats within a lifetime. That alone gives the "drifting loop".
- "Data exchanged between lines": a small fixed amount of cross-routing (line A's output feeds part of line B's
  input), and **Blur** scales a full cross-feedback matrix (a Householder or Hadamard mix for four lines).
  Because it writes back into the buffers, it is destructive, as on the hardware.

**Modulation**
- Async LFO: a slow sine/triangle at about 0.02–0.2 Hz, with its rate modulated by a chaos source. Use a
  Lorenz or logistic map, low-passed to well under 0.1 Hz, or smoothed random walk ("slowly changing chaotic
  signal").
- **Drift** maps the LFO to the per-line pan, using equal-power panning with each line on its own LFO phase. In
  granular mode it maps to grain read position.

**Feedback loop per line**
`in → (record gate, group select) → sum with FB × (HPF → LPF → drive/limiter → line output) → write`
- Calibrate FB so 1.0 means unity loop gain, with a soft-clip limiter in the loop so values above 1.0 swell
  and saturate rather than explode (the "tape-like" limiter).
- HPF/LPF: three fixed cutoffs each. Suggested values: HPF at 80 / 200 / 500 Hz, LPF at 6 k / 3 k / 1.2 kHz.
  Put them in the feedback path so repeats darken and thin progressively.

**Reverb mode**
- An FDN (8 or 16 lines) with very long delay lengths, hundreds of ms to seconds, also prime, scaled per
  variation, with sparse early taps so the first reflections are heard as discrete echoes. Blur and Drift are
  disabled.

**Granular mode**
- Write continuously into one long buffer. Two (or three for var 3, adding a centre line) asynchronous grain
  clouds read from it, with Hann-windowed grains. Grain size and delay scale with the variation (for example
  50/150/400 ms grains). Blur adds noise to grain position; Drift adds LFO+chaos to position and pan.

**Buttons**
- **Erase**: zero-fill, with short fades, a window around the read heads (algorithms 1–6) or random segments
  elsewhere in the buffers (algorithms 7–12).
- **Reverse**: flip read direction (and write direction) of every line, with a 3–20 ms crossfade.
- **Half-speed**: read heads at 0.5×, writing at the matching rate.
- **Record off**: stop input writes, keep feedback running.
- **SUP**: an envelope follower on the input, which reduces the recirculating signal by the input level.
  **COM**: a compressor keyed on input + playback, applied to the loop.
- **Algorithm change**: keep the pool, re-carve the line lengths, and crossfade old and new reads over
  50–180 ms. Optionally add the tiny gaps.

**Plugin extras the hardware lacks**: host sync option, undo/snapshot, continuous filter knobs, freeze, a
memory visualiser.

---

## 9. Legal note
The functional behaviour (prime-length drifting delays and so on) is fair game, but don't use the names
"SOMA" or "COSMOS", the panel artwork or the exact layout. Give it its own name and look. The plugin will be called **EVENT HORIZON**
(project folder: Documents\EventHorizon).

## Sources
- Official FAQ: https://somasynths.com/cosmos_faq/
- Official specs & manual links (EN manual v1.3 on Google Drive): https://somasynths.com/cosmos_specs-manual/
- Manual (v1.0 text): https://www.manualslib.com/manual/2102038/Soma-Cosmos.html
- Guitar World review: https://www.guitarworld.com/reviews/soma-cosmos-drifting-memory-station
- Guitar Player / Yahoo review: https://www.yahoo.com/entertainment/soma-laboratory-cosmos-drifting-memory-163939902.html
- Waveform Magazine: https://waveformmagazine.com/waveform-reviews/cosmos-soma-laboratory/
- Happy Mag: https://happymag.tv/engineering-the-sound-soma-cosmos/
- Magnetic Magazine (Oct 2026): https://magneticmag.com/2026/10/soma-cosmos-review/
- WaveInformer (prime-number delays): https://waveinformer.com/2025/03/16/cosmos-by-soma-laboratory-review/
- Synth Anatomy launch article: https://synthanatomy.com/2021/03/soma-laboratory-cosmos-vlad-kreimers-unique-take-on-the-frippertronics-tape-loop-method.html
- DIY patches inspired by it: https://patchstorage.com/?p=149164 , https://patchstorage.com/?p=173941
- Not readable: Juno Daily review (403), manuals.online copy (403), Google Drive PDF (sign-in shell).
