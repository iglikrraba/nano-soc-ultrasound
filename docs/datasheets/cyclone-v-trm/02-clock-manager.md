<!-- source: cv_5v4.pdf | pdf pages 61-136 | printed pages 3-1 to 3-76 | revision 5v4 (2020.02.28, Quartus Prime 20.1) -->
<!-- cite as: chapter file + printed page, never the PDF page -->

# 3. Clock Manager

<!-- no printed page (pdf 61) -->
        2020.02.28
                                                                                                                           Clock Manager
                                                                                                                                                                             3
       cv_5v4                       Subscribe                 Send Feedback


                The hard processor system (HPS) clock generation is centralized in the clock manager. The clock manager
                is responsible for providing software-programmable clock control to configure all clocks generated in the
                HPS. Clocks are organized in clock groups. A clock group is a set of clock signals that originate from the
                same clock source. A phase-locked loop (PLL) clock group is a clock group where the clock source is a
                common PLL voltage-controlled oscillator (VCO).


    Features of the Clock Manager
                The Clock Manager offers the following features:
                • Generates and manages clocks in the HPS
                • Contains the following PLL clock groups:
                  • PLL 0 (Main)—contains clocks for the Cortex-A9 microprocessor unit (MPU) subsystem, level 3
                      (L3) interconnect, level 4 (L4) peripheral bus, and debug
                  • PLL 1 (Peripheral)—contains clocks for PLL-driven peripherals
                  • SDRAM—contains clocks for the SDRAM subsystem
                • Allows scaling of the MPU subsystem clocks without disabling peripheral and SDRAM clock groups
                • Generates clock gate controls for enabling and disabling most clocks
                • Initializes and sequences clocks for the following events:
                  • Cold reset
                  • Safe mode request from reset manager on warm reset
                • Allows software to program clock characteristics, such as the following items discussed later in this
                  chapter:
                     •    Input clock source for SDRAM and peripheral PLLs
                     •    Multiplier range, divider range, and six post-scale counters for each PLL
                     •    Output phases for SDRAM PLL outputs
                     •    VCO enable for each PLL
                     •    Bypass modes for each PLL
                     •    Gate off individual clocks in all PLL clock groups
                     •    Clear loss of lock status for each PLL
                     •    Safe mode for Hardware-Managed clocks
                     •    General-purpose I/O (GPIO) debounce clock divide


     Intel Corporation. All rights reserved. Intel, the Intel logo, Altera, Arria, Cyclone, Enpirion, MAX, Nios, Quartus and Stratix words and logos are trademarks of
     Intel Corporation or its subsidiaries in the U.S. and/or other countries. Intel warrants performance of its FPGA and semiconductor products to current                 ISO
     specifications in accordance with Intel's standard warranty, but reserves the right to make changes to any products and services at any time without notice.        9001:2015
     Intel assumes no responsibility or liability arising out of the application or use of any information, product, or service described herein except as expressly     Registered
     agreed to in writing by Intel. Intel customers are advised to obtain the latest version of device specifications before relying on any published information
     and before placing orders for products or services.
     *Other names and brands may be claimed as the property of others.

www.altera.com
101 Innovation Drive, San Jose, CA 95134
<!-- p.3-2 (pdf 62) -->
                                                                                                                    cv_5v4
     3-2       Clock Manager Block Diagram and System Integration                                                2020.02.28

               • Allows software to observe the status of all writable registers
               • Supports interrupting the MPU subsystem on PLL-lock and loss-of-lock
               • Supports clock gating at the signal level
               The clock manager is not responsible for the following functional behaviors:
               • Selection or management of the clocks for the FPGA-to-HPS and HPS-to-FPGA interfaces. The FPGA
                 logic designer is responsible for selecting and managing these clocks.
               • Software must not program the clock manager with illegal values. If it does, the behavior of the clock
                 manager is undefined and could stop the operation of the HPS. The only guaranteed means for
                 recovery from an illegal clock setting is a cold reset.
               • When re-programming clock settings, there are no automatic glitch-free clock transitions. Software
                 must follow a specific sequence to ensure glitch-free clock transitions. Refer to Hardware-Managed and
                 Software-Managed Clocks section of this chapter.

               Related Information
               Hardware-Managed and Software-Managed Clocks on page 3-7


      Clock Manager Block Diagram and System Integration
      Figure 3-1: Clock Manager Block Diagram

               The following figure shows the major components of the clock manager and its integration in the HPS.




Altera Corporation                                                                                        Clock Manager

                                                                                                        Send Feedback
<!-- p.3-3 (pdf 63) -->
cv_5v4
2020.02.28                                                                                                                L4 Peripheral Clocks             3-3


                                                                            FPGA Portion

             f2h_sdram_ref_clk   f2h_periph_ref_clk

                                                                            Clock Manager
                                                                                                               Flash Controller C locks
                                                                                                                                    Divider          Flash
                                                                                                                                                   Controllers

                                                        Main Clock Group
                                                Main                                                                                              MPU, L3, L4
                                                PLL 0            Dividers                                                                          & Debug

                                                  Peripheral Clock Group
                                             Peripheral                                                                                           PLL-Driven
                                                                 Dividers                                                                         Peripherals
                                               PLL 1

                                                      SDRAM Clock Group
             HPS_CLK2                                                                                                                                SDRAM
                                               SDRAM                                                                                                Controller
                                                 PLL                                                                                               Subsystem

                                                       OSC1 Clock Group
             HPS_CLK1                                                                         osc1_clk                                            OSC1-Driven
                                                                                                                                                   Peripherals


              Reset       reset_manager_safe_mode_req            Control                            Control & Status
             Manager                                              Logic                                Registers


                                                                                      L4 Bus (osc1_clk)



      L4 Peripheral Clocks
               The L4 peripheral clocks, denoted by l4_mp_clk, range up to 200 MHz.




 Clock Manager                                                                                                                                Altera Corporation

         Send Feedback
<!-- p.3-4 (pdf 64) -->
                                                                                                                               cv_5v4
     3-4          L4 Peripheral Clocks                                                                                      2020.02.28

      Table 3-1: Clock List
                           Peripheral                         Clock Name                            Description
              USB OTG 0/1(6)                          hclk                          AHB* clock
                                                      pmu_hclk                      PMU AHB clock. pmu_hclk is the
                                                                                    scan clock for the PMU's AHB
                                                                                    domain.
                                                                                    Note: Select it as a test clock.

                                                      utmi_clk                      Always used as the PHY domain
                                                                                    clock during DFT Scan mode.
                                                                                    Note: Select utmi_clk as a test
                                                                                          clock even when the core is
                                                                                          configured for a non-
                                                                                          UTMI PHY.

              Quad SPI Flash Controller(6)            pclk                          APB clock
                                                      hclk                          AHB clock
              NAND Flash Controller (Locally          ACLK                          AHB Data port clock
              gated nand_mp_clk.)(6)
                                                      mACLK                         AXI* Master port clock
                                                      regACLK                       AHB Register port clock
                                                      ecc_clk                       ECC circuitry clock
                                                      clk_x                         Bus Interface Clock
              EMAC 0/1                                aclk                          Application clock for DMA AXI bus
                                                                                    and CSR APB bus.
              SD/MMC Controller                       sdmmc_clk                     All registers reside in the BIU clock
                                                                                    domain.



                  For more information about the specific peripheral clocks, refer to their respective chapters.
                  Related Information
                  •   SD/MMC Controller on page 15-1
                  •   NAND Flash Controller on page 14-1
                  •   Quad SPI Flash Controller on page 16-1
                  •   Ethernet Media Access Controller on page 18-1
                  •   USB 2.0 OTG Controller on page 19-1




        (6)
               Clock manager provides CSR bits for software enables to some peripherals. These enables are defaulted to
               enable. In boot mode, these enables are automatically active to ensure all clocks are active if RAM is cleared
               for security.


Altera Corporation                                                                                                  Clock Manager

                                                                                                                  Send Feedback
<!-- p.3-5 (pdf 65) -->
cv_5v4
2020.02.28                                                                        Functional Description of the Clock Manager          3-5



      Functional Description of the Clock Manager
      Clock Manager Building Blocks
      PLLs
                   The clock manager contains three PLLs: PLL 0 (main), PLL 1 (peripherals), and SDRAM. These PLLs
                   generate the majority of clocks in the HPS. There is no phase control between the clocks generated by the
                   three PLLs.
                   Each PLL has the following features:
                   • Phase detector and output lock signal generation
                   • Registers to set VCO frequency
                     • (M) Multiplier range is 1 to 4096
                     • (N) Divider range is 1 to 64
                   • Six post-scale counters (C0-C5) with a range of 1 to 512
                   • PLL can be enabled to bypass all outputs to the osc1_clk clock for glitch-free transitions
                   The SDRAM PLL has the following additional feature:
                   • Phase shift of 1/8 per step
                      • Phase shift range is 0 to 7

      FREF, FVCO, and FOUT Equations
      Figure 3-2: PLL Block Diagram

                   Values listed for M, N, and C are actually one greater than the values stored in the CSRs.

                                        FREF                                                                                  FOUT
             FIN                                                    FVCO
                              N                                             Phase Shift          C0 Divide             0
                                                                                                                                     CLKOUT0
                           (1 - 64)            PFD            VCO          (1/8 Per Step)       (1 - 512) × K          1
                                                                                                                              FOUT
                                                                            Phase Shift          C1 Divide             0
                                                                                                                                     CLKOUT1
                                      FFB                                  (1/8 Per Step)       (1 - 512) × K          1
                                                         M
                                                     (1 - 4096)                                                               FOUT
                                                                            Phase Shift          C2 Divide             0
                                                                                                                                     CLKOUT2
                                                                           (1/8 Per Step)       (1 - 512) × K          1
                                                                                                                              FOUT
                                                                            Phase Shift          C3 Divide             0
                                                                                                                                     CLKOUT3
                                                                           (1/8 Per Step)        (1 - 512)             1
                                                                                                                              FOUT
                                                                            Phase Shift          C4 Divide             0
                                                                                                                                     CLKOUT4
                                                                           (1/8 Per Step)        (1 - 512)             1
                                                                                                                              FOUT
                                                                            Phase Shift          C5 Divide             0
                                                                                                                                     CLKOUT5
                                                                           (1/8 Per Step)        (1 - 512)             1
                     PLL Bypass Path
                                                                                                                     Bypass
                                                                                                                    Multiplexer



                    FREF = FIN / N

 Clock Manager                                                                                                             Altera Corporation

         Send Feedback
<!-- p.3-6 (pdf 66) -->
                                                                                                                             cv_5v4
     3-6         FREF, FVCO, and FOUT Equations                                                                           2020.02.28

                  FVCO = FREF × M = FIN × M/N
                  FOUT = FVCO / (Ci × K) = FREF × M/ (Ci× K) = (FIN × M)/ (N × Ci × K)


      Table 3-2: FREF, FVCO, and FOUT Equation variables
                Variable                              Value                                         Description
           FVC                   = VCO frequency                                  -
           FIN                   = Input frequency                                -
           FREF                  = Reference frequency                            -

           Ci                    = Post-scale counter                             i is 0-5 for each of the six counters

           K                     = Internal post-scale counter in main PLL        reset values are K = 2 for C0 K=4 for C1
                                                                                  and C2
           M                     = numer + 1                                      Part of clock feedback path. VCO
                                                                                  register is used to program M value.
                                                                                  (Range 1 to 4096)

           N                     = denom + 1                                      Part of input clock path. VCO register is
                                                                                  used to program N value.
                                                                                  (Range 0 to 64)


                 Note: The reset values of numer and denom are 1 so that at reset, the M value is 2 and the N value is 2.
                 The vco register is used to program the M and N values. In the table below you can see which sections of
                 the vco bit field are used to set the values of M and N.

      Table 3-3: VCO Register
                     Name                      Bit                Reset               Range                 Description
           numer                       3:15                0x1                 0 to 4095            Numerator in VCO
                                                                                                    output frequency
                                                                                                    equation.
                                                                                                    Note: Bit 15
                                                                                                          reserved.

           denom                       16:21               0x1                 0 to 63              Denominator in VCO
                                                                                                    output frequency
                                                                                                    equation.


                 Unused clock outputs should be set to a safe frequency such as 50 MHz to reduce power consumption and
                 improve system stability.
                 Related Information
                 Clock Manager Address Map and Register Definitions on page 3-23
                 For the full bit field of the vco register, refer to the Address Map and Register Definitions section.




Altera Corporation                                                                                                  Clock Manager

                                                                                                                  Send Feedback
<!-- p.3-7 (pdf 67) -->
cv_5v4
2020.02.28                                                                                              Dividers       3-7

      Dividers
                Dividers subdivide the C0-C15 clocks produced by the PLL to lower frequencies. The main PLL C0-C2
                clocks have an additional internal post-scale counter.

      Clock Gating
                Clock gating enables and disables clock signals. Refer to the Peripheral PLL Group Enable Register (en) for
                more information on what clocks can be gated.

                Related Information
                Clock Manager Address Map and Register Definitions on page 3-23

      Control and Status Registers
                The Clock Manager contains registers used to configure and observe the clock manager.

      Hardware-Managed and Software-Managed Clocks
                When changing values on clocks, the terms hardware-managed and software-managed define who is
                responsible for successful transitions. Software-managed clocks require that software manually gate any
                clock affected by the change, wait for any PLL lock if required, then ungate the clocks. Hardware-managed
                clocks use hardware to ensure that a glitch-free transition to a new clock value occurs. There are three
                hardware-managed sets of clocks in the HPS, namely, clocks generated from the main PLL outputs C0, C1,
                and C2. All other clocks in the HPS are software-managed clocks.

      Clock Groups
                The clock manager contains one clock group for each PLL and one clock group for the HPS_CLK1 pin.
                HPS_CLK1 and HPS_CLK2 are powered by the HPS reset and clock input pins power supply (VCCRSTCLK_HPS).
                For more information on VCCRSTCLK_HPS refer to the Cyclone V Device Datasheet.

      OSC1 Clock Group
                The clock in the OSC1 clock group is derived directly from the HPS_CLK1 pin. This clock is never gated or
                divided.
                HPS_clk1 is used as a PLL input and also by HPS logic that does not operate on a clock output from a PLL.


      Table 3-4: OSC1 Clock Group Clock

                   Name                      Frequency                   Clock Source                  Destination

             osc1_clk                 10 to 50 MHz                HPS_CLK1 pin                 OSC1-driven
                                                                                               peripherals. Refer to
                                                                                               "Main Clock Group
                                                                                               Clocks".


      Main Clock Group
                The main clock group consists of a PLL, dividers, and clock gating. The clocks in the main clock group are
                derived from the main PLL. The main PLL is always sourced from the HPS_CLK1 pin of the device.

 Clock Manager                                                                                              Altera Corporation

         Send Feedback
<!-- p.3-8 (pdf 68) -->
                                                                                                                          cv_5v4
     3-8         Main Clock Group                                                                                      2020.02.28

      Table 3-5: Main PLL Output Assignments

                     PLL             Output Counter          Clock Name              Frequency          Phase Shift Control

                                C0                       mpu_base_clk          osc1_clk to varies      No
                                                                               (7)


                                C1                       main_base_clk         osc1_clk to varies      No
                                                                               (7)


                                C2                       dbg_base_clk          osc1_clk/4 to mpu_      No
                                                                               base_clk/2

                                C3                       main_qspi_base_       Up to 432 MHz           No
                                                         clk
              Main
                                C4                       main_nand_            Up to 250 MHz for    No
                                                         sdmmc_base_clk        the NAND flash
                                                                               controller and up to
                                                                               200 MHz for the SD/
                                                                               MMC controller

                                C5                       cfg_h2f_user0_        osc1_clk to             No
                                                         base_clk              125 MHz for driving
                                                                               configuration and
                                                                               100 MHz for the user
                                                                               clock




                 The counter outputs from the main PLL can have their frequency further divided by programmable
                 dividers external to the PLL. Transitions to a different divide value occur on the fastest output clock, one
                 clock cycle prior to the slowest clock’s rising edge. For example the clock transitions on cycle 15 of the
                 divide-by-16 divider for the main C2 output and cycle 3 of the divide-by-4 divider for the main C0 output.
                 The following figure shows how each counter output from the main PLL can have its frequency further
                 divided by programmable post-PLL dividers. Green-colored clock gating logic is directly controlled by
                 software writing to a register. Orange-colored clock gating logic is controlled by hardware. Orange-colored
                 clock gating logic allows hardware to seamlessly transition a synchronous set of clocks, for example, all the
                 MPU subsystem clocks.




        (7)
              The maximum frequency depends on the speed grade of the device.


Altera Corporation                                                                                              Clock Manager

                                                                                                              Send Feedback
