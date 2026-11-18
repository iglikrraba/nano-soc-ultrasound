# CPWC datapath

Reference for the fabric pipeline: geometry, delay law, fixed-point formats, and the
numbers that decide whether a configuration closes on the A4. Locked by
[ADR-0002](../adr/0002-cpcw-and-amp-architecture.md); changing a Q format or a width
needs a superseding ADR.

## Input data

`tue-carotid` (`zeahub/zea-carotid-2023`), Verasonics **L11-5v** linear array:

| Property | Value |
| --- | --- |
| Elements (`n_el`) | 128 |
| Samples per channel, as delivered | 2,176 |
| Samples per channel, fabric slice (`n_ax`) | **1,792** (see *Record length*) |
| Sample rate `fs` | **31.25 MHz** |
| Centre frequency `fc` | **7.8125 MHz** (= `fs / 4`) |
| Sound speed | 1540 m/s |
| Array shape | `(n_ax, n_el)`, C/NumPy row-major |
| Sample container | signed 16-bit |
| Transmit | plane wave, `N_pw ∈ {1, 3, 5}` angles |

**Memory order matters.** `(n_ax, n_el)` is *sample-major*: `n_ax` is the outer (slow)
axis and `n_el` is the inner, contiguous axis. One depth slice is therefore 128
contiguous int16 = **256 bytes** = 16 × 64-bit beats, which is exactly what `F2S_0`
wants — a burst lands one whole ring row, never crosses a 4 KB boundary, and no
transpose is needed in fabric. This is the opposite of "one A-line contiguous", which
would force a 128-stride scatter per beat.

Depth span of the slice: 1,792 / 31.25 MHz = 57.34 µs → **44.15 mm** round trip at
1540 m/s, so the 5–35 mm ROI sits inside the record with 9.15 mm of tail.

### Record length

The record has to be long enough for the **worst delay**, not for the ROI depth. With
dynamic receive F# = 1.5 the aperture half-width at 35 mm is 11.67 mm, so the longest
round trip is

```
rx = sqrt(11.67² + 35²) mm                      = 36.89 mm
tx = 35·cos16° + 19.05·sin16° mm (at x_p = 19.05) = 38.90 mm
                                                  -------
total                                             75.79 mm → 49.21 µs → 1,538 samples
```

`1,536` samples (49.15 µs) is **2 samples short at the bottom corners**; the +x corner
at 35 mm is the first thing to clip. Adding `initial_times` (3.41 µs, 107 samples)
would raise it to 1,645. Slice to **1,792** (57.34 µs, 11.5 % margin) — or **1,664**
(53.25 µs, 4.0 % over the no-offset bound, 1.2 % over the `+initial_times` bound) if
the F2S budget is tight. Both fit the delivered 2,176-sample record.
`host/dataset.py` exposes `Dataset.slice_samples(n)` for this; verify the delivered
`t0_delays` / `initial_times` against the model below when the file is first read.
The RF ring is unaffected (it holds 512 samples per channel per angle regardless); only
the `F2S_0` burst count changes.

## Verification dataset (PICMUS)

The pipeline targets `tue-carotid`, but the delay-law **sign** is verified against the
PICMUS experimental contrast/speckle acquisition, which has phantoms with anechoic cysts
at a known depth — a wrong sign is then a visible smear, not a subtle contrast loss.
It is a verification set, not a target: L11-4v, float32 RF, 75 angles.

| Property | Value |
| --- | --- |
| File | `database/experiments/contrast_speckle/contrast_speckle_expe_dataset_rf/…_rf.hdf5` (106 MB) |
| `raw_data` | `(1, 75, 3328, 128, 1)` float32 — frame, angle, sample, element, channel |
| `fs` / `fc` / `c` | 20.832 MHz / 5.208 MHz / 1540 m/s |
| Probe | L11-4v, 128 elements, 0.300 mm pitch, x ∈ ±19.05 mm |
| Angles | `polar_angles`, 75, ±0.279 rad = ±16.0° |
| `t0_delays` | `(75, 128)`, 0 … 6.819 µs |
| `initial_times` | `(75,)`, 0 … 3.410 µs |
| Cysts (measured) | `(x, z)` = (**+0.40, 15.20**) mm and (**+0.50, 42.90**) mm, −6 dB radius 2.4 mm |
| Compression | Blosc (filter 32001) — `hdf5plugin`, now a project dependency |

