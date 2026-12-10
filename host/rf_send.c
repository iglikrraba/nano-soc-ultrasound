/* SPDX-License-Identifier: GPL-2.0-only
 *
 * rf_send - full-rate UDP RF source for the CPWC ingest bench.
 *
 * The Python probe emulator is correct but too slow for N_pw > 1: a 5-angle
 * frame is 1,595 `sendto()` calls per 78.65 ms slot, and CPython's per-datagram
 * cost caps the observed frame rate well below the fabric's 21.2 / 12.7 FPS.
 * This is the same wire format with no interpreter in the loop, so the
 * arm-gate sign-off can prove the fabric's throughput instead of the sender's.
 *
 * The format is `us::RfPktHdr` (sw/hps/app/udp_ingest.hpp), 32 bytes, network
 * order, followed by up to 1,440 bytes of the angle's little-endian int16
 * sample-major buffer.  Header field offsets are laid out by hand rather than
 * with a C struct so `-Wextra -Werror` cannot depend on packing luck, and
 * host/tests/test_rf_send.py parses the same bytes with host/probe.py.
 *
 * Input is a raw little-endian int16 file of shape (n_pw, n_ax, n_el), i.e.
 * exactly `check_ref.build_source(...).samples.astype('<i2').tobytes()`.
 * `--synthetic` generates the documented deterministic pattern instead, which
 * is what the offline test uses.  Both the board and this laptop are
 * little-endian; the wire header alone is network order.
 *
 *   ./rf_send --file carotid_npw5.int16 --npw 5 --host 192.168.10.2
 *   ./rf_send --synthetic --npw 1 --repeat 1 --dump /tmp/frame.bin
 *
 * SIGINT/SIGTERM stop the stream *between frames*, never mid-frame. The
 * fabric arms a whole frame, so a truncated one leaves it busy on that bank
 * and the next stream's ARM is refused as TORN (ADR-0004 §4). This matches
 * the Python `check_ref.RfSender`, which is frame-atomic for the same reason.
 *
 * Exit status: 0 clean, 2 usage/input, 1 runtime (socket/send).
 */

#define _POSIX_C_SOURCE 200809L

#include <arpa/inet.h>
#include <errno.h>
#include <netinet/in.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <time.h>
#include <unistd.h>

#define HDR_LEN 32u
#define DATA_MAX 1440u
#define DG_MAX (HDR_LEN + DATA_MAX)
#define FLAG_FRAME_END 0x0001u
#define FLAG_LAST_PKT 0x0002u
#define MAX_ANGLES 5

/* The synthetic pattern, duplicated in host/tests/test_rf_send.py. */
#define SYNTH_MUL 7u
#define SYNTH_ADD 13u

static volatile sig_atomic_t g_stop;

static void on_signal(int sig)
{
	(void)sig;
	g_stop = 1;
}

static uint64_t now_ns(void)
{
	struct timespec ts;

	clock_gettime(CLOCK_MONOTONIC, &ts);
	return (uint64_t)ts.tv_sec * 1000000000ull + (uint64_t)ts.tv_nsec;
}

/* A relative sleep that leaves the last ~1 ms to a spin, so the per-angle
 * deadline is not quantised to the scheduler tick. */
static void sleep_until(uint64_t deadline)
{
	for (;;) {
		uint64_t now = now_ns();
		uint64_t rem;

		if (now >= deadline)
			return;
		rem = deadline - now;
		if (rem > 1500000ull) {
			struct timespec ts;

			rem -= 1000000ull;
			ts.tv_sec = (time_t)(rem / 1000000000ull);
			ts.tv_nsec = (long)(rem % 1000000000ull);
			clock_nanosleep(CLOCK_MONOTONIC, 0, &ts, NULL);
		}
	}
}

static void put_u16(uint8_t *p, uint16_t v)
{
	p[0] = (uint8_t)(v >> 8);
	p[1] = (uint8_t)v;
}

static void put_u32(uint8_t *p, uint32_t v)
{
	p[0] = (uint8_t)(v >> 24);
	p[1] = (uint8_t)(v >> 16);
	p[2] = (uint8_t)(v >> 8);
	p[3] = (uint8_t)v;
}