<!-- p.3-9 (pdf 69) -->
cv_5v4
2020.02.28                                                                                                                    Main Clock Group               3-9

      Figure 3-3: Main Clock Group Divide and Gating

                                                                                           Divide                                               mpu_periph_clk
                                                                                            by 4
                                                                                           Divide                                               mpu_l2_ram_clk
                              mpu_base_clk                                                  by 2
                 Main    C0                                      Clock Gate                                                                     mpu_clk
                 PLL 0
                              main_base_clk                      Clock Gate
                         C1                                                                                                      Clock Gate     l4_main_clk
                              dbg_base_clk                                                                                                      l3_main_clk
                         C2                                      Clock Gate
                                                                                           Divide                                Clock Gate     l3_mp_clk
                              main_qspi_base_clk                                          by 1 or 2
                         C3                                       To Flash                                     Divide
                                                                                                                                                l3_sp_clk
                              main_nand_sdmmc_base_clk           Controller                                   by 1 or 2
                         C4                                        Clocks                                    Divide by           Clock Gate     l4_mp_clk
                              cfg_h2f_user0_base_clk
                         C5                                                                               1, 2, 4, 8, or 16

                  periph_base_clk (from Peripheral PLL C4)
                                                                                                             Divide by           Clock Gate     l4_sp_clk
                                                                                                          1, 2, 4, 8, or 16
                                                                                          Divide by                              Clock Gate     dbg_at_clk
                                                                                          1, 2, or 4          Divide
                                                                                                                                 Clock Gate     dbg_clk
                                                                                                             by 2 or 4
                                                                                         Divide by                               Clock Gate     dbg_trace_clk
                                                                                      1, 2, 4, 8, or 16
                                                                                                                                 Clock Gate     dbg_timer_clk

                                                                                                                                 Clock Gate     cfg_clk

                                                                                                                                 Clock Gate     h2f_user0_clock



               The clocks derived from main PLL C0-C2 outputs are hardware-managed, meaning hardware ensures that
               a clean transition occurs, and can have the following control values changed dynamically by software write
               accesses to the control registers:
               • PLL bypass
               • PLL numerator, denominator, and counters
               • External dividers
               For these registers, hardware detects that the write has occurred and performs the correct sequence to
               ensure that a glitch-free transition to the new clock value occurs. These clocks can pause during the
               transition.

      Table 3-6: Main Clock Group Clocks

                 System Clock Name                                            Frequency                                  Constraints and Notes

             mpu_clk                                         Main PLL C0                                  Clock for MPU subsystem,
                                                                                                          including CPU0 and CPU1

             mpu_l2_ram_clk                                  mpu_clk/2                                    Clock for MPU level 2 (L2) RAM




 Clock Manager                                                                                                                                Altera Corporation

         Send Feedback
<!-- p.3-10 (pdf 70) -->
                                                                                                                       cv_5v4
    3-10            Main Clock Group                                                                                2020.02.28

                     System Clock Name                        Frequency                  Constraints and Notes

                mpu_periph_clk                   mpu_clk/4                        Clock for MPU snoop control
                                                                                  unit (SCU) peripherals, such as
                                                                                  the general interrupt controller
                                                                                  (GIC)

                l3_main_clk                      Main PLL C1                      Clock for L3 main switch


                l3_mp_clk                        l3_main_clk/2                    Clock for L3 master peripherals
                                                                                  (MP) switch

                l3_sp_clk                        l3_mp_clk or l3_mp_clk/2         Clock for L3 slave peripherals
                                                                                  (SP) switch

                l4_main_clk                      Main PLL C1                      Clock for L4 main bus


                l4_mp_clk                        osc1_clk/16 to 100 MHz divided   Clock for L4 MP bus
                                                 from main PLL C1 or peripheral
                                                 PLL C4

                l4_sp_clk                        osc1_clk/16 to 100 MHz divided   Clock for L4 SP bus
                                                 from main PLL C1 or peripheral
                                                 PLL C4

                dbg_at_clk                       osc1_clk/4 to main PLL C2/2      Clock for CoreSight™ debug
                                                                                  trace bus

                dbg_trace_clk                    osc1_clk/16 to main PLL C2       Clock for CoreSight™ debug
                                                                                  Trace Port Interface Unit (TPIU)

                dbg_timer_clk                    osc1_clk to main PLL C2          Clock for the trace timestamp
                                                                                  generator

                dbg_clk                          dbg_at_clk/2 or dbg_at_clk/4     Clock for Debug Access Port
                                                                                  (DAP) and debug peripheral bus
              (8)



                main_qspi_clk                    Main PLL C3                      Quad SPI flash internal logic
                                                                                  clock

                main_nand_sdmmc_clk              Main PLL C4                      Input clock to flash controller
                                                                                  clocks block

                cfg_clk                          osc1_clk to 100_MHz divided from FPGA manager configuration
                                                 main PLL C5                      clock



        (8)
               dbg_clk must be at least twice as fast as the JTAG clock.


Altera Corporation                                                                                         Clock Manager

                                                                                                         Send Feedback
<!-- p.3-11 (pdf 71) -->
cv_5v4
2020.02.28                                                     Changing Values That Affect Main Clock Group PLL Lock      3-11


                    System Clock Name                         Frequency                         Constraints and Notes

              h2f_user0_clock                   osc1_clk to 100_MHz divided from        Auxiliary user clock to the FPGA
                                                main PLL C5                             fabric


             Changing Values That Affect Main Clock Group PLL Lock
                To change any value that affects the VCO lock of the main clock group PLL including the hardware-
                managed clocks, software must put the main PLL in bypass mode, which causes all the main PLL output
                clocks to be driven by the osc1_clk clock. Software must detect PLL lock by reading the lock status
                register prior to taking the main PLL out of bypass mode.
                Once a PLL is locked, changes to any PLL VCO frequency that are 20 percent or less do not cause the PLL
                to lose lock. Iteratively changing the VCO frequency in increments of 20 percent or less allow a slow ramp
                of the VCO base frequency without loss of lock. For example, to change a VCO frequency by 40% without
                losing lock, change the frequency by 20%, then change it again by 16.7%.

      Peripheral Clock Group
                The peripheral clock group consists of a PLL, dividers, and clock gating. The clocks in the peripheral clock
                group are derived from the peripheral PLL. The peripheral PLL can be programmed to be sourced from
                the HPS_CLK1 pin, the HPS_CLK2 pin, or the f2h_periph_ref_clk clock provided by the FPGA fabric.
                The FPGA fabric must be configured with an image that provides the f2h_periph_ref_clk before
                selecting it as the clock source. If the FPGA must be reconfigured and f2h_periph_ref_clk is being used
                by modules in the HPS, an alternate clock source must be selected prior to reconfiguring the FPGA.
                Clocks that always use the peripheral PLL output clocks as the clocks source are:
                •    emac0_clk
                •    emac1_clk
                •    usb_mp_clk
                •    spi_m_clk
                •    can0_clk
                •    can1_clk
                •    gpio_db_clk
                •    h2f_user1_clk

                In addition, clocks that may use the peripheral PLL output clocks as the clock source are:
                •    sdmmc_clk
                •    nand_clk
                •    qspi_clk
                •    l4_mp_clk
                •    l4_sp_clk

                The counter outputs from the main PLL can have their frequency further divided by external dividers.
                Transitions to a different divide value occur on the fastest output clock, one clock cycle prior to the slowest
                clock’s rising edge. For example, the clock transitions on cycle 15 of the divide-by-16 divider for the main
                C2 output and cycle 3 of the divide-by-4 divider for the C1 output.




 Clock Manager                                                                                                  Altera Corporation

         Send Feedback
<!-- p.3-12 (pdf 72) -->
                                                                                                                        cv_5v4
    3-12       Peripheral Clock Group                                                                                2020.02.28

      Table 3-7: Peripheral PLL Output Assignments

                PLL                 Output Counter         Clock Name              Frequency          Phase Shift Control

                               C0                      emac0_base_clk        Up to 250 MHz           No

                               C1                      emac1_base_clk        Up to 250 MHz           No

                               C2                      periph_qspi_          Up to 432 MHz           No
                                                       base_clk


                               C3                      periph_nand_          Up to 250 MHz for    No
                                                       sdmmc_base_clk        the NAND flash
           Peripheral                                                        controller and up to
                                                                             200 MHz for the SD/
                                                                             MMC controller

                               C4                      periph_base_          Up to 240 MHz for       No
                                                       base_clk              the SPI masters and
                                                                             up to 200 MHz for
                                                                             the scan manager

                               C5                      h2f_user1_base_       osc1_clk to             No
                                                       clk                   100 MHz


               The following figure shows programmable post-PLL dividers and clock gating for the peripheral clock
               group. Clock gate blocks in the diagram indicate clocks that may be gated off under software control.
               Software is expected to gate these clocks off prior to changing any PLL or divider settings that might create
               incorrect behavior on these clocks.




Altera Corporation                                                                                            Clock Manager

                                                                                                            Send Feedback
<!-- p.3-13 (pdf 73) -->
cv_5v4
2020.02.28                                                                              Peripheral Clock Group            3-13

      Figure 3-4: Peripheral Clock Group Divide and Gating


               Peripheral C0 emac0_base_clk                                           Clock Gate            emac0_clk
                 PLL 1
                             emac1_base_clk
                          C1                                                          Clock Gate            emac1_clk
                             periph_qspi_base_clk
                          C2                                                          To Flash Controller Clocks
                             periph_nand_sdmmc_base_clk
                          C3                                                          To Flash Controller Clocks
                             periph_base_clk                                                                 To main PLL group
                          C4                                                                                 l4_mp_clk & l4_sp_clk
                             h2f_user1_base_clk                      Divide by                               multiplexer
                          C5                                                           Clock Gate            usb_mp_clk
                                                                  1, 2, 4, 8, or 16
                                                                     Divide by
                                                                                      Clock Gate            spi_m_clk
                                                                  1, 2, 4, 8, or 16
                                                                     Divide by
                                                                                      Clock Gate            can0_clk
                                                                  1, 2, 4, 8, or 16
                                                                     Divide by        Clock Gate            can1_clk
                                                                  1, 2, 4, 8, or 16
                                                                      24-Bit          Clock Gate            gpio_db_clk
                                                                      Divider

                                                                                      Clock Gate            h2f_user1_clock


      Table 3-8: Peripheral Clock Group Clocks

             System Clock Name               Frequency               Divided From                  Constraints and Notes

             usb_mp_clk             Up to 200 MHz             Peripheral PLL C4               Clock for USB


             spi_m_clk              Up to 240 MHz for the SPI Peripheral PLL C4               Clock for L4 SPI master
                                    masters and up to                                         bus and scan manager
                                    200 MHz for the scan
                                    manager

             emac0_clk              Up to 250 MHz             Peripheral PLL C0               EMAC0 clock. The
                                                                                              250 MHz clock is
                                                                                              divided internally by
                                                                                              the EMAC into the
                                                                                              typical 125/25/2.5 MHz
                                                                                              speeds for 1000/100/
                                                                                              10 Mbps operation.




 Clock Manager                                                                                                Altera Corporation

         Send Feedback
<!-- p.3-14 (pdf 74) -->
                                                                                                                          cv_5v4
    3-14       Flash Controller Clocks                                                                                 2020.02.28

           System Clock Name                    Frequency                   Divided From            Constraints and Notes

            emac1_clk                    Up to 250 MHz                Peripheral PLL C1          EMAC1 clock
                                                                                                 The 250 MHz clock is
                                                                                                 divided internally by
                                                                                                 the EMAC into the
                                                                                                 typical 125/25/2.5 MHz
                                                                                                 speeds for 1000/100/
                                                                                                 10 Mbps operation.

            l4_mp_clk                    Up to 100 MHz                Main PLL C1 or peripheral Clock for L4 master
                                                                      PLL C4                    peripheral bus

            l4_sp_clk                    Up to 100 MHz                Main PLL C1 or peripheral Clock for L4 slave
                                                                      PLL C4                    peripheral bus

            can0_clk                     Up to 100 MHz                Peripheral PLL C4          Controller area
                                                                                                 network (CAN)
                                                                                                 controller 0 clock

            can1_clk                     Up to 100 MHz                Peripheral PLL C4          CAN controller 1 clock


            gpio_db_clk                  Up to 1 MHz                  Peripheral PLL C4          Used to debounce
                                                                                                 GPIO0, GPIO1, and
                                                                                                 GPIO2

            h2f_user1_clock              Peripheral PLL C5            Peripheral PLL C5          Auxiliary user clock to
                                                                                                 the FPGA fabric


           Flash Controller Clocks
               Flash memory peripherals can be driven by the main PLL, the peripheral PLL, or from clocks provided by
               the FPGA fabric.
      Figure 3-5: Flash Peripheral Clock Divide and Gating

                         f2h_periph_ref_clk
               main_nand_sdmmc_base_clk                  Clock Gate                                             sdmmc_clk
              periph_nand_sdmmc_base_clk
                                                                                                                nand_x_clk
                         f2h_periph_ref_clk
               main_nand_sdmmc_base_clk                  Clock Gate            Divide by 4     Clock Gate       nand_clk
              periph_nand_sdmmc_base_clk
                        f2h_periph_ref_clk
                       main_qspi_base_clk                Clock Gate                                             qspi_clk
                      periph_qspi_base_clk




Altera Corporation                                                                                              Clock Manager

                                                                                                              Send Feedback
<!-- p.3-15 (pdf 75) -->
cv_5v4
2020.02.28                                                                                SDRAM Clock Group       3-15

      Table 3-9: Flash Controller Clocks

             System Clock Name                 Freq                   Divided From            Constraints and Notes
                                              uency

              qspi_clk              Up to 432 MHz               Peripheral PLL C2, main     Clock for quad SPI,
                                                                PLL C3, or f2h_periph_      typically 108 and
                                                                ref_clk                     80 MHz

              nand_x_clk            Up to 250 MHz               Peripheral PLL C3, main     NAND flash controller
                                                                PLL C4, or f2h_periph_      master and slave clock
                                                                ref_clk


              nand_clk              nand_x_clk/4                Peripheral PLL C3, main     Main clock for NAND
                                                                PLL C4, or f2h_periph_      flash controller, sets
                                                                ref_clk                     base frequency for
                                                                                            NAND transactions

              sdmmc_clk             Up to 200 MHz               Peripheral PLL C3, main     • Less than or equal
                                                                PLL C4, or f2h_periph_        to memory
                                                                ref_clk                       maximum operating
                                                                                              frequency
                                                                                            • 45% to 55% duty
                                                                                              cycle
                                                                                            • Typical frequencies
                                                                                              are 25 and 50 MHz
                                                                                            • SD/MMC has a
                                                                                              subclock tree
                                                                                              divided down from
                                                                                              this clock


             SDRAM Clock Group
                The SDRAM clock group consists of a PLL and clock gating. The clocks in the SDRAM clock group are
                derived from the SDRAM PLL. The SDRAM PLL can be programmed to be sourced from the HPS_CLK1
                pin, the HPS_CLK2 pin, or the f2h_sdram_ref_clk clock provided by the FPGA fabric.
                The FPGA fabric must be configured with an image that provides the f2h_sdram_ref_clk before selecting
                it as the clock source. If the FPGA must be reconfigured and the f2h_sdram_ref_clk is the clock source
                for the SDRAM clock group, an alternate clock source must be selected prior to reconfiguring the FPGA.
                The counter outputs from the SDRAM PLL can be gated off directly under software control. The divider
                values for each clock are set by registers in the clock manager.




 Clock Manager                                                                                         Altera Corporation

         Send Feedback
<!-- p.3-16 (pdf 76) -->
                                                                                                                              cv_5v4
    3-16        SDRAM Clock Group                                                                                          2020.02.28

      Table 3-10: SDRAM PLL Output Assignments
                     PLL               Output Counter           Clock Name         Frequency             Phase Shift Control
                                      C0                                     Varies                Yes
                                                             ddr_dqs_
                                                             base_clk        (9)


                                      C1                                     ddr_dqs_base_         Yes
                                                             ddr_2x_dqs_
                                                             base_clk        clk x 2

              SDRAM
                                      C2                                     ddr_dqs_base_         Yes
                                                             ddr_dq_base_
                                                             clk             clk


                                      C5                                     osc1_clk to           Yes
                                                             h2f_user2_
                                                             base_clk        varies(9)



                The following figure shows clock gating for SDRAM PLL clock group. Clock gate blocks in the diagram
                indicate clocks which may be gated off under software control. Software is expected to gate these clocks off
                prior to changing any PLL or divider settings that might create incorrect behavior on these clocks.
      Figure 3-6: SDRAM Clock Group Divide and Gating


                                  SDRAM C0 ddr_dqs_base_clk                        Clock Gate      ddr_dqs_clk
                                   PLL
                                           ddr_2x_dqs_base_clk
                                        C1                                         Clock Gate      ddr_2x_dqs_clk
                                              ddr_dq_base_clk
                                         C2                                        Clock Gate      ddr_dq_clk
                                         C3         Unused
                                         C4          Unused
                                              h2f_user2_base_clk
                                         C5                                        Clock Gate      h2f_user2_clock



                The SDRAM PLL output clocks can be phase shifted in real time in increments of 1/8 the VCO frequency.
                Maximum number of phase shift increments is 4096.

      Table 3-11: SDRAM Clock Group Clocks

                           Name                                 Frequency                        Constraints and Notes

              ddr_dqs_clk                       SDRAM PLL C0                              Clock for MPFE, single-port
                                                                                          controller, CSR access, and PHY




        (9)
              The maximum frequency depends on the speed grade of the device.


Altera Corporation                                                                                                   Clock Manager

                                                                                                                 Send Feedback
