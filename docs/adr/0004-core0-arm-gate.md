# 0004 — Core 0 arm gate: `US_IOCTL_ARM` and RF bank parity ownership

- **Status:** accepted (ratified 2026-11-26); implemented in the driver, daemon and UAPI as described below
- **Date:** 2026-11-26
- **Deciders:** firmware/FPGA owner; driver + daemon owner
- **Affects:** sw/hps (driver, daemon, tests), sw/include (UAPI, display proto), docs
- **Fixes:** defect C3 (`docs/PROJECT_STATE.md`, ADR-0003 §8)

## Context

The Milestone C audit and two nights of live runs established one defect that
is not a rounding error and not an RTL bug: **the driver re-arms the fabric on
every `FRAME_DONE` without asking whether new RF arrived** (ADR-0003 §8).
`us_bf_arm_frame()` runs from the interrupt handler and from `START`; there is
no ABI that lets the ingest say "the bank for the next frame is complete". The
fabric then reads `US_BANK_FROM_FRAME_SEQ(FRAME_SEQ)` for a whole 17.2 / 51.6 /
86.0 ms while the UDP receive path may be filling that same bank.

Two observable consequences, both seen on silicon:

1. **Torn RF.** A sender slower than the fabric lets the fabric read a
   half-written bank. `DROP_COUNT` stays 0 because no datagram was lost.
2. **Stale RF.** When the sender stops entirely, the fabric re-beamforms the
   previous bank and writes a new PIX bank. The image is a valid CRC over the
   wrong acquisition. Software now *detects* it (`US_DISP_FLAG_STALE_RF`,
   verified on the wire on 2026-11-26: the flag is 0 for 24/24 live frames and
   flips to 1 within one frame of the sender stopping), but detection is not
   correction: the fix is to never start a frame without fresh RF.

The current ABI is frozen at magic `'B'`, commands 1–13 (`US_IOCTL_LAST` was
`SET_LOG_REF`). ADR-0003 §8 explicitly defers the fix to "a separate ADR and a
driver + daemon release together"; this is that ADR, and it is now **accepted**
and implemented. The Milestone C binary set stays frozen; the new set is a
release of its own.

## Decision

### 1. One additive ioctl: `US_IOCTL_ARM` (command 14)

```c
/* sw/include/us_beamformer_uapi.h — additive, no existing struct changes. */
struct us_arm {
	__u32 frame_seq;	/* complete ingest stream frame s            */
	__u32 bank;		/* s & 1: the bank the fabric may read       */
	__u32 write_bank;	/* (s + 1) & 1: the bank ingest fills next   */
	__u32 reserved;		/* 0                                         */
};

#define US_IOCTL_ARM  _IOW(US_IOC_MAGIC, 14, struct us_arm)
```

`SET_LOG_REF` stays command 13; command 14 is the only addition. `struct
us_arm` is 16 B and 4-byte aligned, so the ioctl has no compat packing issue.

Semantics:

- `ARM` means **"stream frame `s` is complete in `bank`, and the fabric may
  start one frame from it"**. It is the only call that releases the fabric
  after `START` when the gate is on.
- The **driver owns the frame index**. The wire sequence `s` and the fabric's
  `FRAME_SEQ` are independent counters: only the *bank parity* of the completed
  frame matters, because two banks and one completed frame per arm make the
  parity the whole contract. A sender that restarts at `s = 1` while the fabric
  is at `FRAME_SEQ = 40` is therefore safe; the driver decides from
  `STATUS.IDLE` what to do with the bank it was given.
- `STATUS.IDLE` set and `bank == FRAME_SEQ & 1`: arm `FRAME_SEQ` now.
- `STATUS.IDLE` set and `bank != FRAME_SEQ & 1`: the completed frame is the one
  *after* the fabric's next frame. **Skip** it (return `+1`, count
  `arm_skipped`) and leave the fabric idle; at most one completed frame is
  discarded at the
  start of a stream, and the next completion has the matching parity.