> The cysts are at 15.2 mm and 42.9 mm on the centre line, not at 30 mm. The first
> figure in this project was drawn with rows and columns swapped, which put both cysts
> on one depth line; the depth axis of that figure was the lateral axis. `ref_fp64`
> now writes a correctly oriented image (`host/out/picmus_ref_fp64.png`).

Verified (`host/inspect_picmus.py`, 2026-11-18):

```
t0_delays[a, e] = initial_times[a] + x_e * sin(theta_a) / c      (max residual 0.43 ps)
initial_times[a] = (L/2) * |sin(theta_a)| / c                     (max residual 0.14 ps)
```

Two independent questions come out of that header, and both are settled by imaging:

1. **Sign.** `t0` is an *arrival* time: beamforming with `+(x_p sinθ + z_p cosθ)/c`
   reconstructs both cysts, and with the negation the image collapses into a fan of
   transmit streaks (median amplitude ratio 2.8×, and the cysts disappear). Positive θ
   travels toward **+x**.
2. **RF time base.** `initial_times[a]` must **not** be added to the delay. Adding it
   (or subtracting it) shifts every angle by up to 3.41 µs = 71 samples = 2.6 mm of
   depth, which destroys coherent compounding. Three-way test, all 75 angles:

| `delay_offset[a]` | mean envelope | cyst 0: gCNR / contrast | cyst 1: gCNR / contrast |
| --- | --- | --- | --- |
| **0 (adopted)** | **1.00** | **0.983 / −30.7 dB** | **0.975 / −28.9 dB** |
| `+initial_times` | 0.038 | 0.355 / −1.6 dB | 0.283 / −2.2 dB |
| `−initial_times` | 0.033 | 0.427 / +3.9 dB | 0.310 / −1.9 dB |

So **sample 0 sits at the wavefront crossing `z = 0`**, not at the TX trigger.
`initial_times` is only the non-negative element firing offset — the transmit
beamformer's own bookkeeping, which Verasonics has already removed from the time base.
Adding it to the flight time would be double-counting.

That is a statement about the *record*, not about the fabric: `tx_delay_offset` below
is our own ring-window register, chosen per angle so the 512-sample window covers the
delays of the depth slab being processed. It is **not** `initial_times` and must be
derived from the slab, or the first or last depth of the slab clips.

## ROI and sampling

| Property | Value | Consequence |
| --- | --- | --- |
| Lateral positions | 256 | one A-line per grid column |
| Depth samples | 768 | 5 mm to 35 mm |
| `dz` | 30 mm / 768 = 39.06 µm | satisfies `dz <= λ/4` up to `f0 = 9.86 MHz` |
| `λ` at 7.8125 MHz | 197.1 µm | `λ/4 = 49.3 µm` |
| Margin | 39.06 µm vs 49.28 µm | 1.26× — the 5 MHz assumption was wrong, 7.8 MHz still fits |

`256 × 768` is the *compounded output* grid. RF is 128 × 1,792 per angle, and every
output pixel reads 128 channels through fractional delays.

The `λ/4` bound does double duty. The final-angle Hilbert runs on the **compounded
image**, not on each channel, so the image has to be oversampled relative to the
carrier or the analytic signal aliases. Measured on PICMUS with `ref_fp64`
(`analytic="image"` vs `"channel"`): at `dz = 0.05 mm` (λ/6) the two agree to within
1 dB of cyst contrast; at `dz = 0.2 mm` (1.5 samples per λ) the deep-cyst gCNR falls
from 0.95 to 0.60. At 39.06 µm the fabric sits at **λ/5.05**, on the safe side.

## Delay law and `tx_delay_offset`

For receive element `e` at lateral position `x_e`, output pixel at depth `z`, and
plane-wave angle `θ_a`, the delay from the record's time base is

