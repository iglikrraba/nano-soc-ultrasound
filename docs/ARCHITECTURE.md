# Architecture

CPWC datapath reference (geometry, delay law, fixed-point formats and the
numbers that decide whether a configuration closes on the A4), the HPS
address space and DDR3 carve-out, and the DE0-Nano-SoC board notes, in one
document. Locked by [ADR-0002](adr/0002-cpcw-and-amp-architecture.md) and
[ADR-0003](adr/0003-csr-map-and-wire-format.md); changing a Q format, width,
address or clock needs a superseding ADR. Register and peripheral claims
cite the Cyclone V TRM corpus in the companion
[nano-soc-ultrasound-datasheets](https://github.com/iglikrraba/nano-soc-ultrasound-datasheets)
repository by printed page.

## CPWC datapath

Reference for the fabric pipeline: geometry, delay law, fixed-point formats, and the
numbers that decide whether a configuration closes on the A4. Locked by
[ADR-0002](adr/0002-cpcw-and-amp-architecture.md); changing a Q format or a width
needs a superseding ADR.

### Input data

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
| Transmit events in the file | **149** = 128 focused (19.712 mm) + 21 plane wave (0°, ±1.8° … ±18°) |
| Frames per track | 150 |

The 149-event split is the one thing about this file that is easy to get wrong:
the focused rows do **not** obey `z·cosθ + x·sinθ` and must be filtered out.
`focus_distances` is the discriminator (`0`/`+inf` = plane wave),
`host/dataset.py: open_zea(..., tx=…)` filters, and `Dataset.is_plane_wave`
exposes the mask. Verified 2026-11-19 on `7_long_bifur_R_0000.hdf5`.


**Memory order matters.** `(n_ax, n_el)` is *sample-major*: `n_ax` is the outer (slow)
axis and `n_el` is the inner, contiguous axis. One depth slice is therefore 128
contiguous int16 = **256 bytes** = **32 × 64-bit beats = two 16-beat AXI3 bursts**
(AXI3 caps a burst at 16 beats), which is exactly what `F2S_0` wants — the two bursts
land one whole ring row, never cross a 4 KB boundary, and no transpose is needed in
fabric. This is the opposite of "one A-line contiguous", which would force a 128-stride
scatter per beat.

Depth span of the slice: 1,792 / 31.25 MHz = 57.34 µs → **44.15 mm** round trip at
1540 m/s, so the 5–35 mm ROI sits inside the record with 9.15 mm of tail.

#### Record length

The record has to be long enough for the **worst delay**, not for the ROI depth. With
dynamic receive F# = 1.5 the aperture half-width at 35 mm is 11.67 mm, so the longest
round trip is

```
rx = sqrt(11.67² + 35²) mm                      = 36.89 mm
tx = 35·cos16° + 19.05·sin16° mm (at x_p = 19.05) = 38.90 mm
                                                  -------
total                                             75.79 mm → 49.21 µs → 1,538 samples
```

`1,536` samples (49.15 µs) is **2 samples short at the bottom corners** (−0.13 %); the
+x corner at 35 mm is the first thing to clip. Adding `initial_times` (3.41 µs, 107
samples) would raise it to 1,645. Slice to **1,792** (57.34 µs, **+16.51 %** over the
1,538-sample bound) — or **1,664** (53.25 µs, **+8.19 %**) if the F2S budget is tight.
Both fit the delivered 2,176-sample record.
`host/dataset.py` exposes `Dataset.slice_samples(n)` for this; verify the delivered
`t0_delays` / `initial_times` against the model below when the file is first read.
The RF ring is unaffected (it holds 512 samples per channel per angle regardless); only
the `F2S_0` burst count changes.

### Verification dataset (PICMUS)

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

#### Target dataset: `tue-carotid`, measured on in-vivo data (2026-11-19)

`host/carotid.py` runs the same checks on `7_long_bifur_R_0000.hdf5` (frame 0, the
21 plane-wave transmits, 1,792-sample slice). Numbers, not claims:

| Check | Result |
| --- | --- |
| `raw_data` | `(150, 149, 2176, 128, 1)` int16 |
| Transmits | 128 focused @ 0.019712 m + 21 PW, 0°…±18° in 1.8° steps |
| `t0_delays` vs `initial_times + x·sinθ/c` | max residual **0.69 ps = 0.0004 sample** after removing a per-angle constant |
| The per-angle constant | −0.64 … +3.18 µs: the rows are **leading-edge referenced** (the earliest element fires at 0). It is constant across the array, so it moves that one angle's image in depth and nothing else — up to 3.8 µs (2.9 mm) between `+18°` and `−18°`, which would smear the compound. It is **not applied** |
| Tilt per angle (`max−min` `t0` over elements) | 238.9 samples at ±18°, 24.3 at ±1.8° — exactly `span·|sinθ|·fs/c` |
| Delay-law sign | `+x` sharpness 0.191 vs `−x` 0.014, and −x clips **11.25 %** of taps: the foil collapses into transmit streaks, so positive θ travels toward +x, as on PICMUS |
| 1,792-sample slice | 57.344 µs → 44.155 mm one-way; ROI 5–35 mm leaves the 9.15 mm ring-window tail |
| `ref_fixed` vs `ref_fp64`, 192 × 768, `N_pw` 1/3/5 | **41.14 / 39.39 / 39.19 dB** (old band) · **39.83 dB** for `N_pw = 5` with the adopted `[0.14, 0.43]` Hilbert |
| Ring window, 128-row slab | **450.0 / 510** samples (margin 60), 0 clipped taps |
| Ring window, 192-row slab | **549.6 / 510** — overflows, as the slab decision requires |

The parity is lower than PICMUS's 47.3 dB and the reason is measurable, not
mysterious: the deficit is concentrated where the in-vivo record is weak. The vessel
wall region (x 0…12 mm, z 10…28 mm) matches at **42.0 dB**; the z > 28 mm tail matches
at 25.3 dB. That tail sits **49 dB below the frame peak**, which at 0.235 dB/LSB is
**code 46.5 of 255** — not a small code. The genuinely low-code pixels (2–7 of 255)
are **58.3…59.5 dB** down, at the bottom of the 60 dB clinical window, and the
15-tap Hilbert's band limit shows there. It is not a delay-lattice error: the
mid-depth rows differ by 0.8–2.9 codes.

One model bug came out of the real data, and it matters for the RTL: `dx` across the
full 38.1 mm aperture is **773 samples** at 31.25 MHz, not the 512 the format table
assumed, so the 17-bit `sqrt` root reaches 1,049.8 samples (67,189 in Q6) — above
`uint16`. `host/ref_fixed.py` carried `r_q6` as `uint16` and raised
"sqrt root exceeds uint16" on the first in-vivo frame; it is now `uint32` with the
check against `ROOT_BITS`. The RTL was already 17-bit wide, so nothing changes in
fabric — see the corrected bound in *Fixed-point formats*.


### ROI and sampling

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

### Delay law and `tx_delay_offset`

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

`tx_delay_offset` is a **per-angle register**, referenced to the array centre `x_c`. It
removes the common transmit flight time so the 512-sample ring window can cover the
row's delay span at every angle. Without it the window start would move by ~8 µs from
−16° to +16°, i.e. half the ring. It is one signed integer per angle, loaded from a
register block, and it is **not** the dataset's `initial_times`: the record's time base
is already at the wavefront (see above), so a nonzero value here would shift the image
in depth. The *ring* window start `base` is a different quantity — it is derived
per row from the active-tap extremes and the monotonic watermark (see *RF ring*).

The per-pixel `sqrt` is why the DAS lane carries a 17-stage pipelined integer square
root: `(x_p - x_e)^2 + z^2` is 33-bit, and its root must arrive at one result per clock
with no stalls (`LATENCY = ROOT_BITS + 1 = 18`, `LAG = 17`). The delay is split into an
integer ring address and a 6-bit fraction (`UQ12.6`), and that fraction drives the
2-tap linear interpolator through a Q1.15 weight. The tap pair must satisfy
`0 <= (tap - base) mod 512 <= 510`, where `base = write_k - 511` is the per-row window
start.

### RF ring: 128 M10K, int16, Odd/Even interleaved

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

The ring is **circular**: `k[8:0]` selects the sample, `k[8:1]` the Even/Odd row, and
the interpolator's second address is `(j + 1) mod 256`, never a clamp. Fill is governed
by a **two-sided, monotonic, per-row watermark**: with `row_min[z]`/`row_max[z]` the
active-tap extremes of output row `z`,

```
floor(row_max[z]) + 1  <=  write_k  <=  floor(row_min[z]) + 511
```

`write_k` is the last sample written and only ever increases, so the window slides
down the record one row at a time and **no cross-slab prefetch is needed** — the
earlier design tried to prefetch the next slab before the current one finished, which
the 512-sample ring cannot hold. `ref_fixed` asserts the watermark for every row of
every angle and reports `clipped_taps == 0`; measured across PICMUS (75 angles, ±16°)
and the recorded `tue-carotid` plane waves (±18°) there are zero violations. The
worst span is **447.6 / 510** at ±16° and **508.7 / 510** at the locked ±21° bound.

The interpolator pair needs `0 <= tap − base <= 510`: address 511 would require
`even[256]`, which does not exist. `tap = 510` is legal and exercises the wrap: the
model and the fabric both generate `even[(255 + 1) mod 256] = even[0]`, which the mux
does not select (an even tap reads `odd[255]` for its second sample). The exported
`das_lane` vector poisons `even[0]` to prove the wrapped address is never used.

A masked lane does not have to be excluded from address generation: the ring wraps an
out-of-window address to valid data and the apodisation weight (identically zero
outside the aperture) kills the contribution. Only *active* taps must be inside the
window.

#### Window size and depth slab

512 samples cover **512 delay samples**, not 512 depths of output. Measured span per
128-row slab (`host.ref_fixed.theoretical_delay_spans`; PICMUS at ±16°, the in-vivo
`tue-carotid` set at ±18°):

| `f_s` | samples per output row | 128-row slab span | 192-row slab span |
| --- | --- | --- | --- |
| 20.832 MHz (PICMUS) | 1.057 | 298.0 / 510 | 431.0 / 510 |
| 31.25 MHz, ±16° synthetic | **1.585** | **447.6 / 510** | **547.3 / 510 — overflows** |
| 31.25 MHz, ±18° synthetic | 1.585 | **472.3 / 510** | **571.4 / 510 — overflows** |
| 31.25 MHz, ±18° real in-vivo delays | 1.585 | **450.0 / 510** | **549.6 / 510 — overflows** |
| 31.25 MHz, ±21° (locked bound) | 1.585 | **508.7 / 510** | **606.9 / 510 — overflows** |

The four 31.25 MHz rows are *different quantities* and are all correct: the synthetic
±16° grid, the synthetic ±18° grid, the recorded ±18° delays (whose per-angle constant
changes the tilt slightly) and the locked ±21° steering bound. None is exactly 448, and
quoting one figure for all of them is what caused the confusion. The ±21° row is why
the bound is 21.0°: 508.7 is the last steering that still fits 510.

So the slab is **128 rows**, and at 31.25 MHz it is the *tilt*, not the depth, that
uses the budget: at any fixed row the spread over all pixels and all angles is
250.6 samples at ±16° (314.6 at ±21°), and the 128-row depth progression adds ~200
more.

### Pipeline

| # | Stage | Depth (cycles) | Notes |
| --- | --- | --- | --- |
| 1 | `F2S_0` burst read → ring write | — | two 16-beat AXI3 bursts per 256 B depth row |
| 2 | Ring Odd/Even write | 2 | interleaved banks, no read/write contention |
| 3 | Delay generation (`sqrt` + `tx_delay_offset`) | **18** (`LATENCY = ROOT_BITS + 1`, `LAG = 17`) | one result per clock, no stalls |
| 4 | Ring read + 2-tap interpolation | 3 | index, index+1, Q1.15 weight |
| 5 | Apodisation | 1 | Q1.15 row window (`row_apod`) |
| 6 | Per-angle DAS accumulate | 1 | 128 channels, int32 Q26.6 |
| 7 | `F2S_1` read-modify-write of the accumulator | ~40 | `BVALID` barrier after each write |
| 8 | **Final angle only:** 15-tap axial Hilbert | 15 | 16-row × 256-col × 32-bit M10K line buffer |
| 9 | Envelope `sqrt(I² + Q²)` | **18** | CSR gain shift, then shared `sqrt` core |
| 10 | `log2` LUT → uint8 | 2 | 0.235 dB/LSB, CSR-selectable range |
| 11 | `F2S_2` pixel write | — | 256 × 768 bytes per compounded frame |

Angles 1…K−1 stop at stage 7: they only add into the accumulator. Every angle,
including the final one, writes stage 7 back. The Hilbert, envelope
and `log2` run **once per frame on the final angle**, streaming through a 16-row ×
256-column × 32-bit circular line buffer (131,072 bit ≈ 13 data M10K, ~16 with banking)
before the uint8 write. This is what keeps the post-DAS DSP cost off the per-angle
critical path.

**`tx_steer` is four clocks deep, and that is a sequencer contract, not a detail.**
Two `signed_mul_pipe` registers (`z·cosθ`, `(x_p−x_c)·sinθ`), the sum and the
saturating output mean `tx(t)` is the transmit leg of the pixel whose `xp` was
presented at `t−4`. The lane requires `xp_q6` and `tx_q6` to describe the **same pixel
in the same cycle**. While `xp_q6` is a CSR register (the current skeleton) the skew is
invisible; the pixel sequencer must launch `xp/z` **four clocks before** the
`ch=0..7` group (or delay the group by four). Delaying `xp` alone inside `das_array` is
not a fix: it moves the geometry relative to the channel group and the 8-cycle pixel
accumulator. `tb_das_lane` proves the lane side with coherent `xp/tx`.

### Fixed-point formats — ratified

**Status: ratified 2026-11-18 by `host/ref_fixed.py` against `ref_fp64`**, re-verified
2026-11-19 on in-vivo data (see *Measured parity* below). The radix is fixed by the ADC
code; downstream stages add integer headroom instead of shifting.

**One sign convention.** `Qm.n` is **signed two's complement** and occupies
`1 + m + n` bits; `UQm.n` is **unsigned** and occupies `m + n` bits. A table entry that
says "Q10.6" in a 17-bit field therefore has one sign bit, ten integer bits and six
fraction bits, and a reader can recover the width from the format.

**One rounding rule.** Every quantisation is
`shift_right(signed_val + 2**(s-1), s)` on the two's-complement value: an arithmetic
shift of a value pre-loaded with half an LSB. Ties therefore round **toward +∞**, not
away from zero and not to even — `(−0.5 LSB) + 0.5 LSB = 0 → 0`. A truncating shift is
one adder cheaper and costs ~5 dB of parity, because a −½ LSB bias becomes a *gain*
error as soon as the interpolator's response depends on the fractional delay.
`interp_q4` carries the same deterministic bias: its `+2` before `>>2` is **+0.125 LSB**
of the Q15.0 input (2 on the ×16 grid), and the fabric must add the same constant or
parity drifts by a fraction of a code everywhere.

Geometry is expressed in **RF samples**, not millimetres, so `1 LSB` is a fixed
fraction of a sample at any `f_s` and the range→sample conversion is a
reinterpretation rather than a multiply by `f_s/c`.

| Signal | Width | Format | Range / worst case | Why |
| --- | --- | --- | --- | --- |
| `rf_s` | 16 | Q15.0 | ±32,767 | int16 sample, 12-bit ADC data left-justified |
| `x` (lateral) | 16 | **Q9.6 signed** | ±511.98 samples | ±19.05 mm ⇒ 386 samples at 31.25 MHz |
| `z` (depth) | 16 | **UQ10.6 unsigned** | 0 … 1,023.98 samples | 44.15 mm ⇒ 896 samples; *signed* 16-bit stops at ±512 |
| `dx` | 17 | **Q10.6 signed** | ±1,023.98 samples | one signed coordinate; reaches 773 only as a *span* (`\|dx\|`) |
| `\|dx\|` | 16 | **UQ10.6 unsigned** | 0 … 773.03 samples | aperture span 38.1 mm at 31.25 MHz |
| `r² = dx²+z²` | 33 | **UQ21.12** | < 2³³ | 773² + 896² = 1,400,345 samples² ⇒ ×4096 = 5.736e9 < 8.59e9 |
| `r` | 17 | **UQ11.6** | < 2¹⁷ | restoring `sqrt`, 17 stages; reaches 1,183.45 at the record corner |
| `cosθ`, `sinθ` | 24 | **Q2.21** | ±1.0 | Q1.15 is 3·10⁻⁵ coarse ⇒ 0.03 sample at 1,000 samples |
| `tx` | 18 | **Q11.6 signed** | ±1,024 samples | `z·cosθ + (x_p−x_c)·sinθ`, once per *pixel* |
| `s` (index) | 18 | **UQ12.6** | 0 … 4,095.98 | integer tap + 64-step fraction |
| `frac` | 16 | Q1.15 | < 1.0 | interpolation weight (`frac << 9`) |
| `rf_i` | **19** | **Q15.3 signed** | ±32,768, LSB 1/8 | 2-tap linear; 19 bits keep `rf_i·apod` in `18×19` mode |
| `apod` / `row_apod` | 16 | Q1.15 | 0 … 1.0 | 64-entry Hann LUT × row z-gain, precomputed per row |
| `z_gain` | 16 | Q1.15 | 0.0256 … 0.18 | row-rate aperture normaliser, Σ`apod` = 1 |
| `das_acc` | 32 | **Q26.6** | ±2²² (23 int bits) | 128-channel sum, 2 bits headroom |
| `angle_acc` | 32 | **Q28.4** | ±2²⁵·³ (5 angles) | compounded sum, radix shifted 6→4 |
| `hilb_q` | 32 | Q28.4 | ±2²⁵·³ | 15 taps × Q1.15, `>>15`, int64 accumulator |
| `env_pre` | 18 | signed, **clamped** | −131,072 … +131,071 | CSR barrel shift, then the 18×18 DSP |
| `env_pow` | **36** | **unsigned [35:0]** | ≤ 2³⁵ | `I² + Q²`, exactly `2 × 2³⁴` at full scale |
| `env_mag` | **18** | **unsigned [17:0]** | < 2¹⁸ | `sqrt(env_pow)`, shared `sqrt` core |
| `pixel` | 8 | unsigned, **0.235 dB/LSB** | 0 … 255 | 60.16 dB clinical range |

The `sqrt` is 33-bit in, 17-bit out, **17 recurrence stages + 1 rounding register =
`LATENCY = ROOT_BITS + 1 = 18` clocks**; a consumer must use `LAG = 17`, not 18.
`dx²+z²` fits 33 bits because `|dx| ≤ 773` samples (the 38.1 mm aperture at 31.25 MHz
— *not* 512, which is only true at 20.8 MHz) and `z ≤ 896` samples. The two bounds are
computed from **different bases and that is deliberate**:

* **ROI grid** (what the datapath processes): `z <= 710.23` samples (35 mm) and
  `r <= 1,049.85` samples at the array-edge corner.
* **Full record** (what the ring can address): `z = 896` samples (44.15 mm) and
  `r = 1,183.45` samples. The root is therefore a genuine 17-bit value; any model or
  register that holds it must be at least 17 bits wide. That is not hypothetical — the
  in-vivo carotid frame is what exposed a `uint16` in `host/ref_fixed.py`.

One extra compare-and-increment after the last stage turns truncation into
round-to-nearest — the last stage already holds the exact remainder `x − r²`, so
rounding is `rem > root` and costs **zero DSP blocks** (a multiplier for `r·r` would
be one per lane for nothing).

Implemented in `rtl/dsp/sqrt_pipe.vhd` as a generic entity (`ROOT_BITS`,
`RADICAND_BITS`, `ROUND_TO_NEAREST`), `ROOT_BITS + 1` clocks from input to output,
one result per clock, no stalls. The envelope instance is the same entity at
**37 → 18** (`sim/sqrt_pipe/tb_sqrt_pipe.vhd` elaborates the 33/17 rounded, the 33/17
truncating and the 37/18 envelope instance together). `sim/sqrt_pipe` checks all
4,366 exported vectors at both outputs, plus bubbles and a mid-stream reset.

Three deliberate choices. Geometry and the delay are in **samples at 1/64**, because
a millimetre-scaled Q8.8 (3.9 µm) resolves only 0.05 sample at 20.8 MHz and 0.12 at
31.25 MHz — a 4–10° carrier phase error that caps the RF match near 30 dB. Per-angle
and compounded accumulators are both int32, with the radix stepping Q26.6 → Q28.4 (a
2-bit right shift, ~2 LSB of noise) so 5 angles cannot overflow. The envelope uses a
CSR-programmed gain shift rather than a fixed scale, because TGC belongs in the
display path; 0.235 dB/LSB gives the clinical 50–60 dB window, and 0.47 dB/LSB covers
120 dB for debugging.

**Envelope safety.** `env_pre` is **clamped** to the 18-bit signed range
`[−131,072, +131,071]`, not wrapped. A two's-complement wrap turns a bright sample
dark and is unrecoverable; a clamp turns a mis-programmed `GAIN_SHIFT` into a clipped
image. The software contract is `GAIN_SHIFT >= 5` (32× of headroom); the measured
clinical peaks are 25,282 (PICMUS) and 77,734 (carotid) in Q28.4, both already inside
18 bits at shift 0, and a pathological coherent full-scale sum needs 12.

**Peak normalisation is one frame lagged.** `log2(m/peak)` is not causal in a
single pass: the frame peak is only known after the last pixel. Rather than a second
DDR3 pass (which would double the pixel traffic) or a wider `uint8` pool, the fabric
captures the frame's envelope peak in a read-only **`FRAME_PEAK_ENV`**, and software
writes the previous frame's value to **`LOG_REF_PEAK`** before the next frame starts
(ADR-0003 §6). `PIXEL_POOL` stays 192 KiB `uint8`. Measured parity with the lagged
peak is unchanged (Δ +0.00 dB on PICMUS and carotid) because consecutive frames have
near-identical peaks.

The interpolator's gain depends on the fractional delay — 2-tap linear at `f_s/4`
attenuates 3 dB at a half-sample offset — so any *bias* in the delay shows up as a
brightness error rather than a harmless range shift. That is why the `sqrt`, `tx` and
apodisation stages round, and why `cosθ`/`sinθ` are 24-bit: 1 LSB of Q1.15 is 0.03
samples at 1,000 samples of delay, enough to drag the whole image down by a fraction
of a dB.

#### Measured parity (`host/tests/test_ref_fixed.py`)

PICMUS, 192 × 768 over 5–35 mm (`dz` 39.06 µm = λ/7.6 at 5.2 MHz), Q1.15 Hann, 2-tap
linear, `normalize=False` plus the identical row z-gain on both paths. Hilbert
transient rows (±7) excluded.

| Angles | Display PSNR | Pearson | gCNR fixed / fp64 | Contrast fixed / fp64 |
| --- | --- | --- | --- | --- |
| `N_pw = 1` (0°) | **47.12 dB** | 0.9995 | 0.881 / 0.883 | −17.59 / −17.58 dB |
| `N_pw = 3` (±8°, 0°) | **47.55 dB** | 0.9996 | 0.931 / 0.933 | −19.69 / −19.66 dB |
| `N_pw = 5` (±16°…0°) | **47.48 dB** | 0.9997 | 0.912 / 0.911 | −17.45 / −17.45 dB |
| all 75 angles (96 × 768) | **49.99 dB** | 0.9998 | 0.981 / 0.980 | −31.20 / −31.20 dB |

In-vivo carotid, same pipeline, `N_pw = 1/3/5`: **41.14 / 39.39 / 39.19 dB** with the
previous `[0.14, 0.36]` Hilbert band, **39.83 dB** for the 5-angle frame with the adopted
`[0.14, 0.43]` fit (the band change is worth **+0.64 dB** on carotid and −0.08 dB on
PICMUS, and removes the −0.24 dB notch at the carotid's 0.3963 cycles/sample).

Budget: PSNR > 45 dB, Pearson > 0.98, contrast within 1.5 dB, gCNR within 0.02. The
residual is a ~1 % rms amplitude field, uncorrelated with the signal; it is dominated
by the 1/64-sample delay lattice (each extra fraction bit is worth ~6 dB) and shows up
as tens of dB *at speckle nulls*, which is why the error image looks black everywhere
except the dark spots. Artefact: `host/out/picmus_fp64_vs_fixed.png`.


### Throughput

**One channel contribution per lane per clock.** 16 parallel lanes each hold 8
channels; all 16 lanes collaborate on one shared pixel `(x_p, z)` over **8 clocks**,
summing through a 16-to-1 tree. The array therefore emits **1 beamformed pixel every
8 clocks**:

```
16 lanes × 100 MHz × 1 channel = 1.6 G sample-channels/s
25.17 M sample-channels / 1.6 G/s = 15.73 ms per angle
```

Per angle: 256 × 768 × 128 = **25.17 M sample-channels**.

| `N_pw` | Time | FPS |
| --- | --- | --- |
| 1 (single PW) | 15.73 ms | 63.6 |
| 3 (CPWC) | 47.19 ms | 21.2 |
| 5 (CPWC) | 78.64 ms | 12.7 |

These are the **raw DAS compute floor** (no compounding round trip). On the A4 the
768 KiB int32 accumulator cannot fit the 337.5 KiB M10K budget, so each angle pays
an `F2S` read plus write. The deployed schedule overlaps that round trip with the DAS row: the
deployed bitstream measures **57.5 / 19.34 / 11.19 FPS** (17.4 / 51.7 / 89.4 ms)
and paces at the locked 18.0 / 18.0 / 19.0 ms per angle (55.56 / 18.52 / 10.53
FPS). ADR-0002 Amendments 6 and 7.5 are the authority for pacing.

(Beware the older reading "one output sample per lane per clock": it implies eight
channel contributions per lane per clock, 640 multipliers and 320 DSP blocks, and does
not fit. The 16-to-1 tree is what makes the budget close.)

#### DSP budget and the exact Cyclone V modes

An A4 block holds **two `18×18` multipliers** (`18×18`/`18×19` modes) or **one**
wider multiplier (`18×25`, `20×24`, `27×27`). That is the *capacity*, not what the
fitter achieves: the fit gate measured **one multiplier per block** for every lane
shape, because the lane's `inv_z`/`two_fnum` operands are broadcast from the CSR
rather than held per instance, and `17×17`/`16×14`/`19×17` are not the full-width
`18×18` pair case. Per lane, per clock:

| # | Multiply | Operands | Mode | Blocks/lane (measured) |
| --- | --- | --- | --- | --- |
| 1 | `dx²` | 17×17 signed | `18×18` | 1.0 |
| 2 | `\|dx\|·2F#` | 16×14 unsigned | `18×18` | 1.0 |
| 3 | `((\|dx\|·2F#)>>6)·inv_z` | 18×10 (`S=22`) | `18×18` | 1.0 |
| 4 | `rf_i·row_apod` | 19×16 (`Q15.3 × Q1.15`) | `18×19` | 1.0 |
| | `frac·Δ` | 6×17 → **ALM shift-add** | — | **0** |
| | | | **total** | **4.0** |

16 lanes × 4 = **64 blocks**. There is no `d·fs/c` term: the geometry is already in
samples. Two multipliers are **shared, not per lane**: the `tx` leg's `z·cosθ` and
`(x_p−x_c)·sinθ` need 16×22 operands, so they are `18×25` mode, one block each, and
`das_array`'s row constants (`z²`, `ch·pitch`) take 2 more, and `cpcw_sequencer`
uses 2 (`Mult0~mac`/`Mult1~mac`). The post-DAS Hilbert (4 antisymmetric pair
multiplies after pre-subtraction) is 8 blocks, the envelope `18×18` is 1, and
`log2_lut` is **0**, so the measured full datapath is **79 of 84**, leaving 5
(`nano_soc_us.fit.rpt:8232-8332`). Measured by
`quartus_sh --flow compile quartus/nano_soc_us` (fit, 2026-12-10); the
estimate this table replaces (2.5 blocks/lane, 47 total) was 1.8× optimistic.
See ADR-0002 Amendment 4 and Amendment 7.

Three choices keep it there:

* **`frac·Δ` is a six-term ALM shift-add, not a multiplier.** `= (a << 3) +
  round((b - a)·frac, 3)` on the 6-bit UQ0.6 fraction, bit-exact on all 16,384
  vectors. It removed the 18×7 multiplier the measurements said would never share a
  block — the one shape that was guaranteed one block per lane.
* **`rf_i` is 19-bit Q15.3, not 20-bit Q15.4.** Q15.3 of a full-scale int16 reaches
  `32767·8 = 262,136 < 2¹⁸`, so `rf_i·row_apod` stays in `18×19` mode. Q15.4 would
  force `20×24` (1 block/lane, **+8 blocks**). Measured cost of the extra fraction
  bit: **0.01 dB** (47.30 vs 47.31 dB on PICMUS), so Q15.3 is adopted.
* **`row_apod[0..63] = (hann[i]·z_gain) >> 15` is precomputed per row.** The lane then
  does one multiply instead of two, saving **8 blocks** (16 lanes × 0.5). The hardware
  realisation is a 64-entry shadow LUT double-buffered and refreshed at row rate
  (~1–2 MLAB), not a 768-row table (which would be 76.8 M10K).

**Depth reciprocal.** The apodisation index divides by `z`: `index = 64·|dx|/(z/2F#)`.
The divider is replaced by a per-row reciprocal `inv_z = 2^S / z_q6`, with the
numerator pre-shifted by 6 bits so the lane multiply is 18×18. Measured: `S = 22`
gives a 10-bit reciprocal and at most one index bin of error, and **no parity cost**
(+0.18 dB PICMUS, +0.03 dB carotid); `S = 30` gives an 18-bit reciprocal and <0.01 bin
but no accuracy benefit that survives the display. `S = 22` is adopted.

The earlier "15 angles / 30 FPS does not fit" alarm is withdrawn: it assumed a fixed
15-angle CPWC, which is not the baseline. `N_pw` is a CSR field in {1, 3, 5}, and at 5
angles the A4 still has 12.7 FPS and 5 spare DSP blocks.

#### Measured fit (A1–A5, Quartus 25.1std, `5CSEMA4U23C6`)

| Resource | Measured | Budget | % |
| --- | --- | --- | --- |
| ALMs | 12,019 | 15,880 | 76 % |
| Registers (FF) | 22,056 | 60,376 | 37 % |
| M10K blocks | 177 | 270 | 66 % |
| Block memory bits | 1,302,819 | 2,764,800 | 47 % |
| DSP blocks | **79** | 84 | 94 % |
| `clk_100` WNS / WHS | **+0.356 / +0.276 ns** (85 °C) | ≥ 0 | — |
| `clk_100` WNS / WHS | **+0.636 / +0.242 ns** (0 °C) | ≥ 0 | — |
| Fmax | **103.69 MHz** (85 °C), 106.79 MHz (0 °C) | 100 MHz | 1.04× |

The critical path is the PLL output counter feeding the 100 MHz
datapath. ALMs (76 %) and DSP (94 %) are the tight resources; the five spare
DSP blocks are not enough for a registered `inv_z` copy, which is why the
lane's `u·inv_z` product still feeds the aperture compare combinationally.
Fit numbers are from `quartus/output_files/nano_soc_us.fit.summary` and
`.sta.summary` (fitter successful 2026-12-13 11:32); the DSP-by-entity proof
is `nano_soc_us.fit.rpt:8232-8332`. The pre-A1–A5 build measured
11,897 ALMs / 21,806 FFs / WNS +0.344 ns (85 °C) / Fmax 103.56 MHz.

### F2S traffic

5-angle CPWC at the compute rate of 12.72 FPS (78.64 ms per frame, see *Throughput*):

| Port | Transfers per frame | Bytes/frame | MB/s |
| --- | --- | --- | --- |
| `F2S_0` RF read | 5 × 458,752 B | 2.29 MB | 29.2 |
| `F2S_1` accumulator reads | 4 × 786,432 B | 3.15 MB | 40.0 |
| `F2S_2` accumulator writes + pixels | 5 × 786,432 B + 196,608 B | 4.13 MB | 52.5 |
| **Total** | | **9,568,256 B** | **121.7** |

Unit arithmetic, so the table can be re-derived rather than trusted[^f2s]:

* KiB means 1,024 B: `448 KiB = 458,752 B` (one angle of RF at `n_ax = 1,792`:
  128 el × 1,792 × 2 B), `768 KiB = 786,432 B` (one int32 accumulator frame:
  256 × 768 × 4 B), `192 KiB = 196,608 B` (one uint8 pixel frame: 256 × 768 B).
* MB means 10⁶ B.
* There are **five** accumulator writes, one per angle: **every** angle — including
  the final one — writes its compounded row back, so `ACC_POOL` holds the full `N_pw`
  compound and a host can read the same Q28.4 image the pixels were made from
  (ADR-0003 amendment 2026-12-12, A1; before it the final angle's sum existed only on
  chip and `N_pw = 1` left the accumulator empty). The final angle additionally runs
  the on-chip Hilbert and writes the 192 KiB of uint8 pixels.
* 9,568,256 B × 12.72 FPS = **121.7 MB/s**, still ~25 % of one port's ~480 MB/s
  sustainable bandwidth.

[^f2s]: An earlier revision quoted 24.4 / 39.0 / 41.4 MB/s and ~105 MB/s total. Those
    divide the same frame bytes at the old 1,536-sample slice (`5 × 384 KiB = 1.97 MB`,
    total 8.45 MB) by **12.4 FPS**, a 2 % allowance for host-ingest overhead. At the
    consistent 12.72 FPS that case is 25.0 / 40.0 / 42.5 / 107.5 MB/s. The conclusion
    is unchanged either way.

That is **~23 % of one port's ~480 MB/s sustainable** bandwidth and ~14 % of a 64-bit
port's 800 MB/s peak. A tenth accumulator pass (the initial write of angle 0, if not
merged into the first read-modify-write) would add ~10 MB/s; the conclusion does not
change. At 1 PW the same frame costs about a fifth of this.

#### `F2S_2` dual-stream ordering

`F2S_2` carries **two streams with different burst lengths**: 16-beat (128 B) int32
`ACC_POOL` writes on **every** angle, and 256 B-per-row uint8 `PIXEL_POOL` writes
(two 16-beat bursts) on the final angle, where both streams share the port inside one
2,048-clock row. The ordering is part of the interface, not a scheduling detail:

1. The write engine is **drained at every stream switch**. It does not assert the next
   `AWVALID`/`WVALID` until the previous burst's `BVALID` has returned, so an ACC burst
   and a pixel burst are never interleaved, split or coalesced. On the final angle the
   row sequence is: accumulator row (128 beats) → its `BVALID` → pixel row (32 beats) →
   its `BVALID`; the accumulator is granted first and a pixel row starts only when no
   accumulator row is queued or in flight.
2. Before angle *a+1* issues its first `F2S_1` read, **every `ACC_POOL` write of angle
   *a* has returned its final `BRESP`** (the `BVALID` barrier). `WLAST` is not a
   completion point.
3. Before the final angle issues its first pixel write, the last `F2S_1` read of the
   final angle has returned `RLAST` and no ACC write is outstanding — the pixel depends
   on the completed compounded accumulator.
4. `FRAME_DONE_CORE1`/`_CORE0` assert **only after the final `PIXEL_POOL` `BVALID`**, so
   the 192 KiB frame is visible to any later reader.

Consequence: `PIXEL_POOL` stays 192 KiB of `uint8`; the ordering costs no extra DDR3
traffic and no staging buffer.

### Host ingest (probe emulator → HPS)

The wire format is **`us::RfPktHdr` in `sw/hps/app/udp_ingest.hpp`**, not a separate
sketch: the receiver that lands on Core 0 is the contract, and `host/probe.py` mirrors
that struct byte for byte. `host/tests/test_probe.py` compiles a translation unit
against the real header and compares `sizeof`, every `offsetof` and every constant, so
the two cannot drift.

- One RF angle is 128 × 1,792 × 2 B = 458,752 B = **319 UDP datagrams** carrying
  1,440 B each: 32 B header + 1,440 B = 1,472 B of application data = 1,500 B MTU
  minus IPv4 (20) and UDP (8). The last datagram carries 832 B. (Chunking to whole
  256 B rows would be 5 rows = 1,280 B and 358 datagrams — 12 % more packets for no
  gain, because the receiver memcpy()s at a byte offset.)
- Header v1, **32 B, network byte order**: magic `'USRF'`, version, flags (bit 0 =
  last angle of the frame, bit 1 = last datagram of the angle), `frame_seq`,
  `angle`, `n_pw`, `pkt_index`, `pkt_count`, `payload_len`, `byte_offset`, `n_ax`,
  `n_el`, `reserved`. The payload is a byte range of the sample-major buffer, so it
  never aligns to a row and the MTU is used exactly.
- The Q2.21 `cosθ`/`sinθ` pair is **not** on the wire. It is a per-angle CSR write
  from the driver, not ingest metadata: a lost datagram must not be able to lose a
  coefficient, and the receiver has no use for one. (`sample_offset`, `n_samples`
  and `slab_index` are likewise derived from `byte_offset`.)
- Reassembly is **coverage-based**, not sequence-based: the merged byte spans must
  reach `n_ax·n_el·2`, so a drop is reported as a byte range and a duplicate is
  counted. `host/probe.py` is the reference; `host/tests/test_probe.py` loops a
  quantised 5-angle in-vivo frame through 127.0.0.1 and gets it back bit-identical,
  and streams two such frames into the compiled `udp_ingest` binary — 319 datagrams
  per angle, 5 angles, 2 frames, `0 bad, 0 gaps, 2 frames complete`.
- Emulator pacing is per **angle slot**: 25.17 M sample-channels / 1.6 G/s = 15.73 ms,
  so 63.6 / 21.2 / 12.7 FPS at `N_pw` = 1 / 3 / 5, with absolute deadlines on
  `time.perf_counter_ns()`.
- Receiver uses `recvmmsg()` with a preallocated `mmsghdr` batch (32–64 slots),
  `SO_RCVBUF` raised, one `memcpy` per datagram into the ring staging buffer.
- No jumbo frames, no `SIGIO`, no allocation in the hot path; drops are counted.
- At 5 angles / 12.7 FPS the rate is ~20k datagrams/s; at 1 PW / 63.6 FPS it is
  ~20k/s as well, so the receiver budget is flat across `N_pw`. Measured on loopback:
  a CPython receiver tops out at ~15k datagrams/s, which is why the Python loopback
  test throttles the sender — the budget belongs to the C `recvmmsg()` path.

> The 1,536-sample drift is **resolved**: `sw/hps/app/udp_ingest.hpp` on `main` is at
> 1,792 samples / 319 datagrams, and `host/tests/test_probe.py` no longer rewrites
> `kSamples`.


### Open items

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
5. ~~Confirm the delivered `tue-carotid` record length (2,176 samples) and the 1,792
   slice against its real `t0_delays` / `initial_times` when the file is first opened;
   re-run `host/dataset.py` + `host/ref_fp64.py` on it, not on PICMUS.~~
   **Done 2026-11-19**: 2,176 confirmed, 1,792 slice confirmed at 44.155 mm, the
   delay law holds to 0.0004 sample after removing a per-angle leading-edge constant
   (which is *not* applied), and `ref_fixed` matches `ref_fp64` at 39.2/0.9989 on the
   in-vivo frame with the 128-row ring at 450/510. `host/carotid.py` reproduces it.
6. ~~`tx_delay_offset` is now a window register, not `initial_times`.~~
   **Resolved 2026-11-19**: the ring is circular (`k[8:0]`, `(j+1) mod 256`) and fill
   is governed by the closed-form two-sided per-row watermark
   `floor(row_max[z]) + 1 <= write_k <= floor(row_min[z]) + 511`, so no per-slab
   prefetch or table is needed. `ref_fixed` asserts it on PICMUS and the recorded
   carotid delays with zero violations. The RTL generates `write_k` from `row_max`.
7. **PICMUS's deep cyst is at 42.9 mm, outside the 5–35 mm ROI.** A 5–35 mm frame is
   therefore not evidence about it. Parity on a 35–49 mm slab is measured separately
   (`test_deep_cyst_parity_needs_a_deeper_roi_than_the_fabric_grid`); the ROI itself
   stays as specified because 35 mm is the clinical limit of the L11-5v at 31.25 MHz
   in this budget.
8. The 1/64-sample delay lattice costs ~1 % rms on the image and ~6 dB per extra
   fraction bit. If a future mode needs more parity than 47 dB, the cheapest change is
   1/128 (radicand 35 bits, root 18 bits, `sqrt` 18 stages, interpolator 7 bits); it
   is not needed today and would cost a wider radicand in every lane.
9. ~~`d·fs/c`, the divide by `z`, the second apodisation multiply, the 20-bit `rf_i`
   and the 37/19-bit envelope `sqrt`.~~ **Resolved 2026-11-19**: geometry is in
   samples; `z` uses a 10-bit per-row reciprocal (`S = 22`); `row_apod` is precomputed
   at row rate; `rf_i` is 19-bit Q15.3; the envelope is 36 → 18. The lane is **4 DSP
   blocks (64 in the array), 79 of 84 total in the deployed fit** measured
   (ADR-0002 Amendment 4; the two `cpcw_sequencer` multiplies bring the lane revision's
   77 to 79), and the measured parity is in the table above.
10. **Log peak is one frame lagged** (`LOG_REF_PEAK` / `FRAME_PEAK_ENV`, ADR-0003 §6).
    Software must write the previous frame's `FRAME_PEAK_ENV` before releasing the next
    frame. ~~Leaving `LOG_REF_PEAK = 0` falls back to the in-frame peak and is a debug
    mode, not the production path.~~ **Corrected 2026-11-24** (ADR-0003 §7): there is no
    in-frame fallback — a zero reference saturates the frame to 255 — so the first
    frame after `START` (`FRAME_SEQ == 1`) is a calibration frame and `us_daemon`
    discards it.

### Autonomous sequencer implementation (2026-11-24)

The pre-RTL skeleton's stubs are gone. `rtl/ctrl/cpcw_sequencer.vhd` owns the
frame: `F2S_0` starts one 448 KiB angle slice, the reader's two-sided watermark
gates row launch, `row_geom_table` supplies `z`, `inv_z`, `row_min` and
`row_max`, and `row_apod_lut` is refreshed at row rate with
`hann[i] * row_gain >> 15`. `xp`/`z` lead the `ch=0..7` group by four clocks
(`xp_tx` selects the next pixel during beats 4..7), matching `tx_steer`.

The accumulator path is a genuine read-modify-write: `F2S_1` reads one 1 KiB
row (128 x 64-bit beats) into one of two ping-pong 128-beat banks, the DAS
pixel `>> 2` is added, and `F2S_2` writes the row back from the other bank
(ADR-0002 Amendment 7). Row z+1's read and row z's write run under row z's
DAS compute; only the inter-angle `BVALID` barrier is serialised — every
`ACC_POOL` write of angle *a* must see its final `BRESP` before angle *a+1*'s
first read. The final angle does all of that **and** adds the running compound
into the line buffer, runs the centred 15-tap Hilbert, the envelope and the
`log2` LUT, and writes 256 B pixel rows: since 2026-12-12 the last angle writes
its `ACC_POOL` row as well, so the pool holds the full `N_pw`-angle compound
(ADR-0003 A1). Its 128-beat accumulator row and 32-beat pixel row share
`F2S_2` inside the same 2,048-clock row slot, in that order, each drained by
its own `BVALID`. Seven zero input rows (768..774) flush the last seven
output rows; `FRAME_DONE` is registered from the final pixel `BRESP`.

`row_geom_table` is 768 x 96 bit: the ratified 80-bit word plus a 16-bit Q1.15
row `z_gain` in `[95:80]`, which is what lets the row window be expanded in 64
clocks with one multiplier. `cpcw_defaults_pkg` is generated by
`scripts/gen_cpcw_defaults.py` from `host/ref_fixed.py` for the exact 0.300 mm
L11-5v geometry (128-element lateral ROM, 256-point Q9.6 grid, 768 row words).
`row_min`/`row_max` are the *steering-aware* active-tap extremes of each row:
the generator sweeps every angle in the ratified `[-21, +21]°` range over the
full lateral grid and writes one sample of guard on each side, because the
transmit leg `z·cosθ + (x_p - x_c)·sinθ` moves a row's first and last tap by up
to `|x_p|·sin 21°` (≈ 139 samples). A θ = 0 table reads stale ring data at
`row_max` and overwrites a live tap at `row_min`; the worst row now spans 316
samples (limit 510) and row 767 needs 1,551 of the 1,792-sample slice. The row
table is pre-initialised from `C_DEFAULT_GEOM` — a constant aggregate, which
Quartus folds into the M10K init pattern; the per-lane apodisation LUTs are not
pre-initialised (a function-valued initialiser does not fold and costs 16
register files instead of 16 M10K) because `APOD_LOAD` writes all 64 entries
before every row. Both write ports still accept the CSR values, and a write to
the `0x100..0x15C` debug block switches the lane geometry back to the static
CSR values for PICMUS/cocotb.

`LOG_REF_PEAK`/`FRAME_PEAK_ENV` are 18-bit raw envelope peaks and
`log2_lut` runs `C_REF_BITS => 18, C_REF_IS_RAW => true`.

Four datapath details are load-bearing for exact pixel parity:

- `ch_pitch` is an 8-entry table (`ch_pitch_tbl(i) = i * pitch_q6`) rewritten
  one slot per clock by a free-running index, not a combinational multiply.
  With the multiply in series (`pitch_r -> ch*pitch -> x_first + ch*pitch ->
  xp - x_e -> dx_0`) the lane setup path measured 10.899 ns
  (WNS -1.183 ns); as a table the DAS path is only an 8:1 mux plus one adder.
  The product still costs one DSP block. Latency is unchanged, so the
  4-clock `tx` lead and `C_PIPE_LAT` are untouched.
- `das_array` pulses `ch_last_raw` on `row_start` as well as on `ch = 7`.
  `row_start` re-aligns the channel phase, so the group in flight would
  otherwise never reach `adder_tree16` with a marker and its stale idle sum
  would double column 0 (+26 LSB on every row).
- the sequencer's presentation window `mask_cnt` saturates at 40 instead of
  wrapping in 6 bits; a wrap re-opened the window mid-row, dropped columns
  3..7 and 11..15, shifted 8..10 to 3..5 and captured trailing `pcol = 0`
  pixels.
- `axi3_dma_read`'s beat counters are 8 bits, not 6. One 1 KiB accumulator
  row is 128 beats, and a 6-bit `to_unsigned(C_ROW_BEATS, 6)` truncated 128 to
  0, so `done` never asserted and `ACC_RD` deadlocked for N_pw > 1.

## Memory map

Physical addresses as the Cortex-A9 MPU sees them. Locked by
[ADR-0003](adr/0003-csr-map-and-wire-format.md); the numeric definitions live
in `sw/include/us_csr_map.h` and every row cites the TRM corpus under
`https://github.com/iglikrraba/nano-soc-ultrasound-datasheets/blob/main/docs/datasheets/cyclone-v-trm/` by printed page.

### HPS address space

| Range | Size | Region | Source |
| --- | --- | --- | --- |
| `0x00000000`–`0x3FFFFFFF` | 1 GiB | DDR3 (MPU SDRAM window) | TRM 01 p.2-17; board `memory@0` |
| `0x3F000000`–`0x3F7FFFFF` | 8 MiB | **reserved `no-map` carve-out** — pools, tables, telemetry | this project, ADR-0003 #2 |
| `0xFF200000`–`0xFF20FFFF` | 64 KiB | fabric CSR aperture (lightweight HPS-to-FPGA) | TRM 01 p.2-17, Table 2-2 |
| `0xFF400000`–`0xFF7FFFFF` | 4 MiB | HPS-to-FPGA bridge management (`LWHPS2FPGAREGS`) | TRM 01 p.2-17 |
| `0xFF700000`–`0xFF701FFF` | 8 KiB | EMAC0 — unused on this board | TRM 01 p.2-18 |
| `0xFF702000`–`0xFF703FFF` | 8 KiB | **EMAC1** — the DE0-Nano-SoC MAC (KSZ9031RN) | TRM 01 p.2-18 |
| `0xFFD08000`–`0xFFD08FFF` | 4 KiB | System Manager; `cpu1startaddr` at `0xFFD080C4` | TRM 05 p.6-56 |
| `0xFFFEC100`–`0xFFFEC1FF` | 256 B | GIC CPU interface | TRM 09 p.10-72, Table 10-16 |
| `0xFFFED000`–`0xFFFEDFFF` | 4 KiB | GIC distributor | TRM 09 p.10-72, Table 10-16 |
| `0xFFFD0000`–`0xFFFDFFFF` | 64 KiB | Boot ROM | TRM 30 p.30-2 |
| `0xFFFF0000`–`0xFFFFFFFF` | 64 KiB | **OCRAM** (on-chip RAM) | TRM 12 p.13-4, Table 13-1 |

Core 1 is released from OCRAM at `0xFFFF0000`. Linux must not write
`cpu1startaddr`; U-Boot places the `WFE` loop and releases CPU1 there
(CONTRIBUTING.md #9, TRM 05 p.6-7).

### DDR3 carve-out at `0x3F000000`

One `no-map` reserved-memory node covers every address the fabric and both cores
share. `no-map` means no `struct page`, so the pools are reached with
`ioremap_wc()` / `remap_pfn_range()` and never by the page allocator. There is no
fabric/A9 coherency (ADR-0002 #2), so no pool is cacheable.

| Offset | Absolute | Size | Use |
| --- | --- | --- | --- |
| `0x000000` | `0x3F000000` | 2,293,760 B (`0x230000`) | `RF_A` — 5 angles × 1,792 × 128 int16, sample-major |
| `0x230000` | `0x3F230000` | 2,293,760 B | `RF_B` — second RF bank |
| `0x460000` | `0x3F460000` | 786,432 B (`0xC0000`) | `ACC0` — int32 compound, 256 × 768 Q28.4 |
| `0x520000` | `0x3F520000` | 196,608 B (`0x30000`) | `PIX_A` — uint8, 256 × 768, 0.235 dB/LSB |
| `0x550000` | `0x3F550000` | 196,608 B | `PIX_B` — second pixel bank |
| `0x580000` | `0x3F580000` | 16 KiB | Core 1 L1 translation table, 16 KiB aligned |
| `0x584000` | `0x3F584000` | 1 KiB | Core 1 L2 table for the top 1 MiB |
| `0x585000` | `0x3F585000` | 4 KiB | `struct core1_shared` telemetry |
| `0x586000` | `0x3F586000` | 786,432 B (`0xC0000`) | `ACC1` — second accumulator bank |
| `0x646000`–`0x7FFFFF` | | 1.73 MiB (`0x1BA000`) | unused, still reserved |

`US_POOL_USED` is `0x646000`; the rest of the 8 MiB stay reserved so the region
can be described with one power-of-two node.

#### Double buffering

`RF_POOL` (`0x050`) and `PIXEL_POOL` (`0x058`) name the bank for the **next**
frame. The fabric latches RF, ACC and PIX bases at frame start, so the driver can
program the pair at `FRAME_DONE` without tearing a frame. Frame `n` uses bank
`n & 1`. `FRAME_SEQ` is a *completed-frame count*, so it reads `n + 1` for the
frame in the pool: the next bank is `US_BANK_FROM_FRAME_SEQ(FRAME_SEQ)` and the
completed one is `US_BANK_OF_COMPLETED_FRAME(FRAME_SEQ)` = `(FRAME_SEQ - 1) & 1`
(ADR-0003 §6, amendment 2026-11-24). The kernel derives both from the register,
never from its own toggle (`sw/hps/driver/us_beamformer.c: us_bf_arm_frame`).

The accumulator is double-buffered the same way, but **without a register**: the
fabric adds `(FRAME_SEQ & 1) * US_POOL_ACC_BANK_BYTES` (`0x126000`) to `ACC_POOL` at frame
start, so frame `n` compounds into `ACC0`/`ACC1` by `n & 1` and a consumer reads
the completed frame's compound from `US_BANK_OF_COMPLETED_FRAME(FRAME_SEQ)`,
exactly like the pixels (ADR-0003 amendment 2026-12-12, A2). `ACC_POOL` always
names `ACC0`.

| mmap selector | Window | Maps |
| --- | --- | --- |
| `0x000000` | 4 MiB | `RF_A` (`0x3F000000`) |
| `0x400000` | 4 MiB | `RF_B` (`0x3F230000`) |
| `0x800000` | 4 MiB | `ACC0` (`0x3F460000`), with `ACC1` at `+0x126000` |
| `0xC00000` | 4 MiB | `PIX_A`, with `PIX_B` at `+0x30000` (`0xC30000`) |

The driver selects a window with `offset & ~(US_MMAP_WINDOW_SIZE - 1)`, so every
selector except the intentional `PIX_B` one is window-aligned. User space maps
write-combining; the CPU owns cache maintenance explicitly.

### OCRAM (`0xFFFF0000`–`0xFFFFFFFF`)

64 KiB shared by the Core 1 image, its banked exception stacks and the
immutable release stub. `sw/core1/core1_ocram.ld` fixes the sub-map and asserts
the image never crosses it.

| Range | Size | Use |
| --- | --- | --- |
| `0xFFFF0000`–`0xFFFF03FF` | 1 KiB | `.text.boot`: reset entry, initial `WFE`/GO handshake |
| `0xFFFF0400`–`0xFFFF07FF` | 1 KiB | `.vectors` (VBAR, 32-byte aligned) |
| `0xFFFF0800`–`0xFFFFEBFF` | ~57 KiB | `.text`, `.rodata`, `.data`, `.bss`; the image must stop below `__stack_bottom` |
| `0xFFFFEC00`–`0xFFFFFBFF` | 4 KiB | five banked exception stacks (UND/ABT/FIQ/IRQ/SVC), sliced by `boot_trampoline.S` — ADR-0005 |
| `0xFFFFFC00`–`0xFFFFFCBF` | 192 B | guard gap above `__stack_top = 0xFFFFFC00`; nothing grows into it |
| `0xFFFFFCC0`–`0xFFFFFCFF` | 64 B | `CORE1_GO_WORD` (`0xFFFFFCC0`, magic `'CORE'`) |
| `0xFFFFFD00`–`0xFFFFFDFF` | 256 B | gap, outside the image |
| `0xFFFFFE00`–`0xFFFFFFFF` | 512 B | immutable release stub, entered by CPU1 at reset |

The 4 KiB window is five full-descending banked stacks, set by
`boot_trampoline.S` before the GO handshake (ADR-0005):

| Mode | Range | Top (initial `SP`) | Size |
| --- | --- | --- | --- |
| UND | `0xFFFFEC00`–`0xFFFFEDFF` | `0xFFFFEE00` | 512 B |
| ABT | `0xFFFFEE00`–`0xFFFFEFFF` | `0xFFFFF000` | 512 B |
| FIQ | `0xFFFFF000`–`0xFFFFF1FF` | `0xFFFFF200` | 512 B |
| IRQ | `0xFFFFF200`–`0xFFFFF3FF` | `0xFFFFF400` | 512 B |
| SVC | `0xFFFFF400`–`0xFFFFFBFF` | `0xFFFFFC00` | 2 KiB |

No mode runs on a reset value, and the linker `ASSERT`s pin the slices, the
image end (`__bss_end <= __stack_bottom`) and the GO-word guard.

The loader writes only `0xFFFF0000`–`0xFFFFFBFF`, then `DSB`, then publishes
`CORE1_GO_MAGIC` at `0xFFFFFCC0` and executes `SEV`. The stub performs
`ICIALLU; DSB; ISB` and branches to `0xFFFF0000`; it never returns and holds no
state the image can corrupt. See ADR-0003 / `sw/core1/README.md` for the release
sequence.

### Fabric-facing addresses

The three F2S masters read/write DDR3 directly, not through the HPS. Their
sources are the carve-out addresses above:

| Master | Direction | Address |
| --- | --- | --- |
| `F2S_0` | read | `RF_POOL` = `0x3F000000` or `0x3F230000` |
| `F2S_1` | read | `ACC_POOL + bank·0x126000` (int32 compound) |
| `F2S_2` | write | `ACC_POOL + bank·0x126000` on every angle, then `PIXEL_POOL` = `0x3F520000` or `0x3F550000` on the final angle |

All three are 64-bit AXI3 masters: 16-beat maximum, no QoS, no AXI4 features,
and the `BVALID` barrier of ADR-0002 #3 is the only ordering guarantee between a
compounded angle's accumulator write and the next angle's read. `bank` is
`FRAME_SEQ & 1` sampled at frame start (ADR-0003 amendment 2026-12-12).

## Board notes — Terasic DE0-Nano-SoC

Device `5CSEMA4U23C6` (ordering code `5CSEMA4U23C6N`). Everything below marked
**verify** must be confirmed against the board manual or a measurement before it
is used in RTL or a constraint file.

Citation form: `<chapter file> p.<printed page>`. Vendor PDFs are not committed;
they are converted by `docs/datasheets/extract.py` into the greppable corpus
under `docs/datasheets/`, and the page numbers below are the ones the vendor
document itself prints.

### Summary

| Item | Value | Status | Source |
| --- | --- | --- | --- |
| FPGA part | `5CSEMA4U23C6` | confirmed via Quartus `get_part_list` | — |
| Family | Cyclone V SE A4, dual Cortex-A9 | confirmed | — |
| Capacity | 40K LE / 15,880 ALM / 270 M10K (337.5 KiB) / 84 DSP (168 × 18×18) | confirmed from the device handbook; **not** the 110K-LE A6 | — |
| Configuration | onboard USB-Blaster II, JTAG mode; EPCS for AS boot | confirmed | `de0-nano-soc-manual/02-introduction-of-the-de0-nano-soc-board.md` p.8 |
| FPGA oscillators | 50 MHz clock generator (`Si5350C` per the System CD datasheet folder): `V11` (bank 3B) `FPGA_CLK1_50`, `Y13` (4A) `FPGA_CLK2_50`, `E11` (8A) `FPGA_CLK3_50` which shares `FPGA_CLK1_50`'s source | confirmed: pins from the manual, banks from the Quartus fitter | `…/03-using-the-de0-nano-soc-board.md` p.22 (Table 3-5) |
| HPS clock inputs | 2 × 25 MHz: `E20` = `HPS_CLK1`, `D20` = `HPS_CLK2` (bank 7A, dedicated HPS pins) | confirmed | `…/03-using-the-de0-nano-soc-board.md` p.22 (Table 3-5) |
| HPS DDR3 | 1 GB, 32-bit bus from two x16 devices on one address/command bus, 400 MHz target, HPS hard memory controller, bank 6 | confirmed | `…/03-using-the-de0-nano-soc-board.md` p.36 (§3.7.4, Table 3-17) |
| DDR3 device | ISSI `IS43TR16256A`, 4 Gb, 256M × 16 (512 MB) — two devices = 1 GB | confirmed; the part is only named in the System CD datasheet folder | `Datasheet/DDR3_SDRAM/43TR16256A-85120AL(ISSI).pdf` in `DE0-Nano-SoC_v.1.3.2_HWrevD0_SystemCD.zip` |
| Boot medium | microSD, x4 data lines; HPS can configure the FPGA from it | confirmed | `…/03-using-the-de0-nano-soc-board.md` p.12–13, p.38 |
| HPS peripherals wired on the board | UART (FT232R), SD/MMC, Ethernet (KSZ9031RN, RGMII), USB OTG (USB3300, ULPI) | confirmed on the board; **not yet** matched against our `.sopcinfo` | `…/03-using-the-de0-nano-soc-board.md` p.33–39 |
| Fabric↔HPS | 3 × 64-bit AXI3 **F2S (FPGA-to-SDRAM)** + lightweight (LWH2F) | design decision, ADR-0002; what the silicon allows is in the TRM (below) | `cyclone-v-trm/11-sdram-controller-subsystem.md` p.12-11, p.12-30 |
| OCRAM | 64 KB at `0xFFFF0000`–`0xFFFFFFFF`, Core 1 | confirmed from TRM | `cyclone-v-trm/12-on-chip-memory.md` p.13-1 (features), p.13-4 (Table 13-1) |
| HPS interrupt controller | GIC distributor `0xFFFED000`–`0xFFFEDFFF`, CPU interface `0xFFFEC100` | confirmed from TRM | `cyclone-v-trm/09-cortex-a9-microprocessor-unit-subsystem.md` p.10-72 (Table 10-16) |

### Clocks and resets (verified)

Three 50 MHz pins are driven by a clock generator onto the FPGA. The board
overview calls them "three 50 MHz clock sources" (manual p.8), while §3.5 says
"the two 50MHz clock signals connected to the FPGA are used as clock sources for
user logic" and Table 3-5 marks `FPGA_CLK3_50` as sharing `FPGA_CLK1_50` — so
plan for two independent 50 MHz nets, one of them routed to two pins.

| Signal | Pin | I/O bank | Note |
| --- | --- | --- | --- |
| `FPGA_CLK1_50` | `V11` | 3B | 3.3 V LVTTL per the manual |
| `FPGA_CLK2_50` | `Y13` | 4A | 3.3 V LVTTL |
| `FPGA_CLK3_50` | `E11` | 8A | shares its source with `FPGA_CLK1_50` |

Source: `de0-nano-soc-manual/03-using-the-de0-nano-soc-board.md` p.22 (Table 3-5);
banks read back from the fitter (see below).

The two HPS clock inputs are **not** usable as fabric I/O: the fitter rejects
`PIN_E20` / `PIN_D20` as "dedicated programming pin location" and the pin report
names them `HPS_CLK1` / `HPS_CLK2`. The 100 MHz fabric clock in this project is
therefore a PLL output from one of the 50 MHz board oscillators, not an external
100 MHz source.

To reproduce the bank numbers (no project needed beyond a scratch one):

```sh
quartus_sh -t bankq.tcl     # project_new + set_location_assignment, then quartus_fit
grep -E "^(clk1_50|clk2_50|clk3_50) " pinprobe.pin
# clk3_50  : E11 : input : 2.5 V : : 8A : Y
# clk1_50  : V11 : input : 2.5 V : : 3B : Y
# clk2_50  : Y13 : input : 2.5 V : : 4A : Y
```

Note the fitter's default `2.5 V` — the board drives these pins at 3.3 V, so
every constraint file must assign `3.3-V LVTTL` explicitly.

Reset buttons (manual p.20, Table 3-4): `KEY4` = `HPS_RESET_N` (cold reset to HPS,
Ethernet PHY and USB host), `KEY3` = `HPS_WARM_RST_N` (warm reset, debug domain).

#### User I/O (verified)

| Signal | Pin | I/O bank | Note |
| --- | --- | --- | --- |
| `KEY[0]` | `AH17` | 4A | active-low push-button, 3.3 V |
| `KEY[1]` | `AH16` | 4A | active-low push-button, 3.3 V |
| `LED[0]` | `W15` | 5A | 3.3 V, driven directly from the FPGA |
| `LED[1]` | `AA24` | 5A | ” |
| `LED[2]` | `V16` | 5A | ” |
| `LED[3]` | `V15` | 5A | ” |
| `LED[4]` | `AF26` | 5A | ” |
| `LED[5]` | `AE26` | 5A | ” |
| `LED[6]` | `Y16` | 5A | ” |
| `LED[7]` | `AA23` | 5A | ” |

Source: `de0-nano-soc-manual/03-using-the-de0-nano-soc-board.md` p.25 (Table 3-7
for `KEY`, Table 3-8 for `LED`); banks read back from
`quartus/output_files/nano_soc_us.pin` after a fit. LEDs are **active-high**:
"driving its associated pin to a high logic level or low level to turn the LED on
or off, respectively" (same chapter, p.24).


### Configuration and boot (verified)

`MSEL[4:0]` comes from a 6-pin DIP switch, `SW10` (manual p.12–13, Tables 3-1/3-2):

| MSEL[4:0] | Mode | Meaning |
| --- | --- | --- |
| `10010` (AS) | active serial | FPGA configured from the EPCS device |
| `01010` (FPPx32, default) | fast passive parallel, 32-bit | **compressed bitstreams only** (TRM 5-5 Table 5-1: `cfgwdth 1`, `cdratio 8`); HPS/U-Boot `fpga load` with `nano_soc_us.rbf` |
| `01000` | fast passive parallel, 32-bit | uncompressed only (`cfgwdth 1`, `cdratio 1`) |
| `00000` | fast passive parallel, 16-bit | **uncompressed only** (`cfgwdth 0`, `cdratio 1`); `nano_soc_us_uncompressed.rbf` |
| `00010` | fast passive parallel, 16-bit | compressed only (`cfgwdth 0`, `cdratio 4`) |

Compression is part of the MSEL encoding, not a property of the file: the FPGA
manager's configuration-scheme table (TRM FPGA Manager p.5-5, Table 5-1) lists a
separate `MSEL[4:0]` row for each compression/cfgwdth/cdratio combination, and
U-Boot's `fpgamgr_program_init()` derives `CFGWDTH` and `CDRATIO` from the MSEL
pins at runtime. `01010` is both the board's factory default and the only value
that pairs with the compressed 1.88 MB `nano_soc_us.rbf`.

The HPS itself boots from the microSD socket (x4 data, manual p.38, Table 3-18:
`HPS_SD_CLK` `B8`, `HPS_SD_CMD` `D14`, `HPS_SD_DATA[3:0]` `B9/B11/C13/B6`).

### HPS peripherals wired on the board (verified)

| Peripheral | PHY / bridge | Host-side pins | Source |
| --- | --- | --- | --- |
| UART0 | FT232R USB bridge, no hardware flow control | `HPS_UART_RX` `A22`, `HPS_UART_TX` `B21` | manual p.35–36 (Table 3-16) |
| Ethernet | Micrel `KSZ9031RN`, RGMII, 10/100/1000 | `HPS_ENET_*`, e.g. `TX_DATA[0]` `A16`, `RX_CLK` `J12`, `GTX_CLK` `J15`, `MDIO` `E16` | manual p.33–34 (Table 3-14) |
| microSD | x4 data | see above | manual p.38 (Table 3-18) |
| USB OTG | SMSC `USB3300`, ULPI, Type-AB micro-USB | `HPS_USB_CLKOUT` `G4`, `HPS_USB_DATA[0]` `C10`, `STP` `C5`, `NXT` `D5` | manual p.39 (Table 3-19) |

TRM base addresses for the same blocks (chapter 2 peripheral region, p.2-18 and
p.2-19): `EMAC0` `0xFF700000`, `EMAC1` `0xFF702000`, `SDMMC` `0xFF704000`,
`UART0` `0xFFC02000`. See `cyclone-v-trm/address-map.tsv` for the full table.

### Fabric↔HPS bridges — what the TRM fixes and what we choose

- The MPFE exposes **ten command ports**; the FPGA owns ports 0–5 and each AXI
  port consumes a read/write **pair**, so at most **three** AXI F2S ports exist
  (`cyclone-v-trm/11-sdram-controller-subsystem.md` p.12-11, Table 12-4).
- "The AXI port uses an AXI-3 interface. Each configured AXI port consists of the
  signals listed in the following table. Because the AXI protocol allows
  simultaneous read and write commands to be issued, two SDRAM control ports are
  required to form an AXI interface." — same chapter, p.12-30 (Table 12-18).
- Data width is a Platform Designer setting, 32/64/128/256 bits (Avalon-MM signal
  table p.12-29; the AXI port signals follow on p.12-30). Our 3 × 64-bit choice is
  an ADR-0002 decision, not a silicon constraint.
- "The SDRAM address space is up to 4 GB. The entire address space can be accessed
  through the FPGA-to-HPS SDRAM interface from the FPGA fabric."
  (`cyclone-v-trm/01-introduction-to-the-hard-processor-system.md` p.2-17).

### Pin and IO notes

- Record every pin assignment here *and* in `quartus/*.qsf`; the `.qsf` is the source of truth.
- Board-level level shifters and the Arduino/GPIO headers limit IO standards — verify before assigning.
- Pins `E20` and `D20` are HPS-dedicated clock inputs; the fitter will not place
  fabric I/O there.
- The HPS DDR3 pins live in HPS I/O bank 6 and are owned by the HPS hard memory
  controller; they must never appear in a fabric `.qsf`
  (schematic sheet "04 FPGA IO Bank 6 (HPS DDR3)").

### Still to verify

- Our `.sopcinfo` peripheral list against the table above (which HPS blocks are
  actually enabled in the Platform Designer system).
- JTAG IDCODE and first `.sof` load with the board attached — no entries in the
  bring-up log yet.
- DDR3 timing parameters: the manual gives only "target speed is 400 MHz"; the
  real values come from `hps_isw_handoff/` after the first Platform Designer build.

### Bring-up log

Append dated entries when hardware behaviour is observed (JTAG IDCODE, first
`.sof` load, first UART byte, first DMA completion). Observations only; no
speculation.