- A frame in flight and `bank == (FRAME_SEQ + 1) & 1`: **queue** it in
  `arm_pending`; `FRAME_DONE` arms it. `ARM` never returns `-EBUSY`: the
  ingest thread must not have to retry a frame that is already complete.
- A frame in flight and `bank == FRAME_SEQ & 1`: the ingest has overwritten the
  bank the fabric is reading right now. That is the torn-bank failure this ADR
  exists to prevent; return `-EINVAL` and let the daemon stop.
- Arm is idempotent for the frame the driver last armed (including the
  calibration frame `START` armed): a retry must not restart a frame. The
  `START` calibration arm is a one-time token, not part of the caller-sequence
  idempotency set: a sender that reuses that number must not be mistaken for
  the retry, or a torn bank is hidden.
- `STOP` clears the armed and pending state. `START` refreshes the published
  `FRAME_SEQ` from the CSR and arms one frame on the bank it names — the
  calibration frame on a fresh fabric — because no RF has arrived yet.
- `FRAME_DONE` publishes and **does not re-arm**. That single sentence is the
  whole fix. The first successful `ARM` switches the device to armed-on-demand
  for the rest of the open; a daemon that never calls it keeps the legacy
  cadence (`arm_gate` module parameter seeds the policy at probe, default 0).

### 2. RF bank parity ownership

There are three parties and one bank each; the contract is a table, not a
convention:

| Party | Owns | May write | Must not |
| --- | --- | --- | --- |
| `UdpRfReceiver` (ingest) | the bank it is filling, `s & 1` | only before `ARM(s)` and only while the driver is idle | write `bank` after `ARM(s)` until `FRAME_DONE` |
| Driver | the arm register, `FRAME_SEQ`, `LOG_REF_PEAK`, pools | `US_CSR_CONTROL` at the frame boundary | arm a bank the ingest is writing |
| Fabric | PIX bank `FRAME_SEQ & 1`, `FRAME_PEAK_ENV` | its own write ports | start a frame it was not armed for |
| Core 1 | ACC reads and telemetry in OCRAM/pool | never RF | never writes `CONTROL`/`FRAME_SEQ` |

The driver performs three independent checks and rejects the call if any fails:

```
bank       == (frame_seq & 1)                       /* the sender's own parity     */
bank       != write_bank                            /* ingest is on the other      */
write_bank == ((frame_seq + 1) & 1)                 /* and it is the only other    */
```

and then decides from the fabric's own state (never from `frame_seq`):

```
IDLE  && bank == FRAME_SEQ & 1          -> arm FRAME_SEQ now
IDLE  && bank != FRAME_SEQ & 1          -> skip (return +1, arm_skipped++)
BUSY  && bank == (FRAME_SEQ + 1) & 1    -> queue for FRAME_DONE
BUSY  && bank == FRAME_SEQ & 1          -> -EINVAL (torn bank: ingest overwrote
                                            the bank being read)
```

The parity check is what makes the ownership real: the ingest does not get to
name a frame *or* an arbitrary bank. It names only the bank it has finished
writing, and the driver derives which fabric frame that bank belongs to from
`FRAME_SEQ` and `STATUS.IDLE`. Two frames ahead (`FRAME_SEQ + 2`) aliases the
bank the fabric is about to read and can only arrive after the ingest has
already overwritten it, which is the refusal above. Skipping the odd-parity
frame at stream start is why a sender restart does not need a factory reset:
after one discarded completion the two counters are in lockstep again.

Memory ordering: the ingest thread calls `dma_wmb()` after the last datagram of
`s` is copied into the arena and before `ARM`. The driver does the register
write through the existing `us_bf_wr()` / `wmb()` path, at the frame boundary,
never mid-frame. `ARM` is not a substitute for the barrier; it is the handshake
that makes the barrier observable.

### 3. Who calls it

`us_daemon` owns the ingest and the ioctl file descriptor, so it calls `ARM`
from the ingest side when `stats().frames_complete` advances:

```
complete(s) -> ARM(s) -> (queued if busy) -> FRAME_DONE -> export -> no re-arm
```

`us_daemon` owns the ingest and the ioctl file descriptor, so it calls `ARM`
from the ingest frame callback, i.e. on the same thread that drains the UDP
socket (the daemon loop thread), when `frame_seq` `s` completes:

- `DevBeamformer::arm()` is the ioctl; `ENOTTY` is reported as `Unsupported`,
  any other error as `Error`.
- Right after `START`, `arm_at_start()` reads the published frame with
  `GET_FRAME` (a **non-destructive** `peek_frame`) and re-arms that same frame.
  This is what switches the driver to armed-on-demand *before* the calibration
  frame can complete; without it the first `FRAME_DONE` would still re-arm.
- Every subsequent completed RF frame arms exactly one frame. The daemon does
  **not** call `ARM` after `STOP`, for a frame it has already exported, or
  after a refusal.

The `STALE_RF` gate stays. With the arm gate enabled it is a *breach detector*
rather than a data condition: a `STALE_RF` frame while gated is a bug and is
logged as `C3 GATE BREACH`. Two wire bits were added to make the mode visible
to a host:

| Bit | Meaning |
| --- | --- |
| `US_DISP_FLAG_ARM_GATE` (frame flag, 1<<5) | this frame ran under the gate; `STALE_RF` on it is a breach |
| `US_DISP_ACK_ARM_GATE` (control ACK, 1<<5) | the daemon probed `ARM` and the gate is active |

With the gate on, a stalled sender produces **no frame at all**, so a host may
not wait for a `STALE_RF` frame to prove the stream stopped. `host/capture.py`
reads the flag from the fresh frames: gated means "no record after the sender
stops", legacy means "exactly one `STALE_RF` record". The existing
`frames_stale` counter and `STALE_RF` flag do not change meaning.

### 4. Fallback behaviour (the next milestone)

The ABI is additive and both directions must degrade safely. This is the
release order and the fallback for each mismatch:

| Situation | Behaviour |
| --- | --- |
| New driver, legacy daemon (never calls `ARM`) | Legacy cadence: re-arm on `FRAME_DONE`. A module parameter `arm_gate=0` (default) keeps this behaviour; `arm_gate=1` seeds armed-on-demand at probe. |
| New daemon, legacy driver (`ARM` → `-ENOTTY`) | Daemon logs `C3 unmitigated: arm ioctl absent`, clears `stats_.arm_gate` for the run, keeps the legacy cadence and keeps raising `STALE_RF`. It does not retry the ioctl per frame. |
| Gated, ingest stalls | No frame is armed, so **no frame is exported**. The daemon keeps the TCP display socket open but sends nothing; the host's reader reports a stalled stream. Exporting the last image with `STALE_RF` is explicitly forbidden as a fallback: it is the C3 lie with an extra label. |
| Gated, parity disagreement (`-EINVAL`) | The daemon logs the refusal, sets `arm_fatal_` and `run_once()` returns `-1`: `run()` exits, nothing more is exported. It does not retry and does not fall back to the legacy cadence: a parity disagreement is a sender bug. |
| `FRAME_SEQ` wrap (65,536 frames, ADR-0003 §6) | `ARM` never compares the wire sequence with `FRAME_SEQ`; only bank parity and `STATUS.IDLE` matter, so the 16-bit wrap changes nothing in the gate. One frame is unpublished at the wrap, exactly as today. |
| Driver reload against a fabric that kept running | `START` refreshes the published `FRAME_SEQ` from the CSR, so the daemon's first `ARM` names the real next frame instead of a stale cached 0. |

Release plan (all phases done in this change except the live sign-off):

1. **ADR.** Freeze the contract; the morning deployment used the pre-ADR
   binaries and relied on `STALE_RF`. ✅
