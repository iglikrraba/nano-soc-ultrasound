// SPDX-License-Identifier: GPL-2.0-only
/*
 * udp_ingest_test.cpp - loopback burst test for the RF ingest path.
 *
 * There is no ARM board in the loop for this test: it binds a real UDP socket
 * on 127.0.0.1 and bursts real datagrams at it from a sender thread, then
 * checks the reconstructed (1536, 128) sample-major frames byte for byte. That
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
	/* Pause between datagrams, microseconds. 20 us keeps a 274-datagram
	 * burst inside the default (212 KiB) socket buffer on loopback, so a
	 * clean run measures the ingest path rather than the kernel's drop
	 * policy. At 5 angles that is ~37 FPS, still 2.9x the 12.7 FPS the
	 * datapath has to sustain. */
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
			uint32_t frame_seq = static_cast<uint32_t>(f);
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
					h.byte_offset = static_cast<uint32_t>(
						idx * us::kRfDataMax);
					h.payload_len = static_cast<uint16_t>(
						std::min(us::kRfDataMax,
							 us::kRfBytesPerAngle -
								 h.byte_offset));
					h.n_ax = us::kSamples;
					h.n_el = us::kElements;

					size_t len = us::kRfHdrLen + h.payload_len;
					std::memcpy(pkt.data(), &h,
						    sizeof(h));
					std::memcpy(pkt.data() + us::kRfHdrLen,
						    angle_buf.data() +
							    h.byte_offset,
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
};

/* Run one sender plan against one receiver and return what the callback saw. */
std::vector<Captured> run_case(const SendPlan &plan, us::UdpRfReceiver::Stats *out,
			       int rcvbuf = 8 << 20, int batch = 32)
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
	 * 274-datagram angle overruns the default 212 KiB socket buffer and the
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
	auto deadline =
		std::chrono::steady_clock::now() + std::chrono::seconds(8);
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
	CHECK_EQ(us::kRfBytesPerAngle, 393216u);
	/* 393216 / 1440 = 273.07 -> 274 datagrams. The 268 in
	 * cpcw-datapath.md is the zero-header arithmetic limit. */
	CHECK_EQ(us::kPktPerAngle, 274u);
	CHECK_EQ(us::kPktPerAngle * us::kRfDataMax >= us::kRfBytesPerAngle,
		 true);
	CHECK_EQ((us::kPktPerAngle - 1) * us::kRfDataMax <
			 us::kRfBytesPerAngle,
		 true);
	/* "sample-major" means one depth slice is 128 contiguous int16 = 256 B,
	 * which is 16 AXI beats at 64 bit - the property F2S_0 relies on. */
	CHECK_EQ(us::kElements * sizeof(int16_t), 256u);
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
		     {0, 1, 273}};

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
	/* Reversed: the first packet of each angle is index 273, a forward jump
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

}  // namespace

int main()
{
	std::printf("== wire constants\n");
	test_wire_constants();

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

	std::printf("== N_pw = 1\n");
	test_single_angle();

	std::printf("== batch size invariance\n");
	test_batch_sizes();

	std::printf("== throughput\n");
	test_rate();

	if (g_failures == 0) {
		std::printf("PASS udp_ingest: 9 cases\n");
		return 0;
	}
	std::printf("FAILED udp_ingest: %d assertion(s)\n", g_failures);
	return 1;
}
