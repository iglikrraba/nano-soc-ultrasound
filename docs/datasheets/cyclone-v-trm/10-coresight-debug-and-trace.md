<!-- source: cv_5v4.pdf | pdf pages 742-769 | printed pages 11-1 to 11-28 | revision 5v4 (2020.02.28, Quartus Prime 20.1) -->
<!-- cite as: chapter file + printed page, never the PDF page -->

# 11. CoreSight Debug and Trace

<!-- no printed page (pdf 742) -->
        2020.02.28
                                                                                         CoreSight Debug and Trace
                                                                                                                                                                         11
       cv_5v4                       Subscribe                 Send Feedback


                CoreSight systems provide all the infrastructure you require to debug, monitor, and optimize the perform‐
                ance of a complete HPS design. CoreSight technology addresses the requirement for a multicore debug
                and trace solution with high bandwidth for whole systems beyond the processor core.
                CoreSight technology provides the following features:
                •    Cross-trigger support between SoC subsystems
                •    High data compression
                •    Multi-source trace in a single stream
                •    Standard programming models for standard tool support
                The hard processor system (HPS) debug infrastructure provides visibility and control of the HPS modules,
                the Arm Cortex-A9 microprocessor unit (MPU) subsystem, and user logic implemented in the FPGA
                fabric. The debug system design incorporates Arm CoreSight components.
                Details of the Arm CoreSight debug components can be viewed by clicking on the following related
                information links:

                Related Information
                •    Debug Access Port on page 11-4
                •    System Trace Macrocell on page 11-4
                •    Trace Funnel on page 11-5
                •    Embedded Trace FIFO on page 11-5
                •    AMBA Trace Bus Replicator on page 11-6
                •    Embedded Trace Router on page 11-6
                •    Trace Port Interface Unit on page 11-6
                •    Embedded Cross Trigger System on page 11-6
                •    Program Trace Macrocell on page 11-11




     Intel Corporation. All rights reserved. Intel, the Intel logo, Altera, Arria, Cyclone, Enpirion, MAX, Nios, Quartus and Stratix words and logos are trademarks of
     Intel Corporation or its subsidiaries in the U.S. and/or other countries. Intel warrants performance of its FPGA and semiconductor products to current                 ISO
     specifications in accordance with Intel's standard warranty, but reserves the right to make changes to any products and services at any time without notice.        9001:2015
     Intel assumes no responsibility or liability arising out of the application or use of any information, product, or service described herein except as expressly     Registered
     agreed to in writing by Intel. Intel customers are advised to obtain the latest version of device specifications before relying on any published information
     and before placing orders for products or services.
     *Other names and brands may be claimed as the property of others.

www.altera.com
101 Innovation Drive, San Jose, CA 95134
<!-- p.11-2 (pdf 743) -->
                                                                                                                      cv_5v4
    11-2       Features of CoreSight Debug and Trace                                                               2020.02.28



      Features of CoreSight Debug and Trace
               The CoreSight debug and trace system offers the following features:
               • Real-time program flow instruction trace through a separate Program Trace Macrocell (PTM) for each
                 processor
               • Host debugger JTAG interface
               • Connections for cross-trigger and STM-to-FPGA interfaces, which enable soft IP generation of triggers
                 and system trace messages
               • External trace interface through Trace Port Interface Unit (TPIU) for trace analysis tools
               • Custom message injection through the System Trace Macrocell (STM) into the trace stream for delivery
                 to a host debugger
               • STM and PTM trace sources multiplexed into a single stream through the Trace Funnel
               • Capability to route trace data to any slave accessible to the Embedded Trace Router (ETR) AXI master
                 connected to the level 3 (L3) interconnect
               • Capability for the following components to trigger each other through the embedded cross-trigger
                 system:
                     •   Cortex-A9 PTM-0
                     •   Cortex-A9-A9 PTM-1
                     •   STM
                     •   Embedded Trace FIFO (ETF)
                     •   ETR
                     •   TPIU
                     •   csCross Trigger Interface (CTI)
                     •   FPGA-CTI
                     •   csCross Trigger Matrix (CTM)

               Related Information
               Cross Trigger Interface on page 11-8


      Arm CoreSight Documentation
               The following Arm CoreSight specifications and documentation provide a more thorough description of
               the Arm CoreSight components in the HPS debug system:
               •     CoreSight Technology System Design Guide (Arm DGI 0012D)
               •     CoreSight Architecture Specification
               •     Embedded Cross Trigger Technical Reference Manual (Arm DDI 0291A)
               •     CoreSight Components Technical Reference Manual (Arm DDI 0314H)
               •     CoreSight System Trace Macrocell Technical Reference Manual (Arm DDI 0444A)
               •     System Trace Macrocell Programmers' Model Architecture Specification (Arm IHI 0054)
               •     CoreSight Trace Memory Controller Technical Reference Manual (Arm DDI 0461B)




Altera Corporation                                                                               CoreSight Debug and Trace

                                                                                                           Send Feedback
<!-- p.11-3 (pdf 744) -->
cv_5v4
2020.02.28                                                              CoreSight Debug and Trace Block Diagram and System Integration                                             11-3

              Related Information
              Arm Infocenter
              You can download these documents from the Arm Infocenter website.


      CoreSight Debug and Trace Block Diagram and System Integration
      Figure 11-1: HPS CoreSight Debug and Trace System Block Diagram

                                                                                                                                                              Events
                                                                                                                                                              from FPGA
                                                                                    Funnel                                           HPS Debug System
                                                 PTM-0 ATB                                       On-Chip
                                                 PTM-1 ATB                          0                                                      Hardware Events
                                                                                    1          Trace RAM
                                                    To DMA                                                                                 CTI Triggers
                                                                                ATB 2      ATB
                                                                                    3              ETF
                                                                                    .
                                                                      STM           .
                                            Hardware Events                         .
                                                                   [31:4] [3:0]                                                         To Trace Pins [7:0]   To Pin
                                  L3 Interconnect Main Switch                       7                                                                         Multiplexer &
                                                                                               Replicator
                                                                                                                                                              Trace Pins
                                                                                               ATB           ATB
                                  L3 Interconnect
                                                                                                                                        Output Trace [31:0]   To FPGA
                                  Master Peripheral Switch                               ETR                       TPIU

                                               HPS Debug
                                            Configuration ROM
                             System AHB
                                                                                                 Debug APB
                          System APB                                                                                                                          To FPGA
                                                     DAP
                         HPS JTAG Pins
                                                                                               I[3:2]
                                                                                               O[1:0] O[3:2]
                                                                                                     csCTI
                                                           Debug                               I[7:4]      I[1:0]
                                                             APB                               O[5:4] O[7:6]


                                                                                                        0
                                                                                                     csCTM                   FPGA-                            Triggers
                                                                                                               2              CTI
                                                                                                        1                                                     to/from
                                                                                                                                                              FPGA


                                                                                                                           MPU Debug Subsystem
                                                                       Debug APB

                                                                                                     4
                                         Timestamp                                               0 CTM 1                                    MPU Debug
                                         Generator                                                                                          Configuration
                                                                                                                                                ROM
                                                                                         CTI-0                     CTI-1


                                                           PTM-0 ATB                                                                           PTM-1 ATB
                                                                         PTM-0           A9-0                       A9-1          PTM-1




 CoreSight Debug and Trace                                                                                                                                               Altera Corporation

         Send Feedback
