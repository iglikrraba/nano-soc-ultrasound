/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * us_display_proto.h - display/control wire format and Core 1 tracker state.
 *
 * Three consumers share this header:
 *   - Core 1 (bare metal, no libc): the tracker telemetry it publishes into
 *     `struct core1_shared` and the ROI mailbox it polls.
 *   - Core 0 user space (`us_daemon`): the frame/telemetry export protocol and
 *     the same shared block through /dev/mem.
 *   - The host viewer/tests: the wire structs and their network byte order.
 *
 * Everything in this file is deliberately free of Linux or C++ constructs.
 *
 * ---------------------------------------------------------------------------
 * Two different worlds, two different byte orders
 * ---------------------------------------------------------------------------
 * The *wire* structs (`us_disp_frame_hdr`, `us_disp_ctrl`, `us_disp_chunk_hdr`)
 * are packed and travel in **network byte order**. Callers build them in host
 * order and call the matching `_hton`/`_ntoh` helper; the helpers are explicit
 * rather than conditional because the HPS is little-endian and a silently
 * native-endian header has bitten this project before (ADR-0003 #4).
 *
 * The *shared* structs (`us_tracker_telemetry`, `us_tracker_control`) never
 * leave the A9 cluster. They are native little-endian, 4-byte aligned fields,
 * inside the non-cacheable 4 KiB `core1_shared` block at 0x3F585000. They are
 * separate from `struct core1_shared` in `core1_boot.h` (which is frozen) and
 * start at documented offsets in that same block:
 *
 *   0x000  struct core1_shared           (existing, 48 B)
 *   0x040  struct us_tracker_telemetry   (Core 1 -> Core 0, 96 B)
 *   0x400  struct us_tracker_control     (Core 0 -> Core 1, 64 B)
 *
 * The telemetry block is published with a seqlock (`seq` odd = write in
 * progress); the control block is a monotonic command sequence with an
 * `applied_seq`/`status` acknowledgement. Neither side ever writes the other
 * side's fields.
 *
 * ---------------------------------------------------------------------------
 * Frame export
 * ---------------------------------------------------------------------------
 * A frame record is one 96-byte header followed by exactly 196,608 bytes of
 * uint8 pixels (256 x 768, 0.235 dB/LSB or 0.47 dB/LSB, z-major: pixel
 * (x, z) is payload[z * 256 + x]). Over TCP the record is written verbatim.
 * Over UDP it is split into 32-byte chunk headers + 1,440 bytes of record,
 * which is 137 datagrams; byte_offset is relative to the record, so a chunk
 * may carry a piece of the 96-byte header, and reassembly is offset-based.
 */
#ifndef US_DISPLAY_PROTO_H
#define US_DISPLAY_PROTO_H

#include <stddef.h>
#include <stdint.h>

#include "us_csr_map.h"

#ifdef __cplusplus
#define US_STATIC_ASSERT(cond, msg) static_assert(cond, msg)
#else
#define US_STATIC_ASSERT(cond, msg) _Static_assert(cond, msg)
#endif

#define US_PACKED __attribute__((packed))

/* ------------------------------------------------------------------------- */
/* Geometry and protocol constants                                           */
/* ------------------------------------------------------------------------- */
#define US_DISP_MAGIC           0x55534450u /* 'USDP' */
#define US_DISP_VERSION         1u
#define US_DISP_WIDTH           US_LATERAL_POSITIONS    /* 256            */
#define US_DISP_HEIGHT          US_DEPTH_SAMPLES        /* 768            */
#define US_DISP_PIX_BYTES       (US_DISP_WIDTH * US_DISP_HEIGHT) /* 196608 */
#define US_DISP_HDR_LEN         96u
#define US_DISP_RECORD_BYTES    (US_DISP_HDR_LEN + US_DISP_PIX_BYTES) /* 196704 */

#define US_DISP_CTRL_MAGIC      0x55534350u /* 'USCP' */
#define US_DISP_CTRL_VERSION    1u
#define US_DISP_CTRL_LEN        80u

#define US_DISP_CHUNK_MAGIC     0x55534455u /* 'USDU' */
#define US_DISP_CHUNK_VERSION   1u
#define US_DISP_CHUNK_LEN       32u
/* 1500 - 20 (IPv4) - 8 (UDP) = 1472; 1472 - 32 = 1440, no fragmentation. */
#define US_DISP_UDP_PAYLOAD_MAX 1472u
#define US_DISP_UDP_DATA_MAX    (US_DISP_UDP_PAYLOAD_MAX - US_DISP_CHUNK_LEN)
#define US_DISP_UDP_CHUNKS      ((US_DISP_RECORD_BYTES + \
				  US_DISP_UDP_DATA_MAX - 1u) / \
				 US_DISP_UDP_DATA_MAX) /* 137 */

