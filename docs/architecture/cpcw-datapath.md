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
| Samples per channel per event (`n_ax`) | 1,536 |
| Sample rate `fs` | **31.25 MHz** |
| Centre frequency `fc` | **7.8125 MHz** (= `fs / 4`) |
| Sound speed | 1540 m/s |
| Array shape | `(n_ax, n_el)` = `(1536, 128)`, C/NumPy row-major |
| Sample container | signed 16-bit |
| Transmit | plane wave, `N_pw ∈ {1, 3, 5}` angles |

**Memory order matters.** `(n_ax, n_el)` is *sample-major*: `n_ax` is the outer (slow)
axis and `n_el` is the inner, contiguous axis. One depth slice is therefore 128
contiguous int16 = **256 bytes** = 16 × 64-bit beats, which is exactly what `F2S_0`
wants — a burst lands one whole ring row, never crosses a 4 KB boundary, and no
transpose is needed in fabric. This is the opposite of "one A-line contiguous", which
would force a 128-stride scatter per beat.

Depth span: 1,536 / 31.25 MHz = 49.15 µs → **37.85 mm** round trip at 1540 m/s, so the
5–35 mm ROI sits inside the acquisition with 2.85 mm of tail.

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
| Compression | Blosc (filter 32001) — needs `hdf5plugin`, run via `uv run --with hdf5plugin` |

Verified (`host/inspect_picmus.py`, 2026-11-18):

```
t0_delays[a, e] = initial_times[a] + x_e * sin(theta_a) / c      (max residual 0.43 ps)
initial_times[a] = (L/2) * |sin(theta_a)| / c                     (max residual 0.14 ps)
```

and beamforming with the `+` sign reconstructs the two anechoic cysts at 30 mm, while
the `-` sign collapses into a fan of transmit streaks. So the stored `t0` is an
**arrival time**, positive θ means the wavefront travels toward **+x**, and the delay to
apply is `+(x_p sinθ + z_p cosθ)/c`. `initial_times[a]` is exactly the `tx_delay_offset`
of this design: the per-angle constant that keeps the ring window non-negative.

## ROI and sampling

| Property | Value | Consequence |
| --- | --- | --- |
| Lateral positions | 256 | one A-line per grid column |
| Depth samples | 768 | 5 mm to 35 mm |
| `dz` | 30 mm / 768 = 39.06 µm | satisfies `dz <= λ/4` up to `f0 = 9.86 MHz` |
| `λ` at 7.8125 MHz | 197.1 µm | `λ/4 = 49.3 µm` |
| Margin | 39.06 µm vs 49.28 µm | 1.26× — the 5 MHz assumption was wrong, 7.8 MHz still fits |

`256 × 768` is the *compounded output* grid. RF is 128 × 1,536 per angle, and every
output pixel reads 128 channels through fractional delays.

## Delay law and `tx_delay_offset`

For receive element `e` at lateral position `x_e`, output pixel at depth `z`, and
plane-wave angle `θ_a`:

```
tau_rx(a, e, z) = (z + sqrt((x_p - x_e)^2 + z^2)) / c
tau_tx(a, z)    = (z * cos(theta_a) + (x_p - x_c) * sin(theta_a)) / c
delay(a, e, z)  = tau_rx + tau_tx - tx_delay_offset
```

`tx_delay_offset` is a **per-angle constant**, referenced to the array centre `x_c`.
It removes the common transmit flight time so the ring window stays inside the 512
samples: without it every angle needs a different window start and either the Odd/Even
ring deepens or the first 5 mm is lost. It is one signed integer per angle, loaded from
a register block, not recomputed per pixel. For a symmetric array it is
`(L/2)·|sin θ_a| / c`, which is precisely what PICMUS stores as `initial_times[a]`
(verified, see above) — the sign convention is not a matter of taste.

The per-pixel `sqrt` is why the DAS lane carries a 17-stage pipelined integer square
root: `(x_p - x_e)^2 + z^2` is 32-bit, and its root must arrive at one result per clock
with no stalls. The delay is split into an integer sample index and a Q1.15 fraction
that drives a 2-tap linear interpolator.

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

## Fixed-point formats (int16 RF)

