<!-- source: cv_5v4.pdf | pdf pages 3422-3438 | printed pages 28-1 to 28-17 | revision 5v4 (2020.02.28, Quartus Prime 20.1) -->
<!-- cite as: chapter file + printed page, never the PDF page -->

# 28. Instantiating the HPS Component

<!-- no printed page (pdf 3422) -->
        2020.02.28
                                                                        Instantiating the HPS Component
                                                                                                                                                                         28
       cv_5v4                       Subscribe                 Send Feedback


                You instantiate the hard processor system (HPS) component in Platform Designer (Standard). The HPS is
                available in the Platform Designer (Standard) IP catalog under Processor and Peripherals > Hard
                Processor Systems. This chapter describes the parameters available in the HPS component parameter
                editor, which opens when you add or edit an HPS component.
                Related Information
                • Intel Cyclone V Device Datasheet
                • Intel® Quartus® Prime Standard Edition Handbook Volume 1: Design and Synthesis
                  For general information about using Platform Designer (Standard), refer to the Creating a System with
                  Platform Designer (Standard) chapter in the Quartus® Prime Handbook.


    FPGA Interfaces
                The FPGA Interfaces tab is one of four tabs on the HPS component. This tab contains several groups with
                the following parameters:
    Figure 28-1: FPGA Interface Tab




     Intel Corporation. All rights reserved. Intel, the Intel logo, Altera, Arria, Cyclone, Enpirion, MAX, Nios, Quartus and Stratix words and logos are trademarks of
     Intel Corporation or its subsidiaries in the U.S. and/or other countries. Intel warrants performance of its FPGA and semiconductor products to current                 ISO
     specifications in accordance with Intel's standard warranty, but reserves the right to make changes to any products and services at any time without notice.        9001:2015
     Intel assumes no responsibility or liability arising out of the application or use of any information, product, or service described herein except as expressly     Registered
     agreed to in writing by Intel. Intel customers are advised to obtain the latest version of device specifications before relying on any published information
     and before placing orders for products or services.
     *Other names and brands may be claimed as the property of others.

www.altera.com
101 Innovation Drive, San Jose, CA 95134
<!-- p.28-2 (pdf 3423) -->
                                                                                                                      cv_5v4
    28-2       General Interfaces                                                                                  2020.02.28

               Related Information
               Introduction to the HPS Component on page 27-1

      General Interfaces
               When enabled, the interfaces described in the following table become visible in the HPS component.

      Table 28-1: General Parameters

                     Parameter Name                 Parameter Description                      Interface Name

           Enable MPU standby and event      Enables interfaces that perform the   h2f_mpu_events
           signals                           following functions:
                                             • Notify the FPGA fabric that the
                                               microprocessor unit (MPU) is in
                                               standby mode.
                                             • "16">Wake up an MPCore
                                               processor from a wait for event
                                               (WFE) state.

           Enable general purpose signals    Enables a pair of 32-bit unidirec‐    h2f_gp
                                             tional general-purpose interfaces
                                             between the FPGA fabric and the
                                             FPGA manager in the HPS portion
                                             of the SoC device.

           Enable Debug APB interface        Enables debug interface to the        h2f_debug_apb
                                             FPGA, allowing access to debug
                                             components in the HPS. For more       h2f_debug_apb_sideband
                                             information, refer to the CoreSight   h2f_debug_apb_clock
                                             Debug and Trace chapter.
                                                                                   h2f_debug_apb_reset

           Enable System Trace Macrocell     Enables system trace macrocell        f2h_stm_hw_events
           hardware events                   (STM) hardware events, allowing
                                             logic inside the FPGA to insert
                                             messages into the trace stream. For
                                             more information, refer to the
                                             CoreSight Debug and Trace chapter.

           Enable FPGA Cross Trigger         Enables the cross trigger interface   h2f_cti
           interface                         (CTI), which allows trigger sources
                                                                                   h2f_cti_clock
                                             and sinks to interface with the
                                             embedded cross trigger (ECT). For
                                             more information, refer to the
                                             CoreSight Debug and Trace chapter.




Altera Corporation                                                                          Instantiating the HPS Component

                                                                                                          Send Feedback
