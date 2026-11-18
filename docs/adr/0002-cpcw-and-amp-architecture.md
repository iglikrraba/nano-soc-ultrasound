# 0002 — CPWC datapath and AMP architecture

- **Status:** accepted
- **Date:** 2026-11-18
- **Deciders:** project owner + agent
- **Affects:** rtl, tb, sim, quartus, sw/hps, sw/core1, docs

## Context

The target application is real-time plane-wave compounding (CPWC) on a 128-element
linear array, with physiological (wall-motion) tracking on the second Cortex-A9.
The DE0-Nano-SoC is a Cyclone V SE **A4**: 40K LE, 15,880 ALM, 270 M10K (2,764,800 bit),
84 DSP blocks (168 × 18×18 multipliers). Memory is 1 GiB DDR3 shared with the HPS.

The reference dataset is `tue-carotid` (`zeahub/zea-carotid-2023`), acquired with a
Verasonics **L11-5v**: 128 elements, **1,536 samples per channel per transmit event**,
`fs = 31.25 MHz`, `fc = 7.8125 MHz` (= `fs/4`), `c = 1540 m/s`. At 31.25 MHz the record
is 49.15 µs, i.e. 37.85 mm of round-trip depth, so the 5–35 mm ROI sits inside it.

Array storage is `(n_ax, n_el) = (1536, 128)` in C/NumPy row-major order: `n_ax` is the
outer axis and `n_el` is the inner, **contiguous** one. One depth slice is 128
contiguous int16 = 256 B = 16 × 64-bit beats, which is why the `F2S_0` read needs no
transpose. Treating the file as A-line-major would put a 128-stride scatter on every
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
2. **Front end.** 16 DAS lanes, one output sample per lane per clock, each lane costing
   **5 multipliers per clock** (`dx²`, `d·fs/c`, interpolation, `|dx|·2F#/z` apodisation
   aperture, `sample·apod`) = 80 multipliers = **40 of 84 DSP blocks**. Each lane has a
   **17-stage pipelined `sqrt`** (integer square root, one result per clock, no stalls).
   Fractional delays use 2-tap linear interpolation; weight and apodisation are Q1.15.
3. **RF ring.** 128 M10K blocks: **int16, no truncation, no duplication.**
   Odd/Even is *interleaving* — even-indexed samples in the Even blocks, odd in the
   Odd — so an interpolation pair is always in two different banks and the write port
   never contends with the DAS read port. Per lane: 8 channels × 512 samples × 16 bit
   in 4 Even + 4 Odd blocks (2048 × 4 mode); 16 lanes × 8 = 128 blocks, 128 KiB of RF.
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
   is not a completion point. At 5 angles / 12.7 FPS the total is ~105 MB/s, ~22 % of
   one port's sustainable bandwidth.
7. **Timing budget.** 100 MHz fabric clock. `N_pw ∈ {1, 3, 5}` → 63.6 / 21.2 / 12.7 FPS
   at 256 × 768. The frame rate is derived from the lane count, never assumed.
8. **Host ingest.** The probe emulator and the real front end send MTU-1500 UDP
   (1,472 B payload). The HPS receiver uses `recvmmsg()` over a preallocated `mmsghdr`
   batch; no jumbo frames, no per-packet allocation, no `SIGIO`.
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

- **DAS.** 25.17 M sample-channels per angle. 16 lanes × 100 MHz = 1.6 G/s →
  15.73 ms/angle → 63.6 FPS (1 PW), 21.2 FPS (3 angles), 12.7 FPS (5 angles).
  DSP: 80 of 168 multipliers, so 44 DSP blocks remain for Hilbert, envelope and `log2`.
- **M10K.** Ring 128 of 270 blocks; Hilbert line buffer ~16; 126 blocks remain for
  staging, TGC and any later feature.
- **DDR3.** ~105 MB/s at 5 angles / 12.7 FPS against ~480 MB/s sustainable per port.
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
  locked invariants in `AGENTS.md`.
