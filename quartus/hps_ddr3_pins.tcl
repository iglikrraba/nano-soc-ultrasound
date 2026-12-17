# SPDX-License-Identifier: CERN-OHL-S-2.0
#
# HPS DDR3 pin settings for the DE0-Nano-SoC (5CSEMA4U23C6).
#
# These are the exact values the Platform Designer HPS EMIF model computes for
# 2 x ISSR IS43TR16256A at 400 MHz (SSTL-15 CLASS I, series/parallel 50 ohm
# with calibration), captured from hps_sdram_p0_pin_assignments.tcl.
#
# They are re-emitted here, untagged and bus-wide, because the IP's own
# assignments are *tagged* and do not survive from quartus_map (which runs the
# IP script) to quartus_fit, which reads only the project settings. Without
# them the DDR3 buffers fall back to the 2.5 V default and the fitter rejects
# the design with error 174068:
#
#   Output buffer atom ... has port "SERIESTERMINATIONCONTROL[0]" connected,
#   but does not use calibrated on-chip termination
#
# Pin *locations* are deliberately absent. The HPS DDR3 pins are dedicated
# bank-6 pins owned by the HPS hard memory controller; the fitter places them
# from the HPS pin map, and the fit report lists them as "HPS_LOCATION"
# assignments. Adding manual locations here would be a second, conflicting
# source of truth (docs/ARCHITECTURE.md, "Pin and IO notes").
#
# Regenerate the table with:
#   quartus_sta -t quartus/qsys/hps_ddr3_pins_gen.tcl nano_soc_us
# then re-read the group/attribute/value triples it prints.

# ---- data: byte lanes, calibrated series + parallel termination ------------
set_instance_assignment -name IO_STANDARD "SSTL-15 CLASS I" -to HPS_DDR3_DQ
set_instance_assignment -name OUTPUT_TERMINATION "SERIES 50 OHM WITH CALIBRATION" -to HPS_DDR3_DQ
set_instance_assignment -name INPUT_TERMINATION "PARALLEL 50 OHM WITH CALIBRATION" -to HPS_DDR3_DQ

set_instance_assignment -name IO_STANDARD "SSTL-15 CLASS I" -to HPS_DDR3_DM
set_instance_assignment -name OUTPUT_TERMINATION "SERIES 50 OHM WITH CALIBRATION" -to HPS_DDR3_DM

set_instance_assignment -name IO_STANDARD "DIFFERENTIAL 1.5-V SSTL CLASS I" -to HPS_DDR3_DQS_P
set_instance_assignment -name OUTPUT_TERMINATION "SERIES 50 OHM WITH CALIBRATION" -to HPS_DDR3_DQS_P
set_instance_assignment -name INPUT_TERMINATION "PARALLEL 50 OHM WITH CALIBRATION" -to HPS_DDR3_DQS_P

set_instance_assignment -name IO_STANDARD "DIFFERENTIAL 1.5-V SSTL CLASS I" -to HPS_DDR3_DQS_N
set_instance_assignment -name OUTPUT_TERMINATION "SERIES 50 OHM WITH CALIBRATION" -to HPS_DDR3_DQS_N
set_instance_assignment -name INPUT_TERMINATION "PARALLEL 50 OHM WITH CALIBRATION" -to HPS_DDR3_DQS_N

# ---- clock pair: differential, uncalibrated series termination ------------
set_instance_assignment -name IO_STANDARD "DIFFERENTIAL 1.5-V SSTL CLASS I" -to HPS_DDR3_CK_P
set_instance_assignment -name OUTPUT_TERMINATION "SERIES 50 OHM WITHOUT CALIBRATION" -to HPS_DDR3_CK_P
set_instance_assignment -name IO_STANDARD "DIFFERENTIAL 1.5-V SSTL CLASS I" -to HPS_DDR3_CK_N
set_instance_assignment -name OUTPUT_TERMINATION "SERIES 50 OHM WITHOUT CALIBRATION" -to HPS_DDR3_CK_N

# ---- address, bank and command: single-ended SSTL-15 ----------------------
set_instance_assignment -name IO_STANDARD "SSTL-15 CLASS I" -to HPS_DDR3_ADDR
set_instance_assignment -name IO_STANDARD "SSTL-15 CLASS I" -to HPS_DDR3_BA
set_instance_assignment -name IO_STANDARD "SSTL-15 CLASS I" -to HPS_DDR3_CKE
set_instance_assignment -name IO_STANDARD "SSTL-15 CLASS I" -to HPS_DDR3_CS_N
set_instance_assignment -name IO_STANDARD "SSTL-15 CLASS I" -to HPS_DDR3_RAS_N
set_instance_assignment -name IO_STANDARD "SSTL-15 CLASS I" -to HPS_DDR3_CAS_N
set_instance_assignment -name IO_STANDARD "SSTL-15 CLASS I" -to HPS_DDR3_WE_N
set_instance_assignment -name IO_STANDARD "SSTL-15 CLASS I" -to HPS_DDR3_ODT
set_instance_assignment -name IO_STANDARD "SSTL-15 CLASS I" -to HPS_DDR3_RESET_N

# ---- external calibration resistor ---------------------------------------
set_instance_assignment -name IO_STANDARD "SSTL-15 CLASS I" -to HPS_DDR3_RZQ
