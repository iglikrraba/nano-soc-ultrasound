# 0003 — Fabric CSR map, kernel ABI and host wire format

- **Status:** accepted
- **Date:** 2026-11-19
- **Deciders:** project owner + agent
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
   [cpcw-datapath.md](../architecture/cpcw-datapath.md) *Record length* settle it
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
[ADR-0002](0002-cpcw-and-amp-architecture.md) and `AGENTS.md` #8/#9 — the W1C
status register, GIC 72/73, the Q26.6 → Q28.4 radix, 0.235 dB/LSB — but "pinned
elsewhere" is not "ratified here". This ADR ratifies the concrete numbers so the
RTL, the driver and the probe emulator can be written against one document.

Addresses are cited from the TRM corpus under `docs/datasheets/cyclone-v-trm/`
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
| `0x010` | `IRQ_ENABLE` | RW | Same bit assignment as `IRQ_STATUS` |
| `0x014` | `N_PW` | RW | Compounding depth, ∈ {1, 3, 5}; anything else is a bug |
| `0x018` | `FRAME_SEQ` | RO | Completed compounded frames, free-running |
| `0x01C` | `ANGLE_SEQ` | RO | Angle index in flight |
| `0x020`–`0x033` | `ANGLE_TABLE` | RW | 5 × u32: steer angle **θ in Q1.15 radians** |
| `0x038` | `GAIN_SHIFT` | RW | Envelope pre-`sqrt` barrel shift (0–31) |
| `0x03C` | `LOG_MODE` | RW | 0 = 0.235 dB/LSB, 1 = 0.47 dB/LSB |
| `0x040` | `LATERAL` | RO | 256 |
| `0x044` | `DEPTH` | RO | 768 |
| `0x048` | `ELEMENTS` | RO | 128 |
| `0x04C` | `SAMPLES` | RO | **1,792** (`n_ax`) |
| `0x050` | `RF_POOL` | RW | Physical base of the RF pool (F2S_0 source) |
| `0x054` | `ACC_POOL` | RW | Physical base of the int32 accumulator (F2S_1/F2S_2) |
| `0x058` | `PIXEL_POOL` | RW | Physical base of the uint8 pixel frame (F2S_2) |
| `0x05C` | `FRAME_COUNT` | RO | Monotonic frame counter (driver telemetry) |
| `0x060` | `DROP_COUNT` | RW | Host-ingest drops reported by software for the last frame |
| `0x064` | `SCRATCH` | RW | Liveness / W1C probe, no datapath meaning |
| `0x068`–`0x0FF` | — | — | Reserved; reads 0, writes ignored |

The angle table holds the *angle*, not its cosine: θ is a Q1.15 radian value
(±1.0 rad, comfortably wider than the ±16° sweep) because that is what the UAPI
and the driver already program, and because a 16-bit angle is exact enough that
the fabric can derive `cosθ`/`sinθ` at the ratified **Q2.21** with no loss that
matters — one Q1.15 LSB is 3·10⁻⁵ rad, i.e. 0.004 samples of transmit delay at
1,000 samples. The Q2.21 restriction in `cpcw-datapath.md` applies to the
coefficients the delay engine *multiplies with*, not to the register that carries
the angle.

`IRQ_STATUS` bit 0 is `f2h_irq0[0]` → GIC 72 → CPU1 (Core 1), bit 1 is
`f2h_irq0[1]` → GIC 73 → CPU0 (Linux). GIC IDs 72/73 are SPIs 40/41 (ID = 32 +
SPI number). Both lines are **level-sensitive** because the source is W1C:
software drops the line by writing 1 to the bit. Configuring them edge-triggered
loses every frame that completes while a handler runs, and neither consumer may
acknowledge the other's bit.

### 2. Geometry and pools

The fabric slice is `n_ax = 1,792` samples per channel per angle
(`cpcw-datapath.md`, *Record length*). Arithmetic, so it can be re-derived:

- `1,792 × 128 × 2 B = 458,752 B = 448 KiB` per angle (`0x00070000`).
- 5 angles (`N_pw` maximum) = `2,293,760 B = 2,240 KiB = 2.1875 MiB` (`0x00230000`).
- The accumulator is `256 × 768 × 4 B = 786,432 B = 768 KiB` (Q28.4).
- The pixel frame is `256 × 768 × 1 B = 196,608 B = 192 KiB`.

The pools live in **one 8 MiB `no-map` carve-out at `0x3F000000`**
(`US_POOL_SPAN = 0x00800000`), which is inside the 1 GiB DDR3 the MPU sees from
`0x00000000`. 8 MiB rather than the minimum 3.2 MiB keeps the carve-out a power
of two so it can be described, aligned and (if ever needed) mapped with a single
1 MiB section; the cost is address space, not bandwidth. The layout is fixed:

| Offset | Size | Use |
| --- | --- | --- |
| `0x000000` | `0x230000` (2,293,760 B) | RF, 5 angles × 1,792 × 128 int16, sample-major |
| `0x230000` | `0x0C0000` (786,432 B) | int32 accumulator, 256 × 768 Q28.4 |
| `0x2F0000` | `0x030000` (196,608 B) | uint8 pixel frame, 256 × 768, 0.235 dB/LSB |
| `0x320000` | `0x004000` (16 KiB) | Core 1 L1 translation table, 16 KiB aligned |
| `0x324000` | `0x000400` (1 KiB) | Core 1 L2 table for the top 1 MiB |
| `0x330000` | `0x001000` (4 KiB) | `struct core1_shared` telemetry |
| `0x331000`–`0x7FFFFF` | — | unused, inside the carve-out |

The pools are `no-map` and are never reached through `dma_alloc_coherent()`:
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
| `struct us_angle` | 8 B (`int16_t theta_q15` + reserved) |
| `struct us_info` | 64 B, 8-byte aligned, `samples = 1792` |
| ioctl magic | `'B'`, commands 1–12, no gaps |
| mmap window | **4 MiB** (`0x400000`), one selector per arena |

mmap selectors are `0x000000` (RF), `0x400000` (accumulator), `0x800000` (pixel
frame). A selector must be a multiple of the window size, because the driver
selects the arena with `offset & ~(US_MMAP_WINDOW_SIZE - 1)`; `0x200000` would
therefore alias the RF window instead of the accumulator. The window is 4 MiB,
not 2 MiB, because the five-angle RF arena is 2,240 KiB: a 2 MiB window cannot
hold a full multi-angle frame and would have silently truncated to four angles.
The accumulator (768 KiB) and the pixel frame (192 KiB) are far smaller; they
keep their own windows so that user space cannot map one arena at another's
offset by accident.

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
  `cpcw-datapath.md` is the number to hold the RTL to.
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
  `docs/board/README.md` (manual p.36, §3.7.4) and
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
- Register semantics (W1C, level-sensitive, GIC 72/73): `AGENTS.md` #8 and
  ADR-0002 #9; the driver and `core1/test/test_core1_gic.c` implement and test
  them.
- Geometry, packetisation and rates: `docs/architecture/cpcw-datapath.md`
  (*Record length*, *Host ingest*) and ADR-0002 *Amendment*.
- The 32-byte header, its exact field offsets and the coverage mask are
  implemented in `sw/hps/app/udp_ingest.hpp`/`.cpp` and exercised by
  `sw/hps/app/udp_ingest_test.cpp` over a real loopback socket.
