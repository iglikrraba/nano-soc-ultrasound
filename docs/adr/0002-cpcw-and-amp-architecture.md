# 0002 — CPWC datapath and AMP architecture

- **Status:** accepted
- **Date:** 2026-11-18
- **Deciders:** project owner
- **Affects:** rtl, tb, sim, quartus, sw/hps, sw/core1, docs

## Context

The target application is real-time plane-wave compounding (CPWC) on a 128-element
linear array, with physiological (wall-motion) tracking on the second Cortex-A9.
The DE0-Nano-SoC is a Cyclone V SE **A4**: 40K LE, 15,880 ALM, 270 M10K (2,764,800 bit),
84 DSP blocks (168 × 18×18 multipliers). Memory is 1 GiB DDR3 shared with the HPS.

The reference dataset is `tue-carotid` (`zeahub/zea-carotid-2023`), acquired with a
Verasonics **L11-5v**: 128 elements, **2,176 samples per channel per transmit event
delivered, sliced to 1,792 for the fabric**, `fs = 31.25 MHz`, `fc = 7.8125 MHz`
(= `fs/4`), `c = 1540 m/s`. (The original 1,536-sample figure is superseded — see
*Amendment*: it is 2 samples short, −0.13 %, at the worst corner.) At 31.25 MHz the
1,792-sample slice is 57.34 µs, i.e. 44.15 mm of round-trip depth, so the 5–35 mm ROI
sits inside it with a 9.15 mm tail.

Array storage is `(n_ax, n_el)` in C/NumPy row-major order: `n_ax` is the
outer axis and `n_el` is the inner, **contiguous** one. One depth slice is 128
contiguous int16 = 256 B = 32 × 64-bit beats = **two 16-beat AXI3 bursts** (AXI3 caps
a burst at 16 beats), which is why the `F2S_0` read needs no transpose. Treating the
file as A-line-major would put a 128-stride scatter on every
beat and is wrong.

Plane-wave compounding is configurable: `N_pw ∈ {1, 3, 5}` angles, selected by CSR. It
is not a fixed 15-angle sequence; the frame rate is therefore a short table, not a
single cliff.

`oslo-cardiac` was the alternative public dataset. It is a **phased (sector) array**:
steered transmit and receive across a sector, so every element needs its own steering
delay and the result must be scan-converted to Cartesian before display. Our delay
engine is built for a plane-wave linear array with a fixed element pitch; supporting
the sector case would add a scan converter and a second delay law for a dataset that is
not the clinical target (carotid plaque characterisation). It is excluded, not deferred.

Constraints that shaped the decision:

1. The A4 fabric cannot hold the full compounding accumulator: 256 × 768 int32 is
   786,432 B = 6.29 Mbit against a 2.76 Mbit M10K budget. Accumulation round-trips
   through SDRAM per angle.
2. The HPS exposes three 64-bit AXI3 **F2S (FPGA-to-SDRAM)** masters. F2S is a port into
   the SDRAM controller, not into the Cortex-A9 complex; there is no cache coherency and
   no AXI4 feature set (16-beat bursts, no QoS).
3. The 100 MHz fabric target is fixed: the F2S bridge, the M10K ring and the DSP pipeline
   are all specified for one domain, so no CDC exists inside the datapath.

## Decision

1. **Geometry.** ROI is 256 lateral positions × 768 depth samples spanning 5–35 mm.
   `dz = 30 mm / 768 = 39.06 µm`. At `fc = 7.8125 MHz`, `λ = 197.1 µm` and
   `λ/4 = 49.3 µm`, so `dz <= λ/4` holds with 1.26× margin (and would hold up to
   9.86 MHz). Lateral pitch is set by the L11-5v, not by this document.
2. **Front end.** 16 parallel DAS lanes, **one channel contribution per lane per
   clock** (8 channels per lane). All 16 lanes collaborate on one shared pixel
   `(x_p, z)` over 8 clocks, summing through a 16-to-1 tree, so the array emits
   **1 beamformed pixel every 8 clocks** (`16 × 100 MHz / 128 = 12.5 Mpix/s →
   15.73 ms/angle`). Each lane costs **5 multipliers per clock** — `dx²`,
   `|dx|·2F#`, `·1/z`, `frac·Δ`, `rf_i·row_apod` — and in Cyclone V
   `18×18`/`18×19` mode (two multipliers per block) that is **2.5 blocks per lane,
   40 of 84**. The shared `18×25` steering multiplies, the Hilbert and the envelope
   fit in the remaining 44. Each lane has a **17-stage pipelined `sqrt`** with
   `LATENCY = ROOT_BITS + 1 = 18` clocks (`LAG = 17`), one result per clock, no
   stalls. Fractional delays use 2-tap linear interpolation at `rf_i` Q15.3;
   weight and apodisation are Q1.15.