US_STATIC_ASSERT(US_DISP_PIX_BYTES * sizeof(uint8_t) == 196608u,
		 "pixel payload must stay 192 KiB");

/* Frame header flags (byte 23 is tracker_flags; this is separate). */
#define US_DISP_FLAG_TELEMETRY_VALID    (1u << 0)
#define US_DISP_FLAG_DEBUG_X2           (1u << 1)
#define US_DISP_FLAG_FRAME_INCOMPLETE   (1u << 2) /* ingest drops > 0 */
#define US_DISP_FLAG_TRACKER_LOST       (1u << 3)

/* Control packet types. SET is host -> daemon; ACK is the applied state. */
#define US_DISP_CTRL_SET        1u
#define US_DISP_CTRL_ACK        2u

/* Control ACK flags. */
#define US_DISP_ACK_OK          (1u << 0)
#define US_DISP_ACK_BAD_FIELD   (1u << 1)   /* n_pw / gain / angle out of range */
#define US_DISP_ACK_NO_SHARED   (1u << 2)   /* ROI not applied: no /dev/mem  */
#define US_DISP_ACK_ROI_INVALID (1u << 3)   /* Core 1 rejected the ROI        */
#define US_DISP_ACK_STALE       (1u << 4)   /* control seq older than applied */

/* ------------------------------------------------------------------------- */
/* Output frame header - 96 B, network byte order                            */
/* ------------------------------------------------------------------------- */
struct us_disp_frame_hdr {
	uint32_t magic;             /* 'USDP'                             */
	uint16_t version;           /* US_DISP_VERSION                    */
	uint16_t hdr_len;           /* 96                                 */
	uint32_t frame_seq;         /* fabric FRAME_SEQ                   */
	uint16_t width;             /* 256                                */
	uint16_t height;            /* 768                                */
	uint32_t angle_mask;        /* bit a set = angle a in the frame   */
	uint8_t n_pw;               /* 1, 3 or 5                          */
	uint8_t log_mode;           /* 0 = 0.235 dB/LSB, 1 = 0.47          */
	uint8_t debug_x2;           /* nonzero = display compressed 2x    */
	uint8_t tracker_flags;      /* low 8 US_TRACK_FLAG_* bits         */
	uint32_t peak_env;          /* FRAME_PEAK_ENV, Q0 (18-bit)        */
	uint32_t drops;             /* ingest datagrams lost, this frame  */
	int32_t lumen_diameter_q6;  /* Q10.6 mm                           */
	int32_t ant_depth_q6;       /* Q10.6 mm, anterior wall            */
	int32_t post_depth_q6;      /* Q10.6 mm, posterior wall           */
	int32_t wall_vel_q6;        /* Q10.6 mm/s, anterior wall, + = away */
	int32_t lumen_vel_q6;       /* Q10.6 mm/s, diameter rate          */
	uint32_t jitter_us_last;    /* frame arrival jitter, last         */
	uint32_t jitter_us_mean;    /* jitter EMA                         */
	uint32_t jitter_us_max;     /* jitter peak since boot              */
	uint32_t frames_missed;     /* Core 1 FRAME_SEQ gaps              */
	uint32_t quality_q8;        /* 0..255 wall contrast               */
	uint32_t payload_bytes;     /* 196608                             */
	uint32_t payload_crc32;     /* IEEE 802.3 over the 192 KiB        */
	uint32_t telemetry_frame_seq; /* Core 1 frame the telemetry is for */
	uint32_t scan_us;           /* Core 1 ROI read time               */
	uint32_t flags;             /* US_DISP_FLAG_*, daemon-derived     */
	uint32_t reserved0;
} US_PACKED;

