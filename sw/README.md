# sw/ — AMP software

Core 0 runs Linux and owns the probe, the display and storage. Core 1 runs
FreeRTOS out of 64 KiB of OCRAM. The fabric owns the datapath. This tree is the
software side of [ADR-0002](../docs/adr/0002-cpcw-and-amp-architecture.md), of
[ADR-0003](../docs/adr/0003-csr-map-and-wire-format.md) (CSR map, UAPI and wire
format) and of the invariants in `CONTRIBUTING.md` #8 and #9.

```
include/us_csr_map.h            fabric register map, shared by all three worlds
include/us_beamformer_uapi.h    kernel <-> user ioctl ABI
core1/                          FreeRTOS application, linker script, MMU, GIC
hps/driver/                     platform driver, kbuild, DT overlay
hps/app/                        UDP RF ingest (recvmmsg) + loopback test
hps/neon_baseline/              scalar/NEON CPU reference for the datapath
```

## What is verified today

| Piece | Built | Tested | On hardware |
| --- | --- | --- | --- |
| `core1/` (FreeRTOS 11) | `arm-none-eabi-gcc` 14.2 → `core1.elf` + `.bin` (crc32 `0x2d817b93`) | host unit tests for GIC + MMU; link-time OCRAM asserts | yes: wall tracker live in OCRAM, `halt_reason 0` |
| `core1_gic.c`, `mmu_core1.c` | host cc | yes, 5 + 1 cases | yes: Core 1 boots and ticks with MMU and D-cache on |
| `hps/driver/us_beamformer.c` | kbuild vs linux-socfpga 6.12.43, `-W1` clean | modpost resolves every symbol | yes: deployed, `arm_gate=1` default, 50,751 sign-off frames |
| `hps/app/udp_ingest.*` | host g++ and `arm-linux-gnueabihf-g++` | unit cases + loopback burst, host and ARM | yes: live RF ingest with 0 drops |
| `include/us_beamformer_uapi.h` | host g++ and ARM g++ | ABI cross-check | yes: used by driver and daemon |
| `hps/neon_baseline/cpwc_neon.*` | host g++ (scalar) and ARM NEON | 10 cases on both; identical volume checksum | qemu-arm only |

```sh
make -C sw/core1/test                       # GIC + MMU tables, host cc
make -C sw/core1 FREERTOS_KERNEL=/path/to/FreeRTOS-Kernel
make -C sw/hps/app check                    # UDP loopback burst, host g++
make -C sw/hps/app CXX=arm-linux-gnueabihf-g++
make -C sw/hps/neon_baseline check          # scalar baseline
make -C sw/hps/neon_baseline arm            # ARM/NEON build (cpwc_neon.arm)
make -C sw/hps/driver dtbo                  # cpp + dtc, us_beamformer.dtbo
make -C sw/hps/driver KDIR=/path/to/linux-socfpga ARCH=arm \
     CROSS_COMPILE=arm-linux-gnueabihf-     # us_beamformer.ko
```

`sw/core1` links `-nostdlib`: `core1_libc.c` supplies memset/memcpy/memmove/memcmp
and `-lgcc` the division helpers, because newlib's syscall layer has no OS
underneath it here and 64 KiB of OCRAM leaves no room for it. The image is
22,484 B of text + 20 B of data + 14,336 B of bss and ends at `0xFFFF9818`,
leaving 21,480 B of headroom before the 4 KiB stack guard; `core1_ocram.ld`
asserts that at link time rather than leaving it to a script.

No `uv`, no `pytest`, no GHDL and no Quartus are involved in any of these.

## Address map

Every address is cited from the TRM corpus (`docs/datasheets/cyclone-v-trm/`,
printed page numbers) or from the board manual; the map itself is ratified by
[ADR-0003](../docs/adr/0003-csr-map-and-wire-format.md).