<!-- p.3-17 (pdf 77) -->
cv_5v4
2020.02.28                                                                                                  Resets      3-17


                       Name                                  Frequency                         Constraints and Notes

             ddr_2x_dqs_clk                    SDRAM PLL C1                            Clock for PHY


             ddr_dq_clk                        SDRAM PLL C2                            Clock for PHY


             h2f_user2_clock                   SDRAM PLL C5                            Auxiliary user clock to the FPGA
                                                                                       fabric


      Resets
      Cold Reset
               Cold reset places the hardware-managed clocks into safe mode, the software-managed clocks into their
               default state, and asynchronously resets all registers in the clock manager.

               Related Information
               Safe Mode on page 3-17

      Warm Reset
               Registers in the clock manager control how the clock manager responds to warm reset. Typically, software
               places the clock manager into a safe state in order to generate a known set of clocks for the ROM code to
               boot the system. The behavior of the system on warm reset as a whole, including how the FPGA fabric,
               boot code, and debug systems are configured to behave, must be carefully considered when choosing how
               the clock manager responds to warm reset.
               The reset manager can request that the clock manager go into safe mode as part of the reset manager’s
               warm reset sequence. Before asserting safe mode to the clock manager, the reset manager ensures that the
               reset signal is asserted to all modules that receive warm reset.

               Related Information
               Reset Manager on page 4-1
               For more information, refer to “Reset Sequencing” in the Reset Manager chapter.

      Safe Mode
               Safe mode is enabled in the HPS by a cold reset. Also, if the ensfmdwr bit in the ctrl register is set, clock
               manager will respond to the Safe Mode request from Reset Manager on a warm reset and sets the Safe
               Mode bit. No other control register bits are affected by the safe mode request from the Reset Manager.
               Note: By default the preloader generated by the SoC EDS tool sets the ensfmdwr bit after bringing the
                     clocks out from reset. In order to ensure the stability of the system, Intel recommends that you do
                     not clear the ensfmdwr bit during any of the later HPS boot stages.
               When safe mode is enabled, the main PLL hardware-managed clocks (C0-C2) are bypassed to osc1_clk
               clock and are directly generated from osc1_clk. While in safe mode, clock manager register settings,
               which control clock behavior, are not changed. However, the hardware bypasses these settings and uses
               safe, default settings.


 Clock Manager                                                                                                Altera Corporation

         Send Feedback
<!-- p.3-18 (pdf 78) -->
                                                                                                                          cv_5v4
    3-18       Interrupts                                                                                              2020.02.28

               The hardware-managed clocks are forced to their safe mode values such that the following conditions
               occur:
               •     The hardware-managed clocks are bypassed to osc1_clk, including counters in the main PLL.
               •     Programmable dividers select the reset default values.
               •     The flash controller clocks multiplexer selects the output from the peripheral PLL.
               •     All clocks are enabled.
               A write by software is the only way to clear the safe mode bit (safemode) of the ctrl register.
               Note: Before coming out of safe mode, all registers and clocks must be configured correctly. It is possible
                     to program the clock manager in such a way that only a cold reset can return the clocks to a
                     functioning state. Intel strongly recommends using provided libraries to configure and control HPS
                     clocks.

      Interrupts
               The clock manager provides one interrupt output which is enabled using the interrupt enable register
               (intren). The interrupt is the OR of the bits in the interrupt status register (inter) that indicate lock and
               loss of lock for each of the three PLLs.


      Clock Usage By Module
               The following table lists every clock input generated by the clock manager to all modules in the HPS.
               System clock names are global for the entire HPS and system clocks with the same name are phase-aligned
               at all endpoints.

      Table 3-12: Clock Usage By Module

                     Module Name                        System Clock Name                              Use

                                                mpu_clk                               Main clock for the MPU
                                                                                      subsystem

                                                mpu_periph_clk                        Peripherals inside the MPU
                                                                                      subsystem

                                                dbg_at_clk                            Trace bus

           MPU subsystem
                                                dbg_clk                               Debug


                                                mpu_l2_ram_clk                        L2 cache and Accelerator
                                                                                      Coherency Port (ACP) ID
                                                                                      mapper

                                                l4_mp_clk                             ACP ID mapper control slave




Altera Corporation                                                                                               Clock Manager

                                                                                                             Send Feedback
<!-- p.3-19 (pdf 79) -->
cv_5v4
2020.02.28                                                      Clock Usage By Module        3-19


                    Module Name         System Clock Name                    Use

                                  l3_main_clk               L3 main switch


                                  dbg_at_clk                System Trace Macrocell (STM)
                                                            slave and Embedded Trace
                                                            Router (ETR) master
                                                            connections

                                  dbg_clk                   DAP master connection


                                  l3_mp_clk                 L3 master peripheral switch


                                  l4_mp_clk                 L4 MP bus, Secure Digital (SD) /
                                                            MultiMediaCard (MMC) master,
                                                            and EMAC masters

                                  usb_mp_clk                USB masters and slaves


                                  nand_x_clk                NAND master
             Interconnect
                                  cfg_clk                   FPGA manager configuration
                                                            data slave

                                  l3_sp_clk                 L3 slave peripheral switch


                                  l3_main_clk               L4 SPIS bus master


                                  mpu_l2_ram_clk            ACP ID mapper slave and L2
                                                            master connections

                                  osc1_clk                  L4 OSC1 bus master


                                  spi_m_clk                 L4 SPIM bus master


                                  l4_sp_clk                 L4 SP bus master


                                  l4_mp_clk                 Quad SPI bus slave

             Boot ROM             l3_main_clk               Boot ROM

             On-chip RAM          l3_main_clk               On-chip RAM



 Clock Manager                                                                     Altera Corporation

         Send Feedback
<!-- p.3-20 (pdf 80) -->
                                                                                                   cv_5v4
    3-20       Clock Usage By Module                                                            2020.02.28

                     Module Name             System Clock Name                    Use

                                       l4_main_clk               DMA

                                                                 Synchronous to the STM module
           DMA controller              dbg_at_clk


                                       l4_mp_clk                 Synchronous to the quad SPI
                                                                 flash

                                       cfg_clk                   Control block (CB) data
                                                                 interface and configuration data
           FPGA manager                                          slave

                                       l4_mp_clk                 Control slave


                                       l3_main_clk               Data slave

           HPS-to-FPGA bridge
                                       l4_mp_clk                 Global programmer's view
                                                                 (GPV) slave

                                       l3_main_clk               Data master
           FPGA-to-HPS bridge
                                       l4_mp_clk                 GPV slave

           Lightweight HPS-to-FPGA     l4_mp_clk                 GPV masters and the data and
           bridge                                                GPV slave

                                       l4_mp_clk                 Control slave
           Quad SPI flash controller
                                       qspi_clk                  Reference for serialization


                                       l4_mp_clk                 Master and slave
           SD/MMC controller
                                       sdmmc_clk                 SD/MMC internal logic


                                       l4_mp_clk                 Master


           EMAC 0                      emac0_clk                 EMAC 0 internal logic


                                       osc1_clk                  IEEE 1588 timestamp




Altera Corporation                                                                        Clock Manager

                                                                                        Send Feedback
<!-- p.3-21 (pdf 81) -->
cv_5v4
2020.02.28                                                         Clock Usage By Module       3-21


                     Module Name           System Clock Name                   Use

                                     l4_mp_clk                 Master


             EMAC 1                  emac1_clk                 EMAC 1 internal logic


                                     osc1_clk                  IEEE 1588 timestamp

             USB 0                   usb_mp_clk                Master and Slave

             USB 1                   usb_mp_clk                Master and Slave


                                     nand_x_clk                NAND high-speed master and
                                                               slave
             NAND flash controller
                                     nand_clk                  NAND flash

             OSC1 timer 0            osc1_clk                  OSC1 timer 0

             OSC1 timer 1            osc1_clk                  OSC1 timer 1

             SP timer 0              l4_sp_clk                 SP timer 0

             SP timer 1              l4_sp_clk                 SP timer 1

             I2C controller 0        l4_sp_clk                 I2C 0

             I2C controller 1        l4_sp_clk                 I2C 1

             I2C controller 2        l4_sp_clk                 I2C 2

             I2C controller 3        l4_sp_clk                 I2C 3

             UART controller 0       l4_sp_clk                 UART 0

             UART controller 1       l4_sp_clk                 UART 1




 Clock Manager                                                                       Altera Corporation

         Send Feedback
<!-- p.3-22 (pdf 82) -->
                                                                                                    cv_5v4
    3-22       Clock Usage By Module                                                             2020.02.28

                     Module Name             System Clock Name                    Use

                                       l4_sp_clk                 Slave
           CAN controller 0
                                       can0_clk                  CAN 0 controller


                                       l4_sp_clk                 Slave
           CAN controller 1
                                       can1_clk                  CAN 1 controller


                                       l4_mp_clk                 Slave
           GPIO interface 0
                                       gpio_db_clk               Debounce


                                       l4_mp_clk                 Slave
           GPIO interface 1
                                       gpio_db_clk               Debounce


                                       l4_mp_clk                 Slave
           GPIO interface 2
                                       gpio_db_clk               Debounce

           System manager              osc1_clk                  System manager


                                       l4_sp_clk                 Control slave


                                       ddr_dq_clk                Off-chip data


                                       ddr_dqs_clk               MPFE, single-port controller,
                                                                 CSRs, and PHY
           SDRAM subsystem
                                       ddr_2x_dqs_clk            Off-chip strobe data


                                       mpu_l2_ram_clk            Slave connected to MPU
                                                                 subsystem L2 cache

                                       l3_main_clk               Slave connected to L3 intercon‐
                                                                 nect

           L4 watchdog timer 0         osc1_clk                  L4 watchdog timer 0




Altera Corporation                                                                        Clock Manager

                                                                                        Send Feedback
<!-- p.3-23 (pdf 83) -->
cv_5v4
2020.02.28                                                       Clock Manager Address Map and Register Definitions      3-23


                     Module Name                         System Clock Name                               Use

             L4 watchdog timer 1                 osc1_clk                              L4 watchdog timer 1

             SPI master controller 0             spi_m_clk                             SPI master 0

             SPI master controller 1             spi_m_clk                             SPI master 1

             SPI slave controller 0              l4_main_clk                           SPI slave 0

             SPI slave controller 1              l4_main_clk                           SPI slave 1


                                                 l4_mp_clk                             System bus


                                                 dbg_clk                               Debug
             Debug subsystem
                                                 dbg_at_clk                            Trace bus


                                                 dbg_trace_clk                         Trace port


                                                 osc1_clk                              Reset manager
             Reset manager
                                                 l4_sp_clk                             Slave

             Scan manager                        spi_m_clk                             Scan manager

             Timestamp generator                 dbg_timer_clk                         Timestamp generator




      Clock Manager Address Map and Register Definitions
                 The address map and register definitions for the HPS-FPGA bridge consist of the following regions:
                 • Clock Manager Module
                 Related Information
                 • Introduction to the Hard Processor System on page 2-1
                   The base addresses of all modules are also listed in the Introduction to the Hard Processor System
                   chapter.
                 • https://www.intel.com/content/www/us/en/programmable/hps/cyclone-v/hps.html



 Clock Manager                                                                                                 Altera Corporation

         Send Feedback
<!-- p.3-24 (pdf 84) -->
                                                                                                                   cv_5v4
    3-24       Clock Manager Module Address Map                                                                 2020.02.28

      Clock Manager Module Address Map
               Registers in the Clock Manager module
               Base Address: 0xFFD04000

           Clock Manager Module

                     Register           Offset    Width Acces   Reset Value                Description
                                                          s
           ctrl on page 3-26              0x0      32    RW        0x5        Control Register
           bypass on page 3-27            0x4      32    RW        0xB        PLL Bypass Register
           inter on page 3-29             0x8      32    RW        0x0        Interrupt Status Register
           intren on page 3-31            0xC      32    RW        0x0        Interrupt Enable Register
           dbctrl on page 3-32            0x10     32    RW        0x3        Debug clock Control Register
           stat on page 3-33              0x14     32    RO        0x0        Status Register


           Main PLL Group

                     Register           Offset    Width Acces   Reset Value                Description
                                                          s
           vco on page 3-35               0x40     32    RW     0x8001000D    Main PLL VCO Control Register
           misc on page 3-37              0x44     32    RW      0x4002       Main PLL VCO Advanced
                                                                              Control Register
           mpuclk on page 3-38            0x48     32    RW        0x0        Main PLL C0 Control Register for
                                                                              Clock mpu_clk
           mainclk on page 3-39           0x4C     32    RW        0x0        Main PLL C1 Control Register for
                                                                              Clock main_clk
           dbgatclk on page 3-            0x50     32    RW        0x0        Main PLL C2 Control Register for
           40                                                                 Clock dbg_base_clk
           mainqspiclk on page            0x54     32    RW        0x3        Main PLL C3 Control Register for
           3-40                                                               Clock main_qspi_clk
           mainnandsdmmcclk on            0x58     32    RW        0x3        Main PLL C4 Control Register for
           page 3-41                                                          Clock main_nand_sdmmc_clk
           cfgs2fuser0clk on              0x5C     32    RW        0xF        Main PLL C5 Control Register for
           page 3-42                                                          Clock cfg_s2f_user0_clk
           en on page 3-42                0x60     32    RW       0x3FF       Enable Register
           maindiv on page 3-43           0x64     32    RW        0x0        Main Divide Register
           dbgdiv on page 3-45            0x68     32    RW        0x4        Debug Divide Register
           tracediv on page 3-            0x6C     32    RW        0x0        Debug Trace Divide Register
           46




Altera Corporation                                                                                        Clock Manager

                                                                                                      Send Feedback
<!-- p.3-25 (pdf 85) -->
cv_5v4
2020.02.28                                                            Clock Manager Module Address Map        3-25

                   Register          Offset   Width Acces   Reset Value                 Description
                                                      s
             l4src on page 3-47      0x70      32    RW        0x0         L4 MP SP APB Clock Source
             stat on page 3-48       0x74      32    RO        0x0         Main PLL Output Counter Reset
                                                                           Ack Status Register


             Peripheral PLL Group

                   Register          Offset   Width Acces   Reset Value                 Description
                                                      s
             vco on page 3-50        0x80      32    RW     0x8001000D     Peripheral PLL VCO Control
                                                                           Register
             misc on page 3-52       0x84      32    RW      0x4002        Peripheral PLL VCO Advanced
                                                                           Control Register
             emac0clk on page 3-     0x88      32    RW        0x1         Peripheral PLL C0 Control
             53                                                            Register for Clock emac0_clk
             emac1clk on page 3-     0x8C      32    RW        0x1         Peripheral PLL C1 Control
             54                                                            Register for Clock emac1_clk
             perqspiclk on page 3-   0x90      32    RW        0x1         Peripheral PLL C2 Control
             54                                                            Register for Clock periph_qspi_
                                                                           clk
             pernandsdmmcclk on      0x94      32    RW        0x1         Peripheral PLL C3 Control
             page 3-55                                                     Register for Clock periph_nand_
                                                                           sdmmc_clk
             perbaseclk on page 3-   0x98      32    RW        0x1         Peripheral PLL C4 Control
             56                                                            Register for Clock periph_base_
                                                                           clk
             s2fuser1clk on page     0x9C      32    RW        0x1         Peripheral PLL C5 Control
             3-56                                                          Register for Clock s2f_user1_clk
             en on page 3-57         0xA0      32    RW       0xFFF        Enable Register
             div on page 3-58        0xA4      32    RW        0x0         Divide Register
             gpiodiv on page 3-61    0xA8      32    RW        0x1         GPIO Divide Register
             src on page 3-62        0xAC      32    RW        0x15        Flash Clock Source Register
             stat on page 3-63       0xB0      32    RO        0x0         Peripheral PLL Output Counter
                                                                           Reset Ack Status Register




 Clock Manager                                                                                    Altera Corporation

         Send Feedback
<!-- p.3-26 (pdf 86) -->
                                                                                                                        cv_5v4
    3-26        ctrl                                                                                                 2020.02.28

             SDRAM PLL Group

                       Register           Offset    Width Acces      Reset Value               Description
                                                            s
             vco on page 3-65              0xC0       32      RW     0x8001000D    SDRAM PLL VCO Control
                                                                                   Register
             ctrl on page 3-67             0xC4       32      RW         0x4002    SDRAM PLL VCO Advanced
                                                                                   Control Register
             ddrdqsclk on page 3-          0xC8       32      RW          0x1      SDRAM PLL C0 Control Register
             68                                                                    for Clock ddr_dqs_clk
             ddr2xdqsclk on page           0xCC       32      RW          0x1      SDRAM PLL C1 Control Register
             3-69                                                                  for Clock ddr_2x_dqs_clk
             ddrdqclk on page 3-           0xD0       32      RW          0x1      SDRAM PLL C2 Control Register
             70                                                                    for Clock ddr_dq_clk
             s2fuser2clk on page           0xD4       32      RW          0x1      SDRAM PLL C5 Control Register
             3-71                                                                  for Clock s2f_user2_clk
             en on page 3-72               0xD8       32      RW          0xF      Enable Register
             stat on page 3-73             0xDC       32      RO          0x0      SDRAM PLL Output Counter
                                                                                   Reset Ack Status Register


             Altera Group

                       Register           Offset    Width Acces      Reset Value               Description
                                                            s
             alt_mpuclk on page 3-         0xE0       32      RW          0x1      Altera Group Main PLL C0
             74                                                                    Control Register for Clock mpu_
                                                                                   clk
             alt_mainclk on page           0xE4       32      RW          0x3      Altera Group Main PLL C1
             3-75                                                                  Control Register for Clock main_
                                                                                   clk
             alt_dbgatclk on page          0xE8       32      RW          0x3      Altera Group Main PLL C2
             3-76                                                                  Control Register for Clock dbg_
                                                                                   base_clk


      ctrl
                Contains fields that control the entire Clock Manager.


                Module Instance                    Base Address                         Register Address
             clkmgr                      0xFFD04000                        0xFFD04000


                Offset: 0x0



