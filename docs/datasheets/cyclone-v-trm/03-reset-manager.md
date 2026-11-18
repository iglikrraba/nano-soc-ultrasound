<!-- source: cv_5v4.pdf | pdf pages 137-168 | printed pages 4-1 to 4-32 | revision 5v4 (2020.02.28, Quartus Prime 20.1) -->
<!-- cite as: chapter file + printed page, never the PDF page -->

# 4. Reset Manager

<!-- no printed page (pdf 137) -->
        2020.02.28
                                                                                                                           Reset Manager
                                                                                                                                                                             4
       cv_5v4                       Subscribe                 Send Feedback


                The reset manager generates module reset signals based on reset requests from the various sources in the
                HPS and FPGA fabric, and software writing to the module-reset control registers. The reset manager
                ensures that a reset request from the FPGA fabric can occur only after the FPGA portion of the system-
                on-a-chip (SoC) device is configured.
                The HPS contains multiple reset domains. Each reset domain can be reset independently. A reset may be
                initiated externally, internally or through software.

    Table 4-1: HPS Reset Domains

                       Domain Name                                                                               Domain Logic

          TAP                                                    JTAG test access port (TAP) controller, which is used by the debug
                                                                 access port (DAP).

          Debug                                                  All debug logic including most of the DAP, CoreSight™ components
                                                                 connected to the debug peripheral bus, trace, the microprocessor unit
                                                                 (MPU) subsystem, and the FPGA fabric.

          System                                                 All HPS logic except what is in the TAP and debug reset domains.
                                                                 Includes non-debug logic in the FPGA fabric connected to the HPS
                                                                 reset signals.




     Intel Corporation. All rights reserved. Intel, the Intel logo, Altera, Arria, Cyclone, Enpirion, MAX, Nios, Quartus and Stratix words and logos are trademarks of
     Intel Corporation or its subsidiaries in the U.S. and/or other countries. Intel warrants performance of its FPGA and semiconductor products to current                 ISO
     specifications in accordance with Intel's standard warranty, but reserves the right to make changes to any products and services at any time without notice.        9001:2015
     Intel assumes no responsibility or liability arising out of the application or use of any information, product, or service described herein except as expressly     Registered
     agreed to in writing by Intel. Intel customers are advised to obtain the latest version of device specifications before relying on any published information
     and before placing orders for products or services.
     *Other names and brands may be claimed as the property of others.

www.altera.com
101 Innovation Drive, San Jose, CA 95134
<!-- p.4-2 (pdf 138) -->
                                                                                                                       cv_5v4
     4-2       Reset Manager Block Diagram and System Integration                                                   2020.02.28

               The HPS supports the following reset types:
               • System cold reset
                 • Used to ensure the HPS is placed in a default state sufficient for software to boot
                 • Triggered by a power-on reset and other sources
                 • Resets all HPS logic that can be reset
                 • Affects all reset domains
               • System warm reset
                     •
                   Occurs after HPS has already completed a cold reset
                     •
                   Used to recover system from a non-responsive condition
                     •
                   Resets a subset of the HPS state reset by a cold reset
                     •
                   Only affects the system reset domain, which allows debugging (including trace) to operate through
                   the warm reset
               • Debug reset
                     • Used to recover debug logic from a non-responsive condition
                     • Only affects the debug reset domain


      Reset Manager Block Diagram and System Integration
               The following figure shows a block diagram of the reset manager in the SoC device. For clarity, reset-
               related handshaking signals to other HPS modules and to the clock manager module are omitted.




Altera Corporation                                                                                           Reset Manager

                                                                                                           Send Feedback
<!-- p.4-3 (pdf 139) -->
cv_5v4
2020.02.28                                                                                               HPS External Reset Sources           4-3

      Figure 4-1: Reset Manager Block Diagram


                     FPGA Portion
                                                                                      FPGA Fabric
                                       Control                           f2h_dbg_rst_req_n        h2f_dbg_rst_n
                                        Block                            f2h_cold_rst_req_n           h2f_rst_n
                                                                         f2h_warm_rst_req_n h2f_cold_rst_n
                               load_csr usermode


                     HPS
                                                                                               Reset Manager


                                                                                                         fpga_config_complete                   HPS
                                           Scan Manager Reset Request                                                                           Modules
                        Scan Manager
         nPOR
         nRST
                                           Watchdog Reset Request[1:0]                  Reset                           Signal                  Module
                            MPU                                                                                       Assertion /               Reset
                                                                                      Controller
                                                                                                                     De-Assertion               Signals
                            DAP            Debug Reset Request


                         POR Voltage       POR Voltage Reset Request
                                                                                                                           (mpumodrst,
                          Detector                                                                                         permodrst,
                                                                                                                           per2modrst,
                                        System Watchdog Reset Request[1:0]
                        Watchdog (2)                                                                                       brgmodrst,
                                                                                       (swcoldrstreq and                   and
                                                                                       swwarmrstreq bits of ctrl)          miscmodrst)
                                                                                                    CSRs


                                                                                                   Slave Interface


                                                                         L4 Peripheral Bus (l4_sp_clk)



      HPS External Reset Sources
                The following table lists the reset sources external to the HPS. All signals are synchronous to the osc1_clk
                clock. The reset signals from the HPS to the FPGA fabric must be synchronized to your user logic clock
                domain.



 Reset Manager                                                                                                                      Altera Corporation

         Send Feedback
<!-- p.4-4 (pdf 140) -->
                                                                                                                        cv_5v4
     4-4       Reset Controller                                                                                      2020.02.28

      Table 4-2: HPS External Reset Sources

                            Source                                                   Description

           f2h_cold_rst_req_n                          Cold reset request from FPGA fabric (active low)

           f2h_warm_rst_req_n                          Warm reset request from FPGA fabric (active low)

           f2h_dbg_rst_req_n                           Debug reset request from FPGA fabric (active low)

           h2f_cold_rst_n                              Cold-only reset to FPGA fabric (active low)

           h2f_rst_n                                   Cold or warm reset to FPGA fabric (active low)

           h2f_dbg_rst_n                               Debug reset (dbg_rst_n) to FPGA fabric (active low)

           load_csr                                    Cold-only reset from FPGA control block (CB) and scan
                                                       manager

           nPOR                                        Power-on reset pin (active low)

           nRST                                        Warm reset pin (active low)


               nRST and nPOR are powered by the HPS reset and clock input pins power supply (VCCRSTCLK_HPS). For more
               information on VCCRSTCLK_HPS, refer to the Cyclone V Device Datasheet.
               Related Information
               Cyclone V Device Datasheet
               For information about the required duration of reset request signal assertion, refer to the Cyclone V
               Device Datasheet.

      Reset Controller
               The reset controller performs the following functions:
               • Accepts reset requests from the FPGA CB, FPGA fabric, modules in the HPS, and reset pins
               • Generates an individual reset signal for each module instance for all modules in the HPS
               • Provides reset handshaking signals to support system reset behavior
               The reset controller generates module reset signals from external reset requests and internal reset requests.
               External reset requests originate from sources external to the reset manager. Internal reset requests
               originate from control registers in the reset manager.
               The reset controller supports the following cold reset requests:
               •     Power-on reset (POR) voltage monitor
               •     Cold reset request pin (nPOR)
               •     FPGA fabric
               •     FPGA CB and scan manager
               •     Software cold reset request bit (swcoldrstreq) of the control register (ctrl)



Altera Corporation                                                                                             Reset Manager

                                                                                                             Send Feedback
<!-- p.4-5 (pdf 141) -->
cv_5v4
2020.02.28                                                                                    Module Reset Signals       4-5

              The reset controller supports the following warm reset requests:
              •   Warm reset request pin (nRST)
              •   FPGA fabric
              •   Software warm reset request bit (swwarmrstreq) of the ctrl register
              •   MPU watchdog reset requests for CPU0 and CPU1
              •   System watchdog timer 0 and 1 reset requests
              The reset controller supports the following debug reset requests:
              • CDBGRSTREQ from DAP
              • FPGA fabric
      Figure 4-2: Reset Controller Signals


                                                                    Reset Controller
                                 POR Voltage Monitor                                            (Module Reset Signals)
                                           nPOR Pin         Cold
                                                            Reset             Module Resets
                  FPGA Fabric (f2h_cold_rst_req_n)          Requests
                           FPGA CB & Scan Manager
                                                                              Debug Domain      dbg_rst_n
                                                                                      Reset
                                           nRST Pin
                   FPGA Fabric (f2h_warm_rst_req_n)         Warm                TAP Domain      JTAG TAP (DAP)
                                                            Reset                     Reset
                           MPU Watchdog Reset [1:0]         Requests             MPU Clock
                         System Watchdog Reset [1:0]                                 Gating     CPUCLKOFF[1:0]

                                 CDBGRSTREQ (DAP)           Debug
                                                            Reset
                  FPGA Fabric (f2h_dbg_rst_req_n)           Requests
                                                                                               CDBGRSTACK (DAP)
                                                ETR                                            ETR
                                 SDRAM Self-Refresh                                 Reset
                                                            Reset              Handshaking     SDRAM Self-Refresh
                                     FPGA Manager           Handshaking            Outputs     FPGA Manager
                                     SCAN Manager           Inputs
                                                                                               SCAN Manager
                                       FPGA Fabric                                             FPGA


                                                         Reset Manager             osc1_clk
                                                       APB Slave Interface


      Module Reset Signals
              The following tables list the module reset signals. The module reset signals are organized in groups for the
              MPU, peripherals, bridges.
              In the following tables, columns marked for Cold Reset, Warm Reset, and Debug Reset denote reset
              signals asserted by each type of reset. For example, writing a 1 to the swwarmrstreq bit in the ctrl register
              resets all the modules that have a checkmark in the Warm Reset column.

 Reset Manager                                                                                                Altera Corporation

         Send Feedback