US_STATIC_ASSERT(sizeof(struct us_disp_frame_hdr) == US_DISP_HDR_LEN,
		 "display frame header must stay 96 bytes");
US_STATIC_ASSERT(offsetof(struct us_disp_frame_hdr, lumen_diameter_q6) == 32,
		 "frame header layout drifted");

/* ------------------------------------------------------------------------- */
/* Bidirectional control packet - 80 B, network byte order                   */
/* ------------------------------------------------------------------------- */
struct us_disp_ctrl {
	uint32_t magic;             /* 'USCP'                             */
	uint16_t version;           /* US_DISP_CTRL_VERSION               */
	uint16_t type;              /* SET or ACK                         */
	uint16_t len;               /* 80                                 */
	uint16_t flags;             /* US_DISP_ACK_* (ACK only)           */
	uint32_t log_ref_peak;      /* CSR LOG_REF_PEAK, 0 = in-frame     */
	uint16_t seq;               /* host command sequence              */
	uint8_t n_pw;               /* 1, 3 or 5                          */
	uint8_t gain_shift;         /* 0..31                              */
	uint8_t debug_x2;           /* 0 = 0.235 dB/LSB, 1 = 0.47         */
	uint8_t roi_xstep;          /* lateral decimation, 1..16          */
	uint8_t roi_smooth;         /* depth smoothing taps, odd 1..15    */
	uint8_t reserved0;
	uint16_t roi_x0;            /* inclusive lateral pixel bounds      */
	uint16_t roi_x1;
	uint16_t roi_z0;            /* inclusive depth pixel bounds       */
	uint16_t roi_z1;
	uint16_t roi_ant0;          /* anterior wall search window        */
	uint16_t roi_ant1;
	uint16_t roi_post0;         /* posterior wall search window       */
	uint16_t roi_post1;
	uint16_t roi_min_span;      /* lumen gate, samples                */
	uint16_t roi_max_span;
	uint16_t roi_min_contrast_q8; /* peak/mean gate, Q8.0            */
	uint16_t reserved1;
	int32_t theta_q21[US_ANGLES_MAX]; /* 5 x Q2.21 rad                */
	uint32_t reserved2[3];
} US_PACKED;

US_STATIC_ASSERT(sizeof(struct us_disp_ctrl) == US_DISP_CTRL_LEN,
		 "display control packet must stay 80 bytes");
US_STATIC_ASSERT(offsetof(struct us_disp_ctrl, theta_q21) == 48,
		 "control packet layout drifted");

/* ------------------------------------------------------------------------- */
/* UDP chunk header - 32 B, network byte order                               */
/* ------------------------------------------------------------------------- */
struct us_disp_chunk_hdr {
	uint32_t magic;             /* 'USDU'                             */
	uint16_t version;
	uint16_t flags;             /* bit 0: last chunk of the record    */
	uint32_t frame_seq;
	uint32_t record_bytes;      /* 196704                             */
	uint32_t byte_offset;       /* into the record                    */
	uint16_t chunk_index;
	uint16_t chunk_count;       /* 137                                */
	uint16_t chunk_bytes;       /* header + data in this datagram     */
	uint16_t hdr_len;           /* 32                                 */
	uint32_t reserved;
} US_PACKED;

US_STATIC_ASSERT(sizeof(struct us_disp_chunk_hdr) == US_DISP_CHUNK_LEN,
		 "chunk header must stay 32 bytes");