2. **Driver.** Command 14, `struct us_arm`, `arm_gate` module parameter
   (default 0), pending queue, sysfs `arm_on_demand`/`arm_pending`/`arm_count`/
   `arm_deferred`/`arm_refused`, UAPI size check in `uapi_abi_test`. ✅
3. **Daemon.** Probe `ARM` at `START`, enable the gate on success, fall back on
   `-ENOTTY`, add `stats_.arm_gate`, `stats_.arms`, `stats_.frames_arm_refused`
   and the two wire bits. ✅
4. **Live sign-off.** 10 minutes at each `N_pw` with `frames_stale == 0`,
   `frames_arm_refused == 0`, and `check_ref.py` parity unchanged. **Open:** the
   host NIC dropped before this revision could be deployed, so the module
   default stays 0 and the daemon enables the gate itself; the default is not
   flipped to 1 until that evidence is in the journal.

## Consequences

- A dropped or late sender produces **no new frame** instead of a valid-CRC
  image of old DDR. The display freezes/stalls, which a clinician reads as "no
  data", not as "here is the artery".
- The fabric can no longer read a bank the receiver is filling, so the silent
  torn-RF path (drop count 0, half-written rows) is closed by construction.
- One frame of latency is unchanged (ADR-0003 §8 numbering).
- The driver keeps a module parameter as the escape hatch; a daemon from before
  this ADR keeps working.
- `ARM` must be called from the ingest thread; calling it from the export path
  would arm a frame the receiver may already be filling.
- If `STATUS.IDLE` semantics ever change, the `-EBUSY` gate must be re-derived.
  Today `IDLE` is bit 1 and is set between frames (`cpcw_sequencer`).

## Rejected options

| Option | Why not |
| --- | --- |
| Re-arm from `FRAME_DONE` but check `frames_complete` in the driver | The driver cannot see the ingest's arena state; that is the daemon's memory. It would be a cross-driver poke, not an ABI. |
| Arm from the ingest's first datagram (implicit gate) | The first datagram is the start of a frame, not the end of a complete one; it re-introduces torn reads. |
| Export the last image with `STALE_RF` when gated and idle | This is exactly the C3 defect plus a flag; the flag is already set for the legacy path and is not a substitute for not lying. |
| Make `arm_gate=1` the default in the same release as the ioctl | A driver that refuses to start without an `ARM` bricks every existing daemon image. Default 0, flip after live sign-off. |
| A new device node / sysfs knob instead of an ioctl | The arm decision is per frame and must be ordered with the ingest completion; a sysfs write has no place in that loop. |
| Put the arm gate in the fabric (an RTL "start only when bank valid" input) | It would need a new CSR and a fabric change for a software handshake; the sequencer already has `CONTROL.ENABLE`, and the bank choice is a driver decision. An RTL change also costs a re-fit and a new bitstream, which this defect does not justify. |

## Evidence

- ADR-0003 §8 (arm cadence) states the defect and defers the fix to this ADR;
  §6 defines `US_BANK_FROM_FRAME_SEQ`, the third parity check above.
- `docs/journal/2026-11-25.md` §9 and `docs/journal/2026-11-26.md`: live
  captures with `STALE_RF` 0 during streaming and 1 within one frame of the
  sender stopping, 0 CRC errors and 0 drops; `host/capture.py` asserts both
  halves.
- `sw/hps/app/us_daemon_test.cpp::test_stale_rf_flag` drives two exports from
  one RF completion and asserts the flag flips and `frames_stale` increments —
  the detection this ADR replaces with prevention.
- `sw/hps/app/us_daemon.cpp` (`US_DISP_FLAG_STALE_RF`, `US_DISP_FLAG_ARM_GATE`),
  `us_daemon.hpp` (`frames_stale`, `frames_arm_refused`, `arm_gate`,
  `rf_complete_at_export_`).