Altera Corporation                                                                                           Clock Manager

                                                                                                           Send Feedback
<!-- p.3-27 (pdf 87) -->
cv_5v4
2020.02.28                                                                                                        bypass       3-27

                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                 Bit Fields

             31        30       29      28   27   26     25      24      23     22      21   20      19      18         17      16

                                                                 Reserved

             15        14       13      12   11   10      9      8        7     6       5     4      3        2         1       0

                                                    Reserved                                                ensfm Reser      safemode
                                                                                                             dwr   ved
                                                                                                                              RW 0x1
                                                                                                             RW
                                                                                                            0x1



             ctrl Fields

             Bit                     Name                                 Description                             Access     Reset
             2       ensfmdwr                     When set the Clock Manager will respond to a Safe                RW          0x1
                                                  Mode request from the Reset Manager on a warm
                                                  reset by setting the Safe Mode bit. When clear the
                                                  clock manager will not set the Safe Mode bit on a
                                                  warm reset This bit is cleared on a cold reset. Warm
                                                  reset has no effect on this bit.
                                                  By default, this bit is set by the preloader during the
                                                  initial boot up stage. Intel recommends that you do
                                                  not clear this bit during any of the later HPS boot
                                                  stages.

             0       safemode                     When set the Clock Manager is in Safe Mode. In Safe              RW          0x1
                                                  Mode Clock Manager register settings defining clock
                                                  behavior are ignored and clocks are set to a Safe Mode
                                                  state.In Safe Mode all clocks with the optional
                                                  exception of debug clocks, are directly generated from
                                                  the EOSC1 clock input, all PLLs are bypassed, all
                                                  programmable dividers are set to 1 and all clocks are
                                                  enabled. This bit should only be cleared when clocks
                                                  have been correctly configured This field is set on a
                                                  cold reset and optionally on a warm reset and may
                                                  not be set by SW.


      bypass
                   Contains fields that control bypassing each PLL.


                        Module Instance                                Base Address                         Register Address
             clkmgr                                    0xFFD04000                                    0xFFD04004


 Clock Manager                                                                                                      Altera Corporation

         Send Feedback
<!-- p.3-28 (pdf 88) -->
                                                                                                                                  cv_5v4
    3-28         bypass                                                                                                        2020.02.28

                 Offset: 0x4
                 Access: RW
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.

                                                                Bit Fields

           31         30       29      28   27    26      25    24      23     22      21    20    19        18         17      16

                                                                Reserved

           15         14       13      12   11    10      9     8        7     6       5     4      3        2          1       0

                                             Reserved                                       perpl perpl sdrpl sdrpl          mainpll
                                                                                            lsrc    l    lsrc   l
                                                                                                                              RW 0x1
                                                                                             RW     RW     RW         RW
                                                                                            0x0    0x1    0x0        0x1



           bypass Fields

           Bit                      Name                                 Description                              Access      Reset
           4         perpllsrc                   This bit defines the bypass source for Peripheral PLL.            RW          0x0
                                                 When changing fields that affect VCO lock the PLL
                                                 must be bypassed and this bit must be set to OSC1_
                                                 CLK. The reset value for this bit is applied on a cold
                                                 reset. Warm reset has no effect on this bit.

                                                       Value                  Description
                                                  0x0          Select EOSC1
                                                  0x1          Select PLL Input Mux

           3         perpll                      When set, causes the Peripheral PLL VCO and                       RW          0x1
                                                 counters to be bypassed so that all clocks generated by
                                                 the Peripheral PLL are directly driven from either
                                                 eosc1_clk or the Peripheral PLL input clock. The
                                                 bypass clock source for Peripheral PLL is determined
                                                 by the Peripheral PLL Bypass Source Register bit. The
                                                 reset value for this bit is applied on a cold reset. Warm
                                                 reset has no effect on this bit.




Altera Corporation                                                                                                       Clock Manager

                                                                                                                     Send Feedback
<!-- p.3-29 (pdf 89) -->
cv_5v4
2020.02.28                                                                                                       inter      3-29

             Bit                 Name                                     Description                          Access     Reset
             2        sdrpllsrc                    This bit defines the bypass source forSDRAM PLL.              RW        0x0
                                                   When changing fields that affect VCO lock the PLL
                                                   must be bypassed and this bit must be set to OSC1_
                                                   CLK. The reset value for this bit is applied on a cold
                                                   reset. Warm reset has no effect on this bit.

                                                       Value                    Description
                                                    0x0          Select EOSC1
                                                    0x1          Select PLL Input Mux

             1        sdrpll                       When set, causes the SDRAM PLL VCO and counters               RW        0x1
                                                   to be bypassed so that all clocks generated by the
                                                   SDRAM PLL are directly driven from either eosc1_
                                                   clk or the SDRAM PLL input clock. The bypass clock
                                                   source for SDRAM PLL is determined by the SDRAM
                                                   PLL Bypass Source Register bit. The reset value for
                                                   this bit is applied on a cold reset. Warm reset has no
                                                   effect on this bit.

             0        mainpll                      When set, causes the Main PLL VCO and counters to             RW        0x1
                                                   be bypassed so that all clocks generated by the Main
                                                   PLL are directly driven from the Main PLL input
                                                   clock. The bypass source for Main PLL is the external
                                                   eosc1_clk. The reset value for this bit is applied on a
                                                   cold reset. Warm reset has no effect on this bit.


      inter
                   Contains fields that indicate the PLL lock status. Fields are only reset by a cold reset.


                        Module Instance                         Base Address                         Register Address
             clkmgr                                       0xFFD04000                    0xFFD04008


                   Offset: 0x8
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.




 Clock Manager                                                                                                    Altera Corporation

         Send Feedback
<!-- p.3-30 (pdf 90) -->
                                                                                                                                 cv_5v4
    3-30         inter                                                                                                        2020.02.28

                                                                Bit Fields

           31            30   29      28   27   26     25      24       23     22      21   20     19       18         17      16

                                                               Reserved

           15            14   13      12   11   10      9      8         7     6       5    4       3       2          1       0

                               Reserved                      sdrpl perpl mainp sdrpl perpl mainp sdrpl perpl                mainplla
                                                             llock llock llloc llost llost lllos lachi lachi                 chieved
                                                               ed    ed   ked                t    eved eved
                                                                                 RW    RW                                    RW 0x0
                                                               RO    RO    RO   0x0   0x0    RW     RW   RW
                                                              0x0   0x0   0x0               0x0    0x0  0x0



           inter Fields

           Bit                     Name                                  Description                             Access      Reset
           8         sdrplllocked               If 1, the SDRAM PLL is currently locked. If 0, the                RO          0x0
                                                SDRAM PLL is currently not locked.

           7         perplllocked               If 1, the Peripheral PLL is currently locked. If 0, the           RO          0x0
                                                Peripheral PLL is currently not locked.

           6         mainplllocked              If 1, the Main PLL is currently locked. If 0, the Main            RO          0x0
                                                PLL is currently not locked.

           5         sdrplllost                 If 1, the SDRAM PLL has lost lock at least once since             RW          0x0
                                                this bit was cleared. If 0, the SDRAM PLL has not lost
                                                lock since this bit was cleared.

           4         perplllost                 If 1, the Peripheral PLL has lost lock at least once              RW          0x0
                                                since this bit was cleared. If 0, the Peripheral PLL has
                                                not lost lock since this bit was cleared.

           3         mainplllost                If 1, the Main PLL has lost lock at least once since this         RW          0x0
                                                bit was cleared. If 0, the Main PLL has not lost lock
                                                since this bit was cleared.

           2         sdrpllachieved             If 1, the SDRAM PLL has achieved lock at least once               RW          0x0
                                                since this bit was cleared. If 0, the SDRAM PLL has
                                                not achieved lock since this bit was cleared.

           1         perpllachieved             If 1, the Peripheral PLL has achieved lock at least once          RW          0x0
                                                since this bit was cleared. If 0, the Peripheral PLL has
                                                not achieved lock since this bit was cleared.

           0         mainpllachieved            If 1, the Main PLL has achieved lock at least once                RW          0x0
                                                since this bit was cleared. If 0, the Main PLL has not
                                                achieved lock since this bit was cleared.




Altera Corporation                                                                                                      Clock Manager

                                                                                                                    Send Feedback
<!-- p.3-31 (pdf 91) -->
cv_5v4
2020.02.28                                                                                                               intren      3-31

      intren
                   Contain fields that enable the interrupt. Fields are only reset by a cold reset.


                        Module Instance                              Base Address                          Register Address
             clkmgr                                           0xFFD04000                      0xFFD0400C


                   Offset: 0xC
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                       Bit Fields

             31        30        29      28    27        26     25     24      23     22      21    20      19     18         17      16

                                                                       Reserved

             15        14        13      12    11        10     9      8        7     6        5    4        3     2          1       0

                                              Reserved                                     sdrpl perpl mainp sdrpl perpl           mainplla
                                                                                           llost llost lllos lachi lachi            chieved
                                                                                                          t   eved eved
                                                                                             RW    RW                               RW 0x0
                                                                                            0x0   0x0    RW     RW   RW
                                                                                                        0x0    0x0  0x0



             intren Fields

             Bit                      Name                                      Description                             Access     Reset
             5        sdrplllost                     When set to 1, the SDRAM PLL lost lock bit is ORed                  RW          0x0
                                                     into the Clock Manager interrupt output. When set to
                                                     0 the SDRAM PLL lost lock bit is not ORed into the
                                                     Clock Manager interrupt output.

             4        perplllost                     When set to 1, the Peripheral PLL lost lock bit is                  RW          0x0
                                                     ORed into the Clock Manager interrupt output.
                                                     When set to 0 the Peripheral PLL lost lock bit is not
                                                     ORed into the Clock Manager interrupt output.

             3        mainplllost                    When set to 1, the Main PLL lost lock bit is ORed into              RW          0x0
                                                     the Clock Manager interrupt output. When set to 0
                                                     the Main PLL lost lock bit is not ORed into the Clock
                                                     Manager interrupt output.

             2        sdrpllachieved                 When set to 1, the SDRAM PLL achieved lock bit is                   RW          0x0
                                                     ORed into the Clock Manager interrupt output.
                                                     When set to 0 the SDRAM PLL achieved lock bit is
                                                     not ORed into the Clock Manager interrupt output.


 Clock Manager                                                                                                            Altera Corporation

         Send Feedback
<!-- p.3-32 (pdf 92) -->
                                                                                                                               cv_5v4
    3-32         dbctrl                                                                                                     2020.02.28

           Bit                     Name                                    Description                         Access      Reset
           1         perpllachieved             When set to 1, the Peripheral PLL achieved lock bit is          RW          0x0
                                                ORed into the Clock Manager interrupt output.
                                                When set to 0 the Peripheral PLL achieved lock bit is
                                                not ORed into the Clock Manager interrupt output.

           0         mainpllachieved            When set to 1, the Main PLL achieved lock bit is                RW          0x0
                                                ORed into the Clock Manager interrupt output.
                                                When set to 0 the Main PLL achieved lock bit is not
                                                ORed into the Clock Manager interrupt output.


      dbctrl
                 Contains fields that control the debug clocks.


                      Module Instance                                   Base Address                     Register Address
           clkmgr                                     0xFFD04000                                   0xFFD04010


                 Offset: 0x10
                 Access: RW
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.

                                                                  Bit Fields

           31         30      29      28   27    26     25       24       23     22      21   20   19     18         17      16

                                                                 Reserved

           15         14      13      12   11    10     9         8        7     6       5    4    3      2          1       0

                                                      Reserved                                                   ensfm    stayosc1
                                                                                                                  dwr
                                                                                                                           RW 0x1
                                                                                                                   RW
                                                                                                                  0x1




Altera Corporation                                                                                                    Clock Manager

                                                                                                                  Send Feedback
<!-- p.3-33 (pdf 93) -->
cv_5v4
2020.02.28                                                                                                            stat     3-33

             dbctrl Fields

             Bit                     Name                                   Description                            Access     Reset
             1       ensfmdwr                     When this bit is set the debug clocks will be affected            RW         0x1
                                                  by the assertion of Safe Mode on a warm reset if Stay
                                                  OSC1 is not set. When this bit is clear the debug
                                                  clocks will not be affected by the assertion of Safe
                                                  Mode on a warm reset. If Debug Clocks are in Safe
                                                  Mode they are taken out of Safe Mode when the Safe
                                                  Mode bit is cleared independent of this bit. The reset
                                                  value of this bit is applied on a cold reset; warm reset
                                                  has no effect on this bit.

             0       stayosc1                     When this bit is set the debug root clock (Main PLL               RW         0x1
                                                  C2 output) will always be bypassed to the EOSC1_clk
                                                  independent of any other clock manager settings.
                                                  When clear the debug source will be a function of
                                                  register settings in the clock manager. Clocks affected
                                                  by this bit are dbg_at_clk, dbg_clk, dbg_trace_clk,
                                                  and dbg_timer_clk. The reset value for this bit is
                                                  applied on a cold reset. Warm reset has no effect on
                                                  this bit.


      stat
                   Provides status of Hardware Managed Clock transition State Machine.


                        Module Instance                                  Base Address                        Register Address
             clkmgr                                    0xFFD04000                                   0xFFD04014


                   Offset: 0x14
                   Access: RO
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                   Bit Fields

             31        30       29      28   27   26     25        24      23     22      21   20   19        18         17     16

                                                                   Reserved

             15        14       13      12   11   10      9        8        7     6       5    4     3        2          1      0

                                                              Reserved                                                         busy
                                                                                                                              RO 0x0




 Clock Manager                                                                                                       Altera Corporation

         Send Feedback
<!-- p.3-34 (pdf 94) -->
                                                                                                                            cv_5v4
    3-34         Main PLL Group Register Descriptions                                                                    2020.02.28

           stat Fields

           Bit                  Name                                    Description                          Access     Reset
           0         busy                         This read only bit indicates that the Hardware              RO         0x0
                                                  Managed clock's state machine is active. If the state
                                                  machine is active, then the clocks are in transition.
                                                  Software should poll this bit after changing the source
                                                  of internal clocks when writing to the BYPASS, CTRL
                                                  or DBCTRL registers. Immediately following writes to
                                                  any of these registers, SW should wait until this bit is
                                                  IDLE before proceeding with any other register writes
                                                  in the Clock Manager. The reset value of this bit is
                                                  applied on a cold reset; warm reset has no effect on
                                                  this bit.

                                                        Value                   Description
                                                  0x0           Clocks stable
                                                  0x1           Clocks in transition



      Main PLL Group Register Descriptions
                 Contains registers with settings for the Main PLL.
                 Offset: 0x40

                 vco on page 3-35
                 Contains settings that control the Main PLL VCO. The VCO output frequency is the input frequency
                 multiplied by the numerator (M+1) and divided by the denominator (N+1). The VCO input clock source
                 is always eosc1_clk. Fields are only reset by a cold reset.
                 misc on page 3-37
                 Contains VCO control signals and other PLL control signals need to be controllable through register.
                 Fields are only reset by a cold reset.
                 mpuclk on page 3-38
                 Contains settings that control clock mpu_clk generated from the C0 output of the Main PLL. Only reset by
                 a cold reset.
                 mainclk on page 3-39
                 Contains settings that control clock main_clk generated from the C1 output of the Main PLL. Only reset
                 by a cold reset.
                 dbgatclk on page 3-40
                 Contains settings that control clock dbg_base_clk generated from the C2 output of the Main PLL. Only
                 reset by a cold reset.
                 mainqspiclk on page 3-40
                 Contains settings that control clock main_qspi_clk generated from the C3 output of the Main PLL. Only
                 reset by a cold reset.




Altera Corporation                                                                                                 Clock Manager

                                                                                                                Send Feedback
<!-- p.3-35 (pdf 95) -->
cv_5v4
2020.02.28                                                                                                      vco      3-35

                   mainnandsdmmcclk on page 3-41
                   Contains settings that control clock main_nand_sdmmc_clk generated from the C4 output of the Main
                   PLL. Only reset by a cold reset.
                   cfgs2fuser0clk on page 3-42
                   Contains settings that control clock cfg_s2f_user0_clk generated from the C5 output of the Main PLL.
                   Platform Designer (Standard) and user documentation refer to cfg_s2f_user0_clk as cfg_h2f_user0_clk.
                   Only reset by a cold reset.
                   en on page 3-42
                   Contains fields that control clock enables for clocks derived from the Main PLL. 1: The clock is enabled. 0:
                   The clock is disabled. Fields are only reset by a cold reset.
                   maindiv on page 3-43
                   Contains fields that control clock dividers for main clocks derived from the Main PLL Fields are only reset
                   by a cold reset.
                   dbgdiv on page 3-45
                   Contains fields that control clock dividers for debug clocks derived from the Main PLL Fields are only
                   reset by a cold reset.
                   tracediv on page 3-46
                   Contains a field that controls the clock divider for the debug trace clock derived from the Main PLL Only
                   reset by a cold reset.
                   l4src on page 3-47
                   Contains fields that select the clock source for L4 MP and SP APB interconnect Fields are only reset by a
                   cold reset.
                   stat on page 3-48
                   Contains Output Clock Counter Reset acknowledge status.

             vco
                   Contains settings that control the Main PLL VCO. The VCO output frequency is the input frequency
                   multiplied by the numerator (M+1) and divided by the denominator (N+1). The VCO input clock source
                   is always eosc1_clk. Fields are only reset by a cold reset.


                        Module Instance                              Base Address                       Register Address
             clkmgr                                    0xFFD04000                                  0xFFD04040


                   Offset: 0x40
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.




 Clock Manager                                                                                                 Altera Corporation

         Send Feedback
