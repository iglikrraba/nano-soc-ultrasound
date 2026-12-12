// SPDX-License-Identifier: GPL-2.0-only
/*
 * us_daemon.hpp - Core 0 orchestrator for the CPWC pipeline.
 *
 * The daemon ties the three pieces together with one bounded pixel copy:
 *
 *   RF UDP (UdpRfReceiver)  ->  RF_A/RF_B mmap  (the fabric reads them)
 *   /dev/us_beamformer      ->  FRAME_DONE       (ioctl / poll)
 *   PIX_A/PIX_B mmap        ->  cached snapshot  ->  display protocol
 *   core1_shared (/dev/mem) <-  Core 1 telemetry and ROI mailbox
 *
 * Design points that matter:
 *   - RF datagrams land directly in RF bank (frame_seq & 1) through
 *     UdpRfReceiver::attach_arena(), so the frame that satisfies the probe
 *     emulator is the frame the fabric reads. No second copy.
 *   - PIX_A/PIX_B are read out directly from the mmap. FRAME_SEQ counts
 *     *completed* frames, so the frame of record is FRAME_SEQ - 1 and the bank
 *     to read is (FRAME_SEQ - 1) & 1 (ADR-0003 amendment 2026-11-24, C2);
 *     FRAME_SEQ == 0 means no frame has completed. The fabric is writing the
 *     other bank, which is what makes the read safe.
 *   - The pixel bank is `pgprot_writecombine` (uncached), and a byte-wise CRC
 *     pass costs tens of milliseconds. The fabric recycles the bank every
 *     frame period, so computing the CRC over the mapping and then sending
 *     from it again can straddle a bank rewrite. `export_frame()` therefore
 *     snapshots the bank exactly once into a reused cached buffer and derives
 *     both the CRC and the wire payload from that snapshot.
 *   - The first completed frame (FRAME_SEQ == 1) is discarded: the fabric
 *     latched LOG_REF_PEAK = 0 at its start, has no in-frame fallback, and
 *     saturates every pixel to 255. It is a calibration frame, not an image
 *     (C1 in docs/journal/2026-11-24.md).
 *   - The Core 1 tracker telemetry is read through an optional /dev/mem
 *     mapping of the reserved 4 KiB block. On a target that forbids /dev/mem
 *     the frame stream still works; only telemetry and the ROI mailbox are
 *     unavailable, and the header says so (US_DISP_FLAG_TELEMETRY_VALID is
 *     clear, the ACK carries US_DISP_ACK_NO_SHARED).
 *   - The ROI mailbox is the only Core 0 -> Core 1 path. The kernel driver is
 *     deliberately not extended: the pools and the shared block are already
 *     part of the reserved-memory ABI, and the mailbox is a 64-byte structure
 *     at a documented offset (us_display_proto.h).
 *
 * The interfaces below are the seam the loopback test uses: Beamformer is a
 * pure-virtual device (the test supplies a pipe descriptor + memory banks),
 * while FrameLink, SharedTelemetry and the wire structs are the real code.
 */
#ifndef US_DAEMON_HPP
#define US_DAEMON_HPP

#include <sys/socket.h>

#include <array>
#include <atomic>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "core1_boot.h"		/* struct core1_shared: 'USBF' + halt_reason */
#include "udp_ingest.hpp"
#include "us_beamformer_uapi.h"
#include "us_csr_map.h"
#include "us_display_proto.h"

namespace us {

/* --------------------------------------------------------------------- */
/* Frame sequence contract (ADR-0003 amendment 2026-11-24)               */
/* --------------------------------------------------------------------- */
/* FRAME_SEQ is the count of frames the fabric has completed, not the index of
 * the frame sitting in PIXEL_POOL. Three consequences the whole app shares:
 *   - seq 0 is "nothing completed yet" and never names a bank;
 *   - the frame of record is seq - 1, in bank (seq - 1) & 1;
 *   - seq 1 is the calibration frame (LOG_REF_PEAK = 0 at its start), whose
 *     pixels saturate to 255.
 * Keep the arithmetic here so the rule has exactly one implementation. */
constexpr bool frame_seq_valid(uint32_t frame_seq)
{
	return frame_seq != US_FRAME_SEQ_INVALID;
}

constexpr bool frame_is_calibration(uint32_t frame_seq)
{
	return frame_seq == US_FRAME_SEQ_CALIBRATION;
}

/* Byte offset of the completed frame's pixel bank inside the PIX mmap. Only
 * valid for a published frame (frame_seq >= 1). */
constexpr size_t pixel_bank_offset(uint32_t frame_seq)
{
	return static_cast<size_t>(US_BANK_OF_COMPLETED_FRAME(frame_seq)) *
	       US_POOL_PIX_BANK_BYTES;
}

/* --------------------------------------------------------------------- */
/* Device under test seam                                                */
/* --------------------------------------------------------------------- */
class Beamformer {
public:
	virtual ~Beamformer() = default;

