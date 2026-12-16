"""Host-side reference models for the CPWC datapath.

- ``dataset``   — ``zea`` HDF5 reader (PICMUS, ``tue-carotid``)
- ``ref_fp64``  — float64 reference beamformer and CNR/gCNR metrology
- ``ref_fixed`` — integer-only mirror of the fabric datapath, and cocotb vectors
- ``probe``     — MTU-1500 UDP probe emulator *(next)*

Nothing here is imported by RTL; the fabric is the implementation of record.
"""

__version__ = "0.1.0"
