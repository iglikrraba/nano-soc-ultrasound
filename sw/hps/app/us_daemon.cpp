// SPDX-License-Identifier: GPL-2.0-only
/*
 * us_daemon.cpp - Core 0 orchestrator: RF UDP -> beamformer -> display.
 *
 *    ./us_daemon --rf-port 5000 --listen 0.0.0.0:7000 [--udp] [--frames N]
 *
 * The data path copies a pixel frame exactly once:
 *
 *   UdpRfReceiver --(datagram payload)--> RF_A/RF_B mmap (fabric source)
 *   fabric PIX_A/PIX_B mmap --(one snapshot)--> cached buffer -> send()
 *
 * The pixel bank is `pgprot_writecombine`, so every load is a bus transaction.
 * A frame is exported by copying the bank once into a reused cached buffer and
 * then computing the CRC and writing the socket from that buffer. Deriving
 * both from the mapping (as an earlier version did) took long enough that the
 * fabric could recycle the bank between the CRC pass and the send, which is
 * exactly the header/payload CRC mismatch seen on live silicon. FRAME_SEQ == 1
 * is the calibration frame and is never sent (C1).
 *
 * Arm cadence (C3): ADR-0004 closes it with US_IOCTL_ARM. The daemon arms one
 * frame for every completed RF frame (the ingest callback names the frame it
 * just finished), and the driver's FRAME_DONE publishes without re-arming.
 * A sender that stops therefore produces no new frames instead of a valid-CRC
 * image of old DDR. If the driver predates the ioctl (-ENOTTY) the daemon logs
 * "C3 unmitigated", keeps the legacy re-arm cadence and keeps raising
 * US_DISP_FLAG_STALE_RF. A parity refusal (-EINVAL) is fatal: it means the
 * sender and the fabric have drifted, which is exactly the C3 failure.
 *
 * The only optional piece is the Core 1 shared block: it lives in the same
 * reserved-memory carve-out as the pools but is not exposed through an mmap
 * selector (the driver maps RF/PIX/ACC only). A /dev/mem mapping is the
 * smallest change that does not touch the frozen driver ABI. If it is not
 * available, frames still stream and the header says telemetry is invalid.
 */
#include "us_daemon.hpp"
#include "us_roi_validate.h"

#include "us_angle_q21.h"	/* Q2.21 steering bounds, one definition */

#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <signal.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/poll.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>

#include <cerrno>
#include <chrono>
#include <cstring>
#include <utility>

#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ != __ORDER_LITTLE_ENDIAN__
#error "us_daemon assumes the little-endian HPS; the wire helpers are explicit"
#endif

namespace us {
namespace {

const char *errno_text(int e)
{
	return strerror(e);
}

bool set_sock_timeouts(int fd, int send_s, int recv_ms)
{
	struct timeval tv;

	tv.tv_sec = send_s;
	tv.tv_usec = 0;
	if (setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof(tv)) != 0)
		return false;

	tv.tv_sec = recv_ms / 1000;
	tv.tv_usec = (recv_ms % 1000) * 1000;
	if (setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv)) != 0)
		return false;
	return true;
}

void roi_shape_from_ctrl(const struct us_disp_ctrl &c,
			 struct us_roi_shape *roi)
{
	roi->x0 = c.roi_x0;
	roi->x1 = c.roi_x1;
	roi->z0 = c.roi_z0;
	roi->z1 = c.roi_z1;
	roi->ant0 = c.roi_ant0;
	roi->ant1 = c.roi_ant1;
	roi->post0 = c.roi_post0;
	roi->post1 = c.roi_post1;
	roi->min_span = c.roi_min_span;
	roi->max_span = c.roi_max_span;
	roi->xstep = c.roi_xstep;
	roi->smooth = c.roi_smooth;
}

bool valid_roi_shape(const struct us_disp_ctrl &c)
{
	struct us_roi_shape roi;

	roi_shape_from_ctrl(c, &roi);
	return us_roi_validate(&roi, nullptr, nullptr) == US_ROI_OK;
}

}  // namespace

/* --------------------------------------------------------------------- */
/* Signal handling                                                       */
/* --------------------------------------------------------------------- */
namespace {
volatile sig_atomic_t g_stop = 0;

[[maybe_unused]] void on_signal(int)
{
	g_stop = 1;
}
}  // namespace

void daemon_request_stop()
{
	g_stop = 1;
}

void daemon_clear_stop()
{
	g_stop = 0;
}

bool Daemon::stop_requested() const
{
	return g_stop != 0;
}

/* --------------------------------------------------------------------- */
/* DevBeamformer                                                         */
/* --------------------------------------------------------------------- */
DevBeamformer::DevBeamformer(std::string path) : path_(std::move(path))
{
}

DevBeamformer::~DevBeamformer()
{
	close();
}

void DevBeamformer::close()
{
	if (rf_a_ != nullptr)
		munmap(rf_a_, rf_len_);
	if (rf_b_ != nullptr)
		munmap(rf_b_, rf_len_);
	if (pix_ != nullptr)
		munmap(pix_, pix_len_);
	rf_a_ = nullptr;
	rf_b_ = nullptr;
	pix_ = nullptr;
	if (fd_ >= 0) {
		::close(fd_);
		fd_ = -1;
	}
}

bool DevBeamformer::open(std::string *err)
{
	close();

	fd_ = ::open(path_.c_str(), O_RDWR | O_CLOEXEC);
	if (fd_ < 0) {
		if (err)
			*err = path_ + ": " + errno_text(errno);
		return false;
	}

	memset(&info_, 0, sizeof(info_));
	if (ioctl(fd_, US_IOCTL_GET_INFO, &info_) != 0) {
		if (err)
			*err = "GET_INFO: " + std::string(errno_text(errno));
		close();
		return false;
	}

	if (info_.lateral != US_DISP_WIDTH || info_.depth != US_DISP_HEIGHT ||
	    info_.mmap_window != US_MMAP_WINDOW_SIZE ||
	    info_.n_banks != US_BANK_COUNT) {
		if (err)
			*err = "geometry/bank mismatch: " +
			       std::to_string(info_.lateral) + "x" +
			       std::to_string(info_.depth) + ", window " +
			       std::to_string(info_.mmap_window);
		close();
		return false;
	}

	rf_len_ = US_POOL_RF_BANK_BYTES;
	pix_len_ = US_POOL_PIX_A_SIZE + US_POOL_PIX_B_SIZE;

	rf_a_ = static_cast<uint8_t *>(mmap(nullptr, rf_len_,
					    PROT_READ | PROT_WRITE, MAP_SHARED,
					    fd_, US_MMAP_RF_A));
	if (rf_a_ == MAP_FAILED) {
		rf_a_ = nullptr;
		if (err)
			*err = "mmap RF_A: " + std::string(errno_text(errno));
		close();
		return false;
	}

	rf_b_ = static_cast<uint8_t *>(mmap(nullptr, rf_len_,
					    PROT_READ | PROT_WRITE, MAP_SHARED,
					    fd_, US_MMAP_RF_B));
	if (rf_b_ == MAP_FAILED) {
		rf_b_ = nullptr;
		if (err)
			*err = "mmap RF_B: " + std::string(errno_text(errno));
		close();
		return false;
	}

	pix_ = static_cast<uint8_t *>(mmap(nullptr, pix_len_,
					   PROT_READ | PROT_WRITE, MAP_SHARED,
					   fd_, US_MMAP_PIXEL));
	if (pix_ == MAP_FAILED) {
		pix_ = nullptr;
		if (err)
			*err = "mmap PIX: " + std::string(errno_text(errno));
		close();
		return false;
	}

	return true;
}

bool DevBeamformer::get_frame(us_frame_info *fi, std::string *err)
{
	if (fd_ < 0 || fi == nullptr) {
		if (err)
			*err = "device is not open";
		return false;
	}
	if (ioctl(fd_, US_IOCTL_GET_FRAME, fi) != 0) {
		if (err)
			*err = "GET_FRAME: " + std::string(errno_text(errno));
		return false;
	}
	/* FRAME_SEQ == 0 is a valid answer once the 16-bit counter has wrapped;
	 * frame_seq_acceptable() distinguishes it from "nothing completed yet"
	 * using the daemon's own history. */
	return true;
}

bool DevBeamformer::peek_frame(us_frame_info *fi, std::string *err)
{
	if (fd_ < 0 || fi == nullptr) {
		if (err)
			*err = "device is not open";
		return false;
	}
	if (ioctl(fd_, US_IOCTL_GET_FRAME, fi) != 0) {
		if (err)
			*err = "GET_FRAME: " + std::string(errno_text(errno));
		return false;
	}
	/* Unlike get_frame(), a sequence of 0 is a valid answer: it is the
	 * calibration frame a fresh START has just armed (ADR-0004). */
	return true;
}

uint8_t *DevBeamformer::rf_bank(int bank)
{
	return (bank & 1) != 0 ? rf_b_ : rf_a_;
}

const uint8_t *DevBeamformer::pixel_bank(uint32_t frame_seq) const
{
	if (pix_ == nullptr)
		return nullptr;
	/* The frame of record is FRAME_SEQ - 1, not FRAME_SEQ: the fabric counts
	 * completed frames (ADR-0003 amendment 2026-11-24). A wrapped sequence
	 * of 0 names the bank of completed frame 65535 (bank 1), which is why
	 * the caller's acceptance test, not `frame_seq_valid`, gets here. */
	return pix_ + pixel_bank_offset(frame_seq);
}

bool DevBeamformer::pixels_ready(uint32_t frame_seq) const
{
	(void)frame_seq;
	return pix_ != nullptr;
}

bool DevBeamformer::set_drops(uint32_t drops, std::string *err)
{
	uint32_t v = drops;

	if (fd_ < 0 || ioctl(fd_, US_IOCTL_SET_DROPS, &v) != 0) {
		if (err)
			*err = "SET_DROPS: " + std::string(errno_text(errno));
		return false;
	}
	return true;
}

bool DevBeamformer::set_n_pw(uint32_t n_pw, std::string *err)
{
	uint32_t v = n_pw;

	if (fd_ < 0 || ioctl(fd_, US_IOCTL_SET_NPW, &v) != 0) {
		if (err)
			*err = "SET_NPW: " + std::string(errno_text(errno));
		return false;
	}
	return true;
}

bool DevBeamformer::set_gain(uint32_t gain_shift, std::string *err)
{
	uint32_t v = gain_shift;

	if (fd_ < 0 || ioctl(fd_, US_IOCTL_SET_GAIN, &v) != 0) {
		if (err)
			*err = "SET_GAIN: " + std::string(errno_text(errno));
		return false;
	}
	return true;
}