<!-- p.28-3 (pdf 3424) -->
cv_5v4
2020.02.28                                                                           FPGA-to-HPS SDRAM Interface      28-3


                   Parameter Name                    Parameter Description                       Interface Name

             Enable FPGA Trace Port           Enables an interface between the     h2f_tpiu
             Interface Unit                   trace port interface unit (TPIU) and
                                                                                   h2f_tpiu_clock_in
                                              logic in the FPGA. The TPIU is a
                                              bridge between on-chip trace         h2f_tpiu_clock
                                              sources and a trace port. For more
                                              information, refer to the CoreSight
                                              Debug and Trace chapter.

             Enable boot from FPGA signals    Enables an input to the HPS          f2h_boot_from_fpga
                                              indicating whether a preloader is
                                              available in the on-chip memory of
                                              the FPGA. This option also enables a
                                              separate input to the HPS indicating
                                              a fallback preloader is available in
                                              the FPGA memory. A fallback
                                              preloader is used when there is no
                                              valid preloader image found in flash
                                              memory. For more information,
                                              refer to Appendix A: Booting and
                                              Configuration.

             Enable HLGPI Interface           Enables a general purpose interface     hps_io (hps_io_gpio_inst_
                                              that is connected to the General        HLGPI[0..13])
                                              Purpose I/O (GPIO) peripheral of
                                              HPS. This is an input-only interface
                                              with 14-bit width. This interface
                                              shares the I/O pins with the HPS
                                              DDR SDRAM controller.


                Related Information
                • CoreSight Debug and Trace on page 11-1
                  Enabling the TPIU exposes trace signals to the device pins. Refer to the CoreSight Debug and Trace for
                  more information.
                • Booting and Configuration on page 31-1
                  For detailed information about the HPS boot sequence, refer to the Booting and Configuration.

      FPGA-to-HPS SDRAM Interface
                In the FPGA-to-HPS SDRAM Interface table, use + or – to add or remove FPGA-to-HPS SDRAM
                interfaces.
                You can add one or more SDRAM ports that make the HPS SDRAM subsystem accessible to the FPGA
                fabric.




 Instantiating the HPS Component                                                                            Altera Corporation

         Send Feedback
<!-- p.28-4 (pdf 3425) -->
                                                                                                                     cv_5v4
    28-4       FPGA-to-HPS SDRAM Interface                                                                        2020.02.28

      Table 28-2: FPGA-to-HPS SDRAM Port and Interface Names

                              Port Name                                              Interface Name

           f2h_sdram0                                          f2h_sdram0_data

                                                               f2h_sdram0_clock

           f2h_sdram1                                          f2h_sdram1_data

                                                               f2h_sdram1_clock

           f2h_sdram2                                          f2h_sdram2_data

                                                               f2h_sdram2_clock

           f2h_sdram3                                          f2h_sdram3_data

                                                               f2h_sdram3_clock

           f2h_sdram4                                          f2h_sdram4_data

                                                               f2h_sdram4_clock

           f2h_sdram5                                          f2h_sdram5_data

                                                               f2h_sdram5_clock


               The following table shows the parameters available for each SDRAM interface where the Name parameter
               denotes the interface name.

      Table 28-3: FPGA-to-HPS SDRAM Interface Parameters

                           Parameter Name                                        Parameter Description

           Name                                                Port name (auto assigned as shown in Table 28-2
                                                               table below)

           Type                                                Interface type:
                                                               •   AXI-3
                                                               •   Avalon-MM Bidirectional
                                                               •   Avalon-MM Write-only
                                                               •   Avalon-MM Read-only

           Width                                               32, 64, 128, or 256


               Note: You can configure the slave interface to a data width of 32, 64, 128, or 256 bits. To facilitate
                     accessing this slave from a memory-mapped master with a smaller address width, you can use the
                     Intel Address Span Extender.




Altera Corporation                                                                         Instantiating the HPS Component

                                                                                                         Send Feedback
<!-- p.28-5 (pdf 3426) -->
cv_5v4
2020.02.28                                                                                DMA Peripheral Request      28-5

                 Related Information
                 • Using the Address Span Extender Component on page 28-15
                   For information about Address sfo1410144425160 extender
                 • SDRAM Controller Subsystem on page 12-1

      DMA Peripheral Request
                 You can enable each direct memory access (DMA) controller peripheral request ID individually. Each
                 request ID enables an interface for FPGA soft logic to request one of eight logical DMA channels to the
                 FPGA.
                 Related Information
                 DMA Controller on page 17-1
                 For more information, refer to the DMA Controller chapter in the Cyclone V Device Handbook, Volume 3 .

      Interrupts

      Table 28-4: FPGA-to-HPS Interrupts Interface
                      Parameter Name                   Parameter Description                    Interface Name
             Enable FPGA-to-HPS Interrupts          Enables the interface for    f2h_irq0
                                                    FPGA interrupt signals to
                                                    the MPU (in the HPS).        f2h_irq1



                 You can enable the interfaces for each HPS peripheral interrupt to the FPGA.

      Table 28-5: HPS-to-FPGA Interrupts Interface
                 The following table lists the available HPS-to-FPGA interrupt interfaces and the corresponding
                 parameters to enable them.
                      Parameter Name                   Parameter Description                    Interface Name
             Enable CAN interrupts                  Enables the interface for    h2f_can0_interrupt
                                                    HPS CAN controllers
                                                    interrupt to the FPGA        h2f_can1_interrupt

             Enable clock peripheral interrupts     Enables the interface for    h2f_clkmgr_interrupt
                                                    HPS clock manager and
                                                    MPU wake-up interrupt        h2f_mpuwakeup_interrupt
                                                    signals to the FPGA
             Enable CTI interrupts                  Enables the interface for    h2f_cti_interrupt0
                                                    HPS cross-trigger
                                                    interrupt signals to the     h2f_cti_interrupt1
                                                    FPGA




 Instantiating the HPS Component                                                                            Altera Corporation

         Send Feedback