| Region | Base | Size | Source |
| --- | --- | --- | --- |
| DDR3 (ARM view, `memory@0`) | `0x00000000` | 1 GiB | TRM 01 p.2-17 (SDRAM window at the bottom of the MPU map; the size is configured at runtime) + board manual p.36 for the 1 GiB |
| Reserved pool carve-out | `0x3F000000` | 8 MiB | ADR-0003 #2, `no-map` in the DT overlay |
| OCRAM (Core 1) | `0xFFFF0000` | 64 KiB | TRM 12 p.13-4, Table 13-1 |
| GIC distributor | `0xFFFED000` | 4 KiB | TRM 09 p.10-72, Table 10-16 |
| GIC CPU interface | `0xFFFEC100` | 256 B | TRM 09 p.10-72, Table 10-16 |
| A9 private timer | `0xFFFEC600` | 16 B | TRM 09 p.10-72, Table 10-16 |
| CSR aperture (LWHPS2FPGA) | `0xFF200000` | 64 KiB used of 2 MiB | TRM 01 p.2-17, Table 2-2 ("Lightweight FPGA slaves", 2 MB) |
| UART0 (console) | `0xFFC02000` | 4 KiB | TRM 01 p.2-19, `address-map.tsv` |
| Ethernet (EMAC1) | `0xFF702000` | 8 KiB | TRM 01 p.2-18, `address-map.tsv` |

Two traps the citations settle. DDR3 is at offset 0, not at `0xC0000000`:
`0xC0000000` is the FPGA **slaves** region of the MPU map (TRM 01 p.2-17,
Table 2-2: 960 MB), not DRAM, and getting that wrong puts every pool address off
by 3 GiB. And the DE0-Nano-SoC wires **EMAC1** (`0xFF702000`, KSZ9031RN RGMII)
as `ethernet0` — EMAC0 at `0xFF700000` is the other instance, not the board's
MAC.

### Pool layout

One 8 MiB carve-out, so a single DT `memory-region` covers everything and the
addresses stay a power-of-two window:

| Offset | Size | Use |
| --- | --- | --- |
| `0x000000` | 2,293,760 B | `RF_A` — 5 angles x 1,792 x 128 int16, sample-major |
| `0x230000` | 2,293,760 B | `RF_B` — second RF bank |
| `0x460000` | 786,432 B | `ACC0` — int32 compound, 256 x 768 Q28.4 |
| `0x520000` | 196,608 B | `PIX_A` — uint8, 256 x 768, 0.235 dB/LSB |
| `0x550000` | 196,608 B | `PIX_B` — second pixel bank |
| `0x580000` | 16 KiB | Core 1 L1 translation table (16 KiB aligned) |
| `0x584000` | 1 KiB | Core 1 L2 table for the top 1 MiB (see `mmu_core1.h`) |
| `0x585000` | 4 KiB | `struct core1_shared` telemetry |
| `0x586000` | 786,432 B | `ACC1` — second accumulator bank |
| `0x646000`–`0x7FFFFF` | 1.73 MiB | unused, still reserved |

## AMP contract, as implemented

- **Core 1 boot.** U-Boot parks CPU1 at `0xFFFF0000`; the image replaces that
  parking loop and waits for `CORE1_GO_MAGIC` at `0xFFFFFCC0` before touching
  DDR. Linux never writes `cpu1startaddr`.
- **Interrupts.** `f2h_irq0[0]` is GIC 72 (SPI 40) for Core 1, `f2h_irq0[1]` is
  GIC 73 (SPI 41) for Core 0. Both level-sensitive, source is W1C; software
  clears the source before the CPU interface deactivates the interrupt. Each
  side only ever acks its own bit, so neither can steal the other's frame.
- **GIC ownership.** Core 0 configures the distributor. Core 1 writes only
  banked registers (CPU interface, PPIs) and single-ID write-1-to-set bits, and
  never writes `ICDDCR`. `core1/test/test_core1_gic.c` proves it against a fake
  register file, including the case where the SPI is mis-configured as
  edge-triggered.