static void put_hdr(uint8_t *p, uint32_t seq, uint8_t angle, uint8_t n_pw,
		    uint16_t index, uint16_t count, uint16_t len,
		    uint32_t offset, uint16_t n_ax, uint16_t n_el,
		    uint16_t flags)
{
	put_u32(p + 0, 0x55535246u);	/* 'USRF' */
	put_u16(p + 4, 1u);		/* kRfVersion */
	put_u16(p + 6, flags);
	put_u32(p + 8, seq);
	p[12] = angle;
	p[13] = n_pw;
	put_u16(p + 14, index);
	put_u16(p + 16, count);
	put_u16(p + 18, len);
	put_u32(p + 20, offset);
	put_u16(p + 24, n_ax);
	put_u16(p + 26, n_el);
	put_u32(p + 28, 0u);
}

static size_t packets_per_angle(size_t n_ax, size_t n_el)
{
	size_t bytes = n_ax * n_el * sizeof(int16_t);

	return (bytes + DATA_MAX - 1u) / DATA_MAX;
}

static int16_t *load_samples(const char *path, size_t count, int synthetic)
{
	int16_t *buf = malloc(count * sizeof(int16_t));

	if (!buf) {
		fprintf(stderr, "rf_send: out of memory (%zu samples)\n", count);
		return NULL;
	}
	if (synthetic) {
		for (size_t i = 0; i < count; i++)
			buf[i] = (int16_t)(uint16_t)((i * SYNTH_MUL + SYNTH_ADD) & 0xffffu);
		return buf;
	}
	{
		FILE *f = fopen(path, "rb");
		size_t got;

		if (!f) {
			fprintf(stderr, "rf_send: %s: %s\n", path, strerror(errno));
			free(buf);
			return NULL;
		}
		got = fread(buf, sizeof(int16_t), count, f);
		if (got != count || fgetc(f) != EOF) {
			fprintf(stderr,
				"rf_send: %s: expected exactly %zu int16 samples, got %zu\n",
				path, count, got);
			fclose(f);
			free(buf);
			return NULL;
		}
		fclose(f);
	}
	return buf;
}

/* Build one datagram for angle `a`, packet `k`. Returns its byte length. */
static size_t build_dg(uint8_t *dg, const uint8_t *angle_raw, size_t angle_bytes,
		       uint32_t seq, int a, int n_pw, uint16_t k, uint16_t count,
		       uint16_t n_ax, uint16_t n_el)
{
	size_t off = (size_t)k * DATA_MAX;
	size_t len = angle_bytes - off;
	uint16_t flags = 0;

	if (len > DATA_MAX)
		len = DATA_MAX;
	if (k == count - 1u)
		flags |= FLAG_LAST_PKT;
	if (a == n_pw - 1)
		flags |= FLAG_FRAME_END;
	put_hdr(dg, seq, (uint8_t)a, (uint8_t)n_pw, k, count, (uint16_t)len,
		(uint32_t)off, n_ax, n_el, flags);
	memcpy(dg + HDR_LEN, angle_raw + off, len);
	return HDR_LEN + len;
}

static int send_dg(int fd, const struct sockaddr_in *addr, const uint8_t *dg,
		   size_t len)
{
	for (int tries = 0; tries < 64; tries++) {
		ssize_t n = sendto(fd, dg, len, 0,
				   (const struct sockaddr *)addr, sizeof(*addr));

		if (n == (ssize_t)len)
			return 0;
		if (n < 0 && errno != ENOBUFS && errno != EAGAIN) {
			fprintf(stderr, "rf_send: sendto: %s\n", strerror(errno));
			return -1;
		}
		{
			struct timespec ts = { 0, 200000 };	/* 200 us */

			nanosleep(&ts, NULL);
		}
	}
	fprintf(stderr, "rf_send: sendto: socket buffer stayed full\n");
	return -1;
}

static int send_angle(int fd, const struct sockaddr_in *addr, const uint8_t *raw,
		      size_t angle_bytes, uint32_t seq, int a, int n_pw,
		      uint16_t count, uint16_t n_ax, uint16_t n_el,
		      unsigned long *sent)
{
	uint8_t dg[DG_MAX];

	for (uint16_t k = 0; k < count; k++) {
		size_t len = build_dg(dg, raw, angle_bytes, seq, a, n_pw, k,
				      count, n_ax, n_el);

		if (send_dg(fd, addr, dg, len) != 0)
			return -1;
		(*sent)++;
	}
	return 0;
}