<!-- p.28-6 (pdf 3427) -->
                                                                                                                     cv_5v4
    28-6       Interrupts                                                                                         2020.02.28

                     Parameter Name                  Parameter Description                 Interface Name
           Enable DMA interrupts                   Enables the interface for     h2f_dma_interrupt0
                                                   HPS DMA channels
                                                   interrupt and DMA abort       h2f_dma_interrupt1
                                                   interrupt to the FPGA         h2f_dma_interrupt2

                                                                                 h2f_dma_interrupt3

                                                                                 h2f_dma_interrupt4

                                                                                 h2f_dma_interrupt5

                                                                                 h2f_dma_interrupt6

                                                                                 h2f_dma_interrupt7

                                                                                 h2f_dma_abort_interrupt

           Enable EMAC interrupts                  Enables the interface for     h2f_emac0_interrupt
                                                   HPS Ethernet MAC
                                                   controller interrupt to the   h2f_emac1_interrupt
                                                   FPGA
           Enable FPGA manager interrupts          Enables the interface for     h2f_fpga_man_interrupt
                                                   the HPS FPGA manager
                                                   interrupt to the FPGA
           Enable GPIO interrupts                  Enables the interface for  h2f_gpio0_interrupt
                                                   the HPS general purpose
                                                   IO (GPIO) interrupt to the h2f_gpio1_interrupt
                                                   FPGA                       h2f_gpio2_interrupt

           Enable I2C-EMAC interrupts (for         Enables the interface for     h2f_i2c_emac0_interrupt
           I2C2 and I2C3)                          the HPS I2C interrupt to
                                                   the FPGA (I2C used for        h2f_i2c_emac1_interrupt
                                                   EMAC media interface
                                                   control)
           Enable I2C peripheral interrupts (for   Enables the interface for     h2f_i2c0 _interrupt
           I2C0 and I2C1)                          the HPS I2C interrupt to
                                                   the FPGA (I2C used for        h2f_i2c1_interrupt
                                                   general purpose)
           Enable L4 timer interrupts              Enables the interface for    h2f_l4sp0_interrupt
                                                   the HPS SP timer interrupt
                                                   to the FPGA. For more        h2f_l4sp1_interrupt
                                                   information, refer to the
                                                   Timer Clock
                                                   Characteristics table in the
                                                   Timer chapter in the
                                                   Cyclone V Device
                                                   Handbook, Volume 3.
           Enable NAND interrupts                  Enables the interface for h2f_nand_interrupt
                                                   the HPS NAND controller
                                                   interrupt to the FPGA



Altera Corporation                                                                         Instantiating the HPS Component

                                                                                                         Send Feedback
<!-- p.28-7 (pdf 3428) -->
cv_5v4
2020.02.28                                                                                    AXI Bridges      28-7

                      Parameter Name              Parameter Description                 Interface Name
             Enable OSC timer interrupts        Enables interface for the    h2f_osc0_interrupt
                                                HPS OSC timer interrupt
                                                to the FPGA. For more        h2f_osc1_interrupt
                                                information, refer to the
                                                Timer Clock
                                                Characteristics table in the
                                                Timer chapter in the
                                                Cyclone V Device
                                                Handbook, Volume 3.
             Enable Quad SPI interrupts         Enables interface for the     h2f_qspi_interrupt
                                                HPS QSPI controller
                                                interrupt to the FPGA
             Enable SD/MMC interrupts           Enables the interface for     h2f_sdmmc_interrupt
                                                the HPS SD/MMC
                                                controller interrupt to the
                                                FPGA
             Enable SPI master interrupts       Enables the interface for     h2f_spi0_interrupt
                                                the HPS SPI master
                                                controller interrupt to the   h2f_spi1_interrupt
                                                FPGA
             Enable SPI slave interrupts        Enables the interface for     h2f_spi2_interrupt
                                                the HPS SPI slave
                                                controller interrupt to the   h2f_spi3_interrupt
                                                FPGA
             Enable UART interrupts             Enables the interface for     h2f_uart0_interrupt
                                                the HPS UART controller
                                                interrupt to the FPGA         h2f_uart1_interrupt

             Enable USB interrupts              Enables the interface for     h2f_usb0_interrupt
                                                the HPS USB controller
                                                interrupt to the FPGA         h2f_usb1_interrupt

             Enable watchdog interrupts         Enables the interface for     h2f_wdog0_interrupt
                                                the HPS watchdog
                                                interrupt to the FPGA         h2f_wdog1_interrupt



      AXI Bridges

      Table 28-6: Bridge Parameters

                   Parameter Name                 Parameter Description                   Interface Name

             FPGA-to-HPS interface width    Enable or disable the FPGA-to-HPS f2h_axi_slave
                                            interface; if enabled, set the data
                                                                                f2h_axi_clock
                                            width to 32, 64, or 128 bits.




 Instantiating the HPS Component                                                                     Altera Corporation

         Send Feedback