3. **RF ring.** 128 M10K blocks: **int16, no truncation, no duplication.**
   Odd/Even is *interleaving* — even-indexed samples in the Even blocks, odd in the
   Odd — so an interpolation pair is always in two different banks and the write port
   never contends with the DAS read port. Per lane: 8 channels × 512 samples × 16 bit
   in 4 Even + 4 Odd blocks (2048 × 4 mode); 16 lanes × 8 = 128 blocks, 128 KiB of RF.
   The ring is addressed circularly: `k[8:0]` selects the sample and `k[8:1]` the
   Even/Odd row, and the interpolator's second address is `(j + 1) mod 256` — never a
   clamp. A per-row, two-sided monotonic watermark
   (`floor(row_max[z]) + 1 <= write_k <= floor(row_min[z]) + 511`) is the fill
   contract (ADR-0003 / *Ring watermark*).
4. **Post-DAS.** 15-tap Hilbert with Q1.15 coefficients, envelope (`sqrt(I² + Q²)`), then
   `log2` LUT to 8-bit at 0.235 dB/LSB (59.9 dB clinical range, plus a 0.47 dB/LSB
   debug mode), both CSR-selectable. The Hilbert runs **only on the final angle**, in a
   16-row × 256-column × 32-bit M10K circular line buffer (~13 data blocks), so its DSP
   and storage cost never scales with `N_pw`. No floating point in the fabric; every
   fixed-point signal carries its Q format in the port comment and in
   `docs/architecture/cpcw-datapath.md`.
5. **Accumulators.** int32 throughout: per-angle DAS in **Q26.6** (128 channels, 2 bits
   headroom), compounded sum in **Q28.4** (5 angles, 2-bit radix step). No int64 and no
   float.
6. **Memory split (F2S).** Three 64-bit AXI3 masters, one role each:
   `F2S_0` reads raw RF from DDR3 into the ring, `F2S_1` reads the int32 compounding
   accumulator, `F2S_2` writes the accumulator and the log-compressed uint8 pixel frame.
   A **`BVALID` barrier** separates compounded angles: the next angle's accumulator
   access is not issued until the final `BRESP` of the previous write returns. `WLAST`
   is not a completion point. At 5 angles / 12.72 FPS the total is **111.67 MB/s**,
   ~23 % of one port's sustainable bandwidth.
7. **Timing budget.** 100 MHz fabric clock. `N_pw ∈ {1, 3, 5}` → 63.6 / 21.2 / 12.7 FPS
   at 256 × 768 is the **raw DAS compute floor** (one 15.73 ms angle slot, no
   compounding round trip). On the A4 the physical ceiling is lower: the 768 KiB
   accumulator does not fit the 337.5 KiB M10K budget, so DDR3 `F2S` round trips
   are mandatory. The deployed schedule overlaps them with the DAS row, and the
   bitstream measures **57.5 / 19.34 / 11.19 FPS** (17.4 / 51.7 / 89.4 ms) —
   Amendments 6 and 7.5. The frame rate is derived from the lane count, never
   assumed.
8. **Host ingest.** The probe emulator and the real front end send MTU-1500 UDP
   (1,472 B of application data: a 32 B header plus 1,440 B of RF). The HPS receiver
   uses `recvmmsg()` over a preallocated `mmsghdr` batch; no jumbo frames, no
   per-packet allocation, no `SIGIO`.
9. **AMP split.** Core 0 runs Linux and owns the probe, the UI and storage. Core 1 runs
   FreeRTOS from 64 KB OCRAM at `0xFFFF0000`, booted by a U-Boot `WFE` spin loop;
   Linux never writes `cpu1startaddr`, and Core 1 never writes `ICDDCR`. Interrupts are
   `f2h_irq0[0]` → GIC 72 → CPU1 and `f2h_irq0[1]` → GIC 73 → CPU0, from a **level-
   sensitive, W1C** status register.
10. **SoC EDS is not used.** It is discontinued. The HPS handoff is Platform Designer
    `hps_isw_handoff/` → U-Boot `cv_bsp_generator.py` → Debian `apt` cross toolchains.
    There is no `bsp-editor` step.

## Consequences

The resource budget closes with margin:

- **DAS.** 25.17 M sample-channels per angle. 16 lanes × 100 MHz × 1 channel = 1.6 G/s
  → 15.73 ms/angle → 63.6 FPS (1 PW), 21.2 FPS (3 angles), 12.7 FPS (5 angles) is
  the raw compute floor; the A4 compounding ceiling is 57.5 / 19.34 / 11.19 FPS
  after the overlapped schedule (Amendments 6 and 7.5).
  DSP: 80 lane multipliers in `18×18`/`18×19` mode = 40 of 84 blocks; the shared
  steering (2 × `18×25`), Hilbert (4) and envelope (1) bring the total to 47, leaving
  37. Logic: the 16 `sqrt` pipes are ≈20 k registers against a **60,376-FF** device
  budget (Quartus `5CSEMA4U23C6`), i.e. ~33 % — the first fit-gate risk, see
  `quartus/README.md` (initial fit gate).
- **M10K.** Ring 128 of 270 blocks; Hilbert line buffer ~16; 126 blocks remain for
  staging, TGC and any later feature.
