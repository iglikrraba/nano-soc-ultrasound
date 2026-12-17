// SPDX-License-Identifier: GPL-2.0-only
/*
 * udp_ingest.hpp - MTU-1500 RF ingest for the HPS (Core 0).
 *
 * The probe emulator and the real front end both send raw RF as UDP: one
 * datagram carries a 32-byte header plus up to 1440 bytes of the
 * (n_ax, n_el) = (1792, 128) int16 image. The image memory order is
 * sample-major - n_ax is the outer axis, n_el the contiguous inner one
 * (ADR-0002, docs/ARCHITECTURE.md) - so a datagram is a flat slice of the wire
 * format and lands with a single memcpy. No transpose, no scatter.
 *
 * Packet count: ceil(458752 / 1440) = 319 datagrams per angle. docs/ARCHITECTURE.md
 * derives 312 for a 1472-byte payload; 1472 is the whole UDP payload including
 * headers, so 312 was the zero-header arithmetic limit. 319 is the real number
 * and it is derived here, not hard-coded.
 *
 * Why recvmmsg(): at 5 angles / 12.7 FPS this path sees ~20.3k datagrams/s and
 * must not allocate, syscall per packet, or copy twice. One recvmmsg() over a
 * preallocated mmsghdr batch amortises the syscall, and each datagram is copied
 * straight into its final slot in the (1792, 128) staging buffer.
 */
#ifndef UDP_INGEST_HPP
#define UDP_INGEST_HPP

#include <netinet/in.h>
#include <sys/socket.h>

#include <array>
#include <cstdint>
#include <cstring>
#include <functional>
#include <string>
#include <vector>

namespace us {

/* --------------------------------------------------------------------- */
/* Wire format                                                           */
/* --------------------------------------------------------------------- */
constexpr uint32_t kRfMagic = 0x55535246u;	/* 'USRF' */
constexpr uint16_t kRfVersion = 1;

/* IPv4 + UDP: 1500 - 20 - 8 = 1472 bytes of application data per datagram. */
constexpr size_t kUdpPayloadMax = 1472;
constexpr size_t kRfHdrLen = 32;
constexpr size_t kRfDataMax = kUdpPayloadMax - kRfHdrLen;	/* 1440 */

constexpr int kSamples = 1792;		/* n_ax, outer / sample-major        */
constexpr int kElements = 128;		/* n_el, inner / contiguous          */
constexpr int kMaxAngles = 5;		/* N_pw in {1,3,5} (ADR-0002 #7)     */

/* Kernel floor for an ingest socket: 4 MiB. Below this a one-frame burst of
 * 319 x 1,472 B per angle at 5 angles (~2.3 MB) can overrun the socket buffer
 * between two recvmmsg() calls. Set net.core.rmem_max >= 4194304; the helper
 * sw/hps/app/setup_rt_ingest.sh does that on the target. */
constexpr int kRcvbufFloor = 4 << 20;

constexpr size_t kRfBytesPerAngle =
	static_cast<size_t>(kSamples) * kElements * sizeof(int16_t);	/* 458752 */
constexpr size_t kPktPerAngle =
	(kRfBytesPerAngle + kRfDataMax - 1) / kRfDataMax;		/* 319    */
constexpr size_t kMaskWords = (kPktPerAngle + 63) / 64;			/* 6      */

static_assert(kRfHdrLen + kRfDataMax == kUdpPayloadMax,
	      "header + data must exactly fill the MTU-sized UDP payload");

/* Packet flags. */
constexpr uint16_t kFlagFrameEnd = 1u << 0;	/* last angle of the frame */
constexpr uint16_t kFlagLastPkt = 1u << 1;	/* last datagram of an angle */

/* 32 bytes, network byte order. Fixed layout: it is an on-wire contract with
 * the probe emulator, so keep it packed and static_assert its size. */
struct RfPktHdr {
	uint32_t magic;
	uint16_t version;
	uint16_t flags;
	uint32_t frame_seq;
	uint8_t angle;		/* 0 .. n_pw-1                          */
	uint8_t n_pw;		/* 1, 3 or 5                            */
	uint16_t pkt_index;	/* 0 .. pkt_count-1                     */
	uint16_t pkt_count;	/* kPktPerAngle                         */
	uint16_t payload_len;	/* <= kRfDataMax                        */
	uint32_t byte_offset;	/* offset into the 458752-byte angle    */
	uint16_t n_ax;
	uint16_t n_el;
	uint32_t reserved;
} __attribute__((packed));

static_assert(sizeof(RfPktHdr) == 32, "wire header must be 32 bytes");

/* --------------------------------------------------------------------- */
/* Frame staging                                                         */
/* --------------------------------------------------------------------- */
/*
 * One angle of one frame. 448 KiB, 64-byte aligned so the copy target is a
 * whole number of cache lines and memcpy can vectorise. `data` is either the
 * internal storage below or, when an RF arena is attached, the matching angle
 * inside RF_A/RF_B, so a completed frame is handed to the callback without a
 * second copy.
 */
struct RfAngleSlot {
	alignas(64) int16_t *data;
	uint64_t rx_mask[kMaskWords];
	uint32_t received;
	uint32_t payload_bytes;	/* bytes actually copied into data[]       */
	uint32_t missing;	/* settled when the frame is published */
	uint16_t next_expected;	/* in-order expectation, for gap counting */
	bool complete;
};

struct RfFrame {
	uint32_t frame_seq;
	uint32_t n_pw;
	uint32_t angles_done;
	bool published;		/* handed to the callback already */
	RfAngleSlot slot[kMaxAngles];
	alignas(64) int16_t storage[kMaxAngles][kSamples][kElements];
};

/* --------------------------------------------------------------------- */
/* Receiver                                                              */
/* --------------------------------------------------------------------- */
class UdpRfReceiver {
public:
	struct Config {
		std::string bind_addr = "0.0.0.0";
		uint16_t port = 0;		/* 0 = ephemeral            */
		int batch = 32;			/* mmsghdr slots            */
		int rcvbuf = 8 << 20;		/* requested SO_RCVBUF      */
		int realtime_priority = 80;	/* SCHED_FIFO, 0 = leave it   */
		int poll_timeout_ms = 100;
		/* A lower frame_seq after this much silence is a new stream, not
		 * a stale packet: a sender that restarts at seq 1 must not have
		 * its whole burst dropped as late. */
		int restart_idle_ms = 500;
		/* Safety net for an instant restart with no idle gap: a
		 * backwards jump of this many frames is a new stream too. */
		uint32_t restart_backjump = 1024;
	};

