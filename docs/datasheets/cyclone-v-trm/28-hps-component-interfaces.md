<!-- source: cv_5v4.pdf | pdf pages 3439-3447 | printed pages 29-1 to 29-9 | revision 5v4 (2020.02.28, Quartus Prime 20.1) -->
<!-- cite as: chapter file + printed page, never the PDF page -->

# 29. HPS Component Interfaces

<!-- no printed page (pdf 3439) -->
        2020.02.28
                                                                                           HPS Component Interfaces
                                                                                                                                                                         29
       cv_5v4                       Subscribe                 Send Feedback


                This chapter describes the interfaces, including clocks and resets, implemented by the hard processor
                system (HPS) component.
                The majority of the resets can be enabled on an individual basis. The exception is the h2f_reset interface,
                which is always enabled.
                You must declare the clock frequency of each HPS-to-FPGA clock for timing purposes. Each possible
                clock, including ones that are available from peripherals, has its own parameter for describing the clock
                frequency. Declaring the clock frequency for HPS-to-FPGA clocks specifies how you plan to configure the
                PLLs and peripherals, to enable the Timing Analyzer to accurately estimate system timing. It has no effect
                on PLL settings.
                Related Information
                • Avalon Interface Specifications
                  For Avalon protocol timing, refer to Avalon Interface Specifications .
                • HPS Component Interfaces on page 29-1
                  For information about instantiating the HPS component, refer to the Instantiating the HPS Component
                  chapter.


    Memory-Mapped Interfaces

    FPGA-to-HPS Bridge

    Table 29-1: FPGA-to-HPS Bridges and Clocks

                      Interface Name                                                Description                                      Associated Clock Interface

            f2h_axi_slave                                       FPGA-to-HPS AXI slave interface                               f2h_axi_clock



                The FPGA-to-HPS interface is a configurable data width AXI slave allowing FPGA masters to issue
                transactions to the HPS. This interface allows the FPGA fabric to access the majority of the HPS slaves.
                This interface also provides a coherent memory interface.




     Intel Corporation. All rights reserved. Intel, the Intel logo, Altera, Arria, Cyclone, Enpirion, MAX, Nios, Quartus and Stratix words and logos are trademarks of
     Intel Corporation or its subsidiaries in the U.S. and/or other countries. Intel warrants performance of its FPGA and semiconductor products to current                 ISO
     specifications in accordance with Intel's standard warranty, but reserves the right to make changes to any products and services at any time without notice.        9001:2015
     Intel assumes no responsibility or liability arising out of the application or use of any information, product, or service described herein except as expressly     Registered
     agreed to in writing by Intel. Intel customers are advised to obtain the latest version of device specifications before relying on any published information
     and before placing orders for products or services.
     *Other names and brands may be claimed as the property of others.

www.altera.com
101 Innovation Drive, San Jose, CA 95134
<!-- p.29-2 (pdf 3440) -->
                                                                                                                    cv_5v4
    29-2       ACP Sideband Signals                                                                              2020.02.28

               The FPGA-to-HPS interface is an AXI-3 compliant interface with the following features:
               • Configurable data width: 32, 64, or 128 bits
               • Accelerator Coherency Port (ACP) sideband signals
               • HPS-side AXI bridge to manage clock crossing, buffering, and data width conversion
               Other interface standards in the FPGA fabric, such as connecting to Avalon® Memory-Mapped (Avalon-
               MM) interfaces, can be supported through the use of soft logic adapters. The Platform Designer
               (Standard) system integration tool automatically generates adapter logic to connect AXI to Avalon-MM
               interfaces.
               This interface has an address width of 32 bits. To access existing Avalon-MM/AXI masters, you can use the
               Intel Address Span Extender.
               Related Information
               • Clocks on page 29-4
               • Features of the HPS-FPGA Bridges on page 9-1
                 For more information, refer to the HPS FPGA AXI Bridges Component chapter.
               • HPS Component Interfaces on page 29-1
                 For information about the address span extender, refer to “Using the Address Span Extender
                 Component” in the Instantiating the HPS Component chapter.

      ACP Sideband Signals
               For communication with the ACP on the microprocessor unit (MPU) subsystem, AXI sideband signals are
               used to describe the inner cacheable attributes for the transaction.
               Related Information
               Cortex-A9 MPCore on page 10-4
               For more information about the ACP sideband signals, refer to the Cortex-A9 MPU Subsystem chapter.

      HPS-to-FPGA and Lightweight HPS-to-FPGA Bridges

      Table 29-2: HPS-to-FPGA and Lightweight HPS-to-FPGA Bridges and Clocks

                     Interface Name                      Description                    Associated Clock Interface

            h2f_axi_master                   HPS-to-FPGA AXI master interface h2f_axi_clock


            h2f_lw_axi_master                HPS-to-FPGA lightweight AXI           h2f_lw_axi_clock
                                             master interface


               The HPS-to-FPGA interface is a configurable data width AXI master (32-, 64-, or 128-bit) that allows HPS
               masters to issue transactions to the FPGA fabric.
               The lightweight HPS-to-FPGA interface is a 32-bit AXI master that allows HPS masters to issue transac‐
               tions to the FPGA fabric.
               Both HPS-to-FPGA interfaces are AXI-3 compliant. The HPS-side AXI bridges manage clock crossing,
               buffering, and data width conversion where necessary.




