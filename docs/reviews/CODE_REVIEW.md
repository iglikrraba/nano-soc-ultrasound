# nano-soc-ultrasound — CODE REVIEW

Companion file: `DESIGN_REVIEW.md` (architecture, budgets, decisions).
This file is about the **implementation**: the reference models, the RTL, the software,
the tests, and the specific defects and traps in them.

**Resolution status — 2026-11-19 (Step 2).** This review was written against `main`
@ `3531525` with two unmerged branches. Both merged (ADR-0002/0003 as amended), and the
Step-2 changes close: **C16.1** (byte-offset check), **C16.2** (1,792 everywhere),
**C16.4** (envelope 36 → 18), **C16.5** (rounding contract now in
`cpcw-datapath.md` and RTL invariant #9), **C16.7** (128-channel `das_lane` fixture),
**C16.8** (`(j+1) mod 256`), **C16.9** (`poll_once` accepted-only), **C16.10** (4 MiB
window, moved selectors), **C16.11** (wrap-safe `frame_seq`), **C16.14** (`sw/core1`,
the driver and the HPS C++ all cross-build; NEON runs under `qemu-arm`), **C16.15**
(no `kSamples` rewrite) and **C16.16** (docstring now quotes the measured table).
Sections below are left as written so the reasoning survives; only the factual
corrections that would still mislead a reader are edited in place.

Line counts at `main`: `host/ref_fixed.py` 1,042 · `host/ref_fp64.py` 488 ·
`host/dataset.py` 428 · `host/probe.py` ~900 · `rtl/dsp/sqrt_pipe.vhd` 156 ·
`sw/hps/app/udp_ingest.cpp` 525 · `sw/hps/driver/us_beamformer.c` ~760 ·
`sw/hps/neon_baseline/cpwc_neon.cpp` ~450.

---

## C0. How to read this, and what to attack

The project's own rule, and the one to hold it to: **prove the bug before fixing it** —
a failing test that fails for the stated reason comes first.

Authority order: measurement > `ref_fixed.py` > `ref_fp64.py` > documents > comments.
The RTL is judged against `ref_fixed`; `ref_fixed` is judged against `ref_fp64`.

The five highest-value things to attack in this file:

* **C16.1** — the C++ receiver's completeness test is *index*-based, not byte-coverage,
  while the docs (and the Python assembler) say coverage. A short or misaligned datagram
  can mark an angle complete with bytes missing.
* **C16.2** — software on `main` is built for `n_ax = 1,536` against a 1,792 fabric
  slice, and the mmap window cannot hold a 5-angle frame. Fixed on a branch; confirm the
  merge.
* **C16.5** — every rounding path uses an arithmetic right shift, which rounds negatives
  toward −∞, not to nearest. Immaterial in amplitude but the RTL must reproduce *the
  same* asymmetry or parity will drift.
* **C16.7** — the `das_lane` vector fixture is 6 pixels × 4 elements with a magic index;
  it does not exercise 128 channels, taps above 255, or a real aperture.
* **C16.10** — `us_beamformer_uapi.h` declares a 2 MiB mmap window whose selectors are
  `0x0`/`0x200000`/`0x400000`. Raising the window to 4 MiB without moving the selectors
  aliases the accumulator onto the RF arena. ADR-0003 says so; verify the branch does it.

---

## C1. What actually exists

```
host/          Python reference models, metrology, probe emulator      (97 tests)
rtl/           ONE entity: dsp/sqrt_pipe.vhd
tb/            sqrt_pipe_harness.vhd, test_sqrt_pipe.py
sim/           smoke/ (harness self-test), sqrt_pipe/ (GHDL+cocotb)
quartus/       nano_soc_us.{qpf,qsf,sdc}, top/blink_top.vhd
sw/include/    us_csr_map.h, us_beamformer_uapi.h
sw/core1/      FreeRTOS app, linker script, MMU tables, GIC, trampoline
sw/hps/app/    udp_ingest.{hpp,cpp}, udp_ingest_test.cpp, uapi_abi_test.cpp
sw/hps/driver/ us_beamformer.c, .dts, Makefile
sw/hps/neon_baseline/ cpwc_neon.{hpp,cpp}, cpwc_neon_test.cpp
docs/          architecture, ADR 0001–0003, board notes, datasheet corpus, journal
```

**What does not exist**: any datapath RTL other than `sqrt_pipe`. No ring, no lane, no
delay engine, no accumulator, no Hilbert, no envelope, no log LUT, no CSR block, no AXI
master, no top-level datapath. `blink_top` is the only fitted design.

That asymmetry is the single most important thing to know when reviewing the code: the
Python models are far ahead of the RTL, so most code review is *specification* review.

---

## C2. The verification chain, and how parity is actually computed

```
ref_fp64  (float64 truth)  ──judged by──▶  ref_fixed (integer model)  ──judged by──▶  RTL
                                        ▲                          ▲
                                        │                          │
                              PICMUS + in-vivo frames      isqrt / das_lane / hilbert_log
                                                           vectors exported from ref_fixed
```

The parity comparison is **display-to-display**, not RF-to-RF. Both paths:

1. beamform with the same angles, grid, F# = 1.5 and the same aperture weights;
2. the float image is multiplied by the **row z-gain that the fixed path baked into its
   weights** (`img64 * geo.gain`), so aperture normalisation is identical;
3. `abs()` → envelope;
4. 60 dB log compression → 0…255;
5. PSNR and Pearson on the uint8 image, with the first/last 8 samples dropped on
   **axis 1 — the axial (`nz`) axis, which is where the Hilbert transient lives**.
   The image array is `(nx, nz)` with `x` first, so this is `img[:, 8:-8]`, not the
   lateral axis. Dropping lateral columns would hide a real aperture-edge error.

`ref_fp64` runs with `analytic="image"` and `normalize=False`. That combination is the
whole point: it is the fabric's *own* algorithm in float, not the best possible
beamformer. Comparing against `analytic="channel"` would measure a design difference,
not a quantisation error.

The fixed path's display is peak-relative, so the CSR barrel shift cancels in the
comparison. A raw **amplitude** comparison must use `FixedResult.envelope` (which undoes
`2**env_shift`), not `env_mag` — otherwise a 75-angle frame reports a 4× error. This is
documented in the `envelope` property and is the kind of thing that silently produces a
wrong conclusion.

---

## C3. `host/ref_fixed.py` — the exact integer operations

This file is the specification of record. These are the load-bearing formulas; each
must appear verbatim in integer form in the RTL.

**Transmit leg** (`_tx_q6`), Q6 samples, `(nx, nz)`:

```python
tx = (z_q6 * cos_q21 + (x_q6 - xc_q6) * sin_q21 + (1 << 20)) >> 21
```

Two multiplies per *pixel* (not per channel), one rounding constant, one arithmetic
shift. `cos_q21 = round(cos θ · 2²¹)`.

**Absolute sample index** (`_das_slab`), UQ12.6:

```python
s    = r_q6 + tx_q6
tap  = s >> 6
frac = s & 63
```

**Ring bank selection** (`ring_pair`) — the entire point of Odd/Even:

```python
j = tap >> 1                       # 0 … 255
if tap is even: a = even[j],  b = odd[j]
if tap is odd : a = odd[j],   b = even[(j+1) mod 256]
```

A pair never comes from one bank. `tap = 510` (even, `j = 255`) is the last legal
address; its `(j+1)` address wraps to `even[0]` and the mux does not select it. `tap =
511` would need `even[256]`, which does not exist.

**2-tap interpolation** (`interp_q4`), Q15.0 → Q15.4 (kept for comparison; the adopted
lane output is `interp_q3`, Q15.3, factor of the same relation with `>>3`):

```python
f15 = frac << 9                                    # Q1.15 weight
v   = (a * (32768 - f15) + b * f15 + (1 << 10)) >> 11
```

The `>> 11` carries the 15-bit weight and the ×16 of Q15.0 → Q15.4. Endpoints:
`frac = 0` ⇒ `v = a·16` exactly; `frac = 63` ⇒ `f15 = 32256`, `v = (512a + 32256b + 1024)
>> 11 = 0.25a + 15.75b`. Linear and exact at both ends — asserted by
`test_interpolation_hits_both_end_points`.

Overflow check: `a`, `b` ≤ 32767 in magnitude, and `a(32768−f15) + b·f15` is a convex
combination bounded by `32768·max(|a|,|b|) ≤ 1.074e9 < 2³¹`. No int32 overflow, but it
is close enough (2× headroom) that the RTL should use the same 20-bit `rf_i` port.

**Apodisation index** (`prepare_geometry`), `half = z/2F#`:

```python
f2     = round(2F# · 4096)                          # Q12
inside = (|dx| · f2) <= (z << 12)                   # |dx| <= z/2F#
index  = min(63, (|dx| · f2) // (z · 64))
w      = LUT[index]                                 # 64-entry Q1.15 Hann
```

Dimension check: `|dx|/(z/2F#) · 64 = dx_q6·2F#·64/z_q6`, and the code computes
`dx_q6·(2F#·4096)/(z_q6·64)` — identical, because 4096/64 = 64. `LUT[0] = 32767` exactly
and the last entry is the near-zero edge, not zero.

**Row z-gain** — the aperture normaliser that makes Σ`apod` = 1 at the array centre:

```python
raw = Σ_e w[ixc, e]                                 # sum over channels at centre column
g   = min(32767, (1 << 30) // raw)
w'  = min(32767, (w * g) >> 15)
```

This is why the parity comparison must scale the float image by the same `g`. Without
it the two paths differ by the aperture sum, which varies with depth by ~7×
(0.0256 … 0.18).

**Accumulate** (Q15.4 × Q1.15 → Q26.6):

```python
sh  = 15 - (ACC_FRAC - INTERP_FRAC) = 15 - (6 - 4) = 13
acc = (v * w' + (1 << 12)) >> 13                    # summed over 128 channels
```

**Compounding** (Q26.6 → Q28.4):

```python
comp = Σ_a (das_acc[a] >> 2)
```

**Hilbert** (Q28.4 × Q1.15):

```python
q = (Σ_j h[j]·x[n−(j−7)] + (1 << 14)) >> 15          # products promoted to int64
```

The promotion is **not optional**: `h·x` reaches 3.3e5 × 2e4 ≈ 6.6e9 > 2³¹ at 75 angles,
which wrapped in int32 and produced a 31 dB image with a 0.23 peak ratio. See C18 #17.

---

## C4. `ref_fixed.py` — tables, assertions, vector export

### Tables, all built at import time from floats and rounded once

| Table | Size | Format | Construction |
| --- | --- | --- | --- |
| Hann apodisation | 64 | Q1.15 | `0.5(1 + cos(π(i+½)/64))`, `q[0] = 32767` forced |
| Hilbert taps | 15 | Q1.15 | least-squares fit to `2Σg sin(ωk) = 1` over `[0.14, 0.36] f_s`, then `t₁ = 2¹⁴ + t₃ − t₅ + t₇` forces exact `2¹⁵` analytic gain |
| log₂ | 65 | Q3.12 | `log2(1 + i/64)`, last entry exactly 4096 |

The Hilbert fit is the interesting one: 4 unknowns (`t₁,t₃,t₅,t₇`), 256 frequency
samples, `np.linalg.lstsq` against `sin(ωk)`. Then one tap is *overwritten* to force the
analytic gain exactly, which is a deliberate deviation from the LS optimum of 2 LSB in
20,000 — the alternative (nudging a single side by ±1) would break antisymmetry.

### Assertions the model raises (not warns)

* `sqrt root exceeds 17 bits` — `r.max() > 2¹⁷−1`
* `sqrt radicand exceeds 33 bits` — `rad.max() > 2³³−1`
* `delay index <n> is before the record start` — negative delay
* `slab delay span <n> exceeds the 512-sample ring (max 510 …)`
* `ring window <base>..<base+511> runs past the record`
* `per-angle Q26.6 accumulator exceeded int32`
* `compounded Q28.4 accumulator exceeded int32`
* `Hilbert output exceeded int32`
* `env_pre did not fit 18-bit signed`
* `I²+Q² exceeded 37 bits`
* `dz = … exceeds λ/4 = …; the final-angle Hilbert aliases the carrier`

These are the model refusing to produce a result it cannot represent. That is the right
choice: a warning would have let the `uint16` bug through (C18 #19).

### Vector export (`--vectors`)

Three groups, each an `.npz` **plus** raw little-endian `.bin` per array for VHDL
`file` I/O, plus a manifest with widths and a SHA-256 per file. Determinism is the
contract: same seed (20261118), byte-identical output.

* `isqrt`: 14 edges + 256 squares + 4,096 random = **4,366** vectors, with both
  `y_floor` (before the rounding adder) and `y` (after).
* `das_lane`: 6 pixels × 4 elements, stage by stage.
* `hilbert_log`: 8 × 64 compounded image → I/Q → 19-bit magnitude → uint8.

Two defects this export found are in C18 (#21, #22). One is still visible in the code:

```python
edges = np.array([0, 1, 2, 3, 4, 15, 16, 17, _RADICAND_MAX, _RADICAND_MAX - 1,
                  1 << 32, (1 << 32) + 1, 1234567890, 0x1FFFFFFFF], np.int64)
```

`0x1FFFFFFFF` equals `_RADICAND_MAX`, so the list contains a duplicate. Harmless, but it
means the "14 edges" are really 13 distinct values — and the boundary it was meant to
add (`2³³−1` vs `2³³`) is already covered by `_RADICAND_MAX`.

---

## C5. `host/ref_fp64.py` — truth model and metrology

Deliberately a *reference*, not the best beamformer: float64 delays, continuous Hann
apodisation, dynamic receive F# = 1.5, no quantisation.

Options that exist because they were needed to settle an argument:

| Option | Values | Why it exists |
| --- | --- | --- |
| `interpolation` | `nearest` / `linear` / `cubic` (Catmull-Rom, a = −0.5) | `linear` matches the fabric; `nearest` was the artefact that produced the bogus 34.6× sign ratio |
| `analytic` | `channel` / `image` | `channel` is highest fidelity, `image` is what the fabric does; the gap between them is the λ/4 constraint |
| `tx_sign` | `+1` / `−1` | the sign experiment, kept as a regression |
| `offset` | `zero` / `initial_times` / `t0_centre` / array | the time-base experiment, kept as a regression |
| `normalize` | bool | must be `False` for parity, so the fixed path's z-gain can be applied explicitly |

Metrology definitions (these matter, because they are quoted in every result table):

```python
cnr_db      = 20·log10(|mean_b − mean_a| / sqrt(var_a + var_b))
gcnr        = 1 − Σ_k min(p_a[k], p_b[k])        # 128 common bins
contrast_db = 20·log10(mean_a / mean_b)
speckle_snr = mean / std                          # Rayleigh → 1.91
```

gCNR is the metric to quote: PICMUS-group CNR is only 3–5 dB for a clean cyst in
Rayleigh speckle, while gCNR separates 0.98 from 0.28 on the sign test.

`PICMUS_CYSTS` are the **measured** −6 dB extents, not the physical cyst radii: the
elevational slice thickness inflates them. Using the physical radius would put the ROI
partly outside the anechoic region and understate contrast.

---

## C6. `host/dataset.py` — schema handling

Reads `zea` HDF5 directly with `h5py` (the `zea` package drags 56 dependencies — keras,
scikit-image, scikit-learn — for one file; rejected).

Handled shapes: `(n_frames, n_ang, n_ax, n_el, 1)` and `(n_ang, n_ax, n_el)`, reduced by
stripping trailing and leading singleton axes until 3-D, then asserted. Units SI
throughout.

**The transmit filter** is the load-bearing part:

```python
is_plane_wave = (focus_distances == 0) | isposinf(focus_distances)
is_focused    = isfinite(fd) & (fd != 0)
```

`open_zea(tx=...)`:

* `"auto"` — plane waves only **if the track mixes** the two; everything otherwise.
* `"plane_wave"` — plane waves only; raises if there are none.
* `"all"` — the whole axis; the caller owns the mask.

`"auto"` is the default because `tue-carotid` mixes 128 focused + 21 plane wave and
nothing may be dropped silently. A mixed file says so in `notes`.

**`t0_model_error(remove_constant=True)`** subtracts the per-angle mean residual before
taking the max. That is the correct test, and it is subtle: the delay law only ever uses
`t0[e] − t0[e']`, so a per-angle constant (a vendor's leading-edge reference) is
harmless. Reporting the raw residual would flag `tue-carotid` as non-compliant when it
is not.

The 2-sample tolerance (`err.max() > 2.0/fs`) is what turns a real mismatch into a note.

---

## C7. `host/probe.py` — emulator and reference receiver

Two jobs: it is the *sender* for the real receiver, and it is the *reference
implementation* of reassembly.

**Header mirroring.** The wire format is defined in `sw/hps/app/udp_ingest.hpp`, not
here. `probe.py` mirrors it and `tests/test_probe.py` compiles a translation unit
against the real header to compare `sizeof`, every `offsetof` and every constant — so
the two cannot drift. This is the strongest interface test in the project.

**Pacing** is per **angle slot**, not per frame, because that is what the fabric does:
one angle is `25.17e6 / 1.6e9 = 15.73 ms`, so a frame is `N_pw` slots and the frame rate
is derived (63.6 / 21.2 / 12.7), never typed in. Deadlines are absolute
(`t0 + slot·period` on `time.perf_counter_ns()`), so one late send does not shift every
later one. The last 200 µs of each wait is a spin. Tested with a scaled period *and*
with the real 15.73 ms in a 3-angle frame, so "absolute deadlines do not drift" is
measured rather than asserted.

**Reassembly is coverage-based**: merged byte spans must reach `n_ax·n_el·2`, so a drop
is reported as an exact byte range and a duplicate is counted. A reversed 319-datagram
stream still reassembles (with 318 `out_of_order`); a lost chunk is exactly one gap.

This is where the C++ receiver differs — see C16.1.

---

## C8. `rtl/dsp/sqrt_pipe.vhd` — the only datapath RTL

156 lines, one entity, generic widths. Two instances: DAS 33→17, envelope 37→19 (on
`main`; 37→18 on the branch, see C16.4).

### Algorithm

Radix-2 **restoring** integer square root, one 2-bit radicand pair per stage, MSB pair
first:

```
rem   <- rem*4 + pair
trial <- root*4 + 1
if rem >= trial: rem <- rem − trial; root <- root*2 + 1
else           :                     root <- root*2
```

Restoring, not sign-only non-restoring: a sign-only digit selection needs a *normalised*
radicand, and `dx² + z²` is not normalised — the near field has leading zero pairs, and
a sign-only rule miscounts on them. The restore costs one 2:1 mux on the remainder
register and zero DSP blocks. This argument is in the file header on the branch and is
the kind of thing that is easy to get wrong by following a textbook.

### Widths

```vhdl
constant c_pairs    : natural := 2 * c_root_bits;        -- 34 for 17 bits
constant c_pad      : natural := c_pairs - c_radicand_bits;
constant c_rem_bits : natural := c_root_bits + 3;        -- 20 for 17 bits
```

`rem < 2·root + 1 ≤ 2^(k+1)`, so `4·rem + pair < 2^(k+2)` and `k+2` bits hold every
stage. Stage 0 is combinational: `p(0).radicand <= resize(unsigned(x), c_pairs)`.

**The alignment is load-bearing.** The radicand is **right-aligned** (zero-extended at
the *top*), so the pairs are `(x32,x31) … (x1,x0)` — exactly `(x >> 2·stage) & 3` in
`ref_fixed`. Left-aligning instead multiplies the radicand by two and yields `sqrt(2x)`.
That bug happened; see C18 #21. The comment in the file now says which way the pad goes.

### Rounding, for free

After `c_root_bits` stages the remainder register holds **exactly** `x − r²`. So
`(r+½)² ≤ x ⇔ x − r² ≥ r + ¼ ⇔ rem > r` with integers:

```vhdl
if p(c_root_bits).remainder > resize(p(c_root_bits).root, c_rem_bits) then
  round_r <= p(c_root_bits).root + 1;
```

One comparator, one increment, **zero DSP blocks**. A multiplier for `r·r` would be one
DSP block per lane for nothing.

### Reset and latency

Synchronous, active-low, clears **every** stage, so the first `valid_out` after reset
depends only on cycles since reset. Latency `c_root_bits + 1` clocks (17 recurrence
stages + the rounding register). One result per clock, no stalls.

### Harness and cocotb

`tb/sqrt_pipe_harness.vhd` elaborates both widths at once, which makes "the same entity
serves the envelope" executable rather than a claim. `tb/test_sqrt_pipe.py`, four tests:

1. `all_4366_vectors_back_to_back` — asserts the vector count is exactly 4,366, drives
   them continuously, checks `y_floor` **and** `y` at both instances.
2. 522 vectors through the 37→19 instance.
3. A random valid/bubble pattern across a **mid-stream synchronous reset**, against a
   Python model that marks any source in `s < r <= s + LAG` as killed.
4. Latency: `valid_out` low for `LATENCY−1` cycles, then high.

### The latency trap (worth reading twice)

```python
LATENCY = ROOT_BITS + 1     # 17 recurrence stages + the rounding register
LAG     = LATENCY - 1       # capture edge is the first of the LATENCY edges
```

`LATENCY = 18` clocks from `valid_in` to `valid_out`, but the result driven in cycle *t*
is observed in cycle *t + 17*. A model using `LAG = 18` fails on the first non-constant
vector — and a **single held vector hides the error entirely**, which is why the test
drives a continuous stream rather than one vector at a time.

---

## C9. `sw/hps/app/udp_ingest.{hpp,cpp}`

525 lines of C++17. Header: the 32-byte packed `RfPktHdr` with `static_assert(sizeof ==
32)` and `static_assert(kRfHdrLen + kRfDataMax == kUdpPayloadMax)`. Constants derived,
not hard-coded: `kPktPerAngle = ceil(kRfBytesPerAngle / kRfDataMax)`,
`kMaskWords = (kPktPerAngle + 63)/64`.

### The receiver's design

* `recvmmsg()` over a preallocated `mmsghdr` batch (32 default, 1…256), `MSG_WAITFORONE`,
  one `iovec` per slot into a 2,048-byte-per-slot buffer. No allocation, no syscall per
  packet, one `memcpy` per datagram straight into its final slot.
* **Double-buffered frames** (`std::array<RfFrame, 2>`, 5 × 448 KiB = **2.19 MiB**
  each at the ratified 1,792-sample slice): the callback sees the finished frame while
  the next one fills. `start_frame` writes into `frames_[1 − active_]` then flips
  `active_`, which is correct but worth tracing once.
* **Metadata-only reset**: `start_frame` memsets `rx_mask`/counters but **not** the
  448 KiB of RF. Zeroing would be 2.19 MB per frame = 28 MB/s at 12.7 FPS for no
  benefit, because every slot is fully overwritten by a complete angle and a partial
  one is flagged instead of used.
* **Publish on the last angle** (`angles_done == n_pw`), not on the next `frame_seq`:
  the final frame of a stream is never followed by another one, so waiting would strand
  it.
* **Stale/late packets** are counted and dropped; a forward `frame_seq` jump counts the
  frames nobody delivered.

### Validation, in order

```cpp
len >= 32
magic == 'USRF', version == 1
payload_len <= 1440 and len >= 32 + payload_len
n_ax == kSamples, n_el == kElements
pkt_count == kPktPerAngle, pkt_index < pkt_count,
byte_offset even, byte_offset + payload_len <= kRfBytesPerAngle
n_pw in {1,3,5}
angle < kMaxAngles && angle < cur->n_pw && angle < h.n_pw      // in slot_for
```

Every rejection increments `bad`. **What is not checked**: that `byte_offset` agrees with
`pkt_index`. See C16.1 — this is the most substantive finding in the C++.

### The two findings worth keeping

* **`recvmmsg()`'s timeout does not cover the first datagram.** The `timeout` argument
  applies only to messages *after* the first; the first receive uses `SO_RCVTIMEO`, which
  is infinite by default. A receiver that passes a timeout and gets no traffic blocks
  forever. `open()` sets both, with the reason in a comment.
* **`SO_RCVBUF` is capped by `rmem_max`** — 212,992 B (≈139 datagrams) on this host — so
  a 319-datagram burst outruns it. `rcvbuf_achieved()` reports the real value rather than
  pretending the request succeeded.

---

## C10. `sw/core1/` — GIC, MMU, boot

`core1_gic.c` is the most carefully argued file in `sw/`, and the reasoning is worth
preserving:

* **No `GICD_CTLR` write, ever.** Core 0 owns the distributor.
* **No read-modify-write of a shared distributor word.** `GICD_ICFGR` packs 16 IDs per
  32-bit word, so an RMW races Core 0 configuring a neighbouring SPI.
* Instead, `core1_gic_enable_spi` **reads** `ICFGR` and **refuses** (`return -1`) if the
  SPI is not level-sensitive, turning a silent edge-triggered misconfiguration into a
  boot-time error. The reset value of `ICFGR` for every SPI is 0 = level, which is what
  `f2h_irq0` needs, so not writing it is the correct action.
* `IPRIORITYR`/`ITARGETSR` are byte-accessible, so a byte write touches exactly one ID —
  no RMW, no clobbering a neighbour.
* Enable is write-1-to-set (`GICD_ISENABLER + 4·word`, `1 << bit`), so a 0 bit leaves
  every other ID alone.
* PPIs (16…31) *are* banked per CPU, so an RMW of `ICFGR` there cannot affect Core 0.
* `core1_gic_eoi` writes back the **whole IAR value**, preserving the CPU-ID field —
  writing only the ID is a classic bug.

Two things a reviewer should check that are *not* in this file:

* **No `DSB`/`ISB` around the GIC writes.** On Cortex-A9 with device memory the writes are
  ordered per peripheral, and the FreeRTOS ARM_CA9 port inserts barriers around
  enable/disable, but the ack→handler→eoi sequence usually wants a `dsb` before `EOIR`.
* **`core1_gic_ack` returns the raw IAR.** The caller must mask to 10 bits and handle the
  spurious ID 1023. That contract is not stated in the header, and it is the kind of
  thing that bites once and then is never forgotten.

`mmu_core1.c` builds a 16 KiB L1 table plus a 1 KiB L2 table. The finding recorded in
`sw/README.md` is a real constraint: **OCRAM (`0xFFFF0000`) and the GIC
(`0xFFFEC100`/`0xFFFED000`) both live in the top 1 MiB**, so that megabyte cannot be a
single section and needs 4 KiB pages; the rest of the map is sections.

`core1_ocram.ld` and `boot_trampoline.S` implement the `WFE` handoff: the image replaces
U-Boot's parking loop and waits for `CORE1_GO_MAGIC` at `0xFFFFFCC0` before touching
DDR. **Never compiled** — no ARM toolchain on this host.

---

## C11. `sw/hps/driver/` and the UAPI

`us_beamformer.c` (~760 lines): a platform driver with

* 12 ioctls under magic `'B'` (`GET_INFO`, `GET_STATS`, `RESET_STATS`, `SET_NPW`,
  `SET_ANGLES`, `SET_GAIN`, `SET_LOG_MODE`, `GET_FRAME`, `WAIT_FRAME`, `START`, `STOP`,
  `SET_DROPS`),
* three mmap arena selectors, decoded with `off & ~(US_MMAP_WINDOW_SIZE − 1)`,
* a sysfs `n_pw` attribute,
* an IRQ handler, a `poll()` implementation, and `us_bf_program_angles`,
* `us_bf_pool_init` per arena, with `dev_warn` if the kernel mapping fails (mmap still
  works, because the pools are `no-map`).

`struct us_info` carries `samples = 1792` on the branch and `1536` on `main`; the
driver's probe-time geometry check covers `LATERAL`, `DEPTH` and `SAMPLES`, so a fabric
built against the old slice **refuses to probe** rather than skewing every pool offset.

**[CHECK C16.10]** On `main`, `US_MMAP_WINDOW_SIZE = 0x00200000` (2 MiB) with selectors
`0x000000` / `0x00200000` / `0x00400000`. That is internally consistent, but 2 MiB cannot
hold 5 × 448 KiB = 2,240 KiB. ADR-0003 raises the window to 4 MiB — and warns that the
accumulator selector must then move off `0x200000`, because `0x200000 & ~0x3FFFFF == 0`
would alias the RF arena. Verify the branch did both.

**Never compiled.** No kernel headers or cross compiler on this host; the code is written
against the 6.12 API and reviewed only.

---

## C12. `sw/hps/neon_baseline/`

`cpwc_neon.cpp`: a CPU implementation of the same datapath, as the number the fabric has
to beat and as a cross-check of the delay law. Structure: `z_for_depth`,
`x_for_lateral`, `x_for_element`, `set_theta`, `rf`, `block_q26_6` (two variants,
scalar and NEON), `beamform_angle`, `beamform`, `synthesize_point_target`.

8 test cases pass on the **scalar** path. **The NEON path has never executed** — the host
is x86-64. Treat "NEON works" as unproven.

---

## C13. Quartus SDC and QSF as code

The SDC is Tcl and **checks itself**, which is unusual and worth copying:

```tcl
set clk_100 [get_clocks -nowarn {*PLL_OUTPUT_COUNTER|divclk}]
if {[llength $clk_100] == 0} { ... fallback for the classic altpll name ... }
if {[llength $clk_100] != 1} { post_message -type critical_warning ... }
elseif {abs([get_clock_info -period $clk_100] - 10.0) > 0.001} { post_message ... }
```

Quartus 25.1 names the derived clock
`pll|auto_generated|generic_pll1~PLL_OUTPUT_COUNTER|divclk`. Matching it by wildcard and
then **verifying the period is 10.000 ns** is the right pattern: an implementation name
is not a contract, but a period is.

Two false paths, both justified in the file:

* `set_false_path -to [get_ports {LED[*]}]` — the LED pad costs **6.8 ns** at the slow
  85 °C corner and would be the critical path of a trivial design. Everything up to the
  last register stays timed.
* `set_false_path -from [get_ports KEY0]` — asynchronous push-button captured by 2-FF
  synchronisers; a real input delay would be fiction.

**No `set_clock_groups`**, and the reason is stated: `clk_100` is *derived* from
`clk_50`, so the two are synchronous by construction; declaring them asynchronous would
delete the only inter-clock analysis the design has. That comment is load-bearing —
someone will "clean it up" otherwise.

QSF traps encoded as assignments: `RESERVE_ALL_UNUSED_PINS "AS INPUT TRI-STATED"` (the
board has level shifters and HPS nets on unused pins), explicit `3.3-V LVTTL` on every
pin (the fitter defaults to 2.5 V), and explicit `CURRENT_STRENGTH_NEW "8MA"` +
`SLEW_RATE 0` on the LEDs (left implicit, the fitter reports incomplete I/O
assignments).

ALTPLL via `altera_mf`: component defaults (`clk0_counter => "g0"`) are invalid for
Quartus 25.1 and produce 22 `MGL_INTERNAL_WARNING`s; `"C0"` + `"UNUSED"` +
`feedback_source => "CLK0"` clears them. There is no `ip-generate` in Lite.

---

## C14. Test inventory

### `host/` — 106 cases (was 97 before Step 2 added 9 arithmetic/ring tests)

| File | Functions | What it covers |
| --- | --- | --- |
| `test_ref_fixed.py` | 30 | isqrt exactness over the range and the port bound; LUT shapes; Type-III antisymmetry and exact unity gain at `f_s/4`; int64 promotion; `ring_pair` always crossing banks; interpolation endpoints; delay lane vs the float law; aperture normalisation; log mapping; barrel shift; ring window on PICMUS and at 31.25 MHz; **parity N_pw 1/3/5**; **parity all 75 angles**; deep-cyst ROI; vector determinism and manifest coverage |
| `test_probe.py` | 27 | geometry constants; **Python header == C++ struct byte for byte**; roundtrip; derived row/slab offsets; malformed-datagram rejection; 319 contiguous datagrams; frame-end flags; chunking guards; derived frame rates; pacer deadlines and drift; out-of-order; gap; missing-final-datagram; duplicates; two-angle rejection; loopback bit-identity (1/3/5 angles); **live loopback into the compiled C++ receiver**, including a `kSamples`-rewritten build |
| `test_dataset.py` | 14 | PICMUS 5-D float32; carotid 4-D int16 with derived `t0`; missing scan group; slicing and angle subset; shape rejection; PICMUS geometry and `t0` model; mixed focused+plane-wave filtering; focused-only track; `focus_distances` shape; **carotid is 128 focused + 21 PW**; the delay law up to a constant; the 2,176 record and 1,792 slice; ring spans on real delays; `ref_fixed` vs `ref_fp64` on a real frame |
| `test_ref_fp64.py` | 10 | delay law focuses a scatterer; wrong sign misses it; interpolator ordering; short-record clipping; ROI areas; gCNR limits; CNR/contrast symmetry; log range; PICMUS cysts and the zero time base; **image-domain Hilbert needs λ/4** |
| `test_smoke.py` | 5 | numpy/scipy/h5py/matplotlib import and roundtrip; package import |

Dataset-backed tests **skip** when `data/` is absent, so the suite runs on a clean
checkout but the load-bearing parity tests do not.

### `sim/`

* `sim/smoke` — 3 tests (directed, randomised, synchronous reset). The harness self-test:
  it proves GHDL + cocotb work before any RTL does.
* `sim/sqrt_pipe` — 6 tests, 4,366 + 522 vectors, bubbles, mid-stream reset, latency
  and the rounding-overflow edge. ~5 s.

### C++ (`sw/`)

* `sw/core1/test` — GIC (5 cases against a fake register file, including the
  mis-configured-edge case) and MMU tables.
* `sw/hps/app check` — 13 cases (byte coverage, accepted-only `poll_once`, wrap-safe
  frames) + the UAPI/CSR ABI test.
* `sw/hps/app/uapi_abi_test.cpp` — struct sizes and the arena-fits-one-window assert.
* `sw/hps/neon_baseline check` — 10 cases; scalar on x86-64, and the same binary built
  for ARMv7 NEON under `qemu-arm` (checksum-identical).

---

## C15. Repository state at hand-off

`main` now contains both branches, plus Step 2:

```
main  feat/sw-sync-and-cross + feat/rtl-sqrt-pipe merged (--no-ff)
      Step 1  884f1b6 / 7ba0110   UAPI 4 MiB, sqrt_pipe generics, 1,792 everywhere
      Step 2  Q2.21 ANGLE_COS_SIN, LOG_REF_PEAK, circular ring, 19-bit rf_i
```

`feat/rtl-sqrt-pipe` renames the generics (`ROOT_BITS`, `RADICAND_BITS`,
`ROUND_TO_NEAREST`), corrects the envelope instance to 37→18 with a high-bit contract
check, adds a real testbench, and documents why restoring beats sign-only
non-restoring.

`feat/sw-sync-and-cross` adds ADR-0003 (CSR map, UAPI, pools, wire format ratified),
moves `n_ax` to 1,792 everywhere (`kPktPerAngle` 274 → 319), grows the carve-out to
8 MiB and the mmap window to 4 MiB, adds `core1_libc.c`, and reworks `cpwc_neon.cpp`
against the corrected delay law.

Step 2 changes the CSR contract (major version 2): the kernel writes Q2.21
`ANGLE_COS_SIN`, the envelope is 36 → 18 with an explicit clamp, the ring is circular
with a per-row watermark, `rf_i` is 19-bit Q15.3, and the Hilbert band is
`[0.14, 0.43]`. See `docs/plans/pre-rtl-master-plan.md` and
`docs/journal/2026-11-19.md`.

---

## C16. Code check items

**[CHECK]** = two things disagree; **[GAP]** = nothing covers it; **[OPEN]** = undecided.

### C16.1 **[CHECK]** Completeness is index-based, not byte-coverage

`handle_datagram` marks a bit for `pkt_index` and increments `received`; an angle is
complete when `received == kPktPerAngle`. Nothing verifies
`byte_offset == pkt_index · 1440` (mod the last packet), and a datagram with
`payload_len == 0` is accepted and counts toward `received`.

So a stream that sends all 319 indices with **zero-length payloads**, or with the wrong
`byte_offset`, marks the angle complete with an empty buffer. `probe.py`'s assembler does
the opposite: it merges byte spans and requires coverage of `n_ax·n_el·2`.

ADR-0003 says the receiver "reassembles by **coverage** (a `pkt_count`-bit mask per
angle)". A `pkt_index` mask is not byte coverage.

**Resolution, in order of preference:** (a) assert
`byte_offset == pkt_index * kRfDataMax` in validation and reject otherwise, which makes
the mask a genuine coverage proof because `pkt_count` is derived from `kRfBytesPerAngle`;
or (b) track `payload_bytes` and require it to equal `kRfBytesPerAngle` before publishing.
Either is a two-line change. As written, the C++ is trusting a field it could check.

### C16.2 **[CHECK]** `n_ax = 1,536` on `main` vs 1,792 everywhere else

`sw/include/us_csr_map.h`: `US_SAMPLES_PER_CHANNEL 1536`, `US_CSR_SAMPLES /* 1536 */`,
`US_RF_BYTES_PER_ANGLE 393,216`. `udp_ingest.hpp`: `kSamples = 1536` →
`kPktPerAngle = 274`. `us_beamformer_uapi.h`: `samples = 1536`, window 2 MiB.
`us_beamformer.c`: pool sizing and probe-time checks from the same numbers.

Every host-side document says 1,792 / 448 KiB / **319** / 2,240 KiB.

Consequence if left: software writes 384 KiB per angle into a pool the fabric reads as
448 KiB — a silent 64 KiB/angle skew between `F2S_0` and the accumulator — and a 5-angle
frame (2,240 KiB) cannot be mapped through a 2 MiB window.

Fixed on `feat/sw-sync-and-cross`. Until it merges, `test_probe.py` compiles the same
receiver twice, once with `kSamples` rewritten to 1,792. **Verify the merge, not the
branch.**

### C16.3 **[CHECK]** The `uint16` root — a real bug, now fixed, worth understanding

`ref_fixed.py` carried `r_q6` as `uint16` because the design table said `|dx| ≤ 512`
(which is true at 20.832 MHz, where one coordinate is 386 samples). At 31.25 MHz the
**aperture span** is 773 samples and the root reaches 1,049.8 > 65,535/64 = 1,024, so the
first in-vivo frame raised `sqrt root exceeds uint16`.

Now `uint32` with a check against `ROOT_BITS`. The RTL was already 17 bits, so nothing
changed in fabric — but the model bug was real, and only in-vivo data found it.

The lesson generalises: **`dx` is the difference of two coordinates, so its bound is the
aperture span, not one coordinate's range.** Anywhere that bound appears, check which one
is meant. (`DESIGN_REVIEW.md` §D8.1 shows the same confusion in the prose, harmlessly.)

### C16.4 **[CHECK]** Envelope sqrt: 18 stages in the model, 19 in the RTL

* `ref_fixed.py`: `ENV_SQRT_STAGES = 18`, `ENV_MAG_BITS = 19` — an 18-bit root into a
  19-bit port.
* `sqrt_pipe.vhd` header: "envelope: `c_radicand_bits => 37`, `c_root_bits => 19` …
  **18 significant root bits**".
* `sqrt_pipe_harness.vhd`: instantiates 19.
* `test_sqrt_pipe.py`: `ENV_ROOT_BITS = 19`, `ENV_LATENCY = 20`.

Check: `|I|,|Q| ≤ 2¹⁷` ⇒ `I²+Q² ≤ 2³⁵` ⇒ `sqrt ≤ 2¹⁷·⁵ = 185,364 < 2¹⁸ = 262,144`. **18
bits suffice.** Values agree either way (the recurrence is width-independent for
in-range inputs, and bits 36–37 are zero), but latency differs by one clock and the
19th stage costs ~79 registers.

The branch changes it to `ROOT_BITS = 18` and adds a check that radicand bits above
`2·ROOT_BITS` are zero — which the envelope range guarantees. Merge it, or change the
comment to "19 stages, 18 significant".

### C16.5 **[CHECK]** Arithmetic shifts round negatives toward −∞

Three places round by adding half an LSB and then shifting **arithmetically**:

```python
interp_q4:       (a*(32768-f15) + b*f15 + (1<<10)) >> 11
hilbert_fir_q15: (acc + (1<<14)) >> 15
log_compress_u8: 255 + ((delta*slope + (1<<15)) >> 16)
```

For positive values this is round-half-up. For negative values, `>>` floors, so
`(−0.5 LSB) + 0.5 LSB = 0 → 0`, i.e. the negative side rounds toward −∞ by up to half an
LSB — an asymmetric, value-dependent bias of half an LSB on negative samples.

Amplitude impact: half an LSB of Q15.4 in a Q28.4 accumulator, or half a code at
0.235 dB/LSB. Immaterial to the measured parity, and the measurements confirm it.

**But the RTL must reproduce the same asymmetry**, not "round half away from zero". If
the RTL adds the rounding constant and then takes an arithmetic shift, it matches by
construction. If someone implements round-half-away-from-zero in fabric, parity drifts
by a fraction of a code everywhere, which is exactly the sort of thing that costs a day
to diagnose.

**Resolved 2026-11-19:** `cpcw-datapath.md` and `AGENTS.md` RTL invariant #9 now state
the contract explicitly — `shift_right(signed_val + 2**(s-1), s)`, ties toward `+∞` —
and `interp_q4`'s `+2` is documented as `+0.125 LSB` of the Q15.0 input.

### C16.6 **[CHECK]** The model accepts radicands the port cannot take

`isqrt_nonrestoring(x, nbits)` permits `x < 2^(2·nbits)`, i.e. **2³⁴** for 17 bits, while
the RTL port is **33** bits (`c_radicand_bits = 33`). The exported vector set is asserted
against `RADICAND_BITS`, so the *test* is honest — but the *model function* is one bit
more permissive than the hardware, and `isqrt()` is also called from `prepare_geometry`
where the guard is `rad.max() > 2³³−1`.

That guard is present and correct, so nothing is broken. It is a latent trap: a future
caller of `isqrt()` that forgets the guard gets a model answer the RTL cannot produce.
Recommendation: default `nbits` to `ROOT_BITS` but assert `x < 2^RADICAND_BITS` inside
`isqrt()`, not only at the call sites.

### C16.7 **[GAP]** The `das_lane` vector fixture is thin

`export_test_vectors` builds a 6 pixel × 4 element fixture:

* `dx` values 0…40 Q6 samples, `z` 900…4,200 Q6;
* `base` derived as `tap[np.where(inside, 1, 0).astype(bool)].min()` — a magic element
  index 1 that a reader cannot reason about without simulating it;
* ring banks filled with uniform random int16 rather than a plausible RF field;
* no tap above 255, no 128-channel sum, no aperture edge, no saturation case.

It is enough to catch a structural error in the lane (as the alignment bug showed for the
sqrt), but it is **not** enough to sign off a `das_lane` RTL implementation. When that
entity exists, the fixture needs: a real aperture (128 channels), taps spanning 0…510,
the `tap = 510` boundary specifically, a channel at the aperture edge where `apod = 0`,
and a negative-RF case so the shift asymmetry of C16.5 is exercised.

**Resolved 2026-11-19:** the exported fixture is now **8 × 128**, with a real 0.3 mm
aperture, `rel` spanning 0…510 (explicit 510 and the wrapped `(j+1) mod 256` address),
`apod = 0` at the aperture edge, positive and negative RF, and the tie cases. The
cocotb test, when the lane lands, loads `das_lane_*.bin` and compares stage by stage.

### C16.8 **[CHECK]** `ring_pair` clamps a don't-care address

```python
j1 = np.minimum(j + 1, even.shape[0] - 1)
```

For `tap = 510`, `j = 255` and `j + 1 = 256` is out of range; the clamp makes it 255.
The comment says the mux never selects it (`tap` even ⇒ `b = odd[j]`). Correct, but the
RTL will not have this clamp unless someone writes it — the fabric will simply not
generate the address, or will generate 256 and read `even[0]` of a wrapped bank. Either
is fine; the two must agree. Worth a line in the RTL spec.

**Resolved 2026-11-19:** both now generate `(j + 1) mod 256`, which is what the fabric's
8-bit `k[8:1]` adder produces. The model wraps explicitly (no clamp), the exported
fixture poisons `even[0]` to prove the don't-care address is never selected, and the RTL
spec says the same in `cpcw-datapath.md`.

### C16.9 **[CHECK]** `poll_once()` returns datagrams received, not accepted

The header says "Returns the number of datagrams accepted, 0 on timeout, -1 on a fatal
socket error". The implementation increments `accepted` for **every** message `recvmmsg`
returned, including ones `handle_datagram` rejects as `bad`. No caller currently depends
on the distinction, but the contract and the code disagree, and the stats already track
`bad` separately.

### C16.10 **[CHECK]** mmap window vs selectors

See C11. On `main`: 2 MiB window, selectors `0x0`/`0x200000`/`0x400000` — consistent but
too small for 5 × 448 KiB. On the branch: 4 MiB window, so the accumulator selector must
move (ADR-0003 uses `0x400000` for the accumulator and `0x800000` for pixels). Check the
driver and the UAPI were both changed, because the mask
`off & ~(US_MMAP_WINDOW_SIZE − 1)` silently aliases when they are not.

### C16.11 **[CHECK]** `frame_seq` comparisons are not wrap-safe

`slot_for` compares `frame_seq == cur->frame_seq + 1` and `frame_seq > cur->frame_seq`
with plain `<`/`>` on `uint32`. At 12.7 FPS a wrap is 10.7 years away, so this is a nit —
but a wrap turns every packet into `late_packets` until restart, and the fix is one
subtraction. Same for `stats_.frames_dropped += frame_seq - cur->frame_seq - 1`.

### C16.12 **[CHECK]** Latency bookkeeping in the cocotb test

`LAG = LATENCY − 1`, and a single held vector **hides** an off-by-one. If you change
`LATENCY`, change it in `sqrt_pipe.vhd`'s comment, the test, and any RTL that consumes
`valid_out` — the pipeline does not carry a tag, so a consumer that miscounts will
silently associate results with the wrong pixel.

### C16.13 **[GAP]** No test crosses the Python↔RTL boundary except `isqrt`

The vector exporter produces `das_lane` and `hilbert_log` files that **nothing consumes
yet** (no such RTL exists). When the lane lands, the cocotb test must load
`das_lane_*.bin` and compare stage by stage, not just the final accumulator — a final-only
comparison cannot distinguish a wrong `frac` from a wrong `apod`, and both produce
"close" results.

### C16.14 **[GAP]** `sw/core1/` and `sw/hps/driver/` have never been compiled

No ARM cross toolchain and no kernel headers on this host. They are written against
FreeRTOS-Kernel 11 ARM_CA9 and the 6.12 kernel API, but "compiles" is an open claim. Any
review of them is a review of intent, not of working code.

### C16.15 **[CHECK]** The live C++ test patches the header at compile time

`test_probe.py` builds `udp_ingest` from a temporary copy with `kSamples` rewritten to
1,792, so the 319-datagram path is exercised before `sw/` lands the change. It is a
legitimate technique (it tests the *code*, not a fork) but it means the test passing does
not prove `main`'s `sw/` tree is consistent. Only the merge does that.

---

### C16.16 **[CHECK]** Two numbers in the `ref_fp64.py` docstring contradict the measured table

`host/ref_fp64.py` header:

> "The three-way test in `host/inspect_picmus.py` measures this (coherent envelope
> **6.8x** higher, cyst gCNR **0.87 vs 0.28** under the wrong offset)."

The measured table in `cpcw-datapath.md` and the 2026-11-18 journal says mean envelope
**1.00 vs 0.038** (26×) and cyst-0 gCNR **0.983** at zero offset vs 0.355 / 0.427 for
the two wrong offsets.

So 6.8× matches neither ratio, and 0.87 matches no measured value while 0.28 is cyst
**1**'s wrong-offset figure (0.283) paired with cyst **0**'s. The conclusion in the
docstring is right; the numbers backing it are from an earlier revision of the
experiment.

This is a docstring, not logic — but it is the file that defines the project's ground
truth, and a reviewer who checks the sentence against the table will (correctly) lose
confidence in both. Fix the sentence to quote the table.

**Resolved 2026-11-19:** the docstring now quotes the measured row (envelope 1.00 vs
0.038 / 0.033, gCNR 0.983 vs 0.355 / 0.427) and names the stale numbers as stale.

---

## C17. Measured results — the evidence the code works

### PICMUS parity (192 × 768, 5–35 mm, dz 39.06 µm, Hann, 2-tap linear)

| Angles | PSNR | Pearson | gCNR fixed/fp64 | Contrast fixed/fp64 | Amplitude rms |
| --- | --- | --- | --- | --- | --- |
| N_pw = 1 | **47.60 dB** | 0.9995 | 0.882 / 0.883 | −17.61 / −17.58 (Δ 0.03) | 0.99 % |
| N_pw = 3 | **47.82 dB** | 0.9996 | 0.931 / 0.931 | −19.70 / −19.66 (Δ 0.04) | 0.89 % |
| N_pw = 5 | **47.45 dB** | 0.9997 | 0.911 / 0.909 | −17.46 / −17.45 (Δ 0.01) | 0.88 % |
| all 75 (96 × 768) | **49.96 dB** | 0.9998 | 0.981 / 0.980 | −31.20 / −31.20 (Δ 0.00) | — |

Budget: PSNR > 45 dB, Pearson > 0.98, contrast within 1.5 dB, gCNR within 0.02.

### In-vivo carotid parity (int16, 1,792-sample slice)

| N_pw | PSNR | Pearson | Ring span | Clipped taps |
| --- | --- | --- | --- | --- |
| 1 | **41.14 dB** | 0.9991 | 450 / 510 | 0 |
| 3 | **39.39 dB** | 0.9990 | 450 / 510 | 0 |
| 5 | **39.19 dB** | 0.9989 | 450 / 510 | 0 |

Lower, and the reason is localised: vessel wall (x 0…12 mm, z 10…28 mm) **42.0 dB**;
z > 28 mm tail **25.3 dB**. That tail sits **49 dB below the frame peak**, which at
0.235 dB/LSB is **code 46.5 of 255**, not a 2-code remnant. The genuinely low-code
pixels (2–7 of 255) are **58.3–59.5 dB** down, at the bottom of the 60 dB window.
Mid-depth rows differ by 0.8–2.9 codes, so it is not a delay-lattice error.

### The residual (PICMUS)

~1 % rms amplitude, uncorrelated with the signal
(`env_fx ≈ 0.9995·env_ref + 0.0003·rms`). Nearly constant in absolute terms, so it looks
like tens of dB at speckle nulls and like nothing elsewhere. Dominant term: the
1/64-sample delay lattice. Sanity check: quantisation error uniform in ±½ LSB of a
fraction ⇒ rms ≈ (1/64)/√12 = 0.0045 samples ⇒ phase error at `f_s/4` of
`0.0045 × 2π/4 = 0.0071 rad` ⇒ ~0.7 % amplitude, consistent with the measured 1 % and
47 dB.

### Quartus

0 errors / 14 warnings, 16 ALM, 40 registers, 1/5 PLL, 0 M10K, 0 DSP,
**WNS +7.623 ns**, TNS 0, **WHS +0.396 ns**, THS 0; 50 MHz domain +16.735 / +1.882 ns.

---

## C18. Corrections ledger (code)

Every entry was found by a test, not by reading.

| # | Was | Is | Found by |
| --- | --- | --- | --- |
| 1 | `ghdl -a $(find … \| sort)` | `ghdl -i` + `ghdl -m` | alphabetical analysis breaks when a package sorts late |
| 2 | `initial_times` applied to the delay | not applied; sample 0 = wavefront | 3-way PICMUS test, 26× envelope collapse |
| 3 | `tau_rx = (z + sqrt(...))/c` | `sqrt((x_p−x_e)²+z²)/c` | 3z/c at broadside |
| 4 | sign ratio 34.6× | 2.8× with Hann + linear interpolation | nearest-neighbour artefact |
| 5 | `x`, `z` both Q10.6 signed | `x` Q9.6, `z` **UQ10.6** | parity grid extended past 35 mm |
| 6 | `cosθ/sinθ` Q1.15 | **Q2.21** | measured −0.011 sample range bias |
| 7 | truncate every quantisation | round; 42.6 → 47.4 dB | parity measurement |
| 8 | Hilbert `I` delayed by the group delay | `I[n] = x[n]`; 41 → 48 dB | parity measurement |
| 9 | Hilbert products in int32 | int64; wraps above 2³¹/19904 | 75-angle test (31 dB image, 0.23 peak ratio) |
| 10 | 192-row slab | 128 rows: 448–450/510 vs 547–550/510 | `theoretical_delay_spans` |
| 11 | `\|dx\| ≤ 512` | **773** (aperture span); root 1,049.8 | in-vivo frame; `uint16` overflow |
| 12 | 1,536-sample slice | 1,792 (1,536 is 2 short at the corner) | worst-delay derivation |
| 13 | radicand left-aligned in the pair register | right-aligned (`resize`); left gave `sqrt(2x)` | 4,366 cocotb vectors |
| 14 | a vector wider than the port | assert max fits `RADICAND_BITS` | the same run |
| 15 | 268 datagrams/angle | **319** (1,440 B payload) | derived from the real header |
| 16 | in-band Q2.21 coefficients on the wire | CSR write, not ingest metadata | rebuilt around `RfPktHdr` |
| 17 | `recvmmsg` timeout covers the first datagram | it does not; `SO_RCVTIMEO` is infinite | loopback hang |
| 18 | GICC offset positive (Zynq demo) | **−0x0F00** on this part | address map |
| 19 | 1 MiB MMU section covers OCRAM + GIC | both in `0xFFF00000–0xFFFFFFFF`; 4 KiB pages | MMU table build |
| 20 | 1 MiB mmap window | 1.92 MiB of RF → 2 MiB, then 4 MiB at 1,792 | compile-time assert |
| 21 | ALTPLL defaults | `"C0"` + `"UNUSED"` + `feedback_source => "CLK0"` | 22 `MGL_INTERNAL_WARNING`s |
| 22 | `set_output_delay` on the LEDs | `set_false_path -to`; the pad costs 6.8 ns | first fit |
| 23 | PLL clock matched by implementation name | wildcard + verify the period is 10.000 ns | renamed PLL node |

---

## C19. Reproduction

```sh
# Host suite (97 cases; dataset-backed tests skip without data/)
uv run pytest -q

# Individual evidence runs
uv run python -m host.inspect_picmus     # sign + time-base experiment
uv run python -m host.ref_fp64           # float64 reference image
uv run python -m host.ref_fixed          # fixed-point parity + figure
uv run python -m host.carotid            # in-vivo: header, spans, sign, parity (~40 s)
uv run python -m host.ref_fixed --vectors

# Simulation
uv run make -C sim/smoke
uv run make -C sim/sqrt_pipe             # 4 tests, 4,366 + 522 vectors, ~1.2 s

# Analysis + elaboration (dependency order from ghdl -m, never a sorted file list)
mkdir -p build/ghdl
ghdl -i --std=08 --workdir=build/ghdl -frelaxed $(find rtl -name '*.vhd')
ghdl -m --std=08 --workdir=build/ghdl -frelaxed tb_sqrt_pipe_harness

# Quartus
quartus_sh --flow compile quartus/nano_soc_us
# quartus/output_files/nano_soc_us.{map.rpt,fit.summary,sta.summary,asm.rpt}

# C++ (no ARM toolchain needed)
make -C sw/core1/test
make -C sw/hps/app check
make -C sw/hps/neon_baseline check
```

Datasets are gitignored (`data/`: 4.8 GB total — `tue_carotid` 4.1 GB, `picmus` 107 MB,
`pdfs` 33 MB). Toolchain: Quartus Prime Lite 25.1std at
`/media/igli/externaldrive/quarts_lite_edition/quartus/bin/`, GHDL 5.0.1 mcode + VPI at
`/usr/bin/ghdl`, cocotb 2.1 in the repo `uv` environment.

---

## C20. If you only check five things

1. **C16.1** — the C++ receiver can mark an angle complete with bytes missing. Two-line
   fix; currently trusts a field it could verify.
2. **C16.2** — 1,536 vs 1,792. Confirm the branch merged, because the failure mode is a
   silent 64 KiB/angle skew, not a crash.
3. **C16.5** — arithmetic-shift rounding of negatives. The RTL must match the model's
   asymmetry, and the spec does not currently say so.
4. **C16.4** — envelope sqrt is 19 stages in the RTL, 18 in the model. Harmless values,
   one extra clock of latency, and the branch already fixes it.
5. **C16.7** — the `das_lane` fixture is too thin to sign off a lane. When the RTL lands,
   the fixture has to grow before the test means anything.
