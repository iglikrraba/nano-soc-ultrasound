# nano-soc-ultrasound

Real-time coherent plane-wave compounding (CPWC) medical ultrasound on a
Terasic DE0-Nano-SoC: an Intel Cyclone V SE `5CSEMA4U23C6` with dual Cortex-A9
HPS cores and FPGA fabric.

The fabric beamforms 128-channel RF into 256 × 768 B-mode frames covering
5–35 mm at 0.235 dB/LSB, compounds `N_pw ∈ {1, 3, 5}` plane-wave angles, and
writes pixels to a DDR3 carve-out shared with the HPS. Core 0 runs embedded
Linux (RF ingest, driver, display/control daemon); Core 1 runs FreeRTOS in
64 KiB of OCRAM and tracks the carotid wall frame-by-frame. On live silicon the
pipeline is bit-exact against the integer reference model: 0 LSB over 50,751
sign-off frames.

## Results

| Metric | Measured |
| --- | --- |
| Cyclone V `5CSEMA4U23C6` fit | 12,019 ALM (76 %), 22,056 FF (37 %), 177/270 M10K (66 %), 79/84 DSP (94 %) |
| Timing (`clk_100`, 85 °C / 0 °C) | WNS +0.356 / +0.636 ns, WHS +0.276 / +0.242 ns, Fmax 103.69 MHz / 106.79 MHz |
| Frame rate, `N_pw` 1 / 3 / 5 | 57.5 / 19.34 / 11.19 FPS free-running; locked pacing 55.56 / 18.52 / 10.53 FPS |
| FPGA vs `host/ref_fixed.py` | 0 LSB max error, PSNR ∞ dB, Pearson 1.000000 on carotid `N_pw` 1 / 3 / 5 |
| 600 s/mode live sign-off | 50,751 frames: 0 stale, 0 drops, 0 missed, `wrong_n_pw` 0 |
| Core 1 tracking latency | `scan_us` 1.26–1.32 ms per frame (2.5 % of the 54 ms `N_pw = 3` budget) |

### Live in-vivo carotid B-mode

![Live in-vivo carotid B-mode with tracked wall lines and ROI](docs/images/carotid_bmode_live.png)

A 256 × 768 frame from the deployed A1–A5 bitstream at `N_pw = 5`, plotted at
1:1 physical aspect (−19.05…+19.05 mm × 5…35 mm). The blue and orange lines are
Core 1's tracked anterior and posterior walls; the dashed rectangle is the wall
tracker ROI.

### Hardware vs reference model

![FPGA versus ref_fixed parity, three panels with zero difference](docs/images/fpga_vs_ref_parity.png)

Left to right: live FPGA output, the integer reference model
`host/ref_fixed.py`, and the pixel-wise absolute difference (all zero). Maximum
error 0 LSB, PSNR ∞ dB, Pearson correlation 1.000000.

### Coherent compounding: `N_pw = 1` vs `N_pw = 5`

![Single plane wave versus five-angle compounding on live silicon](docs/images/compounding_npw1_vs_npw5.png)

The same in-vivo carotid frame captured at single-angle rate (left, 55.6 FPS)
and with five-angle coherent compounding (right, 10.5 FPS). Compounding
suppresses speckle and clutter in the lumen and improves wall definition at
the cost of frame rate.

### Carotid lumen tracking on Core 1

![Lumen diameter, wall depths and Core 1 scan latency over 121 live frames](docs/images/carotid_lumen_tracking.png)

121 live frames at `N_pw = 3` and 18.52 FPS: lumen diameter oscillates
3.17–4.02 mm across the cardiac cycle while the tracked anterior and posterior
wall depths follow it. Core 1 completes each frame's 64-column wall scan in
1.26–1.32 ms, 2.5 % of the 54.0 ms frame budget, with 0 dropped and 0 missed
frames.

## System architecture

