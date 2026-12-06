# nano-soc-ultrasound — DESIGN REVIEW

Companion file: `CODE_REVIEW.md` (implementation, models, tests, software).
This file is about whether the **architecture closes** — geometry, formats, budgets,
bandwidth, and the decisions behind them. Every claim is a value plus its derivation.

Repository state: `main` after Step 1 (both branches merged) and Step 2 (the arithmetic
and CSR changes). §D15 and the `[CHECK]` items carry a resolution note; the reasoning is
left as written.

**Resolved 2026-11-19 (Step 2):** D10.3/D16.2 (lane throughput), D10.4/D16.4
(five-multiplier list), D8.1/D16.1 (sqrt bounds), D7.2/D16.3 (ring spans),
D12.1/D16.6 (111.67 MB/s), D16.14 (ADR-0002 Context), D6 (record margins), D3/D10.5
(60,376 FFs) and D16.7 (`F2S_2` ordering). D16.5 remains the Step-3 fit gate.

---

## D0. How to read this, and what to attack

Authority order, highest first:

1. Measurement (parity runs, Quartus fit reports, GHDL/cocotb vectors).
2. `host/ref_fixed.py` — the bit-exact integer model, specification of record for
   every fixed-point format.
3. `host/ref_fp64.py` — float64 truth model.
4. `docs/architecture/cpcw-datapath.md` + ADR-0002 + ADR-0003.
5. Everything else, including RTL comments and README prose.

The five highest-value things to attack in this file:

* **D10.3** — "one output sample per lane per clock" is incompatible with the
  40-DSP-block budget; only a one-*channel*-per-clock reading reproduces both the
  multiplier count and the 15.73 ms/angle figure.
* **D8.1** — the sqrt radicand bound and the sqrt root bound are computed from
  different depths and are not derivable from each other.
* **D10.5** — there is no ALM/register budget at all, and the 16 square-root pipes are
  ~20 k registers by my count. Likeliest first-fit failure, no number behind it.
* **D12.2** — `F2S_2` carries two streams with different burst sizes, and the ordering
  between the last accumulator `BRESP` and the first pixel write is not specified.
* **D7.2** — the 128-row slab decision rests on the 447.6–508.7 / 510 measurements.
  Confirm the margin is the one you want to run with (the ±21° bound is 508.7).

---

## D1. What the system is

Real-time coherent plane-wave compounding (CPWC) medical ultrasound beamforming on an
Intel Cyclone V SE SoC, receive beamformer in FPGA fabric, wall-motion tracking on the
second ARM core.

| Parameter | Value |
| --- | --- |
| Probe | 128-element linear array, 0.300 mm pitch, aperture 38.1 mm (x ∈ ±19.05 mm) |
| Input | raw RF, one plane-wave transmit per angle, N_pw ∈ {1, 3, 5} compounded per frame |
| Output | 256 lateral × 768 depth uint8, 5–35 mm, 0.235 dB/LSB |
| Frame rate | 63.6 / 21.2 / 12.7 FPS at N_pw = 1 / 3 / 5 (derived, §D11) |
| Clinical target | carotid plaque characterisation (in-vivo carotid data) |
| Fabric clock | 100 MHz, single domain |

Two datasets, two purposes — confusing them is the easiest way to get a wrong answer:

| Dataset | Role | Why |
| --- | --- | --- |
| `tue-carotid` (`zeahub/zea-carotid-2023`) | **target**, in-vivo, int16, 31.25 MHz, L11-5v | the clinical case |
| PICMUS `contrast_speckle` | **verification oracle**, phantom, float32, 20.832 MHz, L11-4v | anechoic cysts at known positions make a delay-sign error visible |

PICMUS is not a target. It exists because a wrong delay sign produces a visible smear
on a phantom with known cysts, which a contrast-loss metric on in-vivo tissue hides.

---

## D2. Dataset properties that drive the design

### D2.1 `tue-carotid` (target)

| Property | Value | Note |
| --- | --- | --- |
| `n_el` | 128 | |
| Samples delivered | 2,176 | 69.632 µs = 53.6 mm one-way |
| Fabric slice | **1,792** | §D7 |
| `f_s` | 31.25 MHz | |
| `f_c` | 7.8125 MHz | exactly `f_s / 4` |
| `c` | 1540 m/s | |
| Transmit events | **149** = 128 focused @ 19.712 mm + 21 plane wave (0°, ±1.8° … ±18°) | `focus_distances` is the discriminator |
| Frames | 150 | |

**The 149-transmit trap.** The focused rows do not obey `z·cosθ + x·sinθ`. Any code
that treats `raw_data[frame]` as a plane-wave cube beamforms 128 focused transmits with
a law that does not apply to them — a wrong image, not a slightly wrong one. The
filter is mandatory, and it is in `host/dataset.py::open_zea(tx="auto")`.

### D2.2 PICMUS (oracle)

| Property | Value |
| --- | --- |
| `raw_data` | `(1, 75, 3328, 128, 1)` float32 |
| `f_s` / `f_c` / `c` | 20.832 MHz / 5.208 MHz / 1540 m/s |
| Probe | L11-4v, 0.300 mm pitch, x ∈ ±19.05 mm |
| Angles | 75, ±0.279 rad = ±16.0° |
| `t0_delays` | `(75, 128)`, 0 … 6.819 µs |
| `initial_times` | `(75,)`, 0 … 3.410 µs |
| Cysts (measured, −6 dB radius) | (x, z) = (+0.40, 15.20) mm r 2.40; (+0.50, 42.90) mm r 2.42 |
| Compression | Blosc filter 32001 → needs `hdf5plugin` |

**The deep cyst is at 42.9 mm, outside the 5–35 mm ROI.** A 5–35 mm frame is therefore
not evidence about it, and parity for it is measured on a separate 35–49 mm slab.

### D2.3 The time base — measured, and counter-intuitive

`t0_delays[a,e] = initial_times[a] + x_e·sin(θ_a)/c` holds on PICMUS to 0.43 ps, and
`initial_times[a] = (L/2)|sin θ_a|/c` to 0.14 ps. That identity is **ambiguous**: it is
equally consistent with an arrival time and with a compensation delay. The RF decides
it. Three-way test, all 75 PICMUS angles, two cysts, F# = 1.5, Hann:

| `delay_offset[a]` | mean envelope | cyst 0 gCNR / contrast | cyst 1 gCNR / contrast |
| --- | --- | --- | --- |
| **0 (adopted)** | **1.00** | **0.983 / −30.7 dB** | **0.975 / −28.9 dB** |
| `+initial_times` | 0.038 | 0.355 / −1.6 dB | 0.283 / −2.2 dB |
| `−initial_times` | 0.033 | 0.427 / +3.9 dB | 0.310 / −1.9 dB |

**Sample 0 is the wavefront crossing z = 0**, not the TX trigger. `initial_times` is
the non-negative element firing offset, already removed by the vendor. Adding it
double-counts, shifting every angle by up to 3.41 µs = 71 samples = 2.6 mm, and the
coherent envelope collapses 26×.

On in-vivo carotid the same law holds after removing a **per-angle constant** of
−0.64 … +3.18 µs (residual 0.69 ps = 0.0004 sample). That constant is a leading-edge
reference; it is constant across the array, so it only shifts that angle in depth — up
to 3.8 µs (2.9 mm) between +18° and −18°, which would smear the compound. **It is not
applied.**

**Design consequence:** `tx_delay_offset` in the fabric is *not* `initial_times`. It is
a per-angle transmit-flight constant (referenced to `x_c`). The **ring window start**
`base` is a different quantity, derived per row from the active-tap extremes; it is
governed by the two-sided monotonic watermark
`floor(row_max[z]) + 1 <= write_k <= floor(row_min[z]) + 511` (D7, Step 2). Conflating
any two of these is the most expensive available mistake, and it is the one thing a
reviewer should check twice.

### D2.4 Memory order

`(n_ax, n_el)` is **sample-major**: `n_ax` outer/slow, `n_el` inner/contiguous. One
depth slice is 128 contiguous int16 = **256 B = 32 × 64-bit beats = two 16-beat AXI3
bursts** (AXI3 caps a burst at 16 beats). A depth row therefore arrives as two bursts,
never crosses a 4 KB boundary, and no transpose is needed in fabric.

The opposite assumption ("one A-line contiguous") puts a 128-stride scatter on every
beat. This is a design constraint, not a style choice — it is why the DMA engine can be
16 beats and done.

---

## D3. Platform

Device `5CSEMA4U23C6`, FBGA-672, Cyclone V SE **A4** — not the A6 of the DE10-Nano.

| Resource | Value |
| --- | --- |
| Logic elements | 40,000 LE |
| Adaptive logic modules | 15,880 ALM |
| Registers (flip-flops) | **60,376 FF** (Quartus `5CSEMA4U23C6`; not 63 k) |
| M10K | 270 × 10,240 bit = **2,764,800 bit** (337.5 KiB) |
| DSP | 84 blocks × 2 multipliers = **168 multipliers** of 18×18 |
| DDR3 | 1 GiB, 2 × ISSI IS43TR16256A (512 MB each), 32-bit, 400 MHz target |

### D3.1 Bridges — and a constraint people assume wrongly

The MPFE exposes **ten command ports**; the FPGA owns ports 0–5, and each AXI port
consumes a read/write **pair**, so **at most three AXI F2S ports exist**
(TRM ch.11 p.12-11 Table 12-4; p.12-30 Table 12-18).

`F2S` is **FPGA-to-SDRAM**, a port into the SDRAM controller — *not* FPGA-to-HPS, and
not into the Cortex-A9 complex. **No cache coherency, no AXI4 features**: AXI3, max
16-beat bursts, no QoS.

Data width is a Platform Designer setting (32/64/128/256 bit, p.12-29). **The 3 ×
64-bit choice is an architecture decision, not a silicon constraint.** At 111.7 MB/s of
a ~480 MB/s budget the headroom is 4×, so 64-bit is defensible. **Resolved 2026-12-06:**
ADR-0002 Amendment 5 argues it against 128-bit and 32-bit with burst counts, the
SDRAM-controller ceiling and the ring packing cost. **[D16.8 resolved]**

### D3.2 Address map

