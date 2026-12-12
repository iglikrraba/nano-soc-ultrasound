/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * us_roi_validate.h - one ROI shape/cost rule for Core 0 and Core 1.
 *
 * The tracker configuration is validated twice: Core 1 in
 * wall_tracker_configure() and Core 0 before it publishes the mailbox. If the
 * two checks disagree the ACK says the ROI was accepted while Core 1 refuses
 * it on the next frame (or the reverse), so the geometry lives here once and
 * both sides call it.
 *
 * This header is plain C (no libc, no kernel headers) because Core 1,
 * us_daemon and the host tests all include it.
 */
#ifndef US_ROI_VALIDATE_H
#define US_ROI_VALIDATE_H

#include <stdint.h>

#include "us_display_proto.h"

#define US_ROI_FRAME_WIDTH US_DISP_WIDTH	/* 256, z-major */
#define US_ROI_FRAME_DEPTH US_DISP_HEIGHT	/* 768          */

/* Contract bound on accumulator reads per frame. Matches wall_tracker.h. */
#define US_ROI_MAX_READS 32768u
#define US_ROI_MAX_COLS  32u
#define US_ROI_MAX_LINES 8u

struct us_roi_shape {
	uint16_t x0;		/* inclusive lateral pixel, 0..255   */
	uint16_t x1;
	uint16_t z0;		/* inclusive depth pixel, 0..767     */
	uint16_t z1;
	uint16_t ant0;		/* anterior wall search window       */
	uint16_t ant1;
	uint16_t post0;		/* posterior wall search window      */
	uint16_t post1;
	uint16_t min_span;	/* accepted lumen, in depth samples  */
	uint16_t max_span;
	uint8_t xstep;		/* lateral decimation, 1..16         */
	uint8_t smooth;		/* odd depth box-filter taps, 1..15  */
};

/* Return codes. Core 1 maps these onto WT_ERR_*; the numbers are local to
 * this header and must not leak into the mailbox status field. */
#define US_ROI_OK          0
#define US_ROI_ERR_BOUNDS  1
#define US_ROI_ERR_WINDOW  2
#define US_ROI_ERR_SPAN    3
#define US_ROI_ERR_SMOOTH  4
#define US_ROI_ERR_TOO_LARGE 5

/* Accumulator words read per frame. +4 is the 5-sample RMS apron. */
static inline uint32_t us_roi_scan_cost(const struct us_roi_shape *roi)
{
	uint32_t cols;
	uint32_t rows;

	if (roi == 0 || roi->xstep == 0u || roi->x1 < roi->x0 ||
	    roi->z1 < roi->z0)
		return 0u;

	cols = (uint32_t)(roi->x1 - roi->x0) / roi->xstep + 1u;
	rows = (uint32_t)(roi->z1 - roi->z0) + 1u;
	return cols * (rows + 4u);
}

/* Returns US_ROI_OK or the first failure. Reports the word count and the
 * number of distinct 32-byte lines the strip spans when the out pointers are
 * non-NULL. */
static inline int us_roi_validate(const struct us_roi_shape *roi,
				  uint32_t *cost_out, uint32_t *nload_out)
{
	uint32_t cost;
	uint32_t cols;
	uint32_t xl;
	uint32_t xi;
	uint32_t n = 0u;
	uint32_t last_line = 0xFFFFFFFFu;

	if (roi == 0)
		return US_ROI_ERR_BOUNDS;

	if (roi->x1 >= US_ROI_FRAME_WIDTH || roi->x0 > roi->x1)
		return US_ROI_ERR_BOUNDS;
	if (roi->z1 >= US_ROI_FRAME_DEPTH || roi->z0 > roi->z1)
		return US_ROI_ERR_BOUNDS;
	if (roi->xstep == 0u || roi->xstep > 16u)
		return US_ROI_ERR_BOUNDS;

	if ((roi->smooth & 1u) == 0u || roi->smooth > 15u)
		return US_ROI_ERR_SMOOTH;

	if (roi->ant0 < roi->z0 || roi->ant1 > roi->z1 ||
	    roi->ant0 > roi->ant1)
		return US_ROI_ERR_WINDOW;
	if (roi->post0 < roi->z0 || roi->post1 > roi->z1 ||
	    roi->post0 > roi->post1)
		return US_ROI_ERR_WINDOW;
	if (roi->ant1 >= roi->post0)
		return US_ROI_ERR_WINDOW;

	if (roi->min_span == 0u || roi->min_span > roi->max_span)
		return US_ROI_ERR_SPAN;
	if (roi->max_span > (uint16_t)(roi->z1 - roi->z0))
		return US_ROI_ERR_SPAN;

	cost = us_roi_scan_cost(roi);
	if (cost == 0u || cost > US_ROI_MAX_READS)
		return US_ROI_ERR_TOO_LARGE;

	cols = (uint32_t)(roi->x1 - roi->x0) / roi->xstep + 1u;
	if (cols == 0u || cols > US_ROI_MAX_COLS)
		return US_ROI_ERR_TOO_LARGE;

	xl = (uint32_t)roi->x0 & ~7u;
	for (xi = 0u; xi < cols; xi++) {
		uint32_t line =
			((uint32_t)roi->x0 + xi * roi->xstep - xl) >> 3;

		if (line != last_line) {
			n++;
			last_line = line;
		}
	}
	if (n == 0u || n > US_ROI_MAX_LINES)
		return US_ROI_ERR_TOO_LARGE;

	if (cost_out != 0)
		*cost_out = cost;
	if (nload_out != 0)
		*nload_out = n;
	return US_ROI_OK;
}

#endif /* US_ROI_VALIDATE_H */