- **DDR3.** 111.67 MB/s at 5 angles / 12.72 FPS against ~480 MB/s sustainable per port.
- **Consequences that are settled:** the delay/apodisation/Hilbert formats are frozen by
  this ADR; changing any Q format or bus width requires a superseding ADR. The `BVALID`
  barrier is mandatory and cannot be relaxed to `WLAST` for throughput. The 100 MHz
  single domain stands; a second datapath clock is an ADR.
- **Still open, and not a blocker for RTL:** the accumulator lives in SDRAM, which is
  fine at 12.7 FPS. If a future mode needs the accumulator on chip, a 16-column ×
  768-depth int32 tile (49 KB ≈ 39 M10K) fits — revisit then, not now. Physiological
  tracking placement (Core 1 vs fabric) is still undecided.

## Rejected options

| Option | Why not |
| --- | --- |
| `oslo-cardiac` phased-array dataset | Sector steering needs per-element delays plus scan conversion; not the clinical target |
| float32 anywhere in the fabric | 168 multipliers cannot absorb it; A4 LE budget cannot absorb the adders; Q formats are reproducible in `host/ref_fixed.py` |
| Keep the int32 accumulator in M10K | 6.29 Mbit required vs 2.76 Mbit total, before the ring |
| `WLAST` as the inter-angle barrier | The write response may still be in flight; the next angle could read stale data |
| Single F2S port for all three roles | RF read would serialise behind accumulator RMW; the three streams are concurrent |
| Truncating the ring to 10 bit | Unnecessary: int16 interleaved fits in 128 M10K; truncation would cost SNR for nothing |
| Duplicating samples in Odd/Even | Doubles storage for no benefit; interleaving already separates the read and write ports |
| Running Hilbert on every angle | Multiplies the post-DAS cost by `N_pw` and writes 15× more pixels; the final angle is the only one whose output is displayed |
| Edge-triggered `f2h_irq0` | The status register is W1C; an edge loses interrupts that arrive while the handler runs |
| Linux `cpu1startaddr` to boot Core 1 | Linux owns the OCRAM mapping and may park or reset CPU1; U-Boot `WFE` at `0xFFFF0000` is deterministic |
| Core 1 programming the GIC | Two writers to `ICDDCR`/`ISENABLER` is a race with no arbitration |
| Jumbo frames for RF ingest | Needs a non-default MTU end to end and breaks with any switch in the path |
| SoC EDS `bsp-editor` | Discontinued by Intel; the handoff path above is supported |

## Evidence

- Device capacity from the Quartus 25.1std device list plus the Cyclone V device
  handbook (A4: 40K LE / 15,880 ALM / 270 M10K / 84 DSP).
- Geometry: 1,536 / 31.25 MHz = 49.15 µs → 37.85 mm; 768 samples over 30 mm →
  39.06 µm; `λ/4` at 7.8125 MHz = 49.28 µm.
- `tue-carotid` dimensions, `fs`, `fc`, `c` and `(n_ax, n_el)` ordering: dataset header,
  checked with `h5py` in `host/` (PICMUS first, then the carotid slice).
- Pipeline stages, Q formats, DSP/M10K/traffic arithmetic:
  `docs/architecture/cpcw-datapath.md`.
- Port roles and barrier semantics: `docs/architecture/axi3-f2s-dma.md` (TODO) and the
  locked invariants in `CONTRIBUTING.md`.

## Amendment — 2026-11-18

The record length in *Decision 1* is superseded by measurement, not by a change of
architecture. The delivered `tue-carotid` record carries **2,176 samples per channel**,
not 1,536; 1,536 was a slice, and it is 2 samples short of the 1,538 needed at the
`(x_p = +19.05 mm, z = 35 mm, θ = +16°)` corner under a dynamic receive F# of 1.5
(49.21 µs). The fabric slices the delivered record to **1,792 samples** (57.34 µs,
11.5 % margin); 1,664 is the minimum if the F2S budget is tight. Ring size, DSP count,
Q formats and the 12.7 FPS figure are unaffected — only the `F2S_0` burst count per
angle and therefore the traffic (+4 MB/s, still ~22 % of a port). Derivation:
`docs/architecture/cpcw-datapath.md`, *Record length*.

Also amended: the RF time base is sample 0 = **wavefront at z = 0**, so
`initial_times[a]` is not applied by the beamformer. Three-way PICMUS measurement
(coherent envelope 26× lower, gCNR 0.98 → 0.28 when it is applied) is in the same
section of `cpcw-datapath.md`.

## Amendment 2 — 2026-11-18: Q formats ratified, plus four corrections

`host/ref_fixed.py` implements the datapath in integer arithmetic and closes the
*Decision 3* open item: against `ref_fp64` on PICMUS (192 × 768, `dz` 39.06 µm,
`N_pw ∈ {1, 3, 5}` and all 75 angles) the display image agrees to **47.5 dB PSNR**,
**0.9997 Pearson**, with cyst contrast inside **0.05 dB** and gCNR inside 0.002. The
ratified table is in `cpcw-datapath.md`. The decisions that changed, and why:

1. **Geometry is in RF samples (1/64 sample LSB), not millimetres.** Q8.8 mm resolves
   3.9 µm = 0.05 sample at 20.8 MHz and 0.12 at 31.25 MHz; combined with the 2-tap
   interpolator's fraction-dependent gain that caps the RF match near 30 dB. Q9.7 mm
   is coarser still. The ratified formats are `x` Q9.6 signed, `z` **UQ10.6 unsigned**
   — a signed 16-bit coordinate stops at ±512 samples and cannot hold the 896
   one-way samples of a 44.15 mm record at 31.25 MHz.
2. **`cosθ`/`sinθ` are Q2.21, not Q1.15.** 1 LSB of Q1.15 is 3·10⁻⁵, i.e. 0.03
   samples of delay at 1,000 samples — enough for a visible gain error because of (1).
   The two multiplies are per *pixel*, not per lane, so the width costs two DSP blocks.
3. **Every quantisation rounds.** Truncating `sqrt`, `tx` and the interpolation costs
   ~5 dB. A −½ LSB bias is not a harmless range shift here: it changes the fractional
   delay, and the interpolator's attenuation depends on the fraction.
4. **The Hilbert `I` path must not be delayed relative to `Q`.** The 15-tap FIR is
   *centred* (`Q[n] = Σ h[j]·x[n−(j−7)]`), so `I[n] = x[n]` and `Q[n]` describe the same
   instant and the output stream merely lags by 7 rows. Delaying `I` by the group delay
   as well costs 6 dB, which is the trap this amendment records. The 16-row line buffer
   exists to supply the seven *future* rows.

Also ratified from measurement: the depth slab is **128 rows**. At 31.25 MHz a
128-row slab spans 448 of the 512 ring samples with the ±16° tilt included; 192 rows
needs 547 and would clip. The 33-bit radicand / 17-bit root / 17-stage `sqrt` is
unchanged and, at 1/64 sample, remains the accuracy limit.

## Amendment 3 — 2026-11-19: lane semantics, DSP modes and the Q-format contract

This amendment resolves the review items D10.3/D10.4/D16.2/D16.4 and D8/C3/C16.5.
It changes no interface: the shapes, widths and bus roles stay as decided above.

1. **Lane throughput, stated once.** 16 parallel lanes, **one channel contribution
   per lane per clock** (8 channels per lane); all 16 lanes collaborate on **one
   shared pixel `(x_p, z)` over 8 clocks**, summing through a 16-to-1 tree, so the
   array emits **1 beamformed pixel every 8 clocks**: `16 × 100 MHz / 128 =
   12.5 Mpix/s → 15.73 ms/angle`. "One output sample per lane per clock" was never
   buildable: it implies 8 channel contributions per lane per clock, 640 multipliers
   and 320 DSP blocks. `sqrt_pipe` has `LATENCY = ROOT_BITS + 1 = 18` clocks from
   `valid_in` to `valid_out`, so a consumer must use `LAG = 17`, not 18.

2. **The lane's five multipliers.** The stale `d·fs/c` term does not exist: geometry
   is already in RF samples, so range→sample is a reinterpretation. The implemented
   set, with the Cyclone V `5CSEMA4` DSP modes (an A4 block holds two `18×18`
   multipliers; `18×18`/`18×19` = 2 per block, `18×25`, `20×24` and `27×27` = 1 per
   block):

   | # | Multiply | Operands | Mode | Blocks/lane |
   | --- | --- | --- | --- | --- |
   | 1 | `dx²` | 17×17 signed | `18×18` | 0.5 |
   | 2 | `\|dx\|·2F#` | 16×14 unsigned | `18×18` | 0.5 |
   | 3 | `(·)·inv_z` | 18×19 (index needs 7 bits) | `18×19` | 0.5 |
   | 4 | `frac·Δ` | 6×17 signed | `18×18` | 0.5 |
   | 5 | `rf_i·row_apod` | 19×16 (Q15.3 × Q1.15) | `18×19` | 0.5 |
   | | | | **total** | **2.5** |

   16 lanes × 2.5 = **40 of 84 blocks**. Two multipliers are *shared*, not per lane:
   the `tx` leg's `z·cosθ` and `(x_p−x_c)·sinθ` need 16×22 operands, so they are
   `18×25` mode, one block each. Choosing **19-bit Q15.3 `rf_i`** (rather than 20-bit
   Q15.4) is what keeps multiply 5 in `18×19`; Q15.4 would force `20×24` and +8
   blocks. Precomputing `row_apod[0..63] = (hann[i]·z_gain) >> 15` per row removes
   the second apodisation multiply and saves another **8 blocks**; it is a 64-entry
   shadow LUT refreshed at row rate (~1–2 MLAB), not a 768-row table.

