# 0003 — Fabric CSR map, kernel ABI and host wire format

- **Status:** accepted
- **Date:** 2026-11-19
- **Deciders:** project owner
- **Affects:** sw/include, sw/hps, sw/core1, rtl (next), docs

## Context

Three independent consumers already talk to the same fabric: Core 1 (bare metal,
no libc), the Linux platform driver, and user space. Each of them needs the same
register offsets, the same pool geometry and the same byte layout. Until now
`sw/include/us_csr_map.h` carried the line *"STATUS: PROPOSED … needs an ADR
(0003) before any RTL implements it"*, and that warning was correct: the header
had grown two defects that only a ratification pass would catch.

1. **Record length drift.** The header, the UAPI, the DT overlay, the ingest and
   the CPU baseline all still said `n_ax = 1,536`, the pre-amendment slice.
   [ADR-0002](0002-cpcw-and-amp-architecture.md) *Amendment* and
   [docs/ARCHITECTURE.md](../ARCHITECTURE.md) *Record length* settle it
   at **1,792**: 1,536 samples is 2 samples short at the
   `(x_p = +19.05 mm, z = 35 mm, θ = +16°)` corner under a dynamic receive F# of
   1.5, and the ring size, DSP count and Q formats are unaffected by the longer
   slice. A software stack built against 1,536 would have written 384 KiB per
   angle into a pool the fabric reads as 448 KiB — a silent 64 KiB/angle skew
   between `F2S_0` and the accumulator.
2. **A 4 MiB carve-out that no longer fits.** Five angles at the ratified slice
   are 5 × 448 KiB = 2,240 KiB, so the RF arena outgrew the 2 MiB mmap window
   the UAPI had declared, and the carve-out had no headroom left. The window and
   the carve-out are part of the interface, not a tuning detail.

Everything else in the three headers was already pinned by
[ADR-0002](0002-cpcw-and-amp-architecture.md) and `CONTRIBUTING.md` #8/#9 — the W1C
status register, GIC 72/73, the Q26.6 → Q28.4 radix, 0.235 dB/LSB — but "pinned
elsewhere" is not "ratified here". This ADR ratifies the concrete numbers so the
RTL, the driver and the probe emulator can be written against one document.

Addresses are cited from the TRM corpus under `https://github.com/iglikrraba/nano-soc-ultrasound-datasheets/blob/main/docs/datasheets/cyclone-v-trm/`
(printed page numbers, as the corpus requires). The corpus is complete in this
worktree, so the previous `ADDR_TO_VERIFY` markers are now resolved rather than
deferred.

## Decision

### 1. CSR aperture

The fabric register block is a 32-bit AXI4-Lite slave behind the **lightweight
HPS-to-FPGA bridge** at **`0xFF200000`**, the base of the 2 MiB "Lightweight FPGA
slaves" region (`01-introduction-to-the-hard-processor-system.md` p.2-17,
Table 2-2: `0xFF200000`, 2 MB). This project decodes **64 KiB** of it
(`US_CSR_SPAN`). The bridge's own GPV registers at `0xFF400000` are a *different*
region (`LWHPS2FPGAREGS`, same page) and are not part of this map.

Only naturally aligned 32-bit accesses are legal. There are no read side effects,
no 64-bit registers and no write-combining assumptions; `US_CSR_IRQ_STATUS` is
the single W1C register and is the only one whose read and write meanings differ.

| Offset | Name | Access | Meaning |
| --- | --- | --- | --- |
| `0x000` | `VERSION` | RO | `0xMMmmpp`, major/minor/patch |
| `0x004` | `CONTROL` | RW | `ENABLE`, `SOFT_RESET`, `IRQ_GLOBAL_EN`, `SINGLE_SHOT` |
| `0x008` | `STATUS` | RO | `BUSY`, `IDLE`, `TABLE_LOADED`, `ACC_IN_DDR`, `ERR_BVALID` |
| `0x00C` | `IRQ_STATUS` | **W1C** | `FRAME_DONE_CORE1` (GIC 72), `FRAME_DONE_CORE0` (GIC 73), `ERROR` |
| `0x010` | `IRQ_ENABLE` | **W1S** | Same bit assignment as `IRQ_STATUS`; write 1 to set, read = mask (§A5) |
| `0x014` | `N_PW` | RW | Compounding depth, clamped to {1, 3, 5} on write (§A5) |
| `0x018` | `FRAME_SEQ` | RO | Completed-frame count: the frame in `PIXEL_POOL` is `FRAME_SEQ - 1` (§6) |
| `0x01C` | `ANGLE_SEQ` | RO | Angle index in flight |
| `0x020`–`0x033` | `ANGLE_TABLE` | RW | 5 × u32: steer angle **θ in Q1.15 radians** (kept for logging/back-compat) |
| `0x034` | — | — | Reserved, reads 0 (closes the 4-byte gap before `GAIN_SHIFT`) |
| `0x038` | `GAIN_SHIFT` | RW | Envelope pre-`sqrt` barrel shift (0–31) |
| `0x03C` | `LOG_MODE` | RW | 0 = 0.235 dB/LSB, 1 = 0.47 dB/LSB |
| `0x040` | `LATERAL` | RO | 256 |
| `0x044` | `DEPTH` | RO | 768 |
| `0x048` | `ELEMENTS` | RO | 128 |
| `0x04C` | `SAMPLES` | RO | **1,792** (`n_ax`) |
| `0x050` | `RF_POOL` | RW | Base of the RF bank for the **next** frame (F2S_0 source), latched at frame start |
| `0x054` | `ACC_POOL` | RW | Base of `ACC0`; the fabric adds `(FRAME_SEQ & 1) × 0x126000` for the bank (§A2) |
| `0x058` | `PIXEL_POOL` | RW | Base of the PIX bank for the **next** frame (F2S_2), latched at frame start |
| `0x05C` | `FRAME_COUNT` | RO | Monotonic count of completed compounded frames |
| `0x060` | `DROP_COUNT` | RW | Host-ingest drops reported by software for the last frame |
| `0x064` | `SCRATCH` | RW | Liveness / W1C probe, no datapath meaning |
| `0x068`–`0x06F` | — | — | Reserved; reads 0 |
| `0x070`–`0x097` | `ANGLE_COS_SIN` | RW | 10 × int32 **Q2.21**: `cos[0], sin[0] … cos[4], sin[4]` |
| `0x098` | `LOG_REF_PEAK` | RW | Reference envelope peak for `log2(m/peak)`, Q0; 0 = nothing latched (§7) |
| `0x09C` | `FRAME_PEAK_ENV` | RO | Peak envelope of the frame just completed, Q0 (18-bit) |
| `0x0A0` | `IRQ_ENABLE_CLR` | **W1C** | Write 1 to clear a bit of `IRQ_ENABLE`; reads 0 (§A5) |
| `0x0A4`–`0x0FF` | — | — | Reserved; reads 0, writes ignored |

