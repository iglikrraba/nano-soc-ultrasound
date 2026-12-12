// SPDX-License-Identifier: GPL-2.0-only
/*
 * udp_ingest.cpp - MTU-1500 RF ingest implementation + a small standalone
 * receiver, so the same code can be exercised on a laptop and on the board.
 *
 *   ./udp_ingest --port 5000 [--frames 10] [--npw 5]
 *
 * The standalone main() is deliberately thin: all the logic lives in
 * UdpRfReceiver, which udp_ingest_test.cpp drives directly.
 */
#include "udp_ingest.hpp"

#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <pthread.h>
#include <sched.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/socket.h>
#include <time.h>
#include <unistd.h>

#include <algorithm>
#include <chrono>

/* Relative on purpose: host/tests/test_probe.py compiles this file with only
 * `-I sw/hps/app`, and the UAPI header lives in sw/include. Quoted includes
 * resolve next to this file first, so this is the portable spelling. */
#include "../../include/us_beamformer_uapi.h"

namespace us {

/* --------------------------------------------------------------------- */
/* Byte order                                                            */
/* --------------------------------------------------------------------- */
void rf_hdr_hton(RfPktHdr *h)
{
	h->magic = htonl(h->magic);
	h->version = htons(h->version);
	h->flags = htons(h->flags);
	h->frame_seq = htonl(h->frame_seq);
	h->pkt_index = htons(h->pkt_index);
	h->pkt_count = htons(h->pkt_count);
	h->payload_len = htons(h->payload_len);
	h->byte_offset = htonl(h->byte_offset);
	h->n_ax = htons(h->n_ax);
	h->n_el = htons(h->n_el);
	h->reserved = htonl(h->reserved);
}

void rf_hdr_ntoh(RfPktHdr *h)
{
	h->magic = ntohl(h->magic);
	h->version = ntohs(h->version);
	h->flags = ntohs(h->flags);
	h->frame_seq = ntohl(h->frame_seq);
	h->pkt_index = ntohs(h->pkt_index);
	h->pkt_count = ntohs(h->pkt_count);
	h->payload_len = ntohs(h->payload_len);
	h->byte_offset = ntohl(h->byte_offset);
	h->n_ax = ntohs(h->n_ax);
	h->n_el = ntohs(h->n_el);
	h->reserved = ntohl(h->reserved);
}

void make_test_pattern(uint32_t frame_seq, uint8_t angle, uint8_t *dst)
{
	/* A cheap hash over (frame, angle, sample, element). Any indexing or
	 * offset bug shows up as a mismatch, and it is reproducible across
	 * hosts and compilers. */
	int16_t *p = reinterpret_cast<int16_t *>(dst);

	for (int s = 0; s < kSamples; ++s) {
		for (int e = 0; e < kElements; ++e) {
			uint32_t v = static_cast<uint32_t>(s) * 2654435761u;
			v ^= static_cast<uint32_t>(e) * 40503u;
			v ^= static_cast<uint32_t>(angle) * 2246822519u;
			v ^= frame_seq * 3266489917u;
			v ^= v >> 15;
			p[s * kElements + e] = static_cast<int16_t>(v & 0xFFFFu);
		}
	}
}

int set_realtime_priority(int priority, std::string *err)
{
	if (priority <= 0)
		return 0;
	if (priority > sched_get_priority_max(SCHED_FIFO)) {
		if (err)
			*err = "SCHED_FIFO priority out of range";
		return 0;
	}

	struct sched_param sp;
	memset(&sp, 0, sizeof(sp));
	sp.sched_priority = priority;

	int rc = pthread_setschedparam(pthread_self(), SCHED_FIFO, &sp);
	if (rc == 0)
		return priority;

	/* Unprivileged bring-up is expected to fail here (no CAP_SYS_NICE).
	 * That is not fatal: drop back to SCHED_OTHER explicitly and say so,
	 * rather than silently keeping a stale inherited policy. */
	sp.sched_priority = 0;
	(void)pthread_setschedparam(pthread_self(), SCHED_OTHER, &sp);
	if (err)
		*err = std::string("SCHED_FIFO unavailable: ") + strerror(rc) +
		       "; running SCHED_OTHER";
	return 0;
}

/* --------------------------------------------------------------------- */
/* Receiver                                                             */
/* --------------------------------------------------------------------- */
UdpRfReceiver::UdpRfReceiver() = default;

UdpRfReceiver::~UdpRfReceiver() { close(); }

bool UdpRfReceiver::open(const Config &cfg, std::string *err)
{
	close();
	cfg_ = cfg;

	if (cfg_.batch < 1 || cfg_.batch > 256) {
		if (err)
			*err = "batch must be in 1..256";
		return false;
	}

	fd_ = ::socket(AF_INET, SOCK_DGRAM | SOCK_CLOEXEC, 0);
	if (fd_ < 0) {
		if (err)
			*err = std::string("socket: ") + strerror(errno);
		return false;
	}

	int one = 1;
	(void)setsockopt(fd_, SOL_SOCKET, SO_REUSEADDR, &one, sizeof(one));

	/*
	 * recvmmsg()'s own timeout only covers the messages *after* the first
	 * one: the first receive uses the socket's SO_RCVTIMEO, which is
	 * infinite by default. Without this, a receiver that passes a timeout
	 * still blocks forever when the probe stops sending, which is exactly
	 * the situation an ingest loop must survive.
	 */
	struct timeval rto;
	rto.tv_sec = cfg_.poll_timeout_ms / 1000;
	rto.tv_usec = (cfg_.poll_timeout_ms % 1000) * 1000;
	if (setsockopt(fd_, SOL_SOCKET, SO_RCVTIMEO, &rto, sizeof(rto)) != 0) {
		if (err)
			*err = std::string("SO_RCVTIMEO: ") + strerror(errno);
		close();
		return false;
	}

	int want = cfg_.rcvbuf;
	if (want > 0) {
		if (setsockopt(fd_, SOL_SOCKET, SO_RCVBUF, &want, sizeof(want)) !=
		    0) {
			/* Not fatal: the kernel cap is reported instead. */
		}
	}
	socklen_t sl = sizeof(rcvbuf_achieved_);
	if (getsockopt(fd_, SOL_SOCKET, SO_RCVBUF, &rcvbuf_achieved_, &sl) != 0)
		rcvbuf_achieved_ = 0;

	struct sockaddr_in sa;
	memset(&sa, 0, sizeof(sa));
	sa.sin_family = AF_INET;
	sa.sin_port = htons(cfg_.port);
	if (inet_pton(AF_INET, cfg_.bind_addr.c_str(), &sa.sin_addr) != 1) {
		if (err)
			*err = "bad bind address: " + cfg_.bind_addr;
		close();
		return false;
	}
	if (::bind(fd_, reinterpret_cast<struct sockaddr *>(&sa), sizeof(sa)) <
	    0) {
		if (err) {
			*err = std::string("bind ") + cfg_.bind_addr + ":" +
			       std::to_string(cfg_.port) + ": " + strerror(errno);
		}
		close();
		return false;
	}

	socklen_t alen = sizeof(sa);
	if (getsockname(fd_, reinterpret_cast<struct sockaddr *>(&sa), &alen) ==
	    0)
		port_ = ntohs(sa.sin_port);

	/* Preallocate everything on the hot path once. 2048 bytes per slot is
	 * more than an MTU-sized datagram, so an oversized packet is truncated
	 * by the kernel rather than overrunning a buffer - and the length check
	 * below rejects it. */
	const size_t per = 2048;
	rxbuf_.assign(static_cast<size_t>(cfg_.batch) * per, 0);
	iov_.resize(cfg_.batch);
	msgs_.resize(cfg_.batch);
	addrs_.resize(cfg_.batch);

	for (int i = 0; i < cfg_.batch; ++i) {
		iov_[i].iov_base = rxbuf_.data() + static_cast<size_t>(i) * per;
		iov_[i].iov_len = per;

		struct mmsghdr &m = msgs_[i];
		memset(&m, 0, sizeof(m));
		m.msg_hdr.msg_name = &addrs_[i];
		m.msg_hdr.msg_namelen = sizeof(addrs_[i]);
		m.msg_hdr.msg_iov = &iov_[i];
		m.msg_hdr.msg_iovlen = 1;
		m.msg_hdr.msg_control = nullptr;
		m.msg_hdr.msg_controllen = 0;
		m.msg_len = 0;
	}

	/* Start from a known-empty pair of staging buffers. */
	for (auto &f : frames_) {
		memset(&f, 0, sizeof(f));
		bind_slots(f, 0);
	}
	active_ = 0;
	have_frame_ = false;
	stats_ = Stats{};
	return true;
}

void UdpRfReceiver::attach_arena(uint8_t *rf_a, uint8_t *rf_b)
{
	if (!rf_a || !rf_b) {
		arena_ = nullptr;
		arena_bank_[0] = arena_bank_[1] = nullptr;
	} else {
		arena_ = rf_a;
		arena_bank_[0] = rf_a;
		arena_bank_[1] = rf_b;
	}
	for (auto &f : frames_)
		bind_slots(f, f.frame_seq);
}

void UdpRfReceiver::bind_slots(RfFrame &f, uint32_t frame_seq)
{
	uint8_t *bank = arena_ ? arena_bank_[frame_seq & 1u] : nullptr;

	for (int a = 0; a < kMaxAngles; ++a) {
		if (bank)
			f.slot[a].data = reinterpret_cast<int16_t *>(
				bank + static_cast<size_t>(a) * kRfBytesPerAngle);
		else
			f.slot[a].data = &f.storage[a][0][0];
	}
}

void UdpRfReceiver::close()
{
	if (fd_ >= 0) {
		::close(fd_);
		fd_ = -1;
	}
}

void UdpRfReceiver::reset_stats()
{
	stats_ = Stats{};
}

static uint64_t mono_ms()
{
	struct timespec ts;

	clock_gettime(CLOCK_MONOTONIC, &ts);
	return static_cast<uint64_t>(ts.tv_sec) * 1000u +
	       static_cast<uint64_t>(ts.tv_nsec) / 1000000u;
}

RfAngleSlot *UdpRfReceiver::slot_for(uint32_t frame_seq, uint8_t angle,
				     uint8_t n_pw, uint32_t *last_frame_seq)
{
	RfFrame *cur;

	if (!have_frame_)
		start_frame(frame_seq, n_pw);

	cur = &frames_[active_];

	/* Serial-number arithmetic: a uint32 frame counter wraps at UINT32_MAX,
	 * so a plain `>` reads the next frame after a wrap as a stale one. The
	 * signed difference is the distance forward when it is positive and
	 * within 2^31, which is the usual TCP-style comparison. */
	const int32_t delta = static_cast<int32_t>(frame_seq - cur->frame_seq);

	if (delta == 0) {
		/* Same frame. Once published, anything further for it is late. */
		if (cur->published) {
			stats_.late_packets++;
			*last_frame_seq = cur->frame_seq;
			return nullptr;
		}
	} else if (delta == 1) {
		/* This frame is over, complete or not: publish it and start the
		 * next one in the *other* buffer, so the callback still sees the
		 * finished frame while we fill the new one. */
		finish_frame(cur->angles_done == cur->n_pw && cur->n_pw != 0);
		start_frame(frame_seq, n_pw);
		cur = &frames_[active_];
	} else if (delta > 1) {
		/* Sequence jump: count the frames that nobody delivered. */
		stats_.frames_dropped += static_cast<uint32_t>(delta - 1);
		finish_frame(false);
		start_frame(frame_seq, n_pw);
		cur = &frames_[active_];
	} else {
		/* A frame_seq below the current one. Normally stale packets from
		 * the previous frame, but it is also what a restarted sender
		 * looks like (a new run starts again at seq 1). Dropping that
		 * burst as "late" leaves the fabric re-beamforming the previous
		 * run's DDR while Core 0 exports it with a valid CRC - a
		 * perfectly plausible image of the wrong data. */
		const int32_t backjump =
			-static_cast<int32_t>(cfg_.restart_backjump);
		const bool idle =
			(now_ms_ - last_rx_ms_) >
			static_cast<uint64_t>(cfg_.restart_idle_ms);

		if (idle || delta <= backjump) {
			stats_.stream_restarts++;
			finish_frame(false);
			start_frame(frame_seq, n_pw);
			cur = &frames_[active_];
		} else {
			stats_.late_packets++;
			*last_frame_seq = cur->frame_seq;
			return nullptr;
		}
	}

	if (angle >= kMaxAngles || angle >= cur->n_pw || angle >= n_pw) {
		stats_.bad++;
		*last_frame_seq = cur->frame_seq;
		return nullptr;
	}

	*last_frame_seq = cur->frame_seq;
	return &cur->slot[angle];
}

/* Reset *metadata only*: zeroing the 448 KiB of RF per angle per frame would
 * be 2.19 MB of memset per frame (28 MB/s at 12.7 FPS) for no benefit, since
 * every slot is fully overwritten by a complete angle and a partial one is
 * flagged instead of used. */
void UdpRfReceiver::start_frame(uint32_t frame_seq, uint8_t n_pw)
{
	RfFrame &nxt = frames_[1 - active_];
	int a;

	nxt.frame_seq = frame_seq;
	nxt.n_pw = (n_pw == 1u || n_pw == 3u || n_pw == 5u) ? n_pw : kMaxAngles;
	nxt.angles_done = 0;
	nxt.published = false;

	for (a = 0; a < kMaxAngles; ++a) {
		RfAngleSlot &s = nxt.slot[a];

		memset(s.rx_mask, 0, sizeof(s.rx_mask));
		s.received = 0;
		s.payload_bytes = 0;
		s.missing = 0;
		s.next_expected = 0;
		s.complete = false;
	}

	bind_slots(nxt, frame_seq);

	active_ = 1 - active_;
	have_frame_ = true;
}

void UdpRfReceiver::finish_frame(bool complete)
{
	RfFrame &cur = frames_[active_];
	uint32_t a;

	if (!have_frame_ || cur.published)
		return;

	cur.published = true;

	for (a = 0; a < cur.n_pw && a < kMaxAngles; ++a) {
		RfAngleSlot &s = cur.slot[a];

		if (s.complete) {
			s.missing = 0;
		} else {
			s.missing = static_cast<uint32_t>(kPktPerAngle) - s.received;
			stats_.angles_incomplete++;
		}
	}

	if (complete) {
		stats_.frames_complete++;
	} else {
		stats_.frames_incomplete++;
	}

	if (cb_) {
		/* Valid for the duration of the call only: the buffer is reused
		 * for the frame after next. */
		cb_(cur);
	}
}

bool UdpRfReceiver::handle_datagram(const uint8_t *buf, size_t len)
{
	RfPktHdr h;

	if (len < kRfHdrLen) {
		stats_.bad++;
		return false;
	}
	memcpy(&h, buf, sizeof(h));
	rf_hdr_ntoh(&h);

	if (h.magic != kRfMagic || h.version != kRfVersion) {
		stats_.bad++;
		return false;
	}
	if (h.payload_len == 0 || h.payload_len > kRfDataMax ||
	    len < kRfHdrLen + static_cast<size_t>(h.payload_len)) {
		stats_.bad++;
		return false;
	}
	if (h.n_ax != kSamples || h.n_el != kElements) {
		stats_.bad++;
		return false;
	}
	if (h.pkt_count != kPktPerAngle || h.pkt_index >= h.pkt_count) {
		stats_.bad++;
		return false;
	}
	/* The index is a coverage claim only if it also names the bytes: the
	 * wire format fixes chunk i at i * kRfDataMax, with the last chunk
	 * short. A pkt_index mask over unchecked offsets is not coverage. */
	const size_t want_offset = static_cast<size_t>(h.pkt_index) * kRfDataMax;
	const size_t want_len =
		(want_offset >= kRfBytesPerAngle) ?
			0 :
			std::min(kRfDataMax, kRfBytesPerAngle - want_offset);
	if (h.byte_offset != want_offset || h.payload_len != want_len ||
	    h.byte_offset % 2u != 0u ||
	    h.byte_offset + h.payload_len > kRfBytesPerAngle) {
		stats_.bad++;
		return false;
	}
	if (h.n_pw != 1 && h.n_pw != 3 && h.n_pw != 5) {
		stats_.bad++;
		return false;
	}

	uint32_t last_frame = 0;
	RfAngleSlot *slot = slot_for(h.frame_seq, h.angle, h.n_pw, &last_frame);
	if (!slot) {
		return false;
	}

	const uint32_t word = h.pkt_index / 64u;
	const uint64_t bit = 1ull << (h.pkt_index % 64u);
	if ((slot->rx_mask[word] & bit) != 0u) {
		stats_.duplicate++;
		return false;
	}
	slot->rx_mask[word] |= bit;

	/* Sequence analysis on the delivered stream, independent of placement:
	 * a forward gap here is what a switch or a drop looks like at the
	 * receiver, and a regression is reordering. */
	if (h.pkt_index == slot->next_expected) {
		slot->next_expected = static_cast<uint16_t>(h.pkt_index + 1u);
	} else if (h.pkt_index > slot->next_expected) {
		stats_.seq_gaps++;
		slot->next_expected = static_cast<uint16_t>(h.pkt_index + 1u);
	} else {
		stats_.out_of_order++;
	}

	/* Straight into the final slot: sample-major wire order, no transpose.
	 * The header offset is a byte offset into the (1792, 128) int16 image. */
	memcpy(reinterpret_cast<uint8_t *>(slot->data) + h.byte_offset,
	       buf + kRfHdrLen, h.payload_len);
	slot->payload_bytes += h.payload_len;
	stats_.payload_bytes += h.payload_len;

	slot->received++;
	stats_.packets++;

	/* Both conditions are enforced by validation, but keeping the byte
	 * total here makes the completeness rule independent of how pkt_count
	 * was derived: an angle is complete when every byte landed, not when
	 * 319 indices were named. */
	if (slot->received == kPktPerAngle &&
	    slot->payload_bytes == kRfBytesPerAngle) {
		slot->complete = true;
		slot->missing = 0;
		stats_.angles_complete++;
		frames_[active_].angles_done++;

		/* Publish as soon as the last angle lands: the final frame of a
		 * stream may never be followed by another one, so waiting for the
		 * next frame_seq would strand it. */
		if (frames_[active_].angles_done == frames_[active_].n_pw)
			finish_frame(true);
	}
	return true;
}

int UdpRfReceiver::poll_once(int timeout_ms)
{
	struct timespec tv;
	int flags = MSG_WAITFORONE;

	if (timeout_ms < 0)
		timeout_ms = cfg_.poll_timeout_ms;
	if (timeout_ms == 0) {
		/* Non-blocking drain: return immediately when the queue is
		 * empty instead of waiting out the socket timeout. */
		tv.tv_sec = 0;
		tv.tv_nsec = 0;
		flags |= MSG_DONTWAIT;
	} else {
		tv.tv_sec = timeout_ms / 1000;
		tv.tv_nsec = (timeout_ms % 1000) * 1000000L;
	}

	now_ms_ = mono_ms();

	int n = ::recvmmsg(fd_, msgs_.data(), static_cast<unsigned>(cfg_.batch),
			   flags, &tv);
	if (n < 0) {
		last_batch_rx_ = 0;
		if (errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR)
			return 0;
		return -1;
	}

	last_batch_rx_ = n;
	int accepted = 0;
	for (int i = 0; i < n; ++i) {
		if (handle_datagram(
			    static_cast<const uint8_t *>(iov_[i].iov_base),
			    msgs_[i].msg_len))
			accepted++;
	}
	/* Only accepted datagrams prove the stream is alive. A batch whose
	 * every datagram was rejected (late, duplicate, malformed) must not
	 * refresh the idle timer: a short run followed by a restart would
	 * otherwise stay "active" for another restart_idle_ms and the restart
	 * would be dropped as stale, leaving the fabric on the old DDR. */
	if (accepted > 0)
		last_rx_ms_ = now_ms_;
	return accepted;
}

int UdpRfReceiver::drain(int max_batches)
{
	int total = 0;

	for (int i = 0; i < max_batches; i++) {
		int n = poll_once(0);

		if (n < 0)
			return -1;
		/* poll_once() returns the number *accepted*, which is 0 when a
		 * full batch was received but every datagram was rejected
		 * (malformed header, duplicate, late). Stopping there leaves
		 * the socket unread while the sender keeps writing, so drain
		 * to EAGAIN: only a batch that received nothing ends it. */
		if (last_batch_rx_ == 0)
			break;
		total += n;
	}
	return total;
}

}  // namespace us