	virtual bool open(std::string *err) = 0;
	virtual void close() = 0;

	virtual const us_info &info() const = 0;

	/* Pollable descriptor that becomes readable when a frame is available
	 * (the driver's frame_seq is nonzero; the daemon still compares the
	 * sequence it has already exported). */
	virtual int event_fd() const = 0;

	/* Non-blocking snapshot for the level-style poll. Returns false when
	 * no frame has completed yet. */
	virtual bool get_frame(us_frame_info *fi, std::string *err) = 0;

	/* Non-destructive snapshot of the last published frame (never consumes
	 * a pending completion). The daemon uses it right after START to name
	 * the first ARM. */
	virtual bool peek_frame(us_frame_info *fi, std::string *err) = 0;

	virtual uint8_t *rf_bank(int bank) = 0;
	/* Completed frame `frame_seq` (>= 1) of PIXEL_POOL; nullptr if there is
	 * no mapping. Bank = US_BANK_OF_COMPLETED_FRAME(frame_seq). */
	virtual const uint8_t *pixel_bank(uint32_t frame_seq) const = 0;

	virtual bool set_drops(uint32_t drops, std::string *err) = 0;
	virtual bool set_n_pw(uint32_t n_pw, std::string *err) = 0;
	virtual bool set_gain(uint32_t gain_shift, std::string *err) = 0;
	virtual bool set_log_ref(uint32_t peak, std::string *err) = 0;
	virtual bool set_log_mode(uint32_t mode, std::string *err) = 0;
	virtual bool set_angles(const us_angle *angles, size_t n, std::string *err) = 0;
	virtual bool start(std::string *err) = 0;
	virtual bool stop() = 0;

	/* ADR-0004 arm gate: "frame `frame_seq` is complete in `bank`". The
	 * driver either starts the frame now, queues it for FRAME_DONE, or
	 * skips it when the completed frame is one ahead of the fabric.
	 * `Skipped` is a positive ioctl return (the driver's +1): it did not
	 * arm a frame, so the daemon must not count it as outstanding.
	 * Unsupported means a pre-ADR-0004 driver (-ENOTTY): the daemon keeps
	 * the legacy cadence and keeps raising STALE_RF. */
	enum class ArmResult { Armed, Skipped, Unsupported, Error };
	virtual ArmResult arm(const struct us_arm &req, std::string *err) = 0;

	/* True when pixels can be read for this frame sequence (both banks
	 * always exist on the real device; the mock returns false until the
	 * test has filled the bank). */
	virtual bool pixels_ready(uint32_t frame_seq) const = 0;
};

/* The real /dev/us_beamformer implementation: ioctl + poll + mmap. */
class DevBeamformer final : public Beamformer {
public:
	explicit DevBeamformer(std::string path);
	~DevBeamformer() override;

	DevBeamformer(const DevBeamformer &) = delete;
	DevBeamformer &operator=(const DevBeamformer &) = delete;

	bool open(std::string *err) override;
	void close() override;

	const us_info &info() const override { return info_; }
	int event_fd() const override { return fd_; }
	bool get_frame(us_frame_info *fi, std::string *err) override;
	bool peek_frame(us_frame_info *fi, std::string *err) override;
	uint8_t *rf_bank(int bank) override;
	const uint8_t *pixel_bank(uint32_t frame_seq) const override;