<!-- p.4-6 (pdf 142) -->
                                                                                                                      cv_5v4
     4-6       Module Reset Signals                                                                                2020.02.28

               The column marked for Software Deassert denotes reset signals that are left asserted by the reset manager.

      Table 4-3: MPU Group, Generated Module Resets

             Module Reset Signal            Description        Reset      Cold      Warm     Debug     Software Deassert
                                                              Domain      Reset     Reset    Reset

           mpu_cpu_rst_n[0]              Resets each        System       X         X
                                         processor in the
                                         MPU
           mpu_cpu_rst_n[1]              Resets each        System       X         X                   X
                                         processor in the
                                         MPU

           mpu_wd_rst_n                  Resets both per- System         X         X
                                         processor
                                         watchdogs in the
                                         MPU

           mpu_scu_periph_rst_n          Resets Snoop       System       X         X
                                         Control Unit
                                         (SCU) and
                                         peripherals

           mpu_l2_rst_n                  Level 2 (L2)       System       X         X
                                         cache reset


      Table 4-4: PER Group, Generated Module Resets

              Module Reset Signal                  Description            Reset    Cold     Warm     Debug     Software
                                                                          Domai    Reset    Reset    Reset     Deassert
                                                                            n

           emac_rst_n[1:0]                Resets each EMAC               System        X      X              X

           usb_rst_n[1:0]                 Resets each USB                System        X      X              X

           nand_flash_rst_n               Resets NAND flash              System        X      X              X
                                          controller

           qspi_flash_rst_n               Resets quad SPI flash          System        X      X              X
                                          controller

           watchdog_rst_n[1:0]            Resets each system watchdog System           X      X              X
                                          timer

           osc1_timer_rst_n[1:0]          Resets each OSC1 timer         System        X      X              X

           sp_timer_rst_n[1:0]            Resets each SP timer           System        X      X              X




Altera Corporation                                                                                           Reset Manager

                                                                                                           Send Feedback
<!-- p.4-7 (pdf 143) -->
cv_5v4
2020.02.28                                                                                  Module Reset Signals        4-7


               Module Reset Signal               Description             Reset      Cold     Warm      Debug       Software
                                                                         Domai      Reset    Reset     Reset       Deassert
                                                                           n

             i2c_rst_n[3:0]             Resets each I2C controller       System      X         X                X

             uart_rst_n[1:0]            Resets each UART                 System      X         X                X

             spim_rst_n[1:0]            Resets SPI master controller     System      X         X                X

             spis_rst_n[1:0]            Resets SPI slave controller      System      X         X                X

             sdmmc_rst_n                Resets SD/MMC controller         System      X         X                X

             can_rst_n[1:0]             Resets each CAN controller       System      X         X                X

             gpio_rst_n[2:0]            Resets each GPIO interface       System      X         X                X

             dma_rst_n                  Resets DMA controller            System      X         X                X

             sdram_rst_n                Resets SDRAM subsystem           System      X         X                X
                                        (resets logic associated with
                                        cold or warm reset)


      Table 4-5: PER2 Group, Generated Module Resets
                  Module Reset Signal                 Description           Reset Cold         Warm     Debu        Software
                                                                            Domai Reset        Reset      g         Deassert
                                                                              n                         Reset
             dma_periph_if_rst_n[7:0]         DMA controller request        Syste    X         X                   X
                                              interface from FPGA           m
                                              fabric to DMA controller


      Table 4-6: Bridge Group, Generated Module Resets
                  Module Reset Signal                 Description           Reset Cold         Warm     Debu        Software
                                                                            Domai Reset        Reset      g         Deassert
                                                                              n                         Reset
             hps2fpga_bridge_rst_n            Resets HPS-to-FPGA         Syste       X         X                   X
                                              AMBA* Advanced             m
                                              eXtensible Interface (AXI)
                                              bridge
             fpga2hps_bridge_rst_n            Resets FPGA-to-HPS AXI        Syste    X         X                   X
                                              bridge                        m
             lwhps2fpga_bridge_rst_n          Resets lightweight HPS-to- Syste       X         X                   X
                                              FPGA AXI bridge            m




 Reset Manager                                                                                              Altera Corporation

         Send Feedback
<!-- p.4-8 (pdf 144) -->
                                                                                                              cv_5v4
     4-8       Module Reset Signals                                                                        2020.02.28

      Table 4-7: MISC Group, Generated Module Resets
                 Module Reset Signal              Description          Reset Cold    Warm    Debu      Software
                                                                       Domai Reset   Reset     g       Deassert
                                                                         n                   Reset
           boot_rom_rst_n                 Resets boot ROM              Syste   X     X
                                                                       m
           onchip_ram_rst_n               Resets on-chip RAM           Syste   X     X
                                                                       m
           sys_manager_rst_n              Resets system manager        Syste   X     X
                                          (resets logic associated     m
                                          with cold or warm reset)
           sys_manager_cold_rst_n         Resets system manager        Syste   X
                                          (resets logic associated     m
                                          with cold reset only)
           fpga_manager_rst_n             Resets FPGA manager          Syste   X     X
                                                                       m
           acp_id_mapper_rst_n            Resets ACP ID mapper         Syste   X     X
                                                                       m
           h2f_rst_n                      Resets user logic in FPGA    Syste   X     X
                                          fabric (resets logic         m
                                          associated with cold or
                                          warm reset)
           h2f_cold_rst_n                 Resets user logic in FPGA    Syste   X
                                          fabric (resets logic         m
                                          associated with cold reset
                                          only)
           rst_pin_rst_n                  Pulls nRST pin low           Syste         X
                                                                       m
           timestamp_cold_rst_n           Resets debug timestamp to Syste      X
                                          0x0                       m
           clk_manager_cold_rst_n         Resets clock manager         Syste   X
                                          (resets logic associated     m
                                          with cold reset only)
           scan_manager_rst_n             Resets scan manager          Syste   X     X
                                                                       m
           frz_ctrl_cold_rst_n            Resets freeze controller     Syste   X
                                          (resets logic associated     m
                                          with cold reset only)
           sys_dbg_rst_n                  Resets debug masters and     Syste   X     X
                                          slaves connected to L3       m
                                          interconnect and level 4
                                          (L4) buses




Altera Corporation                                                                                   Reset Manager

                                                                                                Send Feedback
<!-- p.4-9 (pdf 145) -->
cv_5v4
2020.02.28                                                                       Modules Requiring Software Deassert       4-9

                     Module Reset Signal                     Description          Reset Cold       Warm     Debu       Software
                                                                                  Domai Reset      Reset      g        Deassert
                                                                                    n                       Reset
             dbg_rst_n                               Resets debug components Debug X                        X
                                                     including DAP, trace,
                                                     MPU debug logic, and any
                                                     user debug logic in the
                                                     FPGA fabric
             tap_cold_rst_n                          Resets portion of TAP      TAP       X
                                                     controller in the DAP that
                                                     must be reset on a cold
                                                     reset
             sdram_cold_rst_n                        Resets SDRAM subsystem Syste         X
                                                     (resets logic associated m
                                                     with cold reset only)


      Table 4-8: L3 Group, Generated Module Resets
                     Module Reset Signal                     Description          Reset Cold       Warm     Debu       Software
                                                                                  Domai Reset      Reset      g        Deassert
                                                                                    n                       Reset
             l3_rst_n                                Resets L3 interconnect and Syste     X        X
                                                     L4 buses                   m


      Modules Requiring Software Deassert
                   The reset manager leaves the reset signal asserted on certain modules even after the rest of the HPS has
                   come out of reset. These modules are likely to require software configuration before they can safely be
                   taken out of reset.
                   When a module that has been held in reset is ready to start running, software can deassert the reset signal
                   by writing to the appropriate register, shown in the following table.

      Table 4-9: Module Reset Signals and Registers
                          HPS Peripheral                   Reset Register           Module Reset Signal             Reset Group
             MPU                                          mpumodrst         mpu_cpu_rst_n[1]                        MPU
             Ethernet MAC                                 permodrst         emac_rst_n[1:0]                         PER
             USB 2.0 OTG                                  permodrst         usb_rst_n[1:0]                          PER
             NAND                                         permodrst         nand_flash_rst_n                        PER
             Quad SPI                                     permodrst         qspi_flash_rst_n                        PER
             Watchdog                                     permodrst         watchdog_rst_n[1:0]                     PER
             Timer                                        permodrst         osc1_timer_rst_n[1:0]                   PER
             Timer                                        permodrst         sp_timer_rst_n[1:0]                     PER
             I2C                                          permodrst         i2c_rst_n[3:0]                          PER


 Reset Manager                                                                                                  Altera Corporation

         Send Feedback