/* --------------------------------------------------------------------- */
/* Standalone receiver                                                   */
/* --------------------------------------------------------------------- */
#ifndef US_UDP_INGEST_NO_MAIN
int main(int argc, char **argv)
{
	us::UdpRfReceiver::Config cfg;
	int frames_wanted = 0;
	bool quiet = false;
	bool use_arena = false;

	for (int i = 1; i < argc; ++i) {
		std::string a = argv[i];
		auto next = [&](const char *what) -> const char * {
			if (i + 1 >= argc) {
				fprintf(stderr, "%s needs a value\n", what);
				exit(2);
			}
			return argv[++i];
		};
		if (a == "--port")
			cfg.port = static_cast<uint16_t>(atoi(next("--port")));
		else if (a == "--bind")
			cfg.bind_addr = next("--bind");
		else if (a == "--frames")
			frames_wanted = atoi(next("--frames"));
		else if (a == "--batch")
			cfg.batch = atoi(next("--batch"));
		else if (a == "--prio")
			cfg.realtime_priority = atoi(next("--prio"));
		else if (a == "--arena")
			use_arena = true;
		else if (a == "--quiet")
			quiet = true;
		else if (a == "--help" || a == "-h") {
			printf("usage: %s [--port N] [--bind ADDR] [--frames N] "
			       "[--batch N] [--prio N] [--arena] [--quiet]\n",
			       argv[0]);
			return 0;
		} else {
			fprintf(stderr, "unknown option: %s\n", a.c_str());
			return 2;
		}
	}

	std::string err;
	us::UdpRfReceiver rx;
	if (!rx.open(cfg, &err)) {
		fprintf(stderr, "open failed: %s\n", err.c_str());
		return 1;
	}

	/* SCHED_FIFO is best-effort: on the target the app runs as root, on a
	 * laptop it does not, and an unprivileged bring-up must still receive
	 * frames. */
	err.clear();
	int prio = us::set_realtime_priority(cfg.realtime_priority, &err);
	if (!quiet) {
		if (prio)
			printf("SCHED_FIFO priority %d\n", prio);
		else if (!err.empty())
			printf("%s\n", err.c_str());
	}

	if (rx.rcvbuf_achieved() < us::kRcvbufFloor) {
		fprintf(stderr,
			"WARNING: SO_RCVBUF %d B < %d B floor; raise "
			"net.core.rmem_max (see sw/hps/app/setup_rt_ingest.sh)\n",
			rx.rcvbuf_achieved(), us::kRcvbufFloor);
	}

	/* Direct arena: datagrams land in RF_A/RF_B itself, so the callback
	 * hands the fabric the bank it will read without a second copy. */
	uint8_t *rf_a = nullptr;
	uint8_t *rf_b = nullptr;
	if (use_arena) {
		int dev = open("/dev/us_beamformer", O_RDWR | O_CLOEXEC);
		if (dev < 0) {
			fprintf(stderr, "open /dev/us_beamformer: %s\n",
				strerror(errno));
			return 1;
		}
		const size_t len =
			static_cast<size_t>(us::kRfBytesPerAngle) * us::kMaxAngles;
		rf_a = static_cast<uint8_t *>(mmap(nullptr, len,
				PROT_READ | PROT_WRITE, MAP_SHARED, dev,
				US_MMAP_RF_A));
		rf_b = static_cast<uint8_t *>(mmap(nullptr, len,
				PROT_READ | PROT_WRITE, MAP_SHARED, dev,
				US_MMAP_RF_B));
		close(dev);
		if (rf_a == MAP_FAILED || rf_b == MAP_FAILED) {
			fprintf(stderr, "mmap RF banks: %s\n", strerror(errno));
			return 1;
		}
		rx.attach_arena(rf_a, rf_b);
		if (!quiet)
			printf("direct RF arena: A=%p B=%p, %zu B/bank\n",
			       static_cast<void *>(rf_a),
			       static_cast<void *>(rf_b), len);
	}

	if (!quiet) {
		printf("listening on %s:%u, batch %d, SO_RCVBUF %d bytes\n",
		       cfg.bind_addr.c_str(), rx.port(), cfg.batch,
		       rx.rcvbuf_achieved());
		printf("expect %zu datagrams per angle, %d angles max\n",
		       us::kPktPerAngle, us::kMaxAngles);
	}

	uint64_t last_report = 0;
	auto t0 = std::chrono::steady_clock::now();

	while (frames_wanted == 0 ||
	       static_cast<int>(rx.stats().frames_complete) < frames_wanted) {
		int n = rx.poll_once();

		if (n < 0) {
			fprintf(stderr, "recvmmsg: %s\n", strerror(errno));
			return 1;
		}
		if (quiet)
			continue;

		const auto &s = rx.stats();
		if (s.packets - last_report >= 1000) {
			last_report = s.packets;
			auto dt = std::chrono::duration<double>(
				std::chrono::steady_clock::now() - t0);
			printf("pkts %llu  bytes %llu  frames %llu  bad %llu  "
			       "gap %llu  dup %llu  ooo %llu  "
			       "%.0f pkt/s\n",
			       (unsigned long long)s.packets,
			       (unsigned long long)s.payload_bytes,
			       (unsigned long long)s.frames_complete,
			       (unsigned long long)s.bad,
			       (unsigned long long)s.seq_gaps,
			       (unsigned long long)s.duplicate,
			       (unsigned long long)s.out_of_order,
			       s.packets / dt.count());
		}
	}

	const auto &s = rx.stats();
	printf("done: %llu packets, %llu frames complete, %llu incomplete, "
	       "%llu angles incomplete, %llu bad, %llu gaps\n",
	       (unsigned long long)s.packets,
	       (unsigned long long)s.frames_complete,
	       (unsigned long long)s.frames_incomplete,
	       (unsigned long long)s.angles_incomplete,
	       (unsigned long long)s.bad, (unsigned long long)s.seq_gaps);
	return s.frames_complete > 0 ? 0 : 1;
}
#endif	// US_UDP_INGEST_NO_MAIN