```
tau_rx(a, e, z) = sqrt((x_p - x_e)^2 + z^2) / c
tau_tx(a, z)    = (z * cos(theta_a) + (x_p - x_c) * sin(theta_a)) / c
delay(a, e, z)  = tau_rx + tau_tx - tx_delay_offset[a]
```

At θ = 0, x_p = x_e = x_c this is 2z/c, as it must be. There is no separate `z` term in
`tau_rx`: the transmit leg is already in `tau_tx`. (An earlier revision of this page had
`(z + sqrt(...))/c`, which double-counts the axial path by 50 % at broadside.)

`tx_delay_offset` is a **per-angle constant**, referenced to the array centre `x_c`. It
subtracts the common transmit flight time of the depth slab being processed, so the
512-sample ring window covers the slab's delay span at every angle. Without it the
window start would move by ~8 µs from −16° to +16°, i.e. half the ring. It is one
signed integer per angle, loaded from a register block, not recomputed per pixel, and it
is **not** the dataset's `initial_times`: the record's time base is already at the
wavefront (see above), so a nonzero value here would shift the image in depth. Derive it
from the slab's maximum delay, or the slab's near or far edge clips.

The per-pixel `sqrt` is why the DAS lane carries a 17-stage pipelined integer square
root: `(x_p - x_e)^2 + z^2` is 33-bit, and its root must arrive at one result per clock
with no stalls. The delay is split into an integer ring address and a 6-bit fraction
(`UQ12.6`), and that fraction drives the 2-tap linear interpolator through a Q1.15
weight. The tap pair must satisfy `0 <= tap - base <= 510`, where `base` is the
per-angle, per-slab window start.

## RF ring: 128 M10K, int16, Odd/Even interleaved

The ring is **not** duplicated and **not** truncated. It stores full int16 RF:

| Quantity | Value |
| --- | --- |
| Ring per channel | 512 samples (256 even + 256 odd), int16 |
| Channels per lane | 8 (16 lanes × 8 = 128) |
| Per-lane storage | 512 × 8 × 16 bit = 65,536 bit |
| Per-lane M10K | 4 Even + 4 Odd blocks in 2048 × 4 mode |
| Total | 16 lanes × 8 = **128 M10K** (of 270) |
| Useful bits | 128 × 8,192 = 1,048,576 = 128 KiB of RF |

"Odd/Even" is **interleaving**: even-indexed samples live in the Even blocks and
odd-indexed ones in the Odd blocks, so a delay pair `(n, n+1)` for the interpolator is
always served by two different banks and the incoming write port never contends with
the DAS read port. Storage is 1×, not 2× — 128 KiB of RF in 128 blocks at 80 % bit
efficiency, because the 2048 × 4 aspect ratio is what gives 16 lanes their parallel
access.

### Window size and depth slab

512 samples cover **512 delay samples**, not 512 depths of output. Measured span per
128-row slab (`host.ref_fixed.theoretical_delay_spans`, ±16° included):

| `f_s` | samples per output row | 128-row slab span | 192-row slab span |
| --- | --- | --- | --- |
| 20.832 MHz (PICMUS) | 1.057 | 298 / 510 | 431 / 510 |
| 31.25 MHz (`tue-carotid`) | **1.585** | **448 / 510** | **547 / 510 — overflows** |

So the slab is **128 rows**, and at 31.25 MHz it is the *tilt*, not the depth, that
uses the budget: at any fixed row the spread over all pixels and all angles is
250.6 samples, and the 128-row depth progression adds ~203 more. A 192-row slab at
31.25 MHz would put 547 samples into a 512-sample ring and clip the far edge of every
slab. The interpolator pair needs `0 <= tap − base <= 510`: address 511 would require
`even[256]`, which does not exist.

A delayed lane does not have to be masked out of the address generation: the ring is
circular, so an out-of-window address wraps to valid data and the apodisation weight
(identically zero outside the aperture) kills the contribution. Only *active* taps need
to be inside the window, and `ref_fixed` asserts exactly that for every pixel of every
slab.

## Pipeline

