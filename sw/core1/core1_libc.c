/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * core1_libc.c - the string primitives a -nostdlib Core 1 image needs.
 *
 * Core 1 links with -nostdlib on purpose: newlib would add a syscall layer for
 * an image that has no OS underneath it, and 64 KiB of OCRAM leaves no room for
 * a general-purpose libc. GCC and FreeRTOS still emit calls to memset/memcpy
 * (queue.c, tasks.c, struct initialisation), so those symbols have to exist
 * somewhere. libgcc's division helpers come from -lgcc in the link; this file
 * supplies the four memory primitives.
 *
 * Built with -fno-builtin (see the Makefile): otherwise GCC is entitled to
 * recognise the loops below and replace them with a call to themselves.
 *
 * memcpy() is not memmove(): the C contract only requires memmove() to handle
 * overlap, and FreeRTOS never overlaps a copy, so the fast path stays simple.
 */
#include <stddef.h>
#include <stdint.h>

typedef uint32_t word_t;

#define WORD_BYTES sizeof(word_t)

void *memset(void *dst, int c, size_t n)
{
	unsigned char *d = (unsigned char *)dst;
	unsigned char b = (unsigned char)c;

	/* Align first, then fill a word at a time. */
	while (n != 0u && ((uintptr_t)d & (WORD_BYTES - 1u)) != 0u) {
		*d++ = b;
		--n;
	}

	if (n >= WORD_BYTES) {
		word_t w = (word_t)b;

		w |= w << 8;
		w |= w << 16;

		word_t *dw = (word_t *)d;
		size_t words = n / WORD_BYTES;

		while (words-- != 0u)
			*dw++ = w;

		d = (unsigned char *)dw;
		n &= WORD_BYTES - 1u;
	}

	while (n-- != 0u)
		*d++ = b;

	return dst;
}

void *memcpy(void *dst, const void *src, size_t n)
{
	unsigned char *d = (unsigned char *)dst;
	const unsigned char *s = (const unsigned char *)src;

	/* Byte-wise until both sides agree on word alignment. */
	while (n != 0u && (((uintptr_t)d | (uintptr_t)s) & (WORD_BYTES - 1u)) !=
				  0u) {
		*d++ = *s++;
		--n;
	}

	if (n >= WORD_BYTES) {
		word_t *dw = (word_t *)d;
		const word_t *sw = (const word_t *)s;
		size_t words = n / WORD_BYTES;

		while (words-- != 0u)
			*dw++ = *sw++;

		d = (unsigned char *)dw;
		s = (const unsigned char *)sw;
		n &= WORD_BYTES - 1u;
	}

	while (n-- != 0u)
		*d++ = *s++;

	return dst;
}

void *memmove(void *dst, const void *src, size_t n)
{
	unsigned char *d = (unsigned char *)dst;
	const unsigned char *s = (const unsigned char *)src;
	uintptr_t da = (uintptr_t)dst;
	uintptr_t sa = (uintptr_t)src;

	if (da == sa || n == 0u)
		return dst;

	/* Forward copy is safe unless the ranges overlap with dst above src. */
	if (da < sa || da >= sa + n)
		return memcpy(dst, src, n);

	s += n;
	d += n;
	while (n-- != 0u)
		*--d = *--s;

	return dst;
}

int memcmp(const void *a, const void *b, size_t n)
{
	const unsigned char *pa = (const unsigned char *)a;
	const unsigned char *pb = (const unsigned char *)b;

	while (n-- != 0u) {
		if (*pa != *pb)
			return (int)*pa - (int)*pb;
		++pa;
		++pb;
	}

	return 0;
}