The radix is fixed by the ADC code; downstream stages add integer headroom instead of
shifting. Worst-case magnitudes are computed for 128 channels and 5 angles.

| Signal | Width | Format | Worst case | Why |
| --- | --- | --- | --- | --- |
| `rf_s` | 16 | Q15.0 | ±32,767 | int16 sample, 12-bit ADC data left-justified |
| `frac` | 16 | Q1.15 unsigned | < 1.0 | interpolation weight |
| `rf_i` | 20 | Q15.4 signed | ±32,768, LSB 1/16 | 2-tap interp, 0.03 LSB error |
| `apod` | 16 | Q1.15 unsigned | 0 … 1.0 | Hann / Tukey window |
| `das_acc` | 32 | **Q26.6** signed | ±2²² (23 int bits) | 128-channel sum, 2 bits headroom |
| `angle_acc` | 32 | **Q28.4** signed | ±2²⁵·³ (5 angles) | compounded sum, radix shifted 6→4 |
| `hilb_i/q` | 32 | Q28.4 signed | ±2²⁵·³ | 15 taps × Q1.15, `>>15` |
| `env_pre` | 18 | Q13.4 signed | ±8,192 | CSR gain shift before the 18×18 DSP |
| `env_pow` | 37 | unsigned | 2 × 2³⁶ | `I² + Q²` |
| `env_mag` | 19 | unsigned | 2¹⁸ | `sqrt(env_pow)` |
| `pixel` | 8 | unsigned, **0.235 dB/LSB** | 0 … 255 | 59.9 dB clinical range |

Two deliberate choices: per-angle and compounded accumulators are both int32, with the
radix stepping Q26.6 → Q28.4 (one 2-bit right shift, 2 LSB of noise) so 5 angles cannot
overflow; and the envelope uses a CSR-programmed gain shift rather than a fixed scale,
because TGC belongs in the display path. The 8-bit mapping is a CSR field: 0.235 dB/LSB
gives the clinical 50–60 dB window, and a 0.47 dB/LSB mode covers 120 dB for debugging.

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

5-angle CPWC at the effective 12.4 FPS (compute rate 12.7 FPS):

| Port | Transfers per frame | Bytes/frame | MB/s |
| --- | --- | --- | --- |
| `F2S_0` RF read | 5 × 393,216 B | 1.97 MB | 24.4 |
| `F2S_1` accumulator reads | 4 × 786,432 B | 3.15 MB | 39.0 |
| `F2S_2` accumulator writes + pixels | 4 × 786,432 B + 196,608 B | 3.34 MB | 41.4 |
| **Total** | | **8.45 MB** | **~105** |

At 12.4 FPS this is ~105 MB/s, i.e. **~22 % of one port's ~480 MB/s sustainable**
bandwidth and ~13 % of a 64-bit port's 800 MB/s peak. A tenth accumulator pass (the
initial write of angle 0, if not merged into the first read-modify-write) would add
~9.8 MB/s; the conclusion does not change. At 1 PW the same frame costs about a fifth
of this.

## Host ingest (probe emulator → HPS)

- One RF angle is 128 × 1,536 × 2 B = 393,216 B = **268 UDP datagrams** at 1,472 B
  payload (MTU 1500, IPv4 + UDP headers).
- Receiver uses `recvmmsg()` with a preallocated `mmsghdr` batch (32–64 slots),
  `SO_RCVBUF` raised, one `memcpy` per datagram into the ring staging buffer.
- No jumbo frames, no `SIGIO`, no allocation in the hot path; drops are counted.
- At 5 angles / 12.7 FPS the rate is ~17k datagrams/s; at 1 PW / 63.6 FPS it is
  ~17k/s as well, so the receiver budget is flat across `N_pw`.

## Open items

1. Ratify the Q formats above, in particular the Q26.6 → Q28.4 radix step.
2. Ratify the 0.235 dB/LSB compression curve (and the 0.47 dB/LSB debug mode).
3. Accumulator placement: per-angle SDRAM RMW is budgeted at 12.7 FPS, but a fabric
   column tile (16 columns × 768 depths × int32 = 49 KB ≈ 39 M10K) would remove it at
   high `N_pw` — decide only if a mode needs it.
4. Physiological tracking on Core 1 or fabric, and whether 64 KB OCRAM is enough.