bool DevBeamformer::set_log_ref(uint32_t peak, std::string *err)
{
	uint32_t v = peak;

	if (fd_ < 0 || ioctl(fd_, US_IOCTL_SET_LOG_REF, &v) != 0) {
		if (err)
			*err = "SET_LOG_REF: " + std::string(errno_text(errno));
		return false;
	}
	return true;
}

bool DevBeamformer::set_log_mode(uint32_t mode, std::string *err)
{
	uint32_t v = mode;

	if (fd_ < 0 || ioctl(fd_, US_IOCTL_SET_LOG_MODE, &v) != 0) {
		if (err)
			*err = "SET_LOG_MODE: " + std::string(errno_text(errno));
		return false;
	}
	return true;
}

bool DevBeamformer::set_angles(const us_angle *angles, size_t n,
			       std::string *err)
{
	us_angle tab[US_ANGLES_MAX];

	if (fd_ < 0 || angles == nullptr || n == 0 || n > US_ANGLES_MAX) {
		if (err)
			*err = "SET_ANGLES: bad argument";
		return false;
	}
	memset(tab, 0, sizeof(tab));
	memcpy(tab, angles, n * sizeof(tab[0]));
	if (ioctl(fd_, US_IOCTL_SET_ANGLES, tab) != 0) {
		if (err)
			*err = "SET_ANGLES: " + std::string(errno_text(errno));
		return false;
	}
	return true;
}

bool DevBeamformer::start(std::string *err)
{
	if (fd_ < 0 || ioctl(fd_, US_IOCTL_START, 0) != 0) {
		if (err)
			*err = "START: " + std::string(errno_text(errno));
		return false;
	}
	return true;
}

bool DevBeamformer::stop()
{
	return fd_ >= 0 && ioctl(fd_, US_IOCTL_STOP, 0) == 0;
}

Beamformer::ArmResult DevBeamformer::arm(const struct us_arm &req,
					 std::string *err)
{
	struct us_arm copy = req;
	int ret;

	if (fd_ < 0) {
		if (err)
			*err = "ARM: device not open";
		return ArmResult::Error;
	}
	ret = ioctl(fd_, US_IOCTL_ARM, &copy);
	if (ret == 0)
		return ArmResult::Armed;
	if (ret > 0)
		return ArmResult::Skipped;
	if (errno == ENOTTY)
		return ArmResult::Unsupported;
	if (err)
		*err = "ARM(" + std::to_string(req.frame_seq) + ", bank " +
		       std::to_string(req.bank) + "): " + errno_text(errno);
	return ArmResult::Error;
}

/* --------------------------------------------------------------------- */
/* SharedTelemetry                                                       */
/* --------------------------------------------------------------------- */
SharedTelemetry::~SharedTelemetry()
{
	close();
}

void SharedTelemetry::close()
{
	if (map_ != nullptr)
		munmap(map_, map_len_);
	map_ = nullptr;
	map_len_ = 0;
	block_ = nullptr;
	bytes_ = 0;
}

bool SharedTelemetry::open_devmem(const std::string &path, std::string *err)
{
	long page = sysconf(_SC_PAGESIZE);
	uint32_t base = US_CORE1_SHARED_PHYS;

	close();

	if (page <= 0) {
		if (err)
			*err = "unknown page size";
		return false;
	}

	int fd = ::open(path.c_str(), O_RDWR | O_SYNC | O_CLOEXEC);
	if (fd < 0) {
		if (err)
			*err = path + ": " + errno_text(errno);
		return false;
	}

	uint32_t aligned = base & ~(static_cast<uint32_t>(page) - 1u);
	size_t delta = base - aligned;
	map_len_ = delta + US_CORE1_SHARED_SIZE;
	map_ = static_cast<uint8_t *>(mmap(nullptr, map_len_,
					   PROT_READ | PROT_WRITE, MAP_SHARED,
					   fd, static_cast<off_t>(aligned)));
	int saved = errno;
	::close(fd);
	if (map_ == MAP_FAILED) {
		map_ = nullptr;
		map_len_ = 0;
		if (err)
			*err = "mmap " + path + ": " + errno_text(saved);
		return false;
	}

	block_ = map_ + delta;
	bytes_ = US_CORE1_SHARED_SIZE;
	return true;
}

void SharedTelemetry::attach(volatile uint8_t *block, size_t bytes)
{
	close();
	block_ = block;
	bytes_ = bytes;
}

bool SharedTelemetry::read(us_tracker_telemetry *out) const
{
	const volatile struct us_tracker_telemetry *t;
	const volatile struct core1_shared *sh;

	if (block_ == nullptr || out == nullptr || bytes_ <
	    US_TRACKER_SHARED_OFFSET + sizeof(struct us_tracker_telemetry) ||
	    bytes_ < offsetof(struct core1_shared, halt_reason) +
			     sizeof(sh->halt_reason))
		return false;

	t = reinterpret_cast<const volatile struct us_tracker_telemetry *>(
		block_ + US_TRACKER_SHARED_OFFSET);
	sh = reinterpret_cast<const volatile struct core1_shared *>(block_);

	for (int attempt = 0; attempt < 4; ++attempt) {
		uint16_t s1;
		us_tracker_telemetry snap;

		s1 = t->seq;
		__sync_synchronize();
		if ((s1 & 1u) != 0u)
			continue;

		snap.magic = t->magic;
		snap.version = t->version;
		snap.seq = t->seq;
		snap.frame_seq = t->frame_seq;
		snap.frames_tracked = t->frames_tracked;
		snap.frames_missed = t->frames_missed;
		snap.flags = t->flags;
		snap.diameter_q6 = t->diameter_q6;
		snap.anterior_depth_q6 = t->anterior_depth_q6;
		snap.posterior_depth_q6 = t->posterior_depth_q6;
		snap.wall_velocity_q6 = t->wall_velocity_q6;
		snap.lumen_velocity_q6 = t->lumen_velocity_q6;
		snap.jitter_us_last = t->jitter_us_last;
		snap.jitter_us_mean = t->jitter_us_mean;
		snap.jitter_us_max = t->jitter_us_max;
		snap.interval_us_last = t->interval_us_last;
		snap.quality_q8 = t->quality_q8;
		snap.peak_env = t->peak_env;
		snap.scan_us = t->scan_us;
		snap.ant_peak = t->ant_peak;
		snap.post_peak = t->post_peak;
		snap.noise_floor = t->noise_floor;
		snap.timer_hz = t->timer_hz;
		snap.control_seq = t->control_seq;
		snap.ant_z = t->ant_z;
		snap.post_z = t->post_z;
		/* v2 diagnostics (ROI, per-scan cost, measured read cost). */
		snap.total_us = t->total_us;
		snap.period_us = t->period_us;
		snap.word_ns = t->word_ns;
		snap.line_ns = t->line_ns;
		snap.roi_cost = t->roi_cost;
		snap.roi_x0 = t->roi_x0;
		snap.roi_x1 = t->roi_x1;
		snap.roi_z0 = t->roi_z0;
		snap.roi_z1 = t->roi_z1;
		snap.roi_xstep = t->roi_xstep;
		snap.roi_smooth = t->roi_smooth;
		snap.use_lines = t->use_lines;
		__sync_synchronize();

		if (t->seq != s1 || (s1 & 1u) != 0u)
			continue;
		if (snap.magic != US_TRACKER_SHARED_MAGIC ||
		    snap.version != US_TRACKER_SHARED_VERSION)
			continue;
		/* Core 1 halted (assert, bad ROI config, stack overflow): whatever
		 * it last published is stale. This is what made a halted core look
		 * healthy with telemetry_valid > 0 (journal 2026-11-25, G4). */
		if (sh->halt_reason != CORE1_HALT_NONE)
			continue;

		*out = snap;
		return true;
	}
	return false;
}

bool SharedTelemetry::attached_halted(uint32_t *reason) const
{
	const volatile struct core1_shared *sh;

	if (block_ == nullptr ||
	    bytes_ < offsetof(struct core1_shared, halt_reason) +
			     sizeof(sh->halt_reason))
		return false;

	sh = reinterpret_cast<const volatile struct core1_shared *>(block_);
	if (reason != nullptr)
		*reason = sh->halt_reason;
	return sh->halt_reason != CORE1_HALT_NONE;
}

uint32_t SharedTelemetry::applied_seq() const
{
	const volatile struct us_tracker_control *c;

	if (block_ == nullptr)
		return 0u;
	c = reinterpret_cast<const volatile struct us_tracker_control *>(
		block_ + US_TRACKER_CTRL_OFFSET);
	return c->applied_seq;
}

uint32_t SharedTelemetry::status() const
{
	const volatile struct us_tracker_control *c;

	if (block_ == nullptr)
		return US_TRACK_CFG_BAD_MAGIC;
	c = reinterpret_cast<const volatile struct us_tracker_control *>(
		block_ + US_TRACKER_CTRL_OFFSET);
	return c->status;
}

bool SharedTelemetry::write_control(const struct us_disp_ctrl &ctrl,
				    uint32_t *seq, std::string *err)
{
	volatile struct us_tracker_control *c;
	uint32_t cur;

	if (block_ == nullptr) {
		if (err)
			*err = "shared block is not mapped";
		return false;
	}
	if (bytes_ < US_TRACKER_CTRL_OFFSET + sizeof(struct us_tracker_control)) {
		if (err)
			*err = "shared mapping is too small for the mailbox";
		return false;
	}

	c = reinterpret_cast<volatile struct us_tracker_control *>(
		block_ + US_TRACKER_CTRL_OFFSET);

	/* A command sequence must move forward even if the daemon restarted
	 * while Core 1 kept its applied_seq. */
	cur = c->seq;
	if (next_seq_ <= cur)
		next_seq_ = cur + 1u;

	c->magic = US_TRACKER_CTRL_MAGIC;
	c->version = US_TRACKER_CTRL_VERSION;
	c->flags = 0u;
	c->roi_x0 = ctrl.roi_x0;
	c->roi_x1 = ctrl.roi_x1;
	c->roi_z0 = ctrl.roi_z0;
	c->roi_z1 = ctrl.roi_z1;
	c->roi_ant0 = ctrl.roi_ant0;
	c->roi_ant1 = ctrl.roi_ant1;
	c->roi_post0 = ctrl.roi_post0;
	c->roi_post1 = ctrl.roi_post1;
	c->roi_min_span = ctrl.roi_min_span;
	c->roi_max_span = ctrl.roi_max_span;
	c->roi_xstep = ctrl.roi_xstep;
	c->roi_smooth = ctrl.roi_smooth;
	c->roi_min_contrast_q8 = ctrl.roi_min_contrast_q8;
	__sync_synchronize();
	c->seq = next_seq_;
	__sync_synchronize();

	if (seq != nullptr)
		*seq = next_seq_;
	next_seq_++;
	return true;
}

