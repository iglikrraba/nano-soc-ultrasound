# SPDX-License-Identifier: GPL-2.0-only
"""Static guards for daemon control-path rules that loopback tests cannot force.

A TCP viewer that stops reading makes ``send()`` block for the socket's 2 s
timeout. The loop thread must never wait behind that writer: ``recv_ctrl()``
is therefore not allowed to call ``close_client()`` (which takes
``tcp_write_mu_``), it only shuts the socket down and lets ``run_once()`` do
the close. These checks fail if that rule, the ACK-first ordering, or the
ROI-before-hardware rule regresses.
"""

from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
DAEMON = ROOT / "sw/hps/app/us_daemon.cpp"
TRACKER = ROOT / "sw/core1/wall_tracker.c"
HEADER = ROOT / "sw/include/us_roi_validate.h"


def _body(src: str, start_marker: str, end_marker: str) -> str:
    start = src.index(start_marker)
    end = src.index(end_marker, start + 1)
    return src[start:end]


def test_recv_ctrl_never_takes_the_tcp_write_lock():
    src = DAEMON.read_text()
    body = _body(src, "int FrameLink::recv_ctrl(", "\nbool FrameLink::send_ctrl(")

    assert "tcp_write_mu_" not in body
    assert "close_client()" not in body
    # The EOF path must unblock a writer without the mutex.
    assert "shutdown(" in body
    assert "peer_closed_ = true" in body


def test_run_once_closes_a_dead_viewer_promptly():
    src = DAEMON.read_text()
    body = _body(src, "int Daemon::run_once(", "\nint Daemon::run()")

    at = body.index("link_.peer_closed()")
    assert "link_.close_client()" in body[at:], (
        "run_once() must close a peer that recv_ctrl() flagged as gone, "
        "otherwise the next poll never watches listen_fd_"
    )


def test_export_worker_sends_acks_before_frames():
    src = DAEMON.read_text()
    body = _body(src, "void Daemon::export_worker()", "\nbool Daemon::flush_exports(")

    ack_at = body.index("!exp_acks_.empty()")
    frame_at = body.index("exp_staged_", ack_at)
    assert ack_at < frame_at, "ACKs must be drained ahead of a staged frame"


def test_roi_is_validated_before_the_first_hardware_ioctl():
    src = DAEMON.read_text()
    body = _body(src, "bool Daemon::apply_control(", "\nbool Daemon::handle_control(")

    roi_at = body.index("valid_roi_shape(in)")
    npw_at = body.index("bf_.set_n_pw(")
    assert roi_at < npw_at, (
        "an invalid ROI must return US_DISP_ACK_ROI_INVALID without "
        "changing n_pw or any other hardware field"
    )


def test_roi_rule_is_shared_with_core1():
    src = DAEMON.read_text()
    assert '#include "us_roi_validate.h"' in src
    assert "us_roi_validate(" in src

    tracker = TRACKER.read_text()
    assert '#include "us_roi_validate.h"' in tracker
    assert "us_roi_validate(" in tracker

    header = HEADER.read_text()
    assert "static inline int us_roi_validate(" in header
    assert "static inline uint32_t us_roi_scan_cost(" in header