<!-- p.3-36 (pdf 96) -->
                                                                                                                                   cv_5v4
    3-36         vco                                                                                                            2020.02.28

                                                               Bit Fields

           31          30   29      28    27   26       25    24       23     22      21    20      19        18         17      16

      regextse                      outreset                 outre     Reserved                          denom
          l                                                  setal
                                     RW 0x0                                                              RW 0x1
                                                               l
        RW 0x1
                                                               RW
                                                              0x0

           15          14   13      12    11   10       9      8        7     6       5      4      3         2          1       0

                                                    numer                                                 pwrdn        en     bgpwrdn
                                                    RW 0x1                                                  RW         RW      RW 0x1
                                                                                                           0x1        0x0



           vco Fields

           Bit                   Name                                   Description                                Access      Reset
           31        regextsel                 If set to '1', the external regulator is selected for the            RW          0x1
                                               PLL. If set to '0', the internal regulator is slected. It is
                                               strongly recommended to select the external regulator
                                               while the PLL is not enabled (in reset), and then
                                               disable the external regulater once the PLL becomes
                                               enabled. Software should simulateously update the
                                               'Enable' bit and the 'External Regulator Input Select'
                                               in the same write access to the VCO register. When
                                               the 'Enable' bit is clear, the 'External Regulator Input
                                               Select' should be set, and vice versa. The reset value of
                                               this bit is applied on a cold reset; warm reset has no
                                               effect on this bit.

        30:25        outreset                  Resets the individual PLL output counter. For                        RW          0x0
                                               software to change the PLL output counter without
                                               producing glitches on the respective clock, SW must
                                               set the VCO register respective Output Counter Reset
                                               bit. Software then polls the respective Output Counter
                                               Reset Acknowledge bit in the Output Counter Reset
                                               Ack Status Register. Software then writes the
                                               appropriate counter register, and then clears the
                                               respective VCO register Output Counter Reset bit.
                                               LSB 'outreset[0]' corresponds to PLL output clock C0,
                                               etc. If set to '1', reset output divider, no clock output
                                               from counter. If set to '0', counter is not reset. The
                                               reset value of this bit is applied on a cold reset; warm
                                               reset has no effect on this bit.




Altera Corporation                                                                                                        Clock Manager

                                                                                                                      Send Feedback
<!-- p.3-37 (pdf 97) -->
cv_5v4
2020.02.28                                                                                                       misc      3-37

             Bit                  Name                                  Description                           Access     Reset
             24      outresetall                 Before releasing Bypass, All Output Counter Reset              RW        0x0
                                                 must be set and cleared by software for correct clock
                                                 operation. If '1', Reset phase multiplexer and all
                                                 output counter state. So that after the assertion all the
                                                 clocks output are start from rising edge align. If '0',
                                                 phase multiplexer and output counter state not reset
                                                 and no change to the phase of the clock outputs.

         21:16       denom                       Denominator in VCO output frequency equation. For              RW        0x1
                                                 incremental frequency change, if the new value lead
                                                 to less than 20% of the frequency change, this value
                                                 can be changed without resetting the PLL. The
                                                 Numerator and Denominator can not be changed at
                                                 the same time for incremental frequency changed.

         15:3        numer                       Numerator in VCO output frequency equation. Note               RW        0x1
                                                 that the valid range for this field is 0x000 to 0xFFF (0
                                                 to 4095). The most significant bit of this field is
                                                 reserved and should not be used. For incremental
                                                 frequency change, if the new value lead to less than
                                                 20% of the frequency change, this value can be
                                                 changed without resetting the PLL. The Numerator
                                                 and Denominator can not be changed at the same
                                                 time for incremental frequency changed.

             2       pwrdn                       If '1', power down analog circuitry. If '0', analog            RW        0x1
                                                 circuitry not powered down.

             1       en                          If '1', VCO is enabled. If '0', VCO is in reset.               RW        0x0

             0       bgpwrdn                     If '1', powers down bandgap. If '0', bandgap is not            RW        0x1
                                                 power down.


             misc
                Contains VCO control signals and other PLL control signals need to be controllable through register.
                Fields are only reset by a cold reset.


                        Module Instance                       Base Address                          Register Address
             clkmgr                                   0xFFD04000                      0xFFD04044


                   Offset: 0x44
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.


 Clock Manager                                                                                                   Altera Corporation

         Send Feedback
<!-- p.3-38 (pdf 98) -->
                                                                                                                                   cv_5v4
    3-38          mpuclk                                                                                                        2020.02.28

                                                                Bit Fields

            31        30       29      28   27   26     25     24       23        22     21    20      19     18         17      16

                                                                Reserved

            15        14       13      12   11   10      9      8        7           6    5    4        3     2          1       0

      Reserved       saten faste                                             bwadj                                            bwadjen
                              n
                       RW                                                    RW 0x1                                            RW 0x0
                      0x1    RW
                            0x0



            misc Fields

            Bit                     Name                                 Description                               Access      Reset
           14        saten                       Enables saturation behavior.                                       RW          0x1

           13        fasten                      Enables fast locking circuit.                                      RW          0x0

           12:1      bwadj                       Provides Loop Bandwidth Adjust value.                              RW          0x1

            0        bwadjen                     If set to 1, the Loop Bandwidth Adjust value comes                 RW          0x0
                                                 from the Loop Bandwidth Adjust field. If set to 0, the
                                                 Loop Bandwidth Adjust value equals the M field
                                                 divided by 2 value of the VCO Control Register. The
                                                 M divided by 2 is the upper 12 bits (12:1) of the M
                                                 field in the VCO register.


            mpuclk
              Contains settings that control clock mpu_clk generated from the C0 output of the Main PLL. Only reset by
              a cold reset.


                       Module Instance                       Base Address                             Register Address
            clkmgr                                    0xFFD04000                         0xFFD04048


                  Offset: 0x48
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.




Altera Corporation                                                                                                        Clock Manager

                                                                                                                      Send Feedback
<!-- p.3-39 (pdf 99) -->
cv_5v4
2020.02.28                                                                                                          mainclk      3-39

                                                                Bit Fields

             31        30       29      28   27   26     25     24      23     22      21    20         19     18          17     16

                                                                Reserved

             15        14       13      12   11   10     9      8        7     6        5    4           3     2           1      0

                                  Reserved                                                       cnt
                                                                                             RW 0x0



             mpuclk Fields

             Bit                     Name                                Description                                Access      Reset
             8:0     cnt                          Divides the VCO/2 frequency by the value+1 in this                  RW         0x0
                                                  field.


             mainclk
                Contains settings that control clock main_clk generated from the C1 output of the Main PLL. Only reset
                by a cold reset.


                        Module Instance                       Base Address                             Register Address
             clkmgr                                    0xFFD04000                      0xFFD0404C


                   Offset: 0x4C
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                Bit Fields

             31        30       29      28   27   26     25     24      23     22      21    20         19     18          17     16

                                                                Reserved

             15        14       13      12   11   10     9      8        7     6        5    4           3     2           1      0

                                  Reserved                                                       cnt
                                                                                             RW 0x0



             mainclk Fields

             Bit                     Name                                Description                                Access      Reset
             8:0     cnt                          Divides the VCO/4 frequency by the value+1 in this                  RW         0x0
                                                  field.



 Clock Manager                                                                                                         Altera Corporation

         Send Feedback
<!-- p.3-40 (pdf 100) -->
                                                                                                                                  cv_5v4
    3-40         dbgatclk                                                                                                      2020.02.28

           dbgatclk
              Contains settings that control clock dbg_base_clk generated from the C2 output of the Main PLL. Only
              reset by a cold reset.


                      Module Instance                       Base Address                             Register Address
           clkmgr                                    0xFFD04000                      0xFFD04050


                 Offset: 0x50
                 Access: RW
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.

                                                              Bit Fields

           31         30      29      28   27   26     25     24      23     22      21    20         19     18         17      16

                                                              Reserved

           15         14      13      12   11   10     9      8        7     6        5    4           3     2          1       0

                                Reserved                                                       cnt
                                                                                           RW 0x0



           dbgatclk Fields

           Bit                     Name                                Description                                Access      Reset
           8:0       cnt                        Divides the VCO/4 frequency by the value+1 in this                 RW          0x0
                                                field.


           mainqspiclk
              Contains settings that control clock main_qspi_clk generated from the C3 output of the Main PLL. Only
              reset by a cold reset.


                      Module Instance                       Base Address                             Register Address
           clkmgr                                    0xFFD04000                      0xFFD04054


                 Offset: 0x54
                 Access: RW
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.




Altera Corporation                                                                                                       Clock Manager

                                                                                                                     Send Feedback
<!-- p.3-41 (pdf 101) -->
cv_5v4
2020.02.28                                                                                         mainnandsdmmcclk             3-41

                                                                Bit Fields

             31        30       29      28   27   26     25     24      23     22      21    20         19     18         17     16

                                                                Reserved

             15        14       13      12   11   10     9      8        7     6        5    4           3     2          1      0

                                  Reserved                                                       cnt
                                                                                             RW 0x3



             mainqspiclk Fields

             Bit                     Name                                Description                                Access     Reset
             8:0     cnt                          Divides the VCO frequency by the value+1 in this                   RW         0x3
                                                  field.


             mainnandsdmmcclk
                Contains settings that control clock main_nand_sdmmc_clk generated from the C4 output of the Main
                PLL. Only reset by a cold reset.


                        Module Instance                       Base Address                             Register Address
             clkmgr                                    0xFFD04000                      0xFFD04058


                   Offset: 0x58
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                Bit Fields

             31        30       29      28   27   26     25     24      23     22      21    20         19     18         17     16

                                                                Reserved

             15        14       13      12   11   10     9      8        7     6        5    4           3     2          1      0

                                  Reserved                                                       cnt
                                                                                             RW 0x3



             mainnandsdmmcclk Fields

             Bit                     Name                                Description                                Access     Reset
             8:0     cnt                          Divides the VCO frequency by the value+1 in this                   RW         0x3
                                                  field.



 Clock Manager                                                                                                        Altera Corporation

         Send Feedback
<!-- p.3-42 (pdf 102) -->
                                                                                                                                   cv_5v4
    3-42         cfgs2fuser0clk                                                                                                 2020.02.28

           cfgs2fuser0clk
               Contains settings that control clock cfg_s2f_user0_clk generated from the C5 output of the Main PLL.
               Platform Designer (Standard) and user documentation refer to cfg_s2f_user0_clk as cfg_h2f_user0_clk.
               Only reset by a cold reset.


                      Module Instance                        Base Address                             Register Address
           clkmgr                                     0xFFD04000                      0xFFD0405C


                 Offset: 0x5C
                 Access: RW
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.

                                                               Bit Fields

           31         30      29      28   27    26     25     24      23     22      21    20         19     18         17      16

                                                               Reserved

           15         14      13      12   11    10     9      8        7     6        5    4           3     2          1       0

                                Reserved                                                        cnt
                                                                                            RW 0xF



           cfgs2fuser0clk Fields

           Bit                     Name                                 Description                                Access      Reset
           8:0       cnt                        Divides the VCO frequency by the value+1 in this                    RW          0xF
                                                field.


           en
                 Contains fields that control clock enables for clocks derived from the Main PLL. 1: The clock is enabled. 0:
                 The clock is disabled. Fields are only reset by a cold reset.


                      Module Instance                        Base Address                             Register Address
           clkmgr                                     0xFFD04000                      0xFFD04060


                 Offset: 0x60
                 Access: RW
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.



Altera Corporation                                                                                                        Clock Manager

                                                                                                                      Send Feedback
<!-- p.3-43 (pdf 103) -->
cv_5v4
2020.02.28                                                                                                       maindiv       3-43

                                                                Bit Fields

             31        30       29      28   27   26     25     24      23     22      21    20      19     18          17      16

                                                                Reserved

             15        14       13      12   11   10     9      8        7     6        5    4        3     2           1       0

                            Reserved                   s2fus cfgcl dbgti dbgtr dbgcl dbgat l4spc l4mpc l3mpc                 l4maincl
                                                       er0cl    k  mercl acecl    k   clk    lk    lk    lk                     k
                                                         k            k     k
                                                               RW                RW    RW    RW    RW    RW                   RW 0x1
                                                         RW   0x1    RW    RW   0x1   0x1   0x1   0x1   0x1
                                                        0x1         0x1   0x1



             en Fields

             Bit                     Name                                Description                             Access      Reset
             9       s2fuser0clk                  Enables clock s2f_user0_clk output. Platform                     RW          0x1
                                                  Designer (Standard) and user documentation refer to
                                                  s2f_user0_clk as h2f_user0_clk.

             8       cfgclk                       Enables clock cfg_clk output                                     RW          0x1

             7       dbgtimerclk                  Enables clock dbg_timer_clk output                               RW          0x1

             6       dbgtraceclk                  Enables clock dbg_trace_clk output                               RW          0x1

             5       dbgclk                       Enables clock dbg_clk output                                     RW          0x1

             4       dbgatclk                     Enables clock dbg_at_clk output                                  RW          0x1

             3       l4spclk                      Enables clock l4_sp_clk output                                   RW          0x1

             2       l4mpclk                      Enables clock l4_mp_clk output                                   RW          0x1

             1       l3mpclk                      Enables clock l3_mp_clk output                                   RW          0x1

             0       l4mainclk                    Enables clock l4_main_clk output                                 RW          0x1



             maindiv
                Contains fields that control clock dividers for main clocks derived from the Main PLL Fields are only reset
                by a cold reset.


                        Module Instance                       Base Address                          Register Address
             clkmgr                                    0xFFD04000                      0xFFD04064


                   Offset: 0x64
                   Access: RW

 Clock Manager                                                                                                      Altera Corporation

         Send Feedback
<!-- p.3-44 (pdf 104) -->
                                                                                                                                      cv_5v4
    3-44         maindiv                                                                                                           2020.02.28

                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.

                                                                Bit Fields

           31         30    29        28   27   26     25       24       23       22       21     20     19    18         17        16

                                                                Reserved

           15         14    13        12   11   10     9        8        7        6        5         4   3     2          1          0

                           Reserved                         l4spclk                     l4mpclk          l3spclk               l3mpclk
                                                              RW 0x0                    RW 0x0            RW 0x0               RW 0x0



           maindiv Fields

           Bit                   Name                                    Description                                Access        Reset
           9:7       l4spclk                    The l4_sp_clk is divided down from the periph_base_                  RW            0x0
                                                clk by the value specified in this field.

                                                      Value                            Description
                                                0x0                    Divide By 1
                                                0x1                    Divide By 2
                                                0x2                    Divide By 4
                                                0x3                    Divide By 8
                                                0x4                    Divide By 16
                                                0x5                    Reserved
                                                0x6                    Reserved
                                                0x7                    Reserved

           6:4       l4mpclk                    The l4_mp_clk is divided down from the periph_                       RW            0x0
                                                base_clk by the value specified in this field.

                                                      Value                            Description
                                                0x0                    Divide By 1
                                                0x1                    Divide By 2
                                                0x2                    Divide By 4
                                                0x3                    Divide By 8
                                                0x4                    Divide By 16
                                                0x5                    Reserved
                                                0x6                    Reserved
                                                0x7                    Reserved



Altera Corporation                                                                                                         Clock Manager

                                                                                                                       Send Feedback
<!-- p.3-45 (pdf 105) -->
cv_5v4
2020.02.28                                                                                                           dbgdiv          3-45

             Bit                     Name                                    Description                             Access         Reset
             3:2     l3spclk                       The l3_sp_clk is divided down from the l3_mp_clk by                RW             0x0
                                                   the value specified in this field.

                                                          Value                         Description
                                                   0x0                    Divide by 1
                                                   0x1                    Divide by 2

             1:0     l3mpclk                       The l3_mp_clk is divided down from the l3_main_clk                 RW             0x0
                                                   by the value specified in this field.

                                                          Value                         Description
                                                   0x0                    Divide by 1
                                                   0x1                    Divide by 2



             dbgdiv
                Contains fields that control clock dividers for debug clocks derived from the Main PLL Fields are only
                reset by a cold reset.


                        Module Instance                           Base Address                          Register Address
             clkmgr                                      0xFFD04000                        0xFFD04068


                   Offset: 0x68
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                    Bit Fields

             31        30       29      28   27    26        25     24      23     22      21    20      19     18         17         16

                                                                    Reserved

             15        14       13      12   11    10        9      8        7     6        5     4       3     2          1          0

                                                  Reserved                                                dbgclk                dbgatclk
                                                                                                          RW 0x1                 RW 0x0




 Clock Manager                                                                                                         Altera Corporation

         Send Feedback