/* --------------------------------------------------------------------- */
/* FrameLink                                                             */
/* --------------------------------------------------------------------- */
FrameLink::~FrameLink()
{
	close();
}

void FrameLink::close_client()
{
	/* The export worker may be mid-record on this fd. Taking the write
	 * lock makes the close wait for the record to finish instead of
	 * swapping the fd under it (which would splice payload onto a new
	 * connection). Bounded by the accepted socket's 2 s SO_SNDTIMEO. */
	std::lock_guard<std::mutex> g(tcp_write_mu_);

	if (client_fd_ >= 0) {
		int fd = client_fd_.exchange(-1);

		if (fd >= 0)
			::close(fd);
	}
	ctrl_len_ = 0;
	peer_closed_ = false;
}

void FrameLink::close()
{
	close_client();
	if (listen_fd_ >= 0) {
		::close(listen_fd_);
		listen_fd_ = -1;
	}
	{
		std::lock_guard<std::mutex> g(udp_mu_);

		if (udp_fd_ >= 0) {
			::close(udp_fd_);
			udp_fd_ = -1;
		}
		have_peer_ = false;
		peer_len_ = 0;
		memset(&peer_, 0, sizeof(peer_));
	}
}

bool FrameLink::open(const Config &cfg, std::string *err)
{
	struct sockaddr_in sa;
	int one = 1;

	close();
	transport_ = cfg.transport;
	peer_closed_ = false;

	memset(&sa, 0, sizeof(sa));
	sa.sin_family = AF_INET;
	sa.sin_port = htons(cfg.port);
	if (inet_pton(AF_INET, cfg.bind_addr.c_str(), &sa.sin_addr) != 1) {
		if (err)
			*err = "bad bind address: " + cfg.bind_addr;
		return false;
	}

	if (transport_ == Transport::Tcp) {
		listen_fd_ = ::socket(AF_INET, SOCK_STREAM | SOCK_CLOEXEC, 0);
		if (listen_fd_ < 0) {
			if (err)
				*err = "socket: " + std::string(errno_text(errno));
			return false;
		}
		(void)setsockopt(listen_fd_, SOL_SOCKET, SO_REUSEADDR, &one,
				 sizeof(one));
		if (::bind(listen_fd_, reinterpret_cast<sockaddr *>(&sa),
			   sizeof(sa)) != 0) {
			if (err)
				*err = "bind " + cfg.bind_addr + ":" +
				       std::to_string(cfg.port) + ": " +
				       errno_text(errno);
			close();
			return false;
		}
		if (::listen(listen_fd_, cfg.backlog) != 0) {
			if (err)
				*err = "listen: " + std::string(errno_text(errno));
			close();
			return false;
		}
	} else {
		bool want_peer = cfg.peer_port != 0 && !cfg.peer_addr.empty();
		struct sockaddr_in peer;

		memset(&peer, 0, sizeof(peer));
		udp_fd_ = ::socket(AF_INET, SOCK_DGRAM | SOCK_CLOEXEC, 0);
		if (udp_fd_ < 0) {
			if (err)
				*err = "socket: " + std::string(errno_text(errno));
			return false;
		}
		(void)setsockopt(udp_fd_, SOL_SOCKET, SO_REUSEADDR, &one,
				 sizeof(one));
		if (::bind(udp_fd_, reinterpret_cast<sockaddr *>(&sa),
			   sizeof(sa)) != 0) {
			if (err)
				*err = "bind " + cfg.bind_addr + ":" +
				       std::to_string(cfg.port) + ": " +
				       errno_text(errno);
			close();
			return false;
		}
		if (want_peer) {
			peer.sin_family = AF_INET;
			peer.sin_port = htons(cfg.peer_port);
			if (inet_pton(AF_INET, cfg.peer_addr.c_str(),
				      &peer.sin_addr) != 1) {
				if (err)
					*err = "bad peer address: " +
					       cfg.peer_addr;
				close();
				return false;
			}
		}
		{
			std::lock_guard<std::mutex> g(udp_mu_);

			have_peer_ = want_peer;
			if (want_peer) {
				memcpy(&peer_, &peer, sizeof(peer));
				peer_len_ = sizeof(peer);
			}
		}
	}

	socklen_t slen = sizeof(sa);
	int fd = transport_ == Transport::Tcp ? listen_fd_ : udp_fd_;
	if (::getsockname(fd, reinterpret_cast<sockaddr *>(&sa), &slen) == 0)
		port_ = ntohs(sa.sin_port);

	return true;
}

bool FrameLink::can_send() const
{
	if (transport_ == Transport::Tcp)
		return client_fd_ >= 0;
	std::lock_guard<std::mutex> g(udp_mu_);
	return udp_fd_ >= 0 && have_peer_;
}

int FrameLink::accept(std::string *err)
{
	struct sockaddr_in peer;
	socklen_t len = sizeof(peer);
	int fd;
	int one = 1;

	if (transport_ != Transport::Tcp || listen_fd_ < 0)
		return 0;

	fd = ::accept4(listen_fd_, reinterpret_cast<sockaddr *>(&peer), &len,
		       SOCK_CLOEXEC);
	if (fd < 0) {
		if (errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR)
			return 0;
		if (err)
			*err = "accept: " + std::string(errno_text(errno));
		return -1;
	}

	(void)setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, &one, sizeof(one));
	(void)set_sock_timeouts(fd, 2, 100);
	close_client();
	client_fd_ = fd;
	ctrl_len_ = 0;
	peer_closed_ = false;
	return 1;
}

bool FrameLink::write_all(const void *data, size_t len, std::string *err)
{
	const uint8_t *p = static_cast<const uint8_t *>(data);

	while (len != 0u) {
		ssize_t n = ::send(client_fd_, p, len, MSG_NOSIGNAL);

		if (n < 0) {
			if (errno == EINTR)
				continue;
			if (err)
				*err = "send: " + std::string(errno_text(errno));
			return false;
		}
		if (n == 0) {
			if (err)
				*err = "send: peer closed";
			return false;
		}
		p += static_cast<size_t>(n);
		len -= static_cast<size_t>(n);
	}
	return true;
}

int FrameLink::recv_ctrl(struct us_disp_ctrl *out, std::string *err)
{
	if (out == nullptr)
		return -1;

	if (transport_ == Transport::Udp) {
		uint8_t buf[US_DISP_CTRL_LEN];
		struct sockaddr_storage from;
		struct iovec iov;
		struct msghdr msg;
		ssize_t n;

		std::lock_guard<std::mutex> g(udp_mu_);

		if (udp_fd_ < 0)
			return -1;
		memset(&from, 0, sizeof(from));
		memset(&msg, 0, sizeof(msg));
		iov.iov_base = buf;
		iov.iov_len = sizeof(buf);
		msg.msg_name = &from;
		msg.msg_namelen = sizeof(from);
		msg.msg_iov = &iov;
		msg.msg_iovlen = 1;
		n = ::recvmsg(udp_fd_, &msg, MSG_DONTWAIT);
		if (n < 0) {
			if (errno == EAGAIN || errno == EWOULDBLOCK ||
			    errno == EINTR)
				return 0;
			if (err)
				*err = "recvfrom: " +
				       std::string(errno_text(errno));
			return -1;
		}
		/* MSG_TRUNC means the datagram was larger than the control
		 * struct: the kernel copied sizeof(buf) bytes and threw the
		 * rest away. Such a packet is malformed, not a short one. */
		if ((msg.msg_flags & MSG_TRUNC) != 0 ||
		    n != static_cast<ssize_t>(US_DISP_CTRL_LEN))
			return 0;

		memcpy(out, buf, sizeof(*out));
		us_disp_ctrl_ntoh(out);

		/* Answer only a well-formed SET. Learning the viewer from an
		 * arbitrary datagram would let a stray packet steal the ACK
		 * destination, and a non-SET body must never reach
		 * apply_control(). */
		if (out->magic != US_DISP_CTRL_MAGIC ||
		    out->type != US_DISP_CTRL_SET ||
		    out->version != US_DISP_CTRL_VERSION ||
		    out->len != US_DISP_CTRL_LEN)
			return 0;

		/* Learn the viewer from its first valid control datagram. */
		if (!have_peer_ && from.ss_family == AF_INET) {
			memcpy(&peer_, &from, sizeof(struct sockaddr_in));
			peer_len_ = sizeof(struct sockaddr_in);
			have_peer_ = true;
		}
		return 1;
	}

	if (client_fd_ < 0)
		return 0;

	for (;;) {
		ssize_t n = ::recv(client_fd_, ctrl_buf_ + ctrl_len_,
				   US_DISP_CTRL_LEN - ctrl_len_, MSG_DONTWAIT);

		if (n < 0) {
			if (errno == EAGAIN || errno == EWOULDBLOCK ||
			    errno == EINTR)
				return 0;
			if (err)
				*err = "recv: " + std::string(errno_text(errno));
			return -1;
		}
		if (n == 0) {
			/* Do not close the client here: that path takes the
			 * TCP write lock, and the export worker may be inside a
			 * send with a 2 s timeout - the loop thread must never
			 * block on the writer. Half-close the socket so a
			 * blocked send returns immediately, flag the EOF, and
			 * let run_once() do the actual close under the lock. */
			int fd = client_fd_.load();

			if (fd >= 0)
				(void)::shutdown(fd, SHUT_RDWR);
			peer_closed_ = true;
			return 0;
		}

		ctrl_len_ += static_cast<size_t>(n);
		if (ctrl_len_ < US_DISP_CTRL_LEN)
			continue;

		memcpy(out, ctrl_buf_, sizeof(*out));
		us_disp_ctrl_ntoh(out);
		ctrl_len_ = 0;
		return 1;
	}
}

bool FrameLink::send_ctrl(const struct us_disp_ctrl &ctrl, std::string *err)
{
	struct us_disp_ctrl wire = ctrl;

	us_disp_ctrl_hton(&wire);

	if (transport_ == Transport::Tcp) {
		std::lock_guard<std::mutex> g(tcp_write_mu_);

		/* Re-check under the lock: close_client() takes the same lock
		 * and may have swapped the fd after the fast check above. */
		if (client_fd_ < 0) {
			if (err)
				*err = "no TCP client";
			return false;
		}
		return write_all(&wire, sizeof(wire), err);
	}

	std::lock_guard<std::mutex> g(udp_mu_);

	if (udp_fd_ < 0 || !have_peer_) {
		if (err)
			*err = "no UDP peer yet (send a control datagram first)";
		return false;
	}
	if (::sendto(udp_fd_, &wire, sizeof(wire), 0,
		     reinterpret_cast<sockaddr *>(&peer_), peer_len_) !=
	    static_cast<ssize_t>(sizeof(wire))) {
		if (err)
			*err = "sendto control: " + std::string(errno_text(errno));
		return false;
	}
	return true;
}

