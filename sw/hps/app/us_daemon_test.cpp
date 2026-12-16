// SPDX-License-Identifier: GPL-2.0-only
/*
 * us_daemon_test.cpp - loopback test for the Core 0 orchestrator.
 *
 * What is real here:
 *   - UdpRfReceiver receives 319 real UDP datagrams over loopback and writes
 *     them into the two RF bank buffers supplied by the mock device.
 *   - FrameLink is the real TCP/UDP implementation: the test is an ordinary
 *     viewer, connecting, sending a control packet, and reassembling a frame.
 *   - SharedTelemetry is the real seqlock/mailbox reader, attached to a 4 KiB
 *     buffer that stands in for the reserved DDR block.
 *   - us_disp_* is the real wire format: every field is checked after an
 *     hton/ntoh round trip, and the 192 KiB payload is CRC-checked.
 *
 * What is mocked:
 *   - /dev/us_beamformer, because the kernel module cannot be loaded in a host
 *     test. MockBeamformer implements the same Beamformer seam the daemon uses
 *     and signals FRAME_DONE through a pipe descriptor, so the daemon's poll
 *     path is exercised for real.
 *
 * Build and run with `make -C sw/hps/app check`.
 */
#include "us_daemon.hpp"

/* The strict mock below runs the driver's own ARM decision, so a restart
 * test can observe a TORN refusal instead of a permissive "always Armed". */
#include "us_arm_decision.h"
#include "us_angle_q21.h"	/* Q2.21 steering bounds shared with the driver */

#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <poll.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#include <algorithm>
#include <array>
#include <mutex>
#include <atomic>
#include <chrono>
#include <cstring>
#include <functional>
#include <string>
#include <thread>
#include <vector>

static int failures;
static int checks;

#define CHECK(cond)                                                          \
	do {                                                                 \
		checks++;                                                    \
		if (!(cond)) {                                               \
			printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
			failures++;                                          \
		}                                                            \
	} while (0)