- **Coherency.** There is none between fabric and CPUs (ADR-0002 #2). The pools
  are `no-map`, mapped write-combining from user space and `ioremap_wc()` in the
  kernel, and non-cacheable on Core 1. No side ever holds a dirty line, so there
  is no `dma_sync_*()` anywhere in the driver — by construction, not by luck.

## Findings worth keeping

1. **319 datagrams per angle, not 312.** `cpcw-datapath.md` derives 312 from a
   1472-byte payload, but 1472 is the whole UDP payload after IPv4+UDP headers,
   so an application header eats into it. With a 32-byte header the payload is
   1440 B and `ceil(458752 / 1440) = 319`. At 5 angles that is ~20.3k
   datagrams/s rather than ~19.9k — same conclusion, different number, and it
   sits exactly where `cpcw-datapath.md` puts the receiver budget.
2. **`recvmmsg()` timeouts do not cover the first datagram.** The `timeout`
   argument only applies to the messages after the first; the first receive
   uses `SO_RCVTIMEO`, which is infinite by default. A receiver that passes a
   timeout and gets no traffic blocks forever. `udp_ingest.cpp` sets both.
3. **GICC sits *below* GICD on this part** (`0xFFFEC100` vs `0xFFFED000`). The
   FreeRTOS ARM_CA9 port's `configINTERRUPT_CONTROLLER_CPU_INTERFACE_OFFSET`
   must therefore be `-0x0F00`, not the positive offset the Zynq demo uses.
4. **A 1 MiB MMU section cannot cover OCRAM and the GIC separately.** Both live
   in `0xFFF00000-0xFFFFFFFF`, so that megabyte needs 4 KiB pages; the rest of
   the map is sections.
5. **The mmap window has to be 4 MiB, not 2.** The RF arena is
   5 x 448 KiB = 2,240 KiB, so a 2 MiB window could not map a whole
   multi-angle frame — it would have silently truncated to four angles in the
   common case. Caught by a compile-time assert, not by inspection. The window
   selectors (`0x000000`, `0x400000`, `0x800000`) must also be multiples of the
   window size, because the driver selects the arena with
   `offset & ~(WINDOW_SIZE - 1)`.
6. **A self-consistent point-target test cannot see a delay-law bug.** The
   baseline had `(z + sqrt((xp-xe)^2 + z^2))/c` and a `-initial_times` term; the
   synthetic scene used the same law, so a point target still focused onto the
   pixel it was placed at (the law is 50 % too deep at broadside). What caught
   it is `test_delay_law_absolute()`, which compares the absolute sample index
   with the documented closed form, plus a 40-point comparison against
   `host/ref_fixed.py`'s integer model (Q9.6/UQ10.6 geometry, Q2.21 cos/sin,
   rounding `sqrt`) — the C baseline and the Python spec now agree bit for bit.
7. **FreeRTOS 11 rejects `configUSE_TASK_FPU_SUPPORT 0`.** The port accepts 1, 2
   or "undefined"; `0` fails the build with `#error`. Value 1 is the one that
   means "tasks are created without an FPU context and must call
   `vPortTaskUsesFPU()` to get one", which is what "Core 1 never touches the
   FPU" requires, so nothing pays a VFP save in the switch.

## Status

- Deployed and signed off on silicon since 2026-12-13 (A1–A5 bitstream,
  50,751 sign-off frames, 0 LSB against `host/ref_fixed.py`); see
  `docs/BENCH_LOG.md` for the measurements.
- Core 1 wall tracking runs in real time: `scan_us` 1.26–1.32 ms per frame,
  2.5 % of the 54 ms `N_pw = 3` frame budget.
- The NEON baseline executes under `qemu-arm -cpu cortex-a9` and matches the
  scalar path bit for bit (volume checksum `48df73abf7c806f0` from both); it
  has not been benchmarked on the A9 itself.
- Known follow-up: `SET_NPW` and `SET_ANGLES` are separate ioctls, so a
  `FRAME_DONE` landing between them can arm one frame with the new depth and
  the old steering. A combined control commit is left for a future ADR.