<!-- p.11-4 (pdf 745) -->
                                                                                                                      cv_5v4
    11-4       Functional Description of CoreSight Debug and Trace                                                 2020.02.28



      Functional Description of CoreSight Debug and Trace
      Debug Access Port
               The Debug Access Port (DAP) provides the necessary ports for a host debugger to connect to and
               communicate with the HPS through a JTAG interface connected to dedicated HPS pins that is
               independent of the JTAG for the FPGA. The JTAG interface provided with the DAP allows a host debugger
               to access various modules inside the HPS. Additionally, a debug monitor executing on either processor can
               access different HPS components by interfacing with the system Advanced Microcontroller Bus Architec‐
               ture (AMBA) Advanced Peripheral Bus (APB) slave port of the DAP.
               The system APB slave port occupies 2 MB of address space in the HPS. Both the JTAG port and system
               APB port have access to the debug APB master port of the DAP.
               A host debugger can access any HPS memory-mapped resource in the system through the DAP system
               master port. Requests made over the DAP system master port are impacted by reads and writes to
               peripheral registers.
               Note: The HPS JTAG interface does not support boundary scan tests (BST). To perform boundary scan
                     testing on HPS I/Os, use the FPGA JTAG pins.
               Related Information
               • CoreSight Debug and Trace Block Diagram and System Integration on page 11-3
                 Shows CoreSight components connected to the debug APB
               • Cyclone V Device Handbook Volume 1: Device Interfaces and Integration
                 For more information about boundary scan tests, refer to the "JTAG Boundary-Scan Testing in Cyclone
                 V Devices" chapter.
               • Scan Manager on page 7-1
               • Arm Infocenter
                 Refer to the CoreSight Components Technical Reference Manual on the Arm Infocenter website.

      System Trace Macrocell
               The STM allows messages to be injected into the trace stream for delivery to the host debugger receiving
               the trace data. These messages can be sent through stimulus ports or the hardware EVENT interface. The
               STM allows these messages to be time stamped.
               The STM provides an AMBA Advanced eXtensible Interface (AXI) slave interface used to create trace
               events. The interface can be accessed by the MPU subsystem, direct memory access (DMA) controller, and
               masters implemented as soft logic in the FPGA fabric through the FPGA-to-HPS bridge. The AXI slave
               interface supports three address segments, where each address segment is 16 MB and each segment
               supports up to 65536 channels. Each channel occupies 256 bytes of address space.
               The STM also provides 32 hardware EVENT pins. The higher-order 28 pins (31:4) are connected to the
               FPGA fabric, allowing logic inside FPGA to insert messages into the trace stream. When the STM detects
               a rising edge on an EVENT pin, a message identifying the EVENT is inserted into the stream. The lower
               four EVENT pins (3:0) are connected to csCTI.

               Related Information
               • HPS-FPGA Bridges on page 9-1



Altera Corporation                                                                               CoreSight Debug and Trace

                                                                                                          Send Feedback
<!-- p.11-5 (pdf 746) -->
cv_5v4
2020.02.28                                                                                            Trace Funnel      11-5

                  • Arm Infocenter
                    For more information, refer to the CoreSight System Trace Macrocell Technical Reference Manual on the
                    Arm Infocenter website.
                  • csCTI on page 11-19

      Trace Funnel
                  The Trace Funnel is used to combine multiple trace streams into one trace stream. There are three trace
                  streams that use the following funnel ports:

      Table 11-1: Trace Stream Connections
                      Funnel Port                                             Description
             0                              The trace stream coming from PTM connected to CPU0 uses this port.
             1                              The trace stream coming from PTM connected to CPU1 uses this port.
             2                              Not connected.
             3                              The trace stream coming from STM uses this port.
             4 .. 7                         Not connected.


                  Related Information
                  • Arm Infocenter
                    Refer to the CoreSight Components Technical Reference Manual on the Arm Infocenter website.
                  • Program Trace Macrocell on page 11-11

      CoreSight Trace Memory Controller
                  The CoreSight Trace Memory Controller (TMC) has three possible configurations:
                  • Embedded Trace FIFO (ETF)
                  • Embedded Trace Router (ETR)
                  • Embedded Trace Buffer (ETB)
                  ETB is not used in this device.

                  Related Information
                  Arm Infocenter
                  For more information, refer to the CoreSight System Trace Memory Controller Technical Reference Manual
                  on the Arm Infocenter website.

      Embedded Trace FIFO
                  The Trace Funnel output is sent to the ETF. The ETF is used as an elastic buffer between trace generators
                  (STM, PTM) and trace destinations. The ETF stores up to 32 KB of trace data in the on-chip trace RAM.




 CoreSight Debug and Trace                                                                                    Altera Corporation

         Send Feedback
<!-- p.11-6 (pdf 747) -->
                                                                                                                       cv_5v4
    11-6       Embedded Trace Router                                                                                2020.02.28

               Related Information
               Arm Infocenter
               For more information, refer to the CoreSight System Trace Memory Controller Technical Reference Manual
               on the Arm Infocenter website.

      Embedded Trace Router
               The ETR can route trace data to the HPS on-chip RAM, the HPS SDRAM, and any memory in the FPGA
               fabric connected to the HPS-to-FPGA bridge. The ETR receives trace data from the AMBA Trace Bus
               Replicator. By default, the buffer to receive the trace data resides in SDRAM at offset 0x00100000 and is
               32 KB. You can override this default configuration by programming registers in the ETR.

               Related Information
               • HPS-FPGA Bridges on page 9-1
               • CoreSight Debug and Trace Programming Model on page 11-16
               • Arm Infocenter
                 For more information, refer to the CoreSight System Trace Memory Controller Technical Reference
                 Manual on the Arm Infocenter website.

      AMBA Trace Bus Replicator
               The AMBA Trace Bus Replicator broadcasts trace data from the ETF to the ETR and TPIU.

               Related Information
               Arm Infocenter
               Refer to the CoreSight Components Technical Reference Manual on the Arm Infocenter website.

      Trace Port Interface Unit
               The TPIU is a bridge between on-chip trace sources and an off-chip trace port. The TPIU receives trace
               data from the Trace Bus Replicator (Replicator) and drives the trace data to a trace port analyzer.
               The trace output from the TPIU is software programmable and can be set to either 8 or 32 bits wide. The
               trace output is routed to an 8-bit HPS I/O interface and a 32-bit interface to the FPGA fabric. The trace
               data sent to the FPGA fabric can be transported off-chip using available serializer/deserializer (SERDES)
               resources in the FPGA.

               Related Information
               Arm Infocenter
               Refer to the CoreSight Components Technical Reference Manual on the Arm Infocenter website.

      Embedded Cross Trigger System
               The ECT system provides a mechanism for the components listed in "Features of the CoreSight Debug and
               Trace" to trigger each other. The ECT consists of the following modules:
               • Cross Trigger Interface (CTI)
               • Cross Trigger Matrix (CTM)