<!-- p.28-8 (pdf 3429) -->
                                                                                                                     cv_5v4
    28-8       Configuring HPS Clocks and Resets                                                                  2020.02.28

                     Parameter Name                   Parameter Description                   Interface Name

           HPS-to-FPGA interface width         Enable or disable the HPS-to-FPGA h2f_axi_master
                                               interface; if enabled, set the data
                                                                                   h2f_axi_clock
                                               width to 32, 64, or 128 bits.

           Lightweight HPS-to-FPGA             Enable or disable the lightweight     h2f_lw_axi_master
           interface width                     HPS-to-FPGA interface. When
                                                                                     h2f_lw_axi_clock
                                               enabled, the data width is 32 bits.


               Note: To facilitate accessing these slaves from a memory-mapped master with a smaller address width,
                     you can use the Intel Platform Designer (Standard) Address Span Extender.
               Related Information
               Using the Address Span Extender Component on page 28-15
               For information about Address sfo1410144425160 extender


      Configuring HPS Clocks and Resets
               The HPS Clocks tab is one of four tabs on the HPS Component. This tab contains several groups with the
               following parameters:

               User Clocks on page 28-8
               Reset Interfaces on page 28-9
               PLL Reference Clocks on page 28-10
               Peripheral FPGA Clocks on page 28-11

      User Clocks
               When you enable a HPS-to-FPGA user clock, you must manually enter its maximum frequency for timing
               analysis. The Timing Analyzer has no other information about how software running on the HPS
               configures the phase-locked loop (PLL) outputs. Each possible clock, including clocks that are available
               from peripherals, has its own parameter for describing the clock frequency.
               Note: Use the set_global_assignment -name ENABLE_HPS_INTERNAL_TIMING ON to enable timing
                     analysis.

               Related Information
               Selecting PLL Output Frequency and Phase on page 28-15

      User Clock Parameters
               The frequencies that you provide are the maximum expected frequencies. The actual clock frequencies can
               be modified through the register interface, for example by software running on the microprocessor unit
               (MPU). For further details, refer to Selecting PLL Output Frequency and Phase.




Altera Corporation                                                                         Instantiating the HPS Component

                                                                                                         Send Feedback
<!-- p.28-9 (pdf 3430) -->
cv_5v4
2020.02.28                                                                               Clock Frequency Usage      28-9

      Table 28-7: User Clock Parameters

                   Parameter Name                     Parameter Description                  Clock Interface Name

             Enable HPS-to-FPGA user 0        Enable main PLL from HPS-to-
             clock                            FPGA
                                                                                      h2f_user0_clock
             User 0 clock frequency           Specify the maximum expected
                                              frequency for the main PLL

             Enable HPS-to-FPGA user 1        Enable peripheral PLL from HPS-
             clock                            to-FPGA
                                                                                      h2f_user1_clock
             User 1 clock frequency           Specify the maximum expected
                                              frequency for the peripheral PLL

             Enable HPS-to-FPGA user 2        Enable SDRAM PLL from HPS-to-
             clock                            FPGA
                                                                                     h2f_user2_clock
             User 2 clock frequency           Specify the maximum expected
                                              frequency for the SDRAM PLL


                Related Information
                Selecting PLL Output Frequency and Phase on page 28-15

      Clock Frequency Usage
                The clock frequencies you provide are reported in a Synopsys Design Constraints File (.sdc) generated by
                Platform Designer (Standard). The .sdc file will be referenced in the system .qip file when the system is
                generated.

                Related Information
                • Selecting PLL Output Frequency and Phase on page 28-15
                • Clock Manager on page 3-1
                  For general information about clock signals, refer to the Clock Manager chapter in the Cyclone V Device
                  Handbook, Volume 3 .

      Reset Interfaces
                You can enable the resets on an individual basis through the FPGA Interfaces tab under the Resets
                section.

      Table 28-8: Reset Parameters

                   Parameter Name                     Parameter Description                     Interface Name

             Enable HPS-to-FPGA cold reset    Enable interface for HPS-to-FPGA       h2f_cold_reset
             output                           cold reset output




 Instantiating the HPS Component                                                                          Altera Corporation

         Send Feedback