#define US_DISP_CHUNK_FLAG_LAST (1u << 0)

/* ------------------------------------------------------------------------- */
/* Byte order helpers                                                        */
/* ------------------------------------------------------------------------- */
static inline uint16_t us_disp_htons16(uint16_t v)
{
	return (uint16_t)(((v & 0x00FFu) << 8) | ((v & 0xFF00u) >> 8));
}

static inline uint32_t us_disp_hton32(uint32_t v)
{
	return ((v & 0x000000FFu) << 24) | ((v & 0x0000FF00u) << 8) |
	       ((v & 0x00FF0000u) >> 8) | ((v & 0xFF000000u) >> 24);
}

#define us_disp_ntohs16 us_disp_htons16
#define us_disp_ntoh32 us_disp_hton32

static inline void us_disp_frame_hdr_hton(struct us_disp_frame_hdr *h)
{
	h->magic = us_disp_hton32(h->magic);
	h->version = us_disp_htons16(h->version);
	h->hdr_len = us_disp_htons16(h->hdr_len);
	h->frame_seq = us_disp_hton32(h->frame_seq);
	h->width = us_disp_htons16(h->width);
	h->height = us_disp_htons16(h->height);
	h->angle_mask = us_disp_hton32(h->angle_mask);
	h->peak_env = us_disp_hton32(h->peak_env);
	h->drops = us_disp_hton32(h->drops);
	h->lumen_diameter_q6 = (int32_t)us_disp_hton32((uint32_t)h->lumen_diameter_q6);
	h->ant_depth_q6 = (int32_t)us_disp_hton32((uint32_t)h->ant_depth_q6);
	h->post_depth_q6 = (int32_t)us_disp_hton32((uint32_t)h->post_depth_q6);
	h->wall_vel_q6 = (int32_t)us_disp_hton32((uint32_t)h->wall_vel_q6);
	h->lumen_vel_q6 = (int32_t)us_disp_hton32((uint32_t)h->lumen_vel_q6);
	h->jitter_us_last = us_disp_hton32(h->jitter_us_last);
	h->jitter_us_mean = us_disp_hton32(h->jitter_us_mean);
	h->jitter_us_max = us_disp_hton32(h->jitter_us_max);
	h->frames_missed = us_disp_hton32(h->frames_missed);
	h->quality_q8 = us_disp_hton32(h->quality_q8);
	h->payload_bytes = us_disp_hton32(h->payload_bytes);
	h->payload_crc32 = us_disp_hton32(h->payload_crc32);
	h->telemetry_frame_seq = us_disp_hton32(h->telemetry_frame_seq);
	h->scan_us = us_disp_hton32(h->scan_us);
	h->flags = us_disp_hton32(h->flags);
	h->reserved0 = us_disp_hton32(h->reserved0);
}

static inline void us_disp_frame_hdr_ntoh(struct us_disp_frame_hdr *h)
{
	us_disp_frame_hdr_hton(h);
}

static inline void us_disp_ctrl_hton(struct us_disp_ctrl *c)
{
	uint32_t i;

	c->magic = us_disp_hton32(c->magic);
	c->version = us_disp_htons16(c->version);
	c->type = us_disp_htons16(c->type);
	c->len = us_disp_htons16(c->len);
	c->flags = us_disp_htons16(c->flags);
	c->log_ref_peak = us_disp_hton32(c->log_ref_peak);
	c->seq = us_disp_htons16(c->seq);
	c->roi_x0 = us_disp_htons16(c->roi_x0);
	c->roi_x1 = us_disp_htons16(c->roi_x1);
	c->roi_z0 = us_disp_htons16(c->roi_z0);
	c->roi_z1 = us_disp_htons16(c->roi_z1);
	c->roi_ant0 = us_disp_htons16(c->roi_ant0);
	c->roi_ant1 = us_disp_htons16(c->roi_ant1);
	c->roi_post0 = us_disp_htons16(c->roi_post0);
	c->roi_post1 = us_disp_htons16(c->roi_post1);
	c->roi_min_span = us_disp_htons16(c->roi_min_span);
	c->roi_max_span = us_disp_htons16(c->roi_max_span);
	c->roi_min_contrast_q8 = us_disp_htons16(c->roi_min_contrast_q8);
	c->reserved1 = us_disp_htons16(c->reserved1);
	for (i = 0u; i < US_ANGLES_MAX; i++)
		c->theta_q21[i] =
			(int32_t)us_disp_hton32((uint32_t)c->theta_q21[i]);
	c->reserved2[0] = us_disp_hton32(c->reserved2[0]);
	c->reserved2[1] = us_disp_hton32(c->reserved2[1]);
	c->reserved2[2] = us_disp_hton32(c->reserved2[2]);
}