Altera Corporation                                                                                CoreSight Debug and Trace

                                                                                                           Send Feedback
<!-- p.11-7 (pdf 748) -->
cv_5v4
2020.02.28                                                                             Embedded Cross Trigger System               11-7

      Figure 11-2: Generic ECT System

              The following figure shows an example of how CTIs and CTMs are used in a generic ECT setup. Though
              the signal travels through channel 2, it only enters and exits through trigger inputs and outputs you
              configure.
              Note: The red line depicts an trigger input to one CTI generating a trigger output in another CTI.


                                                          CTI




                                                                                                   Trigger Outputs




                                                                                                   Trigger Inputs




                                                                          Channel
                                                                          Interface
                                               Channel                                  Channel
                                              Interface   CTM              Channel 0   Interface
                                                                           Channel 1
                    Trigger         CTI                                    Channel 2                   CTI             Trigger
                  Interface                                                Channel 3                                   Interface


                                                                          Channel
                                                                          Interface




                                                                CTI



                                                                      Trigger
                                                                      Interface



              Related Information
              • Cross Trigger Interface on page 11-8
              • Features of CoreSight Debug and Trace on page 11-2
              • Cross Trigger Matrix on page 11-8

 CoreSight Debug and Trace                                                                                           Altera Corporation

         Send Feedback
<!-- p.11-8 (pdf 749) -->
                                                                                                                          cv_5v4
    11-8       Cross Trigger Interface                                                                                 2020.02.28

      Cross Trigger Interface
               CTIs allow trigger sources and sinks to interface with the ECT. Each CTI supports up to eight trigger
               inputs and eight trigger outputs, and is connected to a CTM. Figure 11-3 shows the relationship of trigger
               inputs, trigger outputs, and CTM channels of a CTI.
      Figure 11-3: CTI Connections

               The following figure shows the eight potential trigger input and trigger output connections that are
               supported.


                               CTI

                                                                                                  Channel
                                                                                                  Connection




                                     Trigger Inputs         Trigger Outputs


               The HPS debug system contains the following CTIs:
               • csCTI—performs cross triggering between the STM, ETF, ETR, and TPIU.
               • FPGA-CTI—exposes the cross-triggering system to the FPGA fabric.
               • CTI-0 and CTI-1—reside in the MPU debug subsystem. Each CTI is associated with a processor and
                 the processor’s PTM.

      Cross Trigger Matrix
               A CTM is a transport mechanism for triggers traveling from one CTI to one or more CTIs or CTMs. The
               HPS contains two CTMs. One CTM connects csCTI and FPGA-CTI; the other connects CTI-0 and CTI-1.
               The two CTMs are connected together, allowing triggers to be transmitted between the MPU debug
               subsystem, the debug system, and the FPGA fabric.
               Each CTM has four ports and each port has four channels. Each CTM port can be connected to a CTI or
               another CTM.




Altera Corporation                                                                                CoreSight Debug and Trace

                                                                                                               Send Feedback
<!-- p.11-9 (pdf 750) -->
cv_5v4
2020.02.28                                                                              Cross Trigger Matrix     11-9

      Figure 11-4: CTM Channel Structure

              The following figure shows the structure of a CTM channel. Paths inside the CTM are purely combinato‐
              rial.

                                                    In              Out




                                        Channel 0




 CoreSight Debug and Trace                                                                             Altera Corporation

         Send Feedback
<!-- p.11-10 (pdf 751) -->
                                                                                                                                          cv_5v4
    11-10      Cross Trigger Matrix                                                                                                    2020.02.28

      Figure 11-5: CTI Trigger Connections

               Each CTI trigger input can be connected through a CTM to one or more trigger outputs under control by
               a debugger. The following figure shows an example of CTI trigger connections.
               Note: The red lines depict the impact one trigger input can have on the entire system.


                                                           CTI




                                                                                                    Trigger Outputs




                                                                                                    Trigger Inputs




                                                                           Channel
                                                                           Interface
                                                Channel                                  Channel
                                               Interface   CTM              Channel 0   Interface
                       Trigger                                              Channel 1                                      Trigger
                     Interface
                                      CTI                                   Channel 2                   CTI                Interface
                                                                            Channel 3


                                                                           Channel
                                                                           Interface




                                                                 CTI



                                                                       Trigger
                                                                       Interface



               Related Information
               Arm Infocenter
               Refer to the CoreSight Components Technical Reference Manual on the Arm Infocenter website.




Altera Corporation                                                                                               CoreSight Debug and Trace

                                                                                                                          Send Feedback
<!-- p.11-11 (pdf 752) -->
cv_5v4
2020.02.28                                                                              Program Trace Macrocell      11-11

      Program Trace Macrocell
                The PTM performs real-time program flow instruction tracing and provides a variety of filters and triggers
                that can be used to trace specific portions of code.
                The HPS contains two PTMs. Each PTM is paired with a processor and CTI. Trace data generated from
                the PTM can be transmitted off-chip using HPS pins, or to the FPGA fabric, where it can be pre-processed
                and transmitted off-chip using high-speed FPGA pins.

                Related Information
                Arm Infocenter
                For more information, refer to the CoreSight PTM-A9 Technical Reference Manual .

      HPS Debug APB Interface
                The HPS can extend the CoreSight debug control bus into the FPGA fabric. The debug interface is an
                APB-compatible interface with built-in clock crossing.

                Related Information
                • FPGA Interface on page 11-11
                • HPS Component Interfaces on page 29-1

      FPGA Interface
                The following components connect to the FPGA fabric. This section lists the signals from the debug
                system to the FPGA.

      DAP
                The DAP uses the system APB port to connect to the FPGA.

      Table 11-2: DAP
                The following table shows the signal description between DAP and FPGA.
                                 Signal                                                 Description
             h2f_dbg_apb_PADDR                                   Address bus to system APB port, when PADDR
             h2f_dbg_apb_PADDR31                                 Address bus to system APB port, when PADDR31
             h2f_dbg_apb_PENABLE                                 Enable signal from system APB port
             h2f_dbg_apb_PRDATA[32]                              32-bit system APB port read data bus
             h2f_dbg_apb_PREADY                                  Ready signal to system APB port
             h2f_dbg_apb_PSEL                                    Select signal from system APB port
             h2f_dbg_apb_PSLVERR                                 Error signal to system APB port
             h2f_dbg_apb_PWDATA[32]                              32-bit system APB port write data bus




 CoreSight Debug and Trace                                                                                 Altera Corporation

         Send Feedback
