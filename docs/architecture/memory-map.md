# Memory map

Physical addresses as the Cortex-A9 MPU sees them. Locked by
[ADR-0003](../adr/0003-csr-map-and-wire-format.md); the numeric definitions live
in `sw/include/us_csr_map.h` and every row cites the TRM corpus under
`docs/datasheets/cyclone-v-trm/` by printed page.

## HPS address space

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

## DDR3 carve-out at `0x3F000000`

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

### Double buffering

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

## OCRAM (`0xFFFF0000`–`0xFFFFFFFF`)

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

## Fabric-facing addresses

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