| # | Stage | Depth (cycles) | Notes |
| --- | --- | --- | --- |
| 1 | `F2S_0` burst read → ring write | — | 16-beat AXI3 bursts, one 256 B depth row each |
| 2 | Ring Odd/Even write | 2 | interleaved banks, no read/write contention |
| 3 | Delay generation (`sqrt` + `tx_delay_offset`) | 17 | one lane per clock |
| 4 | Ring read + 2-tap interpolation | 3 | index, index+1, Q1.15 weight |
| 5 | Apodisation | 1 | Q1.15 window coefficient |
| 6 | Per-angle DAS accumulate | 1 | 128 channels, int32 Q26.6 |
| 7 | `F2S_1` read-modify-write of the accumulator | ~40 | `BVALID` barrier after each write |
| 8 | **Final angle only:** 15-tap axial Hilbert | 15 | 16-row × 256-col × 32-bit M10K line buffer |
| 9 | Envelope `sqrt(I² + Q²)` | 17 | CSR gain shift, then shared `sqrt` core |
| 10 | `log2` LUT → uint8 | 2 | 0.235 dB/LSB, CSR-selectable range |
| 11 | `F2S_2` pixel write | — | 256 × 768 bytes per compounded frame |

Angles 1…K−1 stop at stage 7: they only add into the accumulator. The Hilbert, envelope
and `log2` run **once per frame on the final angle**, streaming through a 16-row ×
256-column × 32-bit circular line buffer (131,072 bit ≈ 13 data M10K, ~16 with banking)
before the uint8 write. This is what keeps the post-DAS DSP cost off the per-angle
critical path.

## Fixed-point formats — ratified

**Status: ratified 2026-11-18 by `host/ref_fixed.py` against `ref_fp64`** (see
*Measured parity* below). The radix is fixed by the ADC code; downstream stages add
integer headroom instead of shifting. Every quantisation rounds to nearest: a
truncating shift is one adder cheaper and costs ~5 dB of parity, because a −½ LSB
bias becomes a *gain* error as soon as the interpolator's response depends on the
fractional delay.

Geometry is expressed in **RF samples**, not millimetres, so `1 LSB` is a fixed
fraction of a sample at any `f_s` and the range→sample conversion is a
reinterpretation rather than a multiply by `f_s/c`.

| Signal | Width | Format | Range / worst case | Why |
| --- | --- | --- | --- | --- |
| `rf_s` | 16 | Q15.0 | ±32,767 | int16 sample, 12-bit ADC data left-justified |
| `x` (lateral) | 16 | **Q9.6 signed** | ±511.98 samples | ±19.05 mm ⇒ 386 samples at 31.25 MHz |
| `z` (depth) | 16 | **UQ10.6 unsigned** | 0 … 1,023.98 samples | 44.15 mm ⇒ 896 samples; *signed* 16-bit stops at ±512 |
| `r² = dx²+z²` | 33 | UQ20.12 | < 2³³ | 512² + 1,024² samples², no overflow |
| `r` | 17 | Q10.6 | < 2¹⁷ | 17-stage non-restoring `sqrt`, one bit per clock |
| `cosθ`, `sinθ` | 24 | **Q2.21** | ±1.0 | Q1.15 is 3·10⁻⁵ coarse ⇒ 0.03 sample at 1,000 samples |
| `tx` | 18 | Q10.6 signed | ±1,024 samples | `z·cosθ + (x_p−x_c)·sinθ`, once per *pixel* |
| `s` (index) | 18 | **UQ12.6** | 0 … 4,095.98 | integer tap + 64-step fraction |
| `frac` | 16 | Q1.15 | < 1.0 | interpolation weight (`frac << 9`) |
| `rf_i` | 20 | Q15.4 signed | ±32,768, LSB 1/16 | 2-tap linear, 0.03 LSB error |
| `apod` | 16 | Q1.15 | 0 … 1.0 | 64-entry Hann LUT × row z-gain |
| `z_gain` | 16 | Q1.15 | 0.0256 … 0.18 | row-rate aperture normaliser, Σ`apod` = 1 |
| `das_acc` | 32 | **Q26.6** | ±2²² (23 int bits) | 128-channel sum, 2 bits headroom |
| `angle_acc` | 32 | **Q28.4** | ±2²⁵·³ (5 angles) | compounded sum, radix shifted 6→4 |
| `hilb_q` | 32 | Q28.4 | ±2²⁵·³ | 15 taps × Q1.15, `>>15`, int64 accumulator |
| `env_pre` | 18 | signed | ±2¹⁷ | CSR barrel shift before the 18×18 DSP |
| `env_pow` | 37 | unsigned | 2 × 2³⁴ | `I² + Q²` |
| `env_mag` | 19 | unsigned | < 2¹⁸ | `sqrt(env_pow)`, shared `sqrt` core |
| `pixel` | 8 | unsigned, **0.235 dB/LSB** | 0 … 255 | 60.16 dB clinical range |

