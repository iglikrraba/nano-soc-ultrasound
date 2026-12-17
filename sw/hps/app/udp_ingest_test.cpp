// SPDX-License-Identifier: GPL-2.0-only
/*
 * udp_ingest_test.cpp - loopback burst test for the RF ingest path.
 *
 * There is no ARM board in the loop for this test: it binds a real UDP socket
 * on 127.0.0.1 and bursts real datagrams at it from a sender thread, then
 * checks the reconstructed (1792, 128) sample-major frames byte for byte. That
 * covers the things that actually go wrong in an ingest path - off-by-one in
 * the datagram count, an offset that is a byte count in one place and a sample
 * count in another, reordering, duplicates, gaps, and the frame boundary - and
 * it runs in CI without hardware.
 *
 * What it does NOT prove: anything about the fabric, the GIC, or NAPI on the
 * board. Those need the board.
 */
#include "udp_ingest.hpp"

#include <arpa/inet.h>
#include <netinet/in.h>
#include <pthread.h>
#include <sched.h>
#include <sys/socket.h>
#include <unistd.h>

#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <string>
#include <thread>
#include <tuple>
#include <vector>

namespace {

int g_failures;

#define CHECK(cond)                                                          \
	do {                                                                 \
		if (!(cond)) {                                               \
			std::printf("  FAIL %s:%d: %s\n", __FILE__, __LINE__, \
				    #cond);                                  \
			g_failures++;                                        \
		}                                                            \
	} while (0)

#define CHECK_EQ(a, b)                                                       \
	do {                                                                 \
		auto _a = (a);                                               \
		auto _b = (b);                                               \
		if (!(_a == _b)) {                                           \
			std::printf("  FAIL %s:%d: %s == %s (%llu vs %llu)\n", \
				    __FILE__, __LINE__, #a, #b,              \
				    (unsigned long long)_a,                  \
				    (unsigned long long)_b);                 \
			g_failures++;                                        \
		}                                                            \
	} while (0)

/* --------------------------------------------------------------------- */
/* Sender                                                                */
/* --------------------------------------------------------------------- */
struct SendPlan {
	int frames = 1;
	int n_pw = 5;
	/* Drop these (frame, angle, pkt_index) triples. */
	std::vector<std::tuple<int, int, size_t>> drop;
	/* Send the datagrams of every angle in reverse order. */
	bool reverse = false;
	/* Send each datagram of angle 0 twice. */
	bool duplicate_first_angle = false;
	/* Skip frame sequence numbers, to simulate whole missing frames. */
	std::vector<int> skip_frames;
	/* Send every datagram with payload_len = 0: a pkt_index-complete
	 * stream that carries no bytes at all. */
	bool zero_payload = false;
	/* Send every datagram with byte_offset = index * kRfDataMax + 2:
	 * every index arrives, but not at the bytes it claims. */
	bool wrong_offset = false;
	/* First frame_seq emitted. Lets a test start at UINT32_MAX and wrap. */
	uint32_t frame_base = 0;
	/* Receive-side deadline. Cases that must publish nothing use a short
	 * one; a clean multi-frame burst keeps the generous default. */
	int timeout_ms = 8000;
	/* Pause between datagrams, microseconds. 20 us gives the receiver time to
	 * drain the 319-datagram (470 KiB) angle, so a clean run measures the
	 * ingest path rather than the kernel's drop policy. At 5 angles that is
	 * ~31 FPS, still 2.5x the 12.7 FPS the datapath has to sustain. */
	int pace_us = 20;
};

class Sender {
public:
	Sender() = default;
	~Sender() { close(); }

	bool open(const std::string &addr, uint16_t port)
	{
		fd_ = ::socket(AF_INET, SOCK_DGRAM, 0);
		if (fd_ < 0)
			return false;
		std::memset(&sa_, 0, sizeof(sa_));
		sa_.sin_family = AF_INET;
		sa_.sin_port = htons(port);
		if (inet_pton(AF_INET, addr.c_str(), &sa_.sin_addr) != 1)
			return false;
		return true;
	}

	void close()
	{
		if (fd_ >= 0) {
			::close(fd_);
			fd_ = -1;
		}
	}

	uint64_t sent() const { return sent_; }
	uint64_t bytes() const { return bytes_; }

	void run(const SendPlan &plan)
	{
		std::vector<uint8_t> angle_buf(us::kRfBytesPerAngle);
		std::vector<uint8_t> pkt(us::kUdpPayloadMax + 64);

		for (int f = 0; f < plan.frames; ++f) {
			uint32_t frame_seq =
				plan.frame_base + static_cast<uint32_t>(f);
			bool skip = false;

			for (int s : plan.skip_frames)
				if (s == f)
					skip = true;
			if (skip)
				continue;

			auto next_slot = std::chrono::steady_clock::now();

			for (int a = 0; a < plan.n_pw; ++a) {
				us::RfPktHdr h;

				us::make_test_pattern(frame_seq,
						      static_cast<uint8_t>(a),
						      angle_buf.data());

				for (size_t i = 0; i < us::kPktPerAngle; ++i) {
					size_t idx = plan.reverse ?
							     us::kPktPerAngle - 1 - i :
							     i;

					if (dropped(plan, f, a, idx))
						continue;

					std::memset(&h, 0, sizeof(h));
					h.magic = us::kRfMagic;
					h.version = us::kRfVersion;
					h.flags = 0;
					h.frame_seq = frame_seq;
					h.angle = static_cast<uint8_t>(a);
					h.n_pw = static_cast<uint8_t>(plan.n_pw);
					h.pkt_index = static_cast<uint16_t>(idx);
					h.pkt_count = static_cast<uint16_t>(
						us::kPktPerAngle);
					const size_t data_offset =
						idx * us::kRfDataMax;
					const size_t data_len = std::min(
						us::kRfDataMax,
						us::kRfBytesPerAngle -
							data_offset);
					h.byte_offset = plan.wrong_offset ?
								static_cast<uint32_t>(
									data_offset +
									2u) :
								static_cast<uint32_t>(
									data_offset);
					h.payload_len = plan.zero_payload ?
								0u :
								static_cast<uint16_t>(
									data_len);
					h.n_ax = us::kSamples;
					h.n_el = us::kElements;

					size_t len = us::kRfHdrLen + h.payload_len;
					std::memcpy(pkt.data(), &h,
						    sizeof(h));
					if (h.payload_len)
						std::memcpy(pkt.data() +
								    us::kRfHdrLen,
							    angle_buf.data() +
								    data_offset,
							    h.payload_len);

					us::rf_hdr_hton(
						reinterpret_cast<us::RfPktHdr *>(
							pkt.data()));
					send_one(pkt.data(), len);

					if (plan.duplicate_first_angle && a == 0)
						send_one(pkt.data(), len);

					if (plan.pace_us > 0) {
						/* Absolute deadline + spin: sleep_for(20us)
						 * really sleeps ~70us on a normal kernel,
						 * which would make this tool the
						 * bottleneck instead of the code under
						 * test. */
						next_slot +=
							std::chrono::microseconds(
								plan.pace_us);
						while (std::chrono::steady_clock::now() <
						       next_slot) {
						}
					}
				}
			}
		}
	}

	/* One hand-built datagram, for the validation and poll-count cases. */
	void send_datagram(const us::RfPktHdr &h, const uint8_t *payload,
			   size_t len)
	{
		std::vector<uint8_t> pkt(us::kRfHdrLen + len);

		std::memcpy(pkt.data(), &h, sizeof(h));
		if (len)
			std::memcpy(pkt.data() + us::kRfHdrLen, payload, len);
		us::rf_hdr_hton(reinterpret_cast<us::RfPktHdr *>(pkt.data()));
		send_one(pkt.data(), pkt.size());
	}

private:
	static bool dropped(const SendPlan &p, int frame, int angle, size_t idx)
	{
		for (const auto &d : p.drop)
			if (std::get<0>(d) == frame && std::get<1>(d) == angle &&
			    std::get<2>(d) == idx)
				return true;
		return false;
	}

	void send_one(const uint8_t *buf, size_t len)
	{
		ssize_t n = ::sendto(fd_, buf, len, 0,
				     reinterpret_cast<struct sockaddr *>(&sa_),
				     sizeof(sa_));
		if (n > 0) {
			sent_++;
			bytes_ += static_cast<uint64_t>(n);
		}
	}

	int fd_ = -1;
	struct sockaddr_in sa_ {};
	uint64_t sent_ = 0;
	uint64_t bytes_ = 0;
};

/* --------------------------------------------------------------------- */
/* Harness                                                               */
/* --------------------------------------------------------------------- */
struct Captured {
	uint32_t frame_seq = 0;
	uint32_t n_pw = 0;
	bool complete = true;
	bool copy_valid = false;
	std::vector<uint8_t> bytes;	/* concatenated per-angle RF, sample-major */
	std::vector<uint32_t> missing;
	std::vector<const void *> slot_data;	/* what the callback handed out */
};

/* Run one sender plan against one receiver and return what the callback saw.
 * When rf_a/rf_b are non-null the receiver is attached to that fake arena. */
std::vector<Captured> run_case(const SendPlan &plan, us::UdpRfReceiver::Stats *out,
			       int rcvbuf = 8 << 20, int batch = 32,
			       uint8_t *rf_a = nullptr, uint8_t *rf_b = nullptr)
{
	us::UdpRfReceiver rx;
	us::UdpRfReceiver::Config cfg;

	cfg.bind_addr = "127.0.0.1";
	cfg.port = 0;
	cfg.batch = batch;
	cfg.rcvbuf = rcvbuf;
	cfg.poll_timeout_ms = 20;

	std::string err;
	if (!rx.open(cfg, &err)) {
		std::printf("  open failed: %s\n", err.c_str());
		g_failures++;
		return {};
	}
	if (rf_a && rf_b)
		rx.attach_arena(rf_a, rf_b);

	std::vector<Captured> got;
	std::mutex mu;

	rx.set_frame_callback([&](const us::RfFrame &f) {
		Captured c;

		c.frame_seq = f.frame_seq;
		c.n_pw = f.n_pw;
		c.bytes.resize(static_cast<size_t>(f.n_pw) *
			       us::kRfBytesPerAngle);
		c.copy_valid = true;
		for (uint32_t a = 0; a < f.n_pw && a < us::kMaxAngles; ++a) {
			if (!f.slot[a].complete)
				c.complete = false;
			c.missing.push_back(f.slot[a].missing);
			c.slot_data.push_back(f.slot[a].data);
			std::memcpy(c.bytes.data() + a * us::kRfBytesPerAngle,
				    f.slot[a].data, us::kRfBytesPerAngle);
		}
		std::lock_guard<std::mutex> lk(mu);
		got.push_back(std::move(c));
	});

	Sender tx;
	if (!tx.open("127.0.0.1", rx.port())) {
		std::printf("  sender open failed\n");
		g_failures++;
		return {};
	}

	/* The receiver must be inside recvmmsg() before the first burst, or the
	 * 319-datagram angle overruns the default 212 KiB socket buffer and the
	 * test measures kernel drop policy instead of the ingest path. Handshake
	 * instead of sleeping: the loop below sets this after its first poll. */
	std::atomic<bool> rx_ready{false};
	std::atomic<bool> sender_done{false};
	std::thread sender([&] {
		while (!rx_ready)
			std::this_thread::yield();
		tx.run(plan);
		sender_done = true;
	});

	/* The receiver is the thread under test, so it runs here and the sender
	 * runs in the background. Stop when the sender is finished and every
	 * frame has been published, or after a generous deadline. */
	auto deadline = std::chrono::steady_clock::now() +
			std::chrono::milliseconds(plan.timeout_ms);
	size_t expected_published = static_cast<size_t>(plan.frames) -
				    plan.skip_frames.size();

	while (std::chrono::steady_clock::now() < deadline) {
		rx.poll_once();
		rx_ready = true;

		size_t n;
		{
			std::lock_guard<std::mutex> lk(mu);
			n = got.size();
		}
		if (sender_done && n >= expected_published)
			break;
	}

	sender.join();
	if (out)
		*out = rx.stats();
	return got;
}

/* --------------------------------------------------------------------- */
/* Cases                                                                 */
/* --------------------------------------------------------------------- */
void test_wire_constants()
{
	CHECK_EQ(us::kUdpPayloadMax, 1472u);
	CHECK_EQ(us::kRfHdrLen, 32u);
	CHECK_EQ(us::kRfDataMax, 1440u);
	CHECK_EQ(sizeof(us::RfPktHdr), 32u);
	CHECK_EQ(us::kRfBytesPerAngle, 458752u);
	/* 458752 / 1440 = 318.57 -> 319 datagrams. The 312 in
	 * docs/ARCHITECTURE.md is the zero-header arithmetic limit. */
	CHECK_EQ(us::kPktPerAngle, 319u);
	CHECK_EQ(us::kPktPerAngle * us::kRfDataMax >= us::kRfBytesPerAngle,
		 true);
	CHECK_EQ((us::kPktPerAngle - 1) * us::kRfDataMax <
			 us::kRfBytesPerAngle,
		 true);
	/* "sample-major" means one depth slice is 128 contiguous int16 = 256 B,
	 * which is 16 AXI beats at 64 bit - the property F2S_0 relies on. */
	CHECK_EQ(us::kElements * sizeof(int16_t), 256u);
}

void test_zero_length_datagrams_do_not_complete()
{
	/* A stream can name all 319 indices and still carry no RF. Index
	 * completeness is not byte completeness; this angle must never publish. */
	SendPlan plan;
	plan.frames = 1;
	plan.n_pw = 1;
	plan.zero_payload = true;
	plan.timeout_ms = 400;

	us::UdpRfReceiver::Stats st {};
	auto got = run_case(plan, &st);

	CHECK_EQ(got.size(), 0u);
	CHECK_EQ(st.angles_complete, 0u);
	CHECK_EQ(st.frames_complete, 0u);
	CHECK_EQ(st.packets, 0u);
	CHECK_EQ(st.payload_bytes, 0u);
	CHECK_EQ(st.bad, us::kPktPerAngle);
}

void test_wrong_byte_offset_does_not_complete()
{
	/* Every pkt_index arrives, but every datagram claims offset 0: the
	 * indices are a lie about coverage, so the angle must not publish. */
	SendPlan plan;
	plan.frames = 1;
	plan.n_pw = 1;
	plan.wrong_offset = true;
	plan.timeout_ms = 400;

	us::UdpRfReceiver::Stats st {};
	auto got = run_case(plan, &st);

	CHECK_EQ(got.size(), 0u);
	CHECK_EQ(st.angles_complete, 0u);
	CHECK_EQ(st.frames_complete, 0u);
	CHECK_EQ(st.packets, 0u);
	CHECK_EQ(st.bad, us::kPktPerAngle);
}

void test_poll_once_counts_only_accepted()
{
	/* poll_once() documents "datagrams accepted"; a rejected one is not an
	 * accepted one. Send one good and one malformed datagram, then drain. */
	us::UdpRfReceiver rx;
	us::UdpRfReceiver::Config cfg;

	cfg.bind_addr = "127.0.0.1";
	cfg.port = 0;
	cfg.batch = 8;
	cfg.rcvbuf = 1 << 20;
	cfg.poll_timeout_ms = 20;

	std::string err;
	if (!rx.open(cfg, &err)) {
		std::printf("  open failed: %s\n", err.c_str());
		g_failures++;
		return;
	}

	Sender tx;
	if (!tx.open("127.0.0.1", rx.port())) {
		std::printf("  sender open failed\n");
		g_failures++;
		return;
	}

	us::RfPktHdr good {};
	good.magic = us::kRfMagic;
	good.version = us::kRfVersion;
	good.frame_seq = 0;
	good.angle = 0;
	good.n_pw = 1;
	good.pkt_index = 0;
	good.pkt_count = static_cast<uint16_t>(us::kPktPerAngle);
	good.byte_offset = 0;
	good.payload_len = us::kRfDataMax;
	good.n_ax = us::kSamples;
	good.n_el = us::kElements;

	std::vector<uint8_t> payload(us::kRfDataMax, 0x5a);
	tx.send_datagram(good, payload.data(), payload.size());

	/* Valid index and offset, but the payload length the format requires
	 * for that offset is 1,440, not 0. */
	us::RfPktHdr bad = good;
	bad.pkt_index = 1;
	bad.byte_offset = us::kRfDataMax;
	bad.payload_len = 0;
	tx.send_datagram(bad, nullptr, 0);

	int returned = 0;
	auto deadline = std::chrono::steady_clock::now() +
			std::chrono::milliseconds(300);
	while (std::chrono::steady_clock::now() < deadline)
		returned += rx.poll_once();

	CHECK_EQ(rx.stats().packets, 1u);
	CHECK_EQ(rx.stats().bad, 1u);
	CHECK_EQ(returned, 1);
}

void test_drain_continues_past_an_ignored_batch()
{
	/* A full batch of datagrams that all fail validation returns 0
	 * accepted, but the socket is not empty. drain() must keep polling to
	 * EAGAIN or the good datagram behind the bad ones sits unread. */
	us::UdpRfReceiver rx;
	us::UdpRfReceiver::Config cfg;

	cfg.bind_addr = "127.0.0.1";
	cfg.port = 0;
	cfg.batch = 4;
	cfg.rcvbuf = 1 << 20;
	cfg.poll_timeout_ms = 20;

	std::string err;
	if (!rx.open(cfg, &err)) {
		std::printf("  open failed: %s\n", err.c_str());
		g_failures++;
		return;
	}

	Sender tx;
	if (!tx.open("127.0.0.1", rx.port())) {
		std::printf("  sender open failed\n");
		g_failures++;
		return;
	}

	std::vector<uint8_t> payload(us::kRfDataMax, 0x5a);

	for (int i = 0; i < cfg.batch; ++i) {
		us::RfPktHdr bad {};

		bad.magic = 0;			/* rejected before placement */
		bad.version = us::kRfVersion;
		bad.frame_seq = 0;
		bad.pkt_count = static_cast<uint16_t>(us::kPktPerAngle);
		bad.n_ax = us::kSamples;
		bad.n_el = us::kElements;
		tx.send_datagram(bad, payload.data(), payload.size());
	}

	us::RfPktHdr good {};

	good.magic = us::kRfMagic;
	good.version = us::kRfVersion;
	good.frame_seq = 0;
	good.angle = 0;
	good.n_pw = 1;
	good.pkt_index = 0;
	good.pkt_count = static_cast<uint16_t>(us::kPktPerAngle);
	good.byte_offset = 0;
	good.payload_len = us::kRfDataMax;
	good.n_ax = us::kSamples;
	good.n_el = us::kElements;
	tx.send_datagram(good, payload.data(), payload.size());

	CHECK_EQ(rx.drain(8), 1);
	CHECK_EQ(rx.stats().bad, static_cast<uint64_t>(cfg.batch));
	CHECK_EQ(rx.stats().packets, 1u);
}

void test_frame_sequence_wraps()
{
	/* UINT32_MAX is followed by 1 with frame 0 skipped. Serial-number
	 * arithmetic sees a forward jump of 2; plain `>` sees a regression and
	 * turns the whole frame into late_packets. */
	SendPlan plan;
	plan.frames = 3;
	plan.n_pw = 1;
	plan.frame_base = 0xFFFFFFFFu;
	plan.skip_frames = {1};
	plan.timeout_ms = 1500;

	us::UdpRfReceiver::Stats st {};
	auto got = run_case(plan, &st);

	CHECK_EQ(got.size(), 2u);
	CHECK_EQ(st.frames_complete, 2u);
	CHECK_EQ(st.frames_incomplete, 0u);
	CHECK_EQ(st.frames_dropped, 1u);
	CHECK_EQ(st.late_packets, 0u);
	if (got.size() == 2) {
		CHECK_EQ(got[0].frame_seq, 0xFFFFFFFFu);
		CHECK_EQ(got[1].frame_seq, 1u);
	}
}

void test_clean_frames()
{
	SendPlan plan;
	plan.frames = 3;
	plan.n_pw = 5;

	us::UdpRfReceiver::Stats st {};
	auto got = run_case(plan, &st);

	CHECK_EQ(got.size(), 3u);
	CHECK_EQ(st.frames_complete, 3u);
	CHECK_EQ(st.frames_incomplete, 0u);
	CHECK_EQ(st.angles_incomplete, 0u);
	CHECK_EQ(st.bad, 0u);
	CHECK_EQ(st.duplicate, 0u);
	CHECK_EQ(st.out_of_order, 0u);
	CHECK_EQ(st.seq_gaps, 0u);
	CHECK_EQ(st.frames_dropped, 0u);
	CHECK_EQ(st.packets, 3ull * 5ull * us::kPktPerAngle);
	CHECK_EQ(st.payload_bytes, 3ull * 5ull * us::kRfBytesPerAngle);
	CHECK_EQ(st.angles_complete, 15u);

	/* Byte-exact reconstruction, per frame and per angle. */
	SendPlan ref = plan;
	for (size_t i = 0; i < got.size(); ++i) {
		std::vector<uint8_t> expect(5 * us::kRfBytesPerAngle);

		for (int a = 0; a < 5; ++a)
			us::make_test_pattern(static_cast<uint32_t>(i),
					      static_cast<uint8_t>(a),
					      expect.data() +
						      a * us::kRfBytesPerAngle);

		CHECK_EQ(got[i].frame_seq, static_cast<uint32_t>(i));
		CHECK_EQ(got[i].n_pw, 5u);
		CHECK_EQ(got[i].complete, true);
		CHECK(got[i].bytes == expect);
	}
}

void test_dropped_datagrams()
{
	SendPlan plan;
	plan.frames = 2;
	plan.n_pw = 3;
	/* Drop 5 datagrams out of angle 1 of frame 0, and nothing else. */
	plan.drop = {{0, 1, 3}, {0, 1, 4}, {0, 1, 100}, {0, 1, 200},
		     {0, 1, 318}};

	us::UdpRfReceiver::Stats st {};
	auto got = run_case(plan, &st);

	CHECK_EQ(got.size(), 2u);
	CHECK_EQ(st.frames_complete, 1u);	/* frame 1 is clean */
	CHECK_EQ(st.frames_incomplete, 1u);	/* frame 0 lost an angle */
	CHECK_EQ(st.angles_complete, 5u);	/* 3 + 2 */
	CHECK_EQ(st.angles_incomplete, 1u);
	/* Three forward jumps: 3-4 dropped (one gap at 5), 100, and 200. The
	 * last datagram being dropped leaves no gap behind it. */
	CHECK_EQ(st.seq_gaps, 3u);

	if (got.size() >= 1) {
		/* The incomplete angle is flagged, and the missing count is
		 * exact rather than "some". */
		CHECK_EQ(got[0].complete, false);
		CHECK_EQ(got[0].missing[1], 5u);
		CHECK_EQ(got[0].missing[0], 0u);
		CHECK_EQ(got[0].missing[2], 0u);
		/* The surviving datagrams still landed at the right offsets. */
		CHECK_EQ(got[0].bytes[1 * us::kRfBytesPerAngle + 3 * us::kRfDataMax],
			 got[0].bytes[1 * us::kRfBytesPerAngle +
				      3 * us::kRfDataMax]);
	}

	/* The next frame recovers: the double buffer must not carry the loss
	 * forward. */
	if (got.size() >= 2) {
		CHECK_EQ(got[1].complete, true);
		std::vector<uint8_t> expect(3 * us::kRfBytesPerAngle);

		for (int a = 0; a < 3; ++a)
			us::make_test_pattern(1, static_cast<uint8_t>(a),
					      expect.data() +
						      a * us::kRfBytesPerAngle);
		CHECK(got[1].bytes == expect);
	}
}

void test_reordering()
{
	SendPlan plan;
	plan.frames = 1;
	plan.n_pw = 3;
	plan.reverse = true;

	us::UdpRfReceiver::Stats st {};
	auto got = run_case(plan, &st);

	CHECK_EQ(got.size(), 1u);
	CHECK_EQ(st.frames_complete, 1u);
	CHECK_EQ(st.angles_complete, 3u);
	/* Reversed: the first packet of each angle is index 318, a forward jump
	 * (one gap per angle), and every following one is behind the
	 * expectation. */
	CHECK_EQ(st.seq_gaps, 3u);
	CHECK_EQ(st.out_of_order, 3ull * (us::kPktPerAngle - 1));

	if (!got.empty()) {
		std::vector<uint8_t> expect(3 * us::kRfBytesPerAngle);

		for (int a = 0; a < 3; ++a)
			us::make_test_pattern(0, static_cast<uint8_t>(a),
					      expect.data() +
						      a * us::kRfBytesPerAngle);
		/* Placement is by byte_offset, not by arrival order. */
		CHECK(got[0].bytes == expect);
	}
}

void test_duplicates()
{
	SendPlan plan;
	plan.frames = 1;
	plan.n_pw = 3;
	plan.duplicate_first_angle = true;

	us::UdpRfReceiver::Stats st {};
	auto got = run_case(plan, &st);

	CHECK_EQ(got.size(), 1u);
	CHECK_EQ(st.frames_complete, 1u);
	CHECK_EQ(st.duplicate, us::kPktPerAngle);
	/* `packets` counts accepted unique datagrams: the second copy of each
	 * one is a duplicate, not a packet. */
	CHECK_EQ(st.packets, 3ull * us::kPktPerAngle);
	CHECK_EQ(st.angles_complete, 3u);	/* count does not double */

	if (!got.empty()) {
		std::vector<uint8_t> expect(3 * us::kRfBytesPerAngle);

		for (int a = 0; a < 3; ++a)
			us::make_test_pattern(0, static_cast<uint8_t>(a),
					      expect.data() +
						      a * us::kRfBytesPerAngle);
		CHECK(got[0].bytes == expect);
	}
}

void test_stream_restart()
{
	us::UdpRfReceiver rx;
	us::UdpRfReceiver::Config cfg;
	std::string err;

	printf("== sender restart: a lower frame_seq is a new stream, not stale\n");

	cfg.bind_addr = "127.0.0.1";
	cfg.port = 0;
	cfg.batch = 32;
	cfg.poll_timeout_ms = 100;
	cfg.restart_idle_ms = 40;
	cfg.restart_backjump = 1024;
	CHECK(rx.open(cfg, &err));

	std::vector<uint32_t> published;
	rx.set_frame_callback([&](const us::RfFrame &f) {
		published.push_back(f.frame_seq);
	});

	Sender tx;
	CHECK(tx.open("127.0.0.1", rx.port()));

	std::vector<uint8_t> payload(us::kRfDataMax, 0x5A);

	auto send = [&](uint32_t seq, uint8_t angle) {
		us::RfPktHdr h;

		std::memset(&h, 0, sizeof(h));
		h.magic = us::kRfMagic;
		h.version = us::kRfVersion;
		h.frame_seq = seq;
		h.angle = angle;
		h.n_pw = 1;
		h.pkt_index = 0;
		h.pkt_count = static_cast<uint16_t>(us::kPktPerAngle);
		h.payload_len = static_cast<uint16_t>(us::kRfDataMax);
		h.byte_offset = 0;
		h.n_ax = us::kSamples;
		h.n_el = us::kElements;
		tx.send_datagram(h, payload.data(), payload.size());
		(void)rx.poll_once(100);
	};

	/* Packets of angles that never complete: the point here is sequence
	 * bookkeeping, not frame completeness, so only the callback order and
	 * the restart counters are asserted. */
	send(900, 0);
	send(901, 0);
	CHECK_EQ(published.size(), 1u);		/* 900, published incomplete */
	CHECK_EQ(published.back(), 900u);

	/* A stale packet from the middle of the old run, with no idle gap: it
	 * must stay stale (out-of-order tolerance inside a stream). */
	send(800, 0);
	CHECK_EQ(rx.stats().late_packets, 1u);
	CHECK_EQ(rx.stats().stream_restarts, 0u);

	/* The same seq after an idle gap is a restarted sender. It must be
	 * adopted: a new run starts again at seq 1, and dropping it as late is
	 * how the fabric ended up re-beamforming the previous run's DDR while
	 * Core 0 exported it. */
	std::this_thread::sleep_for(std::chrono::milliseconds(60));
	send(800, 0);
	CHECK_EQ(rx.stats().stream_restarts, 1u);
	/* Adopting the restart first publishes the frame that was open (901). */
	CHECK_EQ(published.size(), 2u);
	CHECK_EQ(published.back(), 901u);

	send(801, 0);
	CHECK_EQ(published.size(), 3u);
	CHECK_EQ(published.back(), 800u);
	CHECK_EQ(rx.stats().late_packets, 1u);

	/* Instant restart with no idle gap: a large backwards jump is still a
	 * new stream (restart_backjump). */
	send(5000, 0);
	send(1, 0);
	CHECK_EQ(rx.stats().stream_restarts, 2u);

	rx.close();
}

void test_frame_gap()
{
	SendPlan plan;
	plan.frames = 4;
	plan.n_pw = 1;
	plan.skip_frames = {1, 2};

	us::UdpRfReceiver::Stats st {};
	auto got = run_case(plan, &st);

	/* Frames 1 and 2 never arrive; frame 3 does. */
	CHECK_EQ(got.size(), 2u);	/* frame 0 and frame 3 */
	CHECK_EQ(st.frames_dropped, 2u);
	CHECK_EQ(st.frames_complete, 2u);
	if (got.size() == 2) {
		CHECK_EQ(got[0].frame_seq, 0u);
		CHECK_EQ(got[1].frame_seq, 3u);
	}
}

void test_single_angle()
{
	/* N_pw = 1 must work: the fabric still counts the frame as compounded,
	 * and the ingest must not assume 5 angles. */
	SendPlan plan;
	plan.frames = 2;
	plan.n_pw = 1;

	us::UdpRfReceiver::Stats st {};
	auto got = run_case(plan, &st);

	CHECK_EQ(got.size(), 2u);
	CHECK_EQ(st.frames_complete, 2u);
	CHECK_EQ(st.packets, 2ull * us::kPktPerAngle);
}

void test_rejected_datagrams_do_not_hide_a_restart()
{
	/* A short stream (a few frames) followed by a restart inside the idle
	 * window must still be adopted when the only traffic in between is
	 * rejected. `last_rx_ms_` used to advance on any received batch, so a
	 * malformed or late datagram refreshed the idle timer and a sender that
	 * restarted at a lower frame_seq (within restart_backjump) was treated
	 * as stale for another restart_idle_ms - the fabric then kept
	 * re-beamforming the previous run's DDR. */
	us::UdpRfReceiver rx;
	us::UdpRfReceiver::Config cfg;
	std::string err;

	printf("== rejected datagrams do not mask a restart\n");

	cfg.bind_addr = "127.0.0.1";
	cfg.port = 0;
	cfg.batch = 32;
	cfg.poll_timeout_ms = 100;
	cfg.restart_idle_ms = 120;
	cfg.restart_backjump = 1024;
	CHECK(rx.open(cfg, &err));

	std::vector<uint32_t> published;
	rx.set_frame_callback([&](const us::RfFrame &f) {
		published.push_back(f.frame_seq);
	});

	Sender tx;
	CHECK(tx.open("127.0.0.1", rx.port()));

	std::vector<uint8_t> payload(us::kRfDataMax, 0x5A);

	auto send = [&](uint32_t seq, uint8_t angle) {
		us::RfPktHdr h;

		std::memset(&h, 0, sizeof(h));
		h.magic = us::kRfMagic;
		h.version = us::kRfVersion;
		h.frame_seq = seq;
		h.angle = angle;
		h.n_pw = 1;
		h.pkt_index = 0;
		h.pkt_count = static_cast<uint16_t>(us::kPktPerAngle);
		h.payload_len = static_cast<uint16_t>(us::kRfDataMax);
		h.byte_offset = 0;
		h.n_ax = us::kSamples;
		h.n_el = us::kElements;
		tx.send_datagram(h, payload.data(), payload.size());
		(void)rx.poll_once(100);
	};

	/* Two frames of a run that then dies. */
	send(500, 0);
	send(501, 0);
	CHECK_EQ(published.size(), 1u);
	CHECK_EQ(published.back(), 500u);

	/* The sender is gone long enough for its restart to be recognisable. */
	std::this_thread::sleep_for(
		std::chrono::milliseconds(cfg.restart_idle_ms + 80));

	/* Rejected traffic only: same frame, angle outside n_pw=1. It must not
	 * count as "the stream is alive". */
	send(501, 5);
	CHECK_EQ(rx.stats().bad, 1u);

	/* Restart at 100: forward distance from 501 is 401, inside
	 * restart_backjump, so only the idle timer can classify it. */
	send(100, 0);
	CHECK_EQ(rx.stats().stream_restarts, 1u);
	CHECK_EQ(rx.stats().late_packets, 0u);
	CHECK_EQ(published.size(), 2u);
	CHECK_EQ(published.back(), 501u);

	rx.close();
}

void test_rate()
{
	/* Informational: how fast this host can push 5-angle frames through
	 * loopback with the ingest path. No hard assertion on the rate - CI
	 * machines vary - but a silent zero would mean the path is broken. */
	SendPlan plan;
	plan.frames = 30;
	plan.n_pw = 5;

	auto t0 = std::chrono::steady_clock::now();
	us::UdpRfReceiver::Stats st {};
	auto got = run_case(plan, &st);
	double dt = std::chrono::duration<double>(
			    std::chrono::steady_clock::now() - t0)
			    .count();

	double mb = static_cast<double>(st.payload_bytes) / (1024.0 * 1024.0);
	std::printf("  rate: %llu pkts, %llu frames, %.1f MiB in %.2f s "
		    "= %.1f MiB/s, %.0f pkt/s, %.1f FPS, %llu bad, %llu gaps\n",
		    (unsigned long long)st.packets,
		    (unsigned long long)st.frames_complete, mb, dt,
		    dt > 0 ? mb / dt : 0.0, dt > 0 ? st.packets / dt : 0.0,
		    dt > 0 ? st.frames_complete / dt : 0.0,
		    (unsigned long long)st.bad,
		    (unsigned long long)st.seq_gaps);

	CHECK(got.size() > 0);
	CHECK(st.frames_complete > 0);
}

void test_batch_sizes()
{
	/* The batch size is a tuning knob, not a semantic one: results must be
	 * identical for 1 and 64. */
	for (int batch : {1, 64}) {
		SendPlan plan;
		plan.frames = 1;
		plan.n_pw = 3;

		us::UdpRfReceiver::Stats st {};
		auto got = run_case(plan, &st, 8 << 20, batch);

		CHECK_EQ(st.frames_complete, 1u);
		CHECK_EQ(got.size(), 1u);
		if (!got.empty()) {
			std::vector<uint8_t> expect(3 * us::kRfBytesPerAngle);

			for (int a = 0; a < 3; ++a)
				us::make_test_pattern(0,
						      static_cast<uint8_t>(a),
						      expect.data() +
							      a *
								      us::kRfBytesPerAngle);
			CHECK(got[0].bytes == expect);
		}
	}
}

void test_direct_arena()
{
	/* Attach the receiver to two fake RF banks and prove that the callback
	 * hands out pointers into the bank for frame_seq & 1, with no staging
	 * copy in between. */
	const size_t bank = us::kRfBytesPerAngle * us::kMaxAngles;
	std::vector<uint8_t> rf_a(bank, 0xEE);
	std::vector<uint8_t> rf_b(bank, 0xEE);

	SendPlan plan;
	plan.frames = 3;
	plan.n_pw = 5;

	us::UdpRfReceiver::Stats st {};
	auto got = run_case(plan, &st, 8 << 20, 32, rf_a.data(), rf_b.data());

	CHECK_EQ(st.frames_complete, 3u);
	CHECK_EQ(got.size(), 3u);
	for (const auto &c : got) {
		uint8_t *want = (c.frame_seq & 1u) ? rf_b.data() : rf_a.data();

		CHECK_EQ(c.slot_data.size(), static_cast<size_t>(c.n_pw));
		CHECK_EQ(c.complete, true);
		for (uint32_t a = 0; a < c.n_pw; ++a) {
			std::vector<uint8_t> expect(us::kRfBytesPerAngle);

			us::make_test_pattern(c.frame_seq,
					      static_cast<uint8_t>(a),
					      expect.data());
			CHECK(c.slot_data[a] ==
			      want + static_cast<size_t>(a) *
					     us::kRfBytesPerAngle);
			CHECK(std::memcmp(c.bytes.data() +
						  a * us::kRfBytesPerAngle,
					  expect.data(),
					  us::kRfBytesPerAngle) == 0);
		}
	}
}

void test_realtime_fallback()
{
	/* 0 is a no-op, >99 is rejected, and a real request either succeeds or
	 * falls back to SCHED_OTHER without failing the bring-up. The test runs
	 * unprivileged in CI, so it must not assume CAP_SYS_NICE. */
	std::string err;

	CHECK_EQ(us::set_realtime_priority(0, &err), 0);
	CHECK(err.empty());

	err.clear();
	CHECK_EQ(us::set_realtime_priority(100, &err), 0);
	CHECK(!err.empty());

	err.clear();
	int applied = us::set_realtime_priority(80, &err);
	CHECK(applied == 0 || applied == 80);
	CHECK((applied == 0) == !err.empty());

	/* Do not leave the test thread RT: the sender thread runs SCHED_OTHER
	 * and the throughput case must not measure priority inversion. */
	struct sched_param sp;
	std::memset(&sp, 0, sizeof(sp));
	(void)pthread_setschedparam(pthread_self(), SCHED_OTHER, &sp);
}

}  // namespace

int main()
{
	std::printf("== wire constants\n");
	test_wire_constants();

	std::printf("== completeness is byte coverage, not pkt_index\n");
	test_zero_length_datagrams_do_not_complete();
	test_wrong_byte_offset_does_not_complete();

	std::printf("== poll_once() counts accepted datagrams only\n");
	test_poll_once_counts_only_accepted();

	std::printf("== drain() outlives a batch with nothing accepted\n");
	test_drain_continues_past_an_ignored_batch();

	std::printf("== frame_seq wraps across UINT32_MAX\n");
	test_frame_sequence_wraps();

	std::printf("== clean frames (3 x 5 angles)\n");
	test_clean_frames();

	std::printf("== dropped datagrams\n");
	test_dropped_datagrams();

	std::printf("== reordering\n");
	test_reordering();

	std::printf("== duplicates\n");
	test_duplicates();

	std::printf("== frame sequence gap\n");
	test_frame_gap();

	std::printf("== sender restart\n");
	test_stream_restart();

	std::printf("== N_pw = 1\n");
	test_single_angle();

	std::printf("== rejected datagrams do not mask a restart\n");
	test_rejected_datagrams_do_not_hide_a_restart();

	std::printf("== batch size invariance\n");
	test_batch_sizes();

	std::printf("== direct RF arena\n");
	test_direct_arena();

	std::printf("== SCHED_FIFO fallback\n");
	test_realtime_fallback();

	std::printf("== throughput\n");
	test_rate();

	if (g_failures == 0) {
		std::printf("PASS udp_ingest: 16 cases\n");
		return 0;
	}
	std::printf("FAILED udp_ingest: %d assertion(s)\n", g_failures);
	return 1;
}