static int dump_frame(const char *path, const int16_t *samples, int n_pw,
		      size_t angle_bytes, uint32_t seq, uint16_t count,
		      uint16_t n_ax, uint16_t n_el)
{
	uint8_t dg[DG_MAX];
	FILE *f = fopen(path, "wb");

	if (!f) {
		fprintf(stderr, "rf_send: %s: %s\n", path, strerror(errno));
		return -1;
	}
	for (int a = 0; a < n_pw; a++) {
		const uint8_t *raw = (const uint8_t *)samples + (size_t)a * angle_bytes;

		for (uint16_t k = 0; k < count; k++) {
			uint8_t lenbuf[4];
			size_t len = build_dg(dg, raw, angle_bytes, seq, a, n_pw,
					      k, count, n_ax, n_el);

			put_u32(lenbuf, (uint32_t)len);
			if (fwrite(lenbuf, 1, sizeof(lenbuf), f) != sizeof(lenbuf) ||
			    fwrite(dg, 1, len, f) != len) {
				fprintf(stderr, "rf_send: %s: write failed\n", path);
				fclose(f);
				return -1;
			}
		}
	}
	if (fclose(f) != 0) {
		fprintf(stderr, "rf_send: %s: %s\n", path, strerror(errno));
		return -1;
	}
	return 0;
}

static void usage(const char *argv0)
{
	fprintf(stderr,
		"usage: %s --npw {1,3,5} [--file RAW | --synthetic]\n"
		"          [--host ADDR] [--port N] [--nax N] [--nel N]\n"
		"          [--repeat N] [--seq0 N] [--angle-us N]\n"
		"          [--sndbuf BYTES] [--dump FILE] [--quiet]\n"
		"\n"
		"  --file      raw little-endian int16 (n_pw, n_ax, n_el) samples\n"
		"  --synthetic deterministic pattern, for tests\n"
		"  --repeat    0 = forever (default), N = N frames then exit\n"
		"  --dump      write one frame's datagrams to FILE and exit;\n"
		"              each record is u32 big-endian length + datagram\n",
		argv0);
}