bool FrameLink::send_frame(const struct us_disp_frame_hdr &hdr,
			   const uint8_t *payload, size_t len, std::string *err)
{
	struct us_disp_frame_hdr wire = hdr;

	if (payload == nullptr || len != US_DISP_PIX_BYTES) {
		if (err)
			*err = "frame payload must be exactly 192 KiB";
		return false;
	}

	us_disp_frame_hdr_hton(&wire);

	if (transport_ == Transport::Tcp) {
		std::lock_guard<std::mutex> g(tcp_write_mu_);

		/* Re-check under the lock: close_client() takes the same lock
		 * and may have swapped the fd after the fast check above. */
		if (client_fd_ < 0) {
			if (err)
				*err = "no TCP client";
			return false;
		}
		/* Header and payload are one record: hold the write lock across
		 * both so a control ACK cannot land between them. */
		if (!write_all(&wire, sizeof(wire), err))
			return false;
		return write_all(payload, len, err);
	}

	/* The chunk loop must not race close(): hold the UDP state lock for
	 * the whole record, so udp_fd_ and the peer cannot be swapped under a
	 * sendto. */
	std::lock_guard<std::mutex> g(udp_mu_);

	if (udp_fd_ < 0 || !have_peer_) {
		if (err)
			*err = "no UDP peer yet (send a control datagram first)";
		return false;
	}

	/* Split the record into MTU-sized datagrams. The chunk header is part
	 * of the record addressing: byte_offset is relative to the complete
	 * 96-byte header + 192 KiB payload, so a chunk may straddle the
	 * header/payload boundary. */
	uint8_t buf[US_DISP_UDP_PAYLOAD_MAX];
	const size_t total = US_DISP_HDR_LEN + len;
	size_t off = 0;
	uint16_t idx = 0;

	while (off < total) {
		size_t chunk = total - off;

		if (chunk > US_DISP_UDP_DATA_MAX)
			chunk = US_DISP_UDP_DATA_MAX;

		struct us_disp_chunk_hdr ch;
		memset(&ch, 0, sizeof(ch));
		ch.magic = US_DISP_CHUNK_MAGIC;
		ch.version = US_DISP_CHUNK_VERSION;
		ch.flags = (off + chunk >= total) ? US_DISP_CHUNK_FLAG_LAST : 0u;
		ch.frame_seq = hdr.frame_seq;
		ch.record_bytes = static_cast<uint32_t>(US_DISP_RECORD_BYTES);
		ch.byte_offset = static_cast<uint32_t>(off);
		ch.chunk_index = idx;
		ch.chunk_count = static_cast<uint16_t>(US_DISP_UDP_CHUNKS);
		ch.chunk_bytes = static_cast<uint16_t>(US_DISP_CHUNK_LEN + chunk);
		ch.hdr_len = US_DISP_CHUNK_LEN;

		memcpy(buf, &ch, sizeof(ch));
		us_disp_chunk_hdr_hton(
			reinterpret_cast<struct us_disp_chunk_hdr *>(buf));

		/* Copy from the record view: header bytes for the first chunk,
		 * payload bytes for the rest, without materialising the record. */
		for (size_t i = 0; i < chunk; ++i) {
			size_t rec = off + i;

			buf[US_DISP_CHUNK_LEN + i] =
				(rec < US_DISP_HDR_LEN)
					? reinterpret_cast<const uint8_t *>(&wire)[rec]
					: payload[rec - US_DISP_HDR_LEN];
		}

		ssize_t n = ::sendto(udp_fd_, buf, US_DISP_CHUNK_LEN + chunk,
				     0, reinterpret_cast<sockaddr *>(&peer_),
				     peer_len_);
		if (n != static_cast<ssize_t>(US_DISP_CHUNK_LEN + chunk)) {
			if (err)
				*err = "sendto chunk: " +
				       std::string(errno_text(errno));
			return false;
		}
		off += chunk;
		idx++;
	}
	return true;
}

/* --------------------------------------------------------------------- */
/* Daemon                                                                */
/* --------------------------------------------------------------------- */
Daemon::Daemon(Config cfg, Beamformer &bf, UdpRfReceiver &rf,
	       SharedTelemetry &shm, FrameLink &link)
	: cfg_(cfg), bf_(bf), rf_(rf), shm_(shm), link_(link)
{
	/* Two export slots, allocated once: one may be in the socket write
	 * while the other is being staged. */
	exp_snap_[0].resize(US_DISP_PIX_BYTES);
	exp_snap_[1].resize(US_DISP_PIX_BYTES);
	exp_thread_ = std::thread([this] { export_worker(); });
}

Daemon::~Daemon()
{
	/* One bounded chance to send a staged frame, then stop. A viewer that
	 * stopped reading can still hold a blocking send, which the service's
	 * TimeoutStopSec bounds; do not hang the destructor on a new frame. */
	flush_exports(500);
	{
		std::lock_guard<std::mutex> g(exp_mu_);

		exp_stop_ = true;
	}
	exp_cv_.notify_all();
	if (exp_thread_.joinable())
		exp_thread_.join();
}

void Daemon::log(const char *fmt, ...) const
{
	va_list ap;

	if (!cfg_.verbose)
		return;
	va_start(ap, fmt);
	vfprintf(stderr, fmt, ap);
	va_end(ap);
}

void Daemon::install_rf_callback()
{
	rf_.set_frame_callback([this](const RfFrame &f) {
		uint32_t drops = 0;
		std::string e;

		for (uint32_t a = 0; a < f.n_pw && a < static_cast<uint32_t>(kMaxAngles); ++a)
			drops += f.slot[a].missing;

		last_drops_ = drops;
		stats_.ingest_drops += drops;
		if (!bf_.set_drops(drops, &e))
			log("SET_DROPS failed: %s\n", e.c_str());

		/* ADR-0004: this is the only place that releases the fabric.
		 * The frame is complete in the arena, so the bank the fabric
		 * may now read is `frame_seq & 1` and ingest is filling the
		 * other one. Under the gate a missing ARM means no new frame
		 * instead of a re-beamformed stale bank (C3). */
		arm_for_ingest(f.frame_seq);
	});
}

void Daemon::gate_unsupported(const std::string &why)
{
	arm_gate_probed_ = true;
	arm_gate_ok_ = false;
	stats_.arm_gate = false;
	arms_outstanding_ = 0;
	armed_npw_count_ = 0;
	log("C3 unmitigated: arm ioctl absent (%s); keeping the legacy "
	    "re-arm cadence and US_DISP_FLAG_STALE_RF\n", why.c_str());
}

void Daemon::gate_error(const std::string &why)
{
	stats_.frames_arm_refused++;
	arm_fatal_ = true;
	fprintf(stderr, "us_daemon: ARM refused: %s: C3 parity disagreement, "
		"stopping (ADR-0004)\n", why.c_str());
}

/* FRAME_SEQ is a 16-bit fabric counter. Compare a two-frame restart window
 * with serial-number arithmetic so a wrap does not leave the window open. */
static int seq_delta16(uint32_t a, uint32_t b)
{
	return static_cast<int16_t>(static_cast<uint16_t>(a - b));
}

/*
 * Enable the gate before the first frame can complete. START has just armed
 * the calibration frame (index FRAME_SEQ); arming the same frame again is
 * idempotent in the driver and is what flips it into armed-on-demand mode.
 */
bool Daemon::arm_at_start()
{
	us_frame_info fi;
	struct us_arm req;
	std::string e;

	memset(&fi, 0, sizeof(fi));
	if (!bf_.peek_frame(&fi, &e)) {
		log("arm gate: GET_FRAME failed: %s\n", e.c_str());
		return true;		/* legacy path, retried per ingest */
	}

	/* The frame START armed completes at FRAME_SEQ + 1, modulo the
	 * 16-bit counter: at 65535 that is 0, which is a completed frame,
	 * not "nothing yet". Remember the expected value so the first
	 * completion can be recognised as the calibration frame even then. */
	start_completion_seq_ = (fi.frame_seq + 1u) & 0xffffu;
	have_start_completion_ = true;

	/* A stream restart is dropping completions until the frame this START
	 * armed is done. FRAME_SEQ is a completed-frame count, so that frame
	 * completes at FRAME_SEQ + 1; a completion still pending from before
	 * STOP names FRAME_SEQ and is dropped first. START does not reset the
	 * counter: seq_cnt clears only on rst_n (cpcw_sequencer.vhd) and the
	 * driver re-reads US_CSR_FRAME_SEQ in US_IOCTL_START. */
	if (resync_seq_pending_) {
		resync_until_seq_ = fi.frame_seq + 1u;
		have_resync_until_ = true;
		resync_seq_pending_ = false;
	}

	memset(&req, 0, sizeof(req));
	req.frame_seq = fi.frame_seq;
	req.bank = fi.frame_seq & 1u;
	req.write_bank = (fi.frame_seq + 1u) & 1u;

	switch (bf_.arm(req, &e)) {
	case Beamformer::ArmResult::Armed:
		arm_gate_probed_ = true;
		arm_gate_ok_ = true;
		stats_.arm_gate = true;
		stats_.arms++;
		/* START already armed this same frame: the driver's idempotent
		 * retry does not start a second one, so do not count another
		 * outstanding ARM here. */
		log("ADR-0004 arm gate on: started with frame %u armed\n",
		    fi.frame_seq);
		return true;
	case Beamformer::ArmResult::Unsupported:
		gate_unsupported("ENOTTY");
		return true;
	case Beamformer::ArmResult::Skipped:
		/* The driver's idle parity did not match the frame peek_frame
		 * named. START has already bought this frame one ARM, so the
		 * credit stays: zeroing arms_outstanding_ here made the
		 * post-START completion look unarmed and exported it as
		 * STALE_RF (the restart off-by-one). The first ingest
		 * completion with the right parity arms the next frame. */
		arm_gate_probed_ = true;
		arm_gate_ok_ = true;
		stats_.arm_gate = true;
		log("ADR-0004 arm gate on: start frame skipped by parity\n");
		return true;
	case Beamformer::ArmResult::Error:
		/* A fresh START always names FRAME_SEQ, so a refusal here is
		 * a broken driver/daemon pair, not a sender race. */
		gate_error(e);
		return false;
	}
	return false;
}