Altera Corporation                                                                              HPS Component Interfaces

                                                                                                         Send Feedback
<!-- p.29-3 (pdf 3441) -->
cv_5v4
2020.02.28                                                                           FPGA-to-HPS SDRAM Interface       29-3

                Other interface standards in the FPGA fabric, such as connecting to Avalon-MM interfaces, can be
                supported through the use of soft logic adapters. The Platform Designer (Standard) system integration tool
                automatically generates adaptor logic to connect AXI to Avalon-MM interfaces.
                Each AXI bridge accepts a clock input from the FPGA fabric and performs clock domain crossing
                internally. The exposed AXI interface operates on the same clock domain as the clock supplied by the
                FPGA fabric.
                Related Information
                • Clocks on page 29-4
                • Features of the HPS-FPGA Bridges on page 9-1
                  For more information, refer to the HPS FPGA AXI Bridges Component chapter.

      FPGA-to-HPS SDRAM Interface
                The FPGA-to-HPS SDRAM interface is a direct connection between the FPGA fabric and the HPS
                SDRAM controller. This interface is highly configurable, allowing a mix between number of ports and port
                width. The interface supports both AXI-3 and Avalon-MM protocols.

      Table 29-3: FPGA-to-HPS SDRAM Interfaces and Clocks

                   Interface Name                           Description                      Associated Clock Interface

             f2h_sdram0_data                   SDRAM AXI or Avalon-MM port 0            f2h_sdram0_clock


             f2h_sdram1_data                   SDRAM AXI or Avalon-MM port 1            f2h_sdram1_clock


             f2h_sdram2_data                   SDRAM AXI or Avalon-MM port 2            f2h_sdram2_clock


             f2h_sdram3_data                   SDRAM AXI or Avalon-MM port 3            f2h_sdram3_clock


             f2h_sdram4_data                   SDRAM AXI or Avalon-MM port 4            f2h_sdram4_clock


             f2h_sdram5_data                   SDRAM AXI or Avalon-MM port 5            f2h_sdram5_clock



                The FPGA-to-HPS SDRAM interface is a configurable interface to the multi-port SDRAM controller.
                The total data width of all interfaces is limited to a maximum of 256 bits in the read direction and 256 bits
                in the write direction. The interface is implemented as four 64-bit read ports and four 64-bit write ports.
                As a result, the minimum data width used by the interface is 64 bits, regardless of the number or type of
                interfaces.
                You can configure this interface the following ways:
                • AXI-3 or Avalon-MM protocol
                • Number of interfaces
                • Data width of interfaces



 HPS Component Interfaces                                                                                    Altera Corporation

         Send Feedback