static inline void us_disp_ctrl_ntoh(struct us_disp_ctrl *c)
{
	us_disp_ctrl_hton(c);
}

static inline void us_disp_chunk_hdr_hton(struct us_disp_chunk_hdr *c)
{
	c->magic = us_disp_hton32(c->magic);
	c->version = us_disp_htons16(c->version);
	c->flags = us_disp_htons16(c->flags);
	c->frame_seq = us_disp_hton32(c->frame_seq);
	c->record_bytes = us_disp_hton32(c->record_bytes);
	c->byte_offset = us_disp_hton32(c->byte_offset);
	c->chunk_index = us_disp_htons16(c->chunk_index);
	c->chunk_count = us_disp_htons16(c->chunk_count);
	c->chunk_bytes = us_disp_htons16(c->chunk_bytes);
	c->hdr_len = us_disp_htons16(c->hdr_len);
	c->reserved = us_disp_hton32(c->reserved);
}

static inline void us_disp_chunk_hdr_ntoh(struct us_disp_chunk_hdr *c)
{
	us_disp_chunk_hdr_hton(c);
}

/* ------------------------------------------------------------------------- */
/* CRC-32 (IEEE 802.3, reflected 0xEDB88320), nibble table                    */
/* ------------------------------------------------------------------------- */
/* A nibble table is 64 B instead of 1 KiB: the daemon runs it over 192 KiB per
 * frame and the HPS has cycles to spare, while Core 1's OCRAM does not have a
 * spare KiB for a table it never uses. */
static inline uint32_t us_disp_crc32(const void *data, size_t len)
{
	static const uint32_t table[16] = {
		0x00000000u, 0x1DB71064u, 0x3B6E20C8u, 0x26D930ACu,
		0x76DC4190u, 0x6B6B51F4u, 0x4DB26158u, 0x5005713Cu,
		0xEDB88320u, 0xF00F9344u, 0xD6D6A3E8u, 0xCB61B38Cu,
		0x9B64C2B0u, 0x86D3D2D4u, 0xA00AE278u, 0xBDBDF21Cu,
	};
	const uint8_t *p = (const uint8_t *)data;
	uint32_t crc = 0xFFFFFFFFu;

	while (len-- != 0u) {
		crc ^= *p++;
		crc = (crc >> 4) ^ table[crc & 0x0Fu];
		crc = (crc >> 4) ^ table[crc & 0x0Fu];
	}
	return ~crc;
}

/* ------------------------------------------------------------------------- */
/* Core 1 shared state: native endian, non-cacheable DDR3                    */
/* ------------------------------------------------------------------------- */
#define US_TRACKER_SHARED_OFFSET 0x0040u
#define US_TRACKER_SHARED_MAGIC  0x5553544Bu /* 'USTK' */
#define US_TRACKER_SHARED_VERSION 1u
#define US_TRACKER_CTRL_OFFSET   0x0400u
#define US_TRACKER_CTRL_MAGIC    0x55535443u /* 'USTC' */
#define US_TRACKER_CTRL_VERSION  1u

#define US_CORE1_SHARED_PHYS \
	(US_POOL_PHYS_BASE + US_CORE1_SHARED_OFFSET)