	bool set_drops(uint32_t drops, std::string *err) override;
	bool set_n_pw(uint32_t n_pw, std::string *err) override;
	bool set_gain(uint32_t gain_shift, std::string *err) override;
	bool set_log_ref(uint32_t peak, std::string *err) override;
	bool set_log_mode(uint32_t mode, std::string *err) override;
	bool set_angles(const us_angle *angles, size_t n, std::string *err) override;
	bool start(std::string *err) override;
	bool stop() override;
	ArmResult arm(const struct us_arm &req, std::string *err) override;
	bool pixels_ready(uint32_t frame_seq) const override;

private:
	std::string path_;
	int fd_ = -1;
	us_info info_{};
	uint8_t *rf_a_ = nullptr;
	uint8_t *rf_b_ = nullptr;
	uint8_t *pix_ = nullptr;
	size_t rf_len_ = 0;
	size_t pix_len_ = 0;
};

/* --------------------------------------------------------------------- */
/* Core 1 shared block                                                   */
/* --------------------------------------------------------------------- */
class SharedTelemetry {
public:
	SharedTelemetry() = default;
	~SharedTelemetry();

	SharedTelemetry(const SharedTelemetry &) = delete;
	SharedTelemetry &operator=(const SharedTelemetry &) = delete;

	/* Map US_CORE1_SHARED_PHYS through /dev/mem. Failure is reported to the
	 * caller, which is expected to continue without telemetry. */
	bool open_devmem(const std::string &path, std::string *err);
	void attach(volatile uint8_t *block, size_t bytes);
	void close();

	bool attached() const { return block_ != nullptr; }

	/* Seqlock read. Returns false when the writer was mid-update in every
	 * attempt, the magic/version are not final, or Core 1 reported a halt.
	 * 'USTK' on its own is not proof of life: Core 1 publishes it before the
	 * scheduler starts, and a core that asserts later leaves it set. */
	bool read(us_tracker_telemetry *out) const;

	/* Publish a ROI to the Core 1 mailbox. The sequence is bumped last, after
	 * the fields, so Core 1 either sees the old command or the new one. */
	bool write_control(const struct us_disp_ctrl &ctrl, uint32_t *seq,
			   std::string *err);

	uint32_t applied_seq() const;
	uint32_t status() const;

	/* True when Core 1 owns the block but reported a halt. `reason` is
	 * optional. read() already refuses to publish telemetry in that state;
	 * this exists so the daemon can say why telemetry is invalid. */
	bool attached_halted(uint32_t *reason) const;

private:
	volatile uint8_t *block_ = nullptr;
	size_t bytes_ = 0;
	uint8_t *map_ = nullptr;
	size_t map_len_ = 0;
	uint32_t next_seq_ = 1;
};

/* --------------------------------------------------------------------- */
/* Display link                                                          */
/* --------------------------------------------------------------------- */
class FrameLink {
public:
	enum class Transport { Tcp, Udp };

	struct Config {
		Transport transport = Transport::Tcp;
		std::string bind_addr = "0.0.0.0";
		uint16_t port = 7000;
		/* Optional UDP peer; when empty, the daemon learns it from the
		 * first control datagram. */
		std::string peer_addr;
		uint16_t peer_port = 0;
		int backlog = 1;
	};

	FrameLink() = default;
	~FrameLink();

	FrameLink(const FrameLink &) = delete;
	FrameLink &operator=(const FrameLink &) = delete;

	bool open(const Config &cfg, std::string *err);
	void close();
	void close_client();

	int fd() const
	{
		if (transport_ == Transport::Udp) {
			std::lock_guard<std::mutex> g(udp_mu_);
			return udp_fd_;
		}
		int c = client_fd_.load();
		return c >= 0 ? c : listen_fd_;
	}
	uint16_t port() const { return port_; }
	bool tcp() const { return transport_ == Transport::Tcp; }
	bool listening() const { return listen_fd_ >= 0 && client_fd_ < 0; }
	bool can_send() const;

	/* Accept a pending TCP client; non-blocking. Returns 1 accepted,
	 * 0 nothing pending, -1 error. */
	int accept(std::string *err);

	/* Non-blocking control read. 1 = a full packet, 0 = nothing yet,
	 * -1 = fatal error. A TCP peer closing is reported as 0 with
	 * peer_closed() true. */
	int recv_ctrl(struct us_disp_ctrl *out, std::string *err);
	bool peer_closed() const { return peer_closed_; }

	bool send_ctrl(const struct us_disp_ctrl &ctrl, std::string *err);
	bool send_frame(const struct us_disp_frame_hdr &hdr, const uint8_t *payload,
			size_t len, std::string *err);

private:
	bool write_all(const void *data, size_t len, std::string *err);

	/* The loop thread writes control ACKs while the export worker writes a
	 * 192 KiB frame on the same TCP stream. Without this lock an ACK can
	 * land between the frame header and its payload. Held across a whole
	 * record, so control waits for the record, never interleaves into it. */
	std::mutex tcp_write_mu_;