<!-- p.4-10 (pdf 146) -->
                                                                                                                         cv_5v4
    4-10       Slave Interface and Status Register                                                                    2020.02.28

                        HPS Peripheral                  Reset Register           Module Reset Signal            Reset Group
           UART                                       permodrst          uart_rst_n[1:0]                       PER
           SPI Master                                 permodrst          spim_rst_n[1:0]                       PER
           SPI Slave                                  permodrst          spis_rst_n[1:0]                       PER
           SD/MMC                                     permodrst          sdmmc_rst_n                           PER
           CAN                                        permodrst          can_rst_n[1:0]                        PER
           GPIO                                       permodrst          gpio_rst_n[2:0]                       PER
           DMA                                        permodrst          dma_rst_n                             PER
           SDRAM                                      permodrst          sdram_rst_n                           PER
           DMA Peripheral Interfaces                  per2modrst         dma_periph_if_rst_n[7:0]              PER2
           HPS-to-FPGA Bridge                         brgmodrst          hps2fpga_bridge_rst_n                 Bridge
           FPGA-to-HPS Bridge                         brgmodrst          fpga2hps_bridge_rst_n                 Bridge
           Lightweight HPS-to-FPGA Bridge             brgmodrst          lwhps2fpga_bridge_rst_n               Bridge


      Slave Interface and Status Register
               The reset manager slave interface is used to control and monitor the reset states.
               The status register (stat) in the reset manager contains the status of the reset requester. The register
               contains a bit for each monitored reset request. The stat register captures all reset requests that have
               occurred. Software is responsible for clearing the bits.
               During the boot process, the Boot ROM copies the stat register value into memory before clearing it.
               After booting, you can read the value of the reset status register at memory address (r0 + 0x0038). For
               more information, refer to the "Shared Memory" section of the Booting and Configuration appendix.

               Related Information
               Shared Memory on page 31-31


      Functional Description of the Reset Manager
               The reset manager generates reset signals to modules in the HPS and to the FPGA fabric. The following
               actions generate reset signals:
               • Software writing a 1 to the swcoldrstreq or swwarmrstreq bits in the ctrl register. Writing either bit
                 causes the reset controller to perform a reset sequence.
               • Software writing to the mpumodrst, permodrst, per2modrst, brgmodrst, or miscmodrst module reset
                 control registers.
               • Asserting reset request signals triggers the reset controller. All external reset requests cause the reset
                 controller to perform a reset sequence.
               Multiple reset requests can be driven to the reset manager at the same time. Cold reset requests take
               priority over warm and debug reset requests. Higher priority reset requests preempt lower priority reset
               requests. There is no priority difference among reset requests within the same domain.



Altera Corporation                                                                                             Reset Manager

                                                                                                             Send Feedback
<!-- p.4-11 (pdf 147) -->
cv_5v4
2020.02.28                                                                                        Reset Sequencing       4-11

                If a cold reset request is issued while another cold reset is already underway, the reset manager extends the
                reset period for all the module reset outputs until all cold reset requests are removed. If a cold reset request
                is issued while the reset manager is removing other modules out of the reset state, the reset manager
                returns those modules back to the reset state.
                If a warm reset request is issued while another warm reset is already underway, the first warm reset
                completes before the second warm reset begins. If the second warm reset request is removed before the
                first warm reset completes, the warm first reset is extended to meet the timing requirements of the second
                warm reset request.
                The nPOR pin can be used to extend the cold reset beyond what the POR voltage monitor automatically
                provides. The use of the nPOR pin is optional and can be tied high when it is not required.

                Related Information
                Cyclone V Device Datasheet
                For information about the required duration of reset request signal assertion, refer to the Cyclone V
                Device Datasheet.

      Reset Sequencing
                The reset controller sequences resets without software assistance. Module reset signals are asserted
                asynchronously and synchronously. The reset manager deasserts the module reset signals synchronous to
                the osc1_clk clock. Module reset signals are deasserted in groups in a fixed sequence. All module reset
                signals in a group are deasserted at the same time.
                The reset manager sends a safe mode request to the clock manager to put the clock manager in safe mode,
                which creates a fixed and known relationship between the osc1_clk clock and all other clocks generated
                by the clock manager.
                After the reset manager releases the MPU subsystem from reset, CPU1 is left in reset and CPU0 begins
                executing code from the reset vector address. Software is responsible for deasserting CPU1 and other
                resets, as shown in the MPU Group and Generated Module Resets table. Software deasserts resets by
                writing the mpumodrst, permodrst, per2modrst, brgmodrst, and miscmodrst module-reset control
                registers.
                Software can also bypass the reset controller and generate reset signals directly through the module-reset
                control registers. In this case, software is responsible for asserting module reset signals, driving them for
                the appropriate duration, and deasserting them in the correct order. The clock manager is not typically in
                safe mode during this time, so software is responsible for knowing the relationship between the clocks
                generated by the clock manager. Software must not assert a module reset signal that would prevent
                software from deasserting the module reset signal. For example, software should not assert the module
                reset to the processor executing the software.

      Table 4-10: Minimum Pulse Width

                               Reset Type                                                      Value

             Warm Reset                                             6 osc1_clk cycles

             Cold Reset                                             6 osc1_clk cycles



 Reset Manager                                                                                                 Altera Corporation

         Send Feedback
<!-- p.4-12 (pdf 148) -->
                                                                                                                                          cv_5v4
    4-12        Reset Sequencing                                                                                                       2020.02.28

      Figure 4-3: Cold Reset Timing Diagram


            nPOR pin (1)     (2)


      clk_mgr_cold_rst_n

                l3_rst_n

           miscmod_rst_n
               dbg_rst_n

            mpu_clkoff[0]
           mpu_rst_n[0]
          mpu_wd_rst_n
         mpu_scu_rst_n
       mpu_periph_rst_n
           mpu_l2_rst_n
                                                                                                                                            Software
        peripheral resets                                                                                                                  brings out
                                                                                                                                             of reset

                                                32             96                     100                            200         32   32

       (1) Cold reset can be initiated from several other sources: FPGA CB, FPGA fabric, modules in the HPS, and reset pins.
       (2) This dependency applies to all the reset signals.




Altera Corporation                                                                                                               Reset Manager

                                                                                                                               Send Feedback
<!-- p.4-13 (pdf 149) -->
cv_5v4
2020.02.28                                                                                                      Cold Reset Assertion Sequence                   4-13

      Figure 4-4: Warm Reset Timing Diagram


                         nRST pin (1)
             h2f_pending_rst_req_n(2)
                    (and other wait
               request handshakes)

               f2h_pending_rst_ack_n

                      safe_mode_req

               cm_rm_safe_mode_ack


                              l3_rst_n

                       miscmod_rst_n

                         mpu_clkoff[0]
                       mpu_rst_n[0]
                      mpu_wd_rst_n
                      mpu_scu_rst_n
                    mpu_periph_rst_n
                       mpu_l2_rst_n
                                                                                                                                                             Software
                     peripheral resets                                                                                                                      brings out
                                                                                                                                                              of reset

                                                      8            nRST Pin Count (3)                     256 (3)        100           200          32    32
               (1) Cold reset can be initiated from several other sources: FPGA CB, FPGA fabric, modules in the HPS, and reset pins.
               (2) When the nRSTpin count is zero, the 256 cycle stretch count is skipped and the start of the deassertion sequence is determined by the safe mode
                  acknowledge signal or the user releasing the warm reset button, whichever occurs later.


               The cold and warm reset sequences consist of different reset assertion sequences and the same deassertion
               sequence. The following sections describe the sequences.
               Note: Cold and warm reset affect only the cpu0, and by default cpu1 is held in reset until the software
                     running in the cpu0 releases it.

               Related Information
               • Module Reset Signals on page 4-5
               • Clock Manager on page 3-1
                 For more information about safe mode, refer to the Clock Manager chapter.

      Cold Reset Assertion Sequence
               The following list describes the assertion steps for cold reset shown in the Cold Reset timing diagram:
               1. Assert module resets
               2. Wait for 32 cycles. Deassert clock manager cold reset.
               3. Wait for 96 cycles (so clocks can stabilize).
               4. Proceed to the “Cold and Warm Reset Deassertion Sequence” section using the following link.

 Reset Manager                                                                                                                                    Altera Corporation

         Send Feedback