<!-- p.11-12 (pdf 753) -->
                                                                                                                     cv_5v4
    11-12      STM                                                                                                2020.02.28

                                Signal                                               Description
            h2f_dbg_apb_PWRITE                                  Select whether read or write to system APB port
                                                                • 0 - System APB port read from DAP
                                                                • 1 - System APB Port write to DAP


      STM
               The STM has 28 event pins, f2h_stm_hw_events[28], for FPGA to trigger events to STM.

      FPGA-CTI
               The FPGA-CTI allows the FPGA to send and receive triggers from the debug system.

      Table 11-3: FPGA-CTI Signal Description Table
               The following table lists the signal descriptions between the FPGA-CTI and FPGA.
                                Signal                                               Description
            h2f_cti_trig_in[8]                                  Trigger input from FPGA
            h2f_cti_trig_in_ack[8]                              ACK signal to FPGA
            h2f_cti_trig_out[8]                                 Trigger output to FPGA
            h2f_cti_trig_out_ack[8]                             ACK signal from FPGA
            h2f_cti_clk                                         Clock input from FPGA
            h2f_cti_fpga_clk_en                                 Clock enable driven by FPGA
            h2f_cti_asicctl[8]                                  Signal from FPGA


               Related Information
               Arm Infocenter
               For more information about the cross-trigger interface




Altera Corporation                                                                             CoreSight Debug and Trace

                                                                                                        Send Feedback
<!-- p.11-13 (pdf 754) -->
cv_5v4
2020.02.28                                                                                               TPIU        11-13

      TPIU
      Figure 11-6: Trace Clock and Trace Data Width




      Table 11-4: TPIU Signals
                The following table lists the signal descriptions between the TPIU and FPGA.
                                 Signal                                                   Description
             h2f_tpiu_clk_ctl                                    Selects whether trace data is captured using the
                                                                 internal TPIU clock, which is the dbg_trace_clk
                                                                 signal from the clock manager; or an external clock
                                                                 provided as an input to the TPIU from the FPGA.
                                                                 0 - use h2f_tpiu_clock_in
                                                                 1 - use internal clock
                                                                 Note: When the FPGA is powered down or not
                                                                 configured the TPIU uses the internal clock.

             h2f_tpiu_data[32]                                   32 bit trace data bus to the FPGA. Trace data
                                                                 changes on both edges of h2f_tpiu_clock.
                                                                 Note: When the FPGA is powered down or not
                                                                 configured, the TPIU sends the lower 8-bits trace
                                                                 data to I/Os.

             h2f_tpiu_clock_in                                   Clock from the FPGA used to capture trace data.


 CoreSight Debug and Trace                                                                                Altera Corporation

         Send Feedback
<!-- p.11-14 (pdf 755) -->
                                                                                                                  cv_5v4
    11-14        Debug Clocks                                                                                  2020.02.28

                                  Signal                                          Description
            h2f_tpiu_clock                                   Clock output from TPIU


      Debug Clocks

      Table 11-5: CoreSight Clocks

                 Arm Clock Name               Clock Source     HPS Clock Signal                 Description
                                                                    Name

            ATCLK                          Clock manager     dbg_at_clk           Trace bus clock.

            CTICLK (for csCTI)             Clock manager     dbg_at_clk           Cross trigger interface clock
                                                                                  for csCTI. It can be synchro‐
                                                                                  nous or asynchronous to
                                                                                  CTMCLK.

            CTICLK (for FPGA-CTI)          FPGA fabric       fpga_cti_clk         Cross trigger interface clock
                                                                                  for FPGA-CTI.

            CTICLK (for CTI-0 and CTI-     Clock manager     mpu_clk              Cross trigger interface clock
            1)                                                                    for CTI-0 and CTI-1. It can
                                                                                  be synchronous or asynchro‐
                                                                                  nous to CTMCLK.

            CTMCLK (for csCTM)             Clock manager     dbg_clk              Cross trigger matrix clock for
                                                                                  csCTM. It can be synchro‐
                                                                                  nous or asynchronous to
                                                                                  CTICLK.

            CTMCLK (for CTM)               Clock manager     mpu_clk              Cross trigger matrix clock for
                                                                                  CTM. It can be synchronous
                                                                                  or asynchronous to CTICLK.

            DAPCLK                         Clock manager     dbg_clk              DAP internal clock. It must
                                                                                  be equivalent to PCLKDBG.
                                                                                  dbg_clk must be at least
                                                                                  twice as fast as the JTAG
                                                                                  clock.

            PCLKDBG                        Clock manager     dbg_clk              Debug APB (DAPB) clock.

            HCLK                           Clock manager     dbg_clk              Used by the AHB-Lite master
                                                                                  inside the DAP. It is
                                                                                  asynchronous to DAPCLK. In
                                                                                  the HPS, the AHB-Lite port
                                                                                  uses same clock as DAPCLK.




Altera Corporation                                                                          CoreSight Debug and Trace

                                                                                                       Send Feedback