<!-- p.3-46 (pdf 106) -->
                                                                                                                                cv_5v4
    3-46         tracediv                                                                                                    2020.02.28

           dbgdiv Fields

           Bit                     Name                                 Description                             Access      Reset
           3:2       dbgclk                     The dbg_clk is divided down from the dbg_at_clk by               RW          0x1
                                                the value specified in this field.

                                                       Value                       Description
                                                0x1                  Divide by 2
                                                0x2                  Divide by 4

           1:0       dbgatclk                   The dbg_at_clk is divided down from the C2 output                RW          0x0
                                                of the Main PLL by the value specified in this field.

                                                       Value                       Description
                                                0x0                  Divide by 1
                                                0x1                  Divide by 2
                                                0x2                  Divide by 4



           tracediv
               Contains a field that controls the clock divider for the debug trace clock derived from the Main PLL Only
               reset by a cold reset.


                      Module Instance                        Base Address                          Register Address
           clkmgr                                     0xFFD04000                      0xFFD0406C


                 Offset: 0x6C
                 Access: RW
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.

                                                               Bit Fields

           31         30      29      28   27   26      25     24      23     22      21    20      19     18         17      16

                                                               Reserved

           15         14      13      12   11   10      9      8        7     6        5     4       3     2          1       0

                                                  Reserved                                                        traceclk
                                                                                                                   RW 0x0




Altera Corporation                                                                                                     Clock Manager

                                                                                                                   Send Feedback
<!-- p.3-47 (pdf 107) -->
cv_5v4
2020.02.28                                                                                                               l4src     3-47

             tracediv Fields

             Bit                     Name                                   Description                                Access     Reset
             2:0     traceclk                     The dbg_trace_clk is divided down from the C2                         RW         0x0
                                                  output of the Main PLL by the value specified in this
                                                  field.

                                                         Value                          Description
                                                  0x0                   Divide By 1
                                                  0x1                   Divide By 2
                                                  0x2                   Divide By 4
                                                  0x3                   Divide By 8
                                                  0x4                   Divide By 16
                                                  0x5                   Reserved
                                                  0x6                   Reserved
                                                  0x7                   Reserved



             l4src
                 Contains fields that select the clock source for L4 MP and SP APB interconnect Fields are only reset by a
                 cold reset.


                        Module Instance                          Base Address                             Register Address
             clkmgr                                     0xFFD04000                         0xFFD04070


                   Offset: 0x70
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                   Bit Fields

             31        30       29      28   27   26      25       24      23      22       21    20       19     18         17     16

                                                                   Reserved

             15        14       13      12   11   10      9        8        7      6        5         4     3     2          1      0

                                                        Reserved                                                          l4sp     l4mp
                                                                                                                           RW     RW 0x0
                                                                                                                          0x0




 Clock Manager                                                                                                           Altera Corporation

         Send Feedback
<!-- p.3-48 (pdf 108) -->
                                                                                                                                     cv_5v4
    3-48          stat                                                                                                            2020.02.28

           l4src Fields

           Bit                      Name                                      Description                            Access      Reset
           1         l4sp                          Selects the source for l4_sp_clk                                   RW          0x0

                                                             Value                   Description
                                                       0x0               main_clk
                                                       0x1               periph_base_clk

           0         l4mp                          Selects the source for l4_mp_clk                                   RW          0x0

                                                             Value                   Description
                                                       0x0               main_clk
                                                       0x1               periph_base_clk



           stat
                  Contains Output Clock Counter Reset acknowledge status.


                         Module Instance                                    Base Address                       Register Address
           clkmgr                                            0xFFD04000                                 0xFFD04074


                  Offset: 0x74
                  Access: RO
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                     Bit Fields

           31            30    29      28    27        26      25    24      23     22      21     20   19      18         17      16

                                                                     Reserved

           15            14    13      12    11        10      9     8        7     6       5      4    3       2          1       0

                                            Reserved                                                    outresetack
                                                                                                             RO 0x0




Altera Corporation                                                                                                          Clock Manager

                                                                                                                        Send Feedback
<!-- p.3-49 (pdf 109) -->
cv_5v4
2020.02.28                                                                    Peripheral PLL Group Register Descriptions      3-49

             stat Fields

             Bit                  Name                                  Description                             Access      Reset
             5:0      outresetack                 These read only bits per PLL output indicate that the           RO         0x0
                                                  PLL has received the Output Reset Counter request
                                                  and has gracefully stopped the respective PLL output
                                                  clock. For software to change the PLL output counter
                                                  without producing glitches on the respective clock,
                                                  SW must set the VCO register respective Output
                                                  Counter Reset bit. Software then polls the respective
                                                  Output Counter Reset Acknowledge bit in the Output
                                                  Counter Reset Ack Status Register. Software then
                                                  writes the appropriate counter register, and then
                                                  clears the respective VCO register Output Counter
                                                  Reset bit. The reset value of this bit is applied on a
                                                  cold reset; warm reset has no effect on this bit.

                                                   Value                      Description
                                                   0x0     Idle
                                                   0x1     Output Counter Acknowledge received.



      Peripheral PLL Group Register Descriptions
                   Contains registers with settings for the Peripheral PLL.
                   Offset: 0x80

                   vco on page 3-50
                   Contains settings that control the Peripheral PLL VCO. The VCO output frequency is the input frequency
                   multiplied by the numerator (M+1) and divided by the denominator (N+1). Fields are only reset by a cold
                   reset.
                   misc on page 3-52
                   Contains VCO control signals and other PLL control signals need to be controllable through register.
                   Fields are only reset by a cold reset.
                   emac0clk on page 3-53
                   Contains settings that control clock emac0_clk generated from the C0 output of the Peripheral PLL. Only
                   reset by a cold reset.
                   emac1clk on page 3-54
                   Contains settings that control clock emac1_clk generated from the C1 output of the Peripheral PLL. Only
                   reset by a cold reset.
                   perqspiclk on page 3-54
                   Contains settings that control clock periph_qspi_clk generated from the C2 output of the Peripheral PLL.
                   Only reset by a cold reset.
                   pernandsdmmcclk on page 3-55
                   Contains settings that control clock periph_nand_sdmmc_clk generated from the C3 output of the
                   Peripheral PLL. Only reset by a cold reset.

 Clock Manager                                                                                                      Altera Corporation

         Send Feedback
<!-- p.3-50 (pdf 110) -->
                                                                                                                               cv_5v4
    3-50         vco                                                                                                        2020.02.28

                 perbaseclk on page 3-56
                 Contains settings that control clock periph_base_clk generated from the C4 output of the Peripheral PLL.
                 Only reset by a cold reset.
                 s2fuser1clk on page 3-56
                 Contains settings that control clock s2f_user1_clk generated from the C5 output of the Peripheral PLL.
                 Platform Designer (Standard) and user documentation refer to s2f_user1_clk as h2f_user1_clk. Only reset
                 by a cold reset.
                 en on page 3-57
                 Contains fields that control clock enables for clocks derived from the Peripheral PLL 1: The clock is
                 enabled. 0: The clock is disabled. Fields are only reset by a cold reset.
                 div on page 3-58
                 Contains fields that control clock dividers for clocks derived from the Peripheral PLL Fields are only reset
                 by a cold reset.
                 gpiodiv on page 3-61
                 Contains a field that controls the clock divider for the GPIO De-bounce clock. Only reset by a cold reset.
                 src on page 3-62
                 Contains fields that select the source clocks for the flash controllers. Fields are only reset by a cold reset.
                 stat on page 3-63
                 Contains Output Clock Counter Reset acknowledge status.

           vco
                 Contains settings that control the Peripheral PLL VCO. The VCO output frequency is the input frequency
                 multiplied by the numerator (M+1) and divided by the denominator (N+1). Fields are only reset by a cold
                 reset.


                       Module Instance                                  Base Address                         Register Address
           clkmgr                                       0xFFD04000                                    0xFFD04080


                 Offset: 0x80
                 Access: RW

                                                                  Bit Fields

           31          30     29    28     27     26       25    24       23           22   21   20   19      18    17          16

      regextse                      outreset                    outre           psrc                       denom
          l                                                     setal
                                     RW 0x0                                    RW 0x0                      RW 0x1
                                                                  l
        RW 0x1
                                                                  RW
                                                                 0x0

           15          14     13    12     11     10       9      8        7           6    5    4    3       2      1          0

                                                       numer                                                pwrdn   en    bgpwrdn
                                                       RW 0x1                                                 RW     RW    RW 0x1
                                                                                                             0x1    0x0




Altera Corporation                                                                                                    Clock Manager

                                                                                                                    Send Feedback
<!-- p.3-51 (pdf 111) -->
cv_5v4
2020.02.28                                                                                             vco      3-51

             vco Fields

             Bit              Name                          Description                             Access    Reset
             31    regextsel         If set to '1', the external regulator is selected for the       RW        0x1
                                     PLL. If set to '0', the internal regulator is slected. It is
                                     strongly recommended to select the external regulator
                                     while the PLL is not enabled (in reset), and then
                                     disable the external regulater once the PLL becomes
                                     enabled. Software should simulateously update the
                                     'Enable' bit and the 'External Regulator Input Select'
                                     in the same write access to the VCO register. When
                                     the 'Enable' bit is clear, the 'External Regulator Input
                                     Select' should be set, and vice versa. The reset value of
                                     this bit is applied on a cold reset; warm reset has no
                                     effect on this bit.

         30:25     outreset          Resets the individual PLL output counter. For                   RW        0x0
                                     software to change the PLL output counter without
                                     producing glitches on the respective clock, SW must
                                     set the VCO register respective Output Counter Reset
                                     bit. Software then polls the respective Output Counter
                                     Reset Acknowledge bit in the Output Counter Reset
                                     Ack Status Register. Software then writes the
                                     appropriate counter register, and then clears the
                                     respective VCO register Output Counter Reset bit.
                                     LSB 'outreset[0]' corresponds to PLL output clock C0,
                                     etc. If set to '1', reset output divider, no clock output
                                     from counter. If set to '0', counter is not reset. The
                                     reset value of this bit is applied on a cold reset; warm
                                     reset has no effect on this bit.

             24    outresetall       Before releasing Bypass, All Output Counter Reset               RW        0x0
                                     must be set and cleared by software for correct clock
                                     operation. If '1', Reset phase multiplexer and all
                                     output counter state. So that after the assertion all the
                                     clocks output are start from rising edge align. If '0',
                                     phase multiplexer and output counter state not reset
                                     and no change to the phase of the clock outputs.

         23:22     psrc              Controls the VCO input clock source. Platform                   RW        0x0
                                     Designer (Standard) and user documentation refer to
                                     f2s_periph_ref_clk as f2h_periph_ref_clk.

                                         Value                      Description
                                     0x0            eosc1_clk
                                     0x1            eosc2_clk
                                     0x2            f2s_periph_ref_clk




 Clock Manager                                                                                        Altera Corporation

         Send Feedback
<!-- p.3-52 (pdf 112) -->
                                                                                                                                    cv_5v4
    3-52          misc                                                                                                           2020.02.28

            Bit                     Name                                  Description                               Access      Reset
        21:16        denom                       Denominator in VCO output frequency equation. For                   RW          0x1
                                                 incremental frequency change, if the new value lead
                                                 to less than 20% of the frequency change, this value
                                                 can be changed without resetting the PLL. The
                                                 Numerator and Denominator can not be changed at
                                                 the same time for incremental frequency changed.

           15:3      numer                       Numerator in VCO output frequency equation. For                     RW          0x1
                                                 incremental frequency change, if the new value lead
                                                 to less than 20% of the frequency change, this value
                                                 can be changed without resetting the PLL. The
                                                 Numerator and Denominator can not be changed at
                                                 the same time for incremental frequency changed.

            2        pwrdn                       If '1', power down analog circuitry. If '0', analog                 RW          0x1
                                                 circuitry not powered down.

            1        en                          If '1', VCO is enabled. If '0', VCO is in reset.                    RW          0x0

            0        bgpwrdn                     If '1', powers down bandgap. If '0', bandgap is not                 RW          0x1
                                                 power down.


            misc
               Contains VCO control signals and other PLL control signals need to be controllable through register.
               Fields are only reset by a cold reset.


                         Module Instance                      Base Address                             Register Address
            clkmgr                                    0xFFD04000                          0xFFD04084


                  Offset: 0x84
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                 Bit Fields

            31           30    29      28   27   26      25     24       23        22     21    20      19     18         17      16

                                                                Reserved

            15           14    13      12   11   10      9       8        7           6    5    4        3     2          1       0

      Reserved       saten faste                                              bwadj                                            bwadjen
                              n
                       RW                                                     RW 0x1                                            RW 0x0
                      0x1    RW
                            0x0




Altera Corporation                                                                                                         Clock Manager

                                                                                                                       Send Feedback
<!-- p.3-53 (pdf 113) -->
cv_5v4
2020.02.28                                                                                                      emac0clk         3-53

             misc Fields

             Bit                     Name                                 Description                                Access     Reset
             14      saten                        Enables saturation behavior.                                        RW         0x1

             13      fasten                       Enables fast locking circuit.                                       RW         0x0

         12:1        bwadj                        Provides Loop Bandwidth Adjust value.                               RW         0x1

             0       bwadjen                      If set to 1, the Loop Bandwidth Adjust value comes                  RW         0x0
                                                  from the Loop Bandwidth Adjust field. If set to 0, the
                                                  Loop Bandwidth Adjust value equals the M field
                                                  divided by 2 value of the VCO Control Register. The
                                                  M divided by 2 is the upper 12 bits (12:1) of the M
                                                  field in the VCO register.


             emac0clk
                Contains settings that control clock emac0_clk generated from the C0 output of the Peripheral PLL. Only
                reset by a cold reset.


                        Module Instance                       Base Address                              Register Address
             clkmgr                                    0xFFD04000                       0xFFD04088


                   Offset: 0x88
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                 Bit Fields

             31        30       29      28   27   26     25     24       23       22    21    20         19     18         17     16

                                                                 Reserved

             15        14       13      12   11   10      9      8        7       6      5    4           3     2          1      0

                                  Reserved                                                        cnt
                                                                                              RW 0x1



             emac0clk Fields

             Bit                     Name                                 Description                                Access     Reset
             8:0     cnt                          Divides the VCO frequency by the value+1 in this                    RW         0x1
                                                  field.


 Clock Manager                                                                                                         Altera Corporation

         Send Feedback
<!-- p.3-54 (pdf 114) -->
                                                                                                                                  cv_5v4
    3-54         emac1clk                                                                                                      2020.02.28

           emac1clk
              Contains settings that control clock emac1_clk generated from the C1 output of the Peripheral PLL. Only
              reset by a cold reset.


                      Module Instance                       Base Address                             Register Address
           clkmgr                                    0xFFD04000                      0xFFD0408C


                 Offset: 0x8C
                 Access: RW
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.

                                                              Bit Fields

           31         30      29      28   27   26     25     24      23     22      21    20         19     18         17      16

                                                              Reserved

           15         14      13      12   11   10     9      8        7     6        5    4           3     2          1       0

                                Reserved                                                       cnt
                                                                                           RW 0x1



           emac1clk Fields

           Bit                     Name                                Description                                Access      Reset
           8:0       cnt                        Divides the VCO frequency by the value+1 in this                   RW          0x1
                                                field.


           perqspiclk
              Contains settings that control clock periph_qspi_clk generated from the C2 output of the Peripheral PLL.
              Only reset by a cold reset.


                      Module Instance                       Base Address                             Register Address
           clkmgr                                    0xFFD04000                      0xFFD04090


                 Offset: 0x90
                 Access: RW
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.




Altera Corporation                                                                                                       Clock Manager

                                                                                                                     Send Feedback
<!-- p.3-55 (pdf 115) -->
cv_5v4
2020.02.28                                                                                              pernandsdmmcclk         3-55

                                                                Bit Fields

             31        30       29      28   27   26     25     24      23     22      21    20         19     18         17     16

                                                                Reserved

             15        14       13      12   11   10     9      8        7     6        5    4           3     2          1      0

                                  Reserved                                                       cnt
                                                                                             RW 0x1



             perqspiclk Fields

             Bit                     Name                                Description                                Access     Reset
             8:0     cnt                          Divides the VCO frequency by the value+1 in this                   RW         0x1
                                                  field.


             pernandsdmmcclk
                Contains settings that control clock periph_nand_sdmmc_clk generated from the C3 output of the
                Peripheral PLL. Only reset by a cold reset.


                        Module Instance                       Base Address                             Register Address
             clkmgr                                    0xFFD04000                      0xFFD04094


                   Offset: 0x94
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                Bit Fields

             31        30       29      28   27   26     25     24      23     22      21    20         19     18         17     16

                                                                Reserved

             15        14       13      12   11   10     9      8        7     6        5    4           3     2          1      0

                                  Reserved                                                       cnt
                                                                                             RW 0x1



             pernandsdmmcclk Fields

             Bit                     Name                                Description                                Access     Reset
             8:0     cnt                          Divides the VCO frequency by the value+1 in this                   RW         0x1
                                                  field.



 Clock Manager                                                                                                        Altera Corporation

         Send Feedback
