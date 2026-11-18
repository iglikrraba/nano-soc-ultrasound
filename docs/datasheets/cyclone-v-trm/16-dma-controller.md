<!-- source: cv_5v4.pdf | pdf pages 1179-1188 | printed pages 17-1 to 17-10 | revision 5v4 (2020.02.28, Quartus Prime 20.1) -->
<!-- cite as: chapter file + printed page, never the PDF page -->

# 17. DMA Controller

<!-- no printed page (pdf 1179) -->
        2020.02.28
                                                                                                                          DMA Controller
                                                                                                                                                                         17
       cv_5v4                       Subscribe                 Send Feedback


                This chapter describes the direct memory access controller (DMAC) contained in the hard processor
                system (HPS). The DMAC transfers data between memory and peripherals and other memory locations in
                the system. The DMA controller is an instance of the Arm CoreLink DMA Controller (DMA-330).

                Related Information
                Arm Information Center
                For more information about Arm’s DMA-330 controller, refer to the CoreLink DMA Controller DMA-330
                Revision: r1p2 Technical Reference Manual on the Arm Infocenter website.


    Features of the DMA Controller
                The HPS provides one DMAC to handle the data transfer between memory-mapped peripherals and
                memories, off-loading this work from the microprocessor unit (MPU) subsystem.
                The DMAC supports multiple transfer types:
                • Memory-to-memory
                • Memory-to-peripheral
                • Peripheral-to-memory
                The DMAC supports up to:
                • Eight logical channels for different levels of service requirements
                • 31 peripheral handshake interfaces for peripheral hardware flow control
                The DMAC provides:
                • An instruction processing block that enables it to process program code that controls a DMA transfer
                • An Arm Advanced Microcontroller Bus Architecture (AMBA) Advanced eXtensible Interface (AXI)
                  master interface unit to fetch the program code from system memory into its instruction cache
                  Note: The AXI master interface also performs DMA data transfer. The DMA instruction execution
                         engine executes the program code from its instruction cache and schedules read or write AXI
                         instructions through the respective instruction queues.
                • A multi-FIFO (MFIFO) data buffer that stores data that it reads, or writes, during a DMA transfer
                • 11 interrupt outputs to enable efficient communication of events to the MPU subsystem
                     Note: The peripheral request interfaces support the connection of DMA-capable peripherals to enable
                           memory-to-peripheral and peripheral-to-memory transfers to occur, without intervention from
                           the processor.


     Intel Corporation. All rights reserved. Intel, the Intel logo, Altera, Arria, Cyclone, Enpirion, MAX, Nios, Quartus and Stratix words and logos are trademarks of
     Intel Corporation or its subsidiaries in the U.S. and/or other countries. Intel warrants performance of its FPGA and semiconductor products to current                 ISO
     specifications in accordance with Intel's standard warranty, but reserves the right to make changes to any products and services at any time without notice.        9001:2015
     Intel assumes no responsibility or liability arising out of the application or use of any information, product, or service described herein except as expressly     Registered
     agreed to in writing by Intel. Intel customers are advised to obtain the latest version of device specifications before relying on any published information
     and before placing orders for products or services.
     *Other names and brands may be claimed as the property of others.

