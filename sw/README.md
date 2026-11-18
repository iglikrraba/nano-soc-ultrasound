# sw/ — AMP software

Core 0 runs Linux and owns the probe, the display and storage. Core 1 runs
FreeRTOS out of 64 KiB of OCRAM. The fabric owns the datapath. This tree is the
software side of [ADR-0002](../docs/adr/0002-cpcw-and-amp-architecture.md) and
of the invariants in `AGENTS.md` #8 and #9.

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
| `core1_gic.c` | host cc | yes, 5 cases | no |
| `mmu_core1.c` (tables) | host cc | yes | no (MMU enable is ARM-only) |
| `core1_main.c`, `boot_trampoline.S` | no ARM toolchain | reviewed only | no |
| `hps/driver/us_beamformer.c` | no kernel headers / cross cc | reviewed only | no |
| `hps/app/udp_ingest.*` | host g++ | yes, 9 cases + loopback burst | no |
| `include/us_beamformer_uapi.h` | host g++ | yes, ABI cross-check | no |
| `hps/neon_baseline/cpwc_neon.*` | host g++, scalar path | yes, 8 cases | no |

```sh
make -C sw/core1/test            # GIC + MMU tables, host cc
make -C sw/hps/app check         # UDP loopback burst, host g++
make -C sw/hps/neon_baseline check
```

No `uv`, no `pytest`, no GHDL and no Quartus are involved in any of these.

## Address map

Every address below needs a TRM page citation before sign-off; the corpus in
`docs/datasheets/` is empty in this worktree. Where a value came from a
different primary source, that source is named.

| Region | Base | Size | Source |
| --- | --- | --- | --- |
| DDR3 (ARM view) | `0x00000000` | 1 GiB | `socfpga_cyclone5_de0_nano_soc.dts:17`, `memory@0` |
| Reserved pool carve-out | `0x3F000000` | 4 MiB | this file, `no-map` in the DT overlay |
| OCRAM (Core 1) | `0xFFFF0000` | 64 KiB | `socfpga.dtsi:785`, `sram@ffff0000` |
| GIC distributor | `0xFFFED000` | 4 KiB | `socfpga.dtsi:49` |
| GIC CPU interface | `0xFFFEC100` | 256 B | `socfpga.dtsi:53` |
| A9 private timer | `0xFFFEC600` | 16 B | Cortex-A9 MPCore architecture |
| CSR aperture (LWHPS2FPGA) | `0xFF200000` | 64 KiB used | Platform Designer `h2f_lw` base — verify |
| UART0 (console) | `0xFFC02000` | — | `socfpga.dtsi:908` |

Note that DDR3 is at offset 0, not at `0xC0000000`: `0xC0000000` is the
FPGA-to-HPS window. Getting that wrong puts every pool address off by 3 GiB.

### Pool layout

One 4 MiB carve-out, so a single DT `memory-region` covers everything:

| Offset | Size | Use |
| --- | --- | --- |
| `0x000000` | 1,966,080 B | RF: 5 angles x 1536 x 128 int16, sample-major |
| `0x1E0000` | 786,432 B | accumulator: 256 x 768 int32 Q28.4 |
| `0x2A0000` | 196,608 B | pixel frame: 256 x 768 uint8, 0.235 dB/LSB |
| `0x2D0000` | 16 KiB | Core 1 L1 translation table (16 KiB aligned) |
| `0x2D4000` | 1 KiB | Core 1 L2 table for the top 1 MiB (see `mmu_core1.h`) |
| `0x2E0000` | 4 KiB | `struct core1_shared` telemetry |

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

1. **274 datagrams per angle, not 268.** `cpcw-datapath.md` derives 268 from a
   1472-byte payload, but 1472 is the whole UDP payload after IPv4+UDP headers,
   so an application header eats into it. With a 32-byte header the payload is
   1440 B and `ceil(393216 / 1440) = 274`. At 5 angles that is ~17.8k
   datagrams/s rather than ~17k — same conclusion, different number.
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
5. **The mmap window has to be 2 MiB, not 1.** The RF arena is
   5 x 393,216 B = 1.92 MiB, so a 1 MiB window could not map a whole
   multi-angle frame — it would have silently truncated to 2 angles in the
   common case. Caught by a compile-time assert, not by inspection.

## Not done yet

- No ARM cross toolchain, so `core1/` and `hps/driver/` have never been
  compiled. They are written against the real FreeRTOS-Kernel 11 ARM_CA9 port
  (staged in `/media/igli/externaldrive/soc-sources/FreeRTOS-Kernel`) and the
  6.12 kernel API, but "compiles" is an open claim.
- The NEON path has never executed: the host is x86-64.
- `us_csr_map.h` is a **proposed** interface. It needs an ADR before RTL
  implements it (AGENTS.md: interface changes are an ADR first).
- Physiological tracking on Core 1 is a skeleton with a documented TODO.