```mermaid
flowchart LR
    subgraph Host["Host PC"]
        RF["RF sender<br/>MTU-1500 UDP"]
        TOOLS["host.view / capture / check_ref"]
    end
    subgraph Core0["HPS Core 0: embedded Linux"]
        ING["udp_ingest<br/>recvmmsg RF rings"]
        DRV["us_beamformer.ko<br/>CSR, AXI3 F2S, arm gate"]
        DAEMON["us_daemon<br/>pacing + display"]
    end
    subgraph Fabric["FPGA fabric, 100 MHz"]
        SEQ["cpcw_sequencer + CSR"]
        DAS["16-lane DAS array<br/>delay, apodisation, sum"]
        POST["Hilbert, envelope, log2 LUT"]
        DMA["3 x 64-bit AXI3 F2S masters"]
    end
    subgraph Core1["HPS Core 1: FreeRTOS, 64 KiB OCRAM"]
        TRACK["wall_tracker<br/>lumen + wall motion"]
    end
    DDR[("DDR3 carve-out<br/>RF_A/B, ACC0/1, PIX_A/B")]

    RF -->|"UDP"| ING
    ING --> DAEMON
    DAEMON -->|"US_IOCTL_ARM"| DRV
    TOOLS <-->|"TCP"| DAEMON
    DRV <-->|"LWH2F CSR"| SEQ
    SEQ --> DAS --> POST
    DAS --> DMA
    POST --> DMA
    DMA <-->|"F2S_0 RF, F2S_1 ACC"| DDR
    DMA -->|"F2S_2 ACC + pixels"| DDR
    SEQ -->|"FRAME_DONE, GIC 73"| DRV
    SEQ -->|"FRAME_DONE, GIC 72"| TRACK
    TRACK -->|"telemetry"| DAEMON
```

### Asymmetric multiprocessing

Core 0 runs embedded Linux and owns acquisition, the platform driver, the
display/control daemon and storage. Core 1 is released once per cold boot by
U-Boot at OCRAM `0xFFFF0000` and runs FreeRTOS with static allocation only. Its
16 KiB L1 translation table lives in non-cacheable DDR3; its 4 KiB exception
stack window is split into five banked mode stacks (ADR-0005). Core 1 never
writes `ICDDCR`; the GIC belongs to Core 0. `f2h_irq0[0]` is GIC 72 for Core 1
and `f2h_irq0[1]` is GIC 73 for Core 0, both level-sensitive from a W1C status
register.

### Fabric beamformer

- **16 parallel DAS lanes**, one channel contribution per lane per clock,
  emitting one beamformed pixel every 8 clocks (12.5 Mpix/s, 15.73 ms per
  angle). Each lane uses four DSP multipliers; the 6-term `frac·Δ` interpolation
  is an ALM shift-add. Total 79 of 84 DSP blocks (64 lane, 2 row constants,
  2 steering, 8 Hilbert, 1 envelope, 2 sequencer). Each lane has a 17-stage
  pipelined square root.
- **RF ring**: 128 M10K, 512 samples × 128 channels, int16, odd/even
  interleaved so interpolation pairs never contend with the write port.
- **Post-DAS**: 15-tap Q1.15 Hilbert on the final angle only, envelope, and an
  8-bit `log2` LUT (0.235 dB/LSB). Accumulators are int32: Q26.6 per angle,
  Q28.4 compounded.
- **Three 64-bit AXI3 F2S masters** (FPGA-to-SDRAM): `F2S_0` reads RF, `F2S_1`
  reads the int32 accumulator for compounding, `F2S_2` writes compounded
  accumulator rows and final pixels. A `BVALID` barrier between angles holds
  the next angle's accumulator access until the previous write completes.
  `ACC0`/`ACC1` and `PIX_A`/`PIX_B` alternate by `FRAME_SEQ & 1`, so a consumer
  can read one bank while the fabric fills the other.

### Arm gate and freshness

The driver re-arms the fabric only when new RF is complete. `US_IOCTL_ARM`
(ADR-0004, module parameter `arm_gate=1` by default) arms a specific stream
frame and bank; `FRAME_DONE` publishes the result but does not arm again.
`STALE_RF`, missing datagrams and torn-bank refusals are surfaced in the wire
header and fail the capture, checker and sign-off tools rather than passing as
a stale image.

### Reference model and verification

`host/ref_fixed.py` is the integer specification of record for every Q format,
delay, interpolation, Hilbert and log step; `host/ref_fp64.py` is the
floating-point truth model. The fabric is bit-exact against `ref_fixed` in
simulation and on silicon, and `host/check_ref.py` verifies live frames pixel
by pixel. The full 256 × 768 GHDL frame is an opt-in ~13 h regression
(`CPCW_TOP_SLOW=1`); the scaled `sim/cpcw_top` suite, the stage testbenches and
the host suite run in the offline gate.

## Repository layout