www.altera.com
101 Innovation Drive, San Jose, CA 95134
<!-- p.17-2 (pdf 1180) -->
                                                                                                                           cv_5v4
    17-2         Features of the DMA Controller                                                                         2020.02.28

                 The DMAC supports the following interface protocols:
                 • Synopsys protocol
                   • Serial peripheral interface (SPI)
                   • Universal asynchronous receiver/transmitter (UART)
                   • Inter-integrated circuit (I2C)
                   • FPGA
                 • Arm protocol
                   • Quad SPI flash controller
                   • System trace macrocell (STM)
                 • Bosch CAN
                     • Two CAN controllers
                 Dual slave interfaces enable the operation of the DMA controller to be partitioned into the secure state
                 and non-secure state. The network interconnect must be configured to ensure that only secure transac‐
                 tions can access the secure interface. The slave interfaces can access status registers and also directly
                 execute instructions in the DMA controller.
                 The DMAC has the following features:
                 • A small instruction set that provides a flexible method of specifying the DMA operations. This
                   architecture provides greater flexibility than the fixed capabilities of a Linked-List Item (LLI) based
                   DMA controller.
                 • Supports multiple transfer types:
                     • Memory-to-memory
                     • Memory-to-peripheral
                     • Peripheral-to-memory
                     • Scatter-gather
                 •   Supports up to eight DMA channels.
                 •   Supports up to eight outstanding AXI read and eight outstanding AXI write transactions.
                 •   Enables software to schedule up to 16 outstanding read and (16) outstanding write instructions.
                 •   Supports 11 interrupt lines into the MPU subsystem(55):
                   • One for DMA thread abort
                   • Eight for events
                   • Two for MFIFO buffer ECC
                 • Single and double bit ECC support
                 • Supports 31 peripheral request interfaces:
                     •   Four for FPGA
                     •   Four shared for FPGA or Controller area network (CAN)
                     •   Four for I2C
                     •   Four for I2C (EMAC)
                     •   Eight for SPI
                     •   Two for quad SPI
                     •   One for System Trace Macrocell (STM)
                     •   Four for UART



       (55)
              For a description of these interrupts, refer to the "Using Events and Interrupts" chapter.


Altera Corporation                                                                                              DMA Controller

                                                                                                               Send Feedback
<!-- p.17-3 (pdf 1181) -->
cv_5v4
2020.02.28                                                                                                      DMA Controller Block Diagram and System Integration                 17-3

                   Related Information
                   Using Events and Interrupts


      DMA Controller Block Diagram and System Integration
                   The following figure shows a block diagram of the DMAC and how it integrates into the rest of the HPS
                   system.
      Figure 17-1: DMA Controller Connectivity

                                    DMA Controller
                                                 MFIFO
                                    AXI-64 Master Interface




                                                512 x 64                                                                                     MPU Subsystem
                                                                                                                         Interrupt           Generic Interrupt
                                                                                                                          Control              Controller
                                                              Write Instruction Queue
                                                                                                                                             Synopsys Adapter
                                                              Read Instruction Queue                                                                             UART, SPI, I2C, FPGA
             Level 3 Interconnect




                                                                                                                                                and Clock
                                                                                                                                                Crossing         Peripheral Interfaces

                                                                                                                                              Bosch Adapter
                                                              Instruction Cache          Instruction Execution Engine   Peripheral Request     and Clock         CAN Peripheral Interface
                                                                                                                          Interface [30:0]      Crossing

                                                                                                                                                   Clock         STM and Quad SPI
                                                                                                                                                  Crossing       Peripheral Interfaces
                                                                                          CSRs
                                                                                                                           Reset                  System
                                                                                                                        Initialization            Manager
                                                                          Secure                      Non-Secure         Interface
                                                                       Slave Interface               Slave Interface

                                                                                     Level 4 Main Bus




                   The l4_main_clk clock drives the DMA controller, controller logic, and all the interfaces. The DMA
                   controller accesses the level 3 (L3) main switch with its 64-bit AXI master interface.
                   The DMA controller provides the following slave interfaces:
                   • Non-secure slave interface
                   • Secure slave interface
                   You can use these slave interfaces to access the registers that control the functionality of the DMA
                   controller. Since the DMA controller supports some peripherals that do not comply with the Arm DMA
                   peripheral interface protocol, some adapters are developed to allow these peripherals to work with the
                   DMAC.


      Functional Description of the DMA Controller
                   This section describes the major interfaces and components of the DMAC and its operation.
                   The DMAC contains an instruction processing block that processes program code to control a DMA
                   transfer. The program code is stored in a region of system memory that the DMAC accesses using its AXI
                   master interface. The DMAC stores instructions temporarily in an internal cache.


 DMA Controller                                                                                                                                                      Altera Corporation

         Send Feedback