int main(int argc, char **argv)
{
	const char *file = NULL;
	const char *host = "127.0.0.1";
	const char *dump = NULL;
	int synthetic = 0;
	int quiet = 0;
	int n_pw = 0;
	int nax = 1792;
	int nel = 128;
	int port = 5000;
	unsigned long repeat = 0;
	unsigned long seq0 = 1;
	unsigned long angle_us = 15730;
	unsigned long sndbuf = 4u << 20;
	struct sockaddr_in addr;
	int fd = -1;
	int16_t *samples = NULL;
	size_t n_samples;
	size_t angle_bytes;
	uint16_t count;
	uint64_t t0;
	unsigned long frames = 0;
	unsigned long sent = 0;

	for (int i = 1; i < argc; i++) {
		const char *a = argv[i];
		const char *v = (i + 1 < argc) ? argv[i + 1] : NULL;

		if (!strcmp(a, "--help") || !strcmp(a, "-h")) {
			usage(argv[0]);
			return 0;
		} else if (!strcmp(a, "--synthetic")) {
			synthetic = 1;
		} else if (!strcmp(a, "--quiet")) {
			quiet = 1;
		} else if (!strcmp(a, "--file") && v) {
			file = v;
			i++;
		} else if (!strcmp(a, "--host") && v) {
			host = v;
			i++;
		} else if (!strcmp(a, "--port") && v) {
			port = atoi(v);
			i++;
		} else if (!strcmp(a, "--npw") && v) {
			n_pw = atoi(v);
			i++;
		} else if (!strcmp(a, "--nax") && v) {
			nax = atoi(v);
			i++;
		} else if (!strcmp(a, "--nel") && v) {
			nel = atoi(v);
			i++;
		} else if (!strcmp(a, "--repeat") && v) {
			repeat = strtoul(v, NULL, 0);
			i++;
		} else if (!strcmp(a, "--seq0") && v) {
			seq0 = strtoul(v, NULL, 0);
			i++;
		} else if (!strcmp(a, "--angle-us") && v) {
			angle_us = strtoul(v, NULL, 0);
			i++;
		} else if (!strcmp(a, "--sndbuf") && v) {
			sndbuf = strtoul(v, NULL, 0);
			i++;
		} else if (!strcmp(a, "--dump") && v) {
			dump = v;
			i++;
		} else {
			fprintf(stderr, "rf_send: unknown or incomplete option %s\n", a);
			usage(argv[0]);
			return 2;
		}
	}

	if (n_pw != 1 && n_pw != 3 && n_pw != MAX_ANGLES) {
		fprintf(stderr, "rf_send: --npw must be 1, 3 or 5\n");
		return 2;
	}
	if (!synthetic && !file) {
		fprintf(stderr, "rf_send: one of --file or --synthetic is required\n");
		return 2;
	}
	if (synthetic && file) {
		fprintf(stderr, "rf_send: --file and --synthetic are exclusive\n");
		return 2;
	}
	if (nax < 1 || nel < 1 || (size_t)nax * (size_t)nel > (1u << 24)) {
		fprintf(stderr, "rf_send: implausible --nax/--nel\n");
		return 2;
	}
	if (port < 1 || port > 65535 || angle_us == 0 || seq0 > 0xfffffffful) {
		fprintf(stderr, "rf_send: bad --port/--angle-us/--seq0\n");
		return 2;
	}

	angle_bytes = (size_t)nax * (size_t)nel * sizeof(int16_t);
	{
		size_t n_pkt = packets_per_angle((size_t)nax, (size_t)nel);

		if (n_pkt == 0 || n_pkt > 65535u) {
			fprintf(stderr, "rf_send: datagram count %zu does not fit u16\n",
				n_pkt);
			return 2;
		}
		count = (uint16_t)n_pkt;
	}
	n_samples = (size_t)n_pw * (size_t)nax * (size_t)nel;
	samples = load_samples(file, n_samples, synthetic);
	if (!samples)
		return 2;

	if (dump) {
		int rc = dump_frame(dump, samples, n_pw, angle_bytes,
				    (uint32_t)seq0, count, (uint16_t)nax,
				    (uint16_t)nel);

		free(samples);
		return rc == 0 ? 0 : 1;
	}

	memset(&addr, 0, sizeof(addr));
	addr.sin_family = AF_INET;
	addr.sin_port = htons((uint16_t)port);
	if (inet_pton(AF_INET, host, &addr.sin_addr) != 1) {
		fprintf(stderr, "rf_send: bad --host %s\n", host);
		free(samples);
		return 2;
	}

	fd = socket(AF_INET, SOCK_DGRAM, 0);
	if (fd < 0) {
		fprintf(stderr, "rf_send: socket: %s\n", strerror(errno));
		free(samples);
		return 1;
	}
	if (setsockopt(fd, SOL_SOCKET, SO_SNDBUF, &sndbuf, sizeof(sndbuf)) != 0)
		fprintf(stderr, "rf_send: SO_SNDBUF: %s (continuing)\n",
			strerror(errno));

	signal(SIGINT, on_signal);
	signal(SIGTERM, on_signal);

	if (!quiet)
		fprintf(stderr,
			"rf_send: %s -> %s:%d, N_pw %d, %d x %d, %u datagrams/angle, "
			"%lu us/angle, %lu frames\n",
			synthetic ? "synthetic" : file, host, port, n_pw, nax, nel,
			count, angle_us, repeat);

	t0 = now_ns();
	while (!g_stop && (repeat == 0 || frames < repeat)) {
		uint32_t seq = (uint32_t)((seq0 + frames) & 0xfffffffful);

		/* g_stop is deliberately not checked in this loop: a frame the
		 * fabric has armed needs every angle. Truncating it leaves the
		 * fabric busy on that bank and the next stream's ARM is refused as
		 * TORN (ADR-0004 §4), which kills the daemon. */
		for (int a = 0; a < n_pw; a++) {
			uint64_t slot = (uint64_t)frames * (uint64_t)n_pw + (uint64_t)a;
			const uint8_t *raw = (const uint8_t *)samples +
					     (size_t)a * angle_bytes;

			sleep_until(t0 + slot * angle_us * 1000ull);
			if (send_angle(fd, &addr, raw, angle_bytes, seq, a, n_pw,
				       count, (uint16_t)nax, (uint16_t)nel,
				       &sent) != 0) {
				free(samples);
				close(fd);
				return 1;
			}
		}
		frames++;
	}

	if (!quiet)
		fprintf(stderr, "rf_send: sent %lu frames, %lu datagrams\n",
			frames, sent);
	free(samples);
	close(fd);
	return 0;
}
