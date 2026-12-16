// SPDX-License-Identifier: GPL-2.0-only
/*
 * us_beamformer.c - Linux platform driver for the CPWC beamformer fabric.
 *
 * Responsibilities, in the order they matter:
 *
 *   1. Install the data path. The three F2S masters write into reserved DDR3
 *      pools and the fabric raises f2h_irq0[1] when a compounded frame is
 *      complete. The driver exposes those pools to user space with mmap()
 *      instead of copying frames through the kernel: at 5 angles the pixel
 *      frame is 192 KiB every 78 ms, and a copy would be pure waste.
 *
 *   2. Drop the interrupt. f2h_irq0[1] is GIC 73 (SPI 41), LEVEL-sensitive,
 *      and the fabric status register is W1C (CONTRIBUTING.md #8). The handler must
 *      write the status bit back before it returns, or the line stays asserted
 *      and the CPU re-enters the handler forever. It is never configured as
 *      edge-triggered: the DT says IRQ_TYPE_LEVEL_HIGH and the GIC keeps it
 *      that way.
 *
 *   3. Never cache a pool. There is no coherency between the fabric and the
 *      A9s (ADR-0002 #2). The pools are `no-map', so there are no struct pages
 *      and dma_alloc_coherent() cannot be used; they are mapped write-combining
 *      for user space and ioremap_wc() in the kernel, so neither side ever
 *      holds a dirty cache line. That is why no dma_sync_*() call appears in
 *      this file - there is nothing to sync, by construction.
 *
 * Register map: sw/include/us_csr_map.h (shared with Core 1 and user space).
 * UAPI: sw/include/us_beamformer_uapi.h.
 */
#include <linux/bitops.h>
#include <linux/cdev.h>
#include <linux/delay.h>
#include <linux/fs.h>
#include <linux/interrupt.h>
#include <linux/io.h>
#include <linux/ioctl.h>
#include <linux/kernel.h>
#include <linux/ktime.h>
#include <linux/mm.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/of.h>
#include <linux/of_address.h>
#include <linux/platform_device.h>
#include <linux/poll.h>
#include <linux/slab.h>
#include <linux/spinlock.h>
#include <linux/sysfs.h>
#include <linux/uaccess.h>
#include <linux/wait.h>

#include "us_beamformer_uapi.h"
#include "us_csr_map.h"
#include "us_angle_q21.h"
#include "us_arm_decision.h"
#include "us_frame_seq.h"

/* Re-arm the 1-frame-lagged log reference from the frame the fabric just
 * finished. Disable only to capture a single frame whose peak is unknown. */
static bool auto_peak = true;
module_param(auto_peak, bool, 0644);
MODULE_PARM_DESC(auto_peak,
		 "write FRAME_PEAK_ENV into LOG_REF_PEAK on every frame (default 1)");

/*
 * ADR-0004 arm gate. `arm_gate=0` keeps the historical cadence (re-arm from
 * FRAME_DONE) so a daemon from before ADR-0004 still streams; a daemon that
 * calls US_IOCTL_ARM switches the device to armed-on-demand for the rest of
 * the open, whether or not this parameter was set. `arm_gate=1` starts in
 * armed-on-demand mode: START still arms the calibration frame (index 0), and
 * every later frame needs an explicit ARM. A standalone driver test that just
 * wants frames can set arm_gate=0.
 */
static bool arm_gate = true;
module_param(arm_gate, bool, 0644);
MODULE_PARM_DESC(arm_gate,
		 "start in ADR-0004 armed-on-demand mode (default 1: the fabric runs only frames named by US_IOCTL_ARM)");

#define US_DRV_NAME		"us_beamformer"
#define US_N_PW_MIN		1u
#define US_N_PW_MAX		5u

struct us_bf_window {
	phys_addr_t phys;
	size_t size;
	void __iomem *kva;	/* ioremap_wc(), may be NULL if unused */
};

struct us_bf {
	struct device *dev;
	void __iomem *csr;
	int irq;

	/* One fabric instance per SoC, so a single chardev is enough and the
	 * open() path does not need to guess which one it got. */
	struct cdev cdev;
	struct class *class;
	dev_t devno;

	struct us_bf_window rf_a;
	struct us_bf_window rf_b;
	struct us_bf_window acc;
	/* PIX_A immediately followed by PIX_B: one window, two banks. */
	struct us_bf_window pixel;

	/* Protects the cached frame descriptor and the statistics. */
	spinlock_t lock;
	struct us_frame_info frame;
	u64 last_irq_ns;
	u64 irq_count;
	u64 spurious_irq;
	u64 overrun;
	u64 fabric_errors;
	u64 busy_ns;

	wait_queue_head_t wait;

	/* Serialises ioctl register writes against each other, not against the
	 * IRQ: every register write here is a single 32-bit store. */
	struct mutex ioctl_lock;

	bool started;
	bool stopping;		/* STOP in progress: do not re-arm on FRAME_DONE */
	bool have_frame;	/* at least one completion since open: poll EPOLLIN */
	bool log_ref_override;	/* SET_LOG_REF named an explicit reference */
	unsigned long open_flag;	/* one daemon per fabric instance */
	u32 n_pw;
	u32 drops;

	/* Arm gate (ADR-0004). `arm_on_demand` becomes true on the first
	 * successful US_IOCTL_ARM and then FRAME_DONE never re-arms on its own:
	 * the daemon names the frame it has finished ingesting, and a missing
	 * ARM means no new frame instead of a stale-DDR image. `arm_pending`
	 * holds the one ARM that arrived while the fabric was still busy; two
	 * banks mean at most one frame can be waiting. */
	bool arm_on_demand;
	bool arm_pending;
	bool have_last_arm;
	bool start_retry_armed;
	u32 pending_bank;
	u32 pending_seq;
	u32 start_retry_seq;
	u32 start_retry_bank;
	u32 last_arm_seq;
	u32 last_arm_bank;
	u64 arm_count;
	u64 arm_deferred;
	u64 arm_skipped;
	u64 arm_refused;
};

/* ------------------------------------------------------------------------- */
/* Register access                                                           */
/* ------------------------------------------------------------------------- */

static inline u32 us_bf_rd(struct us_bf *bf, u32 off)
{
	return readl(bf->csr + off);
}

static inline void us_bf_wr(struct us_bf *bf, u32 off, u32 val)
{
	writel(val, bf->csr + off);
}

/* n_pw is latched by the IRQ handler (angle_mask/n_pw of the cached frame),
 * so every other reader and writer takes the same spinlock. */
static u32 us_bf_get_n_pw(struct us_bf *bf)
{
	unsigned long flags;
	u32 v;

	spin_lock_irqsave(&bf->lock, flags);
	v = bf->n_pw;
	spin_unlock_irqrestore(&bf->lock, flags);
	return v;
}

static void us_bf_set_n_pw(struct us_bf *bf, u32 v)
{
	unsigned long flags;

	spin_lock_irqsave(&bf->lock, flags);
	bf->n_pw = v;
	spin_unlock_irqrestore(&bf->lock, flags);
}

/*
 * Point the fabric at one RF/PIX bank pair and the fixed accumulator.
 *
 * RF and PIX are double-buffered on the frame index k: the fabric reads RF bank
 * k and writes PIX bank k. What the fabric exposes is FRAME_SEQ, the count of
 * *completed* frames, so after frame k it reads k + 1 and the next frame's bank
 * is US_BANK_FROM_FRAME_SEQ(FRAME_SEQ) (ADR-0003 amendment 2026-11-24). The
 * driver derives the bank from the register instead of keeping its own toggle:
 * a missed interrupt, an overrun or a STOP/START cycle would desynchronise a
 * toggle from the fabric, while the register cannot go out of phase with
 * itself. RF_POOL and PIXEL_POOL name the bank for the *next* frame.
 *
 * The fabric latches all three registers at frame start (ADR-0003 2.1), so a
 * write here can never tear a frame that is already in flight, and it must not
 * start a new frame before this write lands.
 */