<!-- p.4-14 (pdf 150) -->
                                                                                                                       cv_5v4
    4-14       Warm Reset Assertion Sequence                                                                        2020.02.28

               Related Information
               Cold and Warm Reset Deassertion Sequence on page 4-14

      Warm Reset Assertion Sequence
               The following list describes the assertion steps for warm reset shown in the Warm Reset Timing Diagram:
               1. Optionally, handshake with the embedded trace router (ETR) and wait for acknowledge.
               2. Optionally, handshake with the FPGA fabric and wait for acknowledge.
               3. Optionally, handshake with the SDRAM controller, scan manager, and FPGA manager, and wait for
                  acknowledges.
               4. Assert module resets (except the MPU watchdog timer resets when the MPU watchdog timers are the
                  only request sources).
               5. Wait for 8 cycles and send a safe mode request to the clock manager.
               6. Wait for the greater of the nRST pin count + 256 stretch count, or the warm reset counter, or the clock
                  manager safe mode acknowledge, then deassert all handshakes except warm reset ETR handshake
                  (which is deasserted by software).
               7. Proceed to the “Cold and Warm Reset Deassertion Sequence” section using the following link.
               Note: The nRST is a bidirectional signal that is driven out when a warm reset is generated in the chip.
               Related Information
               Cold and Warm Reset Deassertion Sequence on page 4-14

      Cold and Warm Reset Deassertion Sequence
               The following list describes the deassertion steps for both cold and warm reset shown in the Cold Reset
               Timing Diagram and Warm Reset Timing Diagram:
               1. Deassert L3 reset.
               2. Wait for 100 cycles. Deassert resets for miscellaneous-type and debug (cold only) modules.
               3. Wait for 200 cycles. Assert mpu_clkoff for CPU0 and CPU1.
               4. Wait for 32 cycles. Deassert resets for MPU modules.
               5. Wait for 32 cycles. Deassert mpu_clkoff for CPU0 and CPU1.
               6. Peripherals remain held in reset until software brings them out of reset.




Altera Corporation                                                                                           Reset Manager

                                                                                                           Send Feedback
<!-- p.4-15 (pdf 151) -->
cv_5v4
2020.02.28                                                                                            Reset Pins     4-15

      Reset Pins
      Figure 4-5: Reset Pins


                                                                  SoC Device
                                                   HPS
                                    nTRST
                                      TMS                                        Arm DAP
                                      TCK


                                    nPOR
                                     nRST                                      Reset Manager




              The test reset (nTRST), test mode select (TMS), and test clock (TCK) pins are associated with the TAP reset
              domain and are used to reset the TAP controller in the DAP. These pins are not connected to the reset
              manager.
              The nPOR and nRST pins are used to request cold and warm resets respectively. The nRST pin is an open
              drain output as well. A warm reset drives the nRST pin low. The amount of time the reset manager pulls
              nRST low is controlled by the nRST pin count field (nrstcnt) of the reset cycles count register (counts).
              This technique can be used to reset external devices (such as external memories) connected to the HPS.

      Reset Effects
              The following list describes how reset affects HPS logic:
              •   The TAP reset domain ignores warm reset.
              •   The debug reset domain ignores warm reset.
              •   System reset domain cold resets ignore warm reset.
              •   Each module defines reset behavior individually.

      Altering Warm Reset System Response
              Registers in the clock manager, system manager, and reset manager control how warm reset affects the
              HPS. You can control the impact of a warm reset on the clocks and I/O elements.
              Intel strongly recommends using provided libraries to configure and control this functionality.
              The default warm reset behavior takes all clocks and I/O elements through a cold reset response. As your
              software becomes more stable or for debug purposes, you can alter the system response to a warm reset.
              The following suggestions provide ways to alter the system response to a warm reset. None of the register
              bits that control these items are affected by warm reset.

 Reset Manager                                                                                             Altera Corporation

         Send Feedback
<!-- p.4-16 (pdf 152) -->
                                                                                                                       cv_5v4
    4-16       Reset Handshaking                                                                                    2020.02.28

               • Boot from on-chip RAM—enables warm boot from on-chip RAM instead of the boot ROM. When
                 enabled, the boot ROM code validates the RAM code and jumps to it, making no changes to clocks or
                 any other system settings prior to executing user code from on-chip RAM.
               • Disable safe mode on warm reset—allows software to transition through a warm reset without affecting
                 the clocks. Because the boot ROM code indirectly configures the clock settings after warm reset, Intel
                 recommends that safe mode should only be disabled when the HPS is not booting from a flash device.
               • Disable safe mode on warm reset for the debug clocks—keeps the debug clocks from being affected by
                 the assertion of safe mode request on a warm reset. This technique allows fast debug clocks, such as
                 trace, to continue running through a warm reset. When enabled, the clock manager configures the
                 debug clocks to their safe frequencies to respond to a safe mode request from the reset manager on a
                 warm reset. Disable safe mode on warm reset for the debug clocks only when you are running the
                 debug clocks off the main PLL VCO and you are certain the main PLL cannot be impacted by the event
                 which caused the warm reset.
               • Use the osc1_clk clock for debug control—keeps the debug base clock (main PLL C2 output) always
                 bypassed to the osc1_clk external clock, independent of other clock manager settings. When
                 implemented, disabling safe mode on warm reset for the debug clocks has no effect.

               Related Information
               Clock Manager on page 3-1
               For more information about safe mode, refer to the Clock Manager chapter.

      Reset Handshaking
               The reset manager participates in several reset handshaking protocols to ensure other modules are safely
               reset.
               Before issuing a warm reset, the reset manager performs a handshake with several modules to allow them
               to prepare for a warm reset. The handshake logic ensures the following conditions:
               •     Optionally the ETR master has no pending master transactions to the L3 interconnect
               •     Optionally preserve SDRAM contents during warm reset by issuing self-refresh mode request
               •     FPGA manager stops generating configuration clock
               •     Scan manager stops generating JTAG and I/O configuration clocks
               •     Warns the FPGA fabric of the forthcoming warm reset
               Similarly, the handshake logic associated with ETR also occurs during the debug reset to ensure that the
               ETR master has no pending master transactions to the L3 interconnect before the debug reset is issued.
               This action ensures that when ETR undergoes a debug reset, the reset has no adverse effects on the system
               domain portion of the ETR.


      Reset Manager Address Map and Register Definitions
               The address map and register definitions for the HPS-FPGA bridge consist of the following regions:
               • Reset Manager Module

      Reset Manager Module Address Map
               Registers in the Reset Manager module
               Base Address: 0xFFD05000


Altera Corporation                                                                                          Reset Manager

                                                                                                          Send Feedback
<!-- p.4-17 (pdf 153) -->
cv_5v4
2020.02.28                                                                                                     stat      4-17

             Reset Manager Module

                      Register             Offset     Width Acces       Reset Value                  Description
                                                              s
             stat on page 4-17              0x0         32      RW          0x0        Status Register
             ctrl on page 4-19              0x4         32      RW      0x100000       Control Register
             counts on page 4-23            0x8         32      RW       0x80080       Reset Cycles Count Register
             mpumodrst on page 4-           0x10        32      RW          0x2        MPU Module Reset Register
             24

             permodrst on page 4-           0x14        32      RW     0x3FFFFFFF      Peripheral Module Reset Register
             25

             per2modrst on page 4-          0x18        32      RW         0xFF        Peripheral 2 Module Reset
             27                                                                        Register
             brgmodrst on page 4-           0x1C        32      RW          0x7        Bridge Module Reset Register
             29

             miscmodrst on page 4-          0x20        32      RW          0x0        Miscellaneous Module Reset
             29                                                                        Register
             tstscratch on page 4-31        0x54        32      RW          0x0        Test Scratch Register


      stat
                The STAT register contains bits that indicate the reset source or a timeout event. For reset sources, a field is
                1 if its associated reset requester caused the reset. For timeout events, a field is 1 if its associated timeout
                occured as part of a hardware sequenced warm/debug reset. Software clears bits by writing them with a
                value of 1. Writes to bits with a value of 0 are ignored. After a cold reset is complete, all bits are reset to
                their reset value except for the bit(s) that indicate the source of the cold reset. If multiple cold reset
                requests overlap with each other, the source de-asserts the request last will be logged. The other reset
                request source(s) de-assert the request in the same cycle will also be logged, the rest of the fields are reset
                to default value of 0. After a warm reset is complete, the bit(s) that indicate the source of the warm reset
                are set to 1. A warm reset doesn't clear any of the bits in the STAT register; these bits must be cleared by
                software writing the STAT register. During the boot process, the Boot ROM copies the STAT register value
                into memory before clearing it. After booting, you can read the value of the reset status register at memory
                address (r0 + 0x0038).


                       Module Instance                               Base Address                        Register Address
             rstmgr                                  0xFFD05000                                   0xFFD05000


                Offset: 0x0
                Access: RW
                Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                           software or hardware. Any area of the memory map that is not explicitly defined as a register
                           space or accessible memory is considered reserved.



 Reset Manager                                                                                                 Altera Corporation

         Send Feedback