3. **One sign convention, one rounding rule.** `Qm.n` is signed two's complement
   (`1 + m + n` bits); `UQm.n` is unsigned (`m + n` bits). The table is
   `dx` 17-bit `Q10.6`, `|dx|` 16-bit `UQ10.6`, `r²` 33-bit `UQ21.12`, `r` 17-bit
   `UQ11.6`, `tx` 18-bit `Q11.6`, `env_pow` 36-bit `[35:0]`, `env_mag` 18-bit
   `[17:0]`. Rounding is `shift_right(signed_val + 2**(s-1), s)` on the two's-
   complement value, i.e. **ties toward +∞**; never away from zero, never to even.
   `interp_q4` adds `+2` before its `>>2`, a deterministic `+0.125 LSB` (2/16) bias
   of the Q15.0 input; the RTL must add the same constant or parity drifts by a
   fraction of a code everywhere.

## Amendment 4 — 2026-11-21: the fit gate supersedes the DSP estimate

Amendment 3's multiplier table and its **2.5 blocks per lane / 40 of 84** total were
an estimate from `18×18`/`18×19` documentation. The 5CSEMA4 fit gate measured what
the fitter actually packs, and the estimate did not hold. This amendment replaces it
with the measured numbers. No interface changes: shapes, widths, bus roles and the
Q-format contract are unchanged.

1. **Packing is one multiplier per block for every lane shape.** An isolated
   16-instance experiment (same device, same clock, registered inputs and outputs)
   measured `18×18` at **0.5 blocks/multiply** only when each half has its own
   registered operand; a broadcast operand (`inv_z`, `two_fnum` from the CSR) or any
   narrower form costs a whole block:

   | Shape | Instances | Blocks | Blocks/multiply |
   | --- | --- | --- | --- |
   | `18×18` unsigned, per-instance operand registers | 16 | 8 | **0.50** |
   | `18×18` unsigned, one shared B register | 16 | 15 | 0.94 |
   | `19×17` signed (`rf_i·apod`) | 16 | 15 | 0.94 |
   | `17×17` signed squarer | 16 | 15 | 0.94 |
   | `18×7` signed (`frac·Δ`) | 16 | 15 | 0.94 |
   | `16×14` unsigned (`|dx|·2F#`) | 16 | 15 | 0.94 |

   Two-per-block is the exception, not the rule. The lane therefore costs **4 blocks
   per lane, 64 in the array**, not 2.5 and 40.

2. **`frac·Δ` moved out of the DSP: 6-term ALM shift-add, 0 DSP.** `= (a << 3) +
   round((b - a)·frac, 3)` with `frac` the 6-bit UQ0.6 sample fraction. Bit-exact
   against `round((b-a)·(frac<<9), 12)` on all 16,384 input vectors; the previous
   `>>2` form failed 16,057 of them. This removed the one 18×7 multiplier the
   measurements said would never share a block: 80 multipliers in 73 blocks became
   **64 multipliers in 64 blocks**, and the two Hilbert taps an earlier fit had
   pushed into logic came back into DSP blocks.

3. **Measured demand, 77 of 84 blocks.** `das_lane` ×16 = 64; `das_array` row
   constants (`z²`, `ch·pitch`) = 2; `tx_steer` (`z·cos`, `dx·sin`, `18×25`) = 2;
   `hilbert_fir` (4 pre-subtracted antisymmetric pairs) = 8; `envelope` (`I² + Q²`)
   = 1. `log2_lut` is **0 DSP** (a balanced six-term partial-product tree replaces
   the 13×6 interpolation multiply). Total **77/84**, 7 free.

4. **Full fit, `quartus_sh --flow compile quartus/nano_soc_us`, Quartus 25.1std
   Lite, `5CSEMA4U23C6`, slow 1100 mV 85 °C:** 9,280 ALMs of 15,880 (58 %), 18,761
   FFs of 60,376 (31 %), 165 M10Ks of 270 (61 %), 17,920 MLAB bits, 77 of 84 DSP
   blocks (92 %), 104 pins, 1 PLL. `clk_100` **WNS +0.990 ns, WHS +0.188 ns, TNS/THS
   0, Fmax 110.99 MHz** (critical path 9.01 ns:
   `das_lane|u_1 → u·inv_z → ndx_0 < 128 compare → inside_0 → dly_misc`). The
   0 °C corner is +0.917 ns. ALMs and M10Ks are the tight resources for the next
   feature, not DSP.

5. **`tx_steer` is four clocks deep, and the sequencer must respect it.**
   Two `signed_mul_pipe` registers, the sum and the saturating output mean `tx(t)`
   is the transmit leg of the pixel whose `xp` was presented at `t-4`. The lane
   contract is that `xp_q6` and `tx_q6` describe the same pixel in the same cycle.
   While `xp_q6` is a CSR register (the current skeleton) the skew is invisible; the
   pixel sequencer must launch `xp/z` **four clocks before** the `ch=0..7`
   group (or delay the group by four). Delaying `xp` alone in `das_array` is not a
   fix: it moves the geometry relative to the channel group and the 8-cycle pixel
   accumulator. `tb_das_lane` proves the lane side with coherent `xp/tx`.