static void us_bf_program_pools(struct us_bf *bf, u32 bank)
{
	phys_addr_t rf = bf->rf_a.phys + bank * US_POOL_RF_BANK_BYTES;
	phys_addr_t pix = bf->pixel.phys + bank * US_POOL_PIX_BANK_BYTES;

	us_bf_wr(bf, US_CSR_ACC_POOL, (u32)bf->acc.phys);
	us_bf_wr(bf, US_CSR_RF_POOL, (u32)rf);
	us_bf_wr(bf, US_CSR_PIXEL_POOL, (u32)pix);
}

/*
 * Publish the next frame's bank pair and log reference, then arm the frame.
 *
 * The order is the whole point. The fabric latches RF/ACC/PIX and LOG_REF_PEAK at
 * frame start, so the arm must be the *last* write; `wmb()` keeps the posted MMIO
 * stores in program order on the device side before the CONTROL write. And the
 * stream runs SINGLE_SHOT, so after FRAME_DONE the fabric halts instead of
 * free-running into frame N+1: it cannot start a frame until this CONTROL write
 * arrives, so it can never latch a bank the driver has not finished setting up
 * (ADR-0003 2.1).
 *
 * The bank comes from FRAME_SEQ, read here rather than carried in the driver:
 * FRAME_SEQ is the number of completed frames, which is exactly the index of
 * the frame this arm starts, and the sequencer holds it stable in IDLE between
 * FRAME_END and this write. That keeps the pool pair and the published sequence
 * in phase across a missed interrupt and across STOP/START.
 *
 * Note what this does *not* do: it does not wait for user space to finish
 * filling the RF bank for the frame it is about to start. That gate is
 * US_IOCTL_ARM (ADR-0004): in armed-on-demand mode the daemon calls it after
 * the last datagram of a frame lands, and FRAME_DONE never re-arms on its own.
 * The legacy cadence - re-arm on every completion, trusting the sender to stay
 * a frame ahead - is what ADR-0003 (amendment 2026-11-24) described as defect
 * C3 and is only kept for a daemon that never calls ARM.
 *
 * Caller holds bf->lock (hard IRQ or the ARM/START ioctl path).
 */
static void us_bf_arm_frame(struct us_bf *bf)
{
	u32 ctrl = US_CTRL_ENABLE | US_CTRL_IRQ_GLOBAL_EN | US_CTRL_SINGLE_SHOT;
	u32 bank = US_BANK_FROM_FRAME_SEQ(us_bf_rd(bf, US_CSR_FRAME_SEQ));

	us_bf_program_pools(bf, bank);

	/* 1-frame lagged peak: the frame just written was compressed against the
	 * previous value; latch its peak for the next one. PIXEL_POOL stays 192 KiB
	 * uint8 and there is no second DDR3 pass (ADR-0003 amendment). Both peak
	 * registers are 18-bit raw envelope magnitudes, so a zero peak means the
	 * frame produced no envelope and must not overwrite a good reference.
	 *
	 * SET_LOG_REF writes 0 to hand the reference back to this loop and a
	 * non-zero value to name an explicit reference; without the override
	 * flag every ARM would replace the calibration the daemon just chose. */
	if (auto_peak && !bf->log_ref_override) {
		u32 peak = us_bf_rd(bf, US_CSR_FRAME_PEAK_ENV) & US_PEAK_ENV_MASK;

		if (peak != 0u)
			us_bf_wr(bf, US_CSR_LOG_REF_PEAK, peak);
	}

	wmb();
	us_bf_wr(bf, US_CSR_CONTROL, ctrl);
}

/*
 * STOP disables the frame engine through CONTROL, but the sequencer samples
 * `enable` only in IDLE: a frame already running finishes. START likewise
 * pulses `start`, which is ignored unless the sequencer is in IDLE. Wait for
 * the in-flight frame to drain before returning from STOP, and before pulsing
 * START, or the START pulse is lost and the fabric sits idle forever.
 *
 * Must be called outside bf->lock: the FRAME_DONE IRQ runs the handler that
 * wakes this queue. Bounded so a dead fabric cannot wedge the ioctl with
 * IRQs enabled for longer than the caller's patience.
 */
#define US_IDLE_TIMEOUT_MS 200u

static int us_bf_wait_idle(struct us_bf *bf)
{
	long rc;

	rc = wait_event_interruptible_timeout(
		bf->wait,
		(us_bf_rd(bf, US_CSR_STATUS) & US_STATUS_IDLE) != 0u,
		msecs_to_jiffies(US_IDLE_TIMEOUT_MS));
	if (rc < 0)
		return rc;			/* -ERESTARTSYS */
	if (rc == 0)
		return -ETIMEDOUT;
	return 0;
}

/*
 * WAIT_FRAME must compare against the *cached* descriptor, not the CSR.
 * FRAME_SEQ is free-running and can move between the wait condition and the
 * snapshot, which loses a frame the caller was told about; worse, the raw CSR
 * read is not synchronized with STOP, so a stopped device can leave the
 * waiter asleep for a full timeout. Reading bf->frame.frame_seq and
 * bf->stopping under bf->lock makes the condition and the snapshot one
 * monotonic sequence, and STOP wakes the queue to end the wait early.
 */
static bool us_bf_frame_moved(struct us_bf *bf, u32 seq)
{
	unsigned long flags;
	bool moved;

	spin_lock_irqsave(&bf->lock, flags);
	moved = bf->frame.frame_seq != seq || bf->stopping;
	spin_unlock_irqrestore(&bf->lock, flags);
	return moved;
}

/* ------------------------------------------------------------------------- */
/* Drained soft reset                                                        */
/* ------------------------------------------------------------------------- */
/*
 * Post-reset STATUS.IDLE poll. Same 200 ms budget as the interruptible wait
 * STOP uses, but counted in 1 ms sleeps instead of waiting on the wake queue:
 * a drained abort raises no interrupt (it clears the source), so a wait_event
 * here would only ever wake on its own timeout and report a timeout for a
 * fabric that is already idle.
 */
#define US_IDLE_POLL_MS 200u

static int us_bf_poll_idle(struct us_bf *bf)
{
	unsigned int i;

	for (i = 0u; i < US_IDLE_POLL_MS; i++) {
		if ((us_bf_rd(bf, US_CSR_STATUS) & US_STATUS_IDLE) != 0u)
			return 0;
		msleep(1);
	}
	return -ETIMEDOUT;
}

/*
 * CONTROL.SOFT_RESET is a *drained abort* since ADR-0003 amendment 2026-12-12
 * (A3): the sequencer stops issuing, lets every AXI master leave the bus,
 * clears its sticky errors and returns to IDLE without resetting das_array, the
 * ring or the post-DAS pipeline. Two consequences sit on this side:
 *
 *   - software must wait for STATUS.IDLE before arming again, so the wait is
 *     the same bounded one STOP uses and a timeout is *reported*, never spun
 *     on: a fabric that will not drain must not wedge the caller;
 *   - the CSR's soft reset clears the whole IRQ_ENABLE mask, including Core 1's
 *     bit 0, because the mask is part of the enable state. Core 1 only writes
 *     its bit at boot, so the driver re-arms the mask with one write-1-to-set
 *     store (A5). That is an *enable*, not an acknowledgement: it cannot steal
 *     or clear Core 1's frame interrupt, it only restores the gate after the
 *     reset that wiped it.
 *
 * Returns 0 when the fabric is idle again, -ETIMEDOUT when it is not (the
 * caller then degrades: STOP/START report the timeout, release logs and
 * continues).
 */