<!-- p.11-15 (pdf 756) -->
cv_5v4
2020.02.28                                                                                         Debug Resets        11-15


                Arm Clock Name                 Clock Source          HPS Clock Signal                Description
                                                                          Name

             PCLKSYS                       Clock manager          l4_mp_clk               Used by the
                                                                                          APB slave port inside the
                                                                                          DAP. It is asynchronous to
                                                                                          DAPCLK.

             SWCLKTCK                      JTAG interface         dap_tck tpiu_           The SWJ-DP clock driven by
                                                                  traceclkin              the external debugger
                                           FPGA fabric                                    through either the JTAG
                                                                  Note: There are two
                                           Note: There are two          signal names.     interface or the FPGA fabric.
                                                 clock sources.                           It is asynchronous to DAPCLK.
                                                                                          When through the JTAG
                                                                                          interface, this clock is the
                                                                                          same as TCK of the JTAG
                                                                                          interface.

             TRACECLKIN                    Clock manager          dbg_trace_clk           TPIU trace clock input. It is
                                                                                          asynchronous to ATCLK. In
                                                                                          the HPS, this clock can come
                                                                                          from the clock manager or
                                                                                          the FPGA fabric.


                Related Information
                Arm Infocenter
                For more information about the CoreSight port names, refer to the CoreSight Technology System Design
                Guide.

      Debug Resets
                The CoreSight system uses several resets.

      Table 11-6: CoreSight Resets

             Arm Reset Name           Clock Source          HPS Reset Signal Name                   Description

             ATRESETn             Reset manager        dbg_rst_n                        Trace bus reset. It resets all
                                                                                        registers in the ATCLK domain.

             nCTIRESET            Reset manager        dbg_rst_n                        CTI reset signal. It resets all
                                                                                        registers in the CTICLK domain.
                                                                                        In the HPS, there are four
                                                                                        instances of CTI. All four use
                                                                                        the same reset signal.

             DAPRESETn            Reset manager        dbg_rst_n                        DAP internal reset. It is
                                                                                        connected to PRESETDBGn.



 CoreSight Debug and Trace                                                                                  Altera Corporation

         Send Feedback
<!-- p.11-16 (pdf 757) -->
                                                                                                                          cv_5v4
    11-16      CoreSight Debug and Trace Programming Model                                                             2020.02.28

            Arm Reset Name           Clock Source         HPS Reset Signal Name                   Description

            PRESETDBGn           Reset manager        dbg_rst_n                      Debug APB reset. Resets all
                                                                                     registers clocked by PCLKDBG.

            HRESETn              Reset manager        sys_dbg_rst_n                  SoC-provided reset signal that
                                                                                     resets all of the AMBA on-chip
                                                                                     interconnect. Use this signal to
                                                                                     reset the DAP AHB-Lite master
                                                                                     port.

            PRESETSYSn           Reset manager        sys_dbg_rst_n                  Resets system APB slave port of
                                                                                     DAP.

            nCTMRESET            Reset manager        dbg_rst_n                      CTM reset signal. It resets all
                                                                                     signals clocked by CTMCLK.

            nPOTRST              Reset manager        tap_cold_rst_n                 True power on reset signal to
                                                                                     the DAP SWJ-DP. It must only
                                                                                     reset at power-on.

            nTRST                JTAG interface       nTRST pin                      Resets the DAP TAP controller
                                                                                     inside the SWJ-DP. This signal
                                                                                     is driven by the host using the
                                                                                     JTAG connector.

            TRESETn              Reset manager        dbg_rst_n                      Reset signal for TPIU. Resets all
                                                                                     registers in the TRACECLKIN
                                                                                     domain.


               The ETR stall enable field (etrstallen) of the ctrl register in the reset manager controls whether the
               ETR is requested to stall its AXI master interface to the L3 interconnect before a warm or debug reset.
               The level 4 (L4) watchdog timers can be paused during debugging to prevent reset while the processor is
               stopped at a breakpoint.
               Related Information
               • Reset Manager on page 4-1
               • Watchdog Timer on page 25-1
               • Arm Infocenter
                 For more information about the CoreSight port names, refer to the CoreSight Technology System Design
                 Guide.


      CoreSight Debug and Trace Programming Model
               This section describes programming model details specific to the device implementation of the Arm
               CoreSight technology.




Altera Corporation                                                                                CoreSight Debug and Trace

                                                                                                           Send Feedback
<!-- p.11-17 (pdf 758) -->
cv_5v4
2020.02.28                                                                          Coresight Component Address     11-17

              The debug components can be configured to cause triggers when certain events occur. For example, soft
              logic in the FPGA fabric can signal an event which triggers an STM message injection into the trace
              stream.
              Related Information
              Arm Infocenter
              Programming interface details of each CoreSight component.

      Coresight Component Address
              CoreSight components are configured through memory-mapped registers, located at offsets relative to the
              CoreSight component base address. CoreSight component base addresses are accessible through the
              component address table in the DAP ROM.

      Table 11-7: Coresight Component Address Table
              The following table is located in the ROM table portion of the DAP.
                    ROM Entry                           Offset[30:12]                             Description

                         0x0                               0x00001                       ETF Component Base Address

                         0x1                               0x00002                       CTI Component Base Address

                         0x2                               0x00003                      TPIU Component Base Address

                         0x3                               0x00004                       Trace Funnel Component Base
                                                                                                   Address

                         0x4                               0x00005                      STM Component Base Address

                         0x5                               0x00006                      ETR Component Base Address

                         0x6                               0x00007                       FPGA-CTI Component Base
                                                                                                Address

                         0x7                               0x00100                                 A9 ROM

                         0x8                               0x00080                                FPGA ROM

                         0x9                               0x00000                                End of ROM


              A host debugger can access this table at 0x80000000 through the DAP. HPS masters can access this ROM
              at 0xFF000000. Registers for a particular CoreSight component are accessed by adding the register offset to
              the CoreSight component base address, and adding that total to the base address of the ROM table.
              The base address of the ROM table is different when accessed from the debugger (at 0x8000_0000) than
              when accessed from any HPS master (at 0xFF000000). For example, the CTI output enable (CTIOUTEN)
              register, CTIOUTEN[2] at offset 0xA8, can be accessed by the host debugger at 0x800020A8. To derive that
              value, add the host debugger access address to the ROM table of 0x80000000, to the CTI component base
              address of 0x00002000, to the CTIOUTEN[2] register offset of 0xA8.


 CoreSight Debug and Trace                                                                                 Altera Corporation

         Send Feedback
<!-- p.11-18 (pdf 759) -->
                                                                                                                           cv_5v4
    11-18      STM Channels                                                                                             2020.02.28

      STM Channels
               The STM AXI slave is connected to the MPU, DMA, and FPGA-to-HPS bridge masters. Each master has
               up to 65536 channels where each channel occupies 256 bytes of address space, for a total of 16 MB per
               master. The HPS address map allocates 48 MB of consecutive address space to the STM AXI slave port,
               divided in three 16 MB segments.

      Table 11-8: STM AXI Slave Port Address Allocation

              Segment                    Start Address                                    End Address

                 0                        0xFC000000                                      0xFCFFFFFF

                 1                        0xFD000000                                      0xFDFFFFFF

                 2                        0xFE000000                                      0xFEFFFFFF


               Each of the three masters can access any one of the three address segments. Your software design
               determines which master uses which segment, based on the value of bits 24 and 25 in the write address,
               AWADDRS[25:24]. Software must restrict each master to use only one of the three segments.


      Table 11-9: STM AXI Address Fields
               STM receives trace data over an AXI slave port. This table contains a list of signals associated with this
               interface.

                     AXI Signal Fields                                              Description

            AWADDRS[7:0]                               These bits index the 256 bytes of the stimulus port.

            AWADDRS[23:8]                              These bits identify the 65536 stimulus ports associated with a
                                                       master.

            AWADDRS[25:24]                             These bits identify the three masters. Only 0, 1, and 2 are valid
                                                       values.

            AWADDRS[31:26]                             Always 0x3F. Bits 24 to 31 combine to access 0xFC000000
                                                       through 0xFEFFFFFF.


               Each STM message contains a master ID that tells the host debugger which master is associated with the
               message. The STM master ID is determined by combining a portion of the AWADDRS signal and the AWPROT
               protection bit. In the following table, MasterID[6] identifies the