void Daemon::service_restart()
{
	std::string e;

	if (!restart_pending_)
		return;
	restart_pending_ = false;
	if (arm_fatal_)
		return;

	if (!bf_.stop()) {
		gate_error("restart STOP failed");
		return;
	}
	if (!bf_.start(&e)) {
		gate_error("restart START failed: " + e);
		return;
	}
	/* START armed exactly one frame (the first of the new stream). The
	 * credit is one, not zero: a parity SKIP in arm_at_start() below does
	 * not retract it, or the post-START completion would be called stale. */
	arms_outstanding_ = 1;
	reset_armed_npw(n_pw_);
	have_last_armed_ = false;
	resync_discard_ = true;
	resync_seq_pending_ = true;
	bool ok = arm_at_start();

	resync_seq_pending_ = false;
	if (!ok || arm_fatal_)
		return;
	if (!have_resync_until_) {
		gate_error("restart GET_FRAME failed");
		return;
	}
	log("RF stream restarted at frame %u: fabric re-armed at FRAME_SEQ %u\n",
	    restart_seq_, resync_until_seq_ - 1u);
	/* The triggering frame is the one whose completion STOP/START
	 * invalidated; it does not buy an ARM. The next completed RF frame may
	 * queue behind the post-START frame. */
}

void Daemon::arm_for_ingest(uint32_t frame_seq)
{
	struct us_arm req;
	std::string e;

	if (arm_fatal_)
		return;
	if (arm_gate_probed_ && !arm_gate_ok_)
		return;			/* legacy driver, already reported */

	/* One completed RF frame buys exactly one ARM. A duplicate callback
	 * (retried frame end, final datagram re-delivered during teardown)
	 * would arm the bank the fabric is already reading and the driver
	 * would refuse it as TORN, killing an otherwise clean stop. */
	if (have_last_rf_arm_ && frame_seq == last_rf_arm_seq_) {
		rf_arm_duplicates_++;
		return;
	}

	/* A backwards jump is a sender restart (a new stream starts at seq
	 * 1). The sender's frame_seq is a 16-bit counter too, so a restart is
	 * a negative serial distance, not a raw `<`: at the sender's own wrap
	 * 65535 -> 0 the raw test would STOP/START a healthy stream. The
	 * fabric may still be running the previous stream's last armed frame,
	 * so arming the new seq through it would name the bank being read and
	 * the driver would refuse it as TORN. Defer the STOP/START to the top
	 * of run_once() (service_restart), outside udp_ingest::drain(): the
	 * driver's STOP waits up to 200 ms for the in-flight frame to drain,
	 * which must not happen inside a receive callback. `resync_discard_`
	 * drops the stale completion(s) up to the post-START frame; an early
	 * s+1 ARM queued behind it keeps its own credit. A re-delivered frame
	 * inside an open window is not a second restart. */
	if (!resync_discard_ && have_last_rf_arm_ &&
	    seq_delta16(frame_seq, last_rf_arm_seq_) < 0) {
		restart_pending_ = true;
		restart_seq_ = frame_seq;
		last_rf_arm_seq_ = frame_seq;
		have_last_rf_arm_ = true;
		return;
	}

	/* The driver has one pending-ARM slot. If the fabric is already
	 * running one frame and an ARM is queued behind it, a second ARM would
	 * be refused as TORN (the ingest has overwritten the queued bank).
	 * Skip this completed frame instead; the next RF frame after a
	 * completion buys again. This also covers the restart window's one
	 * early follower. */
	if (arm_gate_ok_ && arms_outstanding_ > 1) {
		last_rf_arm_seq_ = frame_seq;
		have_last_rf_arm_ = true;
		stats_.frames_skipped++;
		log("frame %u skipped: one ARM already queued\n", frame_seq);
		return;
	}

	/* The last accepted ARM names the bank the fabric is reading (or has
	 * just finished). A completed frame with the same bank is two frames
	 * ahead because the intermediate frame was skipped; the driver would
	 * refuse it as TORN. Skip until the parity flips back. */
	if (arm_gate_ok_ && have_last_armed_ &&
	    ((frame_seq ^ last_armed_seq_) & 1u) == 0u) {
		last_rf_arm_seq_ = frame_seq;
		have_last_rf_arm_ = true;
		stats_.frames_skipped++;
		log("frame %u skipped: same bank as the last ARM\n", frame_seq);
		return;
	}

	last_rf_arm_seq_ = frame_seq;
	have_last_rf_arm_ = true;

	memset(&req, 0, sizeof(req));
	req.frame_seq = frame_seq;
	req.bank = frame_seq & 1u;
	req.write_bank = (frame_seq + 1u) & 1u;

	switch (bf_.arm(req, &e)) {
	case Beamformer::ArmResult::Armed:
		if (!arm_gate_probed_) {
			arm_gate_probed_ = true;
			arm_gate_ok_ = true;
			stats_.arm_gate = true;
			log("ADR-0004 arm gate on (driver accepted ARM on frame "
			    "%u)\n", frame_seq);
		}
		stats_.arms++;
		arms_outstanding_++;
		push_armed_npw(n_pw_);
		last_armed_seq_ = frame_seq;
		have_last_armed_ = true;
		break;
	case Beamformer::ArmResult::Skipped:
		/* The driver discarded this completed frame to realign
		 * parity; it did not arm anything, so arms_outstanding_ must
		 * not move. The next completion with the matching parity
		 * will arm. */
		if (!arm_gate_probed_) {
			arm_gate_probed_ = true;
			arm_gate_ok_ = true;
			stats_.arm_gate = true;
			log("ADR-0004 arm gate on (driver skipped frame %u by "
			    "parity)\n", frame_seq);
		}
		break;
	case Beamformer::ArmResult::Unsupported:
		gate_unsupported("ENOTTY");
		break;
	case Beamformer::ArmResult::Error:
		gate_error(e);
		break;
	}
}

bool Daemon::apply_control(const struct us_disp_ctrl &in,
			   struct us_disp_ctrl *ack)
{
	struct us_disp_ctrl out;
	std::string e;
	uint32_t flags = US_DISP_ACK_OK;

	memset(&out, 0, sizeof(out));
	out.magic = US_DISP_CTRL_MAGIC;
	out.version = US_DISP_CTRL_VERSION;
	out.type = US_DISP_CTRL_ACK;
	out.len = US_DISP_CTRL_LEN;
	out.seq = in.seq;

	if (in.magic != US_DISP_CTRL_MAGIC ||
	    in.type != US_DISP_CTRL_SET ||
	    in.version != US_DISP_CTRL_VERSION || in.len != US_DISP_CTRL_LEN)
		return false;

	/* Validate before touching the hardware: a rejected field must not
	 * leave a half-applied display configuration. The steering table is
	 * part of that contract - the driver rejects |theta| > 21 deg with
	 * -ERANGE, so checking it here means a bad packet never reaches the
	 * first SET_NPW and cannot change n_pw without its angles. The ROI
	 * uses the same shared rule as Core 1: an invalid geometry returns
	 * US_DISP_ACK_ROI_INVALID synchronously and changes nothing. */
	if ((in.n_pw != 1 && in.n_pw != 3 && in.n_pw != 5) ||
	    in.gain_shift > 31 || in.debug_x2 > 1 ||
	    in.log_ref_peak > US_PEAK_ENV_MASK)
		flags |= US_DISP_ACK_BAD_FIELD;
	else
		for (uint32_t i = 0; i < in.n_pw; ++i)
			if (in.theta_q21[i] > US_TX_THETA_Q21_MAX ||
			    in.theta_q21[i] < -US_TX_THETA_Q21_MAX)
				flags |= US_DISP_ACK_BAD_FIELD;

	if (!valid_roi_shape(in))
		flags |= US_DISP_ACK_ROI_INVALID;

	if (flags == US_DISP_ACK_OK) {
		/* Stage the whole command and commit only if every ioctl
		 * succeeded. A partial failure is rolled back to the cached
		 * active state, so the fabric and the daemon's idea of it
		 * cannot diverge: an overwritten cache after a failed SET_NPW
		 * would make the daemon believe n_pw = 3 while the fabric
		 * still runs one angle. */
		struct us_angle staged[US_ANGLES_MAX];
		struct us_angle previous[US_ANGLES_MAX];
		uint32_t old_n_pw = n_pw_;
		uint32_t old_n_angles = n_angles_;
		uint32_t old_gain = gain_shift_;
		uint32_t old_debug = debug_x2_;
		uint32_t old_ref = log_ref_peak_;
		bool ok = true;

		for (uint32_t i = 0; i < US_ANGLES_MAX; ++i) {
			staged[i] = angles_[i];
			previous[i] = angles_[i];
		}
		for (uint32_t i = 0; i < in.n_pw; ++i)
			staged[i].theta_q21 = in.theta_q21[i];

		if (!bf_.set_n_pw(in.n_pw, &e) ||
		    !bf_.set_gain(in.gain_shift, &e) ||
		    !bf_.set_log_mode(in.debug_x2, &e) ||
		    !bf_.set_log_ref(in.log_ref_peak, &e)) {
			ok = false;
			log("control ioctl failed: %s\n", e.c_str());
		}
		if (ok && !bf_.set_angles(staged, in.n_pw, &e)) {
			ok = false;
			log("SET_ANGLES failed: %s\n", e.c_str());
		}

		if (ok) {
			for (uint32_t i = 0; i < US_ANGLES_MAX; ++i)
				angles_[i] = staged[i];
			n_angles_ = in.n_pw;
			n_pw_ = in.n_pw;
			gain_shift_ = in.gain_shift;
			debug_x2_ = in.debug_x2;
			log_ref_peak_ = in.log_ref_peak;
			ctrl_seq_ = in.seq;
		} else {
			std::string re;

			/* Best effort: put back exactly what was active before
			 * the first write. n_pw = 0 means no SET has been
			 * accepted yet, so there is nothing to restore there. */
			if (old_n_pw != 0)
				(void)bf_.set_n_pw(old_n_pw, &re);
			(void)bf_.set_gain(old_gain, &re);
			(void)bf_.set_log_mode(old_debug, &re);
			(void)bf_.set_log_ref(old_ref, &re);
			if (old_n_angles != 0)
				(void)bf_.set_angles(previous, old_n_angles,
						     &re);
			flags |= US_DISP_ACK_BAD_FIELD;
		}
	}

	/* The ROI goes through the shared mailbox, never through the driver:
	 * Core 1 owns the tracker and the 4 KiB block is already reserved.
	 * Only an accepted SET may write it: a packet rejected above must not
	 * half-commit the tracker configuration either. */
	if (flags == US_DISP_ACK_OK) {
		if (shm_.attached()) {
			uint32_t seq = 0;

			if (shm_.write_control(in, &seq, &e)) {
				/* Core 1 applies on its next frame. A status from
				 * an already-applied sequence is authoritative;
				 * a newer one is still in flight. */
				if (shm_.applied_seq() >= seq &&
				    shm_.status() != US_TRACK_CFG_OK)
					flags |= US_DISP_ACK_ROI_INVALID;
			} else {
				flags |= US_DISP_ACK_NO_SHARED;
				log("ROI mailbox write failed: %s\n", e.c_str());
			}
		} else {
			flags |= US_DISP_ACK_NO_SHARED;
		}
		if (flags == US_DISP_ACK_OK) {
			have_active_roi_ = true;
			active_roi_ = in;
		}
	}