static int us_bf_soft_reset(struct us_bf *bf)
{
	u32 saved_en;
	u32 restore;
	int ret;

	/* The drained SOFT_RESET clears FRAME_SEQ and the whole IRQ mask in
	 * fabric (A5). Core 1 owns IRQ_ENABLE[0], and Core 0 owns only its own
	 * frame-done and error gates, so sample the mask *before* the pulse and
	 * put Core 1's bit back exactly as we found it: an emergency reset must
	 * not silently unplug the tracker's level line, nor force-enable a bit
	 * Core 1 deliberately masked. */
	saved_en = us_bf_rd(bf, US_CSR_IRQ_ENABLE);
	restore = US_IRQ_FRAME_DONE_CORE0 |
		  (saved_en & US_IRQ_FRAME_DONE_CORE1);

	us_bf_wr(bf, US_CSR_CONTROL, US_CTRL_SOFT_RESET);
	ret = us_bf_poll_idle(bf);

	/* Drop any latch the reset could not clear (it clears them itself, but a
	 * handler that ran in between may have set one again). */
	us_bf_wr(bf, US_CSR_IRQ_STATUS, US_IRQ_FRAME_DONE_CORE0 | US_IRQ_ERROR);

	/* Only a fully drained reset re-arms the error gate. Still stuck: leave
	 * ERROR masked so a sticky source cannot storm GIC 73, but keep both
	 * frame-done gates armed - those are the lines the tracker and the
	 * daemon live on. */
	if (ret == 0)
		restore |= US_IRQ_ERROR;

	/* W1S at 0x010: the reset zeroed the mask, so this re-arms only the bits
	 * named here and cannot clear Core 1's bit as a side effect. */
	us_bf_wr(bf, US_CSR_IRQ_ENABLE, restore);
	return ret;
}

/* ------------------------------------------------------------------------- */
/* Interrupt                                                                 */
/* ------------------------------------------------------------------------- */
/*
 * level-sensitive, W1C source. Three things must be true for this handler to
 * be correct on real silicon:
 *   - the status read and the W1C write happen before the GIC EOI, which the
 *     GIC does for us after we return IRQ_HANDLED;
 *   - a status word with no enabled bit is treated as spurious, not as a
 *     reason to clear everything, so a mis-routed interrupt from Core 1's
 *     side is visible in the counters instead of silently masked;
 *   - the error bit is masked after it is reported. `cpcw_sequencer.err_r`
 *     latches a bus/watermark error until the fabric is reset, so clearing
 *     IRQ_STATUS alone re-latches it on the next clock and the level line
 *     would storm GIC 73 forever with a hard IRQ handler that cannot make
 *     progress. Clearing IRQ_ENABLE[2] drops the line; the event stays
 *     visible in `fabric_errors` and the kernel log.
 */
static irqreturn_t us_bf_irq(int irq, void *data)
{
	struct us_bf *bf = data;
	unsigned long flags;
	u32 status;
	u32 enabled;
	bool frame_done;
	u64 t0;
	u64 now;

	t0 = ktime_get_mono_fast_ns();

	status = us_bf_rd(bf, US_CSR_IRQ_STATUS);
	enabled = us_bf_rd(bf, US_CSR_IRQ_ENABLE);

	if ((status & enabled & US_IRQ_ALL) == 0u) {
		/* A pending bit 0 belongs to Core 1's own GIC line: this handler
		 * must not count it as spurious, ack it, or republish a frame
		 * from it. */
		if ((status & US_IRQ_FRAME_DONE_CORE1) != 0u)
			return IRQ_NONE;
		/* Do not ack what we did not enable: the line belongs to
		 * someone else (Core 1 owns bit 0 of the same register) and
		 * clearing it here would steal its interrupt. */
		spin_lock_irqsave(&bf->lock, flags);
		bf->spurious_irq++;
		spin_unlock_irqrestore(&bf->lock, flags);
		return IRQ_NONE;
	}

	/* W1C for our bits only. Bit 0 (Core 1) is deliberately left alone. */
	frame_done = (status & enabled & US_IRQ_FRAME_DONE_CORE0) != 0u;
	if (frame_done)
		us_bf_wr(bf, US_CSR_IRQ_STATUS, US_IRQ_FRAME_DONE_CORE0);
	if ((status & enabled & US_IRQ_ERROR) != 0u) {
		/* Mask first, then W1C: err_r is sticky in the fabric, so the
		 * order is what guarantees the line drops even though the
		 * status bit re-latches. The clear is a write-1-to-clear on
		 * its own register (ADR-0003 A5), so there is no
		 * read-modify-write here and Core 1's bit 0 cannot be lost to
		 * a read that raced its boot. */
		us_bf_wr(bf, US_CSR_IRQ_ENABLE_CLR, US_IRQ_ERROR);
		us_bf_wr(bf, US_CSR_IRQ_STATUS, US_IRQ_ERROR);
		spin_lock_irqsave(&bf->lock, flags);
		bf->fabric_errors++;
		spin_unlock_irqrestore(&bf->lock, flags);
		dev_err_ratelimited(bf->dev,
				    "fabric error (sticky: DMA/ring watermark); "
				    "error IRQ masked, restart needed\n");
	}

	now = ktime_get_mono_fast_ns();

	spin_lock_irqsave(&bf->lock, flags);
	if (bf->have_frame) {
		u32 seq = us_bf_rd(bf, US_CSR_FRAME_SEQ);

		/* The completion IRQ is raised once per compounded frame; if
		 * the fabric is already ahead by more than one frame the user
		 * space consumer is too slow. Count it, do not hide it.
		 * FRAME_SEQ is 16 bits and wraps 65535 -> 0, so the distance
		 * is serial arithmetic: a raw `>` reports the whole 65535-
		 * frame range as an overrun at every wrap. */
		bf->overrun += us_seq16_overrun(seq, bf->frame.frame_seq);
	}
	bf->frame.frame_seq = us_bf_rd(bf, US_CSR_FRAME_SEQ);
	bf->frame.angle_mask = (1u << (bf->n_pw ? bf->n_pw : 1u)) - 1u;
	bf->frame.n_pw = bf->n_pw;
	bf->frame.drops = bf->drops;
	bf->frame.timestamp_ns = now;
	/* A completion makes the sequence meaningful even when the register
	 * reads 0: that is the 65536th completed frame, not "nothing yet".
	 * poll() uses this flag for EPOLLIN because `seq != 0` would go quiet
	 * for one frame per wrap. */
	if (frame_done)
		bf->have_frame = true;
	/* FRAME_SEQ is the completed-frame count, so the pixels just published are
	 * the frame FRAME_SEQ - 1 in bank US_BANK_OF_COMPLETED_FRAME(FRAME_SEQ),
	 * and the *next* frame - the one a re-arm starts - is
	 * US_BANK_FROM_FRAME_SEQ(FRAME_SEQ). Both come from the register, so the
	 * pair cannot drift from the sequence a consumer is told about
	 * (ADR-0003 amendment 2026-11-24). The pool/peak writes and the CONTROL
	 * write that starts frame N+1 are one ordered sequence, so a free-running
	 * sequencer can never sample a stale bank (ADR-0003 2.1).
	 *
	 * ADR-0004: this is the whole C3 fix. In armed-on-demand mode the
	 * completion publishes and does *not* re-arm. The only thing that may
	 * start the next frame is a queued US_IOCTL_ARM, and only if it names
	 * the frame FRAME_SEQ now names - otherwise the sender and the fabric
	 * have drifted and arming through it would read a bank ingest is still
	 * writing. Legacy mode (no ARM ever seen) keeps the old cadence. */
	if (frame_done && !bf->stopping) {
		/* Do not expire the START token here. A stale or pending
		 * FRAME_DONE edge from a previous run can arrive between
		 * START and the daemon's immediate retry with FRAME_SEQ
		 * unchanged; expiring on that edge made the retry look like
		 * a torn bank. The token is consumed by the retry itself,
		 * cleared by STOP, or retired when a caller frame is
		 * accepted below. */
		if (!bf->arm_on_demand) {
			us_bf_arm_frame(bf);
		} else if (bf->arm_pending) {
			u32 next = bf->frame.frame_seq;

			bf->arm_pending = false;
			if (bf->pending_bank == US_BANK_FROM_FRAME_SEQ(next)) {
				bf->have_last_arm = true;
				bf->last_arm_seq = bf->pending_seq;
				bf->last_arm_bank = bf->pending_bank;
				bf->arm_count++;
				us_bf_arm_frame(bf);
			} else {
				/* The queued bank is not the one FRAME_SEQ now
				 * names: a missed interrupt or a counter
				 * mismatch. Drop it; the daemon re-arms on its
				 * next completed ingest, and `arm_refused`
				 * makes the event visible. */
				bf->arm_refused++;
			}
		}
	}
	bf->last_irq_ns = now;
	bf->irq_count++;
	bf->busy_ns += ktime_get_mono_fast_ns() - t0;
	spin_unlock_irqrestore(&bf->lock, flags);

	wake_up_interruptible(&bf->wait);

	return IRQ_HANDLED;
}