The `sqrt` is 33-bit in, 17-bit out, **17 stages**. `dx²+z²` fits 33 bits because
`|dx| ≤ 512` and `z ≤ 1,024` samples; the root then reaches 1,023.98 samples, which
covers a 1,792-sample record. One extra compare-and-increment after the last stage
turns truncation into round-to-nearest — the last stage already holds the exact
remainder `x − r²`, so rounding is `rem > root` and costs **zero DSP blocks** (a
multiplier for `r·r` would be one per lane for nothing).

Implemented in `rtl/dsp/sqrt_pipe.vhd` as a generic entity (`c_radicand_bits`,
`c_root_bits`), 18 clocks from input to output, one result per clock, no stalls. The
envelope instance is the same entity at 37 → 19 (`tb/sqrt_pipe_harness.vhd` elaborates
both). `sim/sqrt_pipe` checks all 4,366 exported vectors at both outputs, plus bubbles
and a mid-stream reset.

Three deliberate choices. Geometry and the delay are in **samples at 1/64**, because
a millimetre-scaled Q8.8 (3.9 µm) resolves only 0.05 sample at 20.8 MHz and 0.12 at
31.25 MHz — a 4–10° carrier phase error that caps the RF match near 30 dB. Per-angle
and compounded accumulators are both int32, with the radix stepping Q26.6 → Q28.4 (a
2-bit right shift, ~2 LSB of noise) so 5 angles cannot overflow. The envelope uses a
CSR-programmed gain shift rather than a fixed scale, because TGC belongs in the
display path; 0.235 dB/LSB gives the clinical 50–60 dB window, and 0.47 dB/LSB covers
120 dB for debugging.

The interpolator's gain depends on the fractional delay — 2-tap linear at `f_s/4`
attenuates 3 dB at a half-sample offset — so any *bias* in the delay shows up as a
brightness error rather than a harmless range shift. That is why the `sqrt`, `tx` and
apodisation stages round, and why `cosθ`/`sinθ` are 24-bit: 1 LSB of Q1.15 is 0.03
samples at 1,000 samples of delay, enough to drag the whole image down by a fraction
of a dB.

### Measured parity (`host/tests/test_ref_fixed.py`)

PICMUS, 192 × 768 over 5–35 mm (`dz` 39.06 µm = λ/7.6 at 5.2 MHz), Q1.15 Hann, 2-tap
linear, `normalize=False` plus the identical row z-gain on both paths. Hilbert
transient rows (±7) excluded.

| Angles | Display PSNR | Pearson | gCNR fixed / fp64 | Contrast fixed / fp64 | Amplitude rms |
| --- | --- | --- | --- | --- | --- |
| `N_pw = 1` (0°) | **47.60 dB** | 0.9995 | 0.882 / 0.883 | −17.61 / −17.58 dB (0.03) | 0.99 % |
| `N_pw = 3` (±8°, 0°) | **47.82 dB** | 0.9996 | 0.931 / 0.931 | −19.70 / −19.66 dB (0.04) | 0.89 % |
| `N_pw = 5` (±16°…0°) | **47.45 dB** | 0.9997 | 0.911 / 0.909 | −17.46 / −17.45 dB (0.01) | 0.88 % |
| all 75 angles (96 × 768) | **49.96 dB** | 0.9998 | 0.981 / 0.980 | −31.20 / −31.20 dB (0.00) | — |

