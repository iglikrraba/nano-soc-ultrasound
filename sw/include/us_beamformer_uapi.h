/* SPDX-License-Identifier: GPL-2.0-only WITH Linux-syscall-note */
/*
 * us_beamformer_uapi.h - ioctl ABI between /dev/us_beamformer and user space.
 *
 * Included by sw/hps/driver/us_beamformer.c (kernel) and by
 * sw/hps/app/udp_ingest.cpp (user space). Keep it free of kernel-only types:
 * it must stay parseable by a plain g++ on the host so the ingest test builds
 * without kernel headers.
 *
 * Ratified by docs/adr/0003-csr-map-and-wire-format.md: the struct sizes, the
 * ioctl numbers and the mmap selectors are a frozen ABI.
 *
 * mmap() windows, selected by the page offset passed to mmap(2). Each selector
 * names a 4 MiB window, and `offset & ~(WINDOW - 1)` picks exactly one arena,
 * so no two arenas can alias:
 *   offset 0x000000  RF_A          5 x (1792 x 128) int16, sample-major
 *   offset 0x400000  RF_B          second RF bank, same geometry
 *   offset 0x800000  accumulator   256 x 768 int32, Q28.4
 *   offset 0xC00000  PIX_A/PIX_B   256 x 768 uint8; PIX_B at +0x30000
 * Each window is US_MMAP_WINDOW_SIZE bytes and is mapped pgprot_writecombine.
 * The window is 4 MiB because each RF bank alone is 5 x 448 KiB = 2,240 KiB:
 * a 2 MiB window cannot hold a whole multi-angle frame. A selector must be a
 * multiple of the window size, because the driver picks the arena with
 * `offset & ~(US_MMAP_WINDOW_SIZE - 1)`.
 *
 * The fabric runs frame index k on RF bank k and PIX bank k, where k is the
 * frame index, not the FRAME_SEQ read-back: FRAME_SEQ is the count of completed
 * frames, so the frame of record is FRAME_SEQ - 1 and its bank is
 * US_BANK_OF_COMPLETED_FRAME(FRAME_SEQ). FRAME_SEQ == 0 means no frame has
 * completed yet. US_BANK_FROM_FRAME_SEQ(FRAME_SEQ) is the bank the *next* frame
 * will use, which is what RF_POOL/PIXEL_POOL name. User space fills the RF bank
 * for the next frame while it reads the completed pixel bank.
 * (docs/adr/0003, amendment 2026-11-24.)
 */
#ifndef US_BEAMFORMER_UAPI_H
#define US_BEAMFORMER_UAPI_H

#ifdef __KERNEL__
#include <linux/ioctl.h>
#include <linux/types.h>
#else
#include <stdint.h>
#include <sys/ioctl.h>
#endif

#include "us_csr_map.h"

#define US_DEVICE_NAME          "us_beamformer"

/* mmap windows (byte offsets, must be page aligned and window-aligned). */
#define US_MMAP_RF_A            0x00000000u
#define US_MMAP_RF_B            0x00400000u
#define US_MMAP_ACC             0x00800000u
#define US_MMAP_PIXEL           0x00C00000u
#define US_MMAP_PIXEL_B         (US_MMAP_PIXEL + (US_POOL_PIX_B_OFFSET - \
						 US_POOL_PIX_A_OFFSET))
#define US_MMAP_WINDOW_SIZE     0x00400000u      /* 4 MiB per window */

/* Frame descriptor returned by US_IOCTL_WAIT_FRAME / US_IOCTL_GET_FRAME. */
struct us_frame_info {
	uint32_t frame_seq;     /* completed-frame count; pixels are in bank    */
				/* US_BANK_OF_COMPLETED_FRAME(frame_seq)        */
	uint32_t n_pw;          /* angles compounded in this frame              */
	uint32_t angle_mask;    /* bit a set = angle a present                  */
	uint32_t drops;         /* host ingest datagrams dropped for this frame */
	uint64_t timestamp_ns;  /* CLOCK_MONOTONIC at interrupt                   */
};