	out.flags = static_cast<uint16_t>(flags);
	if (arm_gate_ok_)
		out.flags |= US_DISP_ACK_ARM_GATE;
	out.n_pw = static_cast<uint8_t>(n_pw_);
	out.gain_shift = static_cast<uint8_t>(gain_shift_);
	out.debug_x2 = static_cast<uint8_t>(debug_x2_);
	out.log_ref_peak = log_ref_peak_;

	/* On a rejected SET echo the geometry the tracker is actually using,
	 * not the bad packet. Control fields already come from the caches. */
	{
		const struct us_disp_ctrl *state = &in;

		if ((flags & (US_DISP_ACK_BAD_FIELD |
			      US_DISP_ACK_ROI_INVALID)) != 0 &&
		    have_active_roi_)
			state = &active_roi_;

		out.roi_x0 = state->roi_x0;
		out.roi_x1 = state->roi_x1;
		out.roi_z0 = state->roi_z0;
		out.roi_z1 = state->roi_z1;
		out.roi_ant0 = state->roi_ant0;
		out.roi_ant1 = state->roi_ant1;
		out.roi_post0 = state->roi_post0;
		out.roi_post1 = state->roi_post1;
		out.roi_min_span = state->roi_min_span;
		out.roi_max_span = state->roi_max_span;
		out.roi_min_contrast_q8 = state->roi_min_contrast_q8;
		out.roi_xstep = state->roi_xstep;
		out.roi_smooth = state->roi_smooth;
	}
	for (uint32_t i = 0; i < US_ANGLES_MAX; ++i)
		out.theta_q21[i] = angles_[i].theta_q21;

	if (ack != nullptr)
		*ack = out;
	return true;
}

bool Daemon::handle_control(const struct us_disp_ctrl &in)
{
	struct us_disp_ctrl ack;

	if (!apply_control(in, &ack))
		return false;
	/* The ACK is sent on the export worker. A viewer that stops reading
	 * leaves the TCP write blocked for seconds; doing it here stalled the
	 * RF drain for the same time and overflowed the ingest socket. */
	if (!queue_ctrl_ack(ack)) {
		log("control ACK queue full or shutting down; ACK dropped\n");
		return false;
	}
	stats_.control_tx++;
	return true;
}

bool Daemon::queue_ctrl_ack(const struct us_disp_ctrl &ack)
{
	{
		std::lock_guard<std::mutex> g(exp_mu_);

		if (exp_stop_ || exp_acks_.size() >= kAckQueueMax)
			return false;
		exp_acks_.push_back(ack);
	}
	exp_cv_.notify_all();
	return true;
}

/*
 * Copy the committed bank into the staging slot and hand the CRC + send to the
 * export worker.
 *
 * Returns 0 when nothing was queued, 1 when the frame was staged without
 * losing an older one, and 2 when it replaced a staged-but-unsent frame (the
 * worker was busy, so the oldest frame is dropped rather than stalling the
 * loop). The copy runs under exp_mu_ so the worker can never pick up a
 * half-written slot; 192 KiB of cached memory is sub-millisecond.
 */
int Daemon::queue_export(const struct us_disp_frame_hdr &hdr, const uint8_t *pix)
{
	std::lock_guard<std::mutex> g(exp_mu_);

	if (exp_stop_)
		return 0;

	int idx;

	if (exp_send_idx_ >= 0)
		idx = 1 - exp_send_idx_;
	else if (exp_staged_)
		idx = exp_staged_idx_;
	else
		idx = exp_wr_;

	bool replaced = exp_staged_;

	std::memcpy(exp_snap_[idx].data(), pix, US_DISP_PIX_BYTES);
	exp_hdr_ = hdr;
	exp_staged_idx_ = idx;
	exp_staged_ = true;
	exp_wr_ = 1 - idx;
	/* notify_all, not notify_one: flush_exports() and the destructor wait
	 * on the same condition variable, and a worker-only wakeup can be
	 * delivered to the loop thread instead, losing the export wakeup. */
	exp_cv_.notify_all();
	return replaced ? 2 : 1;
}

void Daemon::export_worker()
{
	for (;;) {
		struct us_disp_frame_hdr hdr;
		struct us_disp_ctrl ack;
		int idx = -1;
		bool have_frame = false;
		bool have_ack = false;

		{
			std::unique_lock<std::mutex> lk(exp_mu_);

			exp_cv_.wait(lk, [this] {
				return exp_stop_ || exp_staged_ ||
				       !exp_acks_.empty();
			});
			if (exp_stop_)
				return;
			/* ACKs first: they are 80-byte writes and acknowledge a
			 * control SET the viewer is waiting on. Draining them
			 * behind a 192 KiB frame stalls the client's state
			 * machine for a whole record. */
			if (!exp_acks_.empty()) {
				ack = exp_acks_.front();
				exp_acks_.pop_front();
				have_ack = true;
			} else if (exp_staged_) {
				hdr = exp_hdr_;
				idx = exp_staged_idx_;
				exp_send_idx_ = idx;
				exp_staged_ = false;
				have_frame = true;
			}
		}

		std::string e;

		if (have_ack) {
			if (!link_.send_ctrl(ack, &e)) {
				exp_link_errors_++;
				log("control ACK failed: %s\n", e.c_str());
				if (link_.peer_closed())
					exp_link_lost_ = true;
			}
			continue;
		}
		if (!have_frame)
			continue;

		hdr.payload_crc32 =
			us_disp_crc32(exp_snap_[idx].data(), US_DISP_PIX_BYTES);

		if (!link_.send_frame(hdr, exp_snap_[idx].data(),
				      US_DISP_PIX_BYTES, &e)) {
			exp_link_errors_++;
			/* Close on the loop thread: FrameLink is not otherwise
			 * thread-safe, and the loop must not block behind a
			 * stalled socket write. */
			exp_link_lost_ = true;
			log("frame send failed: %s\n", e.c_str());
		}

		{
			std::lock_guard<std::mutex> g(exp_mu_);

			exp_send_idx_ = -1;
		}
		exp_cv_.notify_all();
	}
}

bool Daemon::flush_exports(int timeout_ms)
{
	std::unique_lock<std::mutex> lk(exp_mu_);

	return exp_cv_.wait_for(lk, std::chrono::milliseconds(timeout_ms),
				[this] {
					return !exp_staged_ && exp_send_idx_ < 0;
				});
}

bool Daemon::export_busy() const
{
	std::lock_guard<std::mutex> g(exp_mu_);

	return exp_send_idx_ >= 0 || exp_staged_;
}

bool Daemon::export_frame(const us_frame_info &fi, bool armed,
			  uint32_t frame_npw)
{
	const uint8_t *pix;
	struct us_tracker_telemetry tel;
	bool tel_valid;
	struct us_disp_frame_hdr h;

	if (!link_.can_send())
		return false;

	if (!frame_seq_acceptable(fi.frame_seq))
		return false;

	if (!bf_.pixels_ready(fi.frame_seq))
		return false;

	pix = bf_.pixel_bank(fi.frame_seq);
	if (pix == nullptr)
		return false;

	memset(&tel, 0, sizeof(tel));
	tel_valid = shm_.read(&tel);
	if (tel_valid)
		stats_.telemetry_valid++;
	else
		stats_.telemetry_invalid++;

	memset(&h, 0, sizeof(h));
	h.magic = US_DISP_MAGIC;
	h.version = US_DISP_VERSION;
	h.hdr_len = US_DISP_HDR_LEN;
	h.frame_seq = fi.frame_seq;
	h.width = US_DISP_WIDTH;
	h.height = US_DISP_HEIGHT;
	/* The header describes the frame the fabric actually ran. A live
	 * control SET may change n_pw_ while a frame is in flight, but the
	 * frame that just completed was armed with `frame_npw` angles, so the
	 * compounding depth the host is told must be that one, not the new
	 * mode. Without the gate there is no per-frame ARM to record; the
	 * driver's own isr snapshot is the best available answer. */
	if (arm_gate_ok_) {
		const uint32_t armed = frame_npw != 0u ? frame_npw : n_pw_;

		h.angle_mask = (1u << armed) - 1u;
		h.n_pw = static_cast<uint8_t>(armed);
	} else {
		h.angle_mask = fi.angle_mask;
		h.n_pw = static_cast<uint8_t>(fi.n_pw != 0 ? fi.n_pw : n_pw_);
	}
	h.log_mode = static_cast<uint8_t>(debug_x2_);
	h.debug_x2 = static_cast<uint8_t>(debug_x2_);
	h.tracker_flags = tel_valid ? static_cast<uint8_t>(tel.flags & 0xFFu) : 0u;
	h.peak_env = tel_valid ? tel.peak_env : 0u;
	h.drops = fi.drops;
	h.lumen_diameter_q6 = tel_valid ? tel.diameter_q6 : 0;
	h.ant_depth_q6 = tel_valid ? tel.anterior_depth_q6 : 0;
	h.post_depth_q6 = tel_valid ? tel.posterior_depth_q6 : 0;
	h.wall_vel_q6 = tel_valid ? tel.wall_velocity_q6 : 0;
	h.lumen_vel_q6 = tel_valid ? tel.lumen_velocity_q6 : 0;
	h.jitter_us_last = tel_valid ? tel.jitter_us_last : 0u;
	h.jitter_us_mean = tel_valid ? tel.jitter_us_mean : 0u;
	h.jitter_us_max = tel_valid ? tel.jitter_us_max : 0u;
	h.frames_missed = tel_valid ? tel.frames_missed : 0u;
	h.quality_q8 = tel_valid ? tel.quality_q8 : 0u;
	h.payload_bytes = US_DISP_PIX_BYTES;
	h.telemetry_frame_seq = tel_valid ? tel.frame_seq : 0u;
	h.scan_us = tel_valid ? tel.scan_us : 0u;
	h.flags = us_disp_frame_status(&h, tel_valid ? 1 : 0);

	/* The CRC covers the staged copy and is computed on the export worker,
	 * together with the send: the loop thread's only payload cost is the
	 * one 192 KiB copy into the staging slot. */

	/* Stale-DDR gate, and with the arm gate it is a breach detector.
	 * ADR-0004: a frame only runs after the daemon named a completed RF
	 * frame, so a frame that arrives here while no ingest completion
	 * happened is a bug, not normal operation. Without the gate the driver
	 * re-arms on every FRAME_DONE (ADR-0003 §8, C3), and a sender that is
	 * dropped leaves the fabric re-beamforming the previous bank: valid
	 * pixels, wrong acquisition. Label that on the wire. */
	if (rf_.socket_fd() >= 0) {
		if (arm_gate_ok_) {
			/* One accepted ARM buys one fabric completion, so a
			 * completion with no ARM behind it is the gate breach.
			 * This is not the legacy "no new ingest completion"
			 * counter: under the gate a deferred ARM is issued
			 * before the previous frame is exported, and the
			 * counter would wrongly call that frame stale. */
			if (!armed) {
				stats_.frames_stale++;
				h.flags |= US_DISP_FLAG_STALE_RF;
				if (stale_logs_++ < 5u)
					fprintf(stderr,
						"us_daemon: C3 GATE BREACH: frame "
						"%u completed without an ARM\n",
						fi.frame_seq);
			}
		} else {
			const uint64_t rf_done = rf_.stats().frames_complete;

			if (rf_done <= rf_complete_at_export_) {
				stats_.frames_stale++;
				h.flags |= US_DISP_FLAG_STALE_RF;
				if (stale_logs_++ < 5u)
					log("frame %u exported on stale RF: no "
					    "ingest completion since the previous "
					    "export\n", fi.frame_seq);
			} else {
				rf_complete_at_export_ = rf_done;
			}
		}
	}

	if (arm_gate_ok_)
		h.flags |= US_DISP_FLAG_ARM_GATE;

	int queued = queue_export(h, pix);

	if (queued == 0) {
		stats_.frames_export_dropped++;
		return false;
	}
	if (queued == 2)
		stats_.frames_export_dropped++;

	stats_.frames_exported++;
	stats_.bytes_exported += US_DISP_RECORD_BYTES;
	log("frame %u queued (%u B, telemetry %s)\n", fi.frame_seq,
	    static_cast<unsigned>(US_DISP_RECORD_BYTES),
	    tel_valid ? "valid" : "missing");
	return true;
}