The angle table holds the *angle* (Q1.15 radians, ±1.0 rad) **and** the coefficient
pair the delay engine actually multiplies with, in **Q2.21**. The fabric does **not**
derive `cosθ`/`sinθ`: a Q1.15 coefficient is 3·10⁻⁵ rad coarse, i.e. 0.03 samples of
transmit delay at 1,000 samples, which was measured as a −0.011 sample range bias. The
kernel computes the pair in integer CORDIC (`sw/include/us_angle_q21.h`, no kernel
floating point) and enforces the **`|θ| <= 21.0°`** bound the geometry closes over
(`±21°` is the widest steering whose slab span still fits the 512-sample ring). The
Q1.15 `ANGLE_TABLE` stays for logging and for a fabric that still wants to recompute
the pair itself.

`IRQ_STATUS` bit 0 is `f2h_irq0[0]` → GIC 72 → CPU1 (Core 1), bit 1 is
`f2h_irq0[1]` → GIC 73 → CPU0 (Linux). GIC IDs 72/73 are SPIs 40/41 (ID = 32 +
SPI number). Both lines are **level-sensitive** because the source is W1C:
software drops the line by writing 1 to the bit. Configuring them edge-triggered
loses every frame that completes while a handler runs, and neither consumer may
acknowledge the other's bit.

`IRQ_ENABLE` has the same bit assignment. **Since the 2026-12-12 amendment it is
write-1-to-set at `0x010` with a write-1-to-clear twin at `0x0A0`**, not RW: Core
1 sets bit 0 in `core1_main()` as part of its boot and the kernel driver sets
bits 1–2 on probe and clears them on unload, and neither can lose the other's
bit to a lost read-modify-write (that race is why the pair exists — §A5). Bit 2
(`ERROR`) is masked by the driver's handler the first time it fires:
`cpcw_sequencer.err_r` is sticky until `CONTROL.SOFT_RESET` (§A3), so a W1C
alone re-latches it on the next clock and a level line would storm GIC 73. The
error is reported once in the log and stays visible as the `fabric_errors` sysfs
counter; recovery is a soft reset and a module reload.

### 2. Geometry and pools

The fabric slice is `n_ax = 1,792` samples per channel per angle
(`docs/ARCHITECTURE.md`, *Record length*). Arithmetic, so it can be re-derived:

- `1,792 × 128 × 2 B = 458,752 B = 448 KiB` per angle (`0x00070000`).
- 5 angles (`N_pw` maximum) = `2,293,760 B = 2,240 KiB = 2.1875 MiB` (`0x00230000`).
- The accumulator is `256 × 768 × 4 B = 786,432 B = 768 KiB` (Q28.4).
- The pixel frame is `256 × 768 × 1 B = 196,608 B = 192 KiB`.

The pools live in **one 8 MiB `no-map` carve-out at `0x3F000000`**
(`US_POOL_SPAN = 0x00800000`), which is inside the 1 GiB DDR3 the MPU sees from
`0x00000000`. 8 MiB rather than the minimum 5.27 MiB (two RF banks, the
accumulator, two pixel banks and the Core 1 tables) keeps the carve-out a power
of two so it can be described, aligned and (if ever needed) mapped with a single
1 MiB section; the cost is address space, not bandwidth. The layout is fixed:

| Offset | Size | Use |
| --- | --- | --- |
| `0x000000` | `0x230000` (2,293,760 B) | **RF_A**, 5 angles × 1,792 × 128 int16, sample-major |
| `0x230000` | `0x230000` (2,293,760 B) | **RF_B**, second RF bank, same geometry |
| `0x460000` | `0x0C0000` (786,432 B) | int32 accumulator, 256 × 768 Q28.4 |
| `0x520000` | `0x030000` (196,608 B) | **PIX_A**, uint8 pixel frame, 256 × 768, 0.235 dB/LSB |
| `0x550000` | `0x030000` (196,608 B) | **PIX_B**, second pixel bank |
| `0x580000` | `0x004000` (16 KiB) | Core 1 L1 translation table, 16 KiB aligned |
| `0x584000` | `0x000400` (1 KiB) | Core 1 L2 table for the top 1 MiB |
| `0x585000` | `0x001000` (4 KiB) | `struct core1_shared` telemetry |
| `0x586000`–`0x7FFFFF` | — | unused, inside the carve-out |

`US_POOL_RF_BANK_BYTES` and `US_POOL_PIX_BANK_BYTES` are the bank strides; a bank
is selected by the **frame index**, never by an ad-hoc pointer: the bank for the
frame the fabric starts next is `US_BANK_FROM_FRAME_SEQ(FRAME_SEQ)`, and the bank
of the frame that just completed is `US_BANK_OF_COMPLETED_FRAME(FRAME_SEQ)`
(*Amendment 2026-11-24*, §6 — the two differ because `FRAME_SEQ` counts completed
frames). The accumulator is banked since 2026-12-12 (`ACC0`/`ACC1` by `FRAME_SEQ & 1`,
A2 of the amendment below); before that the fabric overwrote one arena angle by
angle and the host could not read it concurrently with a frame.