Altera Corporation                                                                                   CoreSight Debug and Trace

                                                                                                              Send Feedback
<!-- p.11-19 (pdf 760) -->
cv_5v4
2020.02.28                                                      CTI Trigger Connections to Outside the Debug System     11-19

      Table 11-10: STM Master ID Calculation

             Master ID Bits               AXI Signal Bits                                      Notes

             Master ID[5:0]    AWADDRS[29:24]                        The lowest two bits are sufficient to determine
                                                                     which master, but CoreSight uses a six-bit master
                                                                     ID.

             Master ID[6]      AWPROT[1]                             0 indicates a secure master; 1 indicates a
                                                                     nonsecure master.


                 In addition to access through STM channels, the higher-order 28 (31:4) of the 32 event signals are attached
                 to the FPGA through the FPGA-CTI. These event signals allow the FPGA fabric to send additional
                 messages using the STM.
                 Related Information
                 • HPS-FPGA Bridges on page 9-1
                 • Arm Infocenter
                   For more information, refer to "System Trace Macrocell" in the Programmers' Model Architecture
                   Specification .
                 • FPGA-CTI on page 11-12

      CTI Trigger Connections to Outside the Debug System
                 The following CTIs in the HPS debug system connect to outside the debug system:
                 • csCTI
                 • FPGA-CTI

      csCTI
                 This section lists the trigger input, output, and output acknowledge pin connections implemented for
                 csCTI in the debug system. The trigger input acknowledge signals are not connected to pins.

      Table 11-11: csCTI Trigger Input Signals
                 The following table lists the trigger input pin connections implemented for csCTI.
              Pin Number                      Signal                                          Source

                   7                        ASYNCOUT                                           STM

                   6                      TRIGOUTHETE                                          STM

                   5                        TRIGOUTSW                                          STM

                   4                      TRIGOUTSPTE                                          STM

                   3                         ACQCOMP                                            ETR

                   2                           FULL                                             ETR


 CoreSight Debug and Trace                                                                                     Altera Corporation

         Send Feedback
<!-- p.11-20 (pdf 761) -->
                                                                                                                        cv_5v4
    11-20      csCTI                                                                                                 2020.02.28

            Pin Number                      Signal                                        Source

                 1                         ACQCOMP                                          ETF

                 0                           FULL                                           ETF


      Table 11-12: csCTI Trigger Output Signals
               The following table lists the trigger output pin connections implemented for csCTI.
            Pin Number                      Signal                                      Destination

                 7                         TRIGIN                                           ETF

                 6                         FLUSHIN                                          ETF

                 5                     HWEVENTS[3:2]                                       STM

                 4                     HWEVENTS[1:0]                                       STM

                 3                         TRIGIN                                          TPIU

                 2                         FLUSHIN                                         TPIU

                 1                         TRIGIN                                           ETR

                 0                         FLUSHIN                                          ETR


      Table 11-13: csCTI Trigger Output Acknowledge Signals
               The following table lists the trigger output pin acknowledge connections implemented for csCTI.
            Pin Number                      Signal                                        Source

                 7                            0                                              —

                 6                            0                                              —

                 5                            0                                              —

                 4                            0                                              —

                 3                        TRIGINACK                                        TPIU

                 2                       FLUSHINACK                                        TPIU

                 1                            0                                              —

                 0                            0                                              —




Altera Corporation                                                                                 CoreSight Debug and Trace

                                                                                                            Send Feedback
<!-- p.11-21 (pdf 762) -->
cv_5v4
2020.02.28                                                                                            FPGA-CTI      11-21

      FPGA-CTI
              FPGA-CTI connects the debug system to the FPGA fabric. FPGA-CTI has all of its triggers available to the
              FPGA fabric.

              Related Information
              Configuring Embedded Cross-Trigger Connections on page 11-21
              For more information about the triggers, refer to the "Configuring Embedded Cross-Trigger Connections"
              chapter.

      Configuring Embedded Cross-Trigger Connections
              CTI interfaces are programmable through a memory-mapped register interface.
              The specific registers are described in the CoreSight Components Technical Reference Manual, which you
              can download from the Arm Infocenter.
              To access registers in any CoreSight component through the debugger, the register offsets must be added
              to the CoreSight component’s base address. That combined value must then be added to the address at
              which the ROM table is visible to the debugger (0x80000000).
              Each CTI has two interfaces, the trigger interface and the channel interface. The trigger interface is the
              interface between the CTI and other components. It has eight trigger signals, which are hardwired to other
              components. The channel interface is the interface between a CTI and its CTM, with four bidirectional
              channels. The mapping of trigger interface to channel interface (and vice versa) in a CTI is dynamically
              configured. You can enable or disable each CTI trigger output and CTI trigger input connection individu‐
              ally.
              For example, you can configure trigger input 0 in the FPGA-CTI to route to channel 3, and configure
              trigger output 3 in the FPGA-CTI and trigger output 7 in CTI-0 in the MPU debug subsystem to route
              from channel 3. This configuration causes a trigger at trigger input 0 in FPGA-CTI to propagate to trigger
              output 3 in the FPGA-CTI and trigger output 7 in CTI-0. Propagation can be single-to-single, single-to-
              multiple, multiple-to-single, and multiple-to-multiple.
              A particular soft logic signal in the FPGA connected to a trigger input in the FPGA-CTI can be configured
              to trigger a flush of trace data to the TPIU. For example, you can configure channel 0 to trigger output 2 in
              the csCTI. Then configure trigger input T3 to channel 0 in FPGA-CTI. Trace data is flushed to the TPIU
              when a trigger is received at trigger output 2 in the csCTI.
              Another soft logic signal in the FPGA connected to trigger input T2 in FPGA-CTI can be configured to
              trigger an STM message. The csCTI output triggers 4 and 5 are wired to the STM CoreSight component in
              the HPS. For example, configure channel 1 to trigger output 4 in the csCTI. Then configure trigger input
              T2 to channel 1 in FPGA-CTI.
              Another soft logic signal in the FPGA fabric connected to trigger input T1 in FPGA-CTI can be
              configured to trigger a breakpoint on CPU 1. Trigger output 1 in CTI-1 is wired to the debug request
              (EDBGRQ) signal of CPU-1. For example, configure channel 2 to trigger output 1 in CTI-1. Then
              configure trigger input T1 to channel 2 in FPGA-CTI.

              Related Information
              • Coresight Component Address on page 11-17
              • Arm Infocenter
                For more information about the cross-trigger interface


 CoreSight Debug and Trace                                                                                 Altera Corporation

         Send Feedback