<!-- p.17-4 (pdf 1182) -->
                                                                                                                        cv_5v4
    17-4       Peripheral Request Interface                                                                          2020.02.28

               The DMAC has eight DMA channels. Each channel supports a single concurrent thread of DMA
               operation. In addition, a single DMA manager thread exists, and you can use it to initialize the DMA
               channel threads.
               The DMAC executes one instruction per clock cycle. To ensure that it regularly executes each active
               thread, the DMAC alternates by processing the DMA manager thread and then a DMA channel thread. It
               performs a round-robin process when selecting the next active DMA channel thread to execute.
               The DMAC uses variable-length instructions that consist of one to six bytes. It provides a separate
               program counter (PC) register for each DMA channel.
               The DMAC includes a 16-line instruction cache to improve the instruction fetch performance. Each
               instruction cache line contains eight, four-byte words for a total cache line size of 32 bytes. The DMAC
               instruction cache size is therefore 16 lines times 32 bytes per line which equals 512 bytes. When a thread
               requests an instruction from an address, the cache performs a lookup. If a cache hit occurs, then the cache
               immediately provides the instruction. Otherwise, the thread is stalled while the DMAC performs a cache
               line fill through the AXI master interface. If an instruction spans the end of a cache line, the DMAC
               performs multiple cache accesses to fetch the instruction.
               Note: When a cache line fill is in progress, the DMAC enables other threads to access the cache. But if
                     another cache miss occurs, the pipeline stalls until the first line fill is complete.
               When a DMA channel thread executes a load or store instruction, the DMAC adds the instruction to the
               relevant read or write queue. The DMAC uses these queues as an instruction storage buffer prior to it
               issuing the instructions on the AXI. The DMAC also contains an MFIFO data buffer in which it stores data
               that it reads or writes during a DMA transfer.
               The DMAC provides multiple interrupt outputs to enable efficient communication of events to the system
               CPUs. The peripheral request interfaces support the connection of DMA-capable peripherals to enable
               memory-to-peripheral and peripheral-to-memory DMA transfers to occur without intervention from the
               microprocessor.
               Dual slave interfaces enable the operation of the DMAC to be partitioned into the secure state and
               non-secure states. You can access status registers and also directly execute instructions in the DMAC with
               the slave interfaces.

      Peripheral Request Interface
               The following figure shows that the peripheral request interface consists of a peripheral request bus and a
               DMAC acknowledge bus that use the prefixes:
               • dr—The peripheral request bus
               • da—The DMAC acknowledge bus




Altera Corporation                                                                                            DMA Controller

                                                                                                            Send Feedback
<!-- p.17-5 (pdf 1183) -->
cv_5v4
2020.02.28                                                                Peripheral Request Interface Mapping      17-5

      Figure 17-2: Request and Acknowledge Buses on the Peripheral Request Interface


                                                     drvalid
                                                     drtype[1:0]
                                                     drlast
                                                     drready     Peripheral
                                    Peripheral                    Request         DMAC
                                                     davalid      Interface
                                                     datype[1:0]
                                                     daready


              Both buses use the valid and ready handshake that the AXI protocol describes.
              The peripheral uses drtype[1:0] to either:
              • Request a single transfer
              • Request a burst transfer
              • Acknowledge a flush request
              The peripheral uses drlast to notify the DMAC that the request on drtype[1:0] is the last request of the
              DMA transfer sequence. drlast is transferred at the same time as drtype[1:0].
              The DMAC can indicate the following using datype[1:0]:
              • When it completes the requested single transfer
              • When it completes the requested burst transfer
              • When it issues a flush request
              Note: If you configure the DMAC to provide more than one peripheral request interface, each interface is
                    assigned a unique identifier, _<x> where <x> represents the number of the interface.
              For the Synopsys protocol, the following signals are used in the handshaking protocol:
              •   dma_tx_req_n
              •   dma_rx_req_n
              •   dma_tx_ack_n
              •   dma_rx_ack_n
              •   dma_tx_single_n
              •   dma_rx_single_n

      Peripheral Request Interface Mapping
              You can assign a peripheral request interface to any of the DMA channels. When a DMA channel thread
              executes DMAWFP, the value programmed in the peripheral [4:0] field specifies the peripheral associated
              with that DMA channel.
              The DMAC supports 32 peripheral request handshakes. Each request handshake can receive up to four
              outstanding requests, and is assigned a specific peripheral device ID. The following table lists the
              peripheral device ID assignments.




 DMA Controller                                                                                           Altera Corporation

         Send Feedback