<!-- p.4-18 (pdf 154) -->
                                                                                                                                   cv_5v4
    4-18          stat                                                                                                          2020.02.28

                                                                Bit Fields

           31            30   29      28    27    26     25    24       23      22      21    20    19    18          17         16

                 Reserved            etrst fpgah scanh fpgam sdrse              Reserved           cdbgr fpgad             Reserved
                                     allti stime stime grhst lfref                                 eqrst bgrst
                                     meout out    out imeou timeo
                                                                                                     RW    RW
                                                         t     ut
                                       RW    RW    RW                                               0x0   0x0
                                      0x0   0x0   0x0    RW    RW
                                                        0x0   0x0

           15            14   13      12    11    10     9      8        7      6       5     4      3     2          1          0

      l4wd1rst       l4wd0 mpuwd mpuwd Reser swwar fpgaw nrstp               Reserved        swcol confi fpgac nporp          porvoltr
                      rst   1rst 0rst   ved   mrst armrs inrst                                drst gioco oldrs inrst             st
        RW 0x0
                                                      t                                            ldrst    t
                       RW     RW   RW           RW         RW                                   RW               RW            RW 0x0
                      0x0    0x0  0x0          0x0   RW   0x0                                  0x0   RW    RW   0x0
                                                    0x0                                             0x0   0x0



           stat Fields

           Bit                     Name                                  Description                           Access          Reset
           28        etrstalltimeout              A 1 indicates that Reset Manager's request to the ETR          RW             0x0
                                                  (Embedded Trace Router) to stall its AXI master port
                                                  before starting a hardware sequenced warm reset
                                                  timed-out and the Reset Manager had to proceed with
                                                  the warm reset anyway.

           27        fpgahstimeout                A 1 indicates that Reset Manager's handshake request           RW             0x0
                                                  to FPGA before starting a hardware sequenced warm
                                                  reset timed-out and the Reset Manager had to
                                                  proceed with the warm reset anyway.

           26        scanhstimeout                A 1 indicates that Reset Manager's request to the              RW             0x0
                                                  SCAN manager to stop driving JTAG clock to FPGA
                                                  CB before starting a hardware sequenced warm reset
                                                  timed-out and the Reset Manager had to proceed with
                                                  the warm reset anyway.

           25        fpgamgrhstimeout             A 1 indicates that Reset Manager's request to the              RW             0x0
                                                  FPGA manager to stop driving configuration clock to
                                                  FPGA CB before starting a hardware sequenced
                                                  warm reset timed-out and the Reset Manager had to
                                                  proceed with the warm reset anyway.

           24        sdrselfreftimeout            A 1 indicates that Reset Manager's request to the              RW             0x0
                                                  SDRAM Controller Subsystem to put the SDRAM
                                                  devices into self-refresh mode before starting a
                                                  hardware sequenced warm reset timed-out and the
                                                  Reset Manager had to proceed with the warm reset
                                                  anyway.

           19        cdbgreqrst                   DAP triggered debug reset                                      RW             0x0




Altera Corporation                                                                                                     Reset Manager

                                                                                                                  Send Feedback
<!-- p.4-19 (pdf 155) -->
cv_5v4
2020.02.28                                                                                                        ctrl     4-19

             Bit                 Name                                    Description                          Access     Reset
             18       fpgadbgrst                   FPGA triggered debug reset (f2h_dbg_rst_req_n = 1)           RW         0x0

             15       l4wd1rst                     L4 Watchdog 1 triggered a hardware sequenced warm            RW         0x0
                                                   reset

             14       l4wd0rst                     L4 Watchdog 0 triggered a hardware sequenced warm            RW         0x0
                                                   reset

             13       mpuwd1rst                    MPU Watchdog 1 triggered a hardware sequenced                RW         0x0
                                                   warm reset

             12       mpuwd0rst                    MPU Watchdog 0 triggered a hardware sequenced                RW         0x0
                                                   warm reset

             10       swwarmrst                    Software wrote CTRL.SWWARMRSTREQ to 1 and                    RW         0x0
                                                   triggered a hardware sequenced warm reset

             9        fpgawarmrst                  FPGA core triggered a hardware sequenced warm                RW         0x0
                                                   reset (f2h_warm_rst_req_n = 1)

             8        nrstpinrst                   nRST pin triggered a hardware sequenced warm reset           RW         0x0

             4        swcoldrst                    Software wrote CTRL.SWCOLDRSTREQ to 1 and                    RW         0x0
                                                   triggered a cold reset

             3        configiocoldrst              FPGA entered CONFIG_IO mode and a triggered a                RW         0x0
                                                   cold reset

             2        fpgacoldrst                  FPGA core triggered a cold reset (f2h_cold_rst_req_n         RW         0x0
                                                   = 1)

             1        nporpinrst                   nPOR pin triggered a cold reset (por_pin_req = 1)            RW         0x0

             0        porvoltrst                   Built-in POR voltage detector triggered a cold reset         RW         0x0
                                                   (por_voltage_req = 1)


      ctrl
                   The CTRL register is used by software to control reset behavior.It includes fields for software to initiate the
                   cold and warm reset, enable hardware handshake with other modules before warm reset, and perform
                   software handshake. The software handshake sequence must match the hardware sequence. Software
                   mustde-assert the handshake request after asserting warm reset and before de-assert the warm reset. Fields
                   are only reset by a cold reset.


                        Module Instance                        Base Address                         Register Address
             rstmgr                                     0xFFD05000                     0xFFD05004




 Reset Manager                                                                                                   Altera Corporation

         Send Feedback
<!-- p.4-20 (pdf 156) -->
                                                                                                                                       cv_5v4
    4-20         ctrl                                                                                                               2020.02.28

                 Offset: 0x4
                 Access: RW
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.

                                                                     Bit Fields

           31           30     29      28       27   26      25     24       23     22      21    20    19        18         17      16

                                     Reserved                              etrst etrst etrst etrst Reser fpgah fpgah              fpgahsen
                                                                           allwa allac allre allen ved    sack sreq
                                                                                                                                   RW 0x0
                                                                           rmrst    k     q
                                                                                               RW           RO   RW
                                                                             RW    RO    RW   0x1          0x0  0x0
                                                                            0x0   0x0   0x0

           15           14     13      12       11   10      9      8         7     6        5     4     3        2          1       0

      Reserved       scanm scanm scanm Reser fpgam fpgam fpgam Reser sdrse sdrse sdrse                  Reserved         swwar    swcoldr-
                     grhsa grhsr grhse ved grhsa grhsr grhse ved lfreq lfref lfref                                       mrstr     streq
                       ck    eq    n           ck    eq    n          ack   req    en                                      eq
                                                                                                                                   RW 0x0
                         RO    RW      RW             RO     RW     RW              RO       RW    RW                      RW
                        0x0   0x0     0x0            0x0    0x0    0x0             0x0      0x0   0x0                     0x0



           ctrl Fields

           Bit                      Name                                      Description                              Access      Reset
           23        etrstallwarmrst                 If a warm reset occurs and ETRSTALLEN is 1,                        RW          0x0
                                                     hardware sets this bit to 1 to indicate that the stall of
                                                     the ETR AXI master is pending. Hardware leaves the
                                                     ETR stalled until software clears this field by writing it
                                                     with 1. Software must only clear this field when it is
                                                     ready to have the ETR AXI master start making AXI
                                                     requests to write trace data.

           22        etrstallack                     This is the acknowlege for a ETR AXI master stall                  RO          0x0
                                                     initiated by the ETRSTALLREQ field. A 1 indicates
                                                     that the ETR has stalled its AXI master

           21        etrstallreq                     Software writes this field 1 to request to the ETR that            RW          0x0
                                                     it stalls its AXI master to the L3 Interconnect.
                                                     Software waits for the ETRSTALLACK to be 1 and
                                                     then writes this field to 0. Note that it is possible for
                                                     the ETR to never assert ETRSTALLACK so software
                                                     should timeout if ETRSTALLACK is never asserted.