Budget: PSNR > 45 dB, Pearson > 0.98, contrast within 1.5 dB, gCNR within 0.02. The
residual is a ~1 % rms amplitude field, uncorrelated with the signal; it is dominated
by the 1/64-sample delay lattice (each extra fraction bit is worth ~6 dB) and shows up
as tens of dB *at speckle nulls*, which is why the error image looks black everywhere
except the dark spots. Artefact: `host/out/picmus_fp64_vs_fixed.png`.


## Throughput

Per angle: 256 × 768 × 128 = **25.17 M sample-channels**.

| `N_pw` | Time | FPS |
| --- | --- | --- |
| 1 (single PW) | 15.73 ms | 63.6 |
| 3 (CPWC) | 47.19 ms | 21.2 |
| 5 (CPWC) | 78.64 ms | 12.7 |

DSP cost: each lane performs **5 multiplies per clock** — `dx²`, range→sample
(`d·fs/c`), interpolation (`frac·Δ`), apodisation aperture (`|dx|·2F#/z`), and
`sample·apod`. 16 lanes × 5 = **80 multipliers = 40 DSP blocks**, leaving **44 of 84**
for the final-angle Hilbert, the envelope and the `log2` LUT. The budget closes.

The earlier "15 angles / 30 FPS does not fit" alarm is withdrawn: it assumed a fixed
15-angle CPWC, which is not the baseline. `N_pw` is a CSR field in {1, 3, 5}, and at 5
angles the A4 still has 12.7 FPS and 44 spare DSP blocks.

## F2S traffic

5-angle CPWC at the compute rate of 12.72 FPS (78.64 ms per frame, see *Throughput*):

| Port | Transfers per frame | Bytes/frame | MB/s |
| --- | --- | --- | --- |
| `F2S_0` RF read | 5 × 458,752 B | 2.29 MB | 29.2 |
| `F2S_1` accumulator reads | 4 × 786,432 B | 3.15 MB | 40.0 |
| `F2S_2` accumulator writes + pixels | 4 × 786,432 B + 196,608 B | 3.34 MB | 42.5 |
| **Total** | | **8.78 MB** | **111.7** |

Unit arithmetic, so the table can be re-derived rather than trusted[^f2s]:

* KiB means 1,024 B: `448 KiB = 458,752 B` (one angle of RF at `n_ax = 1,792`:
  128 el × 1,792 × 2 B), `768 KiB = 786,432 B` (one int32 accumulator frame:
  256 × 768 × 4 B), `192 KiB = 196,608 B` (one uint8 pixel frame: 256 × 768 B).
* MB means 10⁶ B.
* There are **four** accumulator writes, not five: angles 1…4 write the int32
  accumulator (4 × 768 KiB), and the **final angle** runs the on-chip Hilbert and writes
  uint8 pixels (192 KiB). The compounded frame is finished by that write, so the
  per-angle Hilbert costs no extra accumulator pass — only the 192 KiB pixel write.
* 8,781,824 B × 12.72 FPS = 111.7 MB/s.

[^f2s]: An earlier revision quoted 24.4 / 39.0 / 41.4 MB/s and ~105 MB/s total. Those
    divide the same frame bytes at the old 1,536-sample slice (`5 × 384 KiB = 1.97 MB`,
    total 8.45 MB) by **12.4 FPS**, a 2 % allowance for host-ingest overhead. At the
    consistent 12.72 FPS that case is 25.0 / 40.0 / 42.5 / 107.5 MB/s. The conclusion
    is unchanged either way.

That is **~23 % of one port's ~480 MB/s sustainable** bandwidth and ~14 % of a 64-bit
port's 800 MB/s peak. A tenth accumulator pass (the initial write of angle 0, if not
merged into the first read-modify-write) would add ~10 MB/s; the conclusion does not
change. At 1 PW the same frame costs about a fifth of this.

## Host ingest (probe emulator → HPS)

- One RF angle is 128 × 1,792 × 2 B = 458,752 B = **312 UDP datagrams** at 1,472 B
  payload (MTU 1500, IPv4 + UDP headers). At the old 1,536-sample slice it was 268.
