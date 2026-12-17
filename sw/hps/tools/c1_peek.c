/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * c1_peek.c - Core 1 (CPU1) post-mortem / bring-up probe for the DE0-Nano-SoC.
 *
 * Read-only by default: it maps the handful of physical windows that tell you
 * exactly how far the Core 1 boot chain got, and prints a verdict. Nothing is
 * written unless you pass --sev / --go / --release.
 *
 * Why /dev/mem + O_SYNC: on this kernel arch/arm/mm/mmu.c::phys_mem_access_prot()
 * returns pgprot_noncached() for a page whose pfn is not valid (both the
 * `no-map' pool and OCRAM are in that class), and the generic fallback in
 * drivers/char/mem.c makes O_SYNC uncached too. So these loads are live bus
 * transactions, not stale cache lines. That is the same mapping us_daemon uses
 * for the shared block (us_daemon.cpp, SharedTelemetry::open()).
 *
 * Windows probed (all cited in https://github.com/iglikrraba/nano-soc-ultrasound-datasheets/blob/main/docs/datasheets/cyclone-v-trm/):
 *   0x00000000  DDR3 boot region          boot.cmd's 8-byte CPU1 trampoline
 *   0x3F000000  reserved pool (no-map)    Core 1 L1/L2 MMU tables
 *   0x3F585000  struct core1_shared       'USBF' + tracker telemetry 'USTK'
 *   0xFFFF0000  OCRAM (64 KiB)            image, stack, GO word, release stub
 *   0xFF200000  fabric CSR aperture       CONTROL/STATUS/IRQ/FRAME_SEQ...
 *   0xFFFED000  GIC distributor           ICDDCR/ICDISER2/ICDIPTR18/ICDICFR4
 *   0xFFFEC100  GIC CPU interface         ICCICR/ICCPMR/ICCBPR
 *   0xFFD05010  rstmgr.mpumodrst          TRM 3 p.4-24  (bit 1 = CPU1 in reset)
 *   0xFFD080C4  sysmgr.cpu1startaddr      TRM 5 p.6-56  (BootROM jump target)
 *   0xFFD08080  sysmgr.handoff[0..7]      TRM 5 p.6-53  (preloader/U-Boot handoff)
 *   0xFFFEF000  L2 (PL310)                id/type/filter start/end, TRM 9 p.10-74
 *
 * Build (static, runs on the board):
 *   arm-linux-gnueabihf-gcc -static -O2 -Wall -Wextra \
 *       -I sw/include -I sw/core1 -o c1_peek c1_peek.c \
 *       -DIMG_LEN=0x5150 -DIMG_CRC32=0xb7decdecu \
 *       -DSTUB_LEN=0x44 -DSTUB_CRC32=0x63a7379eu
 *
 * Usage:
 *   c1_peek                 # dump + verdict
 *   c1_peek --sev           # + DSB;SEV only (wake a CPU1 parked in WFE)
 *   c1_peek --go            # + write the GO word and SEV
 *   c1_peek --release       # + cpu1startaddr, pulse mpumodrst[1], GO, SEV
 *   c1_peek --release --start 0xFFFF0000
 *
 * --release/--go rewrite state that U-Boot/Linux own; they refuse to run
 * unless the OCRAM image and the stub both match this build (override with
 * --force). --sev is always safe.
 *
 * Host smoke test: C1_PEEK_MEM=<sparse file> runs the same code against a file
 * instead of /dev/mem (used for the simulator above this tool).
 */

#include <errno.h>
#include <fcntl.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#include <sys/mman.h>

#include "us_csr_map.h"
#include "us_display_proto.h"
#include "mmu_core1.h"
#include "core1_boot.h"

/* Baked in at build time from sw/core1/build/{core1.bin,core1_stub.bin}. */
#ifndef IMG_LEN
#define IMG_LEN 0u
#endif
#ifndef IMG_CRC32
#define IMG_CRC32 0u
#endif
#ifndef STUB_LEN
#define STUB_LEN 0u
#endif
#ifndef STUB_CRC32
#define STUB_CRC32 0u
#endif

/* ---- addresses ---------------------------------------------------------- */

#define SYS_CPU1STARTADDR   0xFFD080C4u   /* TRM 5 p.6-56 */
#define SYS_HANDOFF         0xFFD08080u   /* TRM 5 p.6-53, 8 x u32 */
#define RST_MPUMODRST       0xFFD05010u   /* TRM 3 p.4-24, bit 1 = CPU1 */
#define L2_ID               0xFFFEF000u   /* TRM 9 p.10-74 */
#define L2_TYPE             0xFFFEF004u
#define L2_FILTER_START     0xFFFEFC00u   /* TRM 9 p.10-74 */
#define L2_FILTER_END       0xFFFEFC04u

/* Cortex-A9 global timer, TRM 9 Table 10-16 p.10-72. Register offsets from
 * the Cortex-A9 MPCore TRM (not in this corpus); the counter is 64-bit and
 * increments at mpu_periph_clk. Core 1 times every frame with it. */
#define GTIMER_BASE         0xFFFEC200u
#define GTIMER_CNT_LO       0x00u
#define GTIMER_CNT_HI       0x04u
#define GTIMER_CTRL         0x08u

#define POOL_L1             (US_POOL_PHYS_BASE + US_CORE1_L1_OFFSET)
#define POOL_L2             (US_POOL_PHYS_BASE + US_CORE1_L2_OFFSET)
#define SHARED_BASE         CORE1_SHARED_BLOCK_ADDR

/* GIC (PL390) registers that decide whether Core 1's interrupt path came up.
 * Bases in sw/core1/core1_gic.h, offsets in the GICv1 distributor map. */
#define GICD_BASE           0xFFFED000u
#define GICC_BASE           0xFFFEC100u
#define GICD_CTLR           0x000u   /* ICDDCR: must stay 0x1, CPU0 owns it   */
#define GICD_ISENABLER      0x100u
#define GICD_IPRIORITYR     0x400u
#define GICD_ITARGETSR      0x800u
#define GICD_ICFGR          0xC00u

#define OCRAM_BASE          CORE1_IMAGE_ADDR
#define OCRAM_SPAN          0x00010000u   /* 64 KiB, TRM 12 p.13-4 */
#define OCRAM_GO            (CORE1_GO_WORD_ADDR - OCRAM_BASE)
#define OCRAM_STUB_OFF      (CORE1_STUB_ADDR - OCRAM_BASE)
#define OCRAM_IMAGE_OFF     (CORE1_IMAGE_ADDR - OCRAM_BASE)
#define OCRAM_STACK_TOP_OFF (0xFFFFFC00u - OCRAM_BASE)

/* Descriptor fingerprints. The section/page attributes come from the firmware's
 * own functions (sw/core1/mmu_core1.c is linked in), so they cannot drift from
 * what core1_mmu_build_tables() writes. */
static uint32_t exp_sec_nc(void)   { return core1_mmu_section_normal_nc(); }
static uint32_t exp_pg_ocram(void) { return core1_mmu_page_ocram(); }
static uint32_t exp_pg_dev(void)   { return core1_mmu_page_device(); }
static uint32_t exp_l2desc(void)
{
	return ((US_POOL_PHYS_BASE + US_CORE1_L2_OFFSET) & 0xFFFFFC00u) |
	       CORE1_L2_TYPE_TABLE;
}

/* ---- small helpers ------------------------------------------------------ */

static int g_mem = -1;
static long g_page = 4096;
static int g_fail;

static void *map_phys(uint32_t phys, size_t len, int write)
{
	uint32_t base = phys & ~(uint32_t)(g_page - 1);
	size_t off = phys - base;
	size_t total = (off + len + (size_t)g_page - 1) & ~((size_t)g_page - 1);
	void *p;

	p = mmap(NULL, total, write ? (PROT_READ | PROT_WRITE) : PROT_READ,
		 MAP_SHARED, g_mem, (off_t)base);
	if (p == MAP_FAILED) {
		fprintf(stderr, "  !! mmap 0x%08x+0x%zx: %s\n", base, total,
			strerror(errno));
		g_fail = 1;
		return NULL;
	}
	return (uint8_t *)p + off;
}

static uint32_t rd32(const void *p)
{
	return *(const volatile uint32_t *)p;
}

static void wr32(void *p, uint32_t v)
{
	*(volatile uint32_t *)p = v;
}

static uint32_t crc32(const uint8_t *p, size_t n)
{
	static const uint32_t t[16] = {
		0x00000000u, 0x1DB71064u, 0x3B6E20C8u, 0x26D930ACu,
		0x76DC4190u, 0x6B6B51F4u, 0x4DB26158u, 0x5005713Cu,
		0xEDB88320u, 0xF00F9344u, 0xD6D6A3E8u, 0xCB61B38Cu,
		0x9B64C2B0u, 0x86D3D2D4u, 0xA00AE278u, 0xBDBDF21Cu,
	};
	uint32_t c = 0xFFFFFFFFu;

	while (n-- != 0u) {
		c ^= *p++;
		c = (c >> 4) ^ t[c & 0x0Fu];
		c = (c >> 4) ^ t[c & 0x0Fu];
	}
	return ~c;
}

/* Human name for the very first word of a code blob. */
static const char *decode_w0(uint32_t w)
{
	static char buf[64];

	if (w == 0xE51FF004u)
		return "boot.cmd trampoline (ldr pc,[pc,#-4])";
	if ((w & 0xFF000000u) == 0xEA000000u)
		return "ARM branch (b .) - plausible code entry";
	if ((w & 0xFFFFF000u) == 0xE59F4000u)
		return "stub prologue (ldr r4,[pc,#imm])";
	if (w == 0xFFFFFFFFu)
		return "blank (erased, 0xffffffff)";
	if (w == 0x00000000u)
		return "blank (0x00000000)";
	snprintf(buf, sizeof(buf), "0x%08x", w);
	return buf;
}

/* Hex dump; `phys` is printed so the rows are addresses you can grep for. */
static void hexdump(const char *label, uint32_t phys, const void *base,
		    size_t off, size_t len)
{
	const uint8_t *p = (const uint8_t *)base + off;
	size_t i;

	for (i = 0; i < len; i += 16) {
		size_t j;

		printf("  %-6s 0x%08x:", label, phys + (unsigned)off + (unsigned)i);
		for (j = 0; j < 16u && i + j < len; j++)
			printf(" %02x", p[i + j]);
		printf("\n");
	}
}

static void p32(const char *name, uint32_t phys, const void *base, size_t off)
{
	uint32_t v = rd32((const uint8_t *)base + off);

	printf("  %-29s 0x%08x = 0x%08x (%u)\n", name, phys, v, v);
}

static void p32s(const char *name, uint32_t phys, const void *base, size_t off)
{
	int32_t v = (int32_t)rd32((const uint8_t *)base + off);

	printf("  %-29s 0x%08x = 0x%08x (%d)\n", name, phys, (uint32_t)v, v);
}

static void section(const char *title)
{
	printf("\n--- %s\n", title);
}

/* ---- probe results (shared between dump and verdict) -------------------- */

struct probe {
	/* OCRAM */
	uint32_t img_w0, img_crc, go_word, stub_w0, stub_crc;
	uint32_t stack_used;
	int img_crc_ok, stub_crc_ok;
	/* MMU tables */
	uint32_t l1_0, l1_fine, l2_p240;
	int mmu_built;
	/* shared block */
	uint32_t shared_magic, tel_magic, halt_reason, tel_frame_seq;
	uint32_t shared_n_pw;
	uint32_t ctrl_seq, ctrl_applied, ctrl_status;
	uint32_t tel_roi_x0, tel_roi_z0, tel_use_lines;
	/* fabric CSR */
	uint32_t control, status, irq_enable, frame_seq, frame_peak_env;
	/* release path */
	uint32_t cpu1startaddr, mpumodrst;
	int trampoline_present;
};

/* ---- 1: reset / release path ------------------------------------------- */

static void dump_release_path(struct probe *pr)
{
	void *p;
	int i;

	section("1. CPU1 reset / release path (why CPU1 may never start)");

	p = map_phys(SYS_CPU1STARTADDR, 4, 0);
	if (p) {
		pr->cpu1startaddr = rd32(p);
		printf("  %-29s 0x%08x = 0x%08x   %s\n",
		       "sysmgr.cpu1startaddr", SYS_CPU1STARTADDR,
		       pr->cpu1startaddr,
		       pr->cpu1startaddr == 0u
			       ? "(reset value: BootROM jumps to 0x0)"
			       : "(BootROM jumps here)");
	}

	p = map_phys(RST_MPUMODRST, 4, 0);
	if (p) {
		pr->mpumodrst = rd32(p);
		printf("  %-29s 0x%08x = 0x%08x   bit1 CPU1 in reset = %u\n",
		       "rstmgr.mpumodrst", RST_MPUMODRST, pr->mpumodrst,
		       (pr->mpumodrst >> 1) & 1u);
	}

	p = map_phys(SYS_HANDOFF, 4 * 8, 0);
	if (p) {
		printf("  %-29s 0x%08x =", "sysmgr.handoff[0..7]", SYS_HANDOFF);
		for (i = 0; i < 8; i++)
			printf(" %08x", rd32((const uint8_t *)p + 4 * i));
		printf("\n      ([0] brgmask, [1] l3rmask as handed over; "
		       "bit0 of l3rmask = OCRAM at 0x0 for the MPU)\n");
	}

	p = map_phys(L2_ID, 8, 0);
	if (p)
		printf("  %-29s 0x%08x = 0x%08x 0x%08x\n", "L2 (PL310) id/type",
		       L2_ID, rd32(p), rd32((const uint8_t *)p + 4));

	/* The global timer is Core 1's monotonic time base. Two reads with work
	 * in between prove it is enabled and counting; scan_us, cycles_last and
	 * every interval in the telemetry come from it. */
	p = map_phys(GTIMER_BASE, 0x10, 0);
	if (p) {
		uint32_t lo1 = rd32((const uint8_t *)p + GTIMER_CNT_LO);
		uint32_t hi1 = rd32((const uint8_t *)p + GTIMER_CNT_HI);
		uint32_t lo2;
		uint32_t hi2;
		uint64_t d;
		int k;

		for (k = 0; k < 200000; k++)
			__sync_synchronize();
		lo2 = rd32((const uint8_t *)p + GTIMER_CNT_LO);
		hi2 = rd32((const uint8_t *)p + GTIMER_CNT_HI);
		d = (((uint64_t)hi2 << 32) | lo2) -
		    (((uint64_t)hi1 << 32) | lo1);
		printf("  %-29s 0x%08x = 0x%08x  en=%u  %s\n",
		       "global timer ctrl", GTIMER_BASE + GTIMER_CTRL,
		       rd32((const uint8_t *)p + GTIMER_CTRL),
		       rd32((const uint8_t *)p + GTIMER_CTRL) & 1u,
		       d != 0u ? "counting" : "STOPPED (Core 1 would halt)");
		printf("  %-29s 0x%08x%08x -> 0x%08x%08x  delta %llu ticks\n",
		       "global timer 64-bit", hi1, lo1, hi2, lo2,
		       (unsigned long long)d);
	}

	p = map_phys(L2_FILTER_START, 8, 0);
	if (p) {
		printf("  %-29s 0x%08x = 0x%08x\n", "L2 addr filter start",
		       L2_FILTER_START, rd32(p));
		printf("  %-29s 0x%08x = 0x%08x\n", "L2 addr filter end",
		       L2_FILTER_END, rd32((const uint8_t *)p + 4));
		printf("      (MPU 0x0 -> SDRAM when start == 0; BootROM/OCRAM "
		       "when it does not - TRM 9 p.10-11/12)\n");
	}

	p = map_phys(0x00000000u, 16, 0);
	if (p) {
		uint32_t w0 = rd32(p), w1 = rd32((const uint8_t *)p + 4);

		printf("  %-29s 0x%08x = %08x %08x  %s\n",
		       "DDR3[0x00..0x07]", 0u, w0, w1,
		       w0 == 0xE51FF004u && w1 == CORE1_STUB_ADDR
			       ? "boot.cmd trampoline present"
			       : "no CPU1 trampoline here");
		pr->trampoline_present =
			w0 == 0xE51FF004u && w1 == CORE1_STUB_ADDR;
		if (!pr->trampoline_present)
			printf("      (CPU1 reset vector is DDR3 0x0: --release "
			       "reinstalls and verifies it)\n");
	}
}

/* ---- 2: OCRAM ----------------------------------------------------------- */

static void dump_ocram(struct probe *pr)
{
	/* One mapping for the whole 64 KiB: the image window (0xFC00), the
	 * stack top, the GO word at 0xFCC0 and the stub at 0xFE00 all live
	 * inside it, and a partial mapping is how a CRC over the image reads
	 * off the end of its VMA. */
	void *o = map_phys(OCRAM_BASE, OCRAM_SPAN, 0);
	int i;

	section("2. OCRAM 0xFFFF0000..0xFFFFFFFF (image / stack / GO / stub)");

	if (!o) {
		printf("  unavailable\n");
		return;
	}

	pr->img_w0 = rd32((const uint8_t *)o + OCRAM_IMAGE_OFF);
	printf("  %-29s 0x%08x = 0x%08x  %s\n", "image word0", OCRAM_BASE,
	       pr->img_w0, decode_w0(pr->img_w0));
	hexdump("image", OCRAM_BASE, o, OCRAM_IMAGE_OFF, 0x20);

	if (IMG_LEN != 0u) {
		pr->img_crc = crc32((const uint8_t *)o + OCRAM_IMAGE_OFF, IMG_LEN);
		pr->img_crc_ok = pr->img_crc == IMG_CRC32;
		printf("  %-29s crc32(%u B) = 0x%08x, expected 0x%08x  %s\n",
		       "image", IMG_LEN, pr->img_crc, IMG_CRC32,
		       pr->img_crc_ok ? "MATCH" : "DIFFERS");
	}

	/* The loader zeroes the image window; anything in the stack area above
	 * it is proof that CPU1 executed and used the stack. */
	pr->stack_used = 0;
	for (i = 1; i <= 32; i++)
		if (rd32((const uint8_t *)o + OCRAM_STACK_TOP_OFF - 4 * i) != 0u)
			pr->stack_used++;
	printf("  %-29s %d/32 words nonzero %s\n", "stack 0xFFFFFB80..FBFF",
	       pr->stack_used,
	       pr->stack_used ? "(CPU1 used the stack)" : "(never used)");

	pr->go_word = rd32((const uint8_t *)o + OCRAM_GO);
	printf("  %-29s 0x%08x = 0x%08x  %s\n", "GO word", CORE1_GO_WORD_ADDR,
	       pr->go_word,
	       pr->go_word == CORE1_GO_MAGIC
		       ? "PENDING: 'CORE' not consumed by 0xFFFF0000"
	       : pr->go_word == 0u
		       ? "0: consumed by the image, or never written"
		       : "unexpected value");

	pr->stub_w0 = rd32((const uint8_t *)o + OCRAM_STUB_OFF);
	printf("  %-29s 0x%08x = 0x%08x  %s\n", "stub word0", CORE1_STUB_ADDR,
	       pr->stub_w0, decode_w0(pr->stub_w0));
	hexdump("stub", OCRAM_BASE, o, OCRAM_STUB_OFF, 0x20);

	if (STUB_LEN != 0u) {
		pr->stub_crc = crc32((const uint8_t *)o + OCRAM_STUB_OFF, STUB_LEN);
		pr->stub_crc_ok = pr->stub_crc == STUB_CRC32;
		printf("  %-29s crc32(%u B) = 0x%08x, expected 0x%08x  %s\n",
		       "stub", STUB_LEN, pr->stub_crc, STUB_CRC32,
		       pr->stub_crc_ok ? "MATCH" : "DIFFERS");
	}

	hexdump("stack", OCRAM_BASE, o, OCRAM_STACK_TOP_OFF - 0x80u, 0x80);
	hexdump("stack", OCRAM_BASE, o, OCRAM_STACK_TOP_OFF, 0xD0);
}

/* ---- 3: MMU tables ----------------------------------------------------- */

static void dump_mmu(struct probe *pr)
{
	void *l1 = map_phys(POOL_L1, 0x40, 0);
	void *l1f = map_phys(POOL_L1 + 4 * 0xFFFu, 4, 0);
	void *l1d = map_phys(POOL_L1 + 4 * 0x3F5u, 4, 0);
	void *l2 = map_phys(POOL_L2 + 4 * 236u, 4 * 5u, 0);

	section("3. Core 1 MMU tables at 0x3F580000/0x3F584000 (built by Core 1)");

	if (l1 && l1f) {
		pr->l1_0 = rd32(l1);
		pr->l1_fine = rd32(l1f);
		printf("  %-29s 0x%08x = 0x%08x, expected 0x%08x  %s\n",
		       "L1[0x000]", POOL_L1, pr->l1_0, exp_sec_nc(),
		       pr->l1_0 == exp_sec_nc() ? "MATCH" : "no table yet");
		if (l1d)
			printf("  %-29s 0x%08x = 0x%08x, expected 0x%08x\n",
			       "L1[0x3F5]", POOL_L1 + 4 * 0x3F5u, rd32(l1d),
			       0x3F500000u | exp_sec_nc());
		printf("  %-29s 0x%08x = 0x%08x, expected 0x%08x  %s\n",
		       "L1[0xFFF] (fine table)", POOL_L1 + 4 * 0xFFFu,
		       pr->l1_fine, exp_l2desc(),
		       pr->l1_fine == exp_l2desc() ? "MATCH" : "no table yet");
		if (pr->l1_0 != exp_sec_nc())
			printf("      note: section AP[2]=%u (bit 15), AP[1:0]=%u -> %s\n",
			       (pr->l1_0 >> 15) & 1u, (pr->l1_0 >> 10) & 3u,
			       ((pr->l1_0 >> 15) & 1u)
				       ? "READ-ONLY (AP[2]=1): stores to DDR3 fault"
				       : "not the expected section entry");
		pr->mmu_built = pr->l1_0 == exp_sec_nc() &&
				pr->l1_fine == exp_l2desc();
	}
	if (l2) {
		pr->l2_p240 = rd32((const uint8_t *)l2 + 4 * 4u);
		printf("  %-29s 0x%08x = 0x%08x, expected 0x%08x  %s\n",
		       "L2[240] (0xFFFF0000)", POOL_L2 + 4 * 240u, pr->l2_p240,
		       0xFFFF0000u | exp_pg_ocram(),
		       pr->l2_p240 == (0xFFFF0000u | exp_pg_ocram()) ? "MATCH"
								 : "no table yet");
		if (pr->l2_p240 != (0xFFFF0000u | exp_pg_ocram()))
			printf("      note: page AP[2]=%u (bit 9), AP[1:0]=%u, TEX=%u C=%u B=%u S=%u -> %s\n",
			       (pr->l2_p240 >> 9) & 1u, (pr->l2_p240 >> 4) & 3u,
			       (pr->l2_p240 >> 6) & 7u, (pr->l2_p240 >> 3) & 1u,
			       (pr->l2_p240 >> 2) & 1u, (pr->l2_p240 >> 10) & 1u,
			       ((pr->l2_p240 >> 9) & 1u)
				       ? "READ-ONLY (pre-fix 0x230 table): the first stack push faults"
				       : "not the expected page entry");
		printf("  %-29s 0x%08x = 0x%08x, expected 0x%08x\n",
		       "L2[236] (GIC 0xFFFEC000)", POOL_L2 + 4 * 236u, rd32(l2),
		       0xFFFEC000u | exp_pg_dev());
	}
}

/* ---- 4: GIC ------------------------------------------------------------ */

static void dump_gic(void)
{
	void *d = map_phys(GICD_BASE, 0x1000, 0);
	void *c = map_phys(GICC_BASE, 0x100, 0);
	uint32_t iser2, iptr18, icfgr4, prio17;

	section("4. GIC (PL390) as Core 1 leaves it");

	if (!d) {
		printf("  distributor unavailable\n");
		return;
	}

	printf("  %-29s 0x%08x = 0x%08x  %s\n", "ICDDCR (GICD_CTLR)",
	       GICD_BASE + GICD_CTLR, rd32(d),
	       (rd32(d) & 1u) ? "group 0 enabled (CPU0 wrote it)"
			      : "DISABLED");
	iser2 = rd32((const uint8_t *)d + GICD_ISENABLER + 8u);
	printf("  %-29s 0x%08x = 0x%08x  ID72=%u ID73=%u\n",
	       "ICDISER2 (ID 64..95)", GICD_BASE + GICD_ISENABLER + 8u, iser2,
	       (iser2 >> 8) & 1u, (iser2 >> 9) & 1u);
	iptr18 = rd32((const uint8_t *)d + GICD_ITARGETSR + 72u);
	printf("  %-29s 0x%08x = 0x%08x  ID72->%u ID73->%u\n",
	       "ICDIPTR18 (ID 72..75)", GICD_BASE + GICD_ITARGETSR + 72u, iptr18,
	       iptr18 & 0xFFu, (iptr18 >> 8) & 0xFFu);
	icfgr4 = rd32((const uint8_t *)d + GICD_ICFGR + 16u);
	printf("  %-29s 0x%08x = 0x%08x\n", "ICDICFR4 (ID 64..79)",
	       GICD_BASE + GICD_ICFGR + 16u, icfgr4);
	printf("      ID72 pair = 0b%u%u  %s\n",
	       (icfgr4 >> 17) & 1u, (icfgr4 >> 16) & 1u,
	       ((icfgr4 >> 17) & 1u) ? "EDGE (Core 1 refuses to boot)"
				     : "level-sensitive");
	printf("      ID73 pair = 0b%u%u  %s\n",
	       (icfgr4 >> 19) & 1u, (icfgr4 >> 18) & 1u,
	       ((icfgr4 >> 19) & 1u) ? "EDGE" : "level-sensitive");
	printf("      (Cortex-A9 1-N model: an SPI pair's LSB is read-only 1, so "
	       "level reads 0b01, edge 0b11)\n");
	prio17 = *(volatile uint8_t *)((const uint8_t *)d + GICD_IPRIORITYR + 72u);
	printf("  %-29s 0x%08x = 0x%02x\n", "ICDIPR[72]", 
	       GICD_BASE + GICD_IPRIORITYR + 72u, prio17);

	if (c) {
		printf("  %-29s 0x%08x = 0x%08x  %s\n", "ICCICR (GICC_CTLR)",
		       GICC_BASE + 0x000u, rd32(c),
		       (rd32(c) & 1u) ? "CPU interface enabled"
				      : "DISABLED (Core 1 never got here)");
		printf("  %-29s 0x%08x = 0x%08x\n", "ICCPMR (GICC_PMR)",
		       GICC_BASE + 0x004u, rd32((const uint8_t *)c + 4u));
		printf("  %-29s 0x%08x = 0x%08x\n", "ICCBPR (GICC_BPR)",
		       GICC_BASE + 0x008u, rd32((const uint8_t *)c + 8u));
	}
}

/* ---- 5: shared block --------------------------------------------------- */

static void dump_shared(struct probe *pr)
{
	uint32_t b = SHARED_BASE;
	void *blk = map_phys(b, US_CORE1_SHARED_SIZE, 0);

	section("5. Core 1 shared block 0x3F585000 (no-map DDR3, uncached)");

	if (!blk) {
		printf("  unavailable\n");
		return;
	}

	hexdump("block", b, blk, 0x00, 0xA0);

	printf("  struct core1_shared:\n");
	pr->shared_magic = rd32(blk);
	p32("magic (want 'USBF')", b + 0x00, blk, 0x00);
	pr->shared_n_pw = rd32((const uint8_t *)blk + 0x04);
	p32("n_pw", b + 0x04, blk, 0x04);
	p32("frames_done", b + 0x08, blk, 0x08);
	p32("irq_count", b + 0x0C, blk, 0x0C);
	p32("spurious_irq", b + 0x10, blk, 0x10);
	p32("last_frame", b + 0x14, blk, 0x14);
	p32("last_angle", b + 0x18, blk, 0x18);
	{
		uint32_t h = rd32((const uint8_t *)blk + 0x1C);

		pr->halt_reason = h;
		printf("  %-29s 0x%08x = 0x%08x  %s\n", "halt_reason", b + 0x1C,
		       h, h == 0u ? "HALT_NONE"
		       : h == 1u ? "HALT_NO_POOL"
		       : h == 2u ? "HALT_ASSERT (assert/stack overflow)"
				 : "unknown");
	}
	printf("  %-29s 0x%08x = 0x%08x%08x\n", "cycles_last", b + 0x20,
	       rd32((const uint8_t *)blk + 0x24), rd32((const uint8_t *)blk + 0x20));

	printf("  struct us_tracker_telemetry ('USTK'):\n");
	{
		size_t o = US_TRACKER_SHARED_OFFSET;

		pr->tel_magic = rd32((const uint8_t *)blk + o + 0x00);
		pr->tel_frame_seq = rd32((const uint8_t *)blk + o + 0x08);
		p32("magic (want 'USTK')", b + o + 0x00, blk, o + 0x00);
		printf("  %-29s 0x%08x = version %u, seq %u%s\n",
		       "version|seq", (unsigned)(b + o + 0x04),
		       (unsigned)((const struct us_tracker_telemetry *)
				  ((const uint8_t *)blk + o))->version,
		       (unsigned)((const struct us_tracker_telemetry *)
				  ((const uint8_t *)blk + o))->seq,
		       ((((const struct us_tracker_telemetry *)
			  ((const uint8_t *)blk + o))->seq) & 1u) ? " (odd: writer active)" : "");
		p32("frame_seq", b + o + 0x08, blk, o + 0x08);
		p32("frames_tracked", b + o + 0x0C, blk, o + 0x0C);
		p32("frames_missed", b + o + 0x10, blk, o + 0x10);
		p32("flags", b + o + 0x14, blk, o + 0x14);
		p32s("diameter_q6", b + o + 0x18, blk, o + 0x18);
		p32s("anterior_depth_q6", b + o + 0x1C, blk, o + 0x1C);
		p32s("posterior_depth_q6", b + o + 0x20, blk, o + 0x20);
		p32s("wall_velocity_q6", b + o + 0x24, blk, o + 0x24);
		p32("quality_q8", b + o + 0x3C, blk, o + 0x3C);
		p32("peak_env", b + o + 0x40, blk, o + 0x40);
		p32("scan_us", b + o + 0x44, blk, o + 0x44);
		p32("timer_hz", b + o + 0x54, blk, o + 0x54);
		p32("control_seq", b + o + 0x58, blk, o + 0x58);
		p32("total_us (IRQ->publish)", b + o + 0x60, blk, o + 0x60);
		p32("period_us (frame interval)", b + o + 0x64, blk, o + 0x64);
		p32("word_ns (measured)", b + o + 0x68, blk, o + 0x68);
		p32("line_ns (measured)", b + o + 0x6C, blk, o + 0x6C);
		p32("roi_cost (words)", b + o + 0x70, blk, o + 0x70);
		{
			/* 0x76/0x7A/0x7E are 2-byte offsets. /dev/mem + O_SYNC is
			 * Device/Strongly-Ordered on ARMv7, where an unaligned
			 * 32-bit load raises SIGBUS - so read only the aligned
			 * words 0x74/0x78/0x7C and split them. */
			uint32_t w74 = rd32((const uint8_t *)blk + o + 0x74);
			uint32_t w78 = rd32((const uint8_t *)blk + o + 0x78);
			uint32_t w7c = rd32((const uint8_t *)blk + o + 0x7C);
			unsigned x0 = w74 & 0xFFFFu;
			unsigned x1 = (w74 >> 16) & 0xFFFFu;
			unsigned z0 = w78 & 0xFFFFu;
			unsigned z1 = (w78 >> 16) & 0xFFFFu;
			unsigned xstep = w7c & 0xFFu;
			unsigned smooth = (w7c >> 8) & 0xFFu;
			unsigned lines = (w7c >> 16) & 0xFFFFu;

			pr->tel_roi_x0 = x0;
			pr->tel_roi_z0 = z0;
			pr->tel_use_lines = lines;
			printf("  %-29s 0x%08x = x %u..%u  z %u..%u  xstep %u smooth %u\n",
			       "roi", (unsigned)(b + o + 0x74), x0, x1, z0, z1,
			       xstep, smooth);
			printf("  %-29s 0x%08x = %u (%s)\n", "use_lines",
			       (unsigned)(b + o + 0x7C), lines,
			       lines ? "32-byte line reads" : "single-word reads");
		}
	}

	printf("  struct us_tracker_control ('USTC'):\n");
	{
		size_t o = US_TRACKER_CTRL_OFFSET;

		p32("magic (want 'USTC')", b + o + 0x00, blk, o + 0x00);
		p32("version", b + o + 0x04, blk, o + 0x04);
		p32("seq", b + o + 0x08, blk, o + 0x08);
		pr->ctrl_applied = rd32((const uint8_t *)blk + o + 0x0C);
		pr->ctrl_status = rd32((const uint8_t *)blk + o + 0x10);
		p32("applied_seq", b + o + 0x0C, blk, o + 0x0C);
		p32("status", b + o + 0x10, blk, o + 0x10);
	}
}

/* ---- 5: fabric CSR ----------------------------------------------------- */

static void dump_csr(struct probe *pr)
{
	void *c = map_phys(US_CSR_PHYS_BASE, 0x100, 0);
	uint32_t b = US_CSR_PHYS_BASE;

	section("6. fabric CSR aperture 0xFF200000");

	if (!c) {
		printf("  unavailable\n");
		return;
	}

	hexdump("csr", b, c, 0x00, 0xA0);

	p32("VERSION", b + 0x000, c, US_CSR_VERSION);
	pr->control = rd32((const uint8_t *)c + US_CSR_CONTROL);
	printf("  %-29s 0x%08x = 0x%08x  en=%u rst=%u irq_glob=%u ss=%u\n",
	       "CONTROL", b + US_CSR_CONTROL, pr->control, pr->control & 1u,
	       (pr->control >> 1) & 1u, (pr->control >> 2) & 1u,
	       (pr->control >> 3) & 1u);
	pr->status = rd32((const uint8_t *)c + US_CSR_STATUS);
	printf("  %-29s 0x%08x = 0x%08x  busy=%u idle=%u tbl=%u acc=%u err=%u\n",
	       "STATUS", b + US_CSR_STATUS, pr->status, pr->status & 1u,
	       (pr->status >> 1) & 1u, (pr->status >> 2) & 1u,
	       (pr->status >> 3) & 1u, (pr->status >> 4) & 1u);
	p32("IRQ_STATUS (W1C)", b + US_CSR_IRQ_STATUS, c, US_CSR_IRQ_STATUS);
	pr->irq_enable = rd32((const uint8_t *)c + US_CSR_IRQ_ENABLE);
	printf("  %-29s 0x%08x = 0x%08x  c1=%u c0=%u err=%u   %s\n",
	       "IRQ_ENABLE", b + US_CSR_IRQ_ENABLE, pr->irq_enable,
	       pr->irq_enable & 1u, (pr->irq_enable >> 1) & 1u,
	       (pr->irq_enable >> 2) & 1u,
	       (pr->irq_enable & US_IRQ_FRAME_DONE_CORE1)
		       ? "bit0 set => Core 1 ran core1_main()"
		       : "bit0 CLEAR => Core 1 never set it");
	p32("N_PW", b + US_CSR_N_PW, c, US_CSR_N_PW);
	pr->frame_seq = rd32((const uint8_t *)c + US_CSR_FRAME_SEQ);
	printf("  %-29s 0x%08x = %u\n", "FRAME_SEQ", b + US_CSR_FRAME_SEQ,
	       pr->frame_seq);
	p32("ANGLE_SEQ", b + US_CSR_ANGLE_SEQ, c, US_CSR_ANGLE_SEQ);
	p32("LATERAL", b + US_CSR_LATERAL, c, US_CSR_LATERAL);
	p32("DEPTH", b + US_CSR_DEPTH, c, US_CSR_DEPTH);
	p32("RF_POOL", b + US_CSR_RF_POOL, c, US_CSR_RF_POOL);
	p32("ACC_POOL", b + US_CSR_ACC_POOL, c, US_CSR_ACC_POOL);
	p32("PIXEL_POOL", b + US_CSR_PIXEL_POOL, c, US_CSR_PIXEL_POOL);
	p32("FRAME_COUNT", b + US_CSR_FRAME_COUNT, c, US_CSR_FRAME_COUNT);
	p32("LOG_REF_PEAK", b + US_CSR_LOG_REF_PEAK, c, US_CSR_LOG_REF_PEAK);
	pr->frame_peak_env = rd32((const uint8_t *)c + US_CSR_FRAME_PEAK_ENV);
	printf("  %-29s 0x%08x = 0x%05x (%u)\n", "FRAME_PEAK_ENV (18-bit)",
	       b + US_CSR_FRAME_PEAK_ENV, pr->frame_peak_env, pr->frame_peak_env);
}

/* ---- 6: verdict -------------------------------------------------------- */

static void verdict(const struct probe *pr)
{
	section("7. verdict");

	if (pr->tel_magic == US_TRACKER_SHARED_MAGIC &&
	    pr->halt_reason == CORE1_HALT_NONE) {
		printf("  Core 1 is ALIVE: it booted, built the tracker and published\n"
		       "  telemetry (frame_seq %u, control seq %u applied, n_pw %u,\n"
		       "  ROI x..z from %u, %s).\n"
		       "  If telemetry_valid is still 0, the fault is on the Core 0 side.\n",
		       pr->tel_frame_seq, pr->ctrl_applied, pr->shared_n_pw,
		       pr->tel_roi_z0,
		       pr->tel_use_lines ? "32-byte line reads" : "single-word reads");
		return;
	}

	/* 'USTK' is published by the boot path, not by liveness: a core that
	 * asserted afterwards still has the magic. halt_reason is the only
	 * field that distinguishes the two, so it wins over the magic. */
	if (pr->tel_magic == US_TRACKER_SHARED_MAGIC) {
		printf("  Core 1 HALTED after publishing 'USTK' (halt_reason %u):\n"
		       "  the tracker ran at least once and then stopped. That is a\n"
		       "  fault, not a live core: see halt_reason above.\n",
		       pr->halt_reason);
		return;
	}

	if (pr->shared_magic == CORE1_SHARED_BLOCK_MAGIC) {
		printf("  core1_main() RAN ('USBF' is set, halt_reason=%u) but the\n"
		       "  tracker magic is missing: it died in wall_tracker_init() or\n"
		       "  before the telemetry block was published.\n",
		       pr->halt_reason);
		return;
	}

	if (pr->irq_enable & US_IRQ_FRAME_DONE_CORE1) {
		printf("  CONTRADICTION: IRQ_ENABLE(0) is set and core1_main() only\n"
		       "  writes it after the 'USBF' store, yet that store is absent.\n"
		       "  Suspect the Core 0 read path (wrong address/cache), not Core 1.\n");
		return;
	}

	if (pr->mmu_built) {
		printf("  Core 1 DID execute boot_reset (L1/L2 tables match), but the\n"
		       "  shared block is blank => it died at the MMU enable or on the\n"
		       "  first DDR3 store. The core is parked in an abort vector\n"
		       "  (core1_exc_dabort at 0xFFFF0410) with no way to report it.\n");
		return;
	}

	if (pr->go_word == CORE1_GO_MAGIC) {
		printf("  CPU1 has not executed either GO-word wait loop: 'CORE' is\n"
		       "  still pending and no MMU table exists. CPU1 was never\n"
		       "  released onto the stub, or its reset vector leads elsewhere.\n");
		if (pr->cpu1startaddr == 0u)
			printf("  * cpu1startaddr (0xFFD080C4) is 0, so the BootROM\n"
			       "    hands CPU1 to address 0x0 - it never fetches the\n"
			       "    boot.cmd trampoline as a startup address.\n");
		if (!pr->trampoline_present)
			printf("  * DDR3[0x0] does not hold the boot.cmd trampoline.\n");
		if (pr->mpumodrst & 0x2u)
			printf("  * mpumodrst bit 1 still holds CPU1 in reset.\n");
		if (!pr->stub_crc_ok)
			printf("  * the stub at 0xFFFFFE00 does not match this build.\n");
		printf("  Next: c1_peek --release  (cpu1startaddr <- 0x%08x, pulse\n"
		       "  mpumodrst[1], GO word, DSB+SEV), then re-read.\n",
		       CORE1_STUB_ADDR);
		return;
	}

	if (pr->go_word == 0u && pr->stack_used > 0) {
		printf("  'CORE' was consumed and the stack shows use, but no MMU\n"
		       "  table and no telemetry: boot_reset started and stopped\n"
		       "  before core1_mmu_build_tables(). Check core1.map (vectors,\n"
		       "  .bss range) against OCRAM word0 = 0x%08x.\n", pr->img_w0);
		return;
	}

	printf("  No CPU1 evidence at all (GO word %s, image %s). Either the\n"
	       "  loader never ran in this boot:\n"
	       "    core1_loader /boot/core1.bin && c1_peek\n"
	       "  or the image in OCRAM is not this build (%s).\n",
	       pr->go_word == 0u ? "0" : "unexpected",
	       decode_w0(pr->img_w0),
	       pr->img_crc_ok ? "CRC matches" : "CRC DIFFERS");
}

/* ---- actions ----------------------------------------------------------- */

static void act_sev(void)
{
	printf("\n-- DSB; SEV (wake a CPU1 parked in WFE)\n");
#if defined(__arm__)
	__asm__ volatile("dsb\n\tsev" ::: "memory");
#else
	__sync_synchronize();
#endif
}

static int act_go(void)
{
	void *go = map_phys(CORE1_GO_WORD_ADDR, 4, 1);

	if (!go) {
		printf("  !! cannot map the GO word\n");
		return -1;
	}
	printf("-- GO word 0x%08x <- 0x%08x\n", CORE1_GO_WORD_ADDR,
	       CORE1_GO_MAGIC);
	wr32(go, CORE1_GO_MAGIC);
	act_sev();
	return 0;
}

/*
 * CPU1's reset vector is DDR3 0x00000000. boot.cmd leaves an 8-byte absolute
 * jump there (ldr pc,[pc,#-4] ; .word CORE1_STUB_ADDR), and sysmgr.cpu1startaddr
 * is only consulted when the BootROM is at the reset exception address - which
 * it is not after Linux has run: the PL310 filter routes 0x0 to SDRAM (TRM 05
 * p.6-56, TRM 09 p.10-11/12). So the instruction CPU1 executes out of reset is
 * whatever DDR3[0x00] holds, and a long-running Linux can leave something else
 * there (observed: DDR3[4] = 0x00000004, CPU1 then ran off into 0x4).
 *
 * The first 16 KiB of RAM is not a live kernel structure: the arm zImage
 * decompresses to 0x8000 and swapper_pg_dir sits at 0x4000, so re-installing
 * these two words at release time is safe, idempotent and makes the reset path
 * independent of uptime. Read back to prove the store landed before releasing.
 */
static int ensure_cpu1_trampoline(void)
{
	const uint32_t code = 0xE51FF004u;      /* ldr pc, [pc, #-4] */
	void *p = map_phys(0x00000000u, 16, 1);
	uint32_t w0, w1;

	if (!p) {
		printf("  !! cannot map the CPU1 reset vector at 0x0\n");
		return -1;
	}
	w0 = rd32(p);
	w1 = rd32((const uint8_t *)p + 4);
	if (w0 == code && w1 == CORE1_STUB_ADDR) {
		printf("-- CPU1 reset vector 0x0: trampoline -> 0x%08x (intact)\n",
		       CORE1_STUB_ADDR);
		return 0;
	}

	printf("-- CPU1 reset vector 0x0: DDR3[0..7] = %08x %08x, not the "
	       "boot.cmd trampoline\n", w0, w1);
	printf("   reinstalling ldr pc,[pc,#-4] / 0x%08x (the 8-byte handoff "
	       "slot boot.cmd owns)\n", CORE1_STUB_ADDR);
	wr32(p, code);
	wr32((uint8_t *)p + 4, CORE1_STUB_ADDR);
	__sync_synchronize();
	if (rd32(p) != code || rd32((const uint8_t *)p + 4) != CORE1_STUB_ADDR) {
		printf("  !! trampoline read-back mismatch; refusing to reset CPU1\n");
		return -1;
	}
	return 0;
}

static int act_release(uint32_t start)
{
	void *sa = map_phys(SYS_CPU1STARTADDR, 4, 1);
	void *mr = map_phys(RST_MPUMODRST, 4, 1);
	struct timespec ts = { 0, 20 * 1000 * 1000 };

	if (!sa || !mr) {
		printf("  !! cannot map cpu1startaddr / mpumodrst\n");
		return -1;
	}
	if (ensure_cpu1_trampoline() != 0)
		return -1;

	printf("-- cpu1startaddr 0xFFD080C4 <- 0x%08x\n", start);
	wr32(sa, start);
	__sync_synchronize();

	printf("-- mpumodrst 0xFFD05010: assert CPU1 reset (bit 1)\n");
	wr32(mr, rd32(mr) | 0x2u);
	__sync_synchronize();
	nanosleep(&ts, NULL);

	printf("-- mpumodrst: release CPU1, GO word, DSB + SEV\n");
	wr32(mr, rd32(mr) & ~0x2u);
	__sync_synchronize();
	nanosleep(&ts, NULL);

	return act_go();
}

/* ---- main -------------------------------------------------------------- */

static void run(const char *tag)
{
	struct probe pr;

	memset(&pr, 0, sizeof(pr));
	if (tag)
		printf("\n==== %s ====\n", tag);
	dump_release_path(&pr);
	dump_ocram(&pr);
	dump_mmu(&pr);
	dump_gic();
	dump_shared(&pr);
	dump_csr(&pr);
	verdict(&pr);
}

int main(int argc, char **argv)
{
	int do_sev = 0, do_go = 0, do_release = 0, force = 0, i;
	uint32_t start = CORE1_STUB_ADDR;
	const char *dev;
	struct probe pre;
	void *o;

	for (i = 1; i < argc; i++) {
		if (!strcmp(argv[i], "--sev")) {
			do_sev = 1;
		} else if (!strcmp(argv[i], "--go")) {
			do_go = 1;
		} else if (!strcmp(argv[i], "--release")) {
			do_release = 1;
		} else if (!strcmp(argv[i], "--force")) {
			force = 1;
		} else if (!strcmp(argv[i], "--start") && i + 1 < argc) {
			start = (uint32_t)strtoul(argv[++i], NULL, 0);
		} else if (!strcmp(argv[i], "-h") || !strcmp(argv[i], "--help")) {
			printf("usage: %s [--sev] [--go] [--release [--start ADDR]]"
			       " [--force]\n", argv[0]);
			return 0;
		} else {
			fprintf(stderr, "unknown argument: %s\n", argv[i]);
			return 2;
		}
	}

	g_page = sysconf(_SC_PAGESIZE);
	if (g_page <= 0)
		g_page = 4096;

	dev = getenv("C1_PEEK_MEM") ? getenv("C1_PEEK_MEM") : "/dev/mem";
	g_mem = open(dev, O_RDWR | O_SYNC | O_CLOEXEC);
	if (g_mem < 0) {
		fprintf(stderr, "open %s: %s (need root)\n", dev,
			strerror(errno));
		return 1;
	}

	printf("c1_peek - Core 1 (CPU1) post-mortem, Cyclone V SE / DE0-Nano-SoC\n");
	printf("image %u B crc32 0x%08x, stub %u B crc32 0x%08x, page %ld\n",
	       IMG_LEN, IMG_CRC32, STUB_LEN, STUB_CRC32, g_page);

	run(NULL);

	if (!do_sev && !do_go && !do_release) {
		close(g_mem);
		return g_fail;
	}

	/* Gate every write on the OCRAM contents matching this build. */
	memset(&pre, 0, sizeof(pre));
	o = map_phys(OCRAM_BASE, OCRAM_SPAN, 0);
	if (o) {
		pre.img_crc = IMG_LEN ? crc32((const uint8_t *)o + OCRAM_IMAGE_OFF,
					      IMG_LEN) : 0u;
		pre.img_crc_ok = pre.img_crc == IMG_CRC32;
		pre.stub_crc = STUB_LEN ? crc32((const uint8_t *)o + OCRAM_STUB_OFF,
						STUB_LEN) : 0u;
		pre.stub_crc_ok = pre.stub_crc == STUB_CRC32;
	}
	if (!pre.img_crc_ok || !pre.stub_crc_ok) {
		printf("\n!! OCRAM does not hold this build: image crc 0x%08x "
		       "(want 0x%08x), stub crc 0x%08x (want 0x%08x)\n",
		       pre.img_crc, IMG_CRC32, pre.stub_crc, STUB_CRC32);
		if (!force) {
			printf("   refusing to poke CPU1; use --force to override\n");
			close(g_mem);
			return 1;
		}
	}

	if (do_sev)
		act_sev();
	if (do_go && act_go() != 0)
		g_fail = 1;
	if (do_release) {
		if (act_release(start) != 0) {
			g_fail = 1;
		} else {
			struct timespec ts = { 0, 250 * 1000 * 1000 };

			nanosleep(&ts, NULL);
			run("after release");
		}
	}

	close(g_mem);
	return g_fail;
}