Altera Corporation                                                                                                            Reset Manager

                                                                                                                          Send Feedback
<!-- p.4-21 (pdf 157) -->
cv_5v4
2020.02.28                                                                                          ctrl     4-21

             Bit              Name                         Description                           Access    Reset
             20    etrstallen        This field controls whether the ETR is requested to          RW        0x1
                                     idle its AXI master interface (i.e. finish outstanding
                                     transactions and not initiate any more) to the L3
                                     Interconnect before a warm or debug reset. If set to 1,
                                     the Reset Manager makes a request to the ETR to stall
                                     its AXI master and waits for it to finish any
                                     outstanding AXI transactions before a warm reset of
                                     the L3 Interconnect or a debug reset of the ETR. This
                                     stalling is required because the debug logic (including
                                     the ETR) is reset on a debug reset and the ETR AXI
                                     master is connected to the L3 Interconnect which is
                                     reset on a warm reset and these resets can happen
                                     independently.

             18    fpgahsack         This is the acknowlege (high active) that the FPGA           RO        0x0
                                     handshake acknowledge has been received by Reset
                                     Manager.

             17    fpgahsreq         Software writes this field 1 to initiate handshake           RW        0x0
                                     request to FPGA . Software waits for the
                                     FPGAHSACK to be active and then writes this field to
                                     0. Note that it is possible for the FPGA to never assert
                                     FPGAHSACK so software should timeout in this case.

             16    fpgahsen          This field controls whether to perform handshake             RW        0x0
                                     with FPGA before asserting warm reset. If set to 1, the
                                     Reset Manager makes a request to the FPGAbefore
                                     asserting warm reset signals. However if FPGA is
                                     already in warm reset state, the handshake is not
                                     performed. If set to 0, the handshake is not performed

             14    scanmgrhsack      This is the acknowlege (high active) that the SCAN           RO        0x0
                                     manager has successfully idled its output clocks.

             13    scanmgrhsreq      Software writes this field 1 to request to the SCAN          RW        0x0
                                     manager to idle its output clocks. Software waits for
                                     the SCANMGRHSACK to be 1 and then writes this
                                     field to 0. Note that it is possible for the Scan Manager
                                     to never assert SCANMGRHSACK (e.g. its input
                                     clock is disabled) so software should timeout in this
                                     case.




 Reset Manager                                                                                     Altera Corporation

         Send Feedback
<!-- p.4-22 (pdf 158) -->
                                                                                                                cv_5v4
    4-22         ctrl                                                                                        2020.02.28

           Bit               Name                          Description                           Access     Reset
           12        scanmgrhsen     Enables a handshake between the Reset Manager and            RW         0x0
                                     Scan Manager before a warm reset. The handshake is
                                     used to warn the Scan Manager that a warm reset it
                                     coming so it can prepare for it. When the Scan
                                     Manager receives a warm reset handshake, the Scan
                                     Manager drives its output clocks to a quiescent state
                                     to avoid glitches. If set to 1, the Reset Manager makes
                                     a request to the Scan Managerbefore asserting warm
                                     reset signals. However if the Scan Manager is already
                                     in warm reset, the handshake is skipped. If set to 0,
                                     the handshake is skipped.

           10        fpgamgrhsack    This is the acknowlege (high active) that the FPGA           RO         0x0
                                     manager has successfully idled its output clock.

           9         fpgamgrhsreq    Software writes this field 1 to request to the FPGA          RW         0x0
                                     Manager to idle its output clock. Software waits for
                                     the FPGAMGRHSACK to be 1 and then writes this
                                     field to 0. Note that it is possible for the FPGA
                                     Manager to never assert FPGAMGRHSACK so
                                     software should timeout in this case.

           8         fpgamgrhsen     Enables a handshake between the Reset Manager and            RW         0x0
                                     FPGA Manager before a warm reset. The handshake
                                     is used to warn the FPGA Manager that a warm reset
                                     it coming so it can prepare for it. When the FPGA
                                     Manager receives a warm reset handshake, the FPGA
                                     Manager drives its output clock to a quiescent state to
                                     avoid glitches. If set to 1, the Manager makes a
                                     request to the FPGA Managerbefore asserting warm
                                     reset signals. However if the FPGA Manager is
                                     already in warm reset, the handshake is skipped. If set
                                     to 0, the handshake is skipped.

           6         sdrselfreqack   This is the acknowlege for a SDRAM self-refresh              RO         0x0
                                     mode request initiated by the SDRSELFREFREQ
                                     field. A 1 indicates that the SDRAM Controller
                                     Subsystem has put the SDRAM devices into self-
                                     refresh mode.

           5         sdrselfrefreq   Software writes this field 1 to request to the SDRAM         RW         0x0
                                     Controller Subsystem that it puts the SDRAM devices
                                     into self-refresh mode. This is done to preserve
                                     SDRAM contents across a software warm reset.
                                     Software waits for the SDRSELFREFACK to be 1 and
                                     then writes this field to 0. Note that it is possible for
                                     the SDRAM Controller Subsystem to never assert
                                     SDRSELFREFACK so software should timeout if
                                     SDRSELFREFACK is never asserted.




Altera Corporation                                                                                     Reset Manager

                                                                                                    Send Feedback
<!-- p.4-23 (pdf 159) -->
cv_5v4
2020.02.28                                                                                                                counts      4-23

             Bit                      Name                                     Description                                Access     Reset
             4        sdrselfrefen                     This field controls whether the contents of SDRAM                   RW         0x0
                                                       devices survive a hardware sequenced warm reset. If
                                                       set to 1, the Reset Manager makes a request to the
                                                       SDRAM Controller Subsystem to put the SDRAM
                                                       devices into self-refresh mode before asserting warm
                                                       reset signals. However, if SDRAM is already in warm
                                                       reset, Handshake with SDRAM is not performed.

             1        swwarmrstreq                     This is a one-shot bit written by software to 1 to                  RW         0x0
                                                       trigger a hardware sequenced warm reset. It always
                                                       reads the value 0.

             0        swcoldrstreq                     This is a one-shot bit written by software to 1 to                  RW         0x0
                                                       trigger a cold reset. It always reads the value 0.


      counts
                   The COUNTS register is used by software to control reset behavior.It includes fields for software to control
                   the behavior of the warm reset and nRST pin. Fields are only reset by a cold reset.


                        Module Instance                            Base Address                             Register Address
             rstmgr                                         0xFFD05000                       0xFFD05008


                   Offset: 0x8
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                      Bit Fields

             31        30        29      28       27   26     25     24       23     22       21     20      19      18         17     16

                     Reserved                                                             nrstcnt
                                                                                          RW 0x800

             15        14        13      12       11   10      9      8        7     6        5      4        3      2          1      0

                                        nrstcnt                                                      warmrstcycles
                                       RW 0x800                                                           RW 0x80




 Reset Manager                                                                                                              Altera Corporation

         Send Feedback
<!-- p.4-24 (pdf 160) -->
                                                                                                                                  cv_5v4
    4-24          mpumodrst                                                                                                    2020.02.28

            counts Fields

            Bit                     Name                                 Description                              Access      Reset
           27:8      nrstcnt                     The Reset Manager pulls down the nRST pin on a                    RW         0x800
                                                 cold or warm reset for the number of cycles specified
                                                 in this register. A value of 0x0 prevents the Reset
                                                 Manager from pulling down the nRST pin.

           7:0       warmrstcycles               On a warm reset, the Reset Manager releases the reset             RW         0x80
                                                 to the Clock Manager, and then waits for the number
                                                 of cycles specified in this register before releasing the
                                                 rest of the hardware controlled resets. Value must be
                                                 greater than 16.


      mpumodrst
                  The MPUMODRST register is used by software to trigger module resets (individual module reset signals).
                  Software explicitly asserts and de-asserts module reset signals by writing bits in the appropriate *MODRST
                  register. It is up to software to ensure module reset signals are asserted for the appropriate length of time
                  and are de-asserted in the correct order. It is also up to software to not assert a module reset signal that
                  would prevent software from de-asserting the module reset signal. For example, software should not assert
                  the module reset to the CPU executing the software. Software writes a bit to 1 to assert the module reset
                  signal and to 0 to de-assert the module reset signal. All fields except CPU1 are only reset by a cold reset.
                  The CPU1 field is reset by a cold or warm reset.


                       Module Instance                                Base Address                        Register Address
            rstmgr                                      0xFFD05000                                 0xFFD05010


                  Offset: 0x10
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                Bit Fields

            31        30       29      28   27    26      25    24      23     22      21   20     19        18         17      16

                                                                Reserved

            15        14       13      12   11    10      9     8        7     6       5     4      3         2         1       0

                                             Reserved                                       l2    scupe      wds     cpu1      cpu0
                                                                                                    r
                                                                                             RW               RW      RW      RW 0x0
                                                                                            0x0     RW       0x0     0x1
                                                                                                   0x0