- Header v1 is a fixed **32 B little-endian** block — magic/version, frame id, byte
  offset, payload length, `n_el`, `n_ax`, slab rows, angle index, `N_pw`, flags, and the
  Q2.21 `cosθ`/`sinθ` pair — followed by a byte range of the sample-major buffer. The
  payload is addressed in bytes, not rows, so the MTU is used exactly (5.75 rows would
  otherwise waste 13 % of every packet); `sample_offset`, `n_samples` and `slab_index`
  are derived from `byte_offset`. Coefficients in every datagram keep a lost packet
  from losing the angle. Full table: `host/probe.py`.
- Reassembly is **coverage-based**, not sequence-based: the merged byte spans must
  reach `n_ax·n_el·2`, so a drop is reported as a byte range and a duplicate is counted.
  `host/probe.py` is the reference; `host/tests/test_probe.py` loops a quantised
  5-angle frame through 127.0.0.1 and gets it back bit-identical.
- Emulator pacing is per **angle slot**: 25.17 M sample-channels / 1.6 G/s = 15.73 ms,
  so 63.6 / 21.2 / 12.7 FPS at `N_pw` = 1 / 3 / 5, with absolute deadlines.
- Receiver uses `recvmmsg()` with a preallocated `mmsghdr` batch (32–64 slots),
  `SO_RCVBUF` raised, one `memcpy` per datagram into the ring staging buffer.
- No jumbo frames, no `SIGIO`, no allocation in the hot path; drops are counted.
- At 5 angles / 12.7 FPS the rate is ~20k datagrams/s; at 1 PW / 63.6 FPS it is
  ~20k/s as well, so the receiver budget is flat across `N_pw`. Measured on loopback:
  a CPython receiver tops out at ~15k datagrams/s, which is why the Python loopback
  test throttles the sender — the budget belongs to the C `recvmmsg()` path.

## Open items

1. ~~Ratify the Q formats above, in particular the Q26.6 → Q28.4 radix step.~~
   **Done** 2026-11-18: ratified in the table above and measured at 47.5 dB display
   PSNR / 0.9997 Pearson against `ref_fp64` on PICMUS.
2. ~~Ratify the 0.235 dB/LSB compression curve (and the 0.47 dB/LSB debug mode).~~
   **Done**: the `log₂` LUT is piecewise-linear over 64 segments (Q3.12) and the curve
   is verified at 0.235 and 0.47 dB/LSB in `host/tests/test_ref_fixed.py`.
3. Accumulator placement: per-angle SDRAM RMW is budgeted at 12.7 FPS, but a fabric
   column tile (16 columns × 768 depths × int32 = 49 KB ≈ 39 M10K) would remove it at
   high `N_pw` — decide only if a mode needs it.
4. Physiological tracking on Core 1 or fabric, and whether 64 KB OCRAM is enough.
5. Confirm the delivered `tue-carotid` record length (2,176 samples) and the 1,792
   slice against its real `t0_delays` / `initial_times` when the file is first opened;
   re-run `host/dataset.py` + `host/ref_fp64.py` on it, not on PICMUS.
6. `tx_delay_offset` is now a window register, not `initial_times`. Its per-angle
   values need to be generated from the slab map and checked against the 512-sample
   ring in simulation. `ref_fixed` already derives them from the slab and asserts, but
   the RTL must generate the same numbers.
7. **PICMUS's deep cyst is at 42.9 mm, outside the 5–35 mm ROI.** A 5–35 mm frame is
   therefore not evidence about it. Parity on a 35–49 mm slab is measured separately
   (`test_deep_cyst_parity_needs_a_deeper_roi_than_the_fabric_grid`); the ROI itself
   stays as specified because 35 mm is the clinical limit of the L11-5v at 31.25 MHz
   in this budget.
8. The 1/64-sample delay lattice costs ~1 % rms on the image and ~6 dB per extra
   fraction bit. If a future mode needs more parity than 47 dB, the cheapest change is
   1/128 (radicand 35 bits, root 18 bits, `sqrt` 18 stages, interpolator 7 bits); it
   is not needed today and would cost a wider radicand in every lane.
