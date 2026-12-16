"""Verify the host Python environment: numpy, scipy, h5py, matplotlib all import and work.

These are deliberately small. They answer "did `uv sync` produce a usable environment
on this host?" — not "is the beamformer correct?".
"""

from __future__ import annotations

import numpy as np


def test_numpy_fft_roundtrip() -> None:
    n = 1024
    t = np.arange(n) / 1e6
    tone = np.sin(2 * np.pi * 125e3 * t)
    spectrum = np.fft.rfft(tone)
    peak = int(np.argmax(np.abs(spectrum)))
    assert peak == 128, f"expected bin 128 for 125 kHz at 1 MSPS, got {peak}"


def test_scipy_hilbert_envelope() -> None:
    from scipy.signal import hilbert

    n = 512
    # Exactly bin 64, so the analytic signal has unit envelope away from the edges.
    x = np.cos(2 * np.pi * (64 / n) * np.arange(n))
    envelope = np.abs(hilbert(x))
    assert np.allclose(envelope[20:-20], 1.0, atol=1e-3)


def test_h5py_roundtrip(tmp_path) -> None:
    import h5py

    path = tmp_path / "slice.h5"
    rfi = np.arange(16 * 4, dtype=np.int16).reshape(4, 16)  # (n_ax, n_el)
    with h5py.File(path, "w") as f:
        f.create_dataset("rfi", data=rfi, compression="gzip")
    with h5py.File(path, "r") as f:
        back = f["rfi"][...]
    assert back.shape == (4, 16)
    assert np.array_equal(back, rfi)


def test_matplotlib_agg_headless() -> None:
    import matplotlib

    matplotlib.use("Agg")
    import matplotlib.pyplot as plt

    fig, ax = plt.subplots()
    ax.plot([0, 1], [0, 1])
    fig.canvas.draw()
    plt.close(fig)


def test_host_package_imports() -> None:
    import host

    assert host.__version__