Altera Corporation                                                                                                       Reset Manager

                                                                                                                     Send Feedback
<!-- p.4-25 (pdf 161) -->
cv_5v4
2020.02.28                                                                                                    permodrst      4-25

             mpumodrst Fields

             Bit                Name                                    Description                             Access     Reset
             4        l2                          Resets L2 cache controller                                      RW        0x0

             3        scuper                      Resets SCU and peripherals. Peripherals consist of the          RW        0x0
                                                  interrupt controller, global timer, both per-CPU
                                                  private timers, and both per-CPU watchdogs (except
                                                  for the Watchdog Reset Status registers).

             2        wds                         Resets both per-CPU Watchdog Reset Status registers             RW        0x0
                                                  in MPU.

             1        cpu1                        Resets Cortex-A9 CPU1 in MPU. It is reset to 1 on a             RW        0x1
                                                  cold or warm reset. This holds CPU1 in reset until
                                                  software is ready to release CPU1 from reset by
                                                  writing 0 to this field. On single-core devices, writes
                                                  to this field are ignored.On dual-core devices, writes
                                                  to this field trigger the same sequence as writes to the
                                                  CPU0 field (except the sequence is performed on
                                                  CPU1).

             0        cpu0                        Resets Cortex-A9 CPU0 in MPU. When software                     RW        0x0
                                                  changes this field from 0 to 1, it triggers the following
                                                  sequence: 1. CPU0 reset is asserted. cpu0 clkoff is de-
                                                  asserted 2. after 32 osc1_clk cycles, cpu0 clkoff is
                                                  asserted. When software changes this field from 1 to
                                                  0, it triggers the following sequence: 1.CPU0 reset is
                                                  de-asserted. 2. after 32 cycles, cpu0 clkoff is de-
                                                  asserted. Software needs to wait for at least 64 osc1_
                                                  clk cycles between each change of this field to keep
                                                  the proper reset/clkoff sequence.


      permodrst
                   The PERMODRST register is used by software to trigger module resets (individual module reset signals).
                   Software explicitly asserts and de-asserts module reset signals by writing bits in the appropriate *MODRST
                   register. It is up to software to ensure module reset signals are asserted for the appropriate length of time
                   and are de-asserted in the correct order. It is also up to software to not assert a module reset signal that
                   would prevent software from de-asserting the module reset signal. For example, software should not assert
                   the module reset to the CPU executing the software. Software writes a bit to 1 to assert the module reset
                   signal and to 0 to de-assert the module reset signal. All fields are reset by a warm or cold reset. The reset
                   value of all fields is 1. This holds the corresponding module in reset until software is ready to release the
                   module from reset by writing 0 to its field.


                   Module Instance                    Base Address                             Register Address
             rstmgr                         0xFFD05000                         0xFFD05014




 Reset Manager                                                                                                     Altera Corporation

         Send Feedback
<!-- p.4-26 (pdf 162) -->
                                                                                                                                      cv_5v4
    4-26        permodrst                                                                                                          2020.02.28

                Offset: 0x14
                Access: RW
                Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                           software or hardware. Any area of the memory map that is not explicitly defined as a register
                           space or accessible memory is considered reserved.

                                                                   Bit Fields

        31       30      29      28     27    26     25      24          23      22      21     20     19     18         17         16

        Reserved        sdr     dma    gpio2 gpio1 gpio0   can1        can0     sdmmc spis1 spis0 spim1 spim0 uart1               uart0
                        RW       RW     RW     RW     RW      RW         RW      RW      RW     RW     RW     RW       RW         RW 0x1
                        0x1     0x1    0x1    0x1    0x1     0x1        0x1     0x1     0x1    0x1    0x1    0x1      0x1

        15       14      13      12     11    10      9       8           7      6       5      4      3      2          1          0

       i2c3     i2c2    i2c1    i2c0   sptim sptim osc1t osc1t l4wd1 l4wd0              qspi   nand   usb1   usb0    emac1        emac0
                                        er1   er0  imer1 imer0
         RW       RW    RW       RW                              RW    RW                RW     RW     RW     RW       RW         RW 0x1
        0x1      0x1    0x1     0x1      RW    RW    RW    RW   0x1   0x1               0x1    0x1    0x1    0x1      0x1
                                        0x1   0x1   0x1   0x1



             permodrst Fields

        Bit                   Name                                        Description                              Access         Reset
        29      sdr                           Resets SDRAM Controller Subsystem affected by a                       RW             0x1
                                              warm or cold reset.

        28      dma                           Resets DMA controller                                                 RW             0x1

        27      gpio2                         Resets GPIO2                                                          RW             0x1

        26      gpio1                         Resets GPIO1                                                          RW             0x1

        25      gpio0                         Resets GPIO0                                                          RW             0x1

        24      can1                          Resets CAN1 controller. Writes to this field on devices               RW             0x1
                                              not containing CAN controllers will be ignored.

        23      can0                          Resets CAN0 controller. Writes to this field on devices               RW             0x1
                                              not containing CAN controllers will be ignored.

        22      sdmmc                         Resets SD/MMC controller                                              RW             0x1

        21      spis1                         Resets SPIS1 controller                                               RW             0x1

        20      spis0                         Resets SPIS0 controller                                               RW             0x1

        19      spim1                         Resets SPIM1 controller                                               RW             0x1

        18      spim0                         Resets SPIM0 controller                                               RW             0x1




Altera Corporation                                                                                                           Reset Manager

                                                                                                                      Send Feedback
<!-- p.4-27 (pdf 163) -->
cv_5v4
2020.02.28                                                                                          per2modrst       4-27

         Bit              Name                                       Description                        Access     Reset
         17    uart1                        Resets UART1                                                  RW         0x1

         16    uart0                        Resets UART0                                                  RW         0x1

         15    i2c3                         Resets I2C3 controller                                        RW         0x1

         14    i2c2                         Resets I2C2 controller                                        RW         0x1

         13    i2c1                         Resets I2C1 controller                                        RW         0x1

         12    i2c0                         Resets I2C0 controller                                        RW         0x1

         11    sptimer1                     Resets SP timer 1 connected to L4                             RW         0x1

         10    sptimer0                     Resets SP timer 0 connected to L4                             RW         0x1

         9     osc1timer1                   Resets OSC1 timer 1 connected to L4                           RW         0x1

         8     osc1timer0                   Resets OSC1 timer 0 connected to L4                           RW         0x1

         7     l4wd1                        Resets watchdog 1 connected to L4                             RW         0x1

         6     l4wd0                        Resets watchdog 0 connected to L4                             RW         0x1

         5     qspi                         Resets QSPI flash controller                                  RW         0x1

         4     nand                         Resets NAND flash controller                                  RW         0x1

         3     usb1                         Resets USB1                                                   RW         0x1

         2     usb0                         Resets USB0                                                   RW         0x1

         1     emac1                        Resets EMAC1                                                  RW         0x1

         0     emac0                        Resets EMAC0                                                  RW         0x1



      per2modrst
               The PER2MODRST register is used by software to trigger module resets (individual module reset signals).
               Software explicitly asserts and de-asserts module reset signals by writing bits in the appropriate *MODRST
               register. It is up to software to ensure module reset signals are asserted for the appropriate length of time
               and are de-asserted in the correct order. It is also up to software to not assert a module reset signal that
               would prevent software from de-asserting the module reset signal. For example, software should not assert
               the module reset to the CPU executing the software. Software writes a bit to 1 to assert the module reset
               signal and to 0 to de-assert the module reset signal. All fields are reset by a cold or warm reset. The reset
               value of all fields is 1. This holds the corresponding module in reset until software is ready to release the
               module from reset by writing 0 to its field.


 Reset Manager                                                                                             Altera Corporation

         Send Feedback