<!-- p.28-10 (pdf 3431) -->
                                                                                                                       cv_5v4
    28-10      PLL Reference Clocks                                                                                 2020.02.28

                     Parameter Name                  Parameter Description                      Interface Name

            Enable HPS warm reset             Enable an additional pair of reset     h2f_warm_reset_handshake
            handshake signals                 handshake signals allowing soft
                                              logic to notify the HPS when it is
                                              safe to initiate a warm reset in the
                                              FPGA fabric.

            Enable FPGA-to-HPS debug          Enable interface for FPGA-to-HPS       f2h_debug_reset_req
            reset request                     debug reset request

            Enable FPGA-to-HPS warm           Enable interface for FPGA-to-HPS       f2h_warm_reset_req
            reset request                     warm reset request

            Enable FPGA-to-HPS cold reset     Enable interface for FPGA-to-HPS       f2h_cold_reset_req
            request                           cold reset request


               Related Information
               Reset Manager on page 4-1
               For more information about the reset interfaces, refer to Functional Description of the Reset Manager in the
               Reset Manager chapter in the Cyclone V Device Handbook, Volume 3 .

      PLL Reference Clocks

      Table 28-9: PLL Reference Clock Parameters

                     Parameter Name                  Parameter Description                   Clock Interface Name

            Enable FPGA-to-HPS peripheral Enable the interface for FPGA fabric        f2h_periph_ref_clock
            PLL reference clock           to supply reference clock to HPS
                                          peripheral PLL

            Enable FPGA-to-HPS SDRAM          Enable the interface for FPGA fabric    f2h_sdram_ref_clock
            PLL reference clock               to supply reference clock to HPS
                                              SDRAM PLL


               Related Information
               Clock Manager on page 3-1
               For general information about clock signals, refer to the Clock Manager chapter in the Cyclone V Device
               Handbook, Volume 3 .




Altera Corporation                                                                           Instantiating the HPS Component

                                                                                                           Send Feedback
<!-- p.28-11 (pdf 3432) -->
cv_5v4
2020.02.28                                                                               Peripheral FPGA Clocks     28-11

      Peripheral FPGA Clocks

      Table 28-10: Peripheral FPGA Clock Parameters
                            Parameter Name                                        Parameter Description
             EMAC 0 (emac0_md_clk clock frequency)               If EMAC 0 peripheral is routed to FPGA, use the
                                                                 input field to specify EMAC 0 MDIO clock
                                                                 frequency
             EMAC 0 (emac0_gtx_clk clock frequency)              If EMAC 0 peripheral is routed to FPGA, use the
                                                                 input field to specify EMAC 0 transmit clock
                                                                 frequency
             EMAC 1 (emac1_md_clk clock frequency)               If EMAC 1 peripheral is routed to FPGA, use the
                                                                 input field to specify EMAC 1 MDIO clock
                                                                 frequency
             EMAC 1 (emac1_gtx_clk clock frequency)              If EMAC 1 peripheral is routed to FPGA, use the
                                                                 input field to specify EMAC 1 transmit clock
                                                                 frequency
             QSPI (qspi_sclk_out clock frequency)                If QSPI peripheral is routed to FPGA, use the input
                                                                 field to specify QSPI serial clock frequency
             SPIM 0 (spim0_sclk_out clock frequency)             If SPI master 0 peripheral is routed to FPGA, use the
                                                                 input field to specify SPI master 0 output clock
                                                                 frequency
             SPIM 1 (spim1_sclk_out clock frequency)             If SPI master 1 peripheral is routed to FPGA, use the
                                                                 input field to specify SPI master 1 output clock
                                                                 frequency
             I2C0 (i2c0_clk clock frequency)                     If I2C 0 peripheral is routed to FPGA, use the input
                                                                 field to specify I2C 0 output clock frequency
             I2C1 (i2c1_clk clock frequency)                     If I2C 1 peripheral is routed to FPGA, use the input
                                                                 field to specify I2C 1 output clock frequency
             I2C2 (i2c2_clk clock frequency)                     If I2C 2 peripheral is routed to FPGA, use the input
                                                                 field to specify I2C 2 output clock frequency
             I2C3 (i2c3_clk clock frequency)                     If I2C 3 peripheral is routed to FPGA, use the input
                                                                 field to specify I2C 3 output clock frequency



      Configuring Peripheral Pin Multiplexing
                 The Peripheral Pin Multiplexing tab is one of four tabs on the HPS Component. This tab contains several
                 groups with the following parameters:

                 Configuring Peripherals on page 28-12
                 Connecting Unassigned Pins to GPIO on page 28-12




 Instantiating the HPS Component                                                                           Altera Corporation

         Send Feedback