6. **Lane cycle map, measured not inferred.** `n+1` `dx_0`, `n+20` `sqrt_y`, `n+22`
   tap/frac, `n+24` `a_g`, `n+26` `rf_i`, `n+28` `acc_24`; `C_PIPE_LAT = 28` in
   `cpcw_pkg`. The alignment is three separate read offsets
   (`C_RD_TX = c_delay_len-2`, `C_RD_MISC = c_delay_len-1`, `C_RD_APOD = c_delay_len`)
   into 32-word MLAB delay RAMs, `frac` riding with the ring data, and `acc_valid`
   aligned to `acc_24`. Source: `rtl/das/das_lane.vhd` and `quartus/README.md`.

## Amendment 5 — 2026-12-06: 64-bit F2S is the right width (closes D16.8)

The design review left one architecture question unargued: why the three F2S
masters are 64-bit and not 128-bit (or 32-bit). The answer is a measurement, not
a preference. No interface changes.

1. **The limit is the SDRAM controller, not the port width.** The traffic budget
   is unchanged at **111.67 MB/s** at 5 angles / 12.72 FPS
   (`docs/architecture/cpcw-datapath.md`, *F2S traffic*). Against the controller's
   **~480 MB/s** sustainable share that is 23 %. A 64-bit port peaks at
   800 MB/s (100 MHz × 8 B) and a 128-bit port at 1,600 MB/s; neither peak is
   reachable because the MPFE/SDRAM controller is the shared ceiling. Widening
   the port buys headroom the workload cannot spend.

2. **The RF read is paced by compute, not by bandwidth.** One angle is
   458,752 B spread over the 15.73 ms angle slot = **29.2 MB/s**, 6 % of the
   controller share. The read DMA never has to win a bandwidth race; it has to
   deliver two 256 B rows per pixel group, which 64-bit already does.

3. **Burst count halves, but the command rate is nowhere near the ceiling.**
   At 64-bit a 16-beat burst is 128 B; at 128-bit it is 256 B. Per 5-angle
   frame:

   | Port | Bytes/frame | Bursts, 64-bit | Bursts, 128-bit | Bursts/s @ 12.72 FPS, 64-bit |
   | --- | --- | --- | --- | --- |
   | `F2S_0` RF read | 2,293,760 | 17,920 | 8,960 | 227,942 |
   | `F2S_1` ACC read | 3,145,728 | 24,576 | 12,288 | 312,607 |
   | `F2S_2` ACC + PIX write | 3,342,336 | 26,112 | 13,056 | 332,145 |
   | **Total** | **8,781,824** | **68,608** | **34,304** | **872,694** |

   The busiest port issues **332 k bursts/s** against a 100 M burst/s command
   ceiling (0.33 %), and the frame is compute-bound at 15.73 ms/angle. Halving
   the transaction count changes no frame-rate number.

4. **128-bit would cost fabric, not just wires.** The ring stores one int16 per
   sample; a 64-bit beat is exactly **4 samples**, and one 256 B depth row is
   exactly **two 16-beat bursts** — the shape `F2S_0` and the ADR-0003 wire were
   built around. A 128-bit path doubles the widest register bank in each DMA
   engine and changes the ring write port to 8 samples per beat. That is ALM,
   FF and routing for zero throughput benefit. A 32-bit port would double the
   burst count again and split the row into eight 32 B bursts.

5. **What 128-bit would buy, and when to revisit.** It halves the per-row
   read-modify-write from 8 to 4 bursts, so it is the right change if a future
   mode becomes **latency-bound** (for example an on-chip accumulator removed
   the SDRAM pass and the ring refill latency became visible). It is a
   Platform Designer width plus the three DMA engines and the ring packing; the
   CSR map, the wire format, the Q formats and the software ABI are untouched.
   That makes it a reversible optimisation, not a frozen interface — which is
   why it does not need to be decided now.

Decision: **keep 64-bit** for all three masters. Revisit only with a measured
latency bound, and then as a new ADR because it changes the RTL data path.


## Amendment 6 — 2026-12-09: the A4 is DDR3-bound, not DAS-bound

The 63.6 / 21.2 / 12.7 FPS in §7 and *Consequences* is the **raw DAS compute
floor**: 16 lanes × 100 MHz / 128 channels = 12.5 Mpix/s, one beamformed pixel
per 8 clocks, 15.73 ms per angle. It assumes the compounded accumulator stays
on chip.

It cannot on this part. `ACC_POOL` for 256 × 768 is 768 KiB (int32) against
**337.5 KiB** of M10K (270 × 10 Kb). The accumulator therefore lives in DDR3,
and every angle pays an `F2S_1` read and an `F2S_2` write round trip with the
`BVALID` barrier between angles (invariant 3). The extra time is real memory
cost, not scheduling loss: 108.2 ms at `N_pw` 5 is 21.64 ms/angle, 5.9 ms above
the 15.73 ms compute slot.

Measured and GHDL-verified on the deployed bitstream:

| `N_pw` | per frame | FPS | per angle |
| --- | --- | --- | --- |
| 1 | 17.21 ms | 58.11 | 17.21 ms |
| 3 | 62.46 ms | 16.01 | 20.82 ms |
| 5 | 108.2 ms | 9.24 | 21.64 ms |