/* ------------------------------------------------------------------------- */
/* mmap                                                                      */
/* ------------------------------------------------------------------------- */
static int us_bf_mmap_window(struct us_bf *bf, struct vm_area_struct *vma,
			     struct us_bf_window *w, unsigned long off)
{
	unsigned long size = vma->vm_end - vma->vm_start;
	int ret;

	if (off >= w->size)
		return -EINVAL;
	if (size > w->size - off)
		return -EINVAL;

	/*
	 * Write-combining, not cached and not fully uncached: the CPU writes
	 * (probe emulator, test patterns) should coalesce, and the fabric reads
	 * DDR directly. A cached mapping here would be a coherency bug, not a
	 * performance win.
	 */
	ret = remap_pfn_range(vma, vma->vm_start,
			      (w->phys + off) >> PAGE_SHIFT, size,
			      pgprot_writecombine(vma->vm_page_prot));
	if (ret)
		return ret;

	vma->vm_ops = NULL;
	return 0;
}

static int us_bf_mmap(struct file *filp, struct vm_area_struct *vma)
{
	struct us_bf *bf = filp->private_data;
	unsigned long off = vma->vm_pgoff << PAGE_SHIFT;

	/* The window is selected by the page offset, so one chardev can map both
	 * RF banks, the accumulator and both pixel banks without five device
	 * nodes. Offsets are in us_beamformer_uapi.h. Every selector is
	 * window-aligned, so `off & ~(WINDOW - 1)` cannot alias a neighbour.
	 * US_MMAP_PIXEL_B (0xC30000) selects PIX_B *inside* the pixel window;
	 * the mask maps it to US_MMAP_PIXEL, and the relative offset becomes
	 * US_POOL_PIX_B_OFFSET - US_POOL_PIX_A_OFFSET. */
	switch (off & ~(US_MMAP_WINDOW_SIZE - 1u)) {
	case US_MMAP_RF_A:
		return us_bf_mmap_window(bf, vma, &bf->rf_a, off - US_MMAP_RF_A);
	case US_MMAP_RF_B:
		return us_bf_mmap_window(bf, vma, &bf->rf_b, off - US_MMAP_RF_B);
	case US_MMAP_ACC:
		return us_bf_mmap_window(bf, vma, &bf->acc, off - US_MMAP_ACC);
	case US_MMAP_PIXEL:
		return us_bf_mmap_window(bf, vma, &bf->pixel,
					 off - US_MMAP_PIXEL);
	default:
		return -EINVAL;
	}
}

/* ------------------------------------------------------------------------- */
/* poll / ioctl                                                              */
/* ------------------------------------------------------------------------- */
static __poll_t us_bf_poll(struct file *filp, poll_table *wait)
{
	struct us_bf *bf = filp->private_data;
	__poll_t mask = 0;
	u32 seq;
	u64 spurious;
	unsigned long flags;

	poll_wait(filp, &bf->wait, wait);

	spin_lock_irqsave(&bf->lock, flags);
	seq = bf->frame.frame_seq;
	spurious = bf->spurious_irq;
	spin_unlock_irqrestore(&bf->lock, flags);

	/* Level-style semantics: "there is a frame newer than the last one the
	 * caller saw". Comparing against a caller-supplied sequence would need
	 * per-file state; the frame descriptor carries frame_seq, so a consumer
	 * polls, reads the descriptor, compares, and sleeps again. `have_frame`
	 * keeps the wrapped FRAME_SEQ == 0 readable: 0 is a completed frame
	 * once the counter has gone round, not "nothing yet". */
	if (bf->have_frame || seq != 0u)
		mask |= EPOLLIN | EPOLLRDNORM;

	if (spurious != 0u)
		mask |= EPOLLERR;

	return mask;
}

static int us_bf_program_angles(struct us_bf *bf, const struct us_angle *angles,
				u32 n_pw)
{
	u32 i;

	if (n_pw < US_N_PW_MIN || n_pw > US_N_PW_MAX)
		return -EINVAL;
	if (n_pw != 1u && n_pw != 3u && n_pw != 5u)
		return -EINVAL;	/* N_pw in {1,3,5}, ADR-0002 #7 */

	for (i = 0; i < n_pw; i++) {
		int32_t theta_q21 = angles[i].theta_q21;
		int32_t cos_q21, sin_q21;

		/* Q2.21 radians. The bound is |theta| <= 21.0 deg: wider
		 * steering puts more than 510 samples of delay into the
		 * 512-sample ring. Reject, never clamp - a clamped angle is a
		 * wrong image with no diagnostic. */
		if (theta_q21 > US_TX_THETA_Q21_MAX ||
		    theta_q21 < -US_TX_THETA_Q21_MAX)
			return -ERANGE;
		if (us_angle_sincos_q21(theta_q21, &cos_q21, &sin_q21) != 0)
			return -ERANGE;

		/* Both tables: Q2.21 is what the delay engine multiplies with,
		 * Q1.15 is kept for logging/back-compat (theta >> 6). */
		us_bf_wr(bf, US_CSR_ANGLE_TABLE + 4u * i,
			 (u32)(u16)(theta_q21 >> 6));
		us_bf_wr(bf, US_CSR_ANGLE_COS(i), (u32)cos_q21);
		us_bf_wr(bf, US_CSR_ANGLE_SIN(i), (u32)sin_q21);
	}

	us_bf_set_n_pw(bf, n_pw);
	us_bf_wr(bf, US_CSR_N_PW, n_pw);
	return 0;
}