<!-- p.28-12 (pdf 3433) -->
                                                                                                                           cv_5v4
    28-12      Configuring Peripherals                                                                                  2020.02.28

               Using Unassigned IO as LoanIO on page 28-13
               You can utilize unused HPS IOs as LoanIO, which is directly driven by the FPGA and can be used as
               input, output, or bi-directional IO.
               Resolving Pin Multiplexing Conflicts on page 28-13
               Use the Peripherals MUX Table to view pins with invalid multiple assignments.
               Peripheral Signals Routed to FPGA on page 28-14

      Configuring Peripherals
               The Peripheral Pin Multiplexing tab contains a group of parameters for each available type of peripheral.
               You can enable one or more instances of each peripheral type by selecting an HPS I/O pin set for each
               instance. When enabled, some peripherals also have mode settings specific to their functions.
               When you assign a peripheral to an HPS I/O pin set, the corresponding peripheral is highlighted in the
               Peripherals MUX Table at the end of Peripheral Pin Multiplexing tab. The other unused peripheral pin
               set remains un-highlighted in the table.
               Each list in the Peripheral Pin Multiplexing tab has a hint describing in detail the options available in the
               list. The hint for each mode list shows the signals used by each available mode. View each hint by hovering
               over the corresponding mode list.
               You can enable the following types of peripherals. For details of peripheral-specific settings, refer to the
               chapter for each peripheral:
               Related Information
               • CoreSight Debug and Trace on page 11-1
                 Enabling the TPIU exposes trace signals to the device pins. Refer to the CoreSight Debug and Trace for
                 more information.
               • NAND Flash Controller on page 14-1
               • SD/MMC Controller on page 15-1
                 Secure Digital / MultiMediaCard (SD/MMC) Controller chapter in the Cyclone V Device Handbook,
                 Volume 3 .
               • Quad SPI Flash Controller on page 16-1
                 Quad serial peripheral interface (SPI) Flash Controller chapter in the Cyclone V Device Handbook,
                 Volume 3 .
               • Ethernet Media Access Controller on page 18-1
                 Ethernet Media Access Controller chapter in the Cyclone V Device Handbook, Volume 3 .
               • USB 2.0 OTG Controller on page 19-1
               • SPI Controller on page 20-1
               • I2C Controller on page 21-1
               • UART Controller on page 22-1
               • CAN Controller on page 26-1

      Connecting Unassigned Pins to GPIO
               For pins that are not assigned to any peripherals, you can assign them to the GPIO peripheral by clicking
               on the corresponding GPIO push button in the table. Click on the selected push button to remove GPIO
               pin assignment. The table also shows the GPIO bit number that correlates to the I/O pins.




Altera Corporation                                                                             Instantiating the HPS Component

                                                                                                               Send Feedback
<!-- p.28-13 (pdf 3434) -->
cv_5v4
2020.02.28                                                                           Using Unassigned IO as LoanIO      28-13

      Using Unassigned IO as LoanIO
                You can utilize unused HPS IOs as LoanIO, which is directly driven by the FPGA and can be used as
                input, output, or bi-directional IO.
                Each LoanIO port has an input, output, and output enable, which directly controls the HPS IO functions.
                The LoanIO only operates when the HPS registers have been set up in the pre-loader to allow their
                operation. The LoanIO are asynchronous, thus no clocking is required.
                The status of the LoanIO in the duration after HPS I/O is configured and before the FPGA is configured is
                as follows: When the FPGA powers up and is "not" configured, inputs into the HPS from the FPGA are
                driven to a logical 1. When the FPGA is configured the signal may toggle, and then will take on whatever
                level the FPGA user design drives out.
                Use the following steps to enable the LoanIO signals:
                1. Select the Peripheral Pins Multiplexing tab in the HPS parameter editor.
                2. Choose the corresponding LoanIO pins from the Peripherals Mux Table, and click the push button to
                   select/unselect it.
                3. Export the peripheral signals out of the Platform Designer (Standard) system.
                4. In the Quartus Prime software, connect the user logic to the LoanIO interface to drive the HPS IOs.

      Table 28-11: Generated Conduit Signal Interface
                         Conduit Name                          Direction                        Declarations
             ._hps_io_gpio_inst_LOANIOXX                      Bi-direction     User must declare as a top-level pin; pin
                                                                               assignment is hardcoded following the
                                                                               HPS IO location.
             ._h2f_loan_io_in                                     Out          HPS IO data input signal, output to
                                                                               FPGA user logic.
             ._h2f_loan_io_out                                     In          HPS IO data output signal, input from
                                                                               FPGA user logic.
             ._h2f_loan_io_oe                                      In          HPS IO data output enable signal, input
                                                                               from FPGA user logic.


                Platform Designer (Standard) will generate a full signal array for h2f_loan_io_in, h2f_loan_io_out,
                and h2f_loan_io_oe. You must assign user logic to the specific signal array. For example, you have
                triggered LoanIO 40, so its respective signal array is h2f_loan_io_in[40], h2f_loan_io_out[40], and
                h2f_loan_io_oe[40].


      Resolving Pin Multiplexing Conflicts
                Use the Peripherals MUX Table to view pins with invalid multiple assignments.
                Pins that have multiple peripherals assigned to them are highlighted in red color with the conflicting
                peripherals in boldface font style. Solve the multiplexing conflicts by de-selecting peripherals that are
                assigned to the pins, leaving only one peripheral, which is needed.




 Instantiating the HPS Component                                                                               Altera Corporation

         Send Feedback