<!-- p.3-56 (pdf 116) -->
                                                                                                                                  cv_5v4
    3-56         perbaseclk                                                                                                    2020.02.28

           perbaseclk
              Contains settings that control clock periph_base_clk generated from the C4 output of the Peripheral PLL.
              Only reset by a cold reset.


                      Module Instance                       Base Address                             Register Address
           clkmgr                                    0xFFD04000                      0xFFD04098


                 Offset: 0x98
                 Access: RW
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.

                                                              Bit Fields

           31         30      29      28   27   26     25     24      23     22      21    20         19     18         17      16

                                                              Reserved

           15         14      13      12   11   10     9      8        7     6        5    4           3     2          1       0

                                Reserved                                                       cnt
                                                                                           RW 0x1



           perbaseclk Fields

           Bit                     Name                                Description                                Access      Reset
           8:0       cnt                        Divides the VCO frequency by the value+1 in this                   RW          0x1
                                                field.


           s2fuser1clk
               Contains settings that control clock s2f_user1_clk generated from the C5 output of the Peripheral PLL.
               Platform Designer (Standard) and user documentation refer to s2f_user1_clk as h2f_user1_clk. Only reset
               by a cold reset.


                      Module Instance                       Base Address                             Register Address
           clkmgr                                    0xFFD04000                      0xFFD0409C


                 Offset: 0x9C
                 Access: RW
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.



Altera Corporation                                                                                                       Clock Manager

                                                                                                                     Send Feedback
<!-- p.3-57 (pdf 117) -->
cv_5v4
2020.02.28                                                                                                                  en     3-57

                                                                  Bit Fields

             31        30       29      28    27    26     25     24      23     22      21    20         19     18         17      16

                                                                  Reserved

             15        14       13      12    11    10     9      8        7     6        5    4           3     2          1       0

                                  Reserved                                                         cnt
                                                                                               RW 0x1



             s2fuser1clk Fields

             Bit                     Name                                  Description                                Access     Reset
             8:0      cnt                           Divides the VCO frequency by the value+1 in this                   RW          0x1
                                                    field.


             en
                   Contains fields that control clock enables for clocks derived from the Peripheral PLL 1: The clock is
                   enabled. 0: The clock is disabled. Fields are only reset by a cold reset.


                        Module Instance                         Base Address                             Register Address
             clkmgr                                      0xFFD04000                      0xFFD040A0


                   Offset: 0xA0
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30       29      28    27    26     25     24      23     22      21    20         19     18         17      16

                                                                  Reserved

             15        14       13      12    11    10     9      8        7     6        5    4           3     2          1       0

                     Reserved                qspic nandc nandx sdmmc s2fus gpioc can1c can0c spimc usbcl emac1                   emac0clk
                                               lk    lk   clk   clk er1cl    lk    lk    lk    lk     k   clk
                                                                                                                                 RW 0x1
                                                                        k
                                               RW    RW    RW    RW          RW    RW    RW    RW    RW    RW
                                              0x1   0x1   0x1   0x1    RW   0x1   0x1   0x1   0x1   0x1   0x1
                                                                      0x1




 Clock Manager                                                                                                          Altera Corporation

         Send Feedback
<!-- p.3-58 (pdf 118) -->
                                                                                                                             cv_5v4
    3-58         div                                                                                                      2020.02.28

           en Fields

           Bit                    Name                                Description                          Access        Reset
           11          qspiclk                  Enables clock qspi_clk output                                RW           0x1

           10          nandclk                  Enables clock nand_clk output nand_clk Enable                RW           0x1
                                                should always be de-asserted before the nand_x_clk
                                                Enable, and the nand_x_clk Enable should always be
                                                asserted before the nand_clk Enable is asserted. A
                                                brief delay is also required between switching the
                                                enables (8 * nand_clk period).

           9           nandxclk                 Enables clock nand_x_clk output nand_clk Enable              RW           0x1
                                                should always be de-asserted before the nand_x_clk
                                                Enable, and the nand_x_clk Enable should always be
                                                asserted before the nand_clk Enable is asserted. A
                                                brief delay is also required between switching the
                                                enables (8 * nand_clk period).

           8           sdmmcclk                 Enables clock sdmmc_clk output                               RW           0x1

           7           s2fuser1clk              Enables clock s2f_user1_clk output. Platform                 RW           0x1
                                                Designer (Standard) and user documentation refer to
                                                s2f_user1_clk as h2f_user1_clk.

           6           gpioclk                  Enables clock gpio_clk output                                RW           0x1

           5           can1clk                  Enables clock can1_clk output                                RW           0x1

           4           can0clk                  Enables clock can0_clk output                                RW           0x1

           3           spimclk                  Enables clock spi_m_clk output                               RW           0x1

           2           usbclk                   Enables clock usb_mp_clk output                              RW           0x1

           1           emac1clk                 Enables clock emac1_clk output                               RW           0x1

           0           emac0clk                 Enables clock emac0_clk output                               RW           0x1



           div
                 Contains fields that control clock dividers for clocks derived from the Peripheral PLL Fields are only reset
                 by a cold reset.


                        Module Instance                     Base Address                         Register Address
           clkmgr                                    0xFFD04000                     0xFFD040A4


                 Offset: 0xA4


Altera Corporation                                                                                                  Clock Manager

                                                                                                               Send Feedback
<!-- p.3-59 (pdf 119) -->
cv_5v4
2020.02.28                                                                                                               div       3-59

                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                    Bit Fields

             31        30       29      28   27     26       25     24      23      22       21     20      19   18         17      16

                                                                    Reserved

             15        14       13      12   11     10       9      8        7      6        5         4    3    2          1       0

                     Reserved                     can1clk                can0clk                  spimclk                usbclk
                                                  RW 0x0                 RW 0x0                   RW 0x0                 RW 0x0



             div Fields

             Bit                     Name                                    Description                              Access      Reset
         11:9        can1clk                        The can1_clk is divided down from the periph_base_                 RW          0x0
                                                    clk by the value specified in this field.

                                                            Value                        Description
                                                    0x0                  Divide By 1
                                                    0x1                  Divide By 2
                                                    0x2                  Divide By 4
                                                    0x3                  Divide By 8
                                                    0x4                  Divide By 16
                                                    0x5                  Reserved
                                                    0x6                  Reserved
                                                    0x7                  Reserved




 Clock Manager                                                                                                          Altera Corporation

         Send Feedback
<!-- p.3-60 (pdf 120) -->
                                                                                                            cv_5v4
    3-60         div                                                                                     2020.02.28

           Bit                   Name                       Description                      Access     Reset
           8:6         can0clk          The can0_clk is divided down from the periph_base_    RW         0x0
                                        clk by the value specified in this field.

                                              Value                    Description
                                        0x0              Divide By 1
                                        0x1              Divide By 2
                                        0x2              Divide By 4
                                        0x3              Divide By 8
                                        0x4              Divide By 16
                                        0x5              Reserved
                                        0x6              Reserved
                                        0x7              Reserved

           5:3         spimclk          The spi_m_clk is divided down from the periph_        RW         0x0
                                        base_clk by the value specified in this field.

                                              Value                    Description
                                        0x0              Divide By 1
                                        0x1              Divide By 2
                                        0x2              Divide By 4
                                        0x3              Divide By 8
                                        0x4              Divide By 16
                                        0x5              Reserved
                                        0x6              Reserved
                                        0x7              Reserved




Altera Corporation                                                                                 Clock Manager

                                                                                                Send Feedback
<!-- p.3-61 (pdf 121) -->
cv_5v4
2020.02.28                                                                                                                     gpiodiv      3-61

             Bit                     Name                                       Description                                    Access      Reset
             2:0     usbclk                           The usb_mp_clk is divided down from the periph_                            RW         0x0
                                                      base_clk by the value specified in this field.

                                                             Value                          Description
                                                      0x0                   Divide By 1
                                                      0x1                   Divide By 2
                                                      0x2                   Divide By 4
                                                      0x3                   Divide By 8
                                                      0x4                   Divide By 16
                                                      0x5                   Reserved
                                                      0x6                   Reserved
                                                      0x7                   Reserved



             gpiodiv
                Contains a field that controls the clock divider for the GPIO De-bounce clock. Only reset by a cold reset.


                        Module Instance                              Base Address                                Register Address
             clkmgr                                         0xFFD04000                         0xFFD040A8


                   Offset: 0xA8
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                       Bit Fields

             31        30       29      28       27   26      25       24      23      22       21    20          19      18          17     16

                                      Reserved                                                                gpiodbclk
                                                                                                               RW 0x1

             15        14       13      12       11   10      9        8        7      6        5         4        3      2           1      0

                                                                      gpiodbclk
                                                                        RW 0x1




 Clock Manager                                                                                                                    Altera Corporation

         Send Feedback
<!-- p.3-62 (pdf 122) -->
                                                                                                                                                  cv_5v4
    3-62          src                                                                                                                          2020.02.28

            gpiodiv Fields

            Bit                     Name                                       Description                                      Access        Reset
           23:0         gpiodbclk                  The gpio_db_clk is divided down from the periph_                              RW            0x1
                                                   base_clk by the value plus one specified in this field.
                                                   The value 0 (divide by 1) is illegal. A value of 1
                                                   indicates divide by 2, 2 divide by 3, etc.


            src
                  Contains fields that select the source clocks for the flash controllers. Fields are only reset by a cold reset.


                         Module Instance                            Base Address                              Register Address
            clkmgr                                           0xFFD04000                      0xFFD040AC


                  Offset: 0xAC
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                      Bit Fields

            31           30    29      28    27        26      25     24      23     22      21          20    19          18         17        16

                                                                      Reserved

            15           14    13      12    11        10      9      8        7     6        5          4      3          2          1            0

                                            Reserved                                              qspi              nand                   sdmmc
                                                                                              RW 0x1            RW 0x1                     RW 0x1



            src Fields

            Bit                     Name                                       Description                                      Access        Reset
           5:4          qspi                       Selects the source clock for the QSPI. Platform                               RW            0x1
                                                   Designer (Standard) and user documentation refer to
                                                   f2s_periph_ref_clk as f2h_periph_ref_clk.

                                                            Value                    Description
                                                       0x0            f2s_periph_ref_clk
                                                       0x1            main_qspi_clk
                                                       0x2            periph_qspi_clk




Altera Corporation                                                                                                                     Clock Manager

                                                                                                                                   Send Feedback
<!-- p.3-63 (pdf 123) -->
cv_5v4
2020.02.28                                                                                                                 stat     3-63

             Bit                      Name                                         Description                          Access     Reset
             3:2      nand                           Selects the source clock for the NAND. Platform                     RW         0x1
                                                     Designer (Standard) and user documentation refer to
                                                     f2s_periph_ref_clk as f2h_periph_ref_clk.

                                                              Value                     Description
                                                         0x0           f2s_periph_ref_clk
                                                         0x1           main_nand_sdmmc_clk
                                                         0x2           periph_nand_sdmmc_clk

             1:0      sdmmc                          Selects the source clock for the SDMMC. Platform                    RW         0x1
                                                     Designer (Standard) and user documentation refer to
                                                     f2s_periph_ref_clk as f2h_periph_ref_clk.

                                                              Value                     Description
                                                         0x0           f2s_periph_ref_clk
                                                         0x1           main_nand_sdmmc_clk
                                                         0x2           periph_nand_sdmmc_clk



             stat
                    Contains Output Clock Counter Reset acknowledge status.


                         Module Instance                                        Base Address                      Register Address
             clkmgr                                            0xFFD04000                                  0xFFD040B0


                    Offset: 0xB0
                    Access: RO
                    Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                               software or hardware. Any area of the memory map that is not explicitly defined as a register
                               space or accessible memory is considered reserved.

                                                                          Bit Fields

             31         30       29      28    27        26       25     24       23     22      21   20   19      18         17     16

                                                                         Reserved

             15         14       13      12    11        10       9      8         7     6       5    4    3       2          1      0

                                              Reserved                                                     outresetack
                                                                                                                RO 0x0




 Clock Manager                                                                                                            Altera Corporation

         Send Feedback
<!-- p.3-64 (pdf 124) -->
                                                                                                                        cv_5v4
    3-64         SDRAM PLL Group Register Descriptions                                                               2020.02.28

           stat Fields

           Bit                  Name                                 Description                         Access     Reset
           5:0       outresetack                These read only bits per PLL output indicate that the     RO         0x0
                                                PLL has received the Output Reset Counter request
                                                and has gracefully stopped the respective PLL output
                                                clock. For software to change the PLL output counter
                                                without producing glitches on the respective clock,
                                                SW must set the VCO register respective Output
                                                Counter Reset bit. Software then polls the respective
                                                Output Counter Reset Acknowledge bit in the Output
                                                Counter Reset Ack Status Register. Software then
                                                writes the appropriate counter register, and then
                                                clears the respective VCO register Output Counter
                                                Reset bit. The reset value of this bit is applied on a
                                                cold reset; warm reset has no effect on this bit.

                                                  Value                  Description
                                                 0x0      Idle
                                                 0x1      Output Counter Acknowledge received.



      SDRAM PLL Group Register Descriptions
                 Contains registers with settings for the SDRAM PLL.
                 Offset: 0xc0

                 vco on page 3-65
                 Contains settings that control the SDRAM PLL VCO. The VCO output frequency is the input frequency
                 multiplied by the numerator (M+1) and divided by the denominator (N+1). Fields are only reset by a cold
                 reset.
                 ctrl on page 3-67
                 Contains VCO control signals and other PLL control signals need to be controllable through register.
                 Fields are only reset by a cold reset.
                 ddrdqsclk on page 3-68
                 Contains settings that control clock ddr_dqs_clk generated from the C0 output of the SDRAM PLL. Fields
                 are only reset by a cold reset.
                 ddr2xdqsclk on page 3-69
                 Contains settings that control clock ddr_2x_dqs_clk generated from the C1 output of the SDRAM PLL.
                 Fields are only reset by a cold reset.
                 ddrdqclk on page 3-70
                 Contains settings that control clock ddr_dq_clk generated from the C2 output of the SDRAM PLL. Fields
                 are only reset by a cold reset.




Altera Corporation                                                                                             Clock Manager

                                                                                                            Send Feedback
<!-- p.3-65 (pdf 125) -->
cv_5v4
2020.02.28                                                                                                         vco       3-65

                   s2fuser2clk on page 3-71
                   Contains settings that control clock s2f_user2_clk generated from the C5 output of the SDRAM PLL.
                   Platform Designer (Standard) and user documentation refer to s2f_user2_clk as h2f_user2_clk Fields are
                   only reset by a cold reset.
                   en on page 3-72
                   Contains fields that control the SDRAM Clock Group enables generated from the SDRAM PLL clock
                   outputs. 1: The clock is enabled. 0: The clock is disabled. Fields are only reset by a cold reset.
                   stat on page 3-73
                   Contains Output Clock Counter Reset acknowledge status.

             vco
                   Contains settings that control the SDRAM PLL VCO. The VCO output frequency is the input frequency
                   multiplied by the numerator (M+1) and divided by the denominator (N+1). Fields are only reset by a cold
                   reset.


                        Module Instance                                Base Address                         Register Address
             clkmgr                                    0xFFD04000                                    0xFFD040C0


                   Offset: 0xC0
                   Access: RW

                                                                 Bit Fields

             31        30       29   28    27    26       25    24       23           22   21   20   19      18     17         16

       regextse                      outreset                  outre           ssrc                       denom
           l                                                   setal
                                      RW 0x0                                  RW 0x0                      RW 0x1
                                                                 l
        RW 0x1
                                                                 RW
                                                                0x0

             15        14       13   12    11    10       9      8        7           6    5    4    3       2      1          0

                                                      numer                                                pwrdn    en     bgpwrdn
                                                      RW 0x1                                                 RW     RW     RW 0x1
                                                                                                            0x1    0x0




 Clock Manager                                                                                                     Altera Corporation

         Send Feedback
<!-- p.3-66 (pdf 126) -->
                                                                                                                     cv_5v4
    3-66         vco                                                                                              2020.02.28

           vco Fields

           Bit                  Name                          Description                             Access     Reset
           31        regextsel         If set to '1', the external regulator is selected for the       RW         0x1
                                       PLL. If set to '0', the internal regulator is slected. It is
                                       strongly recommended to select the external regulator
                                       while the PLL is not enabled (in reset), and then
                                       disable the external regulater once the PLL becomes
                                       enabled. Software should simulateously update the
                                       'Enable' bit and the 'External Regulator Input Select'
                                       in the same write access to the VCO register. When
                                       the 'Enable' bit is clear, the 'External Regulator Input
                                       Select' should be set, and vice versa. The reset value of
                                       this bit is applied on a cold reset; warm reset has no
                                       effect on this bit.

        30:25        outreset          Resets the individual PLL output counter. For                   RW         0x0
                                       software to change the PLL output counter without
                                       producing glitches on the respective clock, SW must
                                       set the VCO register respective Output Counter Reset
                                       bit. Software then polls the respective Output Counter
                                       Reset Acknowledge bit in the Output Counter Reset
                                       Ack Status Register. Software then writes the
                                       appropriate counter register, and then clears the
                                       respective VCO register Output Counter Reset bit.
                                       LSB 'outreset[0]' corresponds to PLL output clock C0,
                                       etc. If set to '1', reset output divider, no clock output
                                       from counter. If set to '0', counter is not reset. The
                                       reset value of this bit is applied on a cold reset; warm
                                       reset has no effect on this bit.

           24        outresetall       Before releasing Bypass, All Output Counter Reset               RW         0x0
                                       must be set and cleared by software for correct clock
                                       operation. If '1', Reset phase multiplexer and output
                                       counter state. So that after the assertion all the clocks
                                       output are start from rising edge align. If '0', phase
                                       multiplexer and output counter state not reset and no
                                       change to the phase of the clock outputs.

        23:22        ssrc              Controls the VCO input clock source. The PLL must               RW         0x0
                                       by bypassed to eosc1_clk before changing this field.
                                       Platform Designer (Standard) and user documenta‐
                                       tion refer to f2s_sdram_ref_clk as f2h_sdram_ref_clk.

                                           Value                      Description
                                       0x0             eosc1_clk
                                       0x1             eosc2_clk
                                       0x2             f2s_sdram_ref_clk