static long us_bf_ioctl(struct file *filp, unsigned int cmd, unsigned long arg)
{
	struct us_bf *bf = filp->private_data;
	void __user *uarg = (void __user *)arg;
	u32 val;
	long ret = 0;

	if (_IOC_TYPE(cmd) != US_IOC_MAGIC)
		return -ENOTTY;

	switch (cmd) {
	case US_IOCTL_GET_INFO: {
		struct us_info info = { 0 };

		info.version = us_bf_rd(bf, US_CSR_VERSION);
		info.lateral = us_bf_rd(bf, US_CSR_LATERAL);
		info.depth = us_bf_rd(bf, US_CSR_DEPTH);
		info.elements = us_bf_rd(bf, US_CSR_ELEMENTS);
		info.samples = us_bf_rd(bf, US_CSR_SAMPLES);
		info.n_pw = us_bf_get_n_pw(bf);
		info.log_mode = us_bf_rd(bf, US_CSR_LOG_MODE);
		info.gain_shift = us_bf_rd(bf, US_CSR_GAIN_SHIFT);
		info.mmap_window = US_MMAP_WINDOW_SIZE;
		info.rf_angle_stride = US_RF_BYTES_PER_ANGLE;
		info.rf_bank_stride = US_POOL_RF_BANK_BYTES;
		info.pixel_bank_stride = US_POOL_PIX_BANK_BYTES;
		info.n_banks = US_BANK_COUNT;

		if (copy_to_user(uarg, &info, sizeof(info)))
			return -EFAULT;
		break;
	}

	case US_IOCTL_GET_STATS: {
		struct us_stats st;
		unsigned long flags;

		spin_lock_irqsave(&bf->lock, flags);
		st.irq_count = bf->irq_count;
		st.frames = us_bf_rd(bf, US_CSR_FRAME_COUNT);
		st.spurious_irq = bf->spurious_irq;
		st.fifo_overrun = bf->overrun;
		st.drops = bf->drops;
		st.busy_ns = bf->busy_ns;
		spin_unlock_irqrestore(&bf->lock, flags);

		if (copy_to_user(uarg, &st, sizeof(st)))
			return -EFAULT;
		break;
	}

	case US_IOCTL_RESET_STATS:
		spin_lock_irq(&bf->lock);
		bf->irq_count = 0;
		bf->spurious_irq = 0;
		bf->overrun = 0;
		bf->fabric_errors = 0;
		bf->busy_ns = 0;
		spin_unlock_irq(&bf->lock);
		break;

	case US_IOCTL_SET_NPW:
		if (copy_from_user(&val, uarg, sizeof(val)))
			return -EFAULT;
		if (val != 1u && val != 3u && val != 5u)
			return -EINVAL;
		mutex_lock(&bf->ioctl_lock);
		us_bf_set_n_pw(bf, val);
		us_bf_wr(bf, US_CSR_N_PW, val);
		mutex_unlock(&bf->ioctl_lock);
		break;

	case US_IOCTL_SET_ANGLES: {
		struct us_angle angles[US_ANGLES_MAX];
		u32 n_pw;

		if (copy_from_user(angles, uarg, sizeof(angles)))
			return -EFAULT;
		mutex_lock(&bf->ioctl_lock);
		n_pw = us_bf_get_n_pw(bf);
		n_pw = n_pw ? n_pw : 1u;
		ret = us_bf_program_angles(bf, angles, n_pw);
		mutex_unlock(&bf->ioctl_lock);
		break;
	}

	case US_IOCTL_SET_GAIN:
		if (copy_from_user(&val, uarg, sizeof(val)))
			return -EFAULT;
		if (val > 31u)
			return -EINVAL;
		mutex_lock(&bf->ioctl_lock);
		us_bf_wr(bf, US_CSR_GAIN_SHIFT, val);
		mutex_unlock(&bf->ioctl_lock);
		break;

	case US_IOCTL_SET_LOG_MODE:
		if (copy_from_user(&val, uarg, sizeof(val)))
			return -EFAULT;
		if (val > 1u)
			return -EINVAL;	/* 0.235 or 0.47 dB/LSB */
		mutex_lock(&bf->ioctl_lock);
		us_bf_wr(bf, US_CSR_LOG_MODE, val);
		mutex_unlock(&bf->ioctl_lock);
		break;

	case US_IOCTL_GET_FRAME: {
		/* Snapshot under the lock, copy outside it: copy_to_user() may
		 * sleep on a page fault and cannot run with interrupts off. */
		struct us_frame_info snap;

		spin_lock_irq(&bf->lock);
		snap = bf->frame;
		spin_unlock_irq(&bf->lock);

		if (copy_to_user(uarg, &snap, sizeof(snap)))
			ret = -EFAULT;
		break;
	}

	case US_IOCTL_WAIT_FRAME: {
		struct us_frame_info want;

		if (copy_from_user(&want, uarg, sizeof(want)))
			return -EFAULT;

		ret = wait_event_interruptible_timeout(
			bf->wait, us_bf_frame_moved(bf, want.frame_seq),
			msecs_to_jiffies(1000));
		if (ret == 0)
			return -ETIMEDOUT;
		if (ret < 0)
			return ret;

		{
			struct us_frame_info snap;

			spin_lock_irq(&bf->lock);
			snap = bf->frame;
			spin_unlock_irq(&bf->lock);

			if (copy_to_user(uarg, &snap, sizeof(snap)))
				return -EFAULT;
		}
		ret = 0;
		break;
	}

	case US_IOCTL_SET_DROPS:
		if (copy_from_user(&val, uarg, sizeof(val)))
			return -EFAULT;
		mutex_lock(&bf->ioctl_lock);
		bf->drops = val;
		us_bf_wr(bf, US_CSR_DROP_COUNT, val);
		mutex_unlock(&bf->ioctl_lock);
		break;

	case US_IOCTL_SET_LOG_REF: {
		unsigned long flags;

		/* Explicit 1-frame-lagged log reference: the raw 18-bit envelope
		 * peak of the previous frame (`FRAME_PEAK_ENV`). The fabric keeps
		 * 18 bits, so a wider value is rejected instead of silently
		 * truncated - a truncated reference is a wrong 0 dB point on
		 * every pixel with no diagnostic.
		 *
		 * 0 is not "nothing latched yet": it hands the reference back
		 * to the automatic FRAME_PEAK_ENV track. Any non-zero value is
		 * an explicit override that every later ARM must preserve. */
		if (copy_from_user(&val, uarg, sizeof(val)))
			return -EFAULT;
		if (val > US_PEAK_ENV_MASK)
			return -EINVAL;
		mutex_lock(&bf->ioctl_lock);
		spin_lock_irqsave(&bf->lock, flags);
		bf->log_ref_override = (val != 0u);
		spin_unlock_irqrestore(&bf->lock, flags);
		us_bf_wr(bf, US_CSR_LOG_REF_PEAK, val);
		mutex_unlock(&bf->ioctl_lock);
		break;
	}

	case US_IOCTL_ARM: {
		/*
		 * ADR-0004. "Stream frame `frame_seq` is complete in `bank`;
		 * the fabric may start one frame from it." The ingest only
		 * vouches for the *bank* it just finished; the driver owns the
		 * frame index and decides now-or-next from STATUS.IDLE. That
		 * keeps the sender's absolute numbering out of the fabric's
		 * counter: a sender that restarts at frame 1 while the fabric
		 * is at frame 40 stays safe, because only parity matters and
		 * the driver skips the frame that does not match.
		 *
		 * The now/next/skip/torn decision lives in us_arm_decision.h
		 * so the host test can exercise the collision without a board.
		 * A skip is not an error: at the start of a stream the sender's
		 * parity may be the opposite of the fabric's, and exactly one
		 * completed frame is discarded before they lock. A refusal is an
		 * error: it means the ingest overwrote the bank the fabric is
		 * reading, which is the C3 torn-bank failure, and the daemon
		 * stops rather than arm through it. A skip returns +1, not 0,
		 * so the daemon does not count an ARM that never happened.
		 */
		struct us_arm req;
		struct us_arm_request areq;
		struct us_arm_state ast;
		unsigned long flags;
		enum us_arm_decision decision;

		if (copy_from_user(&req, uarg, sizeof(req)))
			return -EFAULT;
		if (req.reserved != 0u)
			return -EINVAL;

		areq.frame_seq = req.frame_seq;
		areq.bank = req.bank;
		areq.write_bank = req.write_bank;

		spin_lock_irqsave(&bf->lock, flags);
		memset(&ast, 0, sizeof(ast));
		ast.started = bf->started;
		/* STATUS.IDLE and FRAME_SEQ must describe the same fabric state.
		 * A completion between the two reads would leave `idle` stale
		 * (busy seen as idle) and the decision could ARM_NOW a frame
		 * the ISR just queued, stepping the parity relationship. The
		 * fabric increments FRAME_SEQ at every completion, so read it
		 * on both sides and retry until the pair is consistent. Bounded:
		 * this runs under spin_lock_irqsave, and a fabric that never
		 * gives a stable pair must not spin forever with IRQs off. */
		{
			u32 seq_before;
			u32 status = 0;
			u32 seq_after;
			int tries;

			for (tries = 0; tries < 8; tries++) {
				seq_before = us_bf_rd(bf, US_CSR_FRAME_SEQ);
				status = us_bf_rd(bf, US_CSR_STATUS);
				seq_after = us_bf_rd(bf, US_CSR_FRAME_SEQ);
				if (seq_before == seq_after)
					break;
			}
			if (seq_before != seq_after) {
				spin_unlock_irqrestore(&bf->lock, flags);
				return -EBUSY;
			}

			ast.idle = (status & US_STATUS_IDLE) != 0u;
			ast.fabric_seq = seq_before;
		}
		ast.have_last_arm = bf->have_last_arm;
		ast.arm_pending = bf->arm_pending;
		ast.start_retry_armed = bf->start_retry_armed;
		ast.last_arm_seq = bf->last_arm_seq;
		ast.last_arm_bank = bf->last_arm_bank;
		ast.pending_seq = bf->pending_seq;
		ast.pending_bank = bf->pending_bank;
		ast.start_retry_seq = bf->start_retry_seq;
		ast.start_retry_bank = bf->start_retry_bank;

		decision = us_arm_decide(&areq, &ast);
		if (decision == US_ARM_INVALID) {
			spin_unlock_irqrestore(&bf->lock, flags);
			return -EINVAL;
		}
		/* The first successful ARM request, including the START
		 * calibration retry, switches the device to armed-on-demand.
		 * A retry does not start a second frame, but it is still the
		 * handshake that must turn FRAME_DONE re-arming off. A SKIP or
		 * a TORN refusal changes nothing: flipping the cadence on a
		 * failed request leaves the fabric armed-on-demand with no
		 * queued ARM, which stalls the stream. */
		if (decision == US_ARM_START_RETRY ||
		    decision == US_ARM_RETRY ||
		    decision == US_ARM_ARM_NOW ||
		    decision == US_ARM_QUEUE)
			bf->arm_on_demand = true;
		switch (decision) {
		case US_ARM_START_RETRY:
			/* One-time START calibration retry: it does not
			 * start a second frame and it must not enter the
			 * caller-sequence namespace. */
			bf->start_retry_armed = false;
			break;
		case US_ARM_RETRY:
			break;
		case US_ARM_ARM_NOW:
			/* An idle fabric cannot still be running the queued
			 * frame; this call supersedes it. A caller frame also
			 * retires the START calibration token: from here on the
			 * idempotency namespace is the caller's frame_seq. */
			bf->start_retry_armed = false;
			bf->arm_pending = false;
			bf->have_last_arm = true;
			bf->last_arm_seq = req.frame_seq;
			bf->last_arm_bank = req.bank;
			bf->arm_count++;
			us_bf_arm_frame(bf);
			break;
		case US_ARM_SKIP:
			bf->arm_skipped++;
			spin_unlock_irqrestore(&bf->lock, flags);
			return 1;
		case US_ARM_QUEUE:
			bf->start_retry_armed = false;
			bf->pending_seq = req.frame_seq;
			bf->pending_bank = req.bank;
			bf->arm_pending = true;
			bf->arm_deferred++;
			break;
		case US_ARM_TORN:
		default:
			bf->arm_refused++;
			dev_err_ratelimited(bf->dev,
					    "ARM refused: torn bank %u (frame %u, FRAME_SEQ %u, pending %u/%u, last %u/%u/%u)\n",
					    req.bank, req.frame_seq,
					    ast.fabric_seq, bf->arm_pending,
					    bf->pending_bank, ast.have_last_arm,
					    ast.last_arm_seq, ast.last_arm_bank);
			spin_unlock_irqrestore(&bf->lock, flags);
			return -EINVAL;
		}
		spin_unlock_irqrestore(&bf->lock, flags);
		break;
	}

	case US_IOCTL_START:
	case US_IOCTL_STOP: {
		unsigned long flags;

		mutex_lock(&bf->ioctl_lock);
		if (cmd == US_IOCTL_START) {
			/* The sequencer samples `start` only in IDLE. A previous
			 * STOP may have left a frame in flight (CONTROL=0 does not
			 * abort it); wait for it to drain or the START pulse is
			 * silently lost. Outside bf->lock, because the FRAME_DONE
			 * IRQ must run to wake us. */
			ret = us_bf_wait_idle(bf);
			if (ret == -ETIMEDOUT) {
				/* A frame parked on a sticky error never
				 * drains; the drained soft reset is the A3 way
				 * out, and its own IDLE wait decides whether
				 * the fabric is usable. */
				dev_warn(bf->dev,
					 "START: frame did not drain, drained SOFT_RESET\n");
				ret = us_bf_soft_reset(bf);
			}
			if (ret) {
				mutex_unlock(&bf->ioctl_lock);
				return ret;
			}

			spin_lock_irqsave(&bf->lock, flags);
			bf->stopping = false;
			/* Refresh the published sequence from the fabric: after a
			 * module reload the cached value can be stale, and the
			 * daemon uses GET_FRAME right after START to name the
			 * first ARM. A START arms one frame on the bank FRAME_SEQ
			 * names - the calibration frame (index 0) on a fresh
			 * fabric - so a first ARM for the same frame is
			 * idempotent and a restart after STOP still lands on the
			 * bank a consumer computes. */
			bf->frame.frame_seq = us_bf_rd(bf, US_CSR_FRAME_SEQ);
			bf->started = true;
			bf->arm_pending = false;
			/* The calibration handshake is a one-time token, not a
			 * caller sequence. `last_arm_seq` is reserved for the
			 * sender's req.frame_seq so a sender that starts at 1
			 * cannot alias it. */
			bf->start_retry_armed = true;
			bf->start_retry_seq = bf->frame.frame_seq;
			bf->start_retry_bank =
				US_BANK_FROM_FRAME_SEQ(bf->frame.frame_seq);
			bf->have_last_arm = false;
			us_bf_arm_frame(bf);
			spin_unlock_irqrestore(&bf->lock, flags);
		} else {
			spin_lock_irqsave(&bf->lock, flags);
			bf->stopping = true;
			bf->started = false;
			bf->arm_pending = false;
			bf->have_last_arm = false;
			bf->start_retry_armed = false;
			us_bf_wr(bf, US_CSR_CONTROL, 0u);
			spin_unlock_irqrestore(&bf->lock, flags);

			/* End a US_IOCTL_WAIT_FRAME promptly: `stopping` is part
			 * of its condition, but only this wake makes it run. */
			wake_up_interruptible(&bf->wait);

			/* Let the frame already in flight finish before the
			 * ioctl returns. The next START then sees IDLE and its
			 * pulse is not lost. */
			ret = us_bf_wait_idle(bf);
			if (ret == -ETIMEDOUT) {
				dev_warn(bf->dev,
					 "STOP: frame did not drain, drained SOFT_RESET\n");
				ret = us_bf_soft_reset(bf);
			}
			if (ret) {
				mutex_unlock(&bf->ioctl_lock);
				return ret;
			}
			spin_lock_irqsave(&bf->lock, flags);
			bf->stopping = false;
			spin_unlock_irqrestore(&bf->lock, flags);
		}
		mutex_unlock(&bf->ioctl_lock);
		break;
	}

	default:
		return -ENOTTY;
	}

	return ret;
}