| Region | Base | Size | Citation |
| --- | --- | --- | --- |
| DDR3 (ARM view) | `0x00000000` | 1 GiB | `socfpga_cyclone5_de0_nano_soc.dts` `memory@0` |
| FPGA slaves (**not** DDR3) | `0xC0000000` | 960 MB | TRM p.2-17 Table 2-2 |
| Lightweight FPGA slaves (CSR) | `0xFF200000` | 2 MB | TRM p.2-17 Table 2-2 |
| OCRAM (Core 1) | `0xFFFF0000` | 64 KiB | TRM ch.13 p.13-4 Table 13-1 |
| GIC distributor | `0xFFFED000` | 4 KiB | TRM p.10-72 Table 10-16 |
| GIC CPU interface | `0xFFFEC100` | 256 B | TRM p.10-72 Table 10-16 |
| EMAC1 (board's PHY) | `0xFF702000` | 8 KiB | TRM p.2-18 |

`0xC0000000` vs `0x00000000` is a 3 GiB error if confused. The DE0-Nano-SoC wires
**EMAC1** (KSZ9031RN, RGMII), not EMAC0.

### D3.3 Interrupts

`f2h_irq0[0]` → GIC 72 (SPI 40) → CPU1; `f2h_irq0[1]` → GIC 73 (SPI 41) → CPU0.
GIC ID = 32 + SPI number. Source register is **W1C**, GIC line is **level-sensitive**:
software drops the line by writing 1 to the source bit. An edge-triggered configuration
loses every frame that completes inside a handler.

### D3.4 Clock plan

There is **no external 100 MHz fabric clock on this board**. `E20`/`D20` are
`HPS_CLK1`/`HPS_CLK2`, dedicated HPS pins that the fitter rejects as fabric I/O. The
100 MHz domain therefore *must* be an ALTPLL output from a 50 MHz oscillator — which
is why the clock plan is single-domain and why the SDC derives rather than creates it.

Three 50 MHz pins exist (`V11` bank 3B, `Y13` 4A, `E11` 8A); `FPGA_CLK3_50` shares its
source with `FPGA_CLK1_50`, so plan for **two independent 50 MHz nets**, one routed to
two pins.

---

## D4. Geometry

| Property | Value | Derivation |
| --- | --- | --- |
| Lateral positions | 256 | one A-line per grid column |
| Depth samples | 768 | |
| Depth span | 5 → 35 mm | clinical ROI |
| `dz` | 30 mm / 768 = **39.0625 µm** | |
| `λ` at 7.8125 MHz | 1540 / 7.8125e6 = **197.12 µm** | |
| `λ/4` | **49.28 µm** | |
| Margin | 39.06 vs 49.28 → **1.26×** | dz = λ/5.05 |
| `dz ≤ λ/4` holds up to | 1540/(4 × 39.0625e-6) = **9.86 MHz** | |

The `λ/4` bound does double duty. The final-angle Hilbert runs on the **compounded
image**, not per channel, so the image must be oversampled relative to the carrier or
the analytic signal aliases. Measured on PICMUS (`analytic="image"` vs `"channel"`): at
`dz = 0.05 mm` (λ/6) the two agree within 1 dB of cyst contrast; at `dz = 0.2 mm`
(1.5 samples/λ) the deep-cyst gCNR falls **0.95 → 0.60**. At 39.06 µm the fabric is at
λ/5.05 — on the safe side, but this is a real constraint, not slack.

The ROI stops at 35 mm because that is the clinical limit of the L11-5v at 31.25 MHz in
this budget, not because of a resource limit.

---

## D5. Delay law

For element `e` at `x_e`, pixel `(x_p, z)`, angle `θ_a`, array centre `x_c`:

```
tau_rx(a,e,z) = sqrt((x_p − x_e)² + z²) / c
tau_tx(a,z)   = (z·cos θ_a + (x_p − x_c)·sin θ_a) / c
delay(a,e,z)  = tau_rx + tau_tx − tx_delay_offset[a]
```

Sanity check: at θ = 0, `x_p = x_e = x_c`, this is `2z/c`.

**A correction in the record**: an earlier revision had `(z + sqrt(...))/c` in
`tau_rx`, which double-counts the axial path by 50 % at broadside (it gives `3z/c`).
The transmit leg belongs only in `tau_tx`. Found by comparing against the PICMUS header
model, not by inspection.

**Sign**: positive θ travels toward **+x**. Verified twice — PICMUS (2.8× median
amplitude ratio, cysts vanish under the negation) and in-vivo carotid (`+x` sharpness
0.191 vs `−x` 0.014, and `−x` clips 11.25 % of taps).

**`tx_delay_offset`** is one signed integer per angle, loaded from a register block, not
recomputed per pixel. It subtracts the common transmit flight time of the depth slab so
the 512-sample ring window covers the slab's delay span at every angle. Without it the
window start moves by ~8 µs from −16° to +16° — half the ring.

---

## D6. Record length — why 1,792 and not 1,536

The record must cover the **worst delay**, not the ROI depth. At `z = 35 mm` with
dynamic receive F# = 1.5, the aperture half-width is `35/(2·1.5) = 11.667 mm`, so the
worst case is the +x corner:

```
rx = sqrt(11.667² + 35²)                       = 36.894 mm
tx = 35·cos 16° + 19.05·sin 16°  (x_p = 19.05) = 38.896 mm
                                                 ---------
total                                            75.790 mm
  → 75.790e-3 × 31.25e6 / 1540 = 1,538.0 samples = 49.21 µs
```

| Slice | Time | One-way depth | Margin over 1,538 | Verdict |
| --- | --- | --- | --- | --- |
| 1,536 | 49.15 µs | 37.85 mm | **−0.13 %** | **2 samples short** |
| 1,664 | 53.25 µs | 41.01 mm | **+8.19 %** (1.2 % with `initial_times`) | minimum viable |
| **1,792** | **57.344 µs** | **44.155 mm** | **+16.51 %** | **chosen** |

Both fit inside the delivered 2,176-sample record. The ring is unaffected (512 samples
per channel per angle regardless); only the `F2S_0` burst count changes: 448 KiB per
angle instead of 384 KiB.

The +11.5 % margin is what gives the 5–35 mm ROI its 9.155 mm tail, which is what makes
the 512-sample ring window fit (§D7.2). Shortening the slice to 1,664 would shrink that
tail and force a smaller slab — a coupling worth checking before anyone "saves
bandwidth" by reverting to 1,536.

---

## D7. The RF ring

### D7.1 Storage arithmetic

Full int16 RF, **not truncated, not duplicated**.

| Quantity | Value | Derivation |
| --- | --- | --- |
| Ring per channel | 512 samples (256 even + 256 odd), int16 | |
| Channels per lane | 8 (16 lanes × 8 = 128) | |
| Per-lane storage | 512 × 8 × 16 = **65,536 bit** | |
| Per-lane M10K | 4 Even + 4 Odd in **2048 × 4** mode | 4 blocks side-by-side = 16-bit word × 2048 words |
| Total | 16 × 8 = **128 M10K** of 270 | |
| Useful bits | 128 × 8,192 = 1,048,576 = **128 KiB** of RF | |
| Bit efficiency | 1,048,576 / 1,310,720 = **80 %** | the aspect ratio is what gives 16 lanes parallel access |

**Odd/Even means interleaving, not duplication.** Even-indexed samples live in the Even
blocks, odd in the Odd, so an interpolation pair `(n, n+1)` is always served by two
different banks and the write port never contends with the DAS read port. Storage is 1×.

An earlier revision claimed "10 bit/sample" and "12 bit needs 154 blocks"; both assumed
duplication and both were wrong.

### D7.2 Window size and the depth slab

**512 ring samples cover 512 *delay* samples, not 512 output depths.**

| `f_s` | samples per output row | 128-row slab | 192-row slab |
| --- | --- | --- | --- |
| 20.832 MHz (PICMUS) | 1.057 | 298.0 / 510 | 431.0 / 510 |
| 31.25 MHz, ±16° synthetic | 1.585 | **447.6 / 510** | **547.3 / 510 — overflows** |
| 31.25 MHz, ±18° synthetic | 1.585 | **472.3 / 510** | **571.4 / 510 — overflows** |
| 31.25 MHz, ±18° real in-vivo delays | 1.585 | **450.0 / 510** | **549.6 / 510 — overflows** |
| 31.25 MHz, ±21° (locked bound) | 1.585 | **508.7 / 510** | **606.9 / 510 — overflows** |

`samples per output row = 2·dz·f_s/c = 2 × 39.0625e-6 × 31.25e6 / 1540 = 1.585`.

So the slab is **128 rows**, and at 31.25 MHz it is the **tilt**, not the depth, that
uses the budget: at any fixed row the spread over all pixels and all angles is
**250.6 samples**, and the 128-row depth progression adds **~203** (128 × 1.585).
250.6 + 203 ≈ 450 ✓.

Why 510 and not 511: the interpolator needs `(tap, tap+1)`, and 511 would require
`even[256]`, which does not exist. Hence `0 ≤ tap − base ≤ 510` for every **active**
tap.

**Masked lanes need no address masking.** The ring is circular, so an out-of-window
address wraps to valid data and the apodisation weight (identically zero outside the
aperture) kills the contribution. Only *active* taps must be inside the window.

**[RESOLVED D16.3]** The four 31.25 MHz figures are different quantities and all correct
(synthetic ±16° 447.6, synthetic ±18° 472.3, recorded ±18° 450.0, locked ±21° bound
508.7); see the table above. Quoting one number for all of them was the defect.

---

## D8. Fixed-point contract (ratified)

Ratified 2026-11-18 against `ref_fp64`, re-verified on in-vivo data 2026-11-19.
Exact integer formulas are in `CODE_REVIEW.md` §C3.

Three principles, each forced by a measurement:

1. **Geometry in RF samples at 1/64**, not millimetres. A Q8.8 millimetre coordinate
   (3.9 µm LSB) resolves only 0.05 sample at 20.8 MHz and 0.12 at 31.25 MHz — a 4–10°
   carrier phase error that caps the RF match near 30 dB. In samples, `1 LSB =
   1/64 sample` at any `f_s`, and range→sample becomes a reinterpretation instead of a
   multiply by `f_s/c`.
2. **Every quantisation rounds to nearest.** Truncation is one adder cheaper and costs
   ~5 dB (42.6 → 47.4 dB measured). Reason: the 2-tap interpolator's gain depends on the
   fractional delay (3.01 dB across half a sample at `f_s/4`), so a −½ LSB *bias*
   becomes a **brightness** error, not a harmless range shift.
3. **Downstream stages add integer headroom instead of shifting**, until one deliberate
   Q26.6 → Q28.4 radix step.

| Signal | Width | Format | Range / worst case | Why this width |
| --- | --- | --- | --- | --- |
| `rf_s` | 16 | Q15.0 | ±32,767 | int16 sample, 12-bit ADC left-justified |
| `x` (lateral) | 16 | **Q9.6 signed** | ±511.98 samples | ±19.05 mm = 386.4 samples |
| `z` (depth) | 16 | **UQ10.6 unsigned** | 0 … 1,023.98 samples | 44.155 mm = 896.0; *signed* 16-bit stops at ±512 |
| `dx` | **17** | **Q10.6 signed** | ±1,023.98 samples | one coordinate; 773 is a *span* |
| `\|dx\|` | **16** | **UQ10.6 unsigned** | 0 … 773.03 samples | 38.1 mm aperture at 31.25 MHz |
| `r² = dx² + z²` | 33 | **UQ21.12** | < 2³³ | see D8.1 |
| `r` | 17 | **UQ11.6** | < 2¹⁷ | 17-stage restoring sqrt; reaches 1,183.45 at the record corner |
| `cosθ`, `sinθ` | 24 | **Q2.21** | ±1.0 | Q1.15 is 3.05e-5 ⇒ 0.0305 sample at 1,000 samples |
| `tx` | 18 | **Q11.6 signed** | ±1,024 samples | `z·cosθ + (x_p−x_c)·sinθ`, once per **pixel** |
| `s` (index) | 18 | **UQ12.6** | 0 … 4,095.98 | integer tap + 64-step fraction |
| `frac` | 16 | Q1.15 | < 1.0 | interpolation weight (`frac << 9`) |
| `rf_i` | **19** | **Q15.3 signed** | ±32,768, LSB 1/8 | 2-tap linear; 19 bits keep `rf_i·apod` in `18×19` mode |
| `apod` | 16 | Q1.15 | 0 … 1.0 | 64-entry Hann LUT × row z-gain |
| `z_gain` | 16 | Q1.15 | 0.0256 … 0.18 | row-rate aperture normaliser, Σ`apod` = 1 |
| `das_acc` | 32 | **Q26.6** | ±2²² (23 int bits) | 128-channel sum, 2 bits headroom |
| `angle_acc` | 32 | **Q28.4** | ±2²⁵·³ (5 angles) | compounded sum, radix 6→4 |
| `hilb_q` | 32 | Q28.4 | ±2²⁵·³ | 15 taps × Q1.15, `>>15`, int64 accumulator |
| `env_pre` | 18 | signed, **clamped** | −131,072 … +131,071 | CSR barrel shift, then the 18×18 DSP |
| `env_pow` | **36** | **unsigned [35:0]** | ≤ 2³⁵ | `I² + Q²` |
| `env_mag` | **18** | **unsigned [17:0]** | < 2¹⁸ | `sqrt(env_pow)`, shared sqrt core |
| `pixel` | 8 | unsigned, **0.235 dB/LSB** | 0 … 255 | 60.16 dB clinical range |

### D8.1 The sqrt bound — **[RESOLVED 2026-11-19]**

The original text mixed two bases. Both are real, and the documents now say which:

* **ROI grid** (what the datapath processes): `z <= 710.23` samples (35 mm) and
  `r <= 1,049.85` samples at the array-edge corner.
* **Full record** (what the ring can address): `z = 896` samples (44.15 mm) and
  `r = 1,183.45` samples. Check: `773² + 896² = 1,400,345 → sqrt = 1,183.36` (the
  rounded 1,183.45 is the Q6 port value 75,741/64).

No functional consequence — 17 bits covers 1,183 as easily as 1,049 (2¹⁷ = 131,072)
and 33 bits covers 5.736e9. The prose now states both, with the base labelled, and
`ref_fixed` asserts the radicand against 33 bits and the root against 17.

`dx = 773` is the **aperture span** (`38.1e-3 × 31.25e6/1540`), not one signed
coordinate (386.4). That distinction is what exposed a real model bug — see
`CODE_REVIEW.md` §C16.3.

### D8.2 Why Q2.21 steering coefficients

1 LSB of Q1.15 is 3.05e-5 ⇒ **0.0305 samples** of delay at 1,000 samples, twice the
1/64-sample lattice. It appeared in measurement as a −0.011 sample range bias that
dragged the image down. Q2.21 gives 1.19e-4 samples. The two multiplies are per *pixel*,
so the extra width costs two DSP blocks total, not two per lane.

### D8.3 Why Q26.6 → Q28.4

128 channels of Q15.3 × Q1.15 into int32: Q26.6 leaves 23 integer bits, 2 bits of
headroom over the measured peak. Compounding 5 angles steps the radix down 2 bits
(`das_acc >> 2`), buying 2 bits of headroom for 2 LSB of quantisation noise. Both
accumulators are int32 — no int64, no float anywhere in the datapath.

---

## D9. Pipeline and microarchitecture

| # | Stage | Depth (cycles) | Notes |
| --- | --- | --- | --- |
| 1 | `F2S_0` burst read → ring write | — | 16-beat AXI3, one 256 B depth row each |
| 2 | Ring Odd/Even write | 2 | interleaved banks, no read/write contention |
| 3 | Delay generation (`sqrt` + `tx_delay_offset`) | 17 (+1 rounding) | one lane per clock |
| 4 | Ring read + 2-tap interpolation | 3 | index, index+1, Q1.15 weight |
| 5 | Apodisation | 1 | Q1.15 window × row z-gain |
| 6 | Per-angle DAS accumulate | 1 | 128 channels, int32 Q26.6 |
| 7 | `F2S_1` read-modify-write | ~40 | `BVALID` barrier after each write |
| 8 | **Final angle only**: 15-tap Hilbert | 15 | 16-row × 256-col × 32-bit line buffer |
| 9 | Envelope `sqrt(I²+Q²)` | 17 | CSR gain shift, shared sqrt core |
| 10 | `log2` LUT → uint8 | 2 | 0.235 dB/LSB, CSR-selectable |
| 11 | `F2S_2` pixel write | — | 192 KiB per compounded frame |

Angles 1…K−1 stop at stage 7. The Hilbert, envelope and `log2` run **once per frame on
the final angle** through a 16-row × 256-column × 32-bit circular line buffer
(131,072 bit ≈ 13 data M10K, ~16 with banking). Running them per angle would multiply
the post-DAS cost by N_pw and write 15× more pixels.

### D9.1 The Hilbert `I`/`Q` alignment trap

The 15-tap FIR is **centred**: `Q[n] = Σ_j h[j]·x[n − (j−7)]`, so output row `n` needs
rows `n−7 … n+7`. The line buffer supplies the seven **future** rows. Therefore
`I[n] = x[n]` and `Q[n] = H(x)[n]` describe the **same instant**, and only the output
stream lags by 7 rows.

Delaying `I` by the group delay as well — the intuitive "causal FIR" model — mixes
quadratures seven samples apart and costs **6 dB** (41 → 48 dB when fixed). This is in
the record as an amendment precisely because it is the natural thing to get wrong.

### D9.2 Tap design

15 taps, Type-III (antisymmetric, zero at DC and Nyquist) ⇒ only offsets ±1, ±3, ±5, ±7
carry energy: 8 non-zero taps, 4 unique magnitudes.

Truncating the ideal `2/(πn)` series and windowing it leaves ±3 dB of passband ripple at
15 taps, which appears as envelope modulation. Instead the four magnitudes are fitted by
least squares so `2·Σ g_k sin(ωk) = 1` — unit gain **and** exactly −90° — across
`[0.14, 0.36] f_s` (a 4-parameter linear system). Flat to ±0.01 dB, covering the 60–70 %
fractional bandwidth of both probes around `f_c = f_s/4`. The analytic gain at band
centre is then forced to exactly `2¹⁵` in integers via `t₁ = 2¹⁴ + t₃ − t₅ + t₇`, which
keeps the tap set perfectly antisymmetric (a ±1 nudge on one side would not) and moves
the LS optimum by 2 LSB in 20,000.

Check at ω = π/2: `2(h₁ − h₃ + h₅ − h₇) = 2·2¹⁴ = 2¹⁵` ⇒ gain exactly 1.

### D9.3 Why the sqrt must be pipelined, and why it must not use a DSP

The per-pixel `sqrt` is on the critical path of every lane and must produce one result
per clock with no stalls, which rules out any multi-cycle or iterative shared unit.
It is implemented as a 17-stage radix-2 **restoring** recurrence (not sign-only
non-restoring: `dx²+z²` is not normalised, and a sign-only digit selection miscounts on
leading zero pairs — the near field is full of them). Restore costs one 2:1 mux on the
remainder register and **zero DSP blocks**.

Rounding to nearest is free: after the last stage the remainder is exactly `x − r²`, so
`rem > r` is the round-up test. A multiplier for `r·r` would be one DSP block per lane
for nothing.

---

## D10. Resource budget

### D10.1 DSP — **[RESOLVED 2026-11-19]**

Each lane performs **one channel contribution per clock**, with **5 multiplies**:
`dx²`, `|dx|·2F#`, the per-row reciprocal `·1/z`, interpolation `frac·Δ`, and
`rf_i·row_apod`. In Cyclone V `18×18`/`18×19` mode (two multipliers per block) that is
**2.5 blocks per lane**, so 16 lanes are **40 of 84 blocks**. The stale `d·fs/c` term
is gone, `row_apod` is precomputed per row (−8 blocks) and `rf_i` is 19-bit Q15.3
(+8 blocks avoided versus Q15.4).

The two shared `tx` multiplies are `18×25` (one block each), the Hilbert is 4 and the
envelope is 1, so the datapath totals **47 of 84** and leaves **37**.

**The budget closes.** The earlier "15 angles / 30 FPS does not fit" alarm is withdrawn:
it assumed a fixed 15-angle CPWC, which is not the baseline.

### D10.2 M10K

| Use | Blocks |
| --- | --- |
| RF ring | 128 |
| Hilbert line buffer | ~16 |
| **Remaining** | **126 of 270** |

### D10.3 **[RESOLVED 2026-11-19]** "One output sample per lane per clock"

The sentence was wrong and is replaced everywhere (AGENTS #4, ADR-0002 Decision 2,
`cpcw-datapath.md`). The only reading consistent with the DSP count and the throughput
is: **16 parallel lanes, one channel contribution per lane per clock (8 channels per
lane); all 16 lanes collaborate on one shared pixel over 8 clocks through a 16-to-1
tree, emitting 1 beamformed pixel every 8 clocks** (`12.5 Mpix/s → 15.73 ms/angle`).
Reading A — a full 128-channel-weighted pixel per lane per clock — would need
`5 × 8 = 40` multipliers per lane, 640 in total, **320 DSP blocks**. It does not fit.
The 4 Even blocks in 2048×4 mode deliver one (channel, sample) pair per clock, which is
the same conclusion from the memory side.

`sqrt_pipe` is `LATENCY = ROOT_BITS + 1 = 18` clocks, `LAG = 17`; the earlier "17-stage"
wording described only the recurrence.

### D10.4 The five-multiplier list — **[RESOLVED 2026-11-19]**

The stale `d·fs/c` term is gone from AGENTS, ADR-0002 and `cpcw-datapath.md`: the
ratified geometry is **in samples**, so range→sample is a reinterpretation. The honest
list is `dx²`, `|dx|·2F#`, `·(1/z)` (per-row reciprocal, pre-shifted to keep the
multiply 18×18), `frac·Δ`, `rf_i·row_apod`, with the row table and the `z` constant
computed once per row rather than per lane. The count of 5 holds, and the DSP modes are
tabulated in `cpcw-datapath.md` and ADR-0002 Amendment 3.

### D10.5 **[GAP D16.5]** No ALM / register budget

DSP and M10K are budgeted to the block; logic is not budgeted yet, and only
`blink_top` has ever been fitted. The device's hard register count is **60,376 FF**
(Quartus `5CSEMA4U23C6`), not the 63 k implied by `15,880 × 4`.

My order-of-magnitude count:

* `sqrt_pipe` stage = radicand (2×17 = 34 bit) + remainder (17+3 = 20) + root (17) +
  valid (1) = **72 bits/stage** × 17 stages = 1,224 registers, + ~37 output registers
  ⇒ **≈1.26 k registers per instance**.
* 16 lanes ⇒ **≈20 k registers** for the square roots alone, before interpolators,
  apodisation, accumulators and ring addressing.
* Against **60,376 FF** that is **~33 %**.

So the sqrt pipes alone are a third of the register file. Plausible, **unverified**, and
the most likely place for the first real fit to fail — which is exactly why the Step-3
skeleton fit (plan item 3.5) is a gate with `<= 60,376` FFs.

### D10.6 Timing (only `blink_top` is fitted)

Quartus 25.1std, `5CSEMA4U23C6`:

| Metric | Value |
| --- | --- |
| Errors / warnings | 0 / 14 (all explained) |
| ALM / registers / PLL / M10K / DSP | 16 / 40 / 1 of 5 / 0 / 0 |
| **WNS @ 100 MHz** | **+7.623 ns** (10.000 ns period ⇒ 2.377 ns critical path) |
| **TNS** | 0 |
| **WHS** | **+0.396 ns** |
| **THS** | 0 |
| 50 MHz domain | +16.735 ns setup / +1.882 ns hold |

This validates the clock plan and the constraints. It says **nothing** about the
datapath.

---

## D11. Throughput

Per angle: `256 × 768 × 128 = 25,165,824` sample-channels = **25.17 M**.

At 16 lanes × 100 MHz = **1.6 G sample-channels/s** ⇒ `25.17e6 / 1.6e9 = 15.73 ms/angle`:

| N_pw | Time | FPS |
| --- | --- | --- |
| 1 | 15.73 ms | **63.6** |
| 3 | 47.19 ms | **21.2** |
| 5 | 78.64 ms | **12.7** |

The frame rate is derived from lane count and clock, never typed in. That is the point
of the `N_pw` CSR field: the budget is a short table, not a single cliff.

---

## D12. Memory traffic and the accumulator

### D12.1 F2S traffic at 5 angles / 12.72 FPS

Unit arithmetic (KiB = 1,024 B, MB = 10⁶ B), so the table is re-derivable:

* one angle of RF at n_ax = 1,792: `128 × 1,792 × 2 = 458,752 B = 448 KiB`
* one int32 accumulator frame: `256 × 768 × 4 = 786,432 B = 768 KiB`
* one uint8 pixel frame: `256 × 768 = 196,608 B = 192 KiB`

| Port | Transfers/frame | Bytes/frame | MB/s |
| --- | --- | --- | --- |
| `F2S_0` RF read | 5 × 458,752 | 2,293,760 | 29.2 |
| `F2S_1` accumulator reads | 4 × 786,432 | 3,145,728 | 40.0 |
| `F2S_2` accumulator writes + pixels | 4 × 786,432 + 196,608 | 3,342,336 | 42.5 |
| **Total** | | **8,781,824** | **111.67** |

**Four** accumulator writes, not five: angles 1…4 write int32; the final angle runs the
on-chip Hilbert and writes uint8 pixels. The compounded frame is finished by that write,
so the per-angle Hilbert costs no extra accumulator pass.

`8,781,824 × 12.72 = 111.67 MB/s` = **~23 % of one port's ~480 MB/s sustainable**,
~14 % of a 64-bit port's 800 MB/s peak (100 MHz × 8 B).

A tenth accumulator pass (the initial write of angle 0, if not merged into the first
read-modify-write) adds ~10 MB/s; the conclusion does not change.

**[RESOLVED D16.6]** ADR-0002 and the datapath doc both say **111.67 MB/s, ~23 %**, at
the derived 12.72 FPS. The old ~105 MB/s / 22 % used 12.4 FPS, a 2 % host-ingest
allowance that no longer exists.

### D12.2 Why accumulation lives in SDRAM, and the barrier

The compounded accumulator is `256 × 768 × 4 B = 786,432 B = 6.29 Mbit` against a
**2.76 Mbit total M10K budget**. It cannot be on chip with the ring. Compounding is
therefore a per-angle read-modify-write through `F2S_1`/`F2S_2`, and the **`BVALID`
barrier** is mandatory: the next angle's accumulator access is not issued until the
final `BRESP` of the previous write returns. `WLAST` is **not** a completion point — the
write response may still be in flight and the next angle could read stale data.

A fabric column tile (16 columns × 768 depths × int32 = 49 KB ≈ 39 M10K) would remove it
at high N_pw. Deferred; no current mode needs it.

**[RESOLVED D16.7]** `F2S_2` carries two streams, and the ordering is now specified in
ADR-0003 §5 and `cpcw-datapath.md`: the engine drains at every stream switch; angle
*a+1* issues no `F2S_1` read before every `ACC_POOL` write of angle *a* has returned its
final `BRESP`; the final angle issues no pixel write before its last `F2S_1` `RLAST`;
and `FRAME_DONE` asserts only after the final pixel `BVALID`. Two burst lengths on one
port is then a scheduling rule, not a hazard.

---

## D13. Software architecture (design-level only)

Implementation detail is in `CODE_REVIEW.md` §C9–C12.

| Core | OS | Owns |
| --- | --- | --- |
| Core 0 | Linux | probe, ingest, display, storage, **GIC configuration** |
| Core 1 | FreeRTOS in **64 KiB OCRAM at `0xFFFF0000`** | wall-motion tracking (skeleton) |

Design decisions that are load-bearing:

* **Core 1 boots from a U-Boot `WFE` loop at `0xFFFF0000`.** Linux never writes
  `cpu1startaddr` — Linux owns the OCRAM mapping and may park or reset CPU1.
* **Core 0 owns the GIC distributor; Core 1 never writes `ICDDCR`.** Two writers to
  `ICDDCR`/`ISENABLER` is a race with no arbitration.
* **No coherency between fabric and CPUs.** Pools are `no-map`, write-combining in
  kernel and user space, non-cacheable on Core 1. No side ever holds a dirty line, so
  there is no `dma_sync_*()` anywhere — by construction.
* **Host ingest is MTU-1500 UDP**, 32 B header + 1,440 B payload = 319 datagrams per
  1,792-sample angle. No jumbo frames: they need a non-default MTU end to end and break
  behind any switch.
* **The wire format is `us::RfPktHdr` in the receiver**, not a separate specification —
  the thing that lands on Core 0 *is* the contract, and the host mirrors it byte for
  byte with a compile-time cross-check.
* **Rate is flat across N_pw**: `319 × 5 × 12.72 = 20.3 k/s` and `319 × 63.6 = 20.3 k/s`
  — frame rate and angle count trade off exactly, so the receiver budget does not move.

---

## D14. Decisions and rejected options

### From ADR-0002

| Rejected | Why |
| --- | --- |
| `oslo-cardiac` phased-array dataset | sector steering needs per-element delays plus scan conversion; not the clinical target |
| float32 anywhere in fabric | 168 multipliers cannot absorb it; Q formats are reproducible in `ref_fixed` |
| int32 accumulator in M10K | 6.29 Mbit required vs 2.76 Mbit total, before the ring |
| `WLAST` as the inter-angle barrier | the write response may still be in flight; next angle reads stale data |
| one F2S port for all three roles | RF read would serialise behind the accumulator RMW |
| truncating the ring to 10 bit | unnecessary — int16 interleaved fits in 128 M10K |
| duplicating samples in Odd/Even | doubles storage for no benefit |
| Hilbert on every angle | multiplies post-DAS cost by N_pw and writes 15× more pixels |
| edge-triggered `f2h_irq0` | W1C source; an edge loses frames that complete inside a handler |
| Linux `cpu1startaddr` to boot Core 1 | Linux may park or reset CPU1; U-Boot `WFE` is deterministic |
| Core 1 programming the GIC | two writers to `ICDDCR`/`ISENABLER`, no arbitration |
| jumbo frames | non-default MTU end to end; breaks behind any switch |
| SoC EDS `bsp-editor` | discontinued; handoff is Platform Designer → U-Boot → Debian toolchains |

### From ADR-0003

| Rejected | Why |
| --- | --- |
| keep `n_ax = 1,536` in software | 2 samples short at the worst corner; the skew is silent |
| derive the RF arena from `N_pw` at run time | mmap window and pool offsets are compile-time ABI |
| one `/dev` node per pool | three minors, three permission problems; the offset selector already disambiguates |
| CSR block in the heavy HPS-to-FPGA window | the lightweight bridge is the control region |
| sequence-number-only reassembly | cannot distinguish a drop from a duplicate |
| 1,472 B payload with a zero-size header | no room for `frame_seq`/`angle`; a loss loses the angle's identity |
| native-endian header | the emulator may be any host; network order is the only portable choice |
| 2 MiB mmap window | 5 angles are 2,240 KiB; 2 MiB silently truncates to four |
| `0x200000` accumulator selector with a 4 MiB window | aliases the RF window under the driver's mask |
| Q1.15 `cosθ`/`sinθ` in the CSR | 1 LSB is 0.03 samples at 1,000; the fabric derives Q2.21 from θ |

---

## D15. Repository state at hand-off

`main` now contains both branches plus Step 2:

```
main   feat/sw-sync-and-cross + feat/rtl-sqrt-pipe merged (--no-ff)
       Step 1  884f1b6 / 7ba0110   UAPI 4 MiB, sqrt_pipe generics, 1,792 everywhere
       Step 2  Q2.21 ANGLE_COS_SIN, circular ring, 19-bit rf_i, [0.14, 0.43] Hilbert
```

`feat/rtl-sqrt-pipe` renames the generics (`ROOT_BITS`, `RADICAND_BITS`,
`ROUND_TO_NEAREST`), corrects the envelope instance to 36→18, adds a real testbench,
and documents why restoring beats sign-only non-restoring.

`feat/sw-sync-and-cross` adds ADR-0003, moves `n_ax` to 1,792 everywhere
(`kPktPerAngle` 274 → 319), grows the carve-out to 8 MiB and the mmap window to 4 MiB,
adds `core1_libc.c`, and reworks `cpwc_neon.cpp` against the corrected delay law.

Step 2 changes the CSR contract (major version 2), the ring addressing and the
fixed-point widths. Nothing in Steps 3–4 (Quartus skeleton, ping-pong DDR3/U-Boot/DT
bring-up) is started.

---

## D16. Design check items

Each has the evidence and my current best resolution. **[CHECK]** = two documents
disagree; **[GAP]** = nothing covers it; **[OPEN]** = a decision is not yet made.

**D16.1 [RESOLVED] sqrt radicand vs root bounds.** See D8.1. The two numbers use different
`z`. No functional consequence; the pair is not derivable. Fix the prose to one basis.

**D16.2 [RESOLVED] "one output sample per lane per clock".** See D10.3. The only reading
consistent with 40 DSP blocks and 15.73 ms/angle is one *channel* per lane per clock.

**D16.3 [RESOLVED] ring spans 447.6 / 450.0 / 472.3 / 508.7.** Different quantities (synthetic ±16° vs recorded
±18°). Label them.

**D16.4 [RESOLVED] five-multiplier list.** See D10.4. `d·fs/c` does not exist in
the sample-domain geometry; the count of 5 survives for a different reason.

**D16.5 [RESOLVED] no ALM/register budget.** See D10.5. The fit gate measured
11,926 ALM / 21,524 FF (36 %) with all 16 sqrt pipes in place (ADR-0002 A4,
`quartus/output_files/nano_soc_us.fit.summary`), so the ~20 k-register concern was
real but not the first-fit failure.

**D16.6 [RESOLVED] 105 vs 111.67 MB/s.** See D12.1. 12.4 FPS vs 12.72 FPS. Pick one.

**D16.7 [RESOLVED] `F2S_2` dual role and ordering.** See D12.2.

**D16.8 [RESOLVED] 64-bit vs 128-bit F2S.** See D3.1. Resolved 2026-12-06 by
ADR-0002 Amendment 5: kept 64-bit; 128-bit halves the burst count (68,608 → 34,304
per 5-angle frame) but the busiest port is 0.33 % of the command ceiling and the
controller, not the port width, is the 480 MB/s limit.

**D16.9 [RESOLVED] `tx_delay_offset` / ring window generation.** The mechanism is no
longer a per-slab table: the ring is circular (`k[8:0]`, `(j+1) mod 256`) and `write_k`
advances monotonically under the two-sided per-row watermark
`floor(row_max[z]) + 1 <= write_k <= floor(row_min[z]) + 511`, derived from the same
delay engine that produces the taps. `ref_fixed` asserts it for every row of every
angle and reports zero violations on PICMUS and the recorded carotid delays; the RTL
generates `write_k` from `row_max`, so no per-angle CSR or table is involved.

**D16.10 [RESOLVED — SDRAM] accumulator placement.** The shipped path is the
per-angle SDRAM read-modify-write with the `BVALID` barrier, measured at 12.72 FPS
at 5 angles. The 39-M10K column tile is deferred, not rejected; revisit only if a
mode needs it, and then as an ADR (it changes the sequencer's order).

**D16.11 [RESOLVED — Core 1] physiological tracking placement.** The tracker is
the integer `sw/core1/wall_tracker.c`, live since 2026-11-26: 21.7 KB of OCRAM
headroom, ~2.57 ms scan against a 2.90 ms guard, 90/90 frames at N_pw 1/3/5. The
fabric alternative was not needed.

**D16.12 [ACCEPTED] 1/64-sample lattice.** Costs ~1 % rms and ~6 dB per extra
fraction bit. 1/128 would reach ~52 dB at the cost of a 35-bit radicand, 18-bit
root and 18 stages in every lane. Not needed today; a new ADR if a mode needs
more than ~47 dB.

**D16.13 [ACCEPTED] the ROI stops at 35 mm.** PICMUS's deep cyst is at 42.9 mm,
outside it. That is a clinical/budget decision (L11-5v at 31.25 MHz), not a
technical limit, and parity figures are stated with the 5–35 mm ROI.

**D16.14 [RESOLVED] ADR-0002 *Context* 1,536 samples.** The *Amendment* at the
bottom corrects it to 2,176 delivered / 1,792 sliced. A reader who stops at the Context
gets the wrong geometry — and that Context is what the `sw/` tree was built from, which
is how the 1,536/1,792 skew happened. Add an inline pointer or strike the numbers.

---

## D17. Glossary

| Term | Meaning here |
| --- | --- |
| **F2S** | FPGA-to-SDRAM. Three 64-bit AXI3 masters, *not* FPGA-to-HPS |
| **Odd/Even ring** | two M10K bank groups holding even/odd-indexed samples so an interpolation pair never comes from one bank |
| **slab** | 128 consecutive depth rows; the granularity at which the ring is refilled and `tx_delay_offset` derived |
| **`tx_delay_offset`** | per-angle, per-slab ring-window start. **Not** `initial_times` |
| **base** | record sample index at ring address 0 for a given angle and slab |
| **N_pw** | compounding depth, CSR field, ∈ {1, 3, 5} |
| **active tap** | a delay index with non-zero apodisation weight; only active taps must be inside the window |
| **gCNR** | generalised CNR, `1 − histogram overlap`, scale invariant |
| **Q26.6 / Q28.4** | per-angle / compounded accumulator radix in an int32 word |
| **ALM** | adaptive logic module (Cyclone V: 4 registers each) — *not* amplitude modulation |

---

## D18. If you only check five things

1. **D10.3** — the lane-throughput sentence contradicted the DSP budget. Now stated as
   one channel per lane per clock, one pixel per 8 clocks.
2. **D8.1** — the radicand and root bounds are computed from different depths. Now both
   are labelled (ROI 710.23 / 1,049.85, record 896 / 1,183.45).
3. **D10.5** — no ALM budget, and the sqrt pipes are ~20 k of **60,376** FFs. Still the
   Step-3 fit gate.
4. **D12.2** — `F2S_2` ordering between the last accumulator write and the pixel write.
   Now specified (ADR-0003 §5).
5. **D7.2** — the 128-row slab runs at 447.6–508.7 of 510. The ±21° bound is what fixes
   the steering limit.