Altera Corporation                                                                                          Clock Manager

                                                                                                         Send Feedback
<!-- p.3-67 (pdf 127) -->
cv_5v4
2020.02.28                                                                                                             ctrl     3-67

             Bit                      Name                                  Description                             Access     Reset
         21:16        denom                        Denominator in VCO output frequency equation. For                 RW         0x1
                                                   incremental frequency change, if the new value lead
                                                   to less than 20% of the frequency change, this value
                                                   can be changed without resetting the PLL. The
                                                   Numerator and Denominator can not be changed at
                                                   the same time for incremental frequency changed.

         15:3         numer                        Numerator in VCO output frequency equation. For                   RW         0x1
                                                   incremental frequency change, if the new value lead
                                                   to less than 20% of the frequency change, this value
                                                   can be changed without resetting the PLL. The
                                                   Numerator and Denominator can not be changed at
                                                   the same time for incremental frequency changed.

             2        pwrdn                        If '1', power down analog circuitry. If '0', analog               RW         0x1
                                                   circuitry not powered down.

             1        en                           If '1', VCO is enabled. If '0', VCO is in reset.                  RW         0x0

             0        bgpwrdn                      If '1', powers down bandgap. If '0', bandgap is not               RW         0x1
                                                   power down.


             ctrl
                    Contains VCO control signals and other PLL control signals need to be controllable through register.
                    Fields are only reset by a cold reset.


                         Module Instance                                 Base Address                         Register Address
             clkmgr                                     0xFFD04000                                       0xFFD040C4


                    Offset: 0xC4
                    Access: RW
                    Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                               software or hardware. Any area of the memory map that is not explicitly defined as a register
                               space or accessible memory is considered reserved.

                                                                   Bit Fields

             31         30       29      28   27   26      25     24       23        22     21   20      19    18         17     16

                                                                  Reserved

             15         14       13      12   11   10      9       8        7           6   5    4       3     2          1       0

       Reserved       saten faste                                               bwadj                                          bwadjen
                               n
                        RW                                                      RW 0x1                                         RW 0x0
                       0x1    RW
                             0x0




 Clock Manager                                                                                                        Altera Corporation

         Send Feedback
<!-- p.3-68 (pdf 128) -->
                                                                                                                                      cv_5v4
    3-68          ddrdqsclk                                                                                                        2020.02.28

            ctrl Fields

            Bit                     Name                                   Description                                Access      Reset
           14        saten                        Enables saturation behavior.                                         RW          0x1

           13        fasten                       Enables fast locking circuit.                                        RW          0x0

           12:1      bwadj                        Provides Loop Bandwidth Adjust value.                                RW          0x1

            0        bwadjen                      If set to 1, the Loop Bandwidth Adjust value comes                   RW          0x0
                                                  from the Loop Bandwidth Adjust field. If set to 0, the
                                                  Loop Bandwidth Adjust value equals the M field
                                                  divided by 2 value of the VCO Control Register. The
                                                  M divided by 2 is the upper 12 bits (12:1) of the M
                                                  field in the VCO register.


            ddrdqsclk
               Contains settings that control clock ddr_dqs_clk generated from the C0 output of the SDRAM PLL. Fields
               are only reset by a cold reset.


                       Module Instance                          Base Address                             Register Address
            clkmgr                                       0xFFD04000                      0xFFD040C8


                  Offset: 0xC8
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                  Bit Fields

            31        30       29       28   27    26      25     24      23      22     21    20         19     18         17      16

                                              Reserved                                                           phase
                                                                                                                 RW 0x0

            15        14       13       12   11    10      9      8        7      6       5    4           3     2          1       0

                                    phase                                                          cnt
                                    RW 0x0                                                     RW 0x1




Altera Corporation                                                                                                           Clock Manager

                                                                                                                         Send Feedback
<!-- p.3-69 (pdf 129) -->
cv_5v4
2020.02.28                                                                                                      ddr2xdqsclk        3-69

             ddrdqsclk Fields

             Bit                     Name                                   Description                                Access     Reset
         20:9        phase                         Increment the phase of the VCO output by the value                   RW         0x0
                                                   in this field multiplied by 45 degrees. The
                                                   accumulated phase shift is the total shifted amount
                                                   since the last assertion of the outresetall bit in the
                                                   SDRAM vco control register. In order to guarantee
                                                   the phase shift to a known value the outresetall bit
                                                   should be asserted before programming this field.
                                                   This field is only writeable by SW when it is zero. HW
                                                   updates this field in real time as the phase adjustment
                                                   is being made. SW may poll this field waiting for zero
                                                   indicating the phase adjustment has completed by
                                                   HW.

             8:0     cnt                           Divides the VCO frequency by the value+1 in this                     RW         0x1
                                                   field.


             ddr2xdqsclk
                Contains settings that control clock ddr_2x_dqs_clk generated from the C1 output of the SDRAM PLL.
                Fields are only reset by a cold reset.


                        Module Instance                          Base Address                             Register Address
             clkmgr                                       0xFFD04000                      0xFFD040CC


                   Offset: 0xCC
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                   Bit Fields

             31        30       29       28   27    26      25     24      23     22      21    20         19     18         17     16

                                               Reserved                                                           phase
                                                                                                                  RW 0x0

             15        14       13       12   11    10      9      8        7     6        5    4           3     2          1      0

                                     phase                                                          cnt
                                     RW 0x0                                                     RW 0x1




 Clock Manager                                                                                                           Altera Corporation

         Send Feedback
<!-- p.3-70 (pdf 130) -->
                                                                                                                                      cv_5v4
    3-70          ddrdqclk                                                                                                         2020.02.28

            ddr2xdqsclk Fields

            Bit                     Name                                   Description                                Access      Reset
           20:9      phase                        Increment the phase of the VCO output by the value                   RW          0x0
                                                  in this field multiplied by 45 degrees. The
                                                  accumulated phase shift is the total shifted amount
                                                  since the last assertion of the 'SDRAM All Output
                                                  Divider Reset' bit in the SDRAM vco control register.
                                                  In order to guarantee the phase shift to a known
                                                  value, 'SDRAM clocks output phase align' bit should
                                                  be asserted before programming this field. This field is
                                                  only writeable by SW when it is zero. HW updates
                                                  this field in real time as the phase adjustment is being
                                                  made. SW may poll this field waiting for zero
                                                  indicating the phase adjustment has completed by
                                                  HW.

           8:0       cnt                          Divides the VCO frequency by the value+1 in this                     RW          0x1
                                                  field.


            ddrdqclk
               Contains settings that control clock ddr_dq_clk generated from the C2 output of the SDRAM PLL. Fields
               are only reset by a cold reset.


                       Module Instance                          Base Address                             Register Address
            clkmgr                                       0xFFD04000                      0xFFD040D0


                  Offset: 0xD0
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                  Bit Fields

            31        30       29       28   27    26      25     24      23     22      21    20         19     18         17      16

                                              Reserved                                                           phase
                                                                                                                 RW 0x0

            15        14       13       12   11    10      9      8        7     6        5    4           3     2          1       0

                                    phase                                                          cnt
                                    RW 0x0                                                     RW 0x1




Altera Corporation                                                                                                           Clock Manager

                                                                                                                         Send Feedback
<!-- p.3-71 (pdf 131) -->
cv_5v4
2020.02.28                                                                                                       s2fuser2clk       3-71

             ddrdqclk Fields

             Bit                     Name                                   Description                                Access     Reset
         20:9        phase                         Increment the phase of the VCO output by the value                   RW         0x0
                                                   in this field multiplied by 45 degrees. The
                                                   accumulated phase shift is the total shifted amount
                                                   since the last assertion of the 'SDRAM All Output
                                                   Divider Reset' bit in the SDRAM vco control register.
                                                   In order to guarantee the phase shift to a known
                                                   value, 'SDRAM clocks output phase align' bit should
                                                   be asserted before programming this field. This field is
                                                   only writeable by SW when it is zero. HW updates
                                                   this field in real time as the phase adjustment is being
                                                   made. SW may poll this field waiting for zero
                                                   indicating the phase adjustment has completed by
                                                   HW.

             8:0     cnt                           Divides the VCO frequency by the value+1 in this                     RW         0x1
                                                   field.


             s2fuser2clk
                 Contains settings that control clock s2f_user2_clk generated from the C5 output of the SDRAM PLL.
                 Platform Designer (Standard) and user documentation refer to s2f_user2_clk as h2f_user2_clk Fields are
                 only reset by a cold reset.


                        Module Instance                          Base Address                             Register Address
             clkmgr                                       0xFFD04000                      0xFFD040D4


                   Offset: 0xD4
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                   Bit Fields

             31        30       29       28   27    26      25     24      23     22      21    20         19     18         17     16

                                               Reserved                                                           phase
                                                                                                                  RW 0x0

             15        14       13       12   11    10      9      8        7     6        5    4           3     2          1      0

                                     phase                                                          cnt
                                     RW 0x0                                                     RW 0x1




 Clock Manager                                                                                                           Altera Corporation

         Send Feedback
<!-- p.3-72 (pdf 132) -->
                                                                                                                                    cv_5v4
    3-72          en                                                                                                             2020.02.28

            s2fuser2clk Fields

            Bit                     Name                                    Description                             Access      Reset
           20:9        phase                      Increment the phase of the VCO output by the value                 RW          0x0
                                                  in this field multiplied by 45 degrees. The
                                                  accumulated phase shift is the total shifted amount
                                                  since the last assertion of the 'SDRAM All Output
                                                  Divider Reset' bit in the SDRAM vco control register.
                                                  In order to guarantee the phase shift to a known
                                                  value, 'SDRAM clocks output phase align' bit should
                                                  be asserted before programming this field. This field is
                                                  only writeable by SW when it is zero. HW updates
                                                  this field in real time as the phase adjustment is being
                                                  made. SW may poll this field waiting for zero
                                                  indicating the phase adjustment has completed by
                                                  HW.

           8:0         cnt                        Divides the VCO frequency by the value+1 in this                   RW          0x1
                                                  field.


            en
                  Contains fields that control the SDRAM Clock Group enables generated from the SDRAM PLL clock
                  outputs. 1: The clock is enabled. 0: The clock is disabled. Fields are only reset by a cold reset.


                        Module Instance                          Base Address                          Register Address
            clkmgr                                     0xFFD04000                         0xFFD040D8


                  Offset: 0xD8
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                   Bit Fields

            31          30     29      28   27    26        25     24      23     22      21    20      19     18         17      16

                                                                   Reserved

            15          14     13      12   11    10        9      8        7     6        5    4        3     2          1       0

                                                 Reserved                                              s2fus ddrdq ddr2x       ddrdqscl
                                                                                                       er2cl clk dqscl             k
                                                                                                          k           k
                                                                                                               RW               RW 0x1
                                                                                                         RW   0x1    RW
                                                                                                        0x1         0x1




Altera Corporation                                                                                                         Clock Manager

                                                                                                                       Send Feedback
<!-- p.3-73 (pdf 133) -->
cv_5v4
2020.02.28                                                                                                             stat     3-73

             en Fields

             Bit                      Name                                     Description                          Access     Reset
             3        s2fuser2clk                    Enables clock s2f_user2_clk output. Platform                    RW         0x1
                                                     Designer (Standard) and user documentation refer to
                                                     s2f_user2_clk as h2f_user2_clk.

             2        ddrdqclk                       Enables clock ddr_dq_clk output                                 RW         0x1

             1        ddr2xdqsclk                    Enables clock ddr_2x_dqs_clk output                             RW         0x1

             0        ddrdqsclk                      Enables clock ddr_dqs_clk output                                RW         0x1



             stat
                    Contains Output Clock Counter Reset acknowledge status.


                         Module Instance                                    Base Address                      Register Address
             clkmgr                                           0xFFD04000                               0xFFD040DC


                    Offset: 0xDC
                    Access: RO
                    Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                               software or hardware. Any area of the memory map that is not explicitly defined as a register
                               space or accessible memory is considered reserved.

                                                                      Bit Fields

             31         30       29      28    27        26     25   24       23     22      21   20   19      18         17     16

                                                                     Reserved

             15         14       13      12    11        10     9    8         7     6       5    4    3       2          1      0

                                              Reserved                                                 outresetack
                                                                                                            RO 0x0




 Clock Manager                                                                                                        Altera Corporation

         Send Feedback
<!-- p.3-74 (pdf 134) -->
                                                                                                                               cv_5v4
    3-74         Altera Group Register Descriptions                                                                         2020.02.28

           stat Fields

           Bit                  Name                                       Description                         Access      Reset
           5:0       outresetack                      These read only bits per PLL output indicate that the     RO          0x0
                                                      PLL has received the Output Reset Counter request
                                                      and has gracefully stopped the respective PLL output
                                                      clock. For software to change the PLL output counter
                                                      without producing glitches on the respective clock,
                                                      SW must set the VCO register respective Output
                                                      Counter Reset bit. Software then polls the respective
                                                      Output Counter Reset Acknowledge bit in the Output
                                                      Counter Reset Ack Status Register. Software then
                                                      writes the appropriate counter register, and then
                                                      clears the respective VCO register Output Counter
                                                      Reset bit. The reset value of this bit is applied on a
                                                      cold reset; warm reset has no effect on this bit.

                                                       Value                   Description
                                                      0x0      Idle
                                                      0x1      Output Counter Acknowledge received.



      Altera Group Register Descriptions
                 Contains registers with settings.
                 Offset: 0xe0

                 alt_mpuclk on page 3-74
                 Contains settings that control clock mpu_clk generated from the C0 output of the Main PLL. Only reset by
                 a cold reset.
                 alt_mainclk on page 3-75
                 Main PLL C1 Control Register for Clock main_clk. Contains settings that control clock main_clk
                 generated from the C1 output of the Main PLL. Only reset by a cold reset.
                 alt_dbgatclk on page 3-76
                 Main PLL C2 Control Register for Clock dbg_at_clk. Contains settings that control clock dbg_base_clk
                 generated from the C2 output of the Main PLL. Only reset by a cold reset.

           alt_mpuclk
               Contains settings that control clock mpu_clk generated from the C0 output of the Main PLL. Only reset by
               a cold reset.


                 Module Instance                         Base Address                            Register Address
           clkmgr                           0xFFD04000                           0xFFD040E0


                 Offset: 0xE0
                 Access: RW


Altera Corporation                                                                                                    Clock Manager

                                                                                                                    Send Feedback
<!-- p.3-75 (pdf 135) -->
cv_5v4
2020.02.28                                                                                                    alt_mainclk        3-75

                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.

                                                                    Bit Fields

         31        30     29      28      27      26    25     24         23     22      21    20        19   18         17      16

                                                                    Reserved

         15        14     13      12      11      10     9      8          7     6       5     4         3     2         1        0

                               Reserved                                                            cnt
                                                                                               RW 0x1



              mpuclk Fields

         Bit                   Name                                        Description                             Access      Reset
        8:0      cnt                             Divides the VCO frequency by the value+1 in this field.            RW          0x1



              alt_mainclk
                  Main PLL C1 Control Register for Clock main_clk. Contains settings that control clock main_clk
                  generated from the C1 output of the Main PLL. Only reset by a cold reset.


                 Module Instance                       Base Address                                 Register Address
              clkmgr                           0xFFD04000                         0xFFD040E4


                 Offset: 0xE4
                 Access: RW
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.

                                                                    Bit Fields

         31        30     29      28      27      26    25     24         23     22      21    20        19   18         17      16

                                                                    Reserved

         15        14     13      12      11      10     9      8          7     6       5     4         3     2         1        0

                               Reserved                                                            cnt
                                                                                               RW 0x3




 Clock Manager                                                                                                         Altera Corporation

         Send Feedback
<!-- p.3-76 (pdf 136) -->
                                                                                                                                       cv_5v4
    3-76         alt_dbgatclk                                                                                                       2020.02.28

             mainclk Fields

        Bit                   Name                                          Description                             Access        Reset
        8:0     cnt                               Divides the VCO frequency by the value+1 in this field.            RW             0x3



             alt_dbgatclk
                 Main PLL C2 Control Register for Clock dbg_at_clk. Contains settings that control clock dbg_base_clk
                 generated from the C2 output of the Main PLL. Only reset by a cold reset.


                Module Instance                         Base Address                                 Register Address
             clkmgr                             0xFFD04000                         0xFFD040E8


                Offset: 0xE8
                Access: RW
                Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                           software or hardware. Any area of the memory map that is not explicitly defined as a register
                           space or accessible memory is considered reserved.

                                                                     Bit Fields

        31        30     29        28      27      26    25     24         23     22      21    20        19   18         17         16

                                                                     Reserved

        15        14     13        12      11      10     9      8          7     6       5     4         3     2         1          0

                                Reserved                                                            cnt
                                                                                                RW 0x3



             dbgatclk Fields

        Bit                   Name                                          Description                             Access        Reset
        8:0     cnt                               Divides the VCO frequency by the value+1 in this field.            RW             0x3




Altera Corporation                                                                                                            Clock Manager

                                                                                                                        Send Feedback