<!-- p.11-22 (pdf 763) -->
                                                                                                                        cv_5v4
    11-22      Configuring Trigger Input 0                                                                           2020.02.28

      Configuring Trigger Input 0
               For example, you can configure trigger input 0 in the FPGA-CTI to route to channel 3, and configure
               trigger output 3 in the FPGA-CTI and trigger output 7 in CTI-0 in the MPU debug subsystem to route
               from channel 3. This configuration causes a trigger at trigger input 0 in FPGA-CTI to propagate to trigger
               output 3 in the FPGA-CTI and trigger output 7 in CTI-0. Propagation can be single-to-single, single-
               tomultiple, multiple-to-single, or multiple-to-multiple.

      Triggering a Flush of Trace Data to the TPIU
               A particular soft logic signal in the FPGA connected to a trigger input in the FPGA-CTI can be configured
               to trigger a flush of trace data to the TPIU. For example, you can configure channel 0 to trigger output 2 in
               csCTI. Then configure trigger input T3 to channel 0 in FPGA-CTI. Trace data is flushed to the TPIU when
               a trigger is received at trigger output 2 in csCTI.

      Triggering an STM message
               Another soft logic signal in the FPGA connected to trigger input T2 in FPGA-CTI can be configured to
               trigger an STM message. csCTI output triggers 4 and 5 are wired to the STM CoreSight component in the
               HPS. For example, configure channel 1 to trigger output 4 in csCTI. Then configure trigger input T2 to
               channel 1 in FPGA-CTI.

      Triggering a Breakpoint on CPU 1
               Another soft logic signal in the FPGA fabric connected to trigger input T1 in FPGA-CTI can be
               configured to trigger a breakpoint on CPU 1. Trigger output 1 in CTI-1 is wired to the external debug
               request (EDBGRQ) signal of CPU-1. For example, configure channel 2 to trigger output 1 in CTI-1. Then
               configure trigger input T1 to channel 2 in FPGA-CTI.




Altera Corporation                                                                                 CoreSight Debug and Trace

                                                                                                            Send Feedback
<!-- p.11-23 (pdf 764) -->
cv_5v4
2020.02.28                                         CoreSight Debug and Trace Address Map and Register Definitions     11-23



      CoreSight Debug and Trace Address Map and Register Definitions
              The address map and register definitions for CoreSight Debug and Trace consist of the following regions:

              System Trace Macrocell (STM) Module Address Map on page 11-24
              This address space holds the registers used for CoreSight System Trace Macrocell. For detailed information
              about the STM module and register descriptions, click here to access the Arm documentation for the
              CoreSight STM-101.
              Debug Access Port (DAP) Module Address Map on page 11-24
              This address space is allocated to the Debug Access Port (DAP). For detailed information about the use of
              this address space, click here to access the Arm documentation for the DAP.
              MPU Address Map on page 11-26
              This address space is allocated to the MPU. For detailed information about the use of this address space,
              click here to access the Arm documentation for the Cortex-A9 MPCore.
              MPU L2 Cache Controller (L2C-310) Module Address Map on page 11-27
              This address space is allocated to the MPU L2 cache controller. For detailed information about the use of
              this address space, click here to access the Arm documentation for the L2C-310.

              Related Information
              • Introduction to the Hard Processor System on page 2-1
                  The base addresses of all modules are also listed in the Introduction to the Hard Processor System
                  chapter.
              • System Trace Macrocell (STM) Module Address Map on page 11-24
              This address space holds the registers used for CoreSight System Trace Macrocell. For detailed information
              about the STM module and register descriptions, click here to access the Arm documentation for the
              CoreSight STM-101.
              • Debug Access Port (DAP) Module Address Map on page 11-24
              This address space is allocated to the Debug Access Port (DAP). For detailed information about the use of
              this address space, click here to access the Arm documentation for the DAP.
              • MPU Address Map on page 11-26
              This address space is allocated to the MPU. For detailed information about the use of this address space,
              click here to access the Arm documentation for the Cortex-A9 MPCore.
              • MPU L2 Cache Controller (L2C-310) Module Address Map on page 11-27
              This address space is allocated to the MPU L2 cache controller. For detailed information about the use of
              this address space, click here to access the Arm documentation for the L2C-310.
              • Cyclone V Address Map and Register Definitions
                  Web-based address map and register definitions




 CoreSight Debug and Trace                                                                                   Altera Corporation

         Send Feedback
<!-- p.11-24 (pdf 765) -->
                                                                                                                         cv_5v4
    11-24         System Trace Macrocell (STM) Module Address Map                                                     2020.02.28

      System Trace Macrocell (STM) Module Address Map
                  This address space holds the registers used for CoreSight System Trace Macrocell. For detailed information
                  about the STM module and register descriptions, click here to access the Arm documentation for the
                  CoreSight STM-101.

      Table 11-14: STM Module Address Range
                  Module Instance                    Start Address                           End Address
            STM                             0xFC000000                      0xFEFFFFFF



      Debug Access Port (DAP) Module Address Map
                  This address space is allocated to the Debug Access Port (DAP). For detailed information about the use of
                  this address space, click here to access the Arm documentation for the DAP.

      Table 11-15: DAP Module Address Range
                  Module Instance                    Start Address                           End Address
            DAP                             0xFF000000                      0xFF1FFFFF


      Table 11-16: DAP Module Register Space
            Register Group                 Description                   Start Address                   End Address
            DAP ROM                 This address space is   0xFF000000                             0xFF000FFF
                                    allocated for the Debug
                                    Access Port (DAP)
                                    ROM.
            ETF                     This address space is 0xFF001000                               0xFF001FFF
                                    allocated for the
                                    Embedded Trace FIFO.
            CTI                     This address space is    0xFF002000                            0xFF002FFF
                                    allocated for the Cross-
                                    Trigger Interface (CTI).
            TPIU                    This address space is      0xFF003000                          0xFF003FFF
                                    allocated for the Trace
                                    Port Interface Unit.
            Trace Funnel            This is the address        0xFF004000                          0xFF004FFF
                                    space is allocated for
                                    the Trace Funnel.
            STM                     This address space is    0xFF005000                            0xFF005FFF
                                    allocated for the System
                                    Trace Macrocell (STM).