	/* UDP has no per-client fd: the peer is learned from the first control
	 * datagram and then used by both the loop thread (ACKs) and the export
	 * worker (frames). close() must not close udp_fd_ under a send, so the
	 * fd and peer state share this mutex. */
	mutable std::mutex udp_mu_;

	Transport transport_ = Transport::Tcp;
	int listen_fd_ = -1;
	/* Written by the loop thread (accept/close) and read by the export
	 * worker during a send, so the fd and the close flag are atomic. */
	std::atomic<int> client_fd_ { -1 };
	int udp_fd_ = -1;
	uint16_t port_ = 0;
	std::atomic<bool> peer_closed_ { false };

	/* TCP control framing: recv() can return any prefix of the 80-byte
	 * packet, so keep a byte accumulator instead of assuming one read. */
	uint8_t ctrl_buf_[US_DISP_CTRL_LEN] = {};
	size_t ctrl_len_ = 0;

	struct sockaddr_storage peer_ = {};
	socklen_t peer_len_ = 0;
	bool have_peer_ = false;
};

/* --------------------------------------------------------------------- */
/* Daemon                                                                */
/* --------------------------------------------------------------------- */
/* RF recvmmsg() batches drained per loop iteration, and how far ingest may
 * run ahead of export before the daemon says so. */
constexpr int kRfDrainBatches = 32;
constexpr uint64_t kRfLagWarn = 4;

class Daemon {
public:
	struct Config {
		int frames = 0;		/* 0 = until signalled */
		int poll_timeout_ms = 50;
		bool verbose = false;
		bool start_beamformer = true;
	};

	struct Stats {
		uint64_t frames_exported = 0;	/* accepted into the export mailbox */
		uint64_t frames_skipped = 0;
		uint64_t frames_calibration = 0;	/* C1: FRAME_SEQ == 1 */
		uint64_t bytes_exported = 0;
		uint64_t control_rx = 0;
		uint64_t control_tx = 0;
		uint64_t telemetry_valid = 0;
		uint64_t telemetry_invalid = 0;
		uint64_t ingest_drops = 0;
		uint64_t link_errors = 0;
		uint64_t rf_packets = 0;
		uint64_t rf_frames_complete = 0;	/* ingest liveness */
		uint64_t rf_lag_warnings = 0;
		uint64_t frames_stale = 0;	/* exported on stale DDR */
		uint64_t frames_export_dropped = 0;	/* superseded before the send */
		uint64_t arms = 0;		/* accepted US_IOCTL_ARM calls */
		uint64_t frames_arm_refused = 0;	/* -EINVAL parity refusals */
		bool arm_gate = false;		/* ADR-0004 gate active */
	};

	Daemon(Config cfg, Beamformer &bf, UdpRfReceiver &rf, SharedTelemetry &shm,
	       FrameLink &link);
	~Daemon();

	Daemon(const Daemon &) = delete;
	Daemon &operator=(const Daemon &) = delete;

	/* One pass: service the link, one RF batch, one frame if ready.
	 * Returns 1 if a frame was exported, 0 otherwise, -1 on a fatal error. */
	int run_once(int timeout_ms);

	/* Loop until `frames` exported (test) or SIGINT/SIGTERM (daemon). */
	int run();

	const Stats &stats() const { return stats_; }
	bool stop_requested() const;

	/* Block until the export worker has sent (or dropped) every queued
	 * frame, or the timeout expires. Used at shutdown and by the tests,
	 * which otherwise race the worker for the last record. Returns true
	 * when the worker is idle. */
	bool flush_exports(int timeout_ms = 2000);

	/* True while the export worker is inside a send. */
	bool export_busy() const;

	/* Exposed for the test: apply one control packet exactly as the wire
	 * path does, returning the ACK packet (host byte order). */
	bool apply_control(const struct us_disp_ctrl &in, struct us_disp_ctrl *ack);

private:
	/* Non-blocking RF liveness check before an export (see us_daemon.cpp).
	 * Always returns true so it can sit in a condition without changing the
	 * export decision. */
	bool note_rf_lag();

	bool export_frame(const us_frame_info &fi, bool armed, uint32_t frame_npw);
	bool handle_control(const struct us_disp_ctrl &in);
	void install_rf_callback();
	void log(const char *fmt, ...) const;