<!-- p.17-6 (pdf 1184) -->
                                                                                                               cv_5v4
    17-6       Peripheral Request Interface Mapping                                                         2020.02.28

      Table 17-1: Peripheral Request Interface Mapping

                      Peripheral                Request Interface                       Protocol
                                                      ID

           FPGA 0                                      0            Synopsys

           FPGA 1                                      1            Synopsys

           FPGA 2                                      2            Synopsys

           FPGA 3                                      3            Synopsys

           FPGA 4 /CAN 0 interface 1                   4            Synopsys (FPGA) / Bosch (CAN)

           FPGA 5 /CAN 0 interface 2                   5            Synopsys (FPGA) / Bosch (CAN)

           FPGA 6 /CAN 1 interface 1                   6            Synopsys (FPGA) / Bosch (CAN)

           FPGA 7 /CAN 1 interface 2                   7            Synopsys (FPGA) / Bosch (CAN)

           I2C 0 Tx                                    8            Synopsys

           I2C 0 Rx                                    9            Synopsys

           I2C 1 Tx                                    10           Synopsys

           I2C 1 Rx                                    11           Synopsys

           I2C 2 Tx (EMAC)                             12           Synopsys

           I2C 2 Rx (EMAC)                             13           Synopsys

           I2C 3 Tx (EMAC)                             14           Synopsys

           I2C 3 Rx (EMAC)                             15           Synopsys

           SPI Master 0 Tx                             16           Synopsys

           SPI Master 0 Rx                             17           Synopsys

           SPI Slave 0 Tx                              18           Synopsys

           SPI Slave 0 Rx                              19           Synopsys

           SPI Master 1 Tx                             20           Synopsys

           SPI Master 1 Rx                             21           Synopsys

           SPI Slave 1 Tx                              22           Synopsys



Altera Corporation                                                                                   DMA Controller

                                                                                                    Send Feedback
<!-- p.17-7 (pdf 1185) -->
cv_5v4
2020.02.28                                                     DMA Controller Address Map and Register Definitions      17-7


                        Peripheral             Request Interface                           Protocol
                                                     ID

             SPI Slave 1 Rx                           23           Synopsys

             Quad SPI Flash Tx                        24           Arm

             Quad SPI Flash Rx                        25           Arm

             STM                                      26           Arm

             Reserved                                 27           N/A

             UART 0 Tx                                28           Synopsys

             UART 0 Rx                                29           Synopsys

             UART 1 Tx                                30           Synopsys

             UART 1 Rx                                31           Synopsys


                 Note: Request interface numbers 4 through 7 are multiplexed between the CAN controllers and soft logic
                       implemented in the FPGA fabric. The switching between the CAN controller and FPGA interfaces
                       is controlled by the system manager.


      DMA Controller Address Map and Register Definitions
                 The following DMAC register map spans a 4 KB region, consists of the following sections.




 DMA Controller                                                                                               Altera Corporation

         Send Feedback