<!-- p.29-4 (pdf 3442) -->
                                                                                                                      cv_5v4
    29-4       Clocks                                                                                              2020.02.28

               The FPGA-to-HPS SDRAM interface supports six command ports, allowing up to six Avalon-MM
               interfaces or three bidirectional AXI interfaces.
               Each command port is available either to implement a read or write command port for AXI, or to form
               part of an Avalon-MM interface.
               You can use a mix of Avalon-MM and AXI interfaces, limited by the number of command/data ports
               available. Some AXI features are not present in Avalon-MM interfaces.
               This interface has an address width of 32 bits. To access existing Avalon-MM/AXI masters, you can use the
               Address Span Extender.
               Note: If you connect the HPS-to-SDRAM interface with the Avalon MM pipeline bridge, you will to set
                     the bridge Addressing Unit setting to Word.
               Related Information
               • Clocks on page 29-4
               • HPS Component Interfaces on page 29-1
                 For information about the address span extender, refer to “Using the Address Span Extender
                 Component” in the Instantiating the HPS Component chapter.


      Clocks
               The HPS-to-FPGA clock interface supplies physical clocks to the FPGA. These clocks and resets are
               generated in the HPS.

      Alternative Clock Inputs to HPS PLLs
               This section lists alternative clock inputs to HPS PLLs.
               • f2h_periph_ref_clock—FPGA-to-HPS peripheral PLL reference clock. You can connect this clock
                 input to a clock in your design that is driven by the clock network on the FPGA side.
               • f2h_sdram_ref_clock—FPGA-to-HPS SDRAM PLL reference clock. You can connect this clock to a
                 clock in your design that is driven by the clock network on the FPGA side.

      User Clocks
               A user clock is a PLL output that is connected to the FPGA fabric rather than the HPS. You can connect a
               user clock to logic that you instantiate in the FPGA fabric.
               • h2f_user0_clock—HPS-to-FPGA user clock, driven from main PLL
               • h2f_user1_clock—HPS-to-FPGA user clock, driven from peripheral PLL
               • h2f_user2_clock—HPS-to-FPGA user clock, driven from SDRAM PLL
               Note: At power-up or reset, when CSEL[3:0]=0x0 or BSEL[2:0] is configured to boot from FPGA, the
                     HPS PLLs are in bypass mode. Thus, HPS user clocks exported to the FPGA fabric run at osc1_clk
                     frequency. For more information refer to the Clock Selection section.




Altera Corporation                                                                               HPS Component Interfaces

                                                                                                         Send Feedback
<!-- p.29-5 (pdf 3443) -->
cv_5v4
2020.02.28                                                                       AXI Bridge FPGA Interface Clocks      29-5

                Related Information
                Clock Select on page 31-25
                The boot ROM reads the clock select values to determine what frequency has been selected for the CPU
                clock and any interface clock during boot.

      AXI Bridge FPGA Interface Clocks
                The AXI interface has an asynchronous clock crossing in the FPGA-to-HPS bridge. The FPGA-to-HPS and
                HPS-to-FPGA interfaces are synchronized to clocks generated in the FPGA fabric. These interfaces can be
                asynchronous to one another. The SDRAM controller’s multiport front end (MPFE) transfers the data
                between the FPGA and HPS clock domains.
                • f2h_axi_clock—AXI slave clock for FPGA-to-HPS bridge, generated in FPGA fabric
                • h2f_axi_clock—AXI master clock for HPS-to-FPGA bridge, generated in FPGA fabric
                • h2f_lw_axi_clock—AXI master clock for lightweight HPS-to-FPGA bridge, generated in FPGA
                  fabric

      SDRAM Clocks
                You can configure the HPS component with up to six FPGA-to-HPS SDRAM clocks.
                Each command channel to the SDRAM controller has an individual clock source from the FPGA fabric.
                The interface clock is always supplied by the FPGA fabric, with clock crossing occurring on the HPS side
                of the boundary.
                The FPGA-to-HPS SDRAM clocks are driven by soft logic in the FPGA fabric.
                •   f2h_sdram0_clock—SDRAM clock for port 0
                •   f2h_sdram1_clock—SDRAM clock for port 1
                •   f2h_sdram2_clock—SDRAM clock for port 2
                •   f2h_sdram3_clock—SDRAM clock for port 3
                •   f2h_sdram4_clock—SDRAM clock for port 4
                •   f2h_sdram5_clock—SDRAM clock for port 5


      Peripheral FPGA Clocks
                The HPS peripheral clocks are exposed when the peripheral signals are routed to the FPGA.

      Table 29-4: Peripheral FPGA Clocks

                              Clock Name                                                Description

             emac_md_clk                                         Ethernet PHY management interface clock

             emac_gtx_clk                                        Ethernet transmit clock that is used by the PHY in
                                                                 GMII mode

             emac_rx_clk_in                                      Ethernet MAC reference clock from the PHY

             emac_tx_clk_in                                      Ethernet MAC uses this clock input for TX
                                                                 reference




 HPS Component Interfaces                                                                                    Altera Corporation

         Send Feedback