Altera Corporation                                                                                  CoreSight Debug and Trace

                                                                                                             Send Feedback
<!-- p.11-25 (pdf 766) -->
cv_5v4
2020.02.28                                                    Debug Access Port (DAP) Module Address Map     11-25

             Register Group         Description                 Start Address                    End Address
             ETR              This address space is    0xFF006000                          0xFF006FFF
                              allocated for the
                              Embedded Trace
                              Router.
             CTI FPGA         This address space is    0xFF007000                          0xFF007FFF
                              allocated for the Cross-
                              Trigger Interface of the
                              FPGA.
             FPGA ROM         This address space is  0xFF080000                            0xFF080FFF
                              allocated for the FPGA
                              ROM.
             FPGA CoreSight   This address space is  0xFF081000                            0xFF0FF000
             Components       allocated for the FPGA
                              CoreSight
                              Components.
             Cortex-A9 ROM    This address space is    0xFF100000                          0xFF10FFFF
                              allocated for the
                              Cortex-A9 ROM.
             CPU0 Debug       This address space is    0xFF110000                          0xFF110FFF
                              allocated for CPU0
                              Debug.
             CPU0 PMU         This address space is    0xFF111000                          0xFF111FFF
                              allocated for the CPU0
                              PMU.
             CPU1 Debug       This address space is    0xFF112000                          0xFF112FFF
                              allocated for CPU1
                              Debug.
             CPU1 PMU         This address space is    0xFF113000                          0xFF117FFF
                              allocated for the CPU1
                              PMU.
             CTI0             This address space is    0xFF118000                          0xFF118FFF
                              allocated for Cross-
                              Trigger Interface 0
                              (CTI0).
             CTI1             This address space is    0xFF119000                          0xFF11BFFF
                              allocated for Cross-
                              Trigger Interface 1
                              (CTI1)




 CoreSight Debug and Trace                                                                          Altera Corporation

         Send Feedback
<!-- p.11-26 (pdf 767) -->
                                                                                                                          cv_5v4
    11-26         MPU Address Map                                                                                      2020.02.28

            Register Group                Description                     Start Address                   End Address
            PTM0                    This addres space is      0xFF11C000                            0xFF11CFFF
                                    allocated for Program
                                    Trace Macrocell 0
                                    (PTM0)
            PTM1                    This address space is     0xFF11D000                            0xFF11DFFF
                                    allocated for Program
                                    Trace Macrocell 1
                                    (PTM1).


      MPU Address Map
                  This address space is allocated to the MPU. For detailed information about the use of this address space,
                  click here to access the Arm documentation for the Cortex-A9 MPCore.

      Table 11-17: MPU Module Address Range
                  Module Instance                    Start Address                            End Address
            MPU                            0xFFFEC000                       0xFFFEEFFF


      Table 11-18: MPU Module Register Space
            Module Instance               Description                     Start Address                   End Address
            SCU                     This address space is   0xFFFEC000                              0xFFFEC0FF
                                    allocated for the Snoop
                                    Control Unit registers.
            GIC                     This address space is     0xFFFEC100                            0xFFFEC1FF
                                    allocated for the
                                    General Interrupt
                                    Controller (GIC)
                                    registers.
            Global Timer            This address space is    0xFFFC200                              0xFFFEC2FF
                                    allocated for the Global
                                    Timer registers.
            Reserved                This address space is     0xFFFEC300                            0xFFFEC5FF
                                    reserved.
            Private Timers          This is the address       0xFFFEC600                            0xFFFEC6FF
            and Watchdog            space is allocated for
            Timers                  private timers and
                                    watchdog timers.




Altera Corporation                                                                                   CoreSight Debug and Trace

                                                                                                              Send Feedback
<!-- p.11-27 (pdf 768) -->
cv_5v4
2020.02.28                                                   MPU L2 Cache Controller (L2C-310) Module Address Map     11-27

             Module Instance            Description                     Start Address                     End Address
             Reserved             This address space is     0xFFFEC700                             0xFFFEC7FF
                                  reserved.
                                  Caution: Any access to
                                  this region causes a
                                  SLVERR abort
                                  exception.

             Interrupt            This address space is     0xFFFED000                             0xFFFEDFFF
             Distributor          allocated for the
                                  interrupt distributor.
             Reserved             This address space is     0xFFFEE000                             0xFFFEEFFF
                                  reserved.


      MPU L2 Cache Controller (L2C-310) Module Address Map
                This address space is allocated to the MPU L2 cache controller. For detailed information about the use of
                this address space, click here to access the Arm documentation for the L2C-310.

      Table 11-19: MPU L2 Cache Controller Address Range
                Module Instance                             Start Address                             End Address
             MPUL2                       0xFFFEF000                                         0xFFFEFFFF


      Table 11-20: MPU L2 Cache Controller Register Range
             Register Group             Description                     Start Address                     End Address
             Cache ID and         This address space is     0xFFFEF000                             0xFFFEF0FF
             Cache Type           allocated for the cache
                                  ID and cache type
                                  registers.
             Control              This is the address       0xFFFEF100                             0xFFFEF1FF
                                  space for the cache
                                  control registers.
             Interrupt/           This address space is     0xFFFEF200                             0xFFFEF2FF
             Counter Control      allocated for the
                                  Interrupt/Counter
                                  control registers.
             Reserved             This address space is     0xFFFEF300                             0xFFFEF6FF
                                  reserved.
             Cache                This is the address       0xFFFEF700                             0xFFFEF7FF
             Maintenance          space is allocated for
             Operations           the cache maintenance
                                  operation registers.

 CoreSight Debug and Trace                                                                                   Altera Corporation

         Send Feedback
<!-- p.11-28 (pdf 769) -->
                                                                                                           cv_5v4
    11-28      MPU L2 Cache Controller (L2C-310) Module Address Map                                     2020.02.28

            Register Group              Description                   Start Address        End Address
            Reserved             This address space is      0xFFFEF800                0xFFFEF8FF
                                 reserved.
            Cache Lockdown       This addres space is       0xFFFEF900                0xFFFEF9FF
                                 allocated for cache
                                 lockdown registers.
            Reserved             This address space is      0xFFFEFA00                0xFFFEFBFF
                                 reserved.
            Address              This address space is      0xFFFEFC00                0xFFFEFCFF
            Filtering            allocated for address
                                 filtering registers.
            Reserved             This address space is      0xFFFEFD00                0xFFFEFEFF
                                 reserved.
            Debug, Prefetch,     This address space is      0xFFFEFF00                0xFFFEFFFF
            Power                allocated for debug,
                                 prefetch and power
                                 registers.




Altera Corporation                                                                    CoreSight Debug and Trace

                                                                                               Send Feedback