```
rtl/            synthesised VHDL-2008 (packages in rtl/pkg/)
tb/             testbench entities
sim/            per-testbench Makefile + cocotb modules (sim/smoke is the harness self-test)
quartus/        .qpf/.qsf/.sdc, HPS subsystem generator and handoff
host/           Python reference models, probe emulator, live tools, live viewer
sw/hps/         Core 0 Linux user-space, UDP ingest, driver, NEON baseline
sw/core1/       Core 1 FreeRTOS application, linker script, MMU and GIC code
boot/           boot-stack build scripts and SD-card runbook
docs/           architecture, ADRs, board notes, datasheet corpus, bench records, images
scripts/        offline gate, default-ROM generator, gallery renderer
```

## Build and test

The host tools and cocotb environment live in one `uv` environment:

```sh
uv sync
uv run pytest -q                              # host reference models and tool tests
scripts/check_offline.sh                      # all offline gates: pytest, C sender, Core 1,
                                              # driver/app checks, generators, fast sims
```

Simulation and synthesis:

```sh
# Analysis + elaboration (dependency order comes from ghdl -m)
mkdir -p build/ghdl
ghdl -i --std=08 --workdir=build/ghdl -frelaxed $(find rtl -name '*.vhd')
ghdl -m --std=08 --workdir=build/ghdl -frelaxed tb_<name>

uv run make -C sim/smoke                      # cocotb/GHDL testbenches
uv run make -C sim/cpcw_top                   # scaled-row full-system suites (~30 min)
CPCW_TOP_SLOW=1 uv run make -C sim/cpcw_top   # full 256 x 768 frame (~13 h)

# Quartus Prime Lite 25.1std; put quartus_sh on PATH or set QUARTUS_BIN
quartus_sh --flow compile quartus/nano_soc_us
```

Target builds (toolchain paths are overridable, see `CONTRIBUTING.md`):

```sh
make -C sw/core1 FREERTOS_KERNEL=/path/to/FreeRTOS-Kernel
make -C sw/hps/app check                      # host UDP ingest / daemon / UAPI tests
make -C sw/hps/app check-cross                # ARM cross-build of the apps
make -C sw/hps/driver KDIR=/path/to/linux-socfpga ARCH=arm \
     CROSS_COMPILE=arm-linux-gnueabihf-       # us_beamformer.ko
boot/build_boot_stack.sh                      # all boot artifacts into $SOCK_BUILD
```

## Live bench

With the board on the bench link (`192.168.10.2`, root over SSH) and
`us-beamformer.service` running:

```sh
make -C host                                   # build host/rf_send (C)
uv run python -m host.view --host 192.168.10.2 --n-pw 3 --show-roi
uv run python -m host.replay --source carotid --n-pw 5 --loop
uv run python -m host.check_ref --source carotid --n-pw 5 --png host/out/parity.png
uv run python -m host.capture --suite --vs-ref --outdir host/out
uv run python -m host.arm_gate_signoff --host 192.168.10.2 --seconds 30 --modes 1,3,5
uv run python scripts/render_gallery.py        # rebuild docs/images from host/out captures
```

The board, SD-card and flashing safety rules are in `CONTRIBUTING.md`; the
card layout and bring-up runbook are in `boot/README.md`.

## Documentation

- [CONTRIBUTING.md](CONTRIBUTING.md) — toolchain, build commands, architecture and RTL invariants, hardware safety
- [docs/adr/](docs/adr/) — architecture decision records (ADR-0002 datapath/AMP, ADR-0003 CSR map and wire format, ADR-0004 arm gate, ADR-0005 Core 1 stacks)
- [docs/architecture/cpcw-datapath.md](docs/architecture/cpcw-datapath.md) — geometry, Q formats, pipeline and resource numbers
- [docs/architecture/memory-map.md](docs/architecture/memory-map.md) — HPS address map and DDR3 carve-out
- [docs/BENCH_LOG.md](docs/BENCH_LOG.md) — measured silicon results and sign-off records
- [docs/CHANGELOG.md](docs/CHANGELOG.md) — engineering history
- [docs/board/README.md](docs/board/README.md) — DE0-Nano-SoC pinout and peripheral notes
- [docs/datasheets/README.md](docs/datasheets/README.md) — greppable Cyclone V TRM and board manual corpus
- [boot/README.md](boot/README.md), [host/README.md](host/README.md), [quartus/README.md](quartus/README.md), [sw/README.md](sw/README.md), [sw/core1/README.md](sw/core1/README.md) — subsystem notes

## License

The repository is released under GPL-2.0-only (see [LICENSE](LICENSE)).
VHDL files under `rtl/` carry CERN-OHL-S-2.0 SPDX headers; the SPDX identifier
in each source file is authoritative.