<!-- p.29-6 (pdf 3444) -->
                                                                                                                         cv_5v4
    29-6       Resets                                                                                                 2020.02.28

                              Clock Name                                                 Description

           emac_ptp_ref_clock                                     Ethernet timestamp precision time protocol (PTP)
                                                                  reference clock

           qspi_sclk_out                                          QSPI master clock output

           spim_sclk_out                                          SPI master serial clock output

           spis_sclk_in                                           SPI slave serial clock input

           i2c_clk                                                I2C outgoing clock (part of the SCL bidirectional
                                                                  pin signals)

           i2c_scl_in                                             I2C incoming clock (part of the SCL bidirectional
                                                                  pin signals)



      Resets
               This section describes the reset interfaces to the HPS component.
               Related Information
               Reset Manager on page 4-1
               For details about the HPS reset sequences, refer to the Functional Description of the Reset Manager in the
               Reset Manager chapter .

      HPS-to-FPGA Reset Interfaces
               The following interfaces allow the HPS to reset soft logic in the FPGA fabric:
               • h2f_reset—HPS-to-FPGA warm reset
               • h2f_cold_reset—HPS-to-FPGA cold reset
               • h2f_warm_reset_handshake—Warm reset request and acknowledge interface between HPS and
                 FPGA

      HPS External Reset Request
               The following interfaces allow soft logic in the FPGA fabric to request for different types of HPS resets:
               • f2h_cold_reset_req—FPGA-to-HPS cold reset request
               • f2h_warm_reset_req—FPGA-to-HPS warm reset request
               • f2h_dbg_reset_req—FPGA-to-HPS debug reset request




Altera Corporation                                                                                   HPS Component Interfaces

                                                                                                             Send Feedback
<!-- p.29-7 (pdf 3445) -->
cv_5v4
2020.02.28                                                                           Peripheral Reset Interfaces     29-7

      Peripheral Reset Interfaces
              The following are Ethernet reset interfaces, that can be used when the Ethernet is routed to the FPGA:
              • emac_tx_reset— Ethernet transmit clock reset output used to reset external PHY TX clock domain
                logic
              • emac_rx_reset— Ethernet receive clock reset output used to reset external PHY RX clock domain
                logic


      Debug and Trace Interfaces

      Trace Port Interface Unit
              The TPIU is a bridge between on-chip trace sources and a trace port.
              • h2f_tpiu
              • h2f_tpiu_clock_in
              • h2f_tpiu_clock

      FPGA System Trace Macrocell Events Interface
              The system trace macrocell (STM) hardware events allow logic in the FPGA to insert messages into the
              trace stream.
              • f2h_stm_hw_events

      FPGA Cross Trigger Interface
              The cross trigger interface (CTI) allows trigger sources and sinks to interface with the embedded cross
              trigger (ECT).
              • h2f_cti
              • h2f_cti_clock

      Debug APB Interface
              The debug Advanced Peripheral Bus (APB) interface allows debug components in the FPGA fabric to
              debug components on the CoreSight debug APB.
              •   h2f_debug_apb
              •   h2f_debug_apb_sideband
              •   h2f_debug_apb_reset
              •   h2f_debug_apb_clock



      Peripheral Signal Interfaces
      DMA Controller Interface
              The DMA controller interface allows soft IP in the FPGA fabric to communicate with the DMA controller
              in the HPS. You can configure up to eight separate interface channels.



 HPS Component Interfaces                                                                                  Altera Corporation

         Send Feedback