#### 2.1 Double buffering and the frame-boundary latch

`RF_POOL` and `PIXEL_POOL` name the bank for the **next** frame, not the one in
flight. The fabric samples all three pool registers (RF, ACC, PIX) at **frame
start** and uses that snapshot for the whole frame. That makes the bank switch
atomic with respect to a frame: a register write can never tear a frame that has
already begun, and it takes effect at the next frame boundary.

Software drives the pair in lockstep:

- The kernel arms frame `n` on bank `n & 1` by programming `RF_POOL`/`PIXEL_POOL`
  from `US_BANK_FROM_FRAME_SEQ(FRAME_SEQ)` — the register, not a driver-side
  toggle, so parity cannot drift across a missed interrupt or a `STOP`/`START`
  (`0x3F000000` / `0x3F230000`, and `0x3F520000` / `0x3F550000`). `ACC_POOL`
  stays at `0x3F460000`.
- User space fills the RF bank for frame `n + 1` while the fabric reads the bank
  for frame `n`, and reads the PIX bank of the completed frame `n`.
- `FRAME_SEQ` counts completed frames, so it reads `n + 1` once frame `n` has
  landed: the pixels of the published frame are in PIX bank
  `US_BANK_OF_COMPLETED_FRAME(FRAME_SEQ) = (FRAME_SEQ - 1) & 1`, and
  `FRAME_SEQ == 0` means nothing has completed. `US_IOCTL_WAIT_FRAME` therefore
  gives the consumer both the sequence number and, implicitly, which PIX window
  to read (*Amendment 2026-11-24*, §6).

