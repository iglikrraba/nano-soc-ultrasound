"""Phase 0 host-side models for the CPWC datapath.

Submodules (added as they land):

- ``ref_fp64``   — float64 reference beamformer, the ground truth
- ``ref_fixed``  — bit-exact mirror of the fabric fixed-point pipeline
- ``dataset``    — ``tue-carotid`` HDF5 reader
- ``probe``      — MTU-1500 UDP probe emulator

Nothing here is imported by RTL; the fabric is the implementation of record.
"""

__version__ = "0.1.0"