`us_daemon` spends 11.09 / 24.7 / 39.9 ms of CPU per frame on export and is now
decoupled from the fabric cadence (export worker, two-slot drop-oldest mailbox),
so it is not on this critical path. The host pacing used 18.0 / 21.8 / 22.5 ms
per angle, 3–5 % above that slot.

**Superseded 2026-12-10 by Amendment 7.** The deployed bitstream
overlaps the F2S round trip with the DAS row and measures **57.5 / 19.34 /
11.19 FPS** (17.4 / 51.7 / 89.4 ms per compounded frame); the locked pacing is
**18.0 / 18.0 / 19.0 ms per angle = 55.56 / 18.52 / 10.53 FPS** (A7.5). The
table and the 3–5 % margin above remain here as the pre-overlap baseline that
A7 is measured against; they are no longer the numbers any tool should pace at.

Consequences:

- Any FPS target in a pacing or sign-off tool is the measured table, not the
  compute floor. `host/probe.py` `SILICON_ANGLE_PERIOD_NS` and
  `silicon_n_pw_fps()` are the single source; since 2026-12-10 they carry the
  overlapped-schedule table from A7.5.
- Recovering the compute floor needs the accumulator on chip: a larger M10K
  budget, a shorter external round trip, or fewer/larger pixels per angle. That
  is a new ADR, not a tuning change. ADR-0002 A5 remains correct for the width.


## Amendment 7 — 2026-12-09: intra-angle accumulator overlap

Amendment 6 measured 21.64 ms per angle at `N_pw` 5 against a 15.73 ms DAS
compute slot. The 5.9 ms gap is **sequencer serialisation, not memory
bandwidth**: `cpcw_sequencer` stops the 2,048-clock DAS row to read the previous
compounded row (`F2S_1`), and stops again to write the new one (`F2S_2`) at a
three-clock beat cadence. Both round trips are one row of 1 KiB in a stream that
can run while the lanes compute, so the fix is scheduling, not a new interface.

This amendment is an RTL-only change. The CSR map, the wire format, the Q
formats, the pool geometry and the AXI widths are untouched; `ACC_POOL` still
holds the running int32 compound and the `BVALID` barrier is unchanged.

### 7.1 Streaming `ACC_WR`

The `ACC_LOAD -> ACC_LOAD2 -> ACC_WR` beat cadence is replaced by a streaming
feed with a two-entry skid FIFO between the registered M10K read and the bus
engine's `din_ready`. A beat is offered every clock whenever the writer accepts
one; the FIFO absorbs the writer's `W_BUILD`/`W_SEND` stalls instead of stalling
the row FSM, and the sequencer's third clock is gone from every ACC beat. The
`axi3_dma_write` W-channel still paces the bus at its own rate, which is why the
saving is realised through §7.2 rather than claimed as bus bandwidth here. On
its own the feed turns a write that blocked the row FSM into one that runs in
the background.

### 7.2 Ping-pong accumulator and result rows

`acc_mem` and the per-parity result buffers (`row_even`, `row_odd`) become two
banks each. For compounded angle `a` and row `z`:

- row `z+1`'s `F2S_1` read is issued when row `z`'s DAS compute starts and is
  captured into the other `acc_mem` bank while the lanes compute row `z`;
- row `z`'s `F2S_2` `ACC_POOL` write is issued when its result bank is complete
  and drains from the other result bank while row `z+1` computes.

The two banks cost **no extra M10K in the fit**: the 64-bit `acc_mem` already
needed two M10K blocks at 128 deep, and a 256 × 32-bit result bank still fits
one M10K each. Measured: **177/270 M10K, unchanged**. **DSP count is unchanged**
— the change is muxes, counters and block RAM, and it does not touch the
`das_array` lane 11 timing path.

The first row of a compounded angle cannot be prefetched across the angle
boundary; its `F2S_1` read is issued once the previous angle has drained and is
hidden under the row geometry/APOD setup. One row per angle remains serialised.

### 7.3 Invariants this amendment does **not** relax

1. **Inter-angle `BVALID` barrier.** Angle `a+1` issues no `F2S_1` read until
   every `ACC_POOL` write of angle `a` has returned its final `BRESP`
   (ADR-0003 §5.2). `ANGLE_END` waits for the `F2S_2` engine to be idle and for
   the sequencer's own outstanding-write flag to clear; `WLAST` is never the
   completion point. The cocotb check `areads[0] > bwrites[rows-1]` stays
   strict.
2. **The per-row `ACC_WR_WAIT` is the only thing removed.** A result bank still
   may not be reused until its write has been fed to the writer; the bus
   address/stream switch still happens only at a fully drained boundary.
3. **`F2S_2` stream ordering.** ACC writes and pixel writes never interleave;
   the final angle begins only after the last ACC `BRESP`, and `FRAME_DONE`
   still follows the final pixel `BVALID`.