/* Geometry + caps, filled once at open. */
struct us_info {
	uint32_t version;
	uint32_t lateral;       /* 256   */
	uint32_t depth;         /* 768   */
	uint32_t elements;      /* 128   */
	uint32_t samples;       /* 1792  */
	uint32_t n_pw;          /* active compounding depth                     */
	uint32_t log_mode;      /* 0 = 0.235 dB/LSB, 1 = 0.47 dB/LSB            */
	uint32_t gain_shift;
	uint32_t mmap_window;   /* US_MMAP_WINDOW_SIZE                          */
	uint32_t rf_angle_stride; /* US_RF_BYTES_PER_ANGLE                      */
	uint32_t rf_bank_stride;  /* bytes between RF_A and RF_B (2,293,760)    */
	uint32_t pixel_bank_stride; /* bytes between PIX_A and PIX_B (196,608)  */
	uint32_t n_banks;       /* 2; see US_BANK_OF_COMPLETED_FRAME             */
	uint32_t reserved[3];   /* pad to 64 B                               */
};

/* Driver-wide counters, all monotonic since open. */
struct us_stats {
	uint64_t irq_count;
	uint64_t frames;
	uint64_t spurious_irq;   /* handler ran with no enabled status bit      */
	uint64_t fifo_overrun;   /* frame completed before user read the last   */
	uint64_t drops;          /* ingest drops reported by the app            */
	uint64_t busy_ns;        /* time spent inside the driver, cumulative    */
};

/* Angle table entry: steer angle in Q2.21 radians. 1 LSB is 4.8e-7 rad, i.e.
 * 5e-4 samples of delay at 1,000 samples - 30x finer than the 1/64-sample
 * lattice. A Q1.15 angle would be 0.03 samples and is the defect this replaces.
 * The kernel derives the Q2.21 cos/sin pair and writes ANGLE_COS_SIN. */
struct us_angle {
	int32_t theta_q21;
	uint32_t reserved0;
};

/* Arm gate (ADR-0004): "stream frame `frame_seq` is complete in `bank`, and
 * the fabric may start exactly one frame from it". This is the only call that
 * releases the fabric after START when the gate is on; FRAME_DONE publishes
 * and never re-arms. `write_bank` names the bank ingest fills next, so the
 * driver can reject a sender that names the bank it is still writing.
 *
 * Parity checks, all required: bank == frame_seq & 1, bank != write_bank, and
 * bank == US_BANK_FROM_FRAME_SEQ(FRAME_SEQ). Any disagreement returns -EINVAL:
 * that is the C3 failure, not a condition to arm through. */
struct us_arm {
	uint32_t frame_seq;	/* completed ingest stream frame s            */
	uint32_t bank;		/* s & 1: the bank the fabric may read        */
	uint32_t write_bank;	/* (s + 1) & 1: the bank ingest fills next    */
	uint32_t reserved;	/* 0                                          */
};

#define US_IOC_MAGIC            'B'

#define US_IOCTL_GET_INFO       _IOR(US_IOC_MAGIC, 1, struct us_info)
#define US_IOCTL_GET_STATS      _IOR(US_IOC_MAGIC, 2, struct us_stats)
#define US_IOCTL_RESET_STATS    _IO(US_IOC_MAGIC, 3)
#define US_IOCTL_SET_NPW        _IOW(US_IOC_MAGIC, 4, uint32_t)  /* {1,3,5}     */
#define US_IOCTL_SET_ANGLES     _IOW(US_IOC_MAGIC, 5, struct us_angle[US_ANGLES_MAX])
#define US_IOCTL_SET_GAIN       _IOW(US_IOC_MAGIC, 6, uint32_t)
#define US_IOCTL_SET_LOG_MODE   _IOW(US_IOC_MAGIC, 7, uint32_t)  /* {0,1}       */
#define US_IOCTL_GET_FRAME      _IOR(US_IOC_MAGIC, 8, struct us_frame_info)
#define US_IOCTL_WAIT_FRAME     _IOWR(US_IOC_MAGIC, 9, struct us_frame_info)
#define US_IOCTL_START          _IO(US_IOC_MAGIC, 10)
#define US_IOCTL_STOP           _IO(US_IOC_MAGIC, 11)
#define US_IOCTL_SET_DROPS      _IOW(US_IOC_MAGIC, 12, uint32_t)
/* 0 = hand the reference back to the automatic FRAME_PEAK_ENV track;
 * non-zero is an explicit override that every ARM preserves. */
#define US_IOCTL_SET_LOG_REF    _IOW(US_IOC_MAGIC, 13, uint32_t)
#define US_IOCTL_ARM            _IOW(US_IOC_MAGIC, 14, struct us_arm)
#define US_IOCTL_LAST           US_IOCTL_ARM

#endif /* US_BEAMFORMER_UAPI_H */