/*
 * The export is a 196 KiB uncached snapshot plus CRC plus a blocking TCP
 * write, so the RF socket has to be empty before it starts: otherwise the next
 * frame's datagrams queue behind the export and overflow a clamped SO_RCVBUF.
 * Draining here is non-blocking and bounded.
 */
bool Daemon::note_rf_lag()
{
	/* Liveness: a sender that is ahead of the export is normal for one
	 * frame (double buffering); being several frames ahead means the
	 * export cannot keep up and frames are being overwritten. There is no
	 * pre-export drain any more: the loop only stages 192 KiB and returns,
	 * so the regular per-iteration drain keeps the RF socket empty. */
	if (rf_.stats().frames_complete > stats_.frames_exported + kRfLagWarn &&
	    stats_.rf_lag_warnings++ < 10u)
		log("RF ingest is %llu frames ahead of export (%llu exported): "
		    "export is slower than the sender\n",
		    static_cast<unsigned long long>(rf_.stats().frames_complete -
						    stats_.frames_exported),
		    static_cast<unsigned long long>(stats_.frames_exported));
	return true;
}

int Daemon::run_once(int timeout_ms)
{
	struct pollfd pfd[3];
	int n = 0;
	int link_slot = -1;
	int rf_slot = -1;
	int bf_slot = -1;
	bool rf_ready = false;
	bool link_ready = false;
	bool exported = false;
	std::string e;

	if (arm_fatal_)
		return -1;

	/* A sender restart was raised inside the RF callback; run its
	 * STOP/START here, on the loop thread, outside drain(). */
	service_restart();
	if (arm_fatal_)
		return -1;

	/* Fold in the export worker's out-of-band results. The worker never
	 * touches the socket state or the stats itself: a failed send sets a
	 * flag and the loop applies the close, so the two threads never race
	 * on FrameLink's fd bookkeeping. */
	stats_.link_errors += exp_link_errors_.exchange(0);
	if (exp_link_lost_.exchange(false))
		link_.close_client();

	link_ready = false;

	if (link_.fd() >= 0) {
		link_slot = n;
		pfd[n].fd = link_.fd();
		pfd[n].events = POLLIN;
		pfd[n].revents = 0;
		n++;
	}
	if (rf_.socket_fd() >= 0) {
		rf_slot = n;
		pfd[n].fd = rf_.socket_fd();
		pfd[n].events = POLLIN;
		pfd[n].revents = 0;
		n++;
	}
	if (bf_.event_fd() >= 0) {
		bf_slot = n;
		pfd[n].fd = bf_.event_fd();
		pfd[n].events = POLLIN;
		pfd[n].revents = 0;
		n++;
	}

	if (n == 0)
		return 0;

	int pr = ::poll(pfd, static_cast<nfds_t>(n), timeout_ms);
	if (pr < 0) {
		if (errno == EINTR)
			return 0;
		return -1;
	}
	if (pr == 0)
		return 0;

	if (link_slot >= 0 &&
	    (pfd[link_slot].revents & (POLLIN | POLLHUP | POLLERR)) != 0) {
		link_ready = true;
		if (link_.listening()) {
			(void)link_.accept(&e);
		} else {
			for (;;) {
				struct us_disp_ctrl c;

				int r = link_.recv_ctrl(&c, &e);

				if (r <= 0) {
					if (r < 0)
						stats_.link_errors++;
					break;
				}
				stats_.control_rx++;
				(void)handle_control(c);
			}
			if (link_.peer_closed()) {
				log("TCP viewer disconnected\n");
				/* recv_ctrl() only shut the socket down; close it
				 * now so the next poll watches listen_fd_ and a
				 * new viewer can reconnect without waiting out
				 * the old writer's timeout. */
				link_.close_client();
			}
		}
	}

	if (rf_slot >= 0 &&
	    (pfd[rf_slot].revents & (POLLIN | POLLERR)) != 0) {
		rf_ready = true;
		/* Drain to EAGAIN, not one batch per poll: a 32-datagram
		 * batch is 44 KiB, and a single 5-angle frame is 2.3 MB.
		 * One batch per loop iteration cannot keep up with the
		 * sender, and the overflow shows up as ingest drops that
		 * the fabric then papers over with stale DDR. */
		int r = rf_.drain(kRfDrainBatches);

		if (r < 0) {
			log("recvmmsg: %s\n", errno_text(errno));
			stats_.link_errors++;
		} else {
			stats_.rf_packets = rf_.stats().packets;
			stats_.rf_frames_complete = rf_.stats().frames_complete;
		}
	}

	if (bf_slot >= 0 &&
	    (pfd[bf_slot].revents & (POLLIN | POLLERR)) != 0) {
		us_frame_info fi;

		memset(&fi, 0, sizeof(fi));
		if (bf_.get_frame(&fi, &e) && frame_seq_acceptable(fi.frame_seq) &&
		    (!have_last_seq_ || fi.frame_seq != last_seq_)) {
			bool armed = false;
			bool resync = false;
			uint32_t frame_npw = n_pw_;

			have_last_seq_ = true;
			last_seq_ = fi.frame_seq;

			if (resync_discard_) {
				/* A stream restart drops the stale completion(s):
				 * one still pending from before STOP (FRAME_SEQ)
				 * and the frame STOP/START armed (FRAME_SEQ+1).
				 * START bought that post-START frame one ARM, so
				 * the credit is consumed here, never at the
				 * pre-START latch. An early s+1 ARM queued
				 * behind it keeps its own credit. */
				int delta = have_resync_until_
						    ? seq_delta16(fi.frame_seq,
								  resync_until_seq_)
						    : 0;

				if (delta < 0) {
					/* A completion latched before STOP. It
					 * is not the frame START bought and
					 * must not consume that credit. */
					resync = true;
					stats_.frames_skipped++;
					log("frame %u completed before the "
					    "restart frame; discarded\n",
					    fi.frame_seq);
				} else {
					/* delta == 0 is the post-START frame;
					 * delta > 0 means its completion was
					 * missed. Either way the one START
					 * credit is now spent. */
					if (arms_outstanding_ > 0) {
						arms_outstanding_--;
						pop_armed_npw();
					}
					resync_discard_ = false;
					have_resync_until_ = false;
					if (delta == 0) {
						resync = true;
						stats_.frames_skipped++;
						log("frame %u is the frame "
						    "after a restart; "
						    "discarded\n",
						    fi.frame_seq);
					} else if (arms_outstanding_ == 0) {
						/* The boundary was missed
						 * and no early ARM is behind
						 * this frame: drop it rather
						 * than export a false
						 * STALE_RF. */
						resync = true;
						stats_.frames_skipped++;
						log("frame %u completed past "
						    "the restart window with "
						    "no ARM; discarded\n",
						    fi.frame_seq);
					}
				}
			}

			if (!resync) {
				/* Consume the ARM that bought this completion
				 * before deciding what to do with the frame: a
				 * calibration or skipped frame still used its
				 * ARM. */
				if (arm_gate_ok_ && arms_outstanding_ > 0) {
					frame_npw = peek_armed_npw(n_pw_);
					arms_outstanding_--;
					pop_armed_npw();
					armed = true;
				}
				/* C1: the fabric latched LOG_REF_PEAK = 0 when it
				 * started this frame and has no in-frame
				 * fallback, so every pixel is saturated and the
				 * frame is a calibration frame, not an image.
				 * The driver's auto_peak only latches a non-zero
				 * FRAME_PEAK_ENV, so exactly the first frame
				 * after START is affected. It is NOT "FRAME_SEQ
				 * == 1": after the 16-bit wrap a healthy seq 1
				 * must be exported, or every wrap would discard
				 * an image. */
				bool calibration = false;

				if (!seen_calibration_since_start_) {
					calibration =
						frame_is_calibration(fi.frame_seq) ||
						(have_start_completion_ &&
						 start_completion_seq_ == 0u &&
						 fi.frame_seq == 0u);
					seen_calibration_since_start_ = true;
				}
				if (calibration) {
					stats_.frames_calibration++;
					log("frame %u is the LOG_REF_PEAK=0 "
					    "calibration frame; discarded\n",
					    fi.frame_seq);
				} else if (note_rf_lag() &&
					   export_frame(fi, armed, frame_npw)) {
					exported = true;
				} else {
					stats_.frames_skipped++;
				}
			}
		} else if (!rf_ready && !link_ready &&
			   (pfd[bf_slot].revents & (POLLIN | POLLERR)) !=
				   0) {
			/* The driver's poll is level-style ("frame_seq != 0"),
			 * and a latched EPOLLERR is level-style too, so without
			 * a fresh frame either can stay readable forever.
			 * Yield briefly instead of spinning at 100%. */
			(void)::poll(nullptr, 0, 2);
		}
	}

	return exported ? 1 : 0;
}