/* ------------------------------------------------------------------------- */
/* file operations                                                           */
/* ------------------------------------------------------------------------- */
static int us_bf_open(struct inode *inode, struct file *filp)
{
	/* container_of() on the inode gives us this instance's cdev, and the
	 * cdev lives inside struct us_bf. */
	struct us_bf *bf = container_of(inode->i_cdev, struct us_bf, cdev);

	/* One owner for the frame engine. Two openers would each negotiate
	 * their own ARM/STOP cadence against the same bank pair, and the
	 * second one's release would silently stop the first one's stream. */
	if (test_and_set_bit(0, &bf->open_flag))
		return -EBUSY;

	filp->private_data = bf;
	return 0;
}

static int us_bf_release(struct inode *inode, struct file *filp)
{
	struct us_bf *bf = filp->private_data;
	unsigned long flags;

	(void)inode;
	if (bf == NULL)
		return 0;

	/* A closing daemon must not leave an ARM queued for the next open.
	 * Stop the engine and leave CONTROL safe; IRQ_ENABLE is deliberately
	 * untouched so Core 1's bit 0 (and its level line) survives. */
	mutex_lock(&bf->ioctl_lock);
	spin_lock_irqsave(&bf->lock, flags);
	bf->stopping = true;
	bf->started = false;
	bf->arm_pending = false;
	bf->have_last_arm = false;
	bf->start_retry_armed = false;
	bf->have_frame = false;
	/* Back to the module's configured cadence for the next open; an ARM
	 * negotiated by the closing daemon must not persist. */
	bf->arm_on_demand = arm_gate;
	bf->log_ref_override = false;
	us_bf_wr(bf, US_CSR_CONTROL, 0u);
	spin_unlock_irqrestore(&bf->lock, flags);
	wake_up_interruptible(&bf->wait);

	/* Let the in-flight frame drain before the next open can pulse START:
	 * the sequencer only samples `start` in IDLE, so returning while a
	 * frame is still running loses that pulse and wedges the device until
	 * the next STOP. CONTROL=0 only stops the *next* frame, so wait the
	 * same bounded time STOP does and escalate to the drained abort only
	 * when the frame genuinely will not finish. A healthy fabric is never
	 * reset: a soft reset zeroes FRAME_SEQ and the enable mask. The
	 * timeout path is logged and the close still completes. */
	if (us_bf_wait_idle(bf) == -ETIMEDOUT) {
		dev_warn(bf->dev,
			 "release: frame did not drain, drained SOFT_RESET\n");
		if (us_bf_soft_reset(bf) != 0)
			dev_warn(bf->dev, "release: SOFT_RESET did not reach IDLE\n");
	}
	spin_lock_irqsave(&bf->lock, flags);
	bf->stopping = false;
	spin_unlock_irqrestore(&bf->lock, flags);
	mutex_unlock(&bf->ioctl_lock);

	clear_bit(0, &bf->open_flag);
	return 0;
}