#define US_TRACKER_SHARED_PHYS \
	(US_CORE1_SHARED_PHYS + US_TRACKER_SHARED_OFFSET)
#define US_TRACKER_CTRL_PHYS \
	(US_CORE1_SHARED_PHYS + US_TRACKER_CTRL_OFFSET)

US_STATIC_ASSERT(US_TRACKER_SHARED_OFFSET + 0x60u <= US_CORE1_SHARED_SIZE,
		 "tracker telemetry must fit the core1_shared block");
US_STATIC_ASSERT(US_TRACKER_CTRL_OFFSET + 0x40u <= US_CORE1_SHARED_SIZE,
		 "tracker mailbox must fit the core1_shared block");

/* Telemetry flags. These are also copied into the frame header. */
#define US_TRACK_FLAG_ANT_FOUND      (1u << 0)
#define US_TRACK_FLAG_POST_FOUND     (1u << 1)
#define US_TRACK_FLAG_LOW_CONTRAST   (1u << 2)
#define US_TRACK_FLAG_ROI_INVALID    (1u << 3)
#define US_TRACK_FLAG_HOLDOVER       (1u << 4) /* geometry from the last good frame */
#define US_TRACK_FLAG_MOTION_VALID   (1u << 5) /* velocity computed this frame      */
#define US_TRACK_FLAG_SCAN_LATE      (1u << 6) /* ROI read may have raced the fabric */
#define US_TRACK_FLAG_DUPLICATE      (1u << 7) /* same FRAME_SEQ as the last call   */
#define US_TRACK_FLAG_CTRL_APPLIED   (1u << 8) /* new ROI mailbox command applied   */

/* Frame status flags, derived by the daemon after it has read the telemetry. */
static inline uint32_t
us_disp_frame_status(const struct us_disp_frame_hdr *h, int telemetry_valid)
{
	uint32_t f = 0u;

	if (telemetry_valid)
		f |= US_DISP_FLAG_TELEMETRY_VALID;
	if (h->debug_x2 != 0u)
		f |= US_DISP_FLAG_DEBUG_X2;
	if (h->drops != 0u)
		f |= US_DISP_FLAG_FRAME_INCOMPLETE;
	if ((h->tracker_flags &
	     (US_TRACK_FLAG_ANT_FOUND | US_TRACK_FLAG_POST_FOUND)) !=
	    (US_TRACK_FLAG_ANT_FOUND | US_TRACK_FLAG_POST_FOUND))
		f |= US_DISP_FLAG_TRACKER_LOST;
	return f;
}

/*
 * Q formats, spelled out because every field crosses a binary boundary:
 *   diameter/depth/velocity  Q10.6 mm or mm/s (1 LSB = 1/64 mm)
 *   quality                  Q8.0 (0..255)
 *   jitter/interval          whole microseconds
 *   peaks/floor              RMS envelope of the accumulator, Q28.4
 */
struct us_tracker_telemetry {
	uint32_t magic;             /* 0x00 'USTK'                        */
	uint16_t version;           /* 0x04                               */
	uint16_t seq;               /* 0x06 seqlock, odd = write in flight */
	uint32_t frame_seq;         /* 0x08 FRAME_SEQ this result belongs to */
	uint32_t frames_tracked;    /* 0x0C                             */
	uint32_t frames_missed;     /* 0x10 FRAME_SEQ gaps              */
	uint32_t flags;             /* 0x14 US_TRACK_FLAG_*             */
	int32_t diameter_q6;        /* 0x18 Q10.6 mm                    */
	int32_t anterior_depth_q6;  /* 0x1C Q10.6 mm (includes the 5 mm grid origin) */
	int32_t posterior_depth_q6; /* 0x20 Q10.6 mm                    */
	int32_t wall_velocity_q6;   /* 0x24 Q10.6 mm/s, anterior wall   */
	int32_t lumen_velocity_q6;  /* 0x28 Q10.6 mm/s, diameter rate   */
	uint32_t jitter_us_last;    /* 0x2C                             */
	uint32_t jitter_us_mean;    /* 0x30                             */
	uint32_t jitter_us_max;     /* 0x34                             */
	uint32_t interval_us_last;  /* 0x38                             */
	uint32_t quality_q8;        /* 0x3C 0..255                      */
	uint32_t peak_env;          /* 0x40 FRAME_PEAK_ENV, Q0          */
	uint32_t scan_us;           /* 0x44 ROI read time               */
	uint32_t ant_peak;          /* 0x48 RMS envelope at the peak    */
	uint32_t post_peak;         /* 0x4C                             */
	uint32_t noise_floor;       /* 0x50 RMS envelope profile mean   */
	uint32_t timer_hz;          /* 0x54 private-timer clock         */
	uint32_t control_seq;       /* 0x58 ROI command applied         */
	uint16_t ant_z;             /* 0x5C integer depth index         */
	uint16_t post_z;            /* 0x5E                             */
};