	/* A wrapped FRAME_SEQ of 0 is a completed frame once this daemon has
	 * seen one. The raw register cannot tell 65536 from "nothing yet", so
	 * only the first frame of a run uses the raw test. */
	bool frame_seq_acceptable(uint32_t frame_seq) const
	{
		/* 0 is "nothing completed" only before the first completion of
		 * this run. It is also the 65536th completion, which is exactly
		 * what START arms when FRAME_SEQ was 65535; accepting the
		 * expected post-START sequence keeps that frame (and the ARM
		 * credit it consumes) from being dropped. */
		return frame_seq_valid(frame_seq) || have_last_seq_ ||
		       (have_start_completion_ &&
			start_completion_seq_ == 0u && frame_seq == 0u);
	}

	/* STOP/START for a sender restart, serviced on the loop thread at the
	 * top of run_once(): the RF callback only raises the flag, so a drain()
	 * never blocks on ioctls that wait for a frame to drain. */
	void service_restart();

	/* Control ACKs go through the export worker: a viewer that stops
	 * reading must not stall the RF drain behind a blocking TCP write. */
	bool queue_ctrl_ack(const struct us_disp_ctrl &ack);

	/* ADR-0004. Probe/enable the arm gate once, then arm one frame per
	 * completed RF frame. `arm_at_start()` is called right after START, on
	 * the loop thread, so the gate is on before the calibration frame can
	 * complete. `arm_for_ingest()` runs from the ingest callback, which the
	 * daemon loop calls on the same thread - no locking needed for the
	 * counters, and the driver owns the cross-context state. */
	bool arm_at_start();
	void arm_for_ingest(uint32_t frame_seq);	void gate_unsupported(const std::string &why);
	void gate_error(const std::string &why);

	Config cfg_;
	Beamformer &bf_;
	UdpRfReceiver &rf_;
	SharedTelemetry &shm_;
	FrameLink &link_;

	Stats stats_{};
	uint32_t last_seq_ = 0;
	bool have_last_seq_ = false;

	/* The RF callback fires once per completed frame. A duplicate or
	 * re-delivered completion must not buy a second ARM: under the gate
	 * the second one names the bank the fabric is already reading (TORN)
	 * and would stop a clean stream teardown. */
	uint32_t last_rf_arm_seq_ = 0;
	bool have_last_rf_arm_ = false;
	/* Last sender frame the driver actually accepted an ARM for. A completed
	 * frame with the same bank parity is two frames ahead of the fabric's
	 * running frame (the intermediate frame was skipped), and the driver
	 * would refuse it as TORN; skip it until the parity flips back. */
	uint32_t last_armed_seq_ = 0;
	bool have_last_armed_ = false;
	/* A backwards RF frame_seq is a new stream. STOP/START re-arms the
	 * frame FRAME_SEQ names and buys that post-START frame exactly one
	 * ARM (`arms_outstanding_ = 1`, as at the initial START).
	 * `resync_discard_` drops the stale completion(s) up to that frame
	 * (a pre-START latch, then the START frame) and consumes that one
	 * credit at the START frame, so an early s+1 ARM queued behind it
	 * keeps its own credit and its completion exports fresh. */
	bool resync_discard_ = false;
	bool resync_seq_pending_ = false;
	bool have_resync_until_ = false;
	uint32_t resync_until_seq_ = 0;
	uint64_t rf_arm_duplicates_ = 0;

	/* A restart detected inside the RF callback is applied at the top of
	 * run_once(), outside udp_ingest::drain(). */
	bool restart_pending_ = false;
	uint32_t restart_seq_ = 0;

	/* The calibration frame is the first completion after START; it is
	 * LOG_REF_PEAK = 0 only then. Once any frame has been seen, a seq of 1
	 * can only be the 16-bit wrap, never a calibration frame. */
	bool seen_calibration_since_start_ = false;

	/* FRAME_SEQ value of the frame START armed (FRAME_SEQ + 1 at the time
	 * of the idempotent ARM retry), modulo 16 bits. The first completion
	 * of a run is the calibration frame even when that value is 0 after a
	 * 65535 -> 0 wrap. */
	bool have_start_completion_ = false;
	uint32_t start_completion_seq_ = 0;