	struct Stats {
		uint64_t packets;		/* datagrams accepted       */
		uint64_t payload_bytes;
		uint64_t bad;			/* rejected by validation   */
		uint64_t duplicate;		/* same pkt_index twice     */
		uint64_t out_of_order;		/* pkt_index regression     */
		uint64_t seq_gaps;		/* forward jumps in pkt_index */
		uint64_t angles_complete;
		uint64_t angles_incomplete;
		uint64_t frames_complete;
		uint64_t frames_incomplete;
		uint64_t frames_dropped;	/* frame_seq jumped     */
		uint64_t late_packets;		/* older frame_seq      */
		uint64_t stream_restarts;	/* sender restarted seq */
	};

	using FrameCallback = std::function<void(const RfFrame &)>;

	UdpRfReceiver();
	~UdpRfReceiver();
	UdpRfReceiver(const UdpRfReceiver &) = delete;
	UdpRfReceiver &operator=(const UdpRfReceiver &) = delete;

	bool open(const Config &cfg, std::string *err);
	void close();

	/*
	 * Point the receiver at the two RF banks (mmap US_MMAP_RF_A and
	 * US_MMAP_RF_B) instead of its internal staging buffers. Datagrams are
	 * then copied straight into the bank frame_seq & 1 at
	 * angle * kRfBytesPerAngle, and the frame callback hands out pointers
	 * into that bank: no second copy between ingest and the fabric.
	 *
	 * `frame_seq` here is the *wire* frame number, and the mapping is parity
	 * only: RF frame s lands in bank s & 1, the pool the fabric reads with
	 * US_BANK_FROM_FRAME_SEQ. Keeping the wire numbering in step with the
	 * fabric's frame index is the sender's cadence contract (ADR-0003 §8).
	 *
	 * The caller must only overwrite a bank after FRAME_DONE for the frame
	 * that used it; the callback is that boundary. Pass nullptrs to detach
	 * and fall back to internal storage.
	 */
	void attach_arena(uint8_t *rf_a, uint8_t *rf_b);
	bool arena_attached() const { return arena_ != nullptr; }

