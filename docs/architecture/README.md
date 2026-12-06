# Architecture

Design documentation for the SoC build. One file per concern; keep each file
about one diagram or one table so it stays reviewable.

| Document | Status | Covers |
| --- | --- | --- |
| `cpcw-datapath.md` | Current | Plane-wave geometry, delay law, `tx_delay_offset`, Q formats, DAS/Hilbert throughput and F2S traffic |
| `memory-map.md` | Current | HPS address map, FPGA slave regions, OCRAM layout, DMA descriptors |
| `clock-plan.md` | TODO | PLLs, frequencies, reset topology, CDC inventory |
| `axi3-f2s-dma.md` | TODO | The three 64-bit AXI3 F2S masters, burst rules, `BVALID` barrier, backpressure |
| `amp-partitioning.md` | TODO | What runs on Core 0 / Core 1 / fabric, boot order, mailbox and `f2h_irq0` protocol |

Rules:

- Any interface change (width, address, clock, memory layout, Q format) is an ADR first.
- Diagrams live next to the text that explains them; no external-only links.
- Numbers carry units and a source (TRM page, datasheet, or measurement).
- Every resource claim is checked against the A4 budget: 40K LE / 15,880 ALM /
  270 M10K / 84 DSP blocks. "It fits" needs an arithmetic line.
