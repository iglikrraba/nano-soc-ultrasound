// SPDX-License-Identifier: GPL-2.0-only
/*
 * core1_load_test.cpp - host test for the Core 1 image loader.
 *
 * OCRAM is modelled as a 64 KiB heap buffer. The properties that matter:
 *   - only 0x0000-0xFBFF is written by load_image();
 *   - a too-large image is rejected without touching the buffer;
 *   - release() is the only writer of the GO word, and it writes the magic;
 *   - stack, GO word and the 0xFFFFFE00 stub never overlap the image window.
 */
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>

#include "core1_boot.h"
#include "core1_loader.hpp"

static int failures;

#define CHECK(cond)								\
	do {									\
		if (!(cond)) {							\
			std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
			failures++;						\
		}								\
	} while (0)

static_assert(us::kCore1ImageMax == CORE1_IMAGE_MAX,
	      "loader window and core1_boot.h disagree");
static_assert(us::kCore1GoOffset ==
		      CORE1_GO_WORD_ADDR - CORE1_IMAGE_ADDR,
	      "GO word and core1_boot.h disagree");
static_assert(us::kCore1GoMagic == CORE1_GO_MAGIC,
	      "GO magic and core1_boot.h disagree");
static_assert(us::kCore1GoOffset + sizeof(std::uint32_t) <=
		      CORE1_STUB_ADDR - CORE1_IMAGE_ADDR,
	      "GO word would run into the stub");
static_assert(CORE1_IMAGE_ADDR + us::kCore1ImageMax == 0xFFFFFC00u,
	      "image window must stop at __stack_top");
static_assert((std::uint64_t)CORE1_STUB_ADDR + CORE1_STUB_SIZE ==
		      (std::uint64_t)1 << 32,
	      "stub must end exactly at the top of OCRAM");

int main()
{
	std::vector<std::uint8_t> ocram(us::kCore1OcramSize, 0x5A);
	std::vector<std::uint8_t> image(us::kCore1ImageMax);
	std::vector<std::uint8_t> before;

	for (std::size_t i = 0; i < image.size(); i++)
		image[i] = static_cast<std::uint8_t>(i * 7u + 3u);

	/* A full-window image is legal and must fill exactly the image window. */
	CHECK(us::load_image(ocram.data(), image.data(), image.size()));
	CHECK(std::memcmp(ocram.data(), image.data(), image.size()) == 0);

	/* Nothing above the window may be touched. */
	for (std::size_t i = us::kCore1ImageMax; i < ocram.size(); i++)
		CHECK(ocram[i] == 0x5A);

	/* Too large: rejected, and the buffer is left exactly as it was. */
	before = ocram;
	{
		std::vector<std::uint8_t> big(us::kCore1ImageMax + 1, 0xA5);

		CHECK(!us::load_image(ocram.data(), big.data(), big.size()));
		CHECK(std::memcmp(ocram.data(), before.data(), ocram.size()) == 0);
	}

	/* A short image zero-fills the rest of .bss, not the stack. */
	std::vector<std::uint8_t> small(64, 0xC3);

	CHECK(us::load_image(ocram.data(), small.data(), small.size()));
	CHECK(std::memcmp(ocram.data(), small.data(), small.size()) == 0);
	for (std::size_t i = small.size(); i < us::kCore1ImageMax; i++)
		CHECK(ocram[i] == 0x00);
	for (std::size_t i = us::kCore1ImageMax; i < ocram.size(); i++)
		CHECK(ocram[i] == 0x5A);

	/* release() publishes GO and nothing else. */
	us::release(ocram.data());
	CHECK(ocram[us::kCore1GoOffset + 0] == (CORE1_GO_MAGIC & 0xFFu));
	CHECK(ocram[us::kCore1GoOffset + 1] == ((CORE1_GO_MAGIC >> 8) & 0xFFu));
	CHECK(ocram[us::kCore1GoOffset + 2] == ((CORE1_GO_MAGIC >> 16) & 0xFFu));
	CHECK(ocram[us::kCore1GoOffset + 3] == ((CORE1_GO_MAGIC >> 24) & 0xFFu));
	CHECK(ocram[us::kCore1GoOffset - 1] == 0x5A);
	CHECK(ocram[us::kCore1GoOffset + 4] == 0x5A);

	if (failures) {
		std::printf("FAIL core1_loader: %d case(s)\n", failures);
		return 1;
	}
	std::printf("PASS core1_loader: window, size rejection, GO word, stub separation\n");
	return 0;
}