	/* Blocking-with-timeout: processes up to `batch` datagrams.
	 * Returns the number of datagrams accepted (validated and placed into an
	 * angle), 0 on timeout, -1 on a fatal socket error (check
	 * strerror(errno)). Rejected and duplicate datagrams are counted in
	 * stats().bad / stats().duplicate, not in the return value.
	 *
	 * timeout_ms < 0 uses Config::poll_timeout_ms; 0 polls without blocking
	 * (MSG_DONTWAIT), which is what drain() uses. A display export takes
	 * milliseconds, so the ingest side drains to EAGAIN before and after it
	 * instead of taking one batch per poll(). */
	int poll_once(int timeout_ms = -1);

	/* Drain the socket in non-blocking batches. Returns the total number of
	 * datagrams accepted, -1 on a fatal error. Bounded by max_batches so a
	 * saturating sender cannot starve the display export. A batch that
	 * contained datagrams but accepted none (all malformed or late) does
	 * not end the drain: it continues until a recvmmsg() returns EAGAIN. */
	int drain(int max_batches = 32);

	/* Called on the thread that calls poll_once(), with the completed frame.
	 * The frame is valid only for the duration of the call. */
	void set_frame_callback(FrameCallback cb) { cb_ = std::move(cb); }

	const Stats &stats() const { return stats_; }
	uint16_t port() const { return port_; }
	int socket_fd() const { return fd_; }

	/* Bytes of SO_RCVBUF the kernel actually granted (it caps at rmem_max). */
	int rcvbuf_achieved() const { return rcvbuf_achieved_; }

	void reset_stats();

private:
	bool handle_datagram(const uint8_t *buf, size_t len);
	RfAngleSlot *slot_for(uint32_t frame_seq, uint8_t angle, uint8_t n_pw,
			      uint32_t *last_frame_seq);
	void finish_frame(bool complete);
	void start_frame(uint32_t frame_seq, uint8_t n_pw);
	void bind_slots(RfFrame &f, uint32_t frame_seq);

	Config cfg_;
	int fd_ = -1;
	uint16_t port_ = 0;
	int rcvbuf_achieved_ = 0;
	bool have_frame_ = false;

	/* Two user-space mappings of the RF banks, or null for internal
	 * storage. Bank stride is not needed: PIX-like contiguity of RF_A/RF_B
	 * is not assumed, the two pointers come from the two mmap selectors. */
	uint8_t *arena_ = nullptr;
	uint8_t *arena_bank_[2] = { nullptr, nullptr };

	std::vector<uint8_t> rxbuf_;		/* batch * 2048, one per iovec */
	std::vector<struct iovec> iov_;
	std::vector<struct mmsghdr> msgs_;
	std::vector<struct sockaddr_in> addrs_;

	/* Double buffer: the frame being filled and the one the callback is
	 * looking at. 2.19 MiB each, allocated once at open(). */
	std::array<RfFrame, 2> frames_;
	int active_ = 0;

	Stats stats_{};
	FrameCallback cb_;
	uint64_t now_ms_ = 0;		/* CLOCK_MONOTONIC at poll_once()   */
	uint64_t last_rx_ms_ = 0;	/* last batch that carried packets  */
	int last_batch_rx_ = 0;		/* datagrams received by the last call */
};

/* Helpers shared with the test and the sender tool. */
void rf_hdr_hton(RfPktHdr *h);
void rf_hdr_ntoh(RfPktHdr *h);

/* Try SCHED_FIFO at `priority` on the calling thread. Returns the applied
 * priority, or 0 when the process lacks CAP_SYS_NICE and the thread stays
 * SCHED_OTHER (a warning is put in *err, never a failure: an unprivileged
 * bring-up must still receive frames). priority <= 0 is a no-op and returns
 * 0 without an error; priority > 99 is rejected with *err set. */
int set_realtime_priority(int priority, std::string *err);

/* Deterministic RF pattern, so a byte-exact reconstruction check means
 * something. Fills `dst` with kRfBytesPerAngle bytes. */
void make_test_pattern(uint32_t frame_seq, uint8_t angle, uint8_t *dst);

}  // namespace us

#endif	// UDP_INGEST_HPP
