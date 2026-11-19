// SPDX-License-Identifier: GPL-2.0-only
/*
 * core1_loader.hpp - load a Core 1 image into OCRAM and release CPU1.
 *
 * The loader owns 0xFFFF0000-0xFFFFFBFF only. The stack (0xFFFFFC00), the GO
 * word (0xFFFFFCC0) and the immutable stub at 0xFFFFFE00 are separate: writing
 * the image must never touch them, and release() is the only function that
 * writes the GO word.
 *
 * The constants come from sw/core1/core1_boot.h so that the loader, the stub
 * and the linker script cannot drift apart.
 */
#ifndef CORE1_LOADER_HPP
#define CORE1_LOADER_HPP

#include <cstddef>
#include <cstdint>

namespace us {

constexpr std::size_t kCore1ImageMax = 0xFC00;	// 0xFFFF0000..0xFFFFFBFF
constexpr std::size_t kCore1GoOffset = 0xFCC0;	// 0xFFFFFCC0 - base
constexpr std::uint32_t kCore1GoMagic = 0x434F5245u;	// 'CORE'
constexpr std::size_t kCore1OcramSize = 0x10000;	// 64 KiB

/* Copy `len` bytes of `image` to the start of `ocram` and zero the rest of the
 * loader window. Returns false (and writes nothing) if the image is larger than
 * the window, so a stale core1.bin cannot silently become a partial image.
 * `ocram` points at 0xFFFF0000 and must cover kCore1OcramSize bytes. */
bool load_image(std::uint8_t *ocram, const std::uint8_t *image,
		std::size_t len);

/* DSB, then publish CORE1_GO_MAGIC at the GO word, then DSB; SEV. Must be
 * called after load_image() has returned. */
void release(std::uint8_t *ocram);

}	// namespace us

#endif	// CORE1_LOADER_HPP