- `sw/hps/app/us_daemon_test.cpp`: `test_arm_gate_no_export_without_rf`
  (gated daemon with no sender exports 0 frames in 250 ms),
  `test_arm_gate_one_arm_per_rf_frame` (one ARM per completed RF frame, with
  `bank == frame_seq & 1` and `write_bank == !bank`, gated exports carry
  `ARM_GATE` and not `STALE_RF`), `test_arm_gate_refusal_is_fatal` (a parity
  drift stops the run with 0 exports).
- `sw/hps/app/uapi_abi_test.cpp`: `US_IOCTL_ARM` is command 14, `US_IOCTL_LAST`
  moved with it, `sizeof(struct us_arm) == 16`, `alignof == 4`.
- `sw/include/us_beamformer_uapi.h`: magic `'B'`, commands 1–14; this ADR added
  14 and changed no existing struct.
- `docs/journal/2026-11-26.md` records the implementation, the host-side
  semantics change in `host/capture.py`, and the open live sign-off.
- TRM 09 (Cortex-A9 MPU subsystem) for the bank/`FRAME_SEQ` phase is cited in
  ADR-0003 §6; the arm register is `US_CSR_CONTROL` in the fabric CSR map
  (`docs/architecture/cpcw-datapath.md`).

## Amendment — 2026-12-09: sign-off at the measured ceiling, decoupled export

The arm gate itself is unchanged. Four operational facts were settled on the
way to the live sign-off:

1. **Pacing.** The 10-minute window runs at the locked Path A slot —
   **18.0 / 18.0 / 19.0 ms per angle = 55.56 / 18.52 / 10.53 FPS** — not the
   63.6 / 21.2 / 12.7 FPS DAS compute floor. ADR-0002 Amendment 7.5 is the
   authority: the deployed bitstream measures 57.5 / 19.34 / 11.19 FPS
   (17.4 / 51.7 / 89.4 ms), and each slot was verified by a 180 s gate-on soak
   with 0 `arm_refused`, 0 stale and 0 drops. The gate fails below 90 % of the
   paced target.
2. **Stop allowance.** Up to **3** already-armed frames may drain after the
   sender stops (`--allow-post-stop 3`, previously 0). None may carry
   `STALE_RF`, and no frame may arrive after them. The fabric genuinely holds
   three armed frames in flight under the gate, so a zero allowance failed a
   clean stop.
3. **Restart safety.** The daemon drains the RF socket *before* installing the
   completion callback, discarding datagrams that arrived before `START`. A
   service restart during an active stream therefore cannot arm a bank from a
   frame the fabric never armed for.
4. **Decoupled export.** CRC and the blocking 192 KiB display write run on an
   export worker with a two-slot mailbox. A busy viewer makes the daemon drop
   the unsent back-buffer (`frames_export_dropped`) instead of delaying the
   loop, the RF drain or `US_IOCTL_ARM`; a skipped ARM is still counted only
   when the driver says so.

## Amendment — 2026-12-10: `arm_gate=1` is the deployed default

The gate is no longer an option a bring-up script remembers to request. The
driver module parameter `arm_gate` defaults to **1**, so `modprobe
us_beamformer` without arguments starts in armed-on-demand mode; `arm_gate=0`
remains only for a standalone driver test that wants the legacy FRAME_DONE
cadence. `us_beamformer_uapi.h` is unchanged (the ioctl encoding is stable),
and the daemon still probes `US_IOCTL_ARM` once and falls back only on
`-ENOTTY`.

Evidence with the deployed Path A bitstream and `arm_gate=1`:

* 180 s soak per mode: 0 refused ARMs, 0 stale frames, 0 drops.
* 600 s/mode sign-off: 33,206 / 11,108 / 6,313 frames at 55.35 / 18.52 /
  10.53 FPS, gate on all 50,627 frames, 0 drops/missed/stale, `check_ref`
  0 LSB (`host/out/arm_gate_signoff_audit.json`).
* Fit unchanged at the sign-off resource point: 79/84 DSP, `clk_100`
  WNS +0.344 ns (85 °C) / +0.303 ns (0 °C).