int Daemon::run()
{
	/* Adopt the mode the fabric is already in before the first ARM. A daemon
	 * restart does not reset the driver's or the fabric's N_PW, LOG_MODE or
	 * GAIN_SHIFT: those are programmed by the previous instance's control
	 * SETs and survive it. Every frame exported before the next control SET
	 * is labelled from these three caches, so seeding them with the
	 * compile-time defaults published a wrong compounding depth and a
	 * 2x-wrong dB/LSB scale for the whole window until the next viewer SET.
	 * GET_INFO is the driver's own view of the same registers. */
	if (bf_.info().n_pw == 1u || bf_.info().n_pw == 3u || bf_.info().n_pw == 5u)
		n_pw_ = bf_.info().n_pw;
	debug_x2_ = bf_.info().log_mode & 1u;
	gain_shift_ = bf_.info().gain_shift > 31u ? 0u : bf_.info().gain_shift;

	if (cfg_.start_beamformer) {
		std::string e;

		/* START arms frame 0 straight away. That frame is the C1
		 * calibration frame whatever the RF arena holds, so an unfilled
		 * bank 0 costs one discarded frame, not a torn export. */
		if (!bf_.start(&e)) {
			fprintf(stderr, "us_daemon: START failed: %s\n", e.c_str());
			return 1;
		}
		/* START armed one frame (the calibration frame). arm_at_start()
		 * below is the idempotent retry for that same frame, not a
		 * second outstanding ARM. */
		arms_outstanding_ = 1;
		reset_armed_npw(n_pw_);
		seen_calibration_since_start_ = false;
		have_start_completion_ = false;
		start_completion_seq_ = 0;
		/* ADR-0004: arm the same frame again to switch the driver to
		 * armed-on-demand before the calibration frame can complete.
		 * From here the cadence is the ingest's: one compounded frame
		 * per completed RF frame, and nothing at all if RF stops. */
		if (!arm_at_start())
			return 1;
	}

	/* Discard anything that arrived before START. A service restart during
	 * an active stream leaves completed (or partial) RF frames queued in
	 * the socket; replaying them after START would name banks the fabric
	 * never armed for. Bounded so a flooded socket cannot spin here. */
	for (int i = 0; i < 256 && rf_.drain(64) > 0; i++)
		;

	install_rf_callback();

	while (!stop_requested()) {
		int r = run_once(cfg_.poll_timeout_ms);

		if (r < 0)
			return 1;
		if (cfg_.frames > 0 &&
		    stats_.frames_exported >= static_cast<uint64_t>(cfg_.frames))
			break;
	}

	/* Let the worker finish the last staged frame before the Daemon (and
	 * the FrameLink it borrows) go away. */
	flush_exports(2000);

	return stats_.frames_exported > 0 || cfg_.frames == 0 ? 0 : 1;
}

}  // namespace us

/* --------------------------------------------------------------------- */
/* Standalone main                                                       */
/* --------------------------------------------------------------------- */
#ifndef US_DAEMON_NO_MAIN
static void usage(const char *argv0)
{
	printf("usage: %s [options]\n"
	       "  --dev PATH          beamformer device (default /dev/us_beamformer)\n"
	       "  --rf-bind ADDR      RF UDP bind address (default 0.0.0.0)\n"
	       "  --rf-port PORT      RF UDP port (default 5000)\n"
	       "  --listen ADDR:PORT  display bind address (default 0.0.0.0:7000)\n"
	       "  --udp               use UDP chunks instead of a TCP stream\n"
	       "  --peer ADDR:PORT    UDP viewer, if it does not send control first\n"
	       "  --shared PATH       Core 1 shared block device (default /dev/mem)\n"
	       "  --no-shared         run without Core 1 telemetry/ROI mailbox\n"
	       "  --no-start          do not issue US_IOCTL_START\n"
	       "  --frames N          exit after N exported frames (0 = forever)\n"
	       "  --rt-priority N     try SCHED_FIFO for the ingest loop\n"
	       "  --verbose           per-frame log line\n"
	       "  --quiet             no startup banner\n",
	       argv0);
}

static bool parse_endpoint(const std::string &s, std::string *addr,
			   uint16_t *port)
{
	size_t colon = s.rfind(':');

	if (colon == std::string::npos || colon == 0)
		return false;
	*addr = s.substr(0, colon);
	const std::string p = s.substr(colon + 1);
	if (p.empty())
		return false;
	char *end = nullptr;
	unsigned long v = strtoul(p.c_str(), &end, 10);
	if (end == nullptr || *end != '\0' || v == 0 || v > 65535)
		return false;
	*port = static_cast<uint16_t>(v);
	return true;
}

int main(int argc, char **argv)
{
	us::Daemon::Config cfg;
	us::FrameLink::Config link_cfg;
	std::string dev = "/dev/us_beamformer";
	std::string rf_bind = "0.0.0.0";
	uint16_t rf_port = 5000;
	std::string shared = "/dev/mem";
	bool use_shared = true;
	bool quiet = false;
	int rt_priority = 0;

	for (int i = 1; i < argc; ++i) {
		std::string a = argv[i];
		auto next = [&](const char *what) -> const char * {
			if (i + 1 >= argc) {
				fprintf(stderr, "%s needs %s\n", argv[0], what);
				exit(2);
			}
			return argv[++i];
		};

		if (a == "--dev") {
			dev = next("a path");
		} else if (a == "--rf-bind") {
			rf_bind = next("an address");
		} else if (a == "--rf-port") {
			rf_port = static_cast<uint16_t>(strtoul(next("a port"), nullptr, 10));
		} else if (a == "--listen") {
			if (!parse_endpoint(next("ADDR:PORT"), &link_cfg.bind_addr,
					    &link_cfg.port)) {
				fprintf(stderr, "bad --listen endpoint\n");
				return 2;
			}
		} else if (a == "--udp") {
			link_cfg.transport = us::FrameLink::Transport::Udp;
		} else if (a == "--peer") {
			std::string pa;
			uint16_t pp = 0;

			if (!parse_endpoint(next("ADDR:PORT"), &pa, &pp)) {
				fprintf(stderr, "bad --peer endpoint\n");
				return 2;
			}
			link_cfg.peer_addr = pa;
			link_cfg.peer_port = pp;
		} else if (a == "--shared") {
			shared = next("a path");
		} else if (a == "--no-shared") {
			use_shared = false;
		} else if (a == "--no-start") {
			cfg.start_beamformer = false;
		} else if (a == "--frames") {
			cfg.frames = static_cast<int>(strtol(next("a count"), nullptr, 10));
		} else if (a == "--rt-priority") {
			rt_priority = static_cast<int>(strtol(next("a priority"), nullptr, 10));
		} else if (a == "--verbose") {
			cfg.verbose = true;
		} else if (a == "--quiet") {
			quiet = true;
		} else if (a == "--help" || a == "-h") {
			usage(argv[0]);
			return 0;
		} else {
			fprintf(stderr, "unknown option: %s\n", a.c_str());
			usage(argv[0]);
			return 2;
		}
	}

	us::daemon_clear_stop();
	(void)signal(SIGINT, us::on_signal);
	(void)signal(SIGTERM, us::on_signal);
	(void)signal(SIGPIPE, SIG_IGN);

	us::DevBeamformer bf(dev);
	us::UdpRfReceiver rx;
	us::SharedTelemetry shm;
	us::FrameLink link;
	std::string e;

	if (!bf.open(&e)) {
		fprintf(stderr, "us_daemon: %s\n", e.c_str());
		return 1;
	}

	us::UdpRfReceiver::Config rx_cfg;

	rx_cfg.bind_addr = rf_bind;
	rx_cfg.port = rf_port;
	rx_cfg.rcvbuf = us::kRcvbufFloor;
	if (!rx.open(rx_cfg, &e)) {
		fprintf(stderr, "us_daemon: RF ingest: %s\n", e.c_str());
		return 1;
	}
	rx.attach_arena(bf.rf_bank(0), bf.rf_bank(1));

	/* A clamped receive buffer is the difference between "one frame of
	 * slack" and "drop the next frame's datagrams": at N_pw = 5 one frame
	 * burst is ~2.3 MB. The kernel caps SO_RCVBUF at net.core.rmem_max, so
	 * report the achieved value rather than the requested one. */
	if (rx.rcvbuf_achieved() < us::kRcvbufFloor) {
		fprintf(stderr,
			"us_daemon: SO_RCVBUF %d B, below the %d B floor "
			"(net.core.rmem_max=%d?); runs of five angles can drop "
			"datagrams. Run 'sysctl -w net.core.rmem_max=8388608' "
			"(or sw/hps/app/setup_rt_ingest.sh) before capture.\n",
			rx.rcvbuf_achieved(), us::kRcvbufFloor,
			rx.rcvbuf_achieved() * 2);
	}

	if (use_shared && shm.open_devmem(shared, &e))
		;	/* attached */
	else if (use_shared && !quiet)
		fprintf(stderr,
			"us_daemon: Core 1 telemetry unavailable (%s); "
			"frames still stream, ROI mailbox disabled\n",
			e.c_str());

	/* A mapped block whose Core 1 has halted still streams frames, but every
	 * telemetry field in the header is zeros and the ROI mailbox is dead.
	 * Say which of the two it is instead of leaving the operator to guess. */
	if (shm.attached() && !quiet) {
		uint32_t why = 0;

		if (shm.attached_halted(&why))
			fprintf(stderr,
				"us_daemon: Core 1 halted (halt_reason %u); "
				"telemetry reported invalid, ROI mailbox dead\n",
				why);
	}

	if (!link.open(link_cfg, &e)) {
		fprintf(stderr, "us_daemon: display link: %s\n", e.c_str());
		return 1;
	}

	if (rt_priority > 0) {
		std::string rt_err;
		int got = us::set_realtime_priority(rt_priority, &rt_err);

		if (got == 0 && !quiet && !rt_err.empty())
			fprintf(stderr, "us_daemon: %s\n", rt_err.c_str());
	}

	if (!quiet) {
		printf("us_daemon: dev %s, RF %s:%u, display %s:%u (%s), "
		       "telemetry %s\n",
		       dev.c_str(), rf_bind.c_str(), rx.port(),
		       link_cfg.bind_addr.c_str(), link.port(),
		       link_cfg.transport == us::FrameLink::Transport::Udp
			       ? "udp"
			       : "tcp",
		       shm.attached() ? "on" : "off");
	}

	us::Daemon daemon(cfg, bf, rx, shm, link);
	int rc = daemon.run();
	const us::Daemon::Stats &s = daemon.stats();

	if (!quiet || rc != 0)
		printf("us_daemon: %llu frames, %llu B, %llu control rx/tx, "
		       "%llu telemetry valid, %llu ingest drops, %llu errors, "
		       "%llu calibration discarded\n",
		       (unsigned long long)s.frames_exported,
		       (unsigned long long)s.bytes_exported,
		       (unsigned long long)(s.control_rx + s.control_tx),
		       (unsigned long long)s.telemetry_valid,
		       (unsigned long long)s.ingest_drops,
		       (unsigned long long)s.link_errors,
		       (unsigned long long)s.frames_calibration);

	bf.stop();
	return rc;
}
#endif	// US_DAEMON_NO_MAIN