US_STATIC_ASSERT(sizeof(struct us_tracker_telemetry) == 0x60u,
		 "tracker telemetry must stay 96 bytes");

/* Control mailbox status codes (us_tracker_control.status). */
#define US_TRACK_CFG_OK             0u
#define US_TRACK_CFG_BAD_MAGIC      1u
#define US_TRACK_CFG_BAD_BOUNDS     2u
#define US_TRACK_CFG_BAD_WINDOW     3u
#define US_TRACK_CFG_BAD_SPAN       4u
#define US_TRACK_CFG_BAD_SMOOTH     5u
#define US_TRACK_CFG_TOO_LARGE      6u

struct us_tracker_control {
	uint32_t magic;             /* 0x00 'USTC'                        */
	uint16_t version;           /* 0x04                               */
	uint16_t flags;             /* 0x06 reserved, write 0             */
	uint32_t seq;               /* 0x08 monotonic command sequence    */
	uint32_t applied_seq;       /* 0x0C Core 1: last seq seen         */
	uint32_t status;            /* 0x10 US_TRACK_CFG_*                */
	uint16_t roi_x0;            /* 0x14                               */
	uint16_t roi_x1;            /* 0x16                               */
	uint16_t roi_z0;            /* 0x18                               */
	uint16_t roi_z1;            /* 0x1A                               */
	uint16_t roi_ant0;          /* 0x1C                               */
	uint16_t roi_ant1;          /* 0x1E                               */
	uint16_t roi_post0;         /* 0x20                               */
	uint16_t roi_post1;         /* 0x22                               */
	uint16_t roi_min_span;      /* 0x24                               */
	uint16_t roi_max_span;      /* 0x26                               */
	uint8_t roi_xstep;          /* 0x28                               */
	uint8_t roi_smooth;         /* 0x29                               */
	uint16_t roi_min_contrast_q8; /* 0x2A                             */
	uint32_t reserved[5];       /* 0x2C .. 0x3F                       */
};

US_STATIC_ASSERT(sizeof(struct us_tracker_control) == 0x40u,
		 "tracker mailbox must stay 64 bytes");

/* ------------------------------------------------------------------------- */
/* Q10.6 helpers                                                             */
/* ------------------------------------------------------------------------- */
/*
 * The compounded grid is 768 samples over 30 mm (5..35 mm), so one depth
 * sample is 39.0625 um = 2.5 Q10.6 LSB. Keeping the *difference* of two
 * absolute depths avoids introducing the 5 mm origin, and the 2.5 is exact
 * in Q10.6: depth_q6(z) = 5 * 64 + z * 5 / 2.
 */
#define US_Q6_MM_ONE            64
#define US_Q6_GRID_ORIGIN_MM    5
#define US_Q6_GRID_ORIGIN       (US_Q6_GRID_ORIGIN_MM * US_Q6_MM_ONE)
#define US_Q6_DEPTH_STEP_NUM    5
#define US_Q6_DEPTH_STEP_DEN    2

#endif /* US_DISPLAY_PROTO_H */
