// SPDX-License-Identifier: GPL-2.0-only
/*
 * core1_loader.cpp - see core1_loader.hpp.
 *
 * Builds two ways:
 *   - default: the `core1_load <image.bin>` helper, which maps OCRAM through
 *     /dev/mem and releases CPU1.
 *   - -DUS_CORE1_LOADER_NO_MAIN: the implementation only, for the host test.
 */
#include "core1_loader.hpp"

#include <atomic>
#include <cstdio>
#include <cstring>

#if !defined(US_CORE1_LOADER_NO_MAIN)
#include <fcntl.h>
#include <sys/mman.h>
#include <unistd.h>

#include <cerrno>
#include <vector>

#include "core1_boot.h"
#endif

namespace us {

static void dsb(void)
{
#if defined(__arm__)
	__asm__ volatile("dsb" ::: "memory");
#else
	std::atomic_thread_fence(std::memory_order_seq_cst);
#endif
}

bool load_image(std::uint8_t *ocram, const std::uint8_t *image, std::size_t len)
{
	if (len > kCore1ImageMax)
		return false;

	/* Zero the whole loader window first: .bss is not part of core1.bin, and a
	 * leftover from a previous image would otherwise be live data. */
	std::memset(ocram, 0, kCore1ImageMax);
	if (len != 0)
		std::memcpy(ocram, image, len);

	/* Make the image visible before the caller publishes the GO word. */
	dsb();
	return true;
}

void release(std::uint8_t *ocram)
{
	/* The store and the fence are one sequence: GO must not become visible
	 * before the image writes, and SEV must not fire before GO is visible. */
	dsb();
	*reinterpret_cast<volatile std::uint32_t *>(ocram + kCore1GoOffset) =
		kCore1GoMagic;
#if defined(__arm__)
	__asm__ volatile("dsb\n\tsev" ::: "memory");
#else
	std::atomic_thread_fence(std::memory_order_seq_cst);
#endif
}

}	// namespace us

#if !defined(US_CORE1_LOADER_NO_MAIN)
int main(int argc, char **argv)
{
	if (argc != 2) {
		std::fprintf(stderr, "usage: %s <core1.bin>\n", argv[0]);
		return 2;
	}

	FILE *f = std::fopen(argv[1], "rb");
	if (!f) {
		std::fprintf(stderr, "open %s: %s\n", argv[1], std::strerror(errno));
		return 1;
	}
	std::vector<std::uint8_t> image(us::kCore1ImageMax + 1);
	std::size_t len = std::fread(image.data(), 1, image.size(), f);
	bool read_error = std::ferror(f) != 0;
	std::fclose(f);
	if (read_error || len > us::kCore1ImageMax) {
		std::fprintf(stderr, "%s is larger than the 0x%zx-byte OCRAM window\n",
			     argv[1], us::kCore1ImageMax);
		return 1;
	}

	int fd = open("/dev/mem", O_RDWR | O_SYNC);
	if (fd < 0) {
		std::fprintf(stderr, "open /dev/mem: %s\n", std::strerror(errno));
		return 1;
	}
	void *map = mmap(nullptr, us::kCore1OcramSize, PROT_READ | PROT_WRITE,
			 MAP_SHARED, fd, CORE1_IMAGE_ADDR);
	close(fd);
	if (map == MAP_FAILED) {
		std::fprintf(stderr, "mmap OCRAM: %s\n", std::strerror(errno));
		return 1;
	}

	auto *ocram = static_cast<std::uint8_t *>(map);
	if (!us::load_image(ocram, image.data(), len)) {
		std::fprintf(stderr, "image does not fit the loader window\n");
		munmap(map, us::kCore1OcramSize);
		return 1;
	}
	us::release(ocram);

	std::printf("loaded %zu B at 0x%08x, GO at 0x%08x, SEV sent\n", len,
		    CORE1_IMAGE_ADDR, CORE1_GO_WORD_ADDR);
	munmap(map, us::kCore1OcramSize);
	return 0;
}
#endif