	/* n_pw that was live when each outstanding ARM was accepted, oldest
	 * first. A control SET during a frame changes n_pw_, not the
	 * compounding the fabric actually ran, so the header must carry the
	 * armed value for the completion being exported. At most two ARMs are
	 * ever outstanding (the running frame plus one queued). */
	uint32_t armed_npw_[2] = { 1, 1 };
	unsigned armed_npw_head_ = 0;
	unsigned armed_npw_count_ = 0;

	void push_armed_npw(uint32_t n_pw)
	{
		if (armed_npw_count_ < 2) {
			armed_npw_[(armed_npw_head_ + armed_npw_count_) % 2] =
				n_pw;
			armed_npw_count_++;
		} else {
			armed_npw_[armed_npw_head_] = n_pw;
		}
	}
	uint32_t peek_armed_npw(uint32_t fallback) const
	{
		return armed_npw_count_ != 0u ? armed_npw_[armed_npw_head_]
					      : fallback;
	}
	void pop_armed_npw()
	{
		if (armed_npw_count_ != 0u) {
			armed_npw_head_ = (armed_npw_head_ + 1) % 2;
			armed_npw_count_--;
		}
	}
	void reset_armed_npw(uint32_t n_pw)
	{
		armed_npw_[0] = n_pw;
		armed_npw_head_ = 0;
		armed_npw_count_ = 1;
	}

	/* RF completeness at the previous export, for the stale-DDR gate. */
	uint64_t rf_complete_at_export_ = 0;
	uint64_t stale_logs_ = 0;

	/* Last ROI the tracker accepted. A rejected SET must echo the active
	 * geometry, not the bad packet, so a viewer can resync its controls
	 * without a second round trip. */
	bool have_active_roi_ = false;
	struct us_disp_ctrl active_roi_ {};

	/* ADR-0004: accepted ARMs whose fabric completion has not arrived yet.
	 * One ARM buys exactly one fabric frame, so the count is the honest
	 * freshness test under the gate: START buys the calibration frame, and
	 * every completed RF frame buys the next one. A completion that finds
	 * this zero was not armed and is the breach. */
	uint64_t arms_outstanding_ = 0;

	/* ADR-0004 arm gate state. `arm_gate_probed_` means the ioctl has been
	 * tried once; `arm_gate_ok_` means it exists and is in use. `fatal_`
	 * latches a parity refusal, which must stop the run rather than fall
	 * back to arming through a disagreement. */
	bool arm_gate_probed_ = false;
	bool arm_gate_ok_ = false;
	bool arm_fatal_ = false;

	/* Decoupled export. The loop thread only copies the selected uncached
	 * bank into the staging slot and returns; CRC and the blocking socket
	 * write happen on `exp_thread_`. With two slots and the worker busy on
	 * one, the next frame overwrites the unsent back-buffer (drop-oldest)
	 * instead of stalling the loop, the RF drain or the ARM cadence. */
	int queue_export(const struct us_disp_frame_hdr &hdr, const uint8_t *pix);
	void export_worker();

	std::array<std::vector<uint8_t>, 2> exp_snap_;
	mutable std::mutex exp_mu_;
	std::condition_variable exp_cv_;
	std::thread exp_thread_;
	bool exp_stop_ = false;
	bool exp_staged_ = false;
	int exp_staged_idx_ = -1;
	int exp_send_idx_ = -1;
	int exp_wr_ = 0;
	struct us_disp_frame_hdr exp_hdr_ {};
	std::atomic<uint64_t> exp_link_errors_ { 0 };
	std::atomic<bool> exp_link_lost_ { false };

	/* Bounded ACK queue on the export worker. A viewer that stops reading
	 * blocks send(); the ACK is dropped rather than the RF drain. */
	static constexpr std::size_t kAckQueueMax = 8;
	std::deque<struct us_disp_ctrl> exp_acks_;

	/* Display state mirrored from the last accepted control packet. */
	uint32_t n_pw_ = 1;
	uint32_t gain_shift_ = 0;
	uint32_t log_ref_peak_ = 0;
	uint32_t debug_x2_ = 0;
	us_angle angles_[US_ANGLES_MAX] = {};
	size_t n_angles_ = 0;
	uint32_t ctrl_seq_ = 0;

	/* Last ingest drop count reported to the driver. */
	uint32_t last_drops_ = 0;
};

/* Process-wide stop flag, set by SIGINT/SIGTERM in the daemon main. Tests
 * leave it alone. */
void daemon_request_stop();
void daemon_clear_stop();

}  // namespace us

#endif	// US_DAEMON_HPP