<!-- p.17-8 (pdf 1186) -->
                                                                                                    cv_5v4
    17-8       DMA Controller Address Map and Register Definitions                               2020.02.28

      Figure 17-3: DMAC Summary Register Map

                                                                                 0xFFC
                                                        Component ID             0xFE0




                                                         Configuration           0xE80
                                                                                 0xE00


                                                            Debug                0xD0C
                                                                                 0xD00



                                                                                 0x4FC
                                                   AXI and Loop Counter Status
                                                                                 0x400




                                                   DMA Channel Thread Status     0x13C
                                                                                 0x100

                                                                                 0x05C
                                                           Control
                                                                                 0x000




Altera Corporation                                                                        DMA Controller

                                                                                         Send Feedback
<!-- p.17-9 (pdf 1187) -->
cv_5v4
2020.02.28                                                                     Address Map and Register Definitions      17-9

                • Control registers— allow you to control the DMAC.
                • DMA channel thread status registers—provide the status of the DMA channel threads.
                • AXI and loop counter status registers—provide the AXI transfer status and the loop counter status for
                  each DMA channel thread.
                • Debug registers—enable the following functionality:
                  • Allow you to send instructions to a thread when debugging the program code.
                  • Allow system firmware to send instructions to the DMA manager thread.
                • Configuration registers—enable system firmware to identify the configuration of the DMAC and
                  control the behavior of the watchdog.
                • Component ID registers— enable system firmware to identify peripherals. Do not attempt to access
                  reserved or unused address locations. Attempting to access these locations can result in an unpredict‐
                  able behavior.

      Address Map and Register Definitions
                The address map and register definitions for the DMA Controller consist of the following regions:
                • Nonsecure DMA Module Address Space
                • Secure DMA Module Address Space

                Secure DMA Module Address Map on page 17-9
                This address space is allocated for secure DMA accesses. For detailed information about the use of this
                address space, click here to access the Arm documentation for the DMA-330.

                Related Information
                Introduction to the Hard Processor System on page 2-1
                The base addresses of all modules are also listed in the Introduction to the Hard Processor chapter.

      Secure DMA Module Address Map
                This address space is allocated for secure DMA accesses. For detailed information about the use of this
                address space, click here to access the Arm documentation for the DMA-330.

      Table 17-2: Secure DMA Module Address Range
                Module Instance                             Start Address                              End Address
             secure_dma                   0xFFE01000                                         0xFFE01FFF


      Table 17-3: Secure DMA Register Space
             Register Group              Description                     Start Address                     End Address
             Control              This address space is      0xFFE01000                              0xFFE0105F
                                  allocated for DMA
                                  control registers.
             Reserved             This address space is      0xFFE01060                              0xFFE010FF
                                  reserved.




 DMA Controller                                                                                                Altera Corporation

         Send Feedback
<!-- p.17-10 (pdf 1188) -->
                                                                                                      cv_5v4
    17-10      Secure DMA Module Address Map                                                       2020.02.28

            Register Group            Description                  Start Address       End Address
            DMA Channel         This address space is     0xFFE01100               0xFFE0113F
            Thread Status       allocated for the
                                registers that provide
                                the status of the DMA
                                channel threads.
            Reserved            This address space is     0xFFE01140               0xFFE013FF
                                reserved.
            AXI and Loop        This address space is   0xFFE01400                 0xFFE014F0
            Counter Status      allocated for the
                                registers that provide
                                the AXI transfer status
                                and loop counter status
                                for each DMA channel
                                thread.
            Reserved            This address space is     0xFFE014F4               0xFFE01CFF
                                reserved.
            Debug               This address space is     0xFFE01D00               0xFFE01D0F
                                allocated for the debug
                                registers.
            Reserved            This address space is     0xFFE01D10               0xFFE01DFF
                                reserved.
            Configuration       This address space       0xFFE01E00                0xFFE01E80
                                holds registers that can
                                be read for
                                configuration data and
                                control watchdog
                                behavior.
            Reserved            This address space is     0xFFE01E84               0xFFE01FDF
                                reserved.
            Component ID        This address space        0xFFE01FE0               0xFFE01FFF
                                holds peripheral ID
                                information.




Altera Corporation                                                                          DMA Controller

                                                                                          Send Feedback