#define CHECK_EQ(a, b)                                                       \
	do {                                                                 \
		long long _a = (long long)(a);                               \
		long long _b = (long long)(b);                               \
		checks++;                                                    \
		if (_a != _b) {                                              \
			printf("FAIL %s:%d: %s == %s (%lld vs %lld)\n",       \
			       __FILE__, __LINE__, #a, #b, _a, _b);          \
			failures++;                                          \
		}                                                            \
	} while (0)

namespace {

bool wait_for(const std::function<bool()> &pred, int timeout_ms)
{
	auto deadline = std::chrono::steady_clock::now() +
			std::chrono::milliseconds(timeout_ms);

	while (std::chrono::steady_clock::now() < deadline) {
		if (pred())
			return true;
		std::this_thread::sleep_for(std::chrono::milliseconds(2));
	}
	return pred();
}

/* --------------------------------------------------------------------- */
/* Mock device                                                           */
/* --------------------------------------------------------------------- */
class MockBeamformer final : public us::Beamformer {
public:
	MockBeamformer()
	{
		int p[2];

		if (pipe2(p, O_CLOEXEC | O_NONBLOCK) != 0) {
			perror("pipe2");
			abort();
		}
		pipe_r_ = p[0];
		pipe_w_ = p[1];

		rf_a_.resize(US_POOL_RF_BANK_BYTES);
		rf_b_.resize(US_POOL_RF_BANK_BYTES);
		pix_a_.resize(US_POOL_PIX_A_SIZE);
		pix_b_.resize(US_POOL_PIX_B_SIZE);

		memset(&info_, 0, sizeof(info_));
		info_.version = US_CSR_VERSION_VALUE;
		info_.lateral = US_LATERAL_POSITIONS;
		info_.depth = US_DEPTH_SAMPLES;
		info_.elements = US_ELEMENTS;
		info_.samples = US_SAMPLES_PER_CHANNEL;
		info_.n_pw = 1;
		info_.mmap_window = US_MMAP_WINDOW_SIZE;
		info_.rf_angle_stride = US_RF_BYTES_PER_ANGLE;
		info_.rf_bank_stride = US_POOL_RF_BANK_BYTES;
		info_.pixel_bank_stride = US_POOL_PIX_BANK_BYTES;
		info_.n_banks = US_BANK_COUNT;
	}

	~MockBeamformer() override
	{
		if (pipe_r_ >= 0)
			::close(pipe_r_);
		if (pipe_w_ >= 0)
			::close(pipe_w_);
	}

	bool open(std::string *) override { return true; }
	void close() override {}

	const us_info &info() const override { return info_; }
	int event_fd() const override { return pipe_r_; }

	bool get_frame(us_frame_info *fi, std::string *) override
	{
		uint8_t b;
		ssize_t n;

		do {
			n = read(pipe_r_, &b, 1);
		} while (n < 0 && errno == EINTR);

		if (n != 1)
			return false;
		std::atomic_thread_fence(std::memory_order_acquire);
		std::lock_guard<std::mutex> g(mu_);
		*fi = pending_;
		return true;
	}

	uint8_t *rf_bank(int bank) override
	{
		return (bank & 1) != 0 ? rf_b_.data() : rf_a_.data();
	}

	const uint8_t *pixel_bank(uint32_t frame_seq) const override
	{
		/* FRAME_SEQ is a completed-frame count, so the pixels of frame F
		 * are in bank (F - 1) & 1 (ADR-0003 amendment 2026-11-24). A
		 * wrapped F == 0 is bank 1, not "no frame": the daemon only
		 * asks for a bank it has accepted as a completion. */
		return US_BANK_OF_COMPLETED_FRAME(frame_seq) != 0u
			       ? pix_b_.data()
			       : pix_a_.data();
	}

	bool pixels_ready(uint32_t frame_seq) const override
	{
		return pix_ready_[US_BANK_OF_COMPLETED_FRAME(frame_seq)];
	}

	bool set_drops(uint32_t drops, std::string *) override
	{
		drops_ = drops;
		return true;
	}
	bool set_n_pw(uint32_t n_pw, std::string *err) override
	{
		if (fail_n_pw_) {
			if (err)
				*err = "injected SET_NPW failure";
			return false;
		}
		n_pw_ = n_pw;
		return true;
	}

	void fail_next_n_pw(bool fail) { fail_n_pw_ = fail; }
	void fail_next_angles(bool fail) { fail_angles_ = fail; }
	bool set_gain(uint32_t gain, std::string *) override
	{
		gain_ = gain;
		return true;
	}
	bool set_log_ref(uint32_t peak, std::string *) override
	{
		log_ref_ = peak;
		return true;
	}
	bool set_log_mode(uint32_t mode, std::string *) override
	{
		log_mode_ = mode;
		return true;
	}
	bool set_angles(const us_angle *angles, size_t n, std::string *) override
	{
		if (fail_angles_) {
			fail_angles_ = false;
			return false;
		}
		for (size_t i = 0; i < n && i < angles_.size(); ++i)
			angles_[i] = angles[i].theta_q21;
		n_angles_ = n;
		return true;
	}
	bool start(std::string *) override
	{
		std::lock_guard<std::mutex> g(mu_);

		if (fail_start_)
			return false;
		started_ = true;
		start_calls_++;
		if (strict_) {
			/* START arms the frame FRAME_SEQ names. The fabric may
			 * still be running the previous stream's frame (STOP
			 * does not reset the counter), so `busy` stays true
			 * either way. */
			strict_started_ = true;
			strict_pending_ = false;
			strict_have_last_ = false;
			strict_start_retry_ = true;
			strict_start_seq_ = fabric_seq_;
			strict_start_bank_ = fabric_seq_ & 1u;
			fabric_busy_ = true;
		}
		return true;
	}
	bool stop() override
	{
		std::lock_guard<std::mutex> g(mu_);

		if (fail_stop_)
			return false;
		started_ = false;
		stop_calls_++;
		if (strict_) {
			strict_started_ = false;
			strict_pending_ = false;
			strict_have_last_ = false;
			strict_start_retry_ = false;
			/* CONTROL=0 in the fabric does not reset FRAME_SEQ
			 * and does not abort the frame already running. */
		}
		return true;
	}

	bool peek_frame(us_frame_info *fi, std::string *) override
	{
		std::lock_guard<std::mutex> g(mu_);

		if (strict_) {
			memset(fi, 0, sizeof(*fi));
			fi->frame_seq = fabric_seq_;
			fi->n_pw = 1;
			return true;
		}
		if (!have_current_)
			return false;
		*fi = current_;
		return true;
	}

	Beamformer::ArmResult arm(const struct us_arm &req, std::string *) override
	{
		std::lock_guard<std::mutex> g(mu_);

		arms_.push_back(req);
		if (!arm_supported_)
			return ArmResult::Unsupported;
		if (strict_)
			return strict_arm(req);
		/* The driver owns the frame index and the now/next decision; the
		 * only thing this seam can check is the caller's own parity and
		 * an injected refusal. */
		if (arm_error_ || req.bank != (req.frame_seq & 1u) ||
		    req.write_bank != ((req.frame_seq + 1u) & 1u) ||
		    req.bank == req.write_bank)
			return ArmResult::Error;
		if (skip_next_arm_) {
			skip_next_arm_ = false;
			return ArmResult::Skipped;
		}
		return ArmResult::Armed;
	}

	void set_current(const us_frame_info &fi)
	{
		std::lock_guard<std::mutex> g(mu_);

		current_ = fi;
		have_current_ = true;
	}

	void support_arm(bool on) { std::lock_guard<std::mutex> g(mu_); arm_supported_ = on; }
	void fail_arm(bool on) { std::lock_guard<std::mutex> g(mu_); arm_error_ = on; }
	void skip_next_arm(bool on) { std::lock_guard<std::mutex> g(mu_); skip_next_arm_ = on; }
	size_t arm_calls() { std::lock_guard<std::mutex> g(mu_); return arms_.size(); }
	bool arm_at(size_t i, struct us_arm *out)
	{
		std::lock_guard<std::mutex> g(mu_);

		if (i >= arms_.size())
			return false;
		*out = arms_[i];
		return true;
	}
	bool last_arm(struct us_arm *out)
	{
		std::lock_guard<std::mutex> g(mu_);

		if (arms_.empty())
			return false;
		*out = arms_.back();
		return true;
	}

	void signal_frame(const us_frame_info &fi)
	{
		{
			std::lock_guard<std::mutex> g(mu_);

			pending_ = fi;
			current_ = fi;
			have_current_ = true;
		}
		std::atomic_thread_fence(std::memory_order_release);
		uint8_t b = 1;
		ssize_t n = write(pipe_w_, &b, 1);
		(void)n;
	}

	void set_pixels_ready(uint32_t seq, bool ready)
	{
		pix_ready_[US_BANK_OF_COMPLETED_FRAME(seq)] = ready;
	}

	void fill_pixels(uint32_t seq, uint8_t seed)
	{
		uint8_t *p = us::pixel_bank_offset(seq) != 0u ? pix_b_.data()
							     : pix_a_.data();

		for (size_t i = 0; i < US_DISP_PIX_BYTES; ++i)
			p[i] = static_cast<uint8_t>(i * 37u + seed);
		set_pixels_ready(seq, true);
	}

	/* ----------------------------------------------------------------- */
	/* Optional strict fabric model. It runs the driver's own
	 * us_arm_decision.h, so a test sees QUEUE/SKIP/TORN exactly as the
	 * kernel does, and it keeps FRAME_SEQ in step with completions.
	 * Legacy tests leave it off and keep the permissive seam above.     */
	/* ----------------------------------------------------------------- */
	void strict_fabric(bool on)
	{
		std::lock_guard<std::mutex> g(mu_);
		strict_ = on;
	}

	void init_strict_fabric(uint32_t seq, bool busy)
	{
		std::lock_guard<std::mutex> g(mu_);

		fabric_seq_ = seq;
		fabric_busy_ = busy;
		strict_started_ = false;
		strict_start_retry_ = false;
		strict_pending_ = false;
		strict_have_last_ = false;
		strict_start_seq_ = strict_start_bank_ = 0;
		strict_pending_seq_ = strict_pending_bank_ = 0;
		strict_last_seq_ = strict_last_bank_ = 0;
		torn_ = 0;
	}

	/* Deliver one FRAME_DONE: FRAME_SEQ advances, the pending ARM is
	 * consumed if its bank is the one the new frame reads, and the pixel
	 * bank of the completed frame is filled. */
	void complete_frame(uint8_t seed)
	{
		us_frame_info fi;
		uint32_t seq;

		memset(&fi, 0, sizeof(fi));
		{
			std::lock_guard<std::mutex> g(mu_);

			seq = strict_advance();
			fi.frame_seq = seq;
			fi.n_pw = 1;
			fi.angle_mask = 1;
		}
		fill_pixels(seq, seed);
		signal_frame(fi);
	}

	/* Advance FRAME_SEQ as if a completion fired but the daemon never saw
	 * the event (a lost GET_FRAME / a wrap through seq 0). */
	void lose_frame()
	{
		std::lock_guard<std::mutex> g(mu_);

		(void)strict_advance();
	}

	bool fabric_busy()
	{
		std::lock_guard<std::mutex> g(mu_);
		return fabric_busy_;
	}
	uint32_t torn_refusals()
	{
		std::lock_guard<std::mutex> g(mu_);
		return torn_;
	}
	size_t start_calls()
	{
		std::lock_guard<std::mutex> g(mu_);
		return start_calls_;
	}
	size_t stop_calls()
	{
		std::lock_guard<std::mutex> g(mu_);
		return stop_calls_;
	}
	void fail_start(bool on)
	{
		std::lock_guard<std::mutex> g(mu_);
		fail_start_ = on;
	}
	void fail_stop(bool on)
	{
		std::lock_guard<std::mutex> g(mu_);
		fail_stop_ = on;
	}

	us_info info_{};
	std::vector<uint8_t> rf_a_;
	std::vector<uint8_t> rf_b_;
	std::vector<uint8_t> pix_a_;
	std::vector<uint8_t> pix_b_;

	uint32_t drops_ = 0;
	uint32_t n_pw_ = 0;
	uint32_t gain_ = 0;
	uint32_t log_ref_ = 0;
	uint32_t log_mode_ = 0;
	bool fail_n_pw_ = false;
	bool fail_angles_ = false;
	size_t n_angles_ = 0;
	std::array<int32_t, US_ANGLES_MAX> angles_{};
	bool started_ = false;
	size_t start_calls_ = 0;
	size_t stop_calls_ = 0;
	bool fail_start_ = false;
	bool fail_stop_ = false;

	/* ADR-0004 arm-gate model. By default the mock behaves like a
	 * pre-ADR-0004 driver (ENOTTY) so every legacy test keeps the old
	 * cadence; a gated test opts in with support_arm(true). */
	std::mutex mu_;
	us_frame_info current_{};
	bool have_current_ = false;
	bool arm_supported_ = false;
	bool arm_error_ = false;
	bool skip_next_arm_ = false;
	std::vector<struct us_arm> arms_;

	/* Strict fabric model, off unless strict_fabric(true). */
	bool strict_ = false;
	uint32_t fabric_seq_ = 0;
	bool fabric_busy_ = false;
	bool strict_started_ = false;
	bool strict_start_retry_ = false;
	bool strict_pending_ = false;
	bool strict_have_last_ = false;
	uint32_t strict_start_seq_ = 0;
	uint32_t strict_start_bank_ = 0;
	uint32_t strict_pending_seq_ = 0;
	uint32_t strict_pending_bank_ = 0;
	uint32_t strict_last_seq_ = 0;
	uint32_t strict_last_bank_ = 0;
	uint32_t torn_ = 0;

private:
	/* Caller holds mu_. One FRAME_DONE: FRAME_SEQ advances and the queued
	 * ARM runs if its bank is the one the new frame reads. */
	uint32_t strict_advance()
	{
		uint32_t seq = ++fabric_seq_;

		fabric_busy_ = false;
		if (strict_pending_) {
			strict_pending_ = false;
			if (strict_pending_bank_ == (seq & 1u)) {
				strict_have_last_ = true;
				strict_last_seq_ = strict_pending_seq_;
				strict_last_bank_ = strict_pending_bank_;
				fabric_busy_ = true;
			}
		}
		return seq;
	}

	/* Caller holds mu_. Mirrors the driver's ARM ioctl switch. */
	Beamformer::ArmResult strict_arm(const struct us_arm &req)
	{
		struct us_arm_state st;
		struct us_arm_request areq;

		memset(&st, 0, sizeof(st));
		st.started = strict_started_;
		st.idle = !fabric_busy_;
		st.have_last_arm = strict_have_last_;
		st.arm_pending = strict_pending_;
		st.start_retry_armed = strict_start_retry_;
		st.last_arm_seq = strict_last_seq_;
		st.last_arm_bank = strict_last_bank_;
		st.pending_seq = strict_pending_seq_;
		st.pending_bank = strict_pending_bank_;
		st.start_retry_seq = strict_start_seq_;
		st.start_retry_bank = strict_start_bank_;
		st.fabric_seq = fabric_seq_;

		areq.frame_seq = req.frame_seq;
		areq.bank = req.bank;
		areq.write_bank = req.write_bank;

		switch (us_arm_decide(&areq, &st)) {
		case US_ARM_START_RETRY:
			strict_start_retry_ = false;
			return ArmResult::Armed;
		case US_ARM_RETRY:
			return ArmResult::Armed;
		case US_ARM_ARM_NOW:
			strict_start_retry_ = false;
			strict_pending_ = false;
			strict_have_last_ = true;
			strict_last_seq_ = req.frame_seq;
			strict_last_bank_ = req.bank;
			fabric_busy_ = true;
			return ArmResult::Armed;
		case US_ARM_SKIP:
			return ArmResult::Skipped;
		case US_ARM_QUEUE:
			strict_start_retry_ = false;
			strict_pending_ = true;
			strict_pending_seq_ = req.frame_seq;
			strict_pending_bank_ = req.bank;
			return ArmResult::Armed;
		case US_ARM_TORN:
			torn_++;
			return ArmResult::Error;
		case US_ARM_INVALID:
		default:
			return ArmResult::Error;
		}
	}

	int pipe_r_ = -1;
	int pipe_w_ = -1;
	us_frame_info pending_{};
	std::array<bool, US_BANK_COUNT> pix_ready_{ false, false };
};

/* --------------------------------------------------------------------- */
/* Shared block helpers                                                  */
/* --------------------------------------------------------------------- */
void publish_telemetry(std::vector<uint8_t> &block,
		       const struct us_tracker_telemetry &tel)
{
	auto *t = reinterpret_cast<volatile struct us_tracker_telemetry *>(
		block.data() + US_TRACKER_SHARED_OFFSET);

	t->seq = 1u;	/* odd: write in flight */
	__sync_synchronize();
	t->magic = tel.magic;
	t->version = tel.version;
	t->frame_seq = tel.frame_seq;
	t->frames_tracked = tel.frames_tracked;
	t->frames_missed = tel.frames_missed;
	t->flags = tel.flags;
	t->diameter_q6 = tel.diameter_q6;
	t->anterior_depth_q6 = tel.anterior_depth_q6;
	t->posterior_depth_q6 = tel.posterior_depth_q6;
	t->wall_velocity_q6 = tel.wall_velocity_q6;
	t->lumen_velocity_q6 = tel.lumen_velocity_q6;
	t->jitter_us_last = tel.jitter_us_last;
	t->jitter_us_mean = tel.jitter_us_mean;
	t->jitter_us_max = tel.jitter_us_max;
	t->interval_us_last = tel.interval_us_last;
	t->quality_q8 = tel.quality_q8;
	t->peak_env = tel.peak_env;
	t->scan_us = tel.scan_us;
	t->ant_peak = tel.ant_peak;
	t->post_peak = tel.post_peak;
	t->noise_floor = tel.noise_floor;
	t->timer_hz = tel.timer_hz;
	t->control_seq = tel.control_seq;
	t->ant_z = tel.ant_z;
	t->post_z = tel.post_z;
	t->total_us = tel.total_us;
	t->period_us = tel.period_us;
	t->word_ns = tel.word_ns;
	t->line_ns = tel.line_ns;
	t->roi_cost = tel.roi_cost;
	t->roi_x0 = tel.roi_x0;
	t->roi_x1 = tel.roi_x1;
	t->roi_z0 = tel.roi_z0;
	t->roi_z1 = tel.roi_z1;
	t->roi_xstep = tel.roi_xstep;
	t->roi_smooth = tel.roi_smooth;
	t->use_lines = tel.use_lines;
	__sync_synchronize();
	t->seq = 2u;	/* even: snapshot is complete */
}

const volatile struct us_tracker_control *mailbox(const std::vector<uint8_t> &b)
{
	return reinterpret_cast<const volatile struct us_tracker_control *>(
		b.data() + US_TRACKER_CTRL_OFFSET);
}

struct us_disp_ctrl make_control(uint16_t seq, uint8_t n_pw)
{
	struct us_disp_ctrl c;

	memset(&c, 0, sizeof(c));
	c.magic = US_DISP_CTRL_MAGIC;
	c.version = US_DISP_CTRL_VERSION;
	c.type = US_DISP_CTRL_SET;
	c.len = US_DISP_CTRL_LEN;
	c.seq = seq;
	c.n_pw = n_pw;
	c.gain_shift = 3;
	c.debug_x2 = 0;
	c.log_ref_peak = 12345;
	c.roi_x0 = 112;
	c.roi_x1 = 143;
	c.roi_z0 = 96;
	c.roi_z1 = 384;
	c.roi_ant0 = 96;
	c.roi_ant1 = 200;
	c.roi_post0 = 280;
	c.roi_post1 = 384;
	c.roi_min_span = 24;
	c.roi_max_span = 288;
	c.roi_min_contrast_q8 = 320;
	c.roi_xstep = 2;
	c.roi_smooth = 7;
	for (uint32_t i = 0; i < US_ANGLES_MAX; ++i)
		c.theta_q21[i] = (i == 0) ? 1000 : 0;
	return c;
}

/* --------------------------------------------------------------------- */
/* Socket helpers                                                        */
/* --------------------------------------------------------------------- */
int connect_tcp(uint16_t port)
{
	int fd = socket(AF_INET, SOCK_STREAM | SOCK_CLOEXEC, 0);
	struct sockaddr_in sa;
	struct timeval tv;

	if (fd < 0)
		return -1;
	memset(&sa, 0, sizeof(sa));
	sa.sin_family = AF_INET;
	sa.sin_port = htons(port);
	(void)inet_pton(AF_INET, "127.0.0.1", &sa.sin_addr);
	if (connect(fd, reinterpret_cast<sockaddr *>(&sa), sizeof(sa)) != 0) {
		close(fd);
		return -1;
	}
	tv.tv_sec = 3;
	tv.tv_usec = 0;
	(void)setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
	return fd;
}

int udp_client(uint16_t *port)
{
	int fd = socket(AF_INET, SOCK_DGRAM | SOCK_CLOEXEC, 0);
	struct sockaddr_in sa;
	struct timeval tv;
	int rcvbuf = 2 << 20;

	if (fd < 0)
		return -1;
	memset(&sa, 0, sizeof(sa));
	sa.sin_family = AF_INET;
	sa.sin_port = 0;
	(void)inet_pton(AF_INET, "127.0.0.1", &sa.sin_addr);
	if (bind(fd, reinterpret_cast<sockaddr *>(&sa), sizeof(sa)) != 0) {
		close(fd);
		return -1;
	}
	socklen_t sl = sizeof(sa);
	(void)getsockname(fd, reinterpret_cast<sockaddr *>(&sa), &sl);
	*port = ntohs(sa.sin_port);
	(void)setsockopt(fd, SOL_SOCKET, SO_RCVBUF, &rcvbuf, sizeof(rcvbuf));
	tv.tv_sec = 3;
	tv.tv_usec = 0;
	(void)setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
	return fd;
}

bool send_to(int fd, uint16_t port, const void *data, size_t len)
{
	struct sockaddr_in sa;

	memset(&sa, 0, sizeof(sa));
	sa.sin_family = AF_INET;
	sa.sin_port = htons(port);
	(void)inet_pton(AF_INET, "127.0.0.1", &sa.sin_addr);
	return sendto(fd, data, len, 0, reinterpret_cast<sockaddr *>(&sa),
		      sizeof(sa)) == static_cast<ssize_t>(len);
}

bool read_exact(int fd, void *buf, size_t len)
{
	uint8_t *p = static_cast<uint8_t *>(buf);
	size_t got = 0;

	while (got < len) {
		ssize_t n = recv(fd, p + got, len - got, 0);

		if (n < 0) {
			if (errno == EINTR)
				continue;
			return false;
		}
		if (n == 0)
			return false;
		got += static_cast<size_t>(n);
	}
	return true;
}

bool read_frame_record(int fd, struct us_disp_frame_hdr *h,
		       std::vector<uint8_t> *pix)
{
	if (!read_exact(fd, h, sizeof(*h)))
		return false;
	us_disp_frame_hdr_ntoh(h);
	pix->resize(US_DISP_PIX_BYTES);
	return read_exact(fd, pix->data(), pix->size());
}

bool send_control_tcp(int fd, const struct us_disp_ctrl &c, bool split)
{
	struct us_disp_ctrl wire = c;

	us_disp_ctrl_hton(&wire);
	if (!split)
		return send(fd, &wire, sizeof(wire), MSG_NOSIGNAL) ==
		       static_cast<ssize_t>(sizeof(wire));

	/* Two writes: the daemon has to reassemble the 80-byte packet from a
	 * TCP stream, not assume one recv() equals one control message. */
	if (send(fd, &wire, 17, MSG_NOSIGNAL) != 17)
		return false;
	return send(fd, reinterpret_cast<uint8_t *>(&wire) + 17,
		    sizeof(wire) - 17, MSG_NOSIGNAL) ==
	       static_cast<ssize_t>(sizeof(wire) - 17);
}

/* --------------------------------------------------------------------- */
/* RF source                                                             */
/* --------------------------------------------------------------------- */
void send_rf_angle(int fd, uint16_t port, uint32_t frame_seq,
		   uint8_t n_pw, uint8_t angle)
{
	std::vector<uint8_t> payload(us::kRfBytesPerAngle);
	std::vector<uint8_t> pkt(us::kRfHdrLen + us::kRfDataMax);

	us::make_test_pattern(frame_seq, angle, payload.data());

	for (size_t i = 0; i < us::kPktPerAngle; ++i) {
		size_t off = i * us::kRfDataMax;
		size_t len = std::min(us::kRfDataMax,
				      us::kRfBytesPerAngle - off);
		struct us::RfPktHdr h;

		memset(&h, 0, sizeof(h));
		h.magic = us::kRfMagic;
		h.version = us::kRfVersion;
		h.flags = (i + 1 == us::kPktPerAngle)
				  ? us::kFlagLastPkt
				  : 0u;
		if (angle + 1 == n_pw && i + 1 == us::kPktPerAngle)
			h.flags |= us::kFlagFrameEnd;
		h.frame_seq = frame_seq;
		h.angle = angle;
		h.n_pw = n_pw;
		h.pkt_index = static_cast<uint16_t>(i);
		h.pkt_count = static_cast<uint16_t>(us::kPktPerAngle);
		h.payload_len = static_cast<uint16_t>(len);
		h.byte_offset = static_cast<uint32_t>(off);
		h.n_ax = us::kSamples;
		h.n_el = us::kElements;
		us::rf_hdr_hton(&h);

		memcpy(pkt.data(), &h, sizeof(h));
		memcpy(pkt.data() + sizeof(h), payload.data() + off, len);
		if (!send_to(fd, port, pkt.data(), sizeof(h) + len)) {
			printf("FAIL: sendto RF packet %zu\n", i);
			failures++;
			return;
		}
		/* The host caps SO_RCVBUF at ~212 KB (18% of one angle), and
		 * qemu-arm is much slower than native. Pacing every 16 datagrams
		 * keeps the test deterministic on both without weakening the
		 * receiver's real 8 MiB request. */
		if ((i & 15u) == 15u && i + 1 < us::kPktPerAngle)
			std::this_thread::sleep_for(std::chrono::milliseconds(1));
	}
}

/* One well-formed datagram of the *next* frame. The receiver publishes a frame
 * as soon as its last angle lands, so this only exercises the frame-transition
 * path (delta == 1); it is kept as a valid datagram rather than a short one so
 * that it is never rejected as `bad`.
 *
 * The wire format fixes chunk 0 at byte offset 0 with kRfDataMax bytes, and an
 * undersized one fails validation (payload_len != the length its pkt_index
 * implies) - which is what the receiver's validation is for. */
void kick_next_frame(int fd, uint16_t port, uint32_t frame_seq)
{
	std::vector<uint8_t> pkt(us::kRfHdrLen + us::kRfDataMax);
	struct us::RfPktHdr h;

	memset(&h, 0, sizeof(h));
	h.magic = us::kRfMagic;
	h.version = us::kRfVersion;
	h.frame_seq = frame_seq;
	h.angle = 0;
	h.n_pw = 1;
	h.pkt_index = 0;
	h.pkt_count = static_cast<uint16_t>(us::kPktPerAngle);
	h.payload_len = static_cast<uint16_t>(us::kRfDataMax);
	h.byte_offset = 0;
	h.n_ax = us::kSamples;
	h.n_el = us::kElements;
	us::rf_hdr_hton(&h);
	memcpy(pkt.data(), &h, sizeof(h));
	memset(pkt.data() + sizeof(h), 0x5A, us::kRfDataMax);
	(void)send_to(fd, port, pkt.data(), sizeof(h) + us::kRfDataMax);
}

/* --------------------------------------------------------------------- */
/* Tests                                                                 */
/* --------------------------------------------------------------------- */
us::Daemon::Config one_frame_cfg()
{
	us::Daemon::Config cfg;

	cfg.frames = 1;
	cfg.poll_timeout_ms = 50;
	cfg.verbose = false;
	cfg.start_beamformer = true;
	return cfg;
}

void test_header_contract(void)
{
	struct us_disp_frame_hdr h;
	struct us_disp_ctrl c;
	struct us_disp_chunk_hdr k;

	printf("== wire header contract\n");

	CHECK_EQ(sizeof(struct us_disp_frame_hdr), 96u);
	CHECK_EQ(sizeof(struct us_disp_ctrl), 80u);
	CHECK_EQ(sizeof(struct us_disp_chunk_hdr), 32u);
	CHECK_EQ(US_DISP_PIX_BYTES, 196608u);
	CHECK_EQ(US_DISP_RECORD_BYTES, 196704u);
	CHECK_EQ(US_DISP_UDP_CHUNKS, 137u);
	CHECK_EQ(sizeof(struct us_tracker_telemetry), 128u);
	CHECK_EQ(sizeof(struct us_tracker_control), 64u);
	CHECK_EQ(US_TRACKER_SHARED_OFFSET + 128u <= US_CORE1_SHARED_SIZE, 1);
	CHECK_EQ(US_TRACKER_CTRL_OFFSET + 64u <= US_CORE1_SHARED_SIZE, 1);

	memset(&h, 0, sizeof(h));
	h.magic = US_DISP_MAGIC;
	h.version = US_DISP_VERSION;
	h.hdr_len = US_DISP_HDR_LEN;
	h.frame_seq = 0x01020304u;
	h.width = US_DISP_WIDTH;
	h.height = US_DISP_HEIGHT;
	h.lumen_diameter_q6 = -400;
	h.payload_bytes = US_DISP_PIX_BYTES;
	us_disp_frame_hdr_hton(&h);
	CHECK_EQ(us_disp_ntoh32(h.magic), US_DISP_MAGIC);
	CHECK_EQ(us_disp_ntohs16(h.width), US_DISP_WIDTH);
	CHECK_EQ(us_disp_ntoh32(h.frame_seq), 0x01020304u);
	CHECK_EQ((int32_t)us_disp_ntoh32(static_cast<uint32_t>(h.lumen_diameter_q6)),
		 -400);
	us_disp_frame_hdr_ntoh(&h);
	CHECK_EQ(h.lumen_diameter_q6, -400);
	CHECK_EQ(h.payload_bytes, US_DISP_PIX_BYTES);

	memset(&c, 0, sizeof(c));
	c.magic = US_DISP_CTRL_MAGIC;
	c.roi_x0 = 0x1234;
	c.theta_q21[4] = -1234567;
	us_disp_ctrl_hton(&c);
	CHECK_EQ(us_disp_ntohs16(c.roi_x0), 0x1234u);
	CHECK_EQ((int32_t)us_disp_ntoh32(static_cast<uint32_t>(c.theta_q21[4])),
		 -1234567);
	us_disp_ctrl_ntoh(&c);

	memset(&k, 0, sizeof(k));
	k.magic = US_DISP_CHUNK_MAGIC;
	k.byte_offset = 1440;
	us_disp_chunk_hdr_hton(&k);
	CHECK_EQ(us_disp_ntoh32(k.byte_offset), 1440u);

	CHECK_EQ(us_disp_crc32("123456789", 9), 0xCBF43926u);
}

void test_seqlock_and_mailbox(void)
{
	std::vector<uint8_t> block(US_CORE1_SHARED_SIZE, 0);
	us::SharedTelemetry shm;
	struct us_tracker_telemetry tel;
	struct us_tracker_telemetry got;
	struct us_disp_ctrl ctrl;
	uint32_t seq = 0;

	printf("== telemetry seqlock and ROI mailbox\n");

	shm.attach(block.data(), block.size());
	CHECK(shm.attached());

	memset(&tel, 0, sizeof(tel));
	tel.magic = US_TRACKER_SHARED_MAGIC;
	tel.version = US_TRACKER_SHARED_VERSION;
	tel.frame_seq = 77;
	tel.diameter_q6 = 400;
	tel.flags = US_TRACK_FLAG_ANT_FOUND | US_TRACK_FLAG_POST_FOUND;
	tel.scan_us = 47000;
	tel.total_us = 47123;
	tel.period_us = 17200;
	tel.word_ns = 1100;
	tel.line_ns = 1100;
	tel.roi_cost = 4880;
	tel.roi_x0 = 112;
	tel.roi_x1 = 143;
	tel.roi_z0 = 320;
	tel.roi_z1 = 620;
	tel.roi_xstep = 2;
	tel.roi_smooth = 7;
	tel.use_lines = 1;
	publish_telemetry(block, tel);

	CHECK(shm.read(&got));
	CHECK_EQ(got.frame_seq, 77u);
	CHECK_EQ(got.diameter_q6, 400);
	CHECK_EQ(got.flags, 3u);
	/* Version 2 diagnostics survive the seqlock copy; a reader that only
	 * copied the v1 fields would publish zeros for the ROI/cost. */
	CHECK_EQ(got.scan_us, 47000u);
	CHECK_EQ(got.period_us, 17200u);
	CHECK_EQ(got.roi_cost, 4880u);
	CHECK_EQ(got.roi_z0, 320u);
	CHECK_EQ(got.roi_z1, 620u);
	CHECK_EQ(got.use_lines, 1u);

	/* Odd seq: a writer is mid-update and the reader must refuse. */
	reinterpret_cast<volatile struct us_tracker_telemetry *>(
		block.data() + US_TRACKER_SHARED_OFFSET)->seq = 3u;
	CHECK(!shm.read(&got));

	ctrl = make_control(1, 1);
	CHECK(shm.write_control(ctrl, &seq, nullptr));
	CHECK_EQ(seq, 1u);
	CHECK_EQ(mailbox(block)->magic, US_TRACKER_CTRL_MAGIC);
	CHECK_EQ(mailbox(block)->seq, 1u);
	CHECK_EQ(mailbox(block)->roi_z0, 96u);
	CHECK_EQ(mailbox(block)->roi_x1, 143u);
	CHECK_EQ(mailbox(block)->applied_seq, 0u);

	CHECK(shm.write_control(ctrl, &seq, nullptr));
	CHECK_EQ(seq, 2u);
	CHECK_EQ(mailbox(block)->seq, 2u);

	/* Core 1 acknowledges asynchronously; the daemon must be able to read
	 * applied_seq/status without touching the command fields. */
	reinterpret_cast<volatile struct us_tracker_control *>(
		block.data() + US_TRACKER_CTRL_OFFSET)->applied_seq = 2u;
	reinterpret_cast<volatile struct us_tracker_control *>(
		block.data() + US_TRACKER_CTRL_OFFSET)->status =
		US_TRACK_CFG_OK;
	CHECK_EQ(shm.applied_seq(), 2u);
	CHECK_EQ(shm.status(), US_TRACK_CFG_OK);
}

/*
 * G4: 'USTK' alone is not proof of life. core1_main() publishes the telemetry
 * magic, so a core that asserts afterwards (halt_reason = 2) leaves the magic
 * set with stale fields. Before this check existed, a halted Core 1 reported
 * telemetry_valid > 0 with peak_env = 0 and tel_frame_seq = 0 (see
 * docs/BENCH_LOG.md).
 */
void test_halted_core_is_not_telemetry(void)
{
	std::vector<uint8_t> block(US_CORE1_SHARED_SIZE, 0);
	us::SharedTelemetry shm;
	us::SharedTelemetry tiny;
	struct us_tracker_telemetry tel;
	struct us_tracker_telemetry got;
	volatile struct core1_shared *sh =
		reinterpret_cast<volatile struct core1_shared *>(block.data());
	uint32_t why = 0;

	printf("== halted Core 1 is not telemetry\n");

	shm.attach(block.data(), block.size());

	memset(&tel, 0, sizeof(tel));
	tel.magic = US_TRACKER_SHARED_MAGIC;
	tel.version = US_TRACKER_SHARED_VERSION;
	tel.frame_seq = 12;
	tel.peak_env = 4096;

	/* Healthy: magic set, halt_reason none. */
	sh->magic = CORE1_SHARED_BLOCK_MAGIC;
	sh->halt_reason = CORE1_HALT_NONE;
	publish_telemetry(block, tel);
	CHECK(shm.read(&got));
	CHECK_EQ(got.frame_seq, 12u);
	CHECK_EQ(got.peak_env, 4096u);
	CHECK(!shm.attached_halted(&why));

	/* core1_main() asserted after the magic was published. */
	sh->halt_reason = CORE1_HALT_ASSERT;
	CHECK(!shm.read(&got));
	CHECK(shm.attached_halted(&why));
	CHECK_EQ(why, CORE1_HALT_ASSERT);

	/* A mapping too small to hold halt_reason cannot claim to be valid. */
	tiny.attach(block.data(), offsetof(struct core1_shared, halt_reason));
	CHECK(!tiny.read(&got));

	/* Reloaded and healthy again: readable, and the reason is reported as
	 * none rather than as a stale halt. */
	sh->halt_reason = CORE1_HALT_NONE;
	CHECK(shm.read(&got));
	CHECK_EQ(got.peak_env, 4096u);
	CHECK(!shm.attached_halted(nullptr));
}

void test_control_without_shared(void)
{
	MockBeamformer bf;
	us::UdpRfReceiver rx;
	us::SharedTelemetry shm;
	us::FrameLink link;
	us::Daemon daemon(one_frame_cfg(), bf, rx, shm, link);
	struct us_disp_ctrl ctrl;
	struct us_disp_ctrl ack;

	printf("== control without /dev/mem\n");

	ctrl = make_control(4, 1);
	CHECK(daemon.apply_control(ctrl, &ack));
	CHECK((ack.flags & US_DISP_ACK_OK) != 0u);
	CHECK((ack.flags & US_DISP_ACK_NO_SHARED) != 0u);
	CHECK_EQ(ack.n_pw, 1u);
	CHECK_EQ(bf.n_pw_, 1u);
	CHECK_EQ(bf.gain_, 3u);

	ctrl.n_pw = 2;	/* not in {1,3,5} */
	CHECK(daemon.apply_control(ctrl, &ack));
	CHECK((ack.flags & US_DISP_ACK_BAD_FIELD) != 0u);

	ctrl = make_control(5, 1);
	ctrl.roi_x1 = 999;	/* outside the 256-pixel lateral grid */
	CHECK(daemon.apply_control(ctrl, &ack));
	CHECK((ack.flags & US_DISP_ACK_ROI_INVALID) != 0u);

	ctrl = make_control(6, 1);
	ctrl.roi_ant1 = ctrl.roi_post0;	/* overlapping wall windows */
	CHECK(daemon.apply_control(ctrl, &ack));
	CHECK((ack.flags & US_DISP_ACK_ROI_INVALID) != 0u);
}

/*
 * C1: the frame the fabric completes first runs against LOG_REF_PEAK = 0, has
 * no in-frame fallback and saturates every pixel to 255. FRAME_SEQ == 1 is
 * therefore a calibration frame, and the daemon must drop it before it reaches
 * the wire. The device is a mock, but the decision is the daemon's, so this is
 * the real test of the rule.
 */
void test_calibration_frame_discarded(void)
{
	MockBeamformer bf;
	us::UdpRfReceiver rx;
	us::SharedTelemetry shm;
	us::FrameLink link;
	us::FrameLink::Config lcfg;
	std::atomic<int> rc(-99);
	us::Daemon::Config cfg = one_frame_cfg();
	struct us_disp_frame_hdr h;
	us_frame_info fi;
	std::string e;

	printf("== C1: FRAME_SEQ 1 is a calibration frame, not an image\n");

	CHECK_EQ(us::frame_is_calibration(US_FRAME_SEQ_CALIBRATION), true);
	CHECK_EQ(us::frame_is_calibration(2u), false);
	CHECK_EQ(us::frame_seq_valid(US_FRAME_SEQ_INVALID), false);

	lcfg.transport = us::FrameLink::Transport::Tcp;
	lcfg.bind_addr = "127.0.0.1";
	lcfg.port = 0;
	CHECK(link.open(lcfg, &e));

	us::Daemon daemon(cfg, bf, rx, shm, link);
	std::thread runner([&] { rc = daemon.run(); });

	int cli = connect_tcp(link.port());
	CHECK(cli >= 0);

	bf.fill_pixels(1, 0xFF);	/* what a saturated frame looks like */
	bf.fill_pixels(2, 0x22);

	memset(&fi, 0, sizeof(fi));
	fi.frame_seq = 1;
	fi.n_pw = 1;
	fi.angle_mask = 1;
	bf.signal_frame(fi);
	CHECK(wait_for([&] { return daemon.stats().frames_calibration >= 1; }, 5000));
	CHECK_EQ(daemon.stats().frames_exported, 0u);

	memset(&fi, 0, sizeof(fi));
	fi.frame_seq = 2;
	fi.n_pw = 1;
	fi.angle_mask = 1;
	bf.signal_frame(fi);

	CHECK(read_exact(cli, &h, sizeof(h)));
	us_disp_frame_hdr_ntoh(&h);
	CHECK_EQ(h.magic, US_DISP_MAGIC);
	CHECK_EQ(h.frame_seq, 2u);

	std::vector<uint8_t> pix(US_DISP_PIX_BYTES);

	CHECK(read_exact(cli, pix.data(), pix.size()));
	CHECK_EQ(us_disp_crc32(pix.data(), pix.size()), h.payload_crc32);
	for (size_t i = 0; i < pix.size(); i += 4093)
		CHECK_EQ(pix[i], static_cast<uint8_t>(i * 37u + 0x22));

	runner.join();
	CHECK_EQ(rc.load(), 0);
	CHECK_EQ(daemon.stats().frames_exported, 1u);
	CHECK_EQ(daemon.stats().frames_calibration, 1u);
	close(cli);
}

/*
 * C2: FRAME_SEQ counts completed frames, so the frame of record is FRAME_SEQ-1
 * and its pixel bank is (FRAME_SEQ - 1) & 1. Consecutive frames must therefore
 * alternate banks starting at PIX_A for FRAME_SEQ = 1: 2 -> PIX_B, 3 -> PIX_A.
 * The two banks are filled with different patterns, so selecting FRAME_SEQ & 1
 * (the defect) returns the other frame's pixels and fails here.
 */
void test_completed_bank_phase(void)
{
	MockBeamformer bf;
	us::UdpRfReceiver rx;
	us::SharedTelemetry shm;
	us::FrameLink link;
	us::FrameLink::Config lcfg;
	std::atomic<int> rc(-99);
	us::Daemon::Config cfg = one_frame_cfg();
	struct us_disp_frame_hdr h;
	us_frame_info fi;
	std::string e;

	printf("== C2: completed-bank phase (FRAME_SEQ - 1) & 1\n");

	/* The rule itself, at compile time in uapi_abi_test and here as values:
	 * FRAME_SEQ 1 -> bank 0, 2 -> 1, 3 -> 0, 4 -> 1. */
	CHECK_EQ(US_BANK_OF_COMPLETED_FRAME(1u), 0u);
	CHECK_EQ(US_BANK_OF_COMPLETED_FRAME(2u), 1u);
	CHECK_EQ(US_BANK_OF_COMPLETED_FRAME(3u), 0u);
	CHECK_EQ(US_BANK_OF_COMPLETED_FRAME(4u), 1u);
	CHECK_EQ(us::pixel_bank_offset(2u), US_POOL_PIX_BANK_BYTES);
	CHECK_EQ(us::pixel_bank_offset(3u), 0u);

	cfg.frames = 2;
	lcfg.transport = us::FrameLink::Transport::Tcp;
	lcfg.bind_addr = "127.0.0.1";
	lcfg.port = 0;
	CHECK(link.open(lcfg, &e));

	us::Daemon daemon(cfg, bf, rx, shm, link);
	std::thread runner([&] { rc = daemon.run(); });

	int cli = connect_tcp(link.port());
	CHECK(cli >= 0);

	/* FRAME_SEQ 2 is bank 1 and FRAME_SEQ 3 is bank 0, with different
	 * payloads, so a consumer that picks the bank from FRAME_SEQ itself reads
	 * the wrong one of the two and the byte compare fails. */
	bf.fill_pixels(2, 0xA1);
	bf.fill_pixels(3, 0xB3);

	std::vector<uint8_t> pix(US_DISP_PIX_BYTES);
	const uint32_t seqs[] = { 2u, 3u };
	const uint8_t seeds[] = { 0xA1u, 0xB3u };

	for (size_t f = 0; f < 2; ++f) {
		memset(&fi, 0, sizeof(fi));
		fi.frame_seq = seqs[f];
		fi.n_pw = 1;
		fi.angle_mask = 1;
		bf.signal_frame(fi);

		memset(&h, 0, sizeof(h));
		CHECK(read_exact(cli, &h, sizeof(h)));
		us_disp_frame_hdr_ntoh(&h);
		CHECK_EQ(h.magic, US_DISP_MAGIC);
		CHECK_EQ(h.frame_seq, seqs[f]);
		CHECK(read_exact(cli, pix.data(), pix.size()));
		CHECK_EQ(us_disp_crc32(pix.data(), pix.size()), h.payload_crc32);
		for (size_t i = 0; i < pix.size(); i += 4093)
			CHECK_EQ(pix[i], static_cast<uint8_t>(i * 37u + seeds[f]));
	}

	runner.join();
	CHECK_EQ(rc.load(), 0);
	CHECK_EQ(daemon.stats().frames_exported, 2u);
	CHECK_EQ(daemon.stats().frames_calibration, 0u);
	close(cli);
}

void test_tcp_loopback(void)
{
	MockBeamformer bf;
	std::string e;
	std::vector<uint8_t> shared(US_CORE1_SHARED_SIZE, 0);
	us::SharedTelemetry shm;
	us::UdpRfReceiver rx;
	us::FrameLink link;
	us::FrameLink::Config lcfg;
	std::atomic<int> rc(-99);
	struct us_disp_ctrl ctrl;
	struct us_disp_ctrl ack;
	struct us_tracker_telemetry tel;

	printf("== TCP loopback: RF UDP -> mock pools -> display frame\n");

	CHECK(bf.open(&e));
	shm.attach(shared.data(), shared.size());

	memset(&tel, 0, sizeof(tel));
	tel.magic = US_TRACKER_SHARED_MAGIC;
	tel.version = US_TRACKER_SHARED_VERSION;
	tel.frame_seq = 1;
	tel.frames_tracked = 9;
	tel.frames_missed = 2;
	tel.flags = US_TRACK_FLAG_ANT_FOUND | US_TRACK_FLAG_POST_FOUND |
		    US_TRACK_FLAG_MOTION_VALID;
	tel.diameter_q6 = 400;
	tel.anterior_depth_q6 = 695;
	tel.posterior_depth_q6 = 1095;
	tel.wall_velocity_q6 = -25;
	tel.lumen_velocity_q6 = 50;
	tel.jitter_us_last = 7;
	tel.jitter_us_mean = 5;
	tel.jitter_us_max = 11;
	tel.interval_us_last = 40000;
	tel.quality_q8 = 200;
	tel.peak_env = 123456;
	tel.scan_us = 123;
	tel.ant_peak = 50000;
	tel.post_peak = 45000;
	tel.noise_floor = 10000;
	tel.timer_hz = 400000000u;
	tel.ant_z = 150;
	tel.post_z = 310;
	publish_telemetry(shared, tel);

	lcfg.transport = us::FrameLink::Transport::Tcp;
	lcfg.bind_addr = "127.0.0.1";
	lcfg.port = 0;
	CHECK(link.open(lcfg, &e));

	us::UdpRfReceiver::Config rcfg;

	rcfg.bind_addr = "127.0.0.1";
	rcfg.port = 0;
	rcfg.rcvbuf = us::kRcvbufFloor;
	rcfg.realtime_priority = 0;
	CHECK(rx.open(rcfg, &e));
	rx.attach_arena(bf.rf_bank(0), bf.rf_bank(1));

	us::Daemon daemon(one_frame_cfg(), bf, rx, shm, link);
	std::thread runner([&] { rc = daemon.run(); });

	int cli = connect_tcp(link.port());
	CHECK(cli >= 0);

	/* Control first, in two TCP writes, and read the ACK before the frame
	 * so the stream cannot be ambiguous. */
	ctrl = make_control(7, 1);
	CHECK(send_control_tcp(cli, ctrl, true));
	CHECK(read_exact(cli, &ack, sizeof(ack)));
	us_disp_ctrl_ntoh(&ack);
	CHECK_EQ(ack.magic, US_DISP_CTRL_MAGIC);
	CHECK_EQ(ack.type, US_DISP_CTRL_ACK);
	CHECK((ack.flags & US_DISP_ACK_OK) != 0u);
	CHECK_EQ(ack.seq, 7u);
	CHECK_EQ(ack.n_pw, 1u);
	CHECK_EQ(ack.gain_shift, 3u);
	CHECK_EQ(ack.log_ref_peak, 12345u);
	CHECK_EQ(ack.roi_x0, 112u);
	CHECK_EQ(ack.roi_x1, 143u);
	CHECK_EQ(ack.roi_z0, 96u);
	CHECK_EQ(ack.roi_z1, 384u);
	CHECK_EQ(ack.theta_q21[0], 1000);
	CHECK_EQ(mailbox(shared)->seq, 1u);
	CHECK_EQ(mailbox(shared)->roi_post1, 384u);
	CHECK_EQ(bf.n_pw_, 1u);
	CHECK_EQ(bf.gain_, 3u);
	CHECK_EQ(bf.log_ref_, 12345u);
	CHECK_EQ(bf.log_mode_, 0u);
	CHECK_EQ(bf.n_angles_, 1u);
	CHECK_EQ(bf.angles_[0], 1000);

	/* A failed ioctl must not be committed to the daemon's cached state:
	 * the ACK reports the old n_pw plus BAD_FIELD, so a client cannot
	 * believe a compounding depth the fabric never took, and a later
	 * failure does not overwrite gain/log fields either. */
	bf.fail_next_n_pw(true);
	{
		struct us_disp_ctrl c2 = make_control(8, 3);
		struct us_disp_ctrl a2;

		CHECK(send_control_tcp(cli, c2, false));
		CHECK(read_exact(cli, &a2, sizeof(a2)));
		us_disp_ctrl_ntoh(&a2);
		CHECK_EQ(a2.seq, 8u);
		CHECK((a2.flags & US_DISP_ACK_BAD_FIELD) != 0u);
		CHECK_EQ(a2.n_pw, 1u);
		CHECK_EQ(bf.n_pw_, 1u);
		CHECK_EQ(bf.gain_, 3u);
	}
	bf.fail_next_n_pw(false);

	bf.fill_pixels(2, 0x11);

	uint16_t local_port = 0;
	int rf_sock = udp_client(&local_port);
	CHECK(rf_sock >= 0);

	send_rf_angle(rf_sock, rx.port(), 1, 1, 0);
	kick_next_frame(rf_sock, rx.port(), 2);
	CHECK(wait_for([&] { return rx.stats().frames_complete >= 1; }, 10000));
	CHECK_EQ(bf.drops_, 0u);

	us_frame_info fi;

	memset(&fi, 0, sizeof(fi));
	/* FRAME_SEQ 2 = first compounded frame after the (discarded) calibration
	 * frame; its pixels are in bank (2 - 1) & 1 = 1 (PIX_B). */
	fi.frame_seq = 2;
	fi.n_pw = 1;
	fi.angle_mask = 1;
	fi.drops = 0;
	bf.signal_frame(fi);

	struct us_disp_frame_hdr h;

	CHECK(read_exact(cli, &h, sizeof(h)));
	us_disp_frame_hdr_ntoh(&h);
	CHECK_EQ(h.magic, US_DISP_MAGIC);
	CHECK_EQ(h.version, US_DISP_VERSION);
	CHECK_EQ(h.hdr_len, US_DISP_HDR_LEN);
	CHECK_EQ(h.frame_seq, 2u);
	CHECK_EQ(h.width, US_DISP_WIDTH);
	CHECK_EQ(h.height, US_DISP_HEIGHT);
	CHECK_EQ(h.angle_mask, 1u);
	CHECK_EQ(h.n_pw, 1u);
	CHECK_EQ(h.drops, 0u);
	CHECK_EQ(h.lumen_diameter_q6, 400);
	CHECK_EQ(h.ant_depth_q6, 695);
	CHECK_EQ(h.post_depth_q6, 1095);
	CHECK_EQ(h.wall_vel_q6, -25);
	CHECK_EQ(h.lumen_vel_q6, 50);
	CHECK_EQ(h.jitter_us_last, 7u);
	CHECK_EQ(h.jitter_us_mean, 5u);
	CHECK_EQ(h.jitter_us_max, 11u);
	CHECK_EQ(h.frames_missed, 2u);
	CHECK_EQ(h.quality_q8, 200u);
	CHECK_EQ(h.peak_env, 123456u);
	CHECK_EQ(h.scan_us, 123u);
	CHECK_EQ(h.telemetry_frame_seq, 1u);
	CHECK_EQ(h.payload_bytes, US_DISP_PIX_BYTES);
	CHECK((h.flags & US_DISP_FLAG_TELEMETRY_VALID) != 0u);
	CHECK((h.flags & US_DISP_FLAG_TRACKER_LOST) == 0u);
	CHECK_EQ(h.tracker_flags & 0xFFu, 0x23u);

	std::vector<uint8_t> pix(US_DISP_PIX_BYTES);

	CHECK(read_exact(cli, pix.data(), pix.size()));
	CHECK_EQ(us_disp_crc32(pix.data(), pix.size()), h.payload_crc32);
	for (size_t i = 0; i < pix.size(); i += 4093)
		CHECK_EQ(pix[i], static_cast<uint8_t>(i * 37u + 0x11));

	close(cli);
	runner.join();
	CHECK_EQ(rc.load(), 0);
	CHECK_EQ(daemon.stats().frames_exported, 1u);
	CHECK_EQ(daemon.stats().telemetry_valid, 1u);
	close(rf_sock);
}

/*
 * N_pw = 3 at full record length: three angles x 319 datagrams x 1,792 samples
 * = 1,376,256 B of RF, copied straight into the double-buffered RF arena the
 * fabric reads. The single-angle cases above never cross the 458,752-byte angle
 * stride, so a slot or stride error would survive them; this one checks every
 * angle's first, middle and last byte against the deterministic pattern and
 * verifies that the daemon reports the compounded depth end to end
 * (control -> ioctl -> frame header -> drop count).
 */
void test_multi_angle_npw3(void)
{
	const uint32_t frame = 3;
	MockBeamformer bf;
	std::string e;
	std::vector<uint8_t> shared(US_CORE1_SHARED_SIZE, 0);
	us::SharedTelemetry shm;
	us::UdpRfReceiver rx;
	us::FrameLink link;
	us::FrameLink::Config lcfg;
	std::atomic<int> rc(-99);
	struct us_disp_ctrl ctrl;
	struct us_disp_ctrl ack;
	struct us_tracker_telemetry tel;

	printf("== N_pw = 3: 3 angles x 319 datagrams, 1792 samples, direct arena\n");

	CHECK_EQ(us::kSamples, 1792);
	CHECK_EQ(us::kPktPerAngle, 319u);
	CHECK_EQ(us::kPktPerAngle * us::kRfDataMax, 319u * 1440u);
	CHECK(us::kPktPerAngle * us::kRfDataMax - us::kRfBytesPerAngle <
	      us::kRfDataMax);

	CHECK(bf.open(&e));
	shm.attach(shared.data(), shared.size());
	memset(&tel, 0, sizeof(tel));
	tel.magic = US_TRACKER_SHARED_MAGIC;
	tel.version = US_TRACKER_SHARED_VERSION;
	tel.frame_seq = frame;
	tel.flags = US_TRACK_FLAG_ANT_FOUND | US_TRACK_FLAG_POST_FOUND;
	tel.diameter_q6 = 402;
	tel.peak_env = 63000;
	tel.quality_q8 = 190;
	publish_telemetry(shared, tel);

	lcfg.transport = us::FrameLink::Transport::Tcp;
	lcfg.bind_addr = "127.0.0.1";
	lcfg.port = 0;
	CHECK(link.open(lcfg, &e));

	us::UdpRfReceiver::Config rcfg;

	rcfg.bind_addr = "127.0.0.1";
	rcfg.port = 0;
	rcfg.rcvbuf = us::kRcvbufFloor;
	rcfg.realtime_priority = 0;
	CHECK(rx.open(rcfg, &e));
	rx.attach_arena(bf.rf_bank(0), bf.rf_bank(1));

	us::Daemon daemon(one_frame_cfg(), bf, rx, shm, link);
	std::thread runner([&] { rc = daemon.run(); });

	int cli = connect_tcp(link.port());
	CHECK(cli >= 0);

	ctrl = make_control(9, 3);
	ctrl.gain_shift = 6;
	CHECK(send_control_tcp(cli, ctrl, false));
	CHECK(read_exact(cli, &ack, sizeof(ack)));
	us_disp_ctrl_ntoh(&ack);
	CHECK_EQ(ack.type, US_DISP_CTRL_ACK);
	CHECK_EQ(ack.seq, 9u);
	CHECK((ack.flags & US_DISP_ACK_OK) != 0u);
	CHECK_EQ(ack.n_pw, 3u);
	CHECK_EQ(ack.gain_shift, 6u);
	/* make_control() sets theta_q21[0] = 1000 and leaves the rest at 0. */
	CHECK_EQ(ack.theta_q21[0], 1000);
	CHECK_EQ(ack.theta_q21[1], 0);
	CHECK_EQ(ack.theta_q21[2], 0);
	CHECK_EQ(bf.n_pw_, 3u);
	CHECK_EQ(bf.n_angles_, 3u);

	bf.fill_pixels(frame, 0x77);

	uint16_t local_port = 0;
	int rf_sock = udp_client(&local_port);
	CHECK(rf_sock >= 0);

	for (uint8_t a = 0; a < 3; ++a)
		send_rf_angle(rf_sock, rx.port(), frame, 3, a);
	/* No "kick" datagram: the receiver publishes as soon as the last angle of
	 * the frame lands, so nothing else is needed - and any extra datagram
	 * would be counted in the packet totals asserted below. */
	CHECK(wait_for([&] { return rx.stats().frames_complete >= 1; }, 20000));
	CHECK_EQ(rx.stats().angles_complete, 3ull);
	CHECK_EQ(rx.stats().angles_incomplete, 0ull);
	CHECK_EQ(rx.stats().packets, 3ull * us::kPktPerAngle);
	CHECK_EQ(rx.stats().bad, 0ull);
	CHECK_EQ(rx.stats().seq_gaps, 0ull);
	CHECK_EQ(rx.stats().duplicate, 0ull);
	/* The ingest callback reports missing datagrams per angle; a full record
	 * must report none, and that is what reaches the fabric as DROP_COUNT. */
	CHECK_EQ(bf.drops_, 0u);

	/* The arena is the fabric's source: every angle sits at
	 * angle * US_RF_BYTES_PER_ANGLE inside the RF bank for the sender's
	 * frame_seq, sample-major. (That is the ingest side of the double buffer,
	 * which the wire numbering owns; the fabric reads
	 * US_BANK_FROM_FRAME_SEQ(FRAME_SEQ), see the C2 test.) Compare the head,
	 * the middle and the tail of each angle against the pattern the sender
	 * used. */
	std::vector<uint8_t> expect(us::kRfBytesPerAngle);
	const uint8_t *bank = bf.rf_bank(frame & 1u);
	const size_t probes[] = { 0, us::kRfBytesPerAngle / 2,
				  us::kRfBytesPerAngle - 8 };

	for (uint8_t a = 0; a < 3; ++a) {
		us::make_test_pattern(frame, a, expect.data());
		for (size_t off : probes) {
			const uint8_t *got = bank + a * us::kRfBytesPerAngle + off;

			CHECK(memcmp(got, expect.data() + off, 8) == 0);
		}
	}
	/* 3 x 458,752 B on the wire, the last datagram of each angle 832 B. */
	CHECK_EQ(rx.stats().payload_bytes, 3ull * us::kRfBytesPerAngle);

	us_frame_info fi;

	memset(&fi, 0, sizeof(fi));
	fi.frame_seq = frame;
	fi.n_pw = 3;
	fi.angle_mask = 0x7;
	fi.drops = 0;
	bf.signal_frame(fi);

	struct us_disp_frame_hdr h;

	CHECK(read_exact(cli, &h, sizeof(h)));
	us_disp_frame_hdr_ntoh(&h);
	CHECK_EQ(h.magic, US_DISP_MAGIC);
	CHECK_EQ(h.frame_seq, frame);
	CHECK_EQ(h.n_pw, 3u);
	CHECK_EQ(h.angle_mask, 0x7u);
	CHECK_EQ(h.drops, 0u);
	CHECK_EQ(h.peak_env, 63000u);
	CHECK_EQ(h.lumen_diameter_q6, 402);

	std::vector<uint8_t> pix(US_DISP_PIX_BYTES);

	CHECK(read_exact(cli, pix.data(), pix.size()));
	CHECK_EQ(us_disp_crc32(pix.data(), pix.size()), h.payload_crc32);
	for (size_t i = 0; i < pix.size(); i += 4093)
		CHECK_EQ(pix[i], static_cast<uint8_t>(i * 37u + 0x77));

	runner.join();
	CHECK_EQ(rc.load(), 0);
	CHECK_EQ(daemon.stats().frames_exported, 1u);
	CHECK_EQ(daemon.stats().ingest_drops, 0ull);
	close(cli);
	close(rf_sock);
}

void test_udp_loopback(void)
{
	MockBeamformer bf;
	std::string e;
	std::vector<uint8_t> shared(US_CORE1_SHARED_SIZE, 0);
	us::SharedTelemetry shm;
	us::UdpRfReceiver rx;
	us::FrameLink link;
	us::FrameLink::Config lcfg;
	std::atomic<int> rc(-99);
	struct us_disp_ctrl ctrl;
	struct us_disp_ctrl ack;
	struct us_tracker_telemetry tel;

	printf("== UDP loopback: chunked frame reassembly\n");

	CHECK(bf.open(&e));
	shm.attach(shared.data(), shared.size());
	memset(&tel, 0, sizeof(tel));
	tel.magic = US_TRACKER_SHARED_MAGIC;
	tel.version = US_TRACKER_SHARED_VERSION;
	tel.frame_seq = 2;
	tel.flags = US_TRACK_FLAG_ANT_FOUND | US_TRACK_FLAG_POST_FOUND;
	tel.diameter_q6 = 370;
	tel.jitter_us_last = 3;
	tel.quality_q8 = 180;
	tel.peak_env = 1000;
	publish_telemetry(shared, tel);

	lcfg.transport = us::FrameLink::Transport::Udp;
	lcfg.bind_addr = "127.0.0.1";
	lcfg.port = 0;
	CHECK(link.open(lcfg, &e));

	us::UdpRfReceiver::Config rcfg;

	rcfg.bind_addr = "127.0.0.1";
	rcfg.port = 0;
	rcfg.rcvbuf = us::kRcvbufFloor;
	rcfg.realtime_priority = 0;
	CHECK(rx.open(rcfg, &e));
	rx.attach_arena(bf.rf_bank(0), bf.rf_bank(1));

	us::Daemon daemon(one_frame_cfg(), bf, rx, shm, link);
	std::thread runner([&] { rc = daemon.run(); });

	uint16_t client_port = 0;
	int cli = udp_client(&client_port);
	CHECK(cli >= 0);

	/* The first control datagram is also the UDP peer discovery message. */
	ctrl = make_control(8, 1);
	struct us_disp_ctrl wire = ctrl;

	us_disp_ctrl_hton(&wire);
	CHECK(send_to(cli, link.port(), &wire, sizeof(wire)));
	CHECK(read_exact(cli, &ack, sizeof(ack)));
	us_disp_ctrl_ntoh(&ack);
	CHECK_EQ(ack.type, US_DISP_CTRL_ACK);
	CHECK_EQ(ack.seq, 8u);
	CHECK((ack.flags & US_DISP_ACK_OK) != 0u);

	bf.fill_pixels(2, 0x44);

	uint16_t local_port = 0;
	int rf_sock = udp_client(&local_port);
	CHECK(rf_sock >= 0);
	send_rf_angle(rf_sock, rx.port(), 2, 1, 0);
	kick_next_frame(rf_sock, rx.port(), 3);
	CHECK(wait_for([&] { return rx.stats().frames_complete >= 1; }, 10000));

	us_frame_info fi;

	memset(&fi, 0, sizeof(fi));
	fi.frame_seq = 2;
	fi.n_pw = 1;
	fi.angle_mask = 1;
	bf.signal_frame(fi);

	std::vector<uint8_t> record(US_DISP_RECORD_BYTES, 0);
	std::array<bool, US_DISP_UDP_CHUNKS> seen{};
	bool last_seen = false;

	for (size_t i = 0; i < US_DISP_UDP_CHUNKS; ++i) {
		uint8_t buf[US_DISP_UDP_PAYLOAD_MAX];
		ssize_t n = recv(cli, buf, sizeof(buf), 0);

		CHECK(n >= static_cast<ssize_t>(US_DISP_CHUNK_LEN));
		if (n < static_cast<ssize_t>(US_DISP_CHUNK_LEN))
			break;

		struct us_disp_chunk_hdr ch;

		memcpy(&ch, buf, sizeof(ch));
		us_disp_chunk_hdr_ntoh(&ch);
		CHECK_EQ(ch.magic, US_DISP_CHUNK_MAGIC);
		CHECK_EQ(ch.version, US_DISP_CHUNK_VERSION);
		CHECK_EQ(ch.frame_seq, 2u);
		CHECK_EQ(ch.record_bytes, US_DISP_RECORD_BYTES);
		CHECK_EQ(ch.chunk_count, US_DISP_UDP_CHUNKS);
		CHECK_EQ(ch.chunk_index, i);
		CHECK_EQ(ch.chunk_bytes, n);
		CHECK_EQ(ch.byte_offset, i * US_DISP_UDP_DATA_MAX);
		CHECK(ch.byte_offset + static_cast<size_t>(n) -
			      US_DISP_CHUNK_LEN <=
		      US_DISP_RECORD_BYTES);
		if (i < seen.size())
			seen[i] = true;
		if ((ch.flags & US_DISP_CHUNK_FLAG_LAST) != 0u)
			last_seen = true;
		memcpy(record.data() + ch.byte_offset,
		       buf + US_DISP_CHUNK_LEN,
		       static_cast<size_t>(n) - US_DISP_CHUNK_LEN);
	}

	CHECK(last_seen);
	CHECK(seen[0] && seen[US_DISP_UDP_CHUNKS - 1]);

	struct us_disp_frame_hdr h;

	memcpy(&h, record.data(), sizeof(h));
	us_disp_frame_hdr_ntoh(&h);
	CHECK_EQ(h.magic, US_DISP_MAGIC);
	CHECK_EQ(h.frame_seq, 2u);
	CHECK_EQ(h.lumen_diameter_q6, 370);
	CHECK_EQ(h.peak_env, 1000u);
	CHECK_EQ(h.jitter_us_last, 3u);
	CHECK_EQ(h.payload_bytes, US_DISP_PIX_BYTES);
	CHECK_EQ(us_disp_crc32(record.data() + US_DISP_HDR_LEN,
			       US_DISP_PIX_BYTES),
		 h.payload_crc32);
	for (size_t i = 0; i < US_DISP_PIX_BYTES; i += 4093)
		CHECK_EQ(record[US_DISP_HDR_LEN + i],
			 static_cast<uint8_t>(i * 37u + 0x44));

	runner.join();
	CHECK_EQ(rc.load(), 0);
	CHECK_EQ(daemon.stats().frames_exported, 1u);
	close(cli);
	close(rf_sock);
}

/*
 * The UDP peer is shared by the loop thread (control ACKs) and the export
 * worker (frames). Hammer both from two threads: without the state lock the
 * peer/fd can be swapped under a send. The datagrams are allowed to drop on
 * the peer's small socket buffer; this is a thread-safety test, not a
 * delivery test.
 */
void test_framelink_udp_concurrent(void)
{
	us::FrameLink link;
	us::FrameLink::Config lcfg;
	std::string e;
	struct us_disp_frame_hdr h;
	std::vector<uint8_t> pix(US_DISP_PIX_BYTES, 0x5a);
	uint16_t peer_port = 0;
	int peer = udp_client(&peer_port);

	printf("== FrameLink UDP: concurrent frames and control ACKs\n");

	CHECK(peer >= 0);
	lcfg.transport = us::FrameLink::Transport::Udp;
	lcfg.bind_addr = "127.0.0.1";
	lcfg.port = 0;
	lcfg.peer_addr = "127.0.0.1";
	lcfg.peer_port = peer_port;
	CHECK(link.open(lcfg, &e));
	CHECK(link.can_send());

	memset(&h, 0, sizeof(h));
	h.magic = US_DISP_MAGIC;
	h.version = US_DISP_VERSION;
	h.hdr_len = US_DISP_HDR_LEN;
	h.frame_seq = 1;
	h.width = US_DISP_WIDTH;
	h.height = US_DISP_HEIGHT;
	h.payload_bytes = US_DISP_PIX_BYTES;
	h.payload_crc32 = us_disp_crc32(pix.data(), pix.size());

	std::atomic<int> errs(0);
	std::atomic<bool> go(false);
	std::thread frames([&] {
		while (!go.load())
			;
		for (int i = 0; i < 8; i++)
			if (!link.send_frame(h, pix.data(), pix.size(), &e))
				errs++;
	});
	std::thread ctrls([&] {
		while (!go.load())
			;
		for (int i = 0; i < 400; i++)
			if (!link.send_ctrl(make_control((uint16_t)i, 1), &e))
				errs++;
	});

	go = true;
	frames.join();
	ctrls.join();
	CHECK_EQ(errs.load(), 0);
	CHECK(link.can_send());
	link.close();
	CHECK(!link.can_send());
	close(peer);
}

/*
 * STALE_RF: the wire flag that distinguishes "the fabric computed this frame
 * from the RF I just sent" from "the fabric recomputed the previous bank".
 *
 * The C3 defect is structural: the driver re-arms on every FRAME_DONE without
 * asking whether new RF arrived, so a dropped sender produces a perfectly
 * valid CRC over old DDR. This test drives the daemon through exactly that:
 * one RF frame completes, two frames are exported. The first export is fresh;
 * the second has no new ingest completion and must carry STALE_RF and bump
 * `frames_stale`. Without the gate the second header is byte-identical in
 * every other way, which is the point.
 */
void test_stale_rf_flag(void)
{
	const uint32_t frame = 2;
	const uint32_t frame2 = 4;
	MockBeamformer bf;
	std::string e;
	std::vector<uint8_t> shared(US_CORE1_SHARED_SIZE, 0);
	us::SharedTelemetry shm;
	us::UdpRfReceiver rx;
	us::FrameLink link;
	us::FrameLink::Config lcfg;
	std::atomic<int> rc(-99);
	struct us_disp_ctrl ctrl;
	struct us_disp_ctrl ack;
	struct us_disp_frame_hdr h;

	printf("== STALE_RF: zero new RF completions sets the flag\n");

	CHECK(bf.open(&e));
	shm.attach(shared.data(), shared.size());

	lcfg.transport = us::FrameLink::Transport::Tcp;
	lcfg.bind_addr = "127.0.0.1";
	lcfg.port = 0;
	CHECK(link.open(lcfg, &e));

	us::UdpRfReceiver::Config rcfg;

	rcfg.bind_addr = "127.0.0.1";
	rcfg.port = 0;
	rcfg.rcvbuf = us::kRcvbufFloor;
	rcfg.realtime_priority = 0;
	CHECK(rx.open(rcfg, &e));
	rx.attach_arena(bf.rf_bank(0), bf.rf_bank(1));

	us::Daemon::Config cfg = one_frame_cfg();

	cfg.frames = 2;
	us::Daemon daemon(cfg, bf, rx, shm, link);
	std::thread runner([&] { rc = daemon.run(); });

	int cli = connect_tcp(link.port());
	CHECK(cli >= 0);

	ctrl = make_control(11, 1);
	CHECK(send_control_tcp(cli, ctrl, false));
	CHECK(read_exact(cli, &ack, sizeof(ack)));
	us_disp_ctrl_ntoh(&ack);
	CHECK((ack.flags & US_DISP_ACK_OK) != 0u);

	/* Exactly one RX completion: RF frame 1 lands in the arena. */
	uint16_t local_port = 0;
	int rf_sock = udp_client(&local_port);
	CHECK(rf_sock >= 0);
	send_rf_angle(rf_sock, rx.port(), 0, 1, 0);
	kick_next_frame(rf_sock, rx.port(), 2);
	CHECK(wait_for([&] { return rx.stats().frames_complete >= 1; }, 10000));

	us_frame_info fi;

	memset(&fi, 0, sizeof(fi));
	fi.frame_seq = frame;
	fi.n_pw = 1;
	fi.angle_mask = 1;
	fi.drops = 0;
	bf.fill_pixels(frame, 0x21);
	bf.signal_frame(fi);

	std::vector<uint8_t> pix(US_DISP_PIX_BYTES);
	CHECK(read_exact(cli, &h, sizeof(h)));
	us_disp_frame_hdr_ntoh(&h);
	CHECK_EQ(h.frame_seq, frame);
	CHECK((h.flags & US_DISP_FLAG_STALE_RF) == 0u);
	CHECK_EQ(daemon.stats().frames_stale, 0u);
	CHECK(read_exact(cli, pix.data(), pix.size()));

	/* No RF in between: export the next completed frame from old DDR. */
	memset(&fi, 0, sizeof(fi));
	fi.frame_seq = frame2;
	fi.n_pw = 1;
	fi.angle_mask = 1;
	fi.drops = 0;
	bf.fill_pixels(frame2, 0x42);
	bf.signal_frame(fi);

	CHECK(read_exact(cli, &h, sizeof(h)));
	us_disp_frame_hdr_ntoh(&h);
	CHECK_EQ(h.frame_seq, frame2);
	CHECK((h.flags & US_DISP_FLAG_STALE_RF) != 0u);
	CHECK_EQ(daemon.stats().frames_stale, 1u);
	/* The pixels are still valid and CRC-correct: stale is the only signal. */
	CHECK(read_exact(cli, pix.data(), pix.size()));
	CHECK_EQ(us_disp_crc32(pix.data(), pix.size()), h.payload_crc32);

	close(cli);
	runner.join();
	CHECK_EQ(rc.load(), 0);
	CHECK_EQ(daemon.stats().frames_exported, 2u);
	close(rf_sock);
}

/*
 * A daemon restarted on a running fabric must label frames with the mode the
 * previous instance programmed, not with the compile-time defaults. The
 * driver's GET_INFO reports N_PW / LOG_MODE / GAIN_SHIFT, so a restart with
 * no control SET yet must still export N_pw = 3 and 0.47 dB/LSB: the pixels
 * are compounded with those, and a header that says otherwise is a wrong
 * clinical measurement with a valid CRC.
 */
void test_startup_state_follows_get_info(void)
{
	MockBeamformer bf;
	std::string e;
	std::vector<uint8_t> shared(US_CORE1_SHARED_SIZE, 0);
	us::SharedTelemetry shm;
	us::UdpRfReceiver rx;
	us::FrameLink link;
	us::FrameLink::Config lcfg;
	std::atomic<int> rc(-99);
	struct us_disp_frame_hdr h;
	us_frame_info cur;
	us_frame_info fi;

	printf("== startup: display state comes from GET_INFO, not the defaults\n");

	bf.support_arm(true);
	memset(&cur, 0, sizeof(cur));
	cur.frame_seq = 0;
	cur.n_pw = 1;
	bf.set_current(cur);
	/* What the previous daemon instance left programmed. */
	bf.info_.n_pw = 3;
	bf.info_.log_mode = 1;
	bf.info_.gain_shift = 5;

	CHECK(bf.open(&e));
	shm.attach(shared.data(), shared.size());

	lcfg.transport = us::FrameLink::Transport::Tcp;
	lcfg.bind_addr = "127.0.0.1";
	lcfg.port = 0;
	CHECK(link.open(lcfg, &e));

	us::UdpRfReceiver::Config rcfg;

	rcfg.bind_addr = "127.0.0.1";
	rcfg.port = 0;
	rcfg.rcvbuf = us::kRcvbufFloor;
	rcfg.realtime_priority = 0;
	CHECK(rx.open(rcfg, &e));
	rx.attach_arena(bf.rf_bank(0), bf.rf_bank(1));

	us::Daemon daemon(one_frame_cfg(), bf, rx, shm, link);
	std::thread runner([&] { rc = daemon.run(); });

	int cli = connect_tcp(link.port());
	CHECK(cli >= 0);

	uint16_t local_port = 0;
	int rf_sock = udp_client(&local_port);
	CHECK(rf_sock >= 0);

	/* One completed RF frame, then the frame it armed. No control SET is
	 * sent anywhere in this test. */
	send_rf_angle(rf_sock, rx.port(), 1, 1, 0);
	kick_next_frame(rf_sock, rx.port(), 2);
	CHECK(wait_for([&] { return rx.stats().frames_complete >= 1; }, 10000));

	memset(&fi, 0, sizeof(fi));
	fi.frame_seq = 1;
	fi.n_pw = 3;
	fi.angle_mask = 0x7;
	bf.fill_pixels(1, 0x11);
	bf.signal_frame(fi);
	CHECK(wait_for([&] { return daemon.stats().frames_calibration >= 1; },
		       5000));

	memset(&fi, 0, sizeof(fi));
	fi.frame_seq = 2;
	fi.n_pw = 3;
	fi.angle_mask = 0x7;
	bf.fill_pixels(2, 0x22);
	bf.signal_frame(fi);

	CHECK(read_exact(cli, &h, sizeof(h)));
	us_disp_frame_hdr_ntoh(&h);
	CHECK_EQ(h.magic, US_DISP_MAGIC);
	CHECK_EQ(h.frame_seq, 2u);
	CHECK_EQ(h.n_pw, 3u);		/* not the compiled-in 1 */
	CHECK_EQ(h.angle_mask, 0x7u);
	CHECK_EQ(h.log_mode, 1u);	/* 0.47 dB/LSB, not 0.235 */
	CHECK_EQ(h.debug_x2, 1u);
	CHECK((h.flags & US_DISP_FLAG_DEBUG_X2) != 0u);

	std::vector<uint8_t> pix(US_DISP_PIX_BYTES);

	CHECK(read_exact(cli, pix.data(), pix.size()));
	CHECK_EQ(us_disp_crc32(pix.data(), pix.size()), h.payload_crc32);

	runner.join();
	CHECK_EQ(rc.load(), 0);
	close(cli);
	close(rf_sock);
}

/*
 * ADR-0004: with the arm gate on, a daemon that receives no RF must export
 * nothing at all. This is the C3 fix stated as a test: the legacy daemon
 * exports a new frame every FRAME_DONE no matter what the sender did, so a
 * dead sender still produces valid-CRC images of old DDR.
 */
void test_arm_gate_no_export_without_rf(void)
{
	MockBeamformer bf;
	std::string e;
	std::vector<uint8_t> shared(US_CORE1_SHARED_SIZE, 0);
	us::SharedTelemetry shm;
	us::UdpRfReceiver rx;
	us::FrameLink link;
	us::FrameLink::Config lcfg;
	std::atomic<int> rc(-99);
	us_frame_info cur;

	printf("== ADR-0004: gated daemon exports nothing without RF\n");

	bf.support_arm(true);
	memset(&cur, 0, sizeof(cur));
	cur.frame_seq = 0;
	cur.n_pw = 1;
	bf.set_current(cur);

	CHECK(bf.open(&e));
	shm.attach(shared.data(), shared.size());

	lcfg.transport = us::FrameLink::Transport::Tcp;
	lcfg.bind_addr = "127.0.0.1";
	lcfg.port = 0;
	CHECK(link.open(lcfg, &e));

	us::UdpRfReceiver::Config rcfg;

	rcfg.bind_addr = "127.0.0.1";
	rcfg.port = 0;
	rcfg.rcvbuf = us::kRcvbufFloor;
	rcfg.realtime_priority = 0;
	CHECK(rx.open(rcfg, &e));
	rx.attach_arena(bf.rf_bank(0), bf.rf_bank(1));

	us::Daemon::Config cfg = one_frame_cfg();

	cfg.frames = 0;
	us::Daemon daemon(cfg, bf, rx, shm, link);
	std::thread runner([&] { rc = daemon.run(); });

	int cli = connect_tcp(link.port());
	CHECK(cli >= 0);

	/* 250 ms with no sender and no fabric completions. */
	std::this_thread::sleep_for(std::chrono::milliseconds(250));
	CHECK_EQ(daemon.stats().frames_exported, 0u);
	CHECK(daemon.stats().arm_gate);
	/* START armed the calibration frame, so exactly one ARM so far. */
	CHECK_EQ(bf.arm_calls(), 1u);

	us::daemon_request_stop();
	runner.join();
	us::daemon_clear_stop();
	CHECK_EQ(rc.load(), 0);
	close(cli);
}

/*
 * One ARM per completed RF frame, with the parity the driver checks
 * (bank == frame_seq & 1, write_bank == !bank). The daemon must not arm a
 * frame it has not ingested: with back-to-back RF frames and no fabric
 * completion, two ARMs are outstanding and zero frames are exported.
 */
void test_arm_gate_one_arm_per_rf_frame(void)
{
	MockBeamformer bf;
	std::string e;
	std::vector<uint8_t> shared(US_CORE1_SHARED_SIZE, 0);
	us::SharedTelemetry shm;
	us::UdpRfReceiver rx;
	us::FrameLink link;
	us::FrameLink::Config lcfg;
	std::atomic<int> rc(-99);
	struct us_disp_ctrl ctrl;
	struct us_disp_ctrl ack;
	struct us_disp_frame_hdr h;
	us_frame_info cur;
	us_frame_info fi;
	struct us_arm req;

	printf("== ADR-0004: one ARM per completed RF frame, correct parity\n");

	bf.support_arm(true);
	memset(&cur, 0, sizeof(cur));
	cur.frame_seq = 0;
	cur.n_pw = 1;
	bf.set_current(cur);

	CHECK(bf.open(&e));
	shm.attach(shared.data(), shared.size());

	lcfg.transport = us::FrameLink::Transport::Tcp;
	lcfg.bind_addr = "127.0.0.1";
	lcfg.port = 0;
	CHECK(link.open(lcfg, &e));

	us::UdpRfReceiver::Config rcfg;

	rcfg.bind_addr = "127.0.0.1";
	rcfg.port = 0;
	rcfg.rcvbuf = us::kRcvbufFloor;
	rcfg.realtime_priority = 0;
	CHECK(rx.open(rcfg, &e));
	rx.attach_arena(bf.rf_bank(0), bf.rf_bank(1));

	us::Daemon::Config cfg = one_frame_cfg();

	cfg.frames = 2;
	us::Daemon daemon(cfg, bf, rx, shm, link);
	std::thread runner([&] { rc = daemon.run(); });

	int cli = connect_tcp(link.port());
	CHECK(cli >= 0);

	ctrl = make_control(21, 1);
	CHECK(send_control_tcp(cli, ctrl, false));
	CHECK(read_exact(cli, &ack, sizeof(ack)));
	us_disp_ctrl_ntoh(&ack);
	CHECK((ack.flags & US_DISP_ACK_OK) != 0u);
	CHECK((ack.flags & US_DISP_ACK_ARM_GATE) != 0u);

	uint16_t local_port = 0;
	int rf_sock = udp_client(&local_port);
	CHECK(rf_sock >= 0);

	/* RF frame 1 completes when frame 2's kick lands. The daemon arms it
	 * while the fabric is still on the calibration frame: the driver's
	 * "busy" path, which queues the arm until FRAME_DONE. */
	send_rf_angle(rf_sock, rx.port(), 1, 1, 0);
	kick_next_frame(rf_sock, rx.port(), 2);
	CHECK(wait_for([&] { return rx.stats().frames_complete >= 1; }, 10000));
	CHECK(wait_for([&] { return bf.arm_calls() >= 2; }, 10000));

	/* The calibration frame completes (FRAME_SEQ 1): discarded. This also
	 * advances the mock's fabric sequence past the queued arm. */
	memset(&fi, 0, sizeof(fi));
	fi.frame_seq = 1;
	fi.n_pw = 1;
	fi.angle_mask = 1;
	bf.signal_frame(fi);

	/* RF frame 2 completes: armed against FRAME_SEQ 1. */
	send_rf_angle(rf_sock, rx.port(), 2, 1, 0);
	kick_next_frame(rf_sock, rx.port(), 3);
	CHECK(wait_for([&] { return rx.stats().frames_complete >= 2; }, 10000));
	CHECK(wait_for([&] { return bf.arm_calls() >= 3; }, 10000));

	/* No fabric completion yet: nothing may be exported. */
	CHECK_EQ(daemon.stats().frames_exported, 0u);

	/* START armed frame 0, then ingest armed frames 1 and 2. */
	CHECK(bf.arm_at(0, &req));
	CHECK_EQ(req.frame_seq, 0u);
	CHECK(bf.arm_at(1, &req));
	CHECK_EQ(req.frame_seq, 1u);
	CHECK_EQ(req.bank, 1u);
	CHECK_EQ(req.write_bank, 0u);
	CHECK(bf.arm_at(2, &req));
	CHECK_EQ(req.frame_seq, 2u);
	CHECK_EQ(req.bank, 0u);
	CHECK_EQ(req.write_bank, 1u);

	/* Fabric completes frame 2: the pixels of RF frame 1, gated. */
	memset(&fi, 0, sizeof(fi));
	fi.frame_seq = 2;
	fi.n_pw = 1;
	fi.angle_mask = 1;
	bf.fill_pixels(2, 0x11);
	bf.signal_frame(fi);
	CHECK(read_exact(cli, &h, sizeof(h)));
	us_disp_frame_hdr_ntoh(&h);
	CHECK_EQ(h.frame_seq, 2u);
	CHECK((h.flags & US_DISP_FLAG_ARM_GATE) != 0u);
	CHECK((h.flags & US_DISP_FLAG_STALE_RF) == 0u);
	std::vector<uint8_t> pix(US_DISP_PIX_BYTES);
	CHECK(read_exact(cli, pix.data(), pix.size()));
	CHECK_EQ(daemon.stats().frames_stale, 0u);

	/* RF frame 3 completes: one more arm, so the next export has fresh RF. */
	send_rf_angle(rf_sock, rx.port(), 3, 1, 0);
	kick_next_frame(rf_sock, rx.port(), 4);
	CHECK(wait_for([&] { return rx.stats().frames_complete >= 3; }, 10000));
	CHECK(wait_for([&] { return bf.arm_calls() >= 4; }, 10000));

	/* Fabric completes frame 3: the pixels of RF frame 2. */
	memset(&fi, 0, sizeof(fi));
	fi.frame_seq = 3;
	fi.n_pw = 1;
	fi.angle_mask = 1;
	bf.fill_pixels(3, 0x22);
	bf.signal_frame(fi);
	CHECK(read_exact(cli, &h, sizeof(h)));
	us_disp_frame_hdr_ntoh(&h);
	CHECK_EQ(h.frame_seq, 3u);
	CHECK((h.flags & US_DISP_FLAG_ARM_GATE) != 0u);
	CHECK((h.flags & US_DISP_FLAG_STALE_RF) == 0u);
	CHECK(read_exact(cli, pix.data(), pix.size()));

	close(cli);
	runner.join();
	CHECK_EQ(rc.load(), 0);
	CHECK_EQ(daemon.stats().frames_exported, 2u);
	CHECK_EQ(daemon.stats().arms, 4u);
	CHECK_EQ(daemon.stats().frames_stale, 0u);
	close(rf_sock);
}

/*
 * ADR-0004 freshness is "an ARM bought this completion", not the legacy
 * ingest-completion counter. START buys the calibration frame; a completion
 * with no ARM behind it is the gate breach. This is the post-stop case the
 * live daemon hit on 2026-12-09: a deferred ARM had already been counted by
 * the previous export, so the old counter called the legitimately armed next
 * frame stale.
 */
void test_arm_gate_stale_counts_arms(void)
{
	MockBeamformer bf;
	std::string e;
	std::vector<uint8_t> shared(US_CORE1_SHARED_SIZE, 0);
	us::SharedTelemetry shm;
	us::UdpRfReceiver rx;
	us::FrameLink link;
	us::FrameLink::Config lcfg;
	std::atomic<int> rc(-99);
	struct us_disp_ctrl ctrl;
	struct us_disp_ctrl ack;
	struct us_disp_frame_hdr h;
	us_frame_info cur;
	us_frame_info fi;
	std::vector<uint8_t> pix(US_DISP_PIX_BYTES);

	printf("== ADR-0004: stale is a completion with no ARM behind it\n");

	bf.support_arm(true);
	memset(&cur, 0, sizeof(cur));
	cur.frame_seq = 10;
	cur.n_pw = 1;
	bf.set_current(cur);

	CHECK(bf.open(&e));
	shm.attach(shared.data(), shared.size());

	lcfg.transport = us::FrameLink::Transport::Tcp;
	lcfg.bind_addr = "127.0.0.1";
	lcfg.port = 0;
	CHECK(link.open(lcfg, &e));

	us::UdpRfReceiver::Config rcfg;

	rcfg.bind_addr = "127.0.0.1";
	rcfg.port = 0;
	rcfg.rcvbuf = us::kRcvbufFloor;
	rcfg.realtime_priority = 0;
	CHECK(rx.open(rcfg, &e));
	rx.attach_arena(bf.rf_bank(0), bf.rf_bank(1));

	us::Daemon::Config cfg = one_frame_cfg();

	cfg.frames = 2;
	us::Daemon daemon(cfg, bf, rx, shm, link);
	std::thread runner([&] { rc = daemon.run(); });

	int cli = connect_tcp(link.port());
	CHECK(cli >= 0);

	ctrl = make_control(31, 1);
	CHECK(send_control_tcp(cli, ctrl, false));
	CHECK(read_exact(cli, &ack, sizeof(ack)));
	us_disp_ctrl_ntoh(&ack);
	CHECK((ack.flags & US_DISP_ACK_ARM_GATE) != 0u);

	/* START armed frame 10; its completion is the one outstanding ARM. */
	memset(&fi, 0, sizeof(fi));
	fi.frame_seq = 11;
	fi.n_pw = 1;
	fi.angle_mask = 1;
	bf.fill_pixels(11, 0x31);
	bf.signal_frame(fi);
	CHECK(read_exact(cli, &h, sizeof(h)));
	us_disp_frame_hdr_ntoh(&h);
	CHECK_EQ(h.frame_seq, 11u);
	CHECK((h.flags & US_DISP_FLAG_STALE_RF) == 0u);
	CHECK(read_exact(cli, pix.data(), pix.size()));

	/* No new RF and no ARM: the next completion must be stale. */
	memset(&fi, 0, sizeof(fi));
	fi.frame_seq = 12;
	fi.n_pw = 1;
	fi.angle_mask = 1;
	bf.fill_pixels(12, 0x32);
	bf.signal_frame(fi);
	CHECK(read_exact(cli, &h, sizeof(h)));
	us_disp_frame_hdr_ntoh(&h);
	CHECK_EQ(h.frame_seq, 12u);
	CHECK((h.flags & US_DISP_FLAG_STALE_RF) != 0u);
	CHECK(read_exact(cli, pix.data(), pix.size()));

	close(cli);
	runner.join();
	CHECK_EQ(rc.load(), 0);
	CHECK_EQ(daemon.stats().frames_exported, 2u);
	CHECK_EQ(daemon.stats().frames_stale, 1u);
}

/*
 * A driver skip is not an ARM. The driver returns +1 when the completed
 * frame is one ahead of the fabric, and the daemon must not count that as an
 * outstanding frame: otherwise the following completion looks armed and a
 * genuinely unarmed frame is exported without STALE_RF.
 */
void test_arm_gate_skipped_arm_is_not_outstanding(void)
{
	MockBeamformer bf;
	std::string e;
	std::vector<uint8_t> shared(US_CORE1_SHARED_SIZE, 0);
	us::SharedTelemetry shm;
	us::UdpRfReceiver rx;
	us::FrameLink link;
	us::FrameLink::Config lcfg;
	std::atomic<int> rc(-99);
	struct us_disp_ctrl ctrl;
	struct us_disp_ctrl ack;
	struct us_disp_frame_hdr h;
	us_frame_info cur;
	us_frame_info fi;
	std::vector<uint8_t> pix(US_DISP_PIX_BYTES);

	printf("== ADR-0004: a skipped ARM does not count as outstanding\n");

	bf.support_arm(true);
	memset(&cur, 0, sizeof(cur));
	cur.frame_seq = 10;
	cur.n_pw = 1;
	bf.set_current(cur);

	CHECK(bf.open(&e));
	shm.attach(shared.data(), shared.size());

	lcfg.transport = us::FrameLink::Transport::Tcp;
	lcfg.bind_addr = "127.0.0.1";
	lcfg.port = 0;
	CHECK(link.open(lcfg, &e));

	us::UdpRfReceiver::Config rcfg;

	rcfg.bind_addr = "127.0.0.1";
	rcfg.port = 0;
	rcfg.rcvbuf = us::kRcvbufFloor;
	rcfg.realtime_priority = 0;
	CHECK(rx.open(rcfg, &e));
	rx.attach_arena(bf.rf_bank(0), bf.rf_bank(1));

	us::Daemon::Config cfg = one_frame_cfg();

	cfg.frames = 2;
	us::Daemon daemon(cfg, bf, rx, shm, link);
	std::thread runner([&] { rc = daemon.run(); });

	int cli = connect_tcp(link.port());
	CHECK(cli >= 0);

	ctrl = make_control(41, 1);
	CHECK(send_control_tcp(cli, ctrl, false));
	CHECK(read_exact(cli, &ack, sizeof(ack)));
	us_disp_ctrl_ntoh(&ack);
	CHECK((ack.flags & US_DISP_ACK_ARM_GATE) != 0u);

	/* The next ARM (the first ingest completion) is skipped by parity. */
	bf.skip_next_arm(true);
	uint16_t local_port = 0;
	int rf_sock = udp_client(&local_port);
	CHECK(rf_sock >= 0);
	send_rf_angle(rf_sock, rx.port(), 1, 1, 0);
	kick_next_frame(rf_sock, rx.port(), 2);
	CHECK(wait_for([&] { return rx.stats().frames_complete >= 1; }, 10000));
	CHECK(wait_for([&] { return bf.arm_calls() >= 2; }, 10000));

	/* START's ARM is still the only outstanding one: this completion is
	 * armed and fresh. */
	memset(&fi, 0, sizeof(fi));
	fi.frame_seq = 11;
	fi.n_pw = 1;
	fi.angle_mask = 1;
	bf.fill_pixels(11, 0x51);
	bf.signal_frame(fi);
	CHECK(read_exact(cli, &h, sizeof(h)));
	us_disp_frame_hdr_ntoh(&h);
	CHECK_EQ(h.frame_seq, 11u);
	CHECK((h.flags & US_DISP_FLAG_STALE_RF) == 0u);
	CHECK(read_exact(cli, pix.data(), pix.size()));

	/* No ARM behind this one: the skipped ARM must not have leaked. */
	memset(&fi, 0, sizeof(fi));
	fi.frame_seq = 12;
	fi.n_pw = 1;
	fi.angle_mask = 1;
	bf.fill_pixels(12, 0x52);
	bf.signal_frame(fi);
	CHECK(read_exact(cli, &h, sizeof(h)));
	us_disp_frame_hdr_ntoh(&h);
	CHECK_EQ(h.frame_seq, 12u);
	CHECK((h.flags & US_DISP_FLAG_STALE_RF) != 0u);
	CHECK(read_exact(cli, pix.data(), pix.size()));

	close(cli);
	runner.join();
	CHECK_EQ(rc.load(), 0);
	CHECK_EQ(daemon.stats().frames_exported, 2u);
	CHECK_EQ(daemon.stats().frames_stale, 1u);
	close(rf_sock);
}

/*
 * A sender restart is a new stream at frame 1, backwards from the old
 * sequence. The fabric may still be running the previous stream's last frame,
 * so the daemon STOP/STARTs it instead of arming the new bank through it, and
 * drops the stale frame START armed. The window that drops that frame must
 * also suppress new ARMs for its duration: an ARM issued while the restart
 * frame is still in flight is either a TORN refusal (the bank the driver will
 * read next does not match) or is queued and then consumes its completion,
 * leaving the new stream's first real frame to export with a false STALE_RF.
 */
void test_arm_gate_stream_restart(void)
{
	MockBeamformer bf;
	std::string e;
	std::vector<uint8_t> shared(US_CORE1_SHARED_SIZE, 0);
	us::SharedTelemetry shm;
	us::UdpRfReceiver rx;
	us::FrameLink link;
	us::FrameLink::Config lcfg;
	std::atomic<int> rc(-99);
	struct us_disp_ctrl ctrl;
	struct us_disp_ctrl ack;
	struct us_disp_frame_hdr h;
	us_frame_info cur;
	std::vector<uint8_t> pix;
	uint16_t local_port = 0;

	printf("== ADR-0004: a backwards frame_seq restarts the stream cleanly\n");

	bf.support_arm(true);
	bf.strict_fabric(true);
	/* Idle fabric with four frames already behind it; START arms frame 4. */
	bf.init_strict_fabric(4, false);
	memset(&cur, 0, sizeof(cur));
	cur.frame_seq = 4;
	cur.n_pw = 1;
	bf.set_current(cur);

	CHECK(bf.open(&e));
	shm.attach(shared.data(), shared.size());

	lcfg.transport = us::FrameLink::Transport::Tcp;
	lcfg.bind_addr = "127.0.0.1";
	lcfg.port = 0;
	CHECK(link.open(lcfg, &e));

	us::UdpRfReceiver::Config rcfg;

	rcfg.bind_addr = "127.0.0.1";
	rcfg.port = 0;
	rcfg.rcvbuf = us::kRcvbufFloor;
	rcfg.realtime_priority = 0;
	/* This test restarts from frame 3 to frame 1 with no idle gap; the
	 * production default (1024) is for a real sender restart. */
	rcfg.restart_backjump = 2;
	CHECK(rx.open(rcfg, &e));
	rx.attach_arena(bf.rf_bank(0), bf.rf_bank(1));

	us::Daemon::Config cfg = one_frame_cfg();

	cfg.frames = 0;
	us::Daemon daemon(cfg, bf, rx, shm, link);
	std::thread runner([&] { rc = daemon.run(); });

	int cli = connect_tcp(link.port());
	CHECK(cli >= 0);

	ctrl = make_control(51, 1);
	CHECK(send_control_tcp(cli, ctrl, false));
	CHECK(read_exact(cli, &ack, sizeof(ack)));
	us_disp_ctrl_ntoh(&ack);
	CHECK((ack.flags & US_DISP_ACK_OK) != 0u);
	CHECK((ack.flags & US_DISP_ACK_ARM_GATE) != 0u);

	int rf_sock = udp_client(&local_port);
	CHECK(rf_sock >= 0);

	/* Old stream: frames 1..3, each followed by the fabric completion of
	 * the frame START/the previous ARM started. Ends on FRAME_SEQ 7 (odd)
	 * with the fabric busy on frame 3. */
	for (uint32_t s = 1; s <= 3; s++) {
		send_rf_angle(rf_sock, rx.port(), s, 1, 0);
		CHECK(wait_for([&] { return rx.stats().frames_complete >= s; },
			       10000));
		/* START retry + one ARM per completed RF frame. */
		CHECK(wait_for([&] { return bf.arm_calls() >= s + 1; }, 10000));
		bf.complete_frame(static_cast<uint8_t>(0x20 + s));
		CHECK(read_frame_record(cli, &h, &pix));
		CHECK_EQ(h.frame_seq, 4u + s);
		CHECK((h.flags & US_DISP_FLAG_STALE_RF) == 0u);
	}
	CHECK_EQ(daemon.stats().frames_exported, 3u);

	/* New stream: frame 1 is backwards. The daemon STOP/STARTs and buys
	 * the post-START frame one ARM (`arms_outstanding_ = 1`), exactly as
	 * the initial START does. */
	send_rf_angle(rf_sock, rx.port(), 1, 1, 0);
	CHECK(wait_for([&] { return rx.stats().frames_complete >= 4; }, 10000));
	CHECK(wait_for([&] { return bf.stop_calls() >= 1; }, 10000));
	CHECK(wait_for([&] { return bf.start_calls() >= 2; }, 10000));
	CHECK(wait_for([&] { return bf.arm_calls() >= 5; }, 10000));
	CHECK_EQ(rx.stats().stream_restarts, 1u);

	/* Frame 2 arrives while the post-START frame is still in flight. It
	 * queues behind that frame and keeps its own ARM credit. */
	send_rf_angle(rf_sock, rx.port(), 2, 1, 0);
	CHECK(wait_for([&] { return rx.stats().frames_complete >= 5; }, 10000));
	CHECK(wait_for([&] { return bf.arm_calls() >= 6; }, 10000));

	/* A second early frame would land on the queued ARM and the driver
	 * would refuse it as TORN. The daemon skips it instead. */
	send_rf_angle(rf_sock, rx.port(), 3, 1, 0);
	CHECK(wait_for([&] { return rx.stats().frames_complete >= 6; }, 10000));
	CHECK_EQ(bf.arm_calls(), 6u);

	/* The post-START frame completes first. It is stale and dropped, and
	 * it consumes exactly the one credit START bought, leaving frame 2's
	 * credit intact. */
	bf.complete_frame(0x31);
	CHECK(wait_for([&] { return daemon.stats().frames_skipped >= 1; },
		       5000));
	CHECK_EQ(daemon.stats().frames_exported, 3u);

	/* Frame 2's completion is the first real frame of the new stream. It
	 * must be fresh: pre-fix the stale drop consumed frame 2's credit and
	 * this export carried a false STALE_RF. */
	bf.complete_frame(0x32);
	CHECK(read_frame_record(cli, &h, &pix));
	CHECK_EQ(h.frame_seq, 9u);
	CHECK((h.flags & US_DISP_FLAG_STALE_RF) == 0u);
	CHECK_EQ(daemon.stats().frames_exported, 4u);
	CHECK_EQ(daemon.stats().frames_stale, 0u);

	/* Frame 4 aliases the last armed bank (frame 2); the fabric's next
	 * bank is frame 3's, so the daemon skips it instead of TORN. */
	send_rf_angle(rf_sock, rx.port(), 4, 1, 0);
	CHECK(wait_for([&] { return rx.stats().frames_complete >= 7; }, 10000));
	CHECK_EQ(bf.arm_calls(), 6u);

	/* Second restart, with the boundary completion lost. The fabric
	 * advances past the START frame without the daemon seeing it (the
	 * wrap through FRAME_SEQ 0 does exactly this); the next completion
	 * retires the START credit and, with frame 2's ARM behind it, still
	 * exports fresh. */
	send_rf_angle(rf_sock, rx.port(), 5, 1, 0);
	CHECK(wait_for([&] { return rx.stats().frames_complete >= 8; }, 10000));
	CHECK(wait_for([&] { return bf.arm_calls() >= 7; }, 10000));

	send_rf_angle(rf_sock, rx.port(), 1, 1, 0);
	CHECK(wait_for([&] { return rx.stats().frames_complete >= 9; }, 10000));
	CHECK(wait_for([&] { return bf.stop_calls() >= 2; }, 10000));
	CHECK(wait_for([&] { return bf.start_calls() >= 3; }, 10000));
	CHECK(wait_for([&] { return bf.arm_calls() >= 8; }, 10000));

	bf.lose_frame();	/* boundary FRAME_SEQ 10 never signalled */
	send_rf_angle(rf_sock, rx.port(), 2, 1, 0);
	CHECK(wait_for([&] { return rx.stats().frames_complete >= 10; }, 10000));
	CHECK(wait_for([&] { return bf.arm_calls() >= 9; }, 10000));

	bf.complete_frame(0x42);	/* FRAME_SEQ 11: boundary missed */
	CHECK(wait_for([&] { return daemon.stats().frames_exported >= 5; },
		       5000));
	CHECK(read_frame_record(cli, &h, &pix));
	CHECK_EQ(h.frame_seq, 11u);
	CHECK((h.flags & US_DISP_FLAG_STALE_RF) == 0u);
	CHECK_EQ(daemon.stats().frames_stale, 0u);

	CHECK_EQ(bf.torn_refusals(), 0u);
	CHECK_EQ(daemon.stats().frames_arm_refused, 0u);
	CHECK(daemon.stats().arm_gate);

	us::daemon_request_stop();
	runner.join();
	us::daemon_clear_stop();
	CHECK_EQ(rc.load(), 0);
	close(cli);
	close(rf_sock);
}

/* Drive the old stream to FRAME_SEQ 7, then fail the restart's STOP or
 * START. The daemon must call gate_error and stop; it must not fall through
 * to ARM the backwards frame. */
static void run_restart_failure(bool fail_start)
{
	MockBeamformer bf;
	std::string e;
	std::vector<uint8_t> shared(US_CORE1_SHARED_SIZE, 0);
	us::SharedTelemetry shm;
	us::UdpRfReceiver rx;
	us::FrameLink link;
	us::FrameLink::Config lcfg;
	std::atomic<int> rc(-99);
	struct us_disp_ctrl ctrl;
	struct us_disp_ctrl ack;
	struct us_disp_frame_hdr h;
	us_frame_info cur;
	std::vector<uint8_t> pix;
	uint16_t local_port = 0;

	bf.support_arm(true);
	bf.strict_fabric(true);
	bf.init_strict_fabric(4, false);
	memset(&cur, 0, sizeof(cur));
	cur.frame_seq = 4;
	cur.n_pw = 1;
	bf.set_current(cur);

	CHECK(bf.open(&e));
	shm.attach(shared.data(), shared.size());

	lcfg.transport = us::FrameLink::Transport::Tcp;
	lcfg.bind_addr = "127.0.0.1";
	lcfg.port = 0;
	CHECK(link.open(lcfg, &e));

	us::UdpRfReceiver::Config rcfg;

	rcfg.bind_addr = "127.0.0.1";
	rcfg.port = 0;
	rcfg.rcvbuf = us::kRcvbufFloor;
	rcfg.realtime_priority = 0;
	rcfg.restart_backjump = 2;
	CHECK(rx.open(rcfg, &e));
	rx.attach_arena(bf.rf_bank(0), bf.rf_bank(1));

	us::Daemon::Config cfg = one_frame_cfg();

	cfg.frames = 0;
	us::Daemon daemon(cfg, bf, rx, shm, link);
	std::thread runner([&] { rc = daemon.run(); });

	int cli = connect_tcp(link.port());
	CHECK(cli >= 0);

	ctrl = make_control(52, 1);
	CHECK(send_control_tcp(cli, ctrl, false));
	CHECK(read_exact(cli, &ack, sizeof(ack)));
	us_disp_ctrl_ntoh(&ack);
	CHECK((ack.flags & US_DISP_ACK_OK) != 0u);

	int rf_sock = udp_client(&local_port);
	CHECK(rf_sock >= 0);

	for (uint32_t s = 1; s <= 3; s++) {
		send_rf_angle(rf_sock, rx.port(), s, 1, 0);
		CHECK(wait_for([&] { return rx.stats().frames_complete >= s; },
			       10000));
		CHECK(wait_for([&] { return bf.arm_calls() >= s + 1; }, 10000));
		bf.complete_frame(static_cast<uint8_t>(0x50 + s));
		CHECK(read_frame_record(cli, &h, &pix));
	}

	size_t arms_before = bf.arm_calls();

	if (fail_start)
		bf.fail_start(true);
	else
		bf.fail_stop(true);

	send_rf_angle(rf_sock, rx.port(), 1, 1, 0);
	CHECK(wait_for([&] { return rx.stats().frames_complete >= 4; }, 10000));

	bool stopped = wait_for([&] { return rc.load() != -99; }, 5000);

	if (!stopped)
		us::daemon_request_stop();
	runner.join();
	CHECK(stopped);
	CHECK_EQ(rc.load(), 1);
	CHECK_EQ(bf.arm_calls(), arms_before);
	CHECK_EQ(daemon.stats().frames_arm_refused, 1u);
	CHECK_EQ(daemon.stats().frames_exported, 3u);
	us::daemon_clear_stop();
	close(cli);
	close(rf_sock);
}

void test_arm_gate_restart_failure_is_fatal(void)
{
	printf("== ADR-0004: a failed restart STOP/START stops the run\n");
	run_restart_failure(false);
	run_restart_failure(true);
}

/*
 * A parity disagreement is a sender bug, not a condition to arm through
 * (ADR-0004 §4): the daemon stops instead of falling back to the legacy
 * cadence, and it exports nothing after the refusal.
 */
void test_arm_gate_refusal_is_fatal(void)
{
	MockBeamformer bf;
	std::string e;
	std::vector<uint8_t> shared(US_CORE1_SHARED_SIZE, 0);
	us::SharedTelemetry shm;
	us::UdpRfReceiver rx;
	us::FrameLink link;
	us::FrameLink::Config lcfg;
	std::atomic<int> rc(-99);
	us_frame_info cur;

	printf("== ADR-0004: parity refusal stops the run\n");

	bf.support_arm(true);
	bf.fail_arm(true);
	memset(&cur, 0, sizeof(cur));
	cur.frame_seq = 0;
	cur.n_pw = 1;
	bf.set_current(cur);

	CHECK(bf.open(&e));
	shm.attach(shared.data(), shared.size());

	lcfg.transport = us::FrameLink::Transport::Tcp;
	lcfg.bind_addr = "127.0.0.1";
	lcfg.port = 0;
	CHECK(link.open(lcfg, &e));

	us::UdpRfReceiver::Config rcfg;

	rcfg.bind_addr = "127.0.0.1";
	rcfg.port = 0;
	rcfg.rcvbuf = us::kRcvbufFloor;
	rcfg.realtime_priority = 0;
	CHECK(rx.open(rcfg, &e));

	us::Daemon::Config cfg = one_frame_cfg();

	us::Daemon daemon(cfg, bf, rx, shm, link);
	rc = daemon.run();

	CHECK_EQ(rc.load(), 1);
	CHECK_EQ(daemon.stats().frames_exported, 0u);
	CHECK(daemon.stats().frames_arm_refused >= 1u);
	CHECK(!daemon.stats().arm_gate);
}

}  // namespace

/*
 * The export worker must never make the loop wait on TCP. With a client that
 * stops reading, the socket fills; the loop keeps staging completed frames and
 * overwrites the unsent back-buffer instead of stalling, draining RF or missing
 * an ARM. This is the software half of the Release-First path: the 108.2 ms
 * compounding cadence is not allowed to also pay a blocking 192 KiB write.
 */
void test_export_worker_drops_instead_of_blocking(void)
{
	MockBeamformer bf;
	std::string e;
	std::vector<uint8_t> shared(US_CORE1_SHARED_SIZE, 0);
	us::SharedTelemetry shm;
	us::UdpRfReceiver rx;
	us::FrameLink link;
	us::FrameLink::Config lcfg;

	printf("== export worker: busy socket drops the back-buffer, never the loop\n");

	CHECK(bf.open(&e));
	shm.attach(shared.data(), shared.size());

	lcfg.transport = us::FrameLink::Transport::Tcp;
	lcfg.bind_addr = "127.0.0.1";
	lcfg.port = 0;
	CHECK(link.open(lcfg, &e));

	/* A tiny send buffer is inherited by the accepted socket, so the very
	 * first 192 KiB record blocks the worker instead of sitting in the
	 * kernel. */
	int small = 4096;
	(void)setsockopt(link.fd(), SOL_SOCKET, SO_SNDBUF, &small, sizeof(small));

	us::Daemon::Config cfg = one_frame_cfg();

	cfg.frames = 0;
	us::Daemon daemon(cfg, bf, rx, shm, link);

	int cli = connect_tcp(link.port());
	CHECK(cli >= 0);
	(void)setsockopt(cli, SOL_SOCKET, SO_RCVBUF, &small, sizeof(small));

	/* Enough frames that a busy worker must coexist with staged frames. */
	const int kFrames = 8;

	/* A slow reader keeps the worker in a send for ~240 ms per frame, so
	 * the loop necessarily stages while the socket is busy. This is the
	 * condition a real viewer on a slow link creates. */
	std::atomic<bool> reader_stop(false);
	std::thread reader([&] {
		std::vector<uint8_t> b(4096);

		while (!reader_stop.load()) {
			ssize_t n = ::recv(cli, b.data(), b.size(), 0);

			if (n <= 0)
				break;
			std::this_thread::sleep_for(std::chrono::milliseconds(5));
		}
	});

	for (int k = 0; k < kFrames; k++) {
		us_frame_info fi;
		uint32_t seq = static_cast<uint32_t>(2 + 2 * k);

		memset(&fi, 0, sizeof(fi));
		fi.frame_seq = seq;
		fi.n_pw = 1;
		fi.angle_mask = 1;
		bf.fill_pixels(seq, static_cast<uint8_t>(0x10 + k));
		bf.signal_frame(fi);

		/* The mock keeps only the last pending frame, so hand each one
		 * to the loop before signalling the next. */
		for (int i = 0; i < 200; i++) {
			(void)daemon.run_once(5);
			if (daemon.stats().frames_exported >=
			    static_cast<uint64_t>(k + 1))
				break;
		}
	}

	CHECK(daemon.stats().frames_export_dropped >= 1);
	/* The loop staged every completed frame; it did not block on the write. */
	CHECK_EQ(daemon.stats().frames_exported,
		 static_cast<uint64_t>(kFrames));
	CHECK(daemon.export_busy());

	/* Let the slow reader drain the worker, then stop it. */
	CHECK(daemon.flush_exports(10000));
	reader_stop = true;
	(void)::shutdown(cli, SHUT_RDWR);
	reader.join();
	close(cli);
}

/*
 * A service restart during an active stream leaves completed RF frames queued
 * in the socket. They were never armed by this daemon, so they must be
 * discarded before the callback exists; otherwise the first FRAME_DONE after
 * START arms a bank the fabric is not reading (the torn-bank class ADR-0004
 * exists to prevent).
 */
void test_startup_drain_discards_prestart_rf(void)
{
	MockBeamformer bf;
	std::string e;
	std::vector<uint8_t> shared(US_CORE1_SHARED_SIZE, 0);
	us::SharedTelemetry shm;
	us::UdpRfReceiver rx;
	us::FrameLink link;
	us::FrameLink::Config lcfg;
	us::UdpRfReceiver::Config rcfg;
	std::atomic<int> rc(-99);
	struct us_disp_frame_hdr h;
	us_frame_info cur;
	us_frame_info fi;

	printf("== startup drain discards RF completed before START\n");

	bf.support_arm(true);
	memset(&cur, 0, sizeof(cur));
	cur.frame_seq = 0;
	cur.n_pw = 1;
	bf.set_current(cur);
	CHECK(bf.open(&e));
	shm.attach(shared.data(), shared.size());

	lcfg.transport = us::FrameLink::Transport::Tcp;
	lcfg.bind_addr = "127.0.0.1";
	lcfg.port = 0;
	CHECK(link.open(lcfg, &e));

	rcfg.bind_addr = "127.0.0.1";
	rcfg.port = 0;
	rcfg.rcvbuf = us::kRcvbufFloor;
	rcfg.realtime_priority = 0;
	CHECK(rx.open(rcfg, &e));
	rx.attach_arena(bf.rf_bank(0), bf.rf_bank(1));

	uint16_t local_port = 0;
	int rf_sock = udp_client(&local_port);
	CHECK(rf_sock >= 0);

	/* A whole frame is queued before the daemon exists. */
	send_rf_angle(rf_sock, rx.port(), 1, 1, 0);
	kick_next_frame(rf_sock, rx.port(), 2);
	std::this_thread::sleep_for(std::chrono::milliseconds(20));

	us::Daemon daemon(one_frame_cfg(), bf, rx, shm, link);
	std::thread runner([&] { rc = daemon.run(); });

	int cli = connect_tcp(link.port());
	CHECK(cli >= 0);

	/* arm_at_start (the idempotent retry on the START-armed frame) is the
	 * only recorded arm: the stale completion was drained before the
	 * callback was installed, so it never reached arm_for_ingest(). */
	CHECK(wait_for([&] { return bf.arm_calls() >= 1; }, 5000));
	std::this_thread::sleep_for(std::chrono::milliseconds(100));
	CHECK_EQ(bf.arm_calls(), 1u);
	CHECK_EQ(daemon.stats().frames_exported, 0u);

	/* A fresh completion drives the normal cadence and the export. */
	send_rf_angle(rf_sock, rx.port(), 2, 1, 0);
	kick_next_frame(rf_sock, rx.port(), 3);
	CHECK(wait_for([&] { return bf.arm_calls() >= 2; }, 5000));

	memset(&fi, 0, sizeof(fi));
	fi.frame_seq = 1;
	fi.n_pw = 1;
	fi.angle_mask = 1;
	bf.signal_frame(fi);

	memset(&fi, 0, sizeof(fi));
	fi.frame_seq = 2;
	fi.n_pw = 1;
	fi.angle_mask = 1;
	bf.fill_pixels(2, 0x33);
	bf.signal_frame(fi);

	CHECK(read_exact(cli, &h, sizeof(h)));
	us_disp_frame_hdr_ntoh(&h);
	CHECK_EQ(h.frame_seq, 2u);

	runner.join();
	CHECK_EQ(rc.load(), 0);
	close(cli);
	close(rf_sock);
}

/*
 * Startup exactly across 65535 -> 0 -> 1. The frame START arms is
 * FRAME_SEQ + 1, which here is 0, and that frame is the calibration frame.
 * Treating 0 as "no frame yet" drops it, then 1 looks like the first
 * completion and is dropped as a second calibration: two frames lost and the
 * ARM credit for the calibration left held. The expected calibration
 * completion is derived from the sequence read right after START.
 */
void test_frame_seq_wrap_at_startup_exports_one(void)
{
	MockBeamformer bf;
	us::UdpRfReceiver rx;
	us::SharedTelemetry shm;
	us::FrameLink link;
	us::FrameLink::Config lcfg;
	std::atomic<int> rc(-99);
	us::Daemon::Config cfg = one_frame_cfg();
	us_frame_info fi;
	struct us_disp_frame_hdr h;
	std::vector<uint8_t> pix;
	std::string e;

	printf("== FRAME_SEQ wrap at startup: 65535 -> 0 -> 1 exports 1\n");

	bf.support_arm(true);
	memset(&fi, 0, sizeof(fi));
	fi.frame_seq = 65535u;	/* fabric is one frame from the wrap */
	fi.n_pw = 1;
	fi.angle_mask = 1;
	bf.set_current(fi);
	lcfg.transport = us::FrameLink::Transport::Tcp;
	lcfg.bind_addr = "127.0.0.1";
	lcfg.port = 0;
	CHECK(link.open(lcfg, &e));

	us::UdpRfReceiver::Config rcfg;

	rcfg.bind_addr = "127.0.0.1";
	rcfg.port = 0;
	rcfg.rcvbuf = us::kRcvbufFloor;
	CHECK(rx.open(rcfg, &e));
	rx.attach_arena(bf.rf_bank(0), bf.rf_bank(1));

	cfg.frames = 0;
	us::daemon_clear_stop();
	us::Daemon daemon(cfg, bf, rx, shm, link);
	std::thread runner([&] { rc = daemon.run(); });

	int cli = connect_tcp(link.port());
	CHECK(cli >= 0);
	uint16_t local_port = 0;
	int rf_sock = udp_client(&local_port);
	CHECK(rf_sock >= 0);

	/* START armed frame 65535; it completes as 0 and is the calibration
	 * frame. */
	memset(&fi, 0, sizeof(fi));
	fi.frame_seq = 0;
	fi.n_pw = 1;
	fi.angle_mask = 1;
	bf.fill_pixels(0, 0x11);
	bf.signal_frame(fi);
	CHECK(wait_for([&] { return daemon.stats().frames_calibration >= 1; },
		       5000));

	/* The next completion, 1, is an ordinary image and must reach the
	 * wire. */
	send_rf_angle(rf_sock, rx.port(), 2, 1, 0);
	kick_next_frame(rf_sock, rx.port(), 3);
	CHECK(wait_for([&] { return rx.stats().frames_complete >= 1; }, 10000));
	CHECK(wait_for([&] { return bf.arm_calls() >= 2; }, 10000));
	bf.fill_pixels(1, 0x22);
	memset(&fi, 0, sizeof(fi));
	fi.frame_seq = 1;
	fi.n_pw = 1;
	fi.angle_mask = 1;
	bf.signal_frame(fi);
	CHECK(wait_for([&] { return daemon.stats().frames_exported >= 1; },
		       5000));

	us::daemon_request_stop();
	runner.join();
	us::daemon_clear_stop();

	CHECK_EQ(rc.load(), 0);
	CHECK(read_frame_record(cli, &h, &pix));
	CHECK_EQ(h.frame_seq, 1u);
	CHECK((h.flags & US_DISP_FLAG_STALE_RF) == 0u);
	CHECK_EQ(daemon.stats().frames_calibration, 1u);
	CHECK_EQ(daemon.stats().frames_stale, 0u);

	close(cli);
	close(rf_sock);
}

/*
 * FRAME_SEQ is a 16-bit counter. The wrapped values 0 and 1 are ordinary
 * completions: 0 is the 65536th completed frame (bank 1), and 1 after a
 * previous 0 is the next one, not a second calibration frame. Both must be
 * exported, with the ARM credit consumed normally so neither leaks
 * arms_outstanding_ and neither is mislabelled STALE_RF or calibration.
 */
void test_frame_seq_wrap_publishes_zero_and_one(void)
{
	MockBeamformer bf;
	us::UdpRfReceiver rx;
	us::SharedTelemetry shm;
	us::FrameLink link;
	us::FrameLink::Config lcfg;
	std::atomic<int> rc(-99);
	us::Daemon::Config cfg = one_frame_cfg();
	struct us_disp_frame_hdr h;
	us_frame_info fi;
	std::vector<uint8_t> pix;
	std::string e;

	printf("== FRAME_SEQ wrap: 65535 -> 0 -> 1 exports, never calibration\n");

	bf.support_arm(true);
	memset(&fi, 0, sizeof(fi));
	fi.frame_seq = 0;
	fi.n_pw = 1;
	fi.angle_mask = 1;
	bf.set_current(fi);
	lcfg.transport = us::FrameLink::Transport::Tcp;
	lcfg.bind_addr = "127.0.0.1";
	lcfg.port = 0;
	CHECK(link.open(lcfg, &e));

	us::UdpRfReceiver::Config rcfg;

	rcfg.bind_addr = "127.0.0.1";
	rcfg.port = 0;
	rcfg.rcvbuf = us::kRcvbufFloor;
	CHECK(rx.open(rcfg, &e));
	rx.attach_arena(bf.rf_bank(0), bf.rf_bank(1));

	cfg.frames = 2;
	us::daemon_clear_stop();
	us::Daemon daemon(cfg, bf, rx, shm, link);
	std::thread runner([&] { rc = daemon.run(); });

	int cli = connect_tcp(link.port());
	CHECK(cli >= 0);
	uint16_t local_port = 0;
	int rf_sock = udp_client(&local_port);
	CHECK(rf_sock >= 0);

	/* The genuine calibration frame: seq 1 before any wrap. */
	send_rf_angle(rf_sock, rx.port(), 1, 1, 0);
	kick_next_frame(rf_sock, rx.port(), 2);
	CHECK(wait_for([&] { return rx.stats().frames_complete >= 1; }, 10000));
	CHECK(wait_for([&] { return bf.arm_calls() >= 2; }, 10000));
	memset(&fi, 0, sizeof(fi));
	fi.frame_seq = 1;
	fi.n_pw = 1;
	fi.angle_mask = 1;
	bf.signal_frame(fi);
	CHECK(wait_for([&] { return daemon.stats().frames_calibration >= 1; },
		       5000));

	/* Wrapped seq 0: bank 1, an image, not "no frame". */
	send_rf_angle(rf_sock, rx.port(), 2, 1, 0);
	kick_next_frame(rf_sock, rx.port(), 3);
	CHECK(wait_for([&] { return rx.stats().frames_complete >= 2; }, 10000));
	CHECK(wait_for([&] { return bf.arm_calls() >= 3; }, 10000));
	bf.fill_pixels(0, 0x33);
	memset(&fi, 0, sizeof(fi));
	fi.frame_seq = 0;
	fi.n_pw = 1;
	fi.angle_mask = 1;
	bf.signal_frame(fi);
	CHECK(wait_for([&] { return daemon.stats().frames_exported >= 1; }, 5000));

	/* Seq 1 after the wrap: an ordinary frame, not calibration. */
	send_rf_angle(rf_sock, rx.port(), 3, 1, 0);
	kick_next_frame(rf_sock, rx.port(), 4);
	CHECK(wait_for([&] { return rx.stats().frames_complete >= 3; }, 10000));
	CHECK(wait_for([&] { return bf.arm_calls() >= 4; }, 10000));
	bf.fill_pixels(1, 0x44);
	memset(&fi, 0, sizeof(fi));
	fi.frame_seq = 1;
	fi.n_pw = 1;
	fi.angle_mask = 1;
	bf.signal_frame(fi);
	CHECK(wait_for([&] { return daemon.stats().frames_exported >= 2; }, 5000));

	us::daemon_request_stop();
	runner.join();
	us::daemon_clear_stop();

	CHECK_EQ(rc.load(), 0);
	CHECK(read_frame_record(cli, &h, &pix));
	CHECK_EQ(h.frame_seq, 0u);
	CHECK((h.flags & US_DISP_FLAG_ARM_GATE) != 0u);
	CHECK((h.flags & US_DISP_FLAG_STALE_RF) == 0u);
	CHECK(read_frame_record(cli, &h, &pix));
	CHECK_EQ(h.frame_seq, 1u);
	CHECK((h.flags & US_DISP_FLAG_STALE_RF) == 0u);
	CHECK_EQ(daemon.stats().frames_calibration, 1u);
	CHECK_EQ(daemon.stats().frames_stale, 0u);
	close(cli);
	close(rf_sock);
}

/*
 * START already bought one frame. If the daemon's idempotent arm_at_start()
 * is skipped by the driver's idle parity, that credit must not be zeroed:
 * dropping it made the next completion look unarmed and exported it as
 * STALE_RF (the restart off-by-one).
 */
void test_skipped_start_arm_keeps_the_credit(void)
{
	MockBeamformer bf;
	us::UdpRfReceiver rx;
	us::SharedTelemetry shm;
	us::FrameLink link;
	us::FrameLink::Config lcfg;
	std::atomic<int> rc(-99);
	us::Daemon::Config cfg = one_frame_cfg();
	struct us_disp_frame_hdr h;
	us_frame_info fi;
	std::vector<uint8_t> pix;
	std::string e;

	printf("== ADR-0004: a START parity skip keeps its one ARM credit\n");

	bf.support_arm(true);
	bf.skip_next_arm(true);
	memset(&fi, 0, sizeof(fi));
	fi.frame_seq = 0;
	fi.n_pw = 1;
	fi.angle_mask = 1;
	bf.set_current(fi);
	lcfg.transport = us::FrameLink::Transport::Tcp;
	lcfg.bind_addr = "127.0.0.1";
	lcfg.port = 0;
	CHECK(link.open(lcfg, &e));

	us::UdpRfReceiver::Config rcfg;

	rcfg.bind_addr = "127.0.0.1";
	rcfg.port = 0;
	rcfg.rcvbuf = us::kRcvbufFloor;
	CHECK(rx.open(rcfg, &e));
	rx.attach_arena(bf.rf_bank(0), bf.rf_bank(1));

	cfg.frames = 1;
	us::daemon_clear_stop();
	us::Daemon daemon(cfg, bf, rx, shm, link);
	std::thread runner([&] { rc = daemon.run(); });

	int cli = connect_tcp(link.port());
	CHECK(cli >= 0);
	uint16_t local_port = 0;
	int rf_sock = udp_client(&local_port);
	CHECK(rf_sock >= 0);

	/* START armed frame 0; arm_at_start was skipped. RF frame 1 queues the
	 * next ARM behind it, so START's frame and RF frame 1 are both paid
	 * for. */
	send_rf_angle(rf_sock, rx.port(), 1, 1, 0);
	kick_next_frame(rf_sock, rx.port(), 2);
	CHECK(wait_for([&] { return rx.stats().frames_complete >= 1; }, 10000));
	CHECK(wait_for([&] { return bf.arm_calls() >= 2; }, 10000));

	/* Calibration consumes the START credit. */
	memset(&fi, 0, sizeof(fi));
	fi.frame_seq = 1;
	fi.n_pw = 1;
	fi.angle_mask = 1;
	bf.signal_frame(fi);
	CHECK(wait_for([&] { return daemon.stats().frames_calibration >= 1; },
		       5000));

	/* This completion is the one the queued ARM bought; it must be fresh. */
	bf.fill_pixels(2, 0x55);
	memset(&fi, 0, sizeof(fi));
	fi.frame_seq = 2;
	fi.n_pw = 1;
	fi.angle_mask = 1;
	bf.signal_frame(fi);
	CHECK(wait_for([&] { return daemon.stats().frames_exported >= 1; }, 5000));

	us::daemon_request_stop();
	runner.join();
	us::daemon_clear_stop();

	CHECK_EQ(rc.load(), 0);
	CHECK(read_frame_record(cli, &h, &pix));
	CHECK_EQ(h.frame_seq, 2u);
	CHECK((h.flags & US_DISP_FLAG_STALE_RF) == 0u);
	CHECK_EQ(daemon.stats().frames_stale, 0u);
	close(cli);
	close(rf_sock);
}

/*
 * The sender's own frame_seq is 16 bits too. 65535 -> 0 is the next frame,
 * not a new stream: treating it as a restart STOP/STARTed a healthy stream
 * and dropped the frame.
 */
void test_sender_frame_seq_wrap_is_not_a_restart(void)
{
	MockBeamformer bf;
	us::UdpRfReceiver rx;
	us::SharedTelemetry shm;
	us::FrameLink link;
	us::FrameLink::Config lcfg;
	std::atomic<int> rc(-99);
	us::Daemon::Config cfg = one_frame_cfg();
	us_frame_info cur;
	std::string e;

	printf("== sender FRAME_SEQ wrap 65535 -> 0 is not a restart\n");

	bf.support_arm(true);
	memset(&cur, 0, sizeof(cur));
	cur.frame_seq = 0;
	cur.n_pw = 1;
	cur.angle_mask = 1;
	bf.set_current(cur);

	lcfg.transport = us::FrameLink::Transport::Tcp;
	lcfg.bind_addr = "127.0.0.1";
	lcfg.port = 0;
	CHECK(link.open(lcfg, &e));

	us::UdpRfReceiver::Config rcfg;

	rcfg.bind_addr = "127.0.0.1";
	rcfg.port = 0;
	rcfg.rcvbuf = us::kRcvbufFloor;
	CHECK(rx.open(rcfg, &e));
	rx.attach_arena(bf.rf_bank(0), bf.rf_bank(1));

	cfg.frames = 0;			/* stopped manually below */
	us::daemon_clear_stop();
	us::Daemon daemon(cfg, bf, rx, shm, link);
	std::thread runner([&] { rc = daemon.run(); });

	int cli = connect_tcp(link.port());
	CHECK(cli >= 0);
	uint16_t local_port = 0;
	int rf_sock = udp_client(&local_port);
	CHECK(rf_sock >= 0);

	send_rf_angle(rf_sock, rx.port(), 0xFFFFu, 1, 0);
	kick_next_frame(rf_sock, rx.port(), 0);
	CHECK(wait_for([&] { return rx.stats().frames_complete >= 1; }, 10000));
	CHECK(wait_for([&] { return bf.arm_calls() >= 2; }, 10000));

	send_rf_angle(rf_sock, rx.port(), 0, 1, 0);
	kick_next_frame(rf_sock, rx.port(), 1);
	CHECK(wait_for([&] { return rx.stats().frames_complete >= 2; }, 10000));
	/* No wait on an ARM: the first ARM is still outstanding (no fabric
	 * completion in this test), so the daemon may legitimately skip this
	 * frame. What must not happen is a STOP/START. */

	us::daemon_request_stop();
	runner.join();
	us::daemon_clear_stop();

	CHECK_EQ(rc.load(), 0);
	CHECK_EQ(bf.start_calls(), 1u);	/* only the initial START */
	CHECK_EQ(bf.stop_calls(), 0u);
	CHECK_EQ(daemon.stats().frames_arm_refused, 0u);
	close(cli);
	close(rf_sock);
}

/*
 * A control SET that changes N_pw while a frame is in flight must not
 * relabel the frame's header: the fabric ran the depth it was armed with.
 */
void test_exported_n_pw_is_the_armed_value(void)
{
	MockBeamformer bf;
	us::UdpRfReceiver rx;
	us::SharedTelemetry shm;
	us::FrameLink link;
	us::FrameLink::Config lcfg;
	std::atomic<int> rc(-99);
	us::Daemon::Config cfg = one_frame_cfg();
	struct us_disp_ctrl ctrl;
	struct us_disp_ctrl ack;
	struct us_disp_frame_hdr h;
	us_frame_info fi;
	std::vector<uint8_t> pix;
	std::string e;

	printf("== header N_pw is the armed depth across a live mode change\n");

	bf.support_arm(true);
	memset(&fi, 0, sizeof(fi));
	fi.frame_seq = 0;
	fi.n_pw = 1;
	fi.angle_mask = 1;
	bf.set_current(fi);
	lcfg.transport = us::FrameLink::Transport::Tcp;
	lcfg.bind_addr = "127.0.0.1";
	lcfg.port = 0;
	CHECK(link.open(lcfg, &e));

	us::UdpRfReceiver::Config rcfg;

	rcfg.bind_addr = "127.0.0.1";
	rcfg.port = 0;
	rcfg.rcvbuf = us::kRcvbufFloor;
	CHECK(rx.open(rcfg, &e));
	rx.attach_arena(bf.rf_bank(0), bf.rf_bank(1));

	cfg.frames = 1;
	us::daemon_clear_stop();
	us::Daemon daemon(cfg, bf, rx, shm, link);
	std::thread runner([&] { rc = daemon.run(); });

	int cli = connect_tcp(link.port());
	CHECK(cli >= 0);
	uint16_t local_port = 0;
	int rf_sock = udp_client(&local_port);
	CHECK(rf_sock >= 0);

	send_rf_angle(rf_sock, rx.port(), 1, 1, 0);
	kick_next_frame(rf_sock, rx.port(), 2);
	CHECK(wait_for([&] { return rx.stats().frames_complete >= 1; }, 10000));
	CHECK(wait_for([&] { return bf.arm_calls() >= 2; }, 10000));

	/* Switch to N_pw 3 while the armed frame is still running. */
	ctrl = make_control(1, 3);
	ctrl.theta_q21[0] = 0;
	ctrl.theta_q21[1] = 1000;
	ctrl.theta_q21[2] = -1000;
	CHECK(send_control_tcp(cli, ctrl, false));
	CHECK(read_exact(cli, &ack, sizeof(ack)));
	us_disp_ctrl_ntoh(&ack);
	CHECK((ack.flags & US_DISP_ACK_OK) != 0u);
	CHECK_EQ(bf.n_pw_, 3u);

	/* The driver reports the new mode on completion; the header must keep
	 * describing the frame the fabric actually ran. */
	bf.fill_pixels(2, 0x66);
	memset(&fi, 0, sizeof(fi));
	fi.frame_seq = 2;
	fi.n_pw = 3;
	fi.angle_mask = 7;
	bf.signal_frame(fi);

	us::daemon_request_stop();
	runner.join();
	us::daemon_clear_stop();

	CHECK_EQ(rc.load(), 0);
	CHECK(read_frame_record(cli, &h, &pix));
	CHECK_EQ(h.frame_seq, 2u);
	CHECK_EQ(h.n_pw, 1u);
	CHECK_EQ(h.angle_mask, 1u);
	close(cli);
	close(rf_sock);
}

/*
 * A rejected control must not reach the driver or Core 1: validate the type
 * and every hardware field (including the Q2.21 steering bounds) first.
 */
void test_bad_control_never_half_commits(void)
{
	MockBeamformer bf;
	us::UdpRfReceiver rx;
	us::SharedTelemetry shm;
	std::vector<uint8_t> shared(US_CORE1_SHARED_SIZE, 0);
	us::FrameLink link;
	us::Daemon::Config cfg = one_frame_cfg();
	struct us_disp_ctrl c;
	struct us_disp_ctrl ack;
	std::string e;

	printf("== control validation: type, steering bounds, no half commit\n");

	bf.support_arm(true);
	shm.attach(shared.data(), shared.size());
	us::daemon_clear_stop();
	us::Daemon daemon(cfg, bf, rx, shm, link);

	c = make_control(1, 3);
	c.theta_q21[1] = US_TX_THETA_Q21_MAX + 1;
	memset(&ack, 0, sizeof(ack));
	CHECK(daemon.apply_control(c, &ack));
	CHECK((ack.flags & US_DISP_ACK_BAD_FIELD) != 0u);
	CHECK_EQ(bf.n_pw_, 0u);		/* SET_NPW never ran */
	CHECK_EQ(bf.n_angles_, 0u);	/* SET_ANGLES never ran */
	CHECK_EQ(bf.gain_, 0u);
	CHECK_EQ(bf.log_ref_, 0u);
	CHECK_EQ(mailbox(shared)->seq, 0u);	/* no ROI write */

	/* An invalid ROI is rejected before the first hardware ioctl: the
	 * ACK says ROI_INVALID and n_pw/gain/log never move. */
	c = make_control(3, 1);
	c.roi_ant1 = c.roi_post0;	/* overlapping wall windows */
	memset(&ack, 0, sizeof(ack));
	CHECK(daemon.apply_control(c, &ack));
	CHECK((ack.flags & US_DISP_ACK_ROI_INVALID) != 0u);
	CHECK_EQ(bf.n_pw_, 0u);
	CHECK_EQ(bf.n_angles_, 0u);
	CHECK_EQ(bf.gain_, 0u);
	CHECK_EQ(bf.log_ref_, 0u);
	CHECK_EQ(mailbox(shared)->seq, 0u);

	/* A datagram that is not a SET is refused before anything happens. */
	c = make_control(2, 1);
	c.type = US_DISP_CTRL_ACK;
	CHECK(!daemon.apply_control(c, &ack));
	CHECK_EQ(bf.n_pw_, 0u);
	CHECK_EQ(mailbox(shared)->seq, 0u);
}

/*
 * A failure late in the ioctl sequence must put the earlier writes back, and
 * a rejected SET must echo the ROI that is actually active. Otherwise the
 * fabric keeps n_pw/gain/log from a command the daemon reports as failed, and
 * a viewer that resends after BAD_FIELD overwrites its own good geometry.
 */
void test_control_rollback_and_active_roi_echo(void)
{
	MockBeamformer bf;
	us::UdpRfReceiver rx;
	us::SharedTelemetry shm;
	us::FrameLink link;
	std::vector<uint8_t> shared(US_CORE1_SHARED_SIZE, 0);
	us::Daemon::Config cfg = one_frame_cfg();
	struct us_disp_ctrl c;
	struct us_disp_ctrl ack;
	std::string e;

	printf("== control failure rolls back and echoes active ROI\n");

	shm.attach(shared.data(), shared.size());
	us::daemon_clear_stop();
	us::Daemon daemon(cfg, bf, rx, shm, link);

	c = make_control(1, 3);
	c.gain_shift = 5;
	c.log_ref_peak = 222;
	for (uint32_t i = 0; i < 3; ++i)
		c.theta_q21[i] = static_cast<int32_t>(100 * (i + 1));
	CHECK(daemon.apply_control(c, &ack));
	CHECK((ack.flags & US_DISP_ACK_OK) != 0u);
	CHECK_EQ(bf.n_pw_, 3u);
	CHECK_EQ(bf.gain_, 5u);
	CHECK_EQ(bf.log_ref_, 222u);
	CHECK_EQ(bf.angles_[0], 100);
	CHECK_EQ(mailbox(shared)->seq, 1u);

	/* SET_ANGLES fails after SET_NPW/GAIN/LOG_REF landed. */
	bf.fail_next_angles(true);
	c = make_control(2, 1);
	c.gain_shift = 9;
	c.log_ref_peak = 99;
	c.theta_q21[0] = -500;
	memset(&ack, 0, sizeof(ack));
	CHECK(daemon.apply_control(c, &ack));
	CHECK((ack.flags & US_DISP_ACK_BAD_FIELD) != 0u);
	CHECK_EQ(bf.n_pw_, 3u);		/* rolled back */
	CHECK_EQ(bf.n_angles_, 3u);
	CHECK_EQ(bf.gain_, 5u);
	CHECK_EQ(bf.log_ref_, 222u);
	CHECK_EQ(bf.angles_[0], 100);
	CHECK_EQ(mailbox(shared)->seq, 1u);	/* no second ROI write */

	/* A rejected field still reports the geometry the tracker runs. */
	c = make_control(3, 1);
	c.gain_shift = 99;		/* BAD_FIELD */
	c.roi_x0 = 100;
	c.roi_x1 = 130;
	c.roi_z0 = 120;
	c.roi_z1 = 300;
	c.roi_ant0 = 120;
	c.roi_ant1 = 180;
	c.roi_post0 = 220;
	c.roi_post1 = 300;
	c.roi_min_span = 8;
	c.roi_max_span = 180;
	memset(&ack, 0, sizeof(ack));
	CHECK(daemon.apply_control(c, &ack));
	CHECK((ack.flags & US_DISP_ACK_BAD_FIELD) != 0u);
	CHECK_EQ(ack.n_pw, 3u);
	CHECK_EQ(ack.gain_shift, 5u);	/* active, not the packet's 99 */
	CHECK_EQ(ack.roi_x0, 112u);	/* active, not the packet's 100 */
	CHECK_EQ(ack.roi_x1, 143u);
	CHECK_EQ(ack.roi_z0, 96u);
	CHECK_EQ(ack.roi_z1, 384u);
}

/*
 * UDP peer learning happens only for a well-formed SET, and a datagram the
 * kernel truncated (MSG_TRUNC) is not a short packet.
 */
void test_udp_control_learning_requires_a_valid_set(void)
{
	us::FrameLink link;
	us::FrameLink::Config lcfg;
	struct us_disp_ctrl c;
	struct us_disp_ctrl wire;
	struct us_disp_ctrl out;
	struct us_disp_ctrl ack;
	uint8_t oversized[sizeof(struct us_disp_ctrl) + 8];
	std::string e;

	printf("== UDP control: learn only a valid SET, reject MSG_TRUNC\n");

	lcfg.transport = us::FrameLink::Transport::Udp;
	lcfg.bind_addr = "127.0.0.1";
	lcfg.port = 0;
	CHECK(link.open(lcfg, &e));

	int sock = socket(AF_INET, SOCK_DGRAM | SOCK_CLOEXEC, 0);
	CHECK(sock >= 0);
	struct sockaddr_in sa;

	memset(&sa, 0, sizeof(sa));
	sa.sin_family = AF_INET;
	sa.sin_port = htons(link.port());
	(void)inet_pton(AF_INET, "127.0.0.1", &sa.sin_addr);

	memset(&ack, 0, sizeof(ack));
	ack.magic = US_DISP_CTRL_MAGIC;
	ack.version = US_DISP_CTRL_VERSION;
	ack.type = US_DISP_CTRL_ACK;
	ack.len = US_DISP_CTRL_LEN;

	/* 1. A non-SET packet must not be learned as the peer. */
	c = make_control(1, 1);
	c.type = US_DISP_CTRL_ACK;
	wire = c;
	us_disp_ctrl_hton(&wire);
	CHECK(sendto(sock, &wire, sizeof(wire), 0,
		     reinterpret_cast<sockaddr *>(&sa), sizeof(sa)) ==
	      static_cast<ssize_t>(sizeof(wire)));
	{
		struct pollfd p = { link.fd(), POLLIN, 0 };

		CHECK(::poll(&p, 1, 500) > 0);
		CHECK(link.recv_ctrl(&out, &e) <= 0);
	}
	CHECK(!link.send_ctrl(ack, &e));	/* no peer was learned */

	/* 2. An oversized SET is truncated by the kernel: drop it. */
	c = make_control(2, 1);
	wire = c;
	us_disp_ctrl_hton(&wire);
	memset(oversized, 0, sizeof(oversized));
	memcpy(oversized, &wire, sizeof(wire));
	CHECK(sendto(sock, oversized, sizeof(oversized), 0,
		     reinterpret_cast<sockaddr *>(&sa), sizeof(sa)) ==
	      static_cast<ssize_t>(sizeof(oversized)));
	{
		struct pollfd p = { link.fd(), POLLIN, 0 };

		CHECK(::poll(&p, 1, 500) > 0);
		CHECK(link.recv_ctrl(&out, &e) <= 0);
	}
	CHECK(!link.send_ctrl(ack, &e));

	/* 3. A well-formed SET is accepted and teaches the peer. */
	c = make_control(3, 1);
	wire = c;
	us_disp_ctrl_hton(&wire);
	CHECK(sendto(sock, &wire, sizeof(wire), 0,
		     reinterpret_cast<sockaddr *>(&sa), sizeof(sa)) ==
	      static_cast<ssize_t>(sizeof(wire)));
	CHECK(wait_for([&] { return link.recv_ctrl(&out, &e) == 1; }, 2000));
	CHECK(link.send_ctrl(ack, &e));
	close(sock);
}

int main(void)
{
	printf("us_daemon loopback test\n");

	test_header_contract();
	test_seqlock_and_mailbox();
	test_halted_core_is_not_telemetry();
	test_control_without_shared();
	test_calibration_frame_discarded();
	test_completed_bank_phase();
	test_tcp_loopback();
	test_multi_angle_npw3();
	test_udp_loopback();
	test_framelink_udp_concurrent();
	test_stale_rf_flag();
	test_arm_gate_no_export_without_rf();
	test_arm_gate_one_arm_per_rf_frame();
	test_arm_gate_stale_counts_arms();
	test_arm_gate_skipped_arm_is_not_outstanding();
	test_arm_gate_stream_restart();
	test_arm_gate_restart_failure_is_fatal();
	test_arm_gate_refusal_is_fatal();
	test_export_worker_drops_instead_of_blocking();
	test_startup_drain_discards_prestart_rf();
	test_frame_seq_wrap_publishes_zero_and_one();
	test_frame_seq_wrap_at_startup_exports_one();
	test_skipped_start_arm_keeps_the_credit();
	test_sender_frame_seq_wrap_is_not_a_restart();
	test_exported_n_pw_is_the_armed_value();
	test_bad_control_never_half_commits();
	test_control_rollback_and_active_roi_echo();
	test_udp_control_learning_requires_a_valid_set();
	test_startup_state_follows_get_info();

	if (failures != 0) {
		printf("FAILED us_daemon: %d failure(s) in %d checks\n", failures,
		       checks);
		return 1;
	}
	printf("PASS us_daemon: %d checks, TCP + UDP loopback, telemetry seqlock\n",
	       checks);
	return 0;
}