static const struct file_operations us_bf_fops = {
	.owner = THIS_MODULE,
	.open = us_bf_open,
	.release = us_bf_release,
	.unlocked_ioctl = us_bf_ioctl,
	.compat_ioctl = us_bf_ioctl,
	.poll = us_bf_poll,
	.mmap = us_bf_mmap,
};

/* ------------------------------------------------------------------------- */
/* sysfs telemetry                                                           */
/* ------------------------------------------------------------------------- */
#define US_ATTR_RO(name, expr)                                               \
	static ssize_t name##_show(struct device *dev,                       \
				   struct device_attribute *attr, char *buf) \
	{                                                                    \
		struct us_bf *bf = dev_get_drvdata(dev);                     \
		unsigned long flags;                                         \
		u64 v;                                                       \
		(void)attr;                                                  \
		spin_lock_irqsave(&bf->lock, flags);                         \
		v = (u64)(expr);                                             \
		spin_unlock_irqrestore(&bf->lock, flags);                    \
		return sysfs_emit(buf, "%llu\n", v);                         \
	}                                                                    \
	static DEVICE_ATTR_RO(name)

US_ATTR_RO(irq_count, bf->irq_count);
US_ATTR_RO(spurious_irq, bf->spurious_irq);
US_ATTR_RO(fifo_overrun, bf->overrun);
US_ATTR_RO(fabric_errors, bf->fabric_errors);
US_ATTR_RO(busy_ns, bf->busy_ns);
US_ATTR_RO(frames, us_bf_rd(bf, US_CSR_FRAME_COUNT));
US_ATTR_RO(frame_seq, bf->frame.frame_seq);
US_ATTR_RO(drops, bf->drops);
US_ATTR_RO(started, bf->started ? 1u : 0u);
US_ATTR_RO(arm_on_demand, bf->arm_on_demand ? 1u : 0u);
US_ATTR_RO(arm_pending, bf->arm_pending ? 1u : 0u);
US_ATTR_RO(arm_count, bf->arm_count);
US_ATTR_RO(arm_deferred, bf->arm_deferred);
US_ATTR_RO(arm_skipped, bf->arm_skipped);
US_ATTR_RO(arm_refused, bf->arm_refused);

static ssize_t n_pw_show(struct device *dev, struct device_attribute *attr,
			 char *buf)
{
	struct us_bf *bf = dev_get_drvdata(dev);

	(void)attr;
	return sysfs_emit(buf, "%u\n", us_bf_get_n_pw(bf));
}

static ssize_t n_pw_store(struct device *dev, struct device_attribute *attr,
			  const char *buf, size_t count)
{
	struct us_bf *bf = dev_get_drvdata(dev);
	unsigned int val;
	int ret;

	(void)attr;
	ret = kstrtouint(buf, 0, &val);
	if (ret)
		return ret;
	if (val != 1u && val != 3u && val != 5u)
		return -EINVAL;

	mutex_lock(&bf->ioctl_lock);
	us_bf_set_n_pw(bf, val);
	us_bf_wr(bf, US_CSR_N_PW, val);
	mutex_unlock(&bf->ioctl_lock);

	return count;
}

static DEVICE_ATTR_RW(n_pw);

static struct attribute *us_bf_attrs[] = {
	&dev_attr_irq_count.attr,
	&dev_attr_spurious_irq.attr,
	&dev_attr_fifo_overrun.attr,
	&dev_attr_fabric_errors.attr,
	&dev_attr_busy_ns.attr,
	&dev_attr_frames.attr,
	&dev_attr_frame_seq.attr,
	&dev_attr_drops.attr,
	&dev_attr_started.attr,
	&dev_attr_arm_on_demand.attr,
	&dev_attr_arm_pending.attr,
	&dev_attr_arm_count.attr,
	&dev_attr_arm_deferred.attr,
	&dev_attr_arm_skipped.attr,
	&dev_attr_arm_refused.attr,
	&dev_attr_n_pw.attr,
	NULL,
};
ATTRIBUTE_GROUPS(us_bf);

/* ------------------------------------------------------------------------- */
/* probe / remove                                                            */
/* ------------------------------------------------------------------------- */
static int us_bf_pool_init(struct us_bf *bf, phys_addr_t *base)
{
	struct device_node *np;
	struct resource res;
	int ret;

	np = of_parse_phandle(bf->dev->of_node, "memory-region", 0);
	if (!np) {
		dev_err(bf->dev, "no memory-region for the DMA pools\n");
		return -ENODEV;
	}

	ret = of_address_to_resource(np, 0, &res);
	of_node_put(np);
	if (ret) {
		dev_err(bf->dev, "memory-region has no usable reg property\n");
		return ret;
	}

	if (resource_size(&res) < US_POOL_USED) {
		dev_err(bf->dev,
			"pool carve-out: %pa+0x%llx is smaller than the required 0x%x\n",
			&res.start, (unsigned long long)resource_size(&res),
			US_POOL_USED);
		return -ENOSPC;
	}

	*base = res.start;
	return 0;
}

static void us_bf_window_init(struct us_bf_window *w, phys_addr_t base,
			      size_t off, size_t size)
{
	w->phys = base + off;
	w->size = size;
	w->kva = NULL;
}