<!-- p.28-14 (pdf 3435) -->
                                                                                                                     cv_5v4
    28-14      Peripheral Signals Routed to FPGA                                                                  2020.02.28

      Peripheral Signals Routed to FPGA
               You can route the peripheral signals to the FPGA fabric and assign them to the FPGA I/O pins.
               The following steps show you how to enable the peripheral signals:
               1. Select FPGA in the peripheral pin multiplexing selection drop-down box.
               2. Export the peripheral signals out of Platform Designer (Standard) system.
               3. In the Intel Quartus Prime software, connect the signals to the FPGA I/O pins.
               Note: When routed to the FPGA, some HPS peripherals require additional pipeline support in the
                     connected soft logic. Routing into the FPGA circumvents the pipelining available in the HPS I/O.
                     Refer to the relevant HPS peripheral chapter for details.


      Configuring the External Memory Interface
               The SDRAM tab is one of four tabs on the HPS component. This tab contains the PLL output frequency
               and phase group.
               The HPS supports one memory interface implementing double data rate 2 (DDR2), double data rate 3
               (DDR3), and low-power double data rate 2 (LPDDR2) protocols. The interface can be up to 40 bits wide
               with optional error correction code (ECC).
               Configuring the HPS SDRAM controller is similar to configuring any other SDRAM controller in
               Platform Designer (Standard). There are several important differences:
               • The HPS parameter editor supports all SDRAM protocols with one tab. When you parameterize the
                 SDRAM controller, you must specify the memory protocol: DDR2, DDR3, or LPDDR2.
               To select the memory protocol, select DDR2, DDR3, or LPDDR2 from the SDRAM Protocol list in the
               SDRAM tab. After you select the protocol, settings not applicable to that protocol are disabled.
               • Many HPS SDRAM controller settings are the same as for Intel dedicated DDR2, DDR3, and LPDDR2
                 controllers. This section only describes SDRAM parameters that are specific to the HPS component.
               • Because the HPS memory controller is not configurable through the Quartus Prime software, the
                 Controller and Diagnostic tabs are not present in the HPS parameter editor.
               • Some settings, such as the controller settings, are not included because they can only be configured
                 through the register interface, for example by software running on the MPU.
               • Unlike the memory interface clocks in the FPGA, the memory interface clocks for the HPS are initial‐
                 ized by the boot-up code using values provided by the configuration process. You can accept the values
                 provided by UniPHY, or you can use your own PLL settings, as described in Selecting PLL Output
                 Frequency and Phase.
               Note: The HPS does not support external memory interface (EMIF) synthesis generation, compilation, or
                     timing analysis.
               The HPS memory controller cannot be bonded with a memory controller on the FPGA portion of the
               device.
               For detailed information about SDRAM controller parameters, refer to the following chapters:
               Related Information
               • Selecting PLL Output Frequency and Phase on page 28-15
               • External Memory Interface Handbook Volume 2: Design Guidelines
                 The Implementing and Parameterizing Memory IP chapter in the External Memory Interface Handbook.



Altera Corporation                                                                         Instantiating the HPS Component

                                                                                                         Send Feedback
<!-- p.28-15 (pdf 3436) -->
cv_5v4
2020.02.28                                                            Selecting PLL Output Frequency and Phase     28-15

              • External Memory Interface Handbook Volume 3: Reference Material
                The Functional Description--Hard Memory Interface chapter in the External Memory Interface
                Handbook. "EMI-Related HPS Features in SoC Devices" describes features specific to the HPS SDRAM
                controller.
              • SDRAM Controller Subsystem on page 12-1

      Selecting PLL Output Frequency and Phase
              You select PLL output frequency and phase with controls in the PHY Settings tab. In the HPS, PLL
              frequencies and phases are set by software at system startup. A PLL might not be able to produce the exact
              frequency that you specify in Memory clock frequency. Normally, the Quartus Prime software sets
              Achieved memory clock frequency to the closest achievable frequency, using an algorithm that tries to
              balance frequency accuracy against clock jitter. This clock frequency is used for timing analysis by the
              Timing Analyzer.
              It is possible to use a different software algorithm for configuring the PLLs. You can force the Achieved
              memory clock frequency box to take on the same value as Memory clock frequency, by turning on Use
              specified frequency instead of calculated frequency in the PHY Settings tab, under Clocks.
              Note: If you turn on Use specified frequency instead of calculated frequency, the Quartus Prime
                    software assumes that the value in the Achieved memory clock frequency box is correct. If it is not,
                    timing analysis results are incorrect.

              Related Information
              • External Memory Interface Handbook Volume 2: Design Guidelines
                The Implementing and Parameterizing Memory IP chapter in the External Memory Interface Handbook.
              • External Memory Interface Handbook Volume 3: Reference Material
                The Functional Description--Hard Memory Interface chapter in the External Memory Interface
                Handbook. "EMI-Related HPS Features in SoC Devices" describes features specific to the HPS SDRAM
                controller.


      Using the Address Span Extender Component
              The FPGA-to-HPS bridge and FPGA-to-HPS SDRAM memory-mapped interfaces expose their entire 4-
              GB address spaces to the FPGA fabric. The address span extender component provides a memory-mapped
              window into the address space that it masters. Using the address span extender, you can expose portions of
              the HPS memory space without needing to expose the entire 4 GB address space.
              You can use the address span extender between a soft logic master and an FPGA-to-HPS bridge or FPGA-
              to-HPS SDRAM interface. This component reduces the number of address bits required for a master to
              address a memory-mapped slave interface located in the HPS.




 Instantiating the HPS Component                                                                          Altera Corporation

         Send Feedback