4. **`F2S_0` `ANGLE_END` fence and `FLUSH`.** The RF reader still must be
   drained before the next angle, and the seven zero rows (768..774) still
   produce the centred Hilbert window; neither is touched.
5. **Bit-exactness.** Every compounded row is still the same integer sum
   (`Q26.6` per angle, `Q28.4` compounded) in the same order. `sim/cpcw_top`
   must stay 0 LSB against `host/ref_fixed.py`; overlap changes when a beat is
   written, never what is written.
6. **Debug encoding.** `dbg_state` is `t_state'pos`; removing the five ACC
   states renumbers it. No repo consumer decodes the number (the tests print
   it only on a timeout), so this is observability-only, not an interface.

### 7.4 Measured result

Scaled GHDL, same test file against `03be44c` and this change (all bit-exact,
0 LSB versus `host/ref_fixed.py`):

| fixture | `N_pw` | before | after | delta |
| --- | --- | --- | --- | --- |
| 16 × 16 | 1 | 7,648 / 7,638 | 7,648 / 7,638 | none (no ACC traffic) |
| 16 × 16 | 3 | 58,405 | 43,716 | −14,689 (−25.1 %) |
| 8 × 32 | 5 | 86,033 | 68,252 | −17,781 (−20.7 %) |
| 8 × 32 overlap probe | 3 | 0/128 reads in an ACC burst | 42/128 | structural |

Full fit (Quartus 25.1std, `5CSEMA4U23C6`): **11,897 ALMs (75 %), 21,806 FFs,
177/270 M10K, 79/84 DSP**. `divclk` WNS **+0.344 ns** (Slow 1100 mV 85 °C) /
**+0.303 ns** (0 °C), WHS **+0.255 / +0.221 ns**, TNS and THS 0.000, Fmax
**103.56 / 103.12 MHz**. The worst setup paths are still `das_array` lanes 15/9,
not the sequencer, so the added control did not touch the lane budget.

At 768 rows the 5.9 ms/angle of serialisation collapses to the residual row
setup (~0.1 ms). The full 256 × 768 × 3-angle `N_pw` 3 GHDL parity run
(`CPCW_TOP_SLOW=1`, 2026-12-10, 13.0 h) measured **51,360,901 ns = 51.36 ms per
frame (19.47 FPS)**, down from the pre-overlap **62,772,111 ns** (−11.41 ms,
−18.2 %), with the same `peak 583` and **0 LSB** against `host/ref_fixed.py`
over all 7 tests. The 52–54 ms projection was 1–2 ms conservative.

### 7.5 Deployed silicon and locked pacing (2026-12-10)

The overlapped schedule is deployed and the metadata is unchanged: the CSR map,
the wire format, the Q formats and the AXI widths are the same as before it. Measured with the
ADR-0004 arm gate on (carotid source, aligned ROI):

| `N_pw` | per frame | FPS | per angle | locked slot | locked FPS |
| --- | --- | --- | --- | --- | --- |
| 1 | 17.4 ms | 57.5 | 17.40 ms | 18.0 ms | 55.56 |
| 3 | 51.7 ms | 19.34 | 17.23 ms | 18.0 ms | 18.52 |
| 5 | 89.4 ms | 11.19 | 17.88 ms | 19.0 ms | 10.53 |

The residual per angle is the first-row setup of each angle (§7.2), which cannot
be prefetched across the angle boundary: 17.2–17.9 ms against the 15.73 ms
compute slot, down from A6's 20.82 / 21.64 ms. `N_pw` 3 improves 62.46 → 51.7 ms
(−17.2 %) and `N_pw` 5 108.2 → 89.4 ms (−17.4 %), consistent with the GHDL
projection above (51.36 ms at `N_pw` 3, −18.2 %).

Pacing is locked, not re-derived per run: each slot is the integer millisecond
floor 3–6 % above the measured per-angle time, and each was verified by a 180 s
gate-on soak per mode with **0 `arm_refused`, 0 stale, 0 drops** and `check_ref`
**0 LSB** in all three modes. `host/probe.py` `SILICON_ANGLE_PERIOD_NS` and
`silicon_n_pw_fps()` carry this table; `check_ref`, `capture`, `replay` and
`arm_gate_signoff` all pace from it. A refusal inside a steady window is a
pacing or gate defect; a refusal after a stream restart first rules out a
truncated frame (below).

The soak also found a harness defect that presented exactly like a gate
refusal. `rf_send` honoured `SIGTERM` inside its per-angle loop, so every
measuring window ended with a partially fed frame; the fabric stayed busy on
that bank and the next stream's ARM named the same bank — TORN
(`ARM(2, bank 0)`), which ADR-0004 §4 makes fatal. The sender now stops between
frames, as `check_ref.RfSender` always did, and
`host/tests/test_rf_send.py::test_sigterm_completes_the_frame_in_flight` pins
it. With that fix, 3 × 600 s at the locked slots ran clean (see the sign-off
JSON).

The silicon table is the authority: if a future bitstream disagrees, this
amendment is revised rather than reinterpreted.