<!-- p.4-28 (pdf 164) -->
                                                                                                                                cv_5v4
    4-28         per2modrst                                                                                                  2020.02.28

                      Module Instance                                  Base Address                       Register Address
           rstmgr                                        0xFFD05000                                 0xFFD05018


                 Offset: 0x18
                 Access: RW
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.

                                                                 Bit Fields

           31         30      29      28       27   26     25    24      23     22      21    20    19     18         17      16

                                                                 Reserved

           15         14      13      12       11   10     9     8        7     6        5     4     3     2          1       0

                                    Reserved                           dmaif dmaif dmaif dmaif dmaif dmaif dmaif            dmaif0
                                                                         7     6     5     4     3     2     1
                                                                                                                            RW 0x1
                                                                         RW     RW       RW    RW    RW    RW       RW
                                                                        0x1    0x1      0x1   0x1   0x1   0x1      0x1



           per2modrst Fields

           Bit                     Name                                   Description                           Access      Reset
           7         dmaif7                         Resets DMA channel 7 interface adapter between               RW          0x1
                                                    FPGA Fabric and HPS DMA Controller

           6         dmaif6                         Resets DMA channel 6 interface adapter between               RW          0x1
                                                    FPGA Fabric and HPS DMA Controller

           5         dmaif5                         Resets DMA channel 5 interface adapter between               RW          0x1
                                                    FPGA Fabric and HPS DMA Controller

           4         dmaif4                         Resets DMA channel 4 interface adapter between               RW          0x1
                                                    FPGA Fabric and HPS DMA Controller

           3         dmaif3                         Resets DMA channel 3 interface adapter between               RW          0x1
                                                    FPGA Fabric and HPS DMA Controller

           2         dmaif2                         Resets DMA channel 2 interface adapter between               RW          0x1
                                                    FPGA Fabric and HPS DMA Controller

           1         dmaif1                         Resets DMA channel 1 interface adapter between               RW          0x1
                                                    FPGA Fabric and HPS DMA Controller

           0         dmaif0                         Resets DMA channel 0 interface adapter between               RW          0x1
                                                    FPGA Fabric and HPS DMA Controller




Altera Corporation                                                                                                     Reset Manager

                                                                                                                   Send Feedback
<!-- p.4-29 (pdf 165) -->
cv_5v4
2020.02.28                                                                                                   brgmodrst          4-29

      brgmodrst
                   The BRGMODRST register is used by software to trigger module resets (individual module reset signals).
                   Software explicitly asserts and de-asserts module reset signals by writing bits in the appropriate *MODRST
                   register. It is up to software to ensure module reset signals are asserted for the appropriate length of time
                   and are de-asserted in the correct order. It is also up to software to not assert a module reset signal that
                   would prevent software from de-asserting the module reset signal. For example, software should not assert
                   the module reset to the CPU executing the software. Software writes a bit to 1 to assert the module reset
                   signal and to 0 to de-assert the module reset signal. All fields are reset by a cold reset.All fields are also
                   reset by a warm reset if not masked by the corresponding BRGWARMMASK field. The reset value of all
                   fields is 1. This holds the corresponding module in reset until software is ready to release the module from
                   reset by writing 0 to its field.


                        Module Instance                        Base Address                           Register Address
             rstmgr                                     0xFFD05000                       0xFFD0501C


                   Offset: 0x1C
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30       29      28   27    26     25     24       23     22      21    20      19     18         17      16

                                                                 Reserved

             15        14       13      12   11    10     9      8         7     6        5    4        3     2          1       0

                                                    Reserved                                                fpga2 lwhps       hps2fpga
                                                                                                             hps 2fpga
                                                                                                                               RW 0x1
                                                                                                              RW       RW
                                                                                                             0x1      0x1



             brgmodrst Fields

             Bit                     Name                                  Description                             Access     Reset
             2        fpga2hps                    Resets FPGA2HPS Bridge                                            RW          0x1

             1        lwhps2fpga                  Resets LWHPS2FPGA Bridge                                          RW          0x1

             0        hps2fpga                    Resets HPS2FPGA Bridge                                            RW          0x1



      miscmodrst
                   The MISCMODRST register is used by software to trigger module resets (individual module reset signals).
                   Software explicitly asserts and de-asserts module reset signals by writing bits in the appropriate *MODRST
                   register. It is up to software to ensure module reset signals are asserted for the appropriate length of time

 Reset Manager                                                                                                       Altera Corporation

         Send Feedback
<!-- p.4-30 (pdf 166) -->
                                                                                                                              cv_5v4
    4-30         miscmodrst                                                                                                2020.02.28

                 and are de-asserted in the correct order. It is also up to software to not assert a module reset signal that
                 would prevent software from de-asserting the module reset signal. For example, software should not assert
                 the module reset to the CPU executing the software. Software writes a bit to 1 to assert the module reset
                 signal and to 0 to de-assert the module reset signal. All fields are only reset by a cold reset


                      Module Instance                                  Base Address                     Register Address
           rstmgr                                     0xFFD05000                                   0xFFD05020


                 Offset: 0x20
                 Access: RW
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.

                                                                 Bit Fields

           31         30      29      28   27    26     25       24      23     22      21   20    19    18         17      16

                                                            Reserved                                                     sdrcold
                                                                                                                          RW 0x0

           15         14      13      12   11    10     9        8        7     6       5     4     3     2         1       0

       tapcold       dbg   sysdb frzct scanm clkmg times nrstp s2fco           s2f    acpid fpgam sysmg sysmg ocram        rom
                              g  rlcol   gr  rcold tampc   in    ld                    map    gr  rcold    r
        RW 0x0        RW                                                        RW                              RW        RW 0x0
                                    d               old
                     0x0     RW          RW    RW          RW    RW            0x0      RW    RW    RW    RW   0x0
                            0x0    RW   0x0   0x0    RW   0x0   0x0                    0x0   0x0   0x0   0x0
                                  0x0               0x0



           miscmodrst Fields

           Bit                     Name                                   Description                         Access      Reset
           16        sdrcold                    Resets logic in SDRAM Controller Subsystem affected            RW          0x0
                                                only by a cold reset.

           15        tapcold                    Resets portion of DAP JTAG TAP controller no reset             RW          0x0
                                                by a debug probe reset (i.e. nTRST pin). Cold reset
                                                only.

           14        dbg                        Resets logic located only in the debug domain.                 RW          0x0

           13        sysdbg                     Resets logic that spans the system and debug                   RW          0x0
                                                domains.

           12        frzctrlcold                Resets Freeze Controller in System Manager (cold               RW          0x0
                                                reset only)

           11        scanmgr                    Resets Scan Manager                                            RW          0x0




Altera Corporation                                                                                                   Reset Manager

                                                                                                                 Send Feedback
<!-- p.4-31 (pdf 167) -->
cv_5v4
2020.02.28                                                                                                  tstscratch       4-31

             Bit                     Name                                 Description                            Access     Reset
             10      clkmgrcold                   Resets Clock Manager (cold reset only)                          RW         0x0

             9       timestampcold                Resets debug timestamp to 0 (cold reset only)                   RW         0x0

             8       nrstpin                      Pulls nRST pin low                                              RW         0x0

             7       s2fcold                      Resets logic in FPGA core that is only reset by a cold          RW         0x0
                                                  reset (ignores warm reset) (h2f_cold_rst_n = 1)

             6       s2f                          Resets logic in FPGA core that doesn't differentiate            RW         0x0
                                                  between HPS cold and warm resets (h2f_rst_n = 1)

             5       acpidmap                     Resets ACP ID Mapper                                            RW         0x0

             4       fpgamgr                      Resets FPGA Manager                                             RW         0x0

             3       sysmgrcold                   Resets logic in System Manager that is only reset by a          RW         0x0
                                                  cold reset (ignores warm reset)

             2       sysmgr                       Resets logic in System Manager that doesn't differen‐           RW         0x0
                                                  tiate between cold and warm resets

             1       ocram                        Resets On-chip RAM                                              RW         0x0

             0       rom                          Resets Boot ROM                                                 RW         0x0



      tstscratch
                   The TSTSCRATCH register is used by software as a scratch register to write and read without effecting the
                   reset manager function.


                        Module Instance                                Base Address                        Register Address
             rstmgr                                    0xFFD05000                                  0xFFD05054


                   Offset: 0x54
                   Access: RW

                                                                 Bit Fields

             31        30       29      28   27   26     25     24       23     22      21   20    19       18         17     16

                                                                 field0
                                                                 RW 0x0

             15        14       13      12   11   10      9      8        7     6       5    4     3        2          1      0

                                                                 field0
                                                                 RW 0x0


 Reset Manager                                                                                                     Altera Corporation

         Send Feedback
<!-- p.4-32 (pdf 168) -->
                                                                                                               cv_5v4
    4-32          tstscratch                                                                                2020.02.28

            tstscratch Fields

            Bit                Name                        Description                          Access     Reset
           31:0      field0           This field can be read and written as a test scratch       RW         0x0
                                      register without affecting the reset manager function.
                                      Note that this register is not affected by a warm reset
                                      and can be used for storing pieces of information that
                                      must survive a warm reset.




Altera Corporation                                                                                    Reset Manager

                                                                                                   Send Feedback