<!-- p.28-16 (pdf 3437) -->
                                                                                                                       cv_5v4
    28-16      Generating and Compiling the HPS Component                                                           2020.02.28

      Figure 28-2: Address Span Extender Components
               Two address span extender components used in a system with the HPS.


                      Platform Designer System

                          DMA                                                                      HPS
                                                                                    4 GB
                                    M                                                       S
                                          512 MB                                            FPGA-to-SDRAM
                                                       Address Span                 4 GB
                                                   S     Extender     M                     S Interface
                                          512 MB                          512 MB
                          Nios II                                         Window
                        Processor
                                    M                                                         FPGA-to-HPS
                                          1 GB         Address Span                 4 GB         Bridge
                                    M              S     Extender     M                     S
                                                                          1GB
                                                                          Window




               You can also use the address span extender in the HPS-to-FPGA direction, for slave interfaces in the
               FPGA. In this case, the HPS-to-FPGA bridge exposes a limited, variable address space in the FPGA, which
               can be paged in using the address span extender.
               For example, suppose that the HPS-to-FPGA bridge has a 1-GB span, and the HPS needs to access three
               independent 1-GB memories in the FPGA portion of the device. To achieve this, the HPS programs the
               address span extender to access one SDRAM (1-GB) in the FPGA at a time. This technique is commonly
               called paging or windowing.

               Related Information
               • Intel Quartus Prime Standard Edition User Guide: Platform Designer
                 For more information about the Address Span Extender, refer to the Address Span Extender section.
               • Platform Designer (Standard) Interconnect and System Design Components
                 For more information about the address span extender, refer to Bridges in the Platform Designer
                 (Standard) Interconnect and System Design Components chapter in the Quartus® Prime Handbook.


      Generating and Compiling the HPS Component
               The process of generating and compiling an HPS design is very similar to the process for any other
               Platform Designer (Standard) project. Perform the following steps:
               1. Generate the design with Platform Designer (Standard). The generated files include an .sdc file
                  containing clock timing constraints. If simulation is enabled, simulation files are also generated.
               2. Add <system_name>.qip to the Quartus Prime project. <qsys_system_name>.qip is the Quartus Prime
                  IP file for the HPS component, generated by Platform Designer (Standard).
               3. Perform analysis and synthesis with the Quartus Prime software.
               4. Assign constraints to the SDRAM component. When Platform Designer (Standard) generates the HPS
                  component (step 1), it generates the pin assignment Tcl Script File (.tcl) to perform memory
                  assignments. The script file name is <system_name>_pin_assignments.tcl, where



Altera Corporation                                                                         Instantiating the HPS Component

                                                                                                            Send Feedback
<!-- p.28-17 (pdf 3438) -->
cv_5v4
2020.02.28                                                        Generating and Compiling the HPS Component      28-17

                 <system_name> is the name of your Platform Designer (Standard) system. Run this script to assign
                 constraints to the SDRAM component.
                 Note: For information about running the pin assignment script, refer to “IP catalog” in the
                       Implementing and Parameterizing Memory IP chapter in the External Memory Interface
                       Handbook.
                 You do not need to specify pin assignments other than memory assignments. When you configure pin
                 multiplexing as described in Configuring Peripheral Pin Multiplexing section, you implicitly make pin
                 assignments for all HPS peripherals. Each peripheral is routed exclusively to the pins you specify. HPS
                 I/O signals are exported to the top level of the Platform Designer (Standard) design, with information
                 enabling the Quartus Prime software to make pin assignments automatically.
                 You can view and modify the assignments in the Peripheral Pin Multiplexing tab. You can also view
                 the assignments in the Quartus fitter report.
              5. Compile the design with the Quartus Prime software.
              6. Optionally back-annotate the SDRAM pin assignments, to eliminate pin assignment warnings the next
                 time you compile the design.
              Related Information
              • Configuring Peripheral Pin Multiplexing on page 28-11
              • Intel® Quartus® Prime Standard Edition Handbook Volume 1: Design and Synthesis
                For general information about using Platform Designer (Standard), refer to the Creating a System with
                Platform Designer (Standard) chapter in the Quartus® Prime Handbook.
              • External Memory Interface Handbook Volume 2: Design Guidelines
                The Implementing and Parameterizing Memory IP chapter in the External Memory Interface Handbook.
              • Setting Up the HPS Component for Simulation on page 30-3
                For a description of the simulation files generated, refer to "Simulation Flow" in the Simulating the HPS
                Component chapter of the Cyclone V Device Handbook, Volume 3 .




 Instantiating the HPS Component                                                                         Altera Corporation

         Send Feedback