The fabric must not begin a new frame before the driver's post-`FRAME_DONE`
pool write lands. `SINGLE_SHOT` exists for that gate; the per-frame `BVALID`
barrier (ADR-0002 #3) is what makes `FRAME_DONE` a safe point to flip.

#### 2.2 `no-map` and cache behaviour
the fabric is a bus master with no coherency with the A9s (ADR-0002 #2), so they
are mapped write-combining in the kernel and in user space and non-cacheable on
Core 1. There are no `dma_sync_*()` calls anywhere, by construction.

`n_ax = 1,792` is a property of the *record slice*, not of the ring: the ring is
still 512 samples per channel per angle, and `tx_delay_offset` is the
per-angle, per-slab window start. Software must not derive the window from
`initial_times` (ADR-0002 *Amendment*), and the reproduce path must use the same
slice as the fabric or the RF pool offsets shift by 64 KiB per angle.

### 3. Kernel ↔ user ABI

`us_beamformer_uapi.h` is ratified as written, with these invariants:

| Item | Value |
| --- | --- |
| `struct us_frame_info` | 24 B (`frame_seq`, `n_pw`, `angle_mask`, `drops`, `timestamp_ns`) |
| `struct us_stats` | 48 B (six u64 counters) |
| `struct us_angle` | 8 B (`int32_t theta_q21` + reserved) |
| `struct us_info` | 64 B, 8-byte aligned, `samples = 1792` |
| ioctl magic | `'B'`, commands 1–13, no gaps |
| mmap window | **4 MiB** (`0x400000`), one selector per arena |
| mmap selectors | `0x000000` RF_A, `0x400000` RF_B, `0x800000` ACC, `0xC00000` PIX_A/PIX_B |
| `struct us_info` extras | `rf_bank_stride`, `pixel_bank_stride`, `n_banks = 2` |

Each selector is a multiple of the window size, because the driver selects the
arena with `offset & ~(US_MMAP_WINDOW_SIZE - 1)`; `0x200000` would therefore
alias the RF_A window instead of selecting RF_B. The window is 4 MiB, not
2 MiB, because one RF bank is 2,240 KiB: a 2 MiB window cannot hold a full
multi-angle frame and would have silently truncated to four angles. The
accumulator (768 KiB) and the pixel banks (192 KiB each) are far smaller; they
keep their own windows so that user space cannot map one arena at another's
offset by accident.

`PIX_B` is deliberately **not** window-aligned: `US_MMAP_PIXEL_B` is
`0xC30000`, inside the PIX window. The mask maps it to `0xC00000` and the
relative offset becomes `US_POOL_PIX_B_OFFSET - US_POOL_PIX_A_OFFSET`, so the
caller can map either pixel bank directly while PIX_A and PIX_B remain
contiguous. Every other selector must stay window-aligned; `uapi_abi_test`
asserts both properties.

### 4. Host wire format

One RF angle arrives as a stream of MTU-1500 UDP datagrams, each a fixed
**32-byte little-endian header followed by up to 1,440 bytes** of the sample-major
`(1,792, 128)` int16 buffer. `1,472 = 1,500 − 20 (IPv4) − 8 (UDP)` is the whole
application payload, so the header is paid for out of it: `1,472 − 32 = 1,440`.
No jumbo frames, no IP options, no fragmentation.

`RfPktHdr`, 32 B, all fields converted with `htonl`/`htons` (the HPS is
little-endian and the on-wire order is network order):

| Byte | Size | Field | Meaning |
| --- | --- | --- | --- |
| 0 | 4 | `magic` | `0x55535246` (`'USRF'`) |
| 4 | 2 | `version` | 1 |
| 6 | 2 | `flags` | bit 0 `kFlagFrameEnd`, bit 1 `kFlagLastPkt` |
| 8 | 4 | `frame_seq` | Frame counter, matches `FRAME_SEQ` modulo wrap |
| 12 | 1 | `angle` | 0 … `n_pw-1` |
| 13 | 1 | `n_pw` | 1, 3 or 5 |
| 14 | 2 | `pkt_index` | 0 … `pkt_count-1` |
| 16 | 2 | `pkt_count` | 319 |
| 18 | 2 | `payload_len` | ≤ 1,440 |
| 20 | 4 | `byte_offset` | Byte offset into the 458,752-byte angle |
| 24 | 2 | `n_ax` | 1,792 |
| 26 | 2 | `n_el` | 128 |
| 28 | 4 | `reserved` | 0 |

Packetisation: `ceil(458,752 / 1,440) = 319` datagrams per angle; datagram 318
carries `458,752 − 318 × 1,440 = 832` bytes. At 5 angles / 12.72 FPS that is
**20.3 k datagrams/s**, and at 1 PW / 63.6 FPS it is 20.3 k/s as well, because
the frame rate and the angle count trade off exactly — the receiver budget is
flat across `N_pw` and belongs to the C `recvmmsg()` path, not to CPython.

Payload addressing is by **byte offset**, not by row: 1,440 B is 5.625 rows of
256 B, so a row-addressed format would waste 13 % of every datagram. The receiver
reassembles by **coverage** (a `pkt_count`-bit mask per angle), not by sequence
number, so a loss is reported as an exact count and a duplicate is counted rather
than silently overwriting correct data. `sample_offset`, `n_samples` and
`slab_index` are derived from `byte_offset`; they are not fields.

Validation is strict and every rejection is counted as `bad`: magic, version,
`payload_len ≤ 1,440` and within the datagram, `n_ax = 1,792`, `n_el = 128`,
`pkt_count = 319`, `pkt_index < pkt_count`, `byte_offset` even and in range,
`n_pw ∈ {1, 3, 5}`. `angle < n_pw` is checked against the frame, not only the
datagram, so a mislabelled angle cannot land in another angle's slot.

## Consequences

- The CSR map, the UAPI struct sizes/ioctl numbers, the pool offsets and the
  wire header are now frozen interfaces. Changing any offset, bit, struct field
  or header field requires a superseding ADR; a wire change additionally requires
  bumping `kRfVersion`, because the probe emulator and the HPS receiver are
  released independently.
- The RTL can implement the register block as specified without a follow-up
  negotiation. `US_CSR_SAMPLES` reads 1,792, and the driver's probe-time geometry
  check now covers `LATERAL`, `DEPTH` and `SAMPLES`, so a fabric built against
  the old 1,536 slice refuses to probe instead of skewing every pool offset
  after the RF arena.
- Traffic at the ratified slice: one angle of RF is 448 KiB, so a 5-angle frame
  moves 2.29 MB through `F2S_0` — the 111.7 MB/s figure in ADR-0002 and
  `docs/ARCHITECTURE.md` is the number to hold the RTL to.
- Software stack: `us_csr_map.h` is no longer "proposed". Anything compiled
  against 1,536 samples is now a build error rather than a runtime skew, because
  `udp_ingest.hpp` derives `kPktPerAngle` and the staging-buffer size from
  `kSamples`, and `uapi_abi_test` asserts the arena fits one mmap window.
- The `no-map` carve-out grows from 4 MiB to 8 MiB. Nothing moves inside DDR3
  that did not already move: `0x3F000000` is still the base, so a kernel built
  with the old overlay sees a smaller reserved region, not a different one — but
  the overlay must be rebuilt with the driver.

## Rejected options

| Option | Why not |
| --- | --- |
| Keep `n_ax = 1,536` in software | 2 samples short at the worst corner (ADR-0002 *Amendment*); the skew is silent |
| Derive the RF arena from `N_pw` at run time | The mmap window and the pool offsets are compile-time ABI; a per-mode layout would make `US_MMAP_ACC` depend on a register |
| One `/dev` node per pool | Three minors, three permission problems, and the offset selector already disambiguates |
| CSR block in the 2 MiB HPS-to-FPGA (non-lightweight) window | The lightweight bridge is the region Platform Designer exposes for control; the heavy bridge is for streaming masters |
| Sequence-number-only reassembly | Cannot distinguish a drop from a duplicate, and a late packet overwrites correct data |
| 1,472 B payload with a zero-size header | No room for `frame_seq`/`angle`; a lost datagram would lose the whole angle's identity, and coefficients must travel in every datagram |
| Jumbo frames | Needs a non-default MTU end to end and breaks behind any switch (ADR-0002) |
| Native-endian header | The probe emulator may be any host; network order is the only portable choice |
| 2 MiB mmap window | Five angles are 2,240 KiB, so 2 MiB silently truncates to four angles |
| `0x200000` accumulator selector with a 4 MiB window | Aliases the RF window under the driver's mask; selectors must be window-aligned |
| Q1.15 `cosθ`/`sinθ` in the CSR | 1 LSB is 0.03 samples at 1,000 samples of delay; the fabric derives Q2.21 from θ instead |
| Edge-triggered `f2h_irq0[0:1]` | The source is W1C and a frame can complete inside a handler |

## Evidence

- Lightweight FPGA slaves region `0xFF200000`, 2 MB: `cyclone-v-trm/01-introduction-to-the-hard-processor-system.md`
  p.2-17 (Table 2-2); bridge GPV registers `0xFF400000`: same page
  (`LWHPS2FPGAREGS`).
- FPGA slaves `0xC0000000` (960 MB) — *not* DDR3: same table, p.2-17. The MPU
  sees DRAM from `0x00000000` with a runtime-configurable SDRAM window: p.2-17,
  *SDRAM Address Space* / *MPU Address Space*. The 1 GiB size is the board's:
  `docs/ARCHITECTURE.md` (manual p.36, §3.7.4) and
  `socfpga_cyclone5_de0_nano_soc.dts` `memory@0`.
- OCRAM `0xFFFF0000`–`0xFFFFFFFF`: `cyclone-v-trm/12-on-chip-memory.md` p.13-4
  (Table 13-1).
- GIC distributor `0xFFFED000`–`0xFFFEDFFF`, CPU interface `0xFFFEC100`:
  `cyclone-v-trm/09-cortex-a9-microprocessor-unit-subsystem.md` p.10-72
  (Table 10-16).
- EMAC0 `0xFF700000`–`0xFF701FFF`, EMAC1 `0xFF702000`–`0xFF703FFF`:
  `cyclone-v-trm/address-map.tsv`, chapter 01 p.2-18. The DE0-Nano-SoC wires
  **EMAC1** (KSZ9031RN, RGMII) as `ethernet0`, so the board's MAC is the
  `0xFF702000` instance, not EMAC0.
- Register semantics (W1C, level-sensitive, GIC 72/73): `CONTRIBUTING.md` #8 and
  ADR-0002 #9; the driver and `core1/test/test_core1_gic.c` implement and test
  them.
- Geometry, packetisation and rates: `docs/ARCHITECTURE.md`
  (*Record length*, *Host ingest*) and ADR-0002 *Amendment*.
- The 32-byte header, its exact field offsets and the coverage mask are
  implemented in `sw/hps/app/udp_ingest.hpp`/`.cpp` and exercised by
  `sw/hps/app/udp_ingest_test.cpp` over a real loopback socket.

## Amendment — 2026-11-19: Q2.21 coefficients, lagged peak, `F2S_2` ordering

`US_CSR_VERSION` moves to **`0x020000`** (major 2, minor 0, patch 0). This is a major
bump on purpose: a driver written against version 1 writes only `ANGLE_TABLE` in Q1.15
and the fabric now multiplies with `ANGLE_COS_SIN` in Q2.21. The version register is
the handshake that makes that a refusal rather than a wrong image.

1. **`ANGLE_COS_SIN` replaces fabric CORDIC.** Core 0 (and Core 1) write ten `int32`
   Q2.21 values at `0x070`–`0x097`: `cosθ_a` at `0x070 + 8a`, `sinθ_a` at
   `0x074 + 8a`. The bound `|θ| <= 21.0°` is enforced in the kernel
   (`theta_q15` in `[-12011, +12011]`); it is the widest steering whose active-tap
   span still fits the 512-sample ring. The conversion is integer CORDIC in
   `sw/include/us_angle_q21.h` — no floating point in the kernel — and is unit-tested
   against the host model.

2. **`LOG_REF_PEAK` / `FRAME_PEAK_ENV` (1-frame lagged normalisation).** A single-pass
   `log2(m/peak)` is not causal: the frame peak is known only after the last pixel.
   The locked option is to keep `PIXEL_POOL` at **192 KiB `uint8`** and add two
   registers rather than a second DDR3 pass or a 16-bit pool:
   - `FRAME_PEAK_ENV` (RO, `0x09C`) latches the envelope peak of the frame just
     completed.
   - `LOG_REF_PEAK` (RW, `0x098`) is the peak the fabric compresses the *next* frame
     against. The driver writes the previous `FRAME_PEAK_ENV` on `FRAME_DONE`
     (`auto_peak=1`, the default), or user space sets it explicitly with
     `US_IOCTL_SET_LOG_REF` (command 13).
   `LOG_REF_PEAK = 0` meant "use this frame's own peak" for debug/single-frame
   captures. **Corrected 2026-11-24 (§7):** the fabric has no in-frame fallback;
   a zero reference saturates the frame to 255. Frame `FRAME_SEQ == 1` is that
   frame and is discarded by software. Measured parity with the lagged peak is
   unchanged (Δ +0.00 dB on PICMUS and carotid).

3. **`FRAME_SEQ` vs `FRAME_COUNT`.** They were documented as the same counter. They are
   now distinct: `FRAME_COUNT` is the free-running monotonic count of completed frames
   (driver telemetry), while `FRAME_SEQ` is the **snapshot of it belonging to the
   frame currently in `PIXEL_POOL`**, so it stays stable while software reads the pool.
   In an error-free stream `FRAME_SEQ` equals the latest completed frame's index;
   `FRAME_COUNT - FRAME_SEQ` is the number of frames completed since that one.
   **Corrected 2026-11-24 (§6):** the snapshot is taken in `FRAME_END` *after* the
   increment, so `FRAME_SEQ` is a completed-frame **count** — one more than the index
   of the frame in `PIXEL_POOL`. Read the pool with
   `US_BANK_OF_COMPLETED_FRAME(FRAME_SEQ)`, and treat `0` as "no frame".

4. **`F2S_2` carries two streams, in order.** The port writes int32 `ACC_POOL` during
   angles 1…K−1 (16-beat bursts) and `uint8 PIXEL_POOL` on the final angle (256 B per
   row = two 16-beat bursts). The contract:
   1. the write engine is drained at every stream switch — the next `AWVALID`/`WVALID`
      waits for the previous burst's `BVALID`, so the two streams never interleave;
   2. angle *a+1* issues no `F2S_1` read until every `ACC_POOL` write of angle *a* has
      returned its final `BRESP` (the `BVALID` barrier; `WLAST` is not completion);
   3. the final angle issues no pixel write until its last `F2S_1` read has returned
      `RLAST` and no ACC write is outstanding;
   4. `FRAME_DONE_CORE1`/`_CORE0` assert only after the final `PIXEL_POOL` `BVALID`.
   This is a scheduling rule, not a bandwidth one: both streams already fit, but the
   ordering is what makes the barrier meaningful when two burst lengths share a port.

5. **`struct us_angle` keeps its 8-byte size** but `theta_q15` becomes
   **`theta_q21`** (Q2.21 radians, `int32`). The ioctl numbers are unchanged, and
   `US_IOCTL_SET_LOG_REF` is added as command 13, so the range becomes 1–13 with no
   gaps. The Q2.21 angle is what makes the Q2.21 coefficient meaningful: a Q1.15
   angle is 3.05e-5 rad, i.e. 0.03 samples of delay at 1,000 samples — twice the
   1/64-sample lattice — so deriving a 24-bit coefficient from it would have bought
   nothing. At Q2.21 the angle contributes 5e-4 sample, and the CORDIC adds <1.2 LSB
   (measured worst case 5.5e-7 rad over ±21°).

## Amendment — 2026-11-24: bank phase, calibration frame, arm cadence

The contract audit (`docs/BENCH_LOG.md`) found three places where the
contract as written and the fabric as built (`91dfc17`) disagreed. All three are
software-visible, none needs RTL: the fabric is the reference, and this amendment
ratifies what it actually does. §2.1 above is corrected accordingly.

### 6. `FRAME_SEQ` is a completed-frame count (defect C2)

`cpcw_sequencer` assigns `frame_done <= '1'` and `seq_cnt <= seq_cnt + 1` on the
same `FRAME_END` edge, and publishes `frame_seq <= seq_cnt`. Frame `k` therefore
lands in PIX bank `k & 1` while `FRAME_SEQ` already reads `k + 1`. Two distinct
mappings are needed, and both are now `#define`s in `sw/include/us_csr_map.h`:

| Reading | Macro | Value |
| --- | --- | --- |
| Bank of the frame that just completed (what a consumer reads) | `US_BANK_OF_COMPLETED_FRAME(FRAME_SEQ)` | `(FRAME_SEQ - 1) & 1` |
| Bank of the frame the fabric starts next (what `RF_POOL`/`PIXEL_POOL` name) | `US_BANK_FROM_FRAME_SEQ(FRAME_SEQ)` | `FRAME_SEQ & 1` |

`FRAME_SEQ == 0` (`US_FRAME_SEQ_INVALID`) is not a frame: nothing has completed
since reset, and no consumer may derive a bank from it. After frame 0 the register
reads 1 and the pixels are in PIX bank 0, i.e. `PIX_A`.

Consequences, all of which land in software and none in the fabric:

- `us_beamformer.c` publishes `FRAME_SEQ` unchanged in `struct us_frame_info`
  (it is the count of completed frames, 1-based index of the published frame) and
  derives the *next* bank from the register, so `next_bank ^= 1` is gone. A
  driver-side toggle drifts from the fabric on a missed interrupt, on an overrun
  and across `STOP`/`START`, because nothing resets `FRAME_SEQ` except a fabric
  reset; the register cannot drift from itself.
- `us_daemon.cpp` selects the PIX bank with `US_BANK_OF_COMPLETED_FRAME`. Reading
  `FRAME_SEQ & 1` returned the bank the fabric was about to write — a stale frame
  for the reported sequence, and an unwritten bank on the first export.
- `us_daemon` reports `frame_seq` on the display wire unchanged, so the host sees
  the same completed-frame count. No header field, ioctl or mmap selector changes;
  the UAPI structs and their sizes are untouched.
- `sim/cpcw_top` asserts the relation directly (`completed_bank()`), so a future
  RTL change that publishes `seq_cnt` at arm time instead fails the harness
  instead of silently re-phasing every consumer.

The 16-bit counter wraps every 65,536 frames (17 min at 63.6 FPS). At the wrap
`FRAME_SEQ` reads 0, which is indistinguishable from "nothing completed yet", and
the frame after it reads 1, which is the calibration value. One frame is
unpublished and one is discarded per wrap; the driver still arms that frame (bank
0 is correct for frame index 0 modulo 65,536), so the pipeline does not stall.

### 7. Frame `FRAME_SEQ == 1` is a calibration frame (defect C1)

The 1-frame-lagged reference has no in-frame fallback: `LOG_REF_PEAK = 0` makes
`log2_lut` normalise against 0 and every pixel of that frame saturates to 255,
while the host model returns 0 for the same input. The frame that always runs
this way is the first one after `START`, because `auto_peak` never writes a zero
peak and there is no previous `FRAME_PEAK_ENV` to latch. It is therefore a
calibration frame: it produces the peak that frame 2 is compressed against, and
it is not an image.

`us_daemon` drops it — `FRAME_SEQ == 1` (`US_FRAME_SEQ_CALIBRATION`) is counted in
`frames_calibration` and never reaches the display wire. A real in-frame fallback
is an RTL change and a superseding ADR; until then "discard the first frame" is
the contract, and `LOG_REF_PEAK = 0` must not be described as a fallback anywhere.

### 8. Arm cadence (defect C3)

`us_bf_arm_frame()` runs from the `FRAME_DONE` handler and from `START`, and arms
exactly one frame. Nothing in the ABI lets user space say "the RF bank for the
next frame is complete": there is no arm-gate ioctl, so the handler re-arms as
soon as the interrupt is acknowledged. The fabric then reads
`US_BANK_FROM_FRAME_SEQ(FRAME_SEQ)` for a whole frame (15.73 / 47.2 / 78.7 ms at
`N_pw` 1/3/5), while the receive path is filling that same bank.

The cadence that is safe is therefore a property of the sender, and it is now
stated as one:

1. The sender must be **at least one frame ahead** of the bank the fabric reads
   next. Concretely, RF datagram frame `s` lands in bank `s & 1`
   (`UdpRfReceiver::attach_arena`), so the sender's stream must have completed
   frame `s` before the fabric starts the frame with the same parity.
2. That is what the bench numbering does: sending `s = 1, 2, 3, …` while the
   fabric's first frame (index 0) reads bank 0 gives one whole frame of slack —
   bank 1 is filled by `s = 1` before frame 1 starts, bank 0 by `s = 2` before
   frame 2, and so on. The price is that the fabric's frame `k` is computed from
   the sender's frame `k + 1` (one ingest frame of latency) and that frame 0
   reads a bank that is still being written, which §7 discards anyway.
3. A sender that runs slower than the fabric tears silently: the fabric re-reads
   a partially written bank and `DROP_COUNT` stays 0, because no datagram was
   lost. Pace the sender at or above the frame rate, or accept stale rows.
4. `START` arms immediately, before any RF has arrived, exactly as in (2): the
   first frame is discarded by §7, so an unfilled bank 0 costs nothing.

Closing this properly needs user space to arm each frame: ingest would publish on
the frame-end flag instead of on the next frame's first datagram, and the driver
would need an arm ioctl so `FRAME_DONE` only publishes rather than re-arms. That
adds ioctl command 14 to a frozen ABI (`'B'`, 1–13), so it is a separate ADR and a
driver + daemon release together. Documenting the cadence is the change that fits
this amendment.

**Resolved 2026-11-26 by ADR-0004.** That ADR is the separate one: `US_IOCTL_ARM`
is command 14, the driver owns the frame index and never re-arms on `FRAME_DONE`
when gated, and `us_daemon` arms once per completed RF frame. The cadence above
remains the legacy fallback for a driver/daemon pair that never arms. The live
sign-off (§4 of ADR-0004) is the only open step.

## Amendment — 2026-12-09: intra-angle `F2S_1`/`F2S_2` overlap

[ADR-0002](0002-cpcw-and-amp-architecture.md) *Amendment 7* overlaps the
accumulator round trip with the DAS row compute. §5.4 above is unchanged: the
two `F2S_2` streams still switch only at a drained boundary and the inter-angle
`BVALID` barrier still precedes the next angle's first `F2S_1` read. What
changes is only the *intra-angle* schedule — row `z+1`'s accumulator read and
row `z`'s accumulator write now run while the lanes compute — and no register,
offset, pool geometry or wire field moves.

## Amendment — 2026-12-12: the full compound in `ACC_POOL`, banked, drained

`US_CSR_VERSION` moves to **`0x020100`** (major 2, minor 1). The major stays at
2 because the probe check (`version >> 16`), every offset a driver writes before
`START`, the UAPI structs, the mmap selectors and the wire header are unchanged.
The minor bump marks six changes that a driver written against `0x020000`
tolerates but does not exploit: `IRQ_ENABLE` is now set/clear instead of RW, and
`ACC_POOL` names a bank pair rather than one arena.

The changes below are the **A1–A5 correctness pass**. None of them adds a DSP
block, an M10K block or a second datapath clock; A1 deliberately keeps the
overlapped schedule of ADR-0002 *Amendment 7* untouched instead of buying throughput.

### A1. `ACC_POOL` holds the whole `N_pw`-angle compound

Before this amendment the final angle's sum existed only inside the fabric: on
`last_ang` the combine output went to the Hilbert line buffer and nowhere else,
so `ACC_POOL` held the compound of angles `0 … N_pw-2`. After a `N_pw = 1`
frame it was empty and after `N_pw = 5` it was missing one angle — a host
reading "the compounded int32 image" got a different image than the pixels.

`comb` is now written to `row_even`/`row_odd` on **every** angle including
`last_ang`, so `ACC_POOL` is bit-exact `res.i_q4` (Q28.4) for `N_pw` 1, 3 and 5 —
`sim/cpcw_top` compares the pool word for word, in the completed frame's bank.

The extra stream is one 1 KiB row per output row on every angle. In the scaled
fixtures (16- and 32-column rows, 128–256 clocks of DAS against ~250 clocks of
accumulator write) the final angle grows by 10 % at `N_pw` 3 (43,716 → 48,104
clocks) and 1.6 % at `N_pw` 5 (68,252 → 69,353); both stay inside the 52,000 /
78,000-clock budgets. A production row has 2,048 clocks of DAS against ~310
clocks of `F2S_2` traffic, so the write drains under the row there and the frame
cost is unchanged.

`F2S_2` now carries both streams **inside one row slot** on the final angle, in
the §5.4 order: `ACC_POOL` row (128 beats, eight 16-beat bursts) → its final
`BVALID` → the pixel row (32 beats, two bursts) → its final `BVALID`. The two
writers share the port through one arbiter that grants the accumulator first and
only starts a pixel row when `res_pending == "00"`, i.e. when no accumulator row
is queued *or* in flight. The streams therefore never interleave, and because
the pixel writer is seven rows behind the DAS the final pixel `BVALID` is still
the last write of the frame — the `FRAME_DONE` ordering of §5.4 point 4 holds
unchanged.

The final angle also **drains the accumulator in `ANGLE_END`, before the pixel
flush**. The flush feeds the pixel packer one input row per `cols` clocks — up to
eight times faster than a DAS row — and the 32-beat packer FIFO cannot hold four
such rows while two accumulator rows are still using the port. Leaving them to
overlap overflows the FIFO and silently drops pixel beats, which is exactly what
the 64-column harness caught: 104 of 128 beats, `pbuf_ovf` set, and a frame that
never reaches `FRAME_DONE`. Draining first gives the flush the port to itself
(as it had before A1) at the cost of one accumulator round trip per frame.

### A2. `ACC0`/`ACC1` double buffering

The accumulator grows to two banks so a host can read the completed frame's
compound while the fabric writes the next one:

| Bank | Offset | Absolute | Size |
| --- | --- | --- | --- |
| `ACC0` | `0x460000` | `0x3F460000` | 786,432 B (`0xC0000`) |
| `ACC1` | `0x586000` | `0x3F586000` | 786,432 B (`0xC0000`) |

The two banks are **not adjacent** — `ACC1` sits after the pixel banks and the
Core 1 tables — so the bank *stride* is the distance between the bases,
`US_POOL_ACC_BANK_BYTES = 0x586000 - 0x460000 = 0x126000`, not the 786,432-byte
size of one bank. Adding the size would put `ACC1` at `0x3F520000`, which is
`PIX_A`; that is the arithmetic the RTL constant and the header macro both pin
(`C_ACC_BANK` in `cpcw_sequencer.vhd`, `US_POOL_ACC_BANK_BYTES` in
`us_csr_map.h`), and `sim/cpcw_top` compares the bank-1 base against it.

`ACC1` sits at the start of the previously unused 2.48 MiB tail of the carve-out
(`0x586000`–`0x63FFFF`), so `US_POOL_USED` moves from `0x586000` to `0x646000`
and nothing else shifts. `US_CSR_ACC_POOL` keeps naming the **first** bank; the
fabric derives the per-frame base as

```
acc_base = ACC_POOL + (FRAME_SEQ & 1) * US_POOL_ACC_BANK_BYTES   /* 0x126000 */
```

sampled at frame start with the other pools (§2.1). That is the *same*
`FRAME_SEQ & 1` parity the driver already uses for `RF_POOL`/`PIXEL_POOL`, so a
consumer reads the completed frame's compound from
`US_BANK_OF_COMPLETED_FRAME(FRAME_SEQ)`, exactly like the pixels, and the fabric
never has to be told about the bank. The 4 MiB `US_MMAP_ACC` window still covers
both banks, so the mmap selectors do not move.

### A3. `CONTROL.SOFT_RESET` is a drained abort

`SOFT_RESET` used to clear the CSR's sticky state only. A frame that had stopped
on a geometry error stayed in the sequencer's FSM with `err_r` latched, and the
only recovery was a fabric reset — which stops `das_array` and its pipelined
`sqrt` mid-flight.

The bit is now also a command to the sequencer. It sets an abort request; the FSM
stops issuing `F2S_0`/`F2S_1` commands, lets any `F2S_2` run finish (the pixel
writer feeds zeros for the tail of an abandoned row rather than leaving a burst
short of `AWLEN`, so no AXI transfer is abandoned), and returns to `IDLE` — with
no `FRAME_SEQ` increment and no `FRAME_DONE` — only when all three masters are
off the bus: no `AR`/`R` outstanding, no `AW`/`W`/`B` outstanding, both result
banks drained. It then clears `err_r`, the pixel-FIFO overflow flag and the DMA
engines' sticky error bits.

`STATUS.IDLE` is the handshake: software watches it go high and then arms again.
`das_array`, the ring and the post-DAS pipeline are *not* reset, so no lane
leaves its timing closure and the next frame starts from a warm array.

### A4. `ANGLE_COS_SIN` and `LOG_MODE` are latched at frame start

`ANGLE_COS_SIN` was read combinationally off the CSR write registers, selected
by the sequencer's `angle_sel`; `LOG_MODE` was read the same way at the
`log2_lut`. A write in the middle of a frame — the driver does exactly that
between arms — therefore steered the rows still to come with a different
coefficient set than the rows already computed, and switched the dB/LSB scale
mid-frame.

Both are now shadowed on the arm pulse: five Q2.21 pairs (**240 FFs**) plus
`LOG_MODE` (**1 FF**), 241 flip-flops in total. The CSR keeps the writeable
`0x070`–`0x097` and `0x03C` registers; the datapath reads the shadow. A
mid-frame write takes effect at the next `frame_start`, which is the same
contract the pools already have (§2.1).

### A5. Register-map hardening

1. **`IRQ_ENABLE` is set/clear, not RW.** Bit `n` of `0x010` (write-1-to-**set**)
   sets and bit `n` of the new **`IRQ_ENABLE_CLR` at `0x0A0`** (write-1-to-
   **clear**) clears; a read of `0x010` returns the current mask. Core 1 setting
   bit 0 and Core 0 setting bits 1–2 are now independent writes, so neither can
   lose the other's bit in a read-modify-write race. A byte-1-only strobe still
   changes nothing, and `WSTRB` gates each bit as before. The old "write a
   literal `0x6`" hazard disappears: `0x010` can only add enables.
2. **`N_PW` is clamped to `{1, 3, 5}` on write** — `≤1 → 1`, `≤3 → 3`,
   otherwise `5` — so the read-back is always a legal depth. A stored 6 or 7
   would have walked a sixth/seventh angle past the 5-angle `ANGLE_COS_SIN`
   table and past the RF arena; the sequencer clamps again at the arm latch.
3. **`SLVERR` on a multi-beat LWH2F access.** The CSR slave accepts `AxLEN = 0`
   only. A burst is now answered with `BRESP`/`RRESP = SLVERR` instead of a
   silent single-beat commit, and a burst **write** commits nothing.
4. **`STATUS.TABLE_LOADED` tracks `ANGLE_COS_SIN`.** Bit 2 used to be set by any
   `ANGLE_TABLE` (Q1.15) write, which is not the table the delay engine
   multiplies with. It now sets only when all ten Q2.21 words at
   `0x070`–`0x097` have been written since reset, and `SOFT_RESET` clears it.
5. **`pacc_min`/`pacc_max` reset on `frame_start`.** The two debug rails
   (`dbg_pacc_min`/`dbg_pacc_max`) used to be reset-only, so the second frame
   and every later one reported a running min/max over the fabric's lifetime.
   They now clear on the arm pulse.

### Consequences

- Every consumer that reads `ACC_POOL` as "the compounded image" is now correct
  for all three depths and must use the completed-frame bank, exactly like
  `PIXEL_POOL`.
- `IRQ_ENABLE` writers must use the set/clear pair; a plain store to `0x010`
  now only ever adds bits. Firmware written against `0x020000` that stores a
  literal mask (rather than masking a read) still enables what it names, but it
  can no longer *clear* a peer's bit — which is the race this removes.
  `SOFT_RESET` still clears the whole mask along with the rest of the enable
  state, so both cores re-enable after an abort.
- `SOFT_RESET` is now a *sequenced* command: software must wait for
  `STATUS.IDLE` before arming again, because the abort is drained rather than
  immediate.
- `N_PW` is total: any value a driver can write produces one of the three legal
  depths, and the frame is never abandoned by an out-of-range index.