<!-- p.29-8 (pdf 3446) -->
                                                                                                                        cv_5v4
    29-8       Other Interfaces                                                                                      2020.02.28

               •     f2h_dma_req0—FPGA DMA controller peripheral request interface 0
               •     f2h_dma_req1—FPGA DMA controller peripheral request interface 1
               •     f2h_dma_req2—FPGA DMA controller peripheral request interface 2
               •     f2h_dma_req3—FPGA DMA controller peripheral request interface 3
               •     f2h_dma_req4—FPGA DMA controller peripheral request interface 4
               •     f2h_dma_req5—FPGA DMA controller peripheral request interface 5
               •     f2h_dma_req6—FPGA DMA controller peripheral request interface 6
               •     f2h_dma_req7—FPGA DMA controller peripheral request interface 7

               Each of the DMA peripheral request interface contains the following three signals:
               • f2h_dma_req—This signal is used to request burst transfer using the DMA
               • f2h_dma_single—This signal is used to request single word transfer using the DMA
               • f2h_dma_ack—This signal indicates the DMA acknowledgment upon requests from the FPGA
               Related Information
               DMA Controller on page 17-1
               For details about the DMA Controller, refer to DMA controller chapter.


      Other Interfaces
               Related Information
               Cortex-A9 MPCore on page 10-4
               For more information, refer to Cortex-A9 MPU Subsystem .

      MPU Standby and Event Interfaces
               MPU standby signals are notification signals to the FPGA fabric that the MPU is in standby. Event signals
               are used to wake up the Cortex-A9 processors from a wait for event (WFE) state. The following shows the
               signals in the interface:
               • h2f_mpu_events—MPU standby and event interface, including the following signals.
               • h2f_mpu_eventi—Sends an event from logic in the FPGA fabric to the MPU. This FPGA-to-HPS
                 signal is used to wake up a processor that is in a Wait For Event state. Asserting this signal has the same
                 effect as executing the SEV instruction in the Cortex-A9. This signal must be de-asserted until the
                 FPGA fabric is powered-up and configured.
               • h2f_mpu_evento—Sends an event from the MPU to logic in the FPGA fabric. This HPS-to-FPGA
                 signal is asserted when an SEV instruction is executed by one of the Cortex-A9processors.
               • h2f_mpu_standbywfe[1:0]—Indicates which Cortex-A9 processor is in the WFE state
               • h2f_mpu_standbywfi[1:0]—Indicates which Cortex-A9 processor is in the wait for interrupt (WFI)
                 state
               The MPU provides signals to indicate when it is in a standby state. These signals are available to custom
               hardware designs in the FPGA fabric.
               Related Information
               Cortex-A9 MPCore on page 10-4
               For more information, refer to Cortex-A9 MPU Subsystem .




Altera Corporation                                                                                  HPS Component Interfaces

                                                                                                            Send Feedback
<!-- p.29-9 (pdf 3447) -->
cv_5v4
2020.02.28                                                                            General Purpose Signals       29-9

      General Purpose Signals
              h2f_mpu_gp—General purpose interface


      FPGA-to-HPS Interrupts
              You can configure the HPS component to provide 64 general purpose FPGA-to-HPS interrupts, allowing
              soft IP in the FPGA fabric to trigger interrupts to the MPU’s generic interrupt controller (GIC). The
              interrupts are implemented through the following 32-bit interfaces:
              • f2h_irq0—FPGA-to-HPS interrupts 0 through 31
              • f2h_irq1—FPGA-to-HPS interrupts 32 through 63
              The FPGA-to-HPS interrupts are asynchronous on the FPGA interface. Inside the HPS, the interrupts are
              synchronized to the MPU’s internal peripheral clock (periphclk).
              Related Information
              HPS Component Interfaces on page 29-1
              There are various HPS peripherals to FPGA interrupt interfaces that you can configure. To learn the
              complete list of interfaces, refer to the Instantiating the HPS Component chapter.

      Boot from FPGA Interface
              You can enable the boot from FPGA interface to indicate the availability of preloader software in the
              FPGA memory. This interface is used to indicate the availability of a fallback preloader software in FPGA
              memory as well. The fallback preloader is used when there is no valid preloader image found in HPS flash
              memories.

      Input-only General Purpose Interface
              You can enable a general purpose interface that is connected to the general purpose I/O (GPIO) peripheral
              of the HPS. This is an input-only interface with 14-bit wide width. The interface share the same I/O pins
              with the HPS DDR SDRAM controller.




 HPS Component Interfaces                                                                                Altera Corporation

         Send Feedback