static int us_bf_probe(struct platform_device *pdev)
{
	struct us_bf *bf;
	phys_addr_t pool_base;
	u32 version;
	int ret;

	_Static_assert(US_POOL_ACC_OFFSET == US_POOL_RF_B_OFFSET +
						      US_POOL_RF_B_SIZE,
		       "ACC must follow RF_B");
	_Static_assert(US_POOL_PIX_A_OFFSET == US_POOL_ACC_OFFSET +
						      US_POOL_ACC_SIZE,
		       "PIX_A must follow ACC");
	_Static_assert(US_POOL_PIX_B_OFFSET == US_POOL_PIX_A_OFFSET +
						      US_POOL_PIX_A_SIZE,
		       "PIX_B must follow PIX_A");
	_Static_assert(US_CORE1_L1_OFFSET == US_POOL_PIX_B_OFFSET +
						     US_POOL_PIX_B_SIZE,
		       "Core 1 tables must follow PIX_B");
	_Static_assert(US_POOL_USED <= US_POOL_SPAN,
		       "pool layout exceeds the 8 MiB carve-out");

	bf = devm_kzalloc(&pdev->dev, sizeof(*bf), GFP_KERNEL);
	if (!bf)
		return -ENOMEM;

	bf->dev = &pdev->dev;
	spin_lock_init(&bf->lock);
	mutex_init(&bf->ioctl_lock);
	init_waitqueue_head(&bf->wait);
	bf->n_pw = 1;
	bf->arm_on_demand = arm_gate;

	bf->csr = devm_platform_ioremap_resource(pdev, 0);
	if (IS_ERR(bf->csr))
		return PTR_ERR(bf->csr);

	/* Cache the published frame only after the mapping exists: this is the
	 * first CSR read in the probe. */
	bf->frame.frame_seq = us_bf_rd(bf, US_CSR_FRAME_SEQ);

	/* Major-version gate. The CSR map is frozen within a major version
	 * (ADR-0003 1); a different major means the offsets this driver compiled
	 * against do not describe the fabric in front of it, so refuse the probe
	 * instead of reading and writing whatever happens to sit at those
	 * addresses. In particular a version-1 fabric takes Q1.15 ANGLE_TABLE and
	 * would silently produce a wrong image with version-2 Q2.21 coefficients. */
	version = us_bf_rd(bf, US_CSR_VERSION);
	if ((version >> 16) != (US_CSR_VERSION_VALUE >> 16)) {
		dev_err(bf->dev,
			"unsupported CSR version 0x%06x (driver needs major %u)\n",
			version, US_CSR_VERSION_VALUE >> 16);
		return -ENODEV;
	}

	/* Sanity: the fabric must report the geometry this driver was compiled
	 * for. A mismatch here is an address-map or record-slice error, not a
	 * soft failure: with n_ax wrong, every pool offset after the RF arena is
	 * shifted and the ingest would write 384 KiB per angle into a 448 KiB
	 * slot (ADR-0003 #2). */
	if (us_bf_rd(bf, US_CSR_LATERAL) != US_LATERAL_POSITIONS ||
	    us_bf_rd(bf, US_CSR_DEPTH) != US_DEPTH_SAMPLES ||
	    us_bf_rd(bf, US_CSR_SAMPLES) != US_SAMPLES_PER_CHANNEL) {
		dev_err(bf->dev,
			"unexpected geometry %ux%u/%u samples (want %ux%u/%u)\n",
			us_bf_rd(bf, US_CSR_LATERAL),
			us_bf_rd(bf, US_CSR_DEPTH),
			us_bf_rd(bf, US_CSR_SAMPLES), US_LATERAL_POSITIONS,
			US_DEPTH_SAMPLES, US_SAMPLES_PER_CHANNEL);
		return -ENODEV;
	}

	if (of_property_read_bool(pdev->dev.of_node, "dma-coherent")) {
		/* Refuse it: marking these pools coherent would be a lie and
		 * would let the DMA layer skip cache maintenance that the
		 * hardware cannot do. */
		dev_err(bf->dev,
			"dma-coherent is invalid for F2S pools: the fabric is not cache coherent\n");
		return -EINVAL;
	}

	ret = us_bf_pool_init(bf, &pool_base);
	if (ret)
		return ret;

	/* All five arenas live inside the one no-map carve-out, at fixed
	 * offsets. The driver never derives one base from another pool's end:
	 * the offsets are the ABI (ADR-0003 #2). */
	us_bf_window_init(&bf->rf_a, pool_base, US_POOL_RF_A_OFFSET,
			  US_POOL_RF_A_SIZE);
	us_bf_window_init(&bf->rf_b, pool_base, US_POOL_RF_B_OFFSET,
			  US_POOL_RF_B_SIZE);
	us_bf_window_init(&bf->acc, pool_base, US_POOL_ACC_OFFSET,
			  US_POOL_ACC_SIZE);
	us_bf_window_init(&bf->pixel, pool_base, US_POOL_PIX_A_OFFSET,
			  US_POOL_PIX_A_SIZE + US_POOL_PIX_B_SIZE);

	/* Kernel-side write-combining mapping of the accumulator, used only for
	 * bring-up diagnostics (a pattern read-back). The hot path does not
	 * touch the pools from the kernel. */
	bf->acc.kva = devm_ioremap_wc(bf->dev, bf->acc.phys, bf->acc.size);
	if (!bf->acc.kva)
		dev_warn(bf->dev, "acc pool has no kernel mapping; mmap still works\n");

	bf->irq = platform_get_irq(pdev, 0);
	if (bf->irq < 0)
		return bf->irq;

	/* SPI 41 must be level-high: the fabric status is W1C and the GIC line
	 * follows it. IRQF_TRIGGER_HIGH is only a request; the DT and the
	 * firmware have to agree. Not IRQF_ONESHOT: there is no threaded
	 * handler, and the handler clears the source itself. */
	ret = devm_request_irq(bf->dev, bf->irq, us_bf_irq, IRQF_TRIGGER_HIGH,
			       US_DRV_NAME, bf);
	if (ret) {
		dev_err(bf->dev, "cannot request IRQ %d: %d\n", bf->irq, ret);
		return ret;
	}

	/* Enable our bits with a single write-1-to-set store (ADR-0003 A5).
	 * IRQ_ENABLE cannot be cleared by a plain store any more, so this
	 * cannot silence Core 1's bit 0 (GIC 72) even if Core 1 sets it in the
	 * same instant: the two writers only ever add their own bit. Bit 2
	 * (ERROR) is enabled because a fabric error is worth a line; the
	 * handler clears it on the first occurrence because the fabric's
	 * `err_r` is sticky until a soft reset (see us_bf_irq()). */
	us_bf_wr(bf, US_CSR_IRQ_ENABLE, US_IRQ_FRAME_DONE_CORE0 | US_IRQ_ERROR);
	us_bf_wr(bf, US_CSR_IRQ_STATUS,
		 US_IRQ_FRAME_DONE_CORE0 | US_IRQ_ERROR);	/* own stale latches only */

	/* Publish the compounding depth. The fabric's sequencer latches
	 * max(n_pw, 1) in IDLE, so a probe that only cached bf->n_pw = 1 left
	 * US_CSR_N_PW reading 0 in every telemetry snapshot (Core 1 publishes
	 * the raw register). Writing the cached value makes the register and
	 * the driver agree from probe onwards; SET_NPW and the sysfs store
	 * keep them in step afterwards. */
	us_bf_wr(bf, US_CSR_N_PW, bf->n_pw);

	platform_set_drvdata(pdev, bf);

	/* chardev: /dev/us_beamformer */
	ret = alloc_chrdev_region(&bf->devno, 0, 1, US_DRV_NAME);
	if (ret)
		return ret;

	cdev_init(&bf->cdev, &us_bf_fops);
	bf->cdev.owner = THIS_MODULE;
	ret = cdev_add(&bf->cdev, bf->devno, 1);
	if (ret) {
		unregister_chrdev_region(bf->devno, 1);
		return ret;
	}

	bf->class = class_create(US_DRV_NAME);
	if (IS_ERR(bf->class)) {
		cdev_del(&bf->cdev);
		unregister_chrdev_region(bf->devno, 1);
		return PTR_ERR(bf->class);
	}
	if (IS_ERR(device_create(bf->class, bf->dev, bf->devno, NULL,
				 US_DRV_NAME))) {
		class_destroy(bf->class);
		cdev_del(&bf->cdev);
		unregister_chrdev_region(bf->devno, 1);
		return -ENODEV;
	}

	dev_info(bf->dev,
		 "ready: irq %d, csr @0x%08x, pools rf_a@0x%08x rf_b@0x%08x acc@0x%08x pix@0x%08x\n",
		 bf->irq, US_CSR_PHYS_BASE, (u32)bf->rf_a.phys,
		 (u32)bf->rf_b.phys, (u32)bf->acc.phys, (u32)bf->pixel.phys);

	return 0;
}

static void us_bf_remove(struct platform_device *pdev)
{
	struct us_bf *bf = platform_get_drvdata(pdev);

	mutex_lock(&bf->ioctl_lock);
	/* Clear our bits only, with the W1C twin (ADR-0003 A5): unloading the
	 * module must not disarm the tracker's GIC 72 source, and a
	 * read-modify-write could lose Core 1's bit 0 to a concurrent set. */
	us_bf_wr(bf, US_CSR_IRQ_ENABLE_CLR,
		 US_IRQ_FRAME_DONE_CORE0 | US_IRQ_ERROR);
	us_bf_wr(bf, US_CSR_CONTROL, 0);
	mutex_unlock(&bf->ioctl_lock);

	wake_up_all(&bf->wait);
	device_destroy(bf->class, bf->devno);
	class_destroy(bf->class);
	cdev_del(&bf->cdev);
	unregister_chrdev_region(bf->devno, 1);
}

static const struct of_device_id us_bf_of_match[] = {
	{ .compatible = "us,beamformer" },
	{ /* sentinel */ }
};
MODULE_DEVICE_TABLE(of, us_bf_of_match);

static struct platform_driver us_bf_driver = {
	.probe = us_bf_probe,
	.remove = us_bf_remove,
	.driver = {
		.name = US_DRV_NAME,
		.of_match_table = us_bf_of_match,
		.dev_groups = us_bf_groups,
	},
};
module_platform_driver(us_bf_driver);

MODULE_DESCRIPTION("CPWC beamformer fabric driver (Cyclone V HPS)");
MODULE_LICENSE("GPL");
MODULE_AUTHOR("nano-soc-ultrasound");
