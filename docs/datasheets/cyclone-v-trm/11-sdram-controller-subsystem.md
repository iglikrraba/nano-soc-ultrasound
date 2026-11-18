<!-- source: cv_5v4.pdf | pdf pages 770-846 | printed pages 12-1 to 12-77 | revision 5v4 (2020.02.28, Quartus Prime 20.1) -->
<!-- cite as: chapter file + printed page, never the PDF page -->

# 12. SDRAM Controller Subsystem

<!-- no printed page (pdf 770) -->
        2020.02.28
                                                                                   SDRAM Controller Subsystem
                                                                                                                                                                         12
       cv_5v4                       Subscribe                 Send Feedback


                The hard processor system (HPS) SDRAM controller subsystem provides efficient access to external
                SDRAM for the Arm Cortex-A9 microprocessor unit (MPU) subsystem, the level 3 (L3) interconnect, and
                the FPGA fabric.
                The SDRAM controller provides an interface between the FPGA fabric and HPS. The interface accepts
                Advanced Microcontroller Bus Architecture (AMBA) Advanced eXtensible Interface (AXI) and Avalon®
                Memory-Mapped (Avalon-MM) transactions, converts those commands to the correct commands for the
                SDRAM, and manages the details of the SDRAM access.


    Features of the SDRAM Controller Subsystem
                The SDRAM controller subsystem offers programming flexibility, port and bus configurability, error
                correction, and power management.
                • Support for double data rate 2 (DDR2), DDR3, and low-power DDR2 (LPDDR2) SDRAM
                • Flexible row and column addressing with the ability to support up to 4 Gb of memory per chip select
                • Optional 8-bit integrated error correction code (ECC) for 16- and 32-bit data widths(25)
                • User-configurable memory width of 8, 16, 16+ECC, 32, 32+ECC
                • User-configurable timing parameters
                • Two chip selects (DDR2 and DDR3)
                • Command reordering (look-ahead bank management)
                • Data reordering (out of order transactions)
                • User-controllable bank policy on a per port basis for either closed page or conditional open page
                  accesses
                • User-configurable priority support with both absolute and weighted round-robin scheduling
                • Flexible FPGA fabric interface with up to 6 ports that can be combined for a data width up to 256 bits
                  using Avalon-MM and AXI interfaces
                • Power management supporting self refresh, partial array self refresh (PASR), power down, and
                  LPDDR2 deep power down




      (25)
             The level of ECC support is package dependent.

     Intel Corporation. All rights reserved. Intel, the Intel logo, Altera, Arria, Cyclone, Enpirion, MAX, Nios, Quartus and Stratix words and logos are trademarks of
     Intel Corporation or its subsidiaries in the U.S. and/or other countries. Intel warrants performance of its FPGA and semiconductor products to current                 ISO
     specifications in accordance with Intel's standard warranty, but reserves the right to make changes to any products and services at any time without notice.        9001:2015
     Intel assumes no responsibility or liability arising out of the application or use of any information, product, or service described herein except as expressly     Registered
     agreed to in writing by Intel. Intel customers are advised to obtain the latest version of device specifications before relying on any published information
     and before placing orders for products or services.
     *Other names and brands may be claimed as the property of others.

www.altera.com
101 Innovation Drive, San Jose, CA 95134
<!-- p.12-2 (pdf 771) -->
                                                                                                                                   cv_5v4
    12-2       SDRAM Controller Subsystem Block Diagram                                                                         2020.02.28



      SDRAM Controller Subsystem Block Diagram
               The SDRAM controller subsystem connects to the MPU subsystem, the L3 interconnect, and the FPGA
               fabric. The memory interface consists of the SDRAM controller, the physical layer (PHY), control and
               status registers (CSRs), and their associated interfaces.
      Figure 12-1: SDRAM Controller Subsystem High-Level Block Diagram


                                                              SDRAM Controller Subsystem

                                                     SDRAM Controller
                  MPU           64-Bit AXI
                Subsystem
                                                                                           Altera
                                32-Bit AXI                                                  PHY
                                                                                         Interface               HPS
                    L3                                                                               DDR                      External
                                                 Multi-Port          Single-Port                                 I/O
               Interconnect                                                                          PHY                      Memory
                                                 Front End            Controller                                 Pins

                               FPGA-to-HPS
                              SDRAM Interface
                               32- to 256-Bit
                                   AXI or
                     FPGA       Avalon-MM
                     Fabric                                     Control & Status Registers


                                                                  Register Slave Interface


                                                               L4 Peripheral Bus (l4_sp_clk)


           SDRAM Controller
               The SDRAM controller provides high performance data access and run-time programmability. The
               controller reorders data to reduce row conflicts and bus turn-around time by grouping read and write
               transactions together, allowing for efficient traffic patterns and reduced latency.
               The SDRAM controller consists of a multiport front end (MPFE) and a single-port controller. The MPFE
               provides multiple independent interfaces to the single-port controller. The single-port controller
               communicates with and manages each external memory device.
               The MPFE FPGA-to-HPS SDRAM interface port has an asynchronous FIFO buffer followed by a synchro‐
               nous FIFO buffer. Both the asynchronous and synchronous FIFO buffers have a read and write data FIFO
               depth of 8, and a command FIFO depth of 4. The MPU subsystem 64-bit AXI port and L3 interconnect
               32-bit AXI port have asynchronous FIFO buffers with read and write data FIFO depth of 8, and command
               FIFO depth of 4.




Altera Corporation                                                                                         SDRAM Controller Subsystem

                                                                                                                        Send Feedback
<!-- p.12-3 (pdf 772) -->
cv_5v4
2020.02.28                                                                         SDRAM Controller Memory Options      12-3

               DDR PHY
                   The DDR PHY provides a physical layer interface for read and write memory operations between the
                   memory controller and memory devices. The DDR PHY has dataflow components, control components,
                   and calibration logic that handle the calibration for the SDRAM interface timing.
                   Related Information
                   Memory Controller Architecture on page 12-6


      SDRAM Controller Memory Options
                   Bank selects, and row and column address lines can be configured to work with SDRAMs of various
                   technology and density combinations.

      Table 12-1: SDRAM Controller Interface Memory Options

       Memory Type             Mbits        Column        Bank Select   Row Address        Page Size           MBytes
                                           Address Bit     Bit Width     Bit Width
                (26)
                                             Width

                               256             10              2              13         1024                    32

                               512             10              2              14         1024                    64

               DDR2        1024 (1 Gb)         10              3              14         1024                    128

                           2048 (2 Gb)         10              3              15         1024                    256

                           4096 (4 Gb)         10              3              16         1024                    512

                               512             10              3              13         1024                    64

                           1024 (1 Gb)         10              3              14         1024                    128
               DDR3
                           2048 (2 Gb)         10              3              15         1024                    256

                           4096 (4 Gb)         10              3              16         1024                    512




        (26)
               For all memory types shown in this table, the DQ width is 8.

 SDRAM Controller Subsystem                                                                                   Altera Corporation

          Send Feedback
<!-- p.12-4 (pdf 773) -->
                                                                                                                        cv_5v4
    12-4         SDRAM Controller Subsystem Interfaces                                                               2020.02.28

       Memory Type           Mbits             Column       Bank Select   Row Address    Page Size          MBytes
                                              Address Bit    Bit Width     Bit Width
              (26)
                                                Width

                               64                 9             2             12        512                    8

                              128                 10            2             12        1024                  16

                              256                 10            2             13        1024                  32

                              512                 11            2             13        2048                  64

                         1024 (1 Gb) -            11            2             14        2048                  128
                            S2(27)

           LPDDR2        1024 (1 Gb) -            11            3             13        2048                  128
                            S4 (28)

                              2048                11            2             15        2048                  256
                         (2 Gb) - S2   (27)


                              2048                11            3             14        2048                  256
                         (2 Gb) -S4    (28)


                              4096                12            3             14        4096                  512
                             (4 Gb)




      SDRAM Controller Subsystem Interfaces
      MPU Subsystem Interface
                 The SDRAM controller connects to the MPU subsystem with a dedicated 64-bit AXI interface, operating
                 on the mpu_l2_ram_clk clock domain.

      L3 Interconnect Interface
                 The SDRAM controller interfaces to the L3 interconnect with a dedicated 32-bit AXI interface, operating
                 on the l3_main_clk clock domain.
                 Related Information
                 System Interconnect on page 8-1


       (26)
            For all memory types shown in this table, the DQ width is 8.
       (27)
            S2 signifies a 2n prefetch size
       (28)
            S4 signifies a 4n prefetch size


Altera Corporation                                                                               SDRAM Controller Subsystem

                                                                                                           Send Feedback
<!-- p.12-5 (pdf 774) -->
cv_5v4
2020.02.28                                                                                          CSR Interface      12-5

      CSR Interface
                 The CSR interface connects to the level 4 (L4) bus and operates on the l4_sp_clk clock domain. The MPU
                 subsystem uses the CSR interface to configure the controller and PHY, for example setting the memory
                 timing parameter values or placing the memory in a low power state. The CSR interface also provides
                 access to the status registers in the controller and PHY.

      FPGA-to-HPS SDRAM Interface
                 The FPGA-to-HPS SDRAM interface provides masters implemented in the FPGA fabric access to the
                 SDRAM controller subsystem in the HPS. The interface has three port types that are used to construct the
                 following AXI or Avalon-MM interfaces:
                 • Command ports—issue read and write commands, and for receive write acknowledge responses
                 • 64-bit read data ports—receive data returned from a memory read
                 • 64-bit write data ports—transmit write data
                 The FPGA-to-HPS SDRAM interface supports six command ports, allowing up to six Avalon-MM
                 interfaces or three AXI interfaces. Each command port can be used to implement either a read or write
                 command port for AXI, or be used as part of an Avalon-MM interface. The AXI and Avalon-MM
                 interfaces can be configured to support 32-, 64-, 128-, and 256-bit data.

      Table 12-2: FPGA-to-HPS SDRAM Controller Port Types

                                 Port Type                                       Available Number of Ports

             Command                                                                            6

             64-bit read data                                                                   4

             64-bit write data                                                                  4


                 The FPGA-to-HPS SDRAM controller interface can be configured with the following characteristics:
                 • Avalon-MM interfaces and AXI interfaces can be mixed and matched as required by the fabric logic,
                   within the bounds of the number of ports provided to the fabric.
                 • Because the AXI protocol allows simultaneous read and write commands to be issued, two SDRAM
                   control ports are required to form an AXI interface.
                 • Because the data ports are natively 64-bit, they must be combined if wider data paths are required for
                   the interface.
                 • Each Avalon-MM or AXI interface of the FPGA-to-HPS SDRAM interface operates on an independent
                   clock domain.
                 • The FPGA-to-HPS SDRAM interfaces are configured during FPGA configuration.
                 The following table shows the number of ports needed to configure different bus protocols, based on type
                 and data width.

      Table 12-3: FPGA-to-HPS SDRAM Port Utilization

                       Bus Protocol                  Command Ports            Read Data Ports           Write Data Ports

             32- or 64-bit AXI                               2                       1                          1

 SDRAM Controller Subsystem                                                                                  Altera Corporation

         Send Feedback
<!-- p.12-6 (pdf 775) -->
                                                                                                                      cv_5v4
    12-6       Memory Controller Architecture                                                                      2020.02.28

                     Bus Protocol                  Command Ports            Read Data Ports         Write Data Ports

           128-bit AXI                                    2                        2                       2

           256-bit AXI                                    2                        4                       4

           32- or 64-bit Avalon-MM                        1                        1                       1

           128-bit Avalon-MM                              1                        2                       2

           256-bit Avalon-MM                              1                        4                       4

           32- or 64-bit Avalon-MM
                                                          1                        0                       1
           write-only

           128-bit Avalon-MM write-only                   1                        0                       2

           256-bit Avalon-MM write-only                   1                        0                       4

           32- or 64-bit Avalon-MM read-only              1                        1                       0

           128-bit Avalon-MM read-only                    1                        2                       0

           256-bit Avalon-MM read-only                    1                        4                       0




      Memory Controller Architecture
               The SDRAM controller consists of an MPFE, a single-port controller, and an interface to the CSRs.




Altera Corporation                                                                            SDRAM Controller Subsystem

                                                                                                         Send Feedback
<!-- p.12-7 (pdf 776) -->
cv_5v4
2020.02.28                                                                                                                       Multi-Port Front End               12-7

      Figure 12-2: SDRAM Controller Block Diagram


                                                                                       SDRAM Controller

                                             Multi-Port Front End                                                    Single-Port Controller
                                Read Data

                                        6
                                      Data                      Reorder
                                      FIFO                      Buffer
                                     Buffers
                                                                                                                                     ECC
                                                                                                                                  Generation
                                Write Data                                                                                             &
                                                                                                                                   Checking
                                         6                          FIFO                                Write Data
                                       Data                         POP
                                       FIFO                                                                Buffer
             FPGA                                                   Logic
                                      Buffers                                                                                                                    Altera
             Fabric                                                                                                                                               PHY
                                                                                                                                                               Interface
                                Command
                                           6 Write
                                          WR Acknowledge                                                                        Rank Timer
                                    Acknowledge Queues



                                        10
                                                                                                                        Timer
                                   Command                                                         Command
                                                                Scheduler                                                Bank                  Arbiter
                                      FIFO                                                         Generator
                                     Buffers                                                                             Pool




                                                                            Control & Status Register Interface




      Multi-Port Front End
                      The Multi-Port Front End (MPFE) is responsible for scheduling pending transactions from the configured
                      interfaces and sending the scheduled memory transactions to the single-port controller. The MPFE
                      handles all functions related to individual ports.
                      The MPFE consists of three primary sub-blocks.

              Command Block
                      The command block accepts read and write transactions from the FPGA fabric and the HPS. When the
                      command FIFO buffer is full, the command block applies backpressure by deasserting the ready signal.
                      For each pending transaction, the command block calculates the next SDRAM burst needed to progress
                      on that transaction. The command block schedules pending SDRAM burst commands based on the
                      user-supplied configuration, available write data, and unallocated read data space.

 SDRAM Controller Subsystem                                                                                                                              Altera Corporation

         Send Feedback
<!-- p.12-8 (pdf 777) -->
                                                                                                                          cv_5v4
    12-8       Single-Port Controller                                                                                  2020.02.28

           Write Data Block
               The write data block transmits data to the single-port controller. The write data block maintains write data
               FIFO buffers and clock boundary crossing for the write data. The write data block informs the command
               block of the amount of pending write data for each transaction so that the command block can calculate
               eligibility for the next SDRAM write burst.

           Read Data Block
               The read data block receives data from the single-port controller. Depending on the port state, the read
               data block either buffers the data in its internal buffer or passes the data straight to the clock boundary
               crossing FIFO buffer. The read data block reorders out-of-order data for Avalon-MM ports.
               In order to prevent the read FIFO buffer from overflowing, the read data block informs the command
               block of the available buffer area so the command block can pace read transaction dispatch.

      Single-Port Controller
               The single-port logic is responsible for following actions:
               •     Queuing the pending SDRAM bursts
               •     Choosing the most efficient burst to send next
               •     Keeping the SDRAM pipeline full
               •     Ensuring all SDRAM timing parameters are met
               Transactions passed to the single-port logic for a single page in SDRAM are guaranteed to be executed in
               order, but transactions can be reordered between pages. Each SDRAM burst read or write is converted to
               the appropriate Altera PHY interface (AFI) command to open a bank on the correct row for the transac‐
               tion (if required), execute the read or write command, and precharge the bank (if required).
               The single-port logic implements command reordering (looking ahead at the command sequence to see
               which banks can be put into the correct state to allow a read or write command to be executed) and data
               reordering (allowing data transactions to be dispatched even if the data transactions are executed in an
               order different than they were received from the multi-port logic).
               The single-port controller consists of eight sub-modules.

      Command Generator
               The command generator accepts commands from the MPFE and from the internal ECC logic, and
               provides those commands to the timer bank pool.
               Related Information
               Memory Controller Architecture on page 12-6
               For more information, refer to the SDRAM Controller Block diagram.

      Timer Bank Pool
               The timer bank pool is a parallel queue that operates with the arbiter to enable data reordering. The timer
               bank pool tracks incoming requests, ensures that all timing requirements are met, and, on receiving write-
               data-ready notifications from the write data buffer, passes the requests to the arbiter
               Related Information
               Memory Controller Architecture on page 12-6
               For more information, refer to the SDRAM Controller Block diagram.




Altera Corporation                                                                                 SDRAM Controller Subsystem

                                                                                                              Send Feedback
<!-- p.12-9 (pdf 778) -->
cv_5v4
2020.02.28                                                                                             Arbiter      12-9

      Arbiter
              The arbiter determines the order in which requests are passed to the memory device. When the arbiter
              receives a single request, that request is passed immediately. When multiple requests are received, the
              arbiter uses arbitration rules to determine the order to pass requests to the memory device.
              Related Information
              Memory Controller Architecture on page 12-6
              For more information, refer to the SDRAM Controller Block diagram.

      Rank Timer
              The rank timer performs the following functions:
              •   Maintains rank-specific timing information
              •   Ensures that only four activates occur within a specified timing window
              •   Manages the read-to-write and write-to-read bus turnaround time
              •   Manages the time-to-activate delay between different banks
              Related Information
              Memory Controller Architecture on page 12-6
              For more information, refer to the SDRAM Controller Block diagram.

      Write Data Buffer
              The write data buffer receives write data from the MPFE and passes the data to the PHY, on approval of
              the write request.
              Related Information
              Memory Controller Architecture on page 12-6
              For more information, refer to the SDRAM Controller Block diagram.

      ECC Block
              The ECC block consists of an encoder and a decoder-corrector, which can detect and correct single-bit
              errors, and detect double-bit errors. The ECC block can correct single- bit errors and detect double-bit
              errors resulting from noise or other impairments during data transmission.
              Note: The level of ECC support is package dependent.
              Related Information
              • Memory Controller Architecture on page 12-6
                For more information, refer to the SDRAM Controller Block diagram.
              • External Memory Interfaces in Cyclone V Devices

      AFI Interface
              The AFI interface provides communication between the controller and the PHY.
              Related Information
              Memory Controller Architecture on page 12-6
              For more information, refer to the SDRAM Controller Block diagram.



 SDRAM Controller Subsystem                                                                               Altera Corporation

         Send Feedback
<!-- p.12-10 (pdf 779) -->
                                                                                                                        cv_5v4
    12-10      CSR Interface                                                                                         2020.02.28

      CSR Interface
               The CSR interface is accessible from the L4 bus. The interface allows code in the HPS MPU or soft IP cores
               in the FPGA fabric to configure and monitor the SDRAM controller.
               Related Information
               Memory Controller Architecture on page 12-6
               For more information, refer to the SDRAM Controller Block diagram.


      Functional Description of the SDRAM Controller Subsystem
      MPFE Operation Ordering
               Operation ordering is defined and enforced within a port, but not between ports. All transactions received
               on a single port for overlapping addresses execute in order. Requests arriving at different ports have no
               guaranteed order of service, except when a first transaction has completed before the second arrives.
               Avalon-MM does not support write acknowledgement. When a port is configured to support Avalon-MM,
               you should read from the location that was previously written to ensure that the write operation has
               completed. When a port is configured to support AXI, the master accessing the port can safely issue a read
               operation to the same address as a write operation as soon as the write has been acknowledged. To keep
               write latency low, writes are acknowledged as soon as the transaction order is guaranteed—meaning that
               any operations received on any port to the same address as the write operation are executed after the write
               operation.
               To reduce read latency, the single-port logic can return read data out of order to the multi-port logic. The
               returned data is rearranged to its initial order on a per port basis by the multi-port logic and no traffic
               reordering occurs between individual ports.

            Read Data Handling
               The MPFE contains a read buffer shared by all ports. If a port is capable of receiving returned data then the
               read buffer is bypassed. If the size of a read transaction is smaller than twice the memory interface width,
               the buffer RAM cannot be bypassed. The lowest memory latency occurs when the port is ready to receive
               data and the full width of the interface is utilized.

      MPFE Multi-Port Arbitration
               The HPS SDRAM controller multi-port front end (MPFE) contains a programmable arbiter. The arbiter
               decides which MPFE port gains access to the single-port memory controller.
               The SDRAM transaction size that is arbitrated is a burst of two beats. This burst size ensures that the
               arbiter does not favor one port over another when the incoming transaction size is a large burst.
               The arbiter makes decisions based on two criteria: priority and weight. The priority is an absolute arbitra‐
               tion priority where the higher priority ports always win arbitration over the lower priority ports. Because
               multiple ports can be set to the same priority, the weight value refines the port choice by implementing a
               round-robin arbitration among ports set to the same priority. This programmable weight allows you to
               assign a higher arbitration value to a port in comparison to others such that the highest weighted port
               receives more transaction bandwidth than the lower weighted ports of the same priority.
               Before arbitration is performed, the MPFE buffers are checked for any incoming transactions. The priority
               of each port that has buffered transactions is compared and the highest priority wins. If multiple ports are
               of the same highest priority value, the port weight is applied to determine which port wins. Because the
               arbiter only allows SDRAM-sized bursts into the single-port memory controller, large transactions may


Altera Corporation                                                                                SDRAM Controller Subsystem

                                                                                                             Send Feedback
<!-- p.12-11 (pdf 780) -->
cv_5v4
2020.02.28                                                                                 MPFE Multi-Port Arbitration     12-11

                need to be serviced multiple times before the read or write command is fully accepted to the single-port
                memory controller. The MPFE supports dynamic tuning of the priority and weight settings for each port,
                with changes committed into the SDRAM controller at fixed intervals of time.
                Arbitration settings are applied to each port of the MPFE. The memory controller supports a mix of
                Avalon-MM and AXI protocols. As defined in the "Port Mappings" section, the Avalon-MM ports
                consume a single command port while the AXI ports consume a pair of command ports to support
                simultaneous read and write transactions. In total, there are ten command ports for the MPFE to arbitrate.
                The following table illustrates the command port mapping within the HPS as well as the ports exposed to
                the FPGA fabric.

      Table 12-4: HPS SDRAM MPFE Command Port Mapping

                 Command Port                    Allowed Functions                                 Data Size

                     0, 2, 4              FPGA fabric AXI read
                                          command ports
                                          FPGA fabric Avalon-MM read
                                          or write command ports
                                                                             32-bit to 256-bit data
                     1, 3, 5              FPGA fabric AXI write
                                          command ports
                                          FPGA fabric Avalon-MM
                                          read or write command
                                          ports

                       6                  L3 AXI read command port           32-bit data

                       7                  MPU AXI read command port 64-bit data

                       8                  L3 AXI write command port          32-bit data

                       9                  MPU AXI write command              64-bit data
                                          port


                When the FPGA ports are configured for AXI, the command ports are always assigned in groups of two
                starting with even number ports 0, 2, or 4 assigned to the read command channel. For example, if you
                configure the first FPGA-to-SDRAM port as AXI and the second port as Avalon-MM, you can expect the
                following mapping:
                • Command port 0 = AXI read
                • Command port 1 = AXI write
                • Command port 2 = Avalon-MM read and write

             Setting the MPFE Priority
                The priority of each of the ten command ports is configured through the userpriority field of the
                mppriority register. This 30-bit register uses 3 bits per port to configure the priority. The lowest priority is
                0x0 and the highest priority is 0x7. The bits are mapped in ascending order with bits [2:0] assigned to
                command port 0 and bits [29:27] assigned to command port 9.


 SDRAM Controller Subsystem                                                                                       Altera Corporation

         Send Feedback
<!-- p.12-12 (pdf 781) -->
                                                                                                                            cv_5v4
    12-12      MPFE Multi-Port Arbitration                                                                               2020.02.28

            Setting the MPFE Static Weights
               The static weight settings used in the round-robin command port priority scheme are programmed in a
               128-bit field distributed among four 32-bit registers:
               •     mpweight_0_4
               •     mpweight_1_4
               •     mpweight_2_4
               •     mpweight_3_4

               Each port is assigned a 5-bit value within the 128-bit field, such that port 0 is assigned to bits [4:0] of the
               mpweight_0_4 register, port 1 is assigned to bits [9:5] of the mpweight_0_4 register up to port 9, which is
               assigned to bits[49:45] contained in the mpweight_1_4 register. The valid weight range for each port is 0x0
               to 0x1F, with larger static weights representing a larger arbitration share.
               Bits[113:50] in the mpweight_1_4, mpweight_2_4 and mpweight_3_4 registers, hold the sum of weights
               for each priority. This 64-bit field is divided into eight fields of 8-bits, each representing the sum of static
               weights. Bits[113:50] are mapped in ascending order with bits [57:50] holding the sum of static weights for
               all ports with priority setting 0x0, and bits [113:106] holding the sum of static weights for all ports with
               priority setting 0x7.

            Example Using MPFE Priority and Weights
               In this example, the following settings apply:
               • FPGA MPFE ports 0 is assigned to AXI read commands and port 1 is assigned to AXI write
                 commands.
               • FPGA MPFE port 2 is assigned to Avalon-MM read and write commands.
               • L3 master ports (ports 6 and 8) and the MPU ports (port 7 and 9) are given the lowest priority but the
                 MPU ports are configured with more arbitration static weight than the L3 master ports.
               • The FPGA MPFE command ports are given the highest priority; however, AXI ports 0 and 1 are given a
                 larger static weight because they carry the highest priority traffic in the entire system. Assigning a high
                 priority and larger static weight ensures ports 0 and 1 will receive the highest quality-of-service (QoS).
               The table below details the port weights and sum of weights.

      Table 12-5: SDRAM MPFE Port Priority, Weights and Sum of Weights

                      Priority                                            Weights                                     Sum of
                                                                                                                      Weights

                         -                   Port   Port   Port   Port   Port   Port   Port    Port     Port   Port       -
                                              0      1      2      3      4      5      6       7        8      9

                        1                    10     10      5      0      0      0       0      0        0       0       25

                        0                     0      0      0      0      0      0       1      4        1       4       10


               If the FPGA-to-SDRAM ports are configured according to the table and if both ports are accessed
               concurrently, you can expect the AXI port to receive 80% of the total service. This value is determined by
               taking the sum of port 0 and 1 weights divided by the total weight for all ports of priority 1. The remaining
               20% of bandwidth is allocated to the Avalon-MM port. With these port settings, any FPGA transaction
               buffered by the MPFE for either slave port blocks the MPU and L3 masters from having their buffered



Altera Corporation                                                                                    SDRAM Controller Subsystem

                                                                                                                Send Feedback
<!-- p.12-13 (pdf 782) -->
cv_5v4
2020.02.28                                                                           MPFE SDRAM Burst Scheduling       12-13

                transactions serviced. To avoid transaction starvation, you should assign ports the same priority level and
                adjust the bandwidth allocated to each port by adjusting the static weights.

             MPFE Weight Calculation
                The MPFE applies a deficit round-robin arbitration scheme to determine which port is serviced. The larger
                the port weight, the more often it is serviced. Ports are serviced only when they have buffered transactions
                and are set to the highest priority of all the ports that also have buffered transactions. The arbiter
                determines which port to service by examining the running weight of all the same ports at the same
                priority level and the largest running weight is serviced.
                Each time a port is drained of all transactions, its running weight is set to 0x80. Each time a port is
                serviced, the static weight is added and the sum of weights is subtracted from the running weight for that
                port. Each time a port is not serviced (same priority as another port but has a lower running weight), the
                static weight for the port is added to the running weight of the port for that particular priority level. The
                running weight additions and subtractions are only applied to one priority level, so any time ports of a
                different priority level are being serviced, the running weight of a lower priority port is not modified.

             MPFE Multi-Port Arbitration Considerations for Use
                When using MPFE multi-port arbitration, the following considerations apply:
                • To ensure that the dynamic weight value does not roll over when a port is serviced, the following
                  equation should always be true:

                    (sum of weights - static weight) < 128

                  If the running weight remains less than 128, arbitration for that port remains functional.
                • The memory controller commits the priority and weight registers into the MPFE arbiter once every 10
                  SDRAM clock cycles. As a result, when the mppriority register and mpweight_*_4 registers are
                  configured at run time, the update interval can occur while the registers are still being written and
                  ports can have different priority or weights than intended for a brief period. Because the mppriority
                  and mpweight_*_4 registers can be updated in a single 32-bit transaction, Intel recommends updating
                  first to ensure that transactions that need to be serviced have the appropriate priority after the next
                  update. Because the static weights are divided among four 32-bit registers
                • In addition to the mppriority register and mpweight_*_* registers, the remappriority register adds
                  another level of priority to the port scheduling. By programming bit N in the priorityremap field of
                  the remappriority register, any port with an absolute priority N is sent to the front of the single port
                  command queue and is serviced before any other transaction. Please refer to the remappriority
                  register for more details.
                The scheduler is work-conserving. Write operations can only be scheduled when enough data for the
                SDRAM burst has been received. Read operations can only be scheduled when sufficient internal memory
                is free and the port is not occupying too much of the read buffer.
                Related Information
                Port Mappings on page 12-26
                Refer to the "Port Mappings" section, for more information about command, read and write port
                assignments.

      MPFE SDRAM Burst Scheduling
                SDRAM burst scheduling recognizes addresses that access the same row/bank combination, known as
                open page accesses. Operations to a page are served in the order in which they are received by the single-
                port controller. Selection of SDRAM operations is a two-stage process. First, each pending transaction

 SDRAM Controller Subsystem                                                                                   Altera Corporation

         Send Feedback
<!-- p.12-14 (pdf 783) -->
                                                                                                                          cv_5v4
    12-14      Single-Port Controller Operation                                                                        2020.02.28

               must wait for its timers to be eligible for execution. Next, the transaction arbitrates against other
               transactions that are also eligible for execution.
               The following rules govern transaction arbitration:
               • High-priority operations take precedence over lower-priority operations
               • If multiple operations are in arbitration, read operations have precedence over write operations
               • If multiple operations still exist, the oldest is served first
               A high-priority transaction in the SDRAM burst scheduler wins arbitration for that bank immediately if
               the bank is idle and the high-priority transaction's chip select, row, or column fields of the address do not
               match an address already in the single-port controller. If the bank is not idle, other operations to that bank
               yield until the high-priority operation is finished. If the chip select, row, and column fields match an
               earlier transaction, the high-priority transaction yields until the earlier transaction is completed.

            Clocking
               The FPGA fabric ports of the MPFE can be clocked at different frequencies. Synchronization is maintained
               by clock-domain crossing logic in the MPFE. Command ports can operate on different clock domains, but
               the data ports associated with a given command port must be attached to the same clock as that command
               port.
               Note: A command port paired with a read and write port to form an Avalon-MM interface must operate
                     at the same clock frequency as the data ports associated with it.

      Single-Port Controller Operation
               The single-port controller increases the performance of memory transactions through command and data
               re-ordering, enforcing bank policies, combining write operations and allowing burst transfers. Correction
               of single-bit errors and detection of double-bit errors is handled in the ECC module of the single-port
               Controller.

            SDRAM Interface
               The SDRAM interface is up to 40 bits wide and can accommodate 8-bit, 16-bit, 16-bit plus ECC, 32-bit, or
               32-bit plus ECC configurations, depending on the device package. The SDRAM interface supports
               LPDDR2, DDR2, and DDR3 memory protocols.

      Command and Data Reordering
               The heart of the SDRAM controller is a command and data reordering engine. Command reordering
               allows banks for future transactions to be opened before the current transaction finishes.
               Data reordering allows transactions to be serviced in a different order than they were received when that
               new order allows for improved utilization of the SDRAM bandwidth. Operations to the same bank and
               row are performed in order to ensure that operations which impact the same address preserve the data
               integrity.
               The following figure shows the relative timing for a write/read/write/read command sequence performed
               in order and then the same command sequence performed with data reordering. Data reordering allows
               the write and read operations to occur in bursts, without bus turnaround timing delay or bank reassign‐
               ment.




Altera Corporation                                                                                 SDRAM Controller Subsystem

                                                                                                               Send Feedback
<!-- p.12-15 (pdf 784) -->
cv_5v4
2020.02.28                                                                                           Bank Policy          12-15

      Figure 12-3: Data Reordering Effect

               Data Reordering Off

                   Command            WR                    RD                      WR                              RD
                    Address          B0R0                  B1R0                    B0R0                            B1R0


               Data Reordering On

                   Command            WR         WR                     RD          RD
                    Address          B0R0       B0R0                   B1R0        B1R0




              The SDRAM controller schedules among all pending row and column commands every clock cycle.

      Bank Policy
              The bank policy of the SDRAM controller allows users to request that a transaction's bank remain open
              after an operation has finished so that future accesses do not delay in activating the same bank and row
              combination. The controller supports only eight simultaneously-opened banks, so an open bank might get
              closed if the bank resource is needed for other operations.
              Open bank resources are allocated dynamically as SDRAM burst transactions are scheduled. Bank
              allocation is requested automatically by the controller when an incoming transaction spans multiple
              SDRAM bursts or by the extended command interface. When a bank must be reallocated, the
              least-recently-used open bank is used as the replacement.
              If the controller determines that the next pending command will cause the bank request to not be
              honored, the bank might be held open or closed depending on the pending operation. A request to close a
              bank with a pending operation in the timer bank pool to the same row address causes the bank to remain
              open. A request to leave a bank open with a pending command to the same bank but a different row
              address causes a precharge operation to occur.

      Write Combining
              The SDRAM controller combines write operations from successive bursts on a port where the starting
              address of the second burst is one greater than the ending address of the first burst and the resulting burst
              length does not overflow the 11-bit burst-length counters.
              Write combining does not occur if the previous bus command has finished execution before the new
              command has been received.

      Burst Length Support
              The controller supports burst lengths of 2, 4, 8, and 16. Data widths of 8, 16, and 32 bits are supported for
              non-ECC operation and data widths of 24 and 40 bits are supported for operations with ECC enabled. The
              following table shows the type of SDRAM for each burst length.

      Table 12-6: SDRAM Burst Lengths

                                     Burst Length                                            SDRAM

                                            4                                             LPDDR2, DDR2

                                            8                                     DDR2, DDR3, LPDDR2


 SDRAM Controller Subsystem                                                                                 Altera Corporation

         Send Feedback
<!-- p.12-16 (pdf 785) -->
                                                                                                                         cv_5v4
    12-16       ECC                                                                                                   2020.02.28

                              Burst Length                                                 SDRAM

                                   16                                                      LPDDR2


            Width Matching
                The SDRAM controller automatically performs data width conversion.

      ECC
                The single-port controller supports memory ECC calculated by the controller.
                The controller ECC employs standard Hamming logic to detect and correct single-bit errors and detect
                double-bit errors. The controller ECC is available for 16-bit and 32-bit widths, each requiring an additional
                8 bits of memory, resulting in an actual memory width of 24-bits and 40-bits, respectively.
                Note: The level of ECC support is package dependent.
                Functions the controller ECC provides are:
                • Byte Writes
                • ECC Write Backs
                • Notification of ECC Errors

            Byte Writes
               The memory controller performs a read-modify-write operation to ensure that the ECC data remains valid
               when a subset of the bits of a word is being written.
                Byte writes with ECC enabled are executed as a read-modify-write. Typical operations only use a single
                entry in the timer bank pool. Controller ECC enabled sub-word writes use two entries. The first operation
                is a read and the second operation is a write. These two operations are transferred to the timer bank pool
                with an address dependency so that the write cannot be performed until the read data has returned. This
                approach ensures that any subsequent operations to the same address (from the same port) are executed
                after the write operation, because they are ordered on the row list after the write operation.
                If an entire word is being written (but less than a full burst) and the DM pins are connected, no read is
                necessary and only that word is updated. If controller ECC is disabled, byte-writes have no performance
                impact.

            ECC Write Backs
               If the controller ECC is enabled and a read operation results in a correctable ECC error, the controller
               corrects the location in memory, if write backs are enabled. The correction results in scheduling a new
               read-modify-write.
                A new read is performed at the location to ensure that a write operation modifying the location is not
                overwritten. The actual ECC correction operation is performed as a read-modify-write operation. ECC
                write backs are enabled and disabled through the cfg_enable_ecc_code_overwrites field in the
                ctrlcfg register.

                Note: Double-bit errors do not generate read-modify-write commands. Instead, double-bit error address
                      and count are reported through the erraddr and dbecount registers, respectively. In addition, a
                      double-bit error interrupt can be enabled through the dramintr register.




Altera Corporation                                                                                SDRAM Controller Subsystem

                                                                                                             Send Feedback
<!-- p.12-17 (pdf 786) -->
cv_5v4
2020.02.28                                                                              User Notification of ECC Errors    12-17

             User Notification of ECC Errors
                When an ECC error occurs, an interrupt signal notifies the MPU subsystem, and the ECC error
                information is stored in the status registers. The memory controller provides interrupts for single-bit and
                double-bit errors.
                 The status of interrupts and errors are recorded in status registers, as follows:
                 •   The dramsts register records interrupt status.
                 •   The dramintr register records interrupt masks.
                 •   The sbecount register records the single-bit error count.
                 •   The dbecount register records the double-bit error count.
                 •   The erraddr register records the address of the most recent error.
                 For a 32-bit interface, ECC is calculated across a span of 8 bytes, meaning the error address is a multiple of
                 8 bytes (4-bytes*2 burst length). To find the byte address of the word that contains the error, you must
                 multiply the value in the erraddr register by 8.

                 Related Information
                 Cortex-A9 Microprocessor Unit Subsystem on page 10-1
                 Information about ECC error interrupts

      Interleaving Options
                 The controller supports the following address-interleaving options:
                 • Non-interleaved
                 • Bank interleave without chip select interleave
                 • Bank interleave with chip select interleave
                 The following interleaving examples use 512 megabits (Mb) x 16 DDR3 chips and are documented as byte
                 addresses. For RAMs with smaller address fields, the order of the fields stays the same but the widths may
                 change.

             Non-interleaved
                 RAM mapping is non-interleaved.




 SDRAM Controller Subsystem                                                                                       Altera Corporation

         Send Feedback
<!-- p.12-18 (pdf 787) -->
                                                                                                                                                        cv_5v4
    12-18      Interleaving Options                                                                                                                  2020.02.28

      Figure 12-4: Non-interleaved Address Decoding

                                                                            Address Decoding
                                                                       (512 Mb x 16 DDR3 DRAM)

                                                                            DDR 3              DDR 3
                                                                           512 x 16           512 x 16

                                                                            DDR 3              DDR 3
                                                                           512 x 16           512 x 16



                                                                                     Controller


                              28          24                20                  16                12               8               4        0


                          S   B (2 :0 )                                R ( 15 :0 )                                          C ( 9 :0 )



                                                                      Address Nomenclature
                                               C =Column              R =Row           B =Bank             S =Chip Select



            Bank Interleave Without Chip Select Interleave
               Bank interleave without chip select interleave swaps row and bank from the non-interleaved address
               mapping. This interleaving allows smaller data structures to spread across all banks in a chip.
      Figure 12-5: Bank Interleave Without Chip Select Interleave Address Decoding

                              28          24                20                  16                12               8               4        0


                         S                              R ( 15 :0 )                                B ( 2 :0)                C ( 9:0 )




            Bank Interleave with Chip Select Interleave
               Bank interleave with chip select interleave moves the row address to the top, followed by chip select, then
               bank, and finally column address. This interleaving allows smaller data structures to spread across multiple
               banks and chips (giving access to 16 total banks for multithreaded access to blocks of memory). Memory
               timing is degraded when switching between chips.
      Figure 12-6: Bank Interleave With Chip Select Interleave Address Decoding

                              28          24                20                  16                12               8               4        0


                                                   R ( 15 :0 )                                S    B ( 2 :0)                C ( 9:0 )




Altera Corporation                                                                                                                SDRAM Controller Subsystem

                                                                                                                                            Send Feedback
<!-- p.12-19 (pdf 788) -->
cv_5v4
2020.02.28                                                                                  AXI-Exclusive Support      12-19

      AXI-Exclusive Support
              The single-port controller supports AXI-exclusive operations. The controller implements a table shared
              across all masters, which can store up to 16 pending writes. Table entries are allocated on an exclusive read
              and table entries are deallocated on a successful write to the same address by any master.
              Any exclusive write operation that is not present in the table returns an exclusive fail as acknowledgement
              to the operation. If the table is full when the exclusive read is performed, the table replaces a random entry.
              Note: When using AXI-exclusive operations, accessing the same location from Avalon-MM interfaces can
                    result in unpredictable results.

      Memory Protection
              The single-port controller has address protection to allow the software to configure basic protection of
              memory from all masters in the system. If the system has been designed exclusively with AMBA masters,
              TrustZone® is supported. Ports that use Avalon-MM can be configured for port level protection.
              Memory protection is based on physical addresses in memory. The single-port controller can configure up
              to 20 rules to allow or prevent masters from accessing a range of memory based on their AxIDs, level of
              security and the memory region being accessed. If no rules are matched in an access, then default settings
              take effect.
              The rules are stored in an internal protection table and can be accessed through indirect addressing offsets
              in the protruledwr register in the CSR. To read a specific rule, set the readrule bit and write the
              appropriate offset in the ruleoffset field of the protruledwr register.
              To write a new rule, three registers in the CSR must be configured:
              1. The protportdefault register is programmed to control the default behavior of memory accesses
                 when no rules match. When a bit is clear, all default accesses from that port pass. When a bit is set, all
                 default accesses from that port fails. The bits are assigned as follows:

      Table 12-7: protportdefault register

                  Bits                                                    Description

                31:10               reserved

                   9                When this bit is set to 1, deny CPU writes during a default transaction.
                                    When this bit is clear, allow CPU writes during a default transaction.

                   8                When this bit is set to 1, deny L3 writes during a default transaction.
                                    When this bit is clear, allow L3 writes during a default transaction.

                   7                When this bit is set to 1, deny CPU reads during a default transaction.
                                    When this bit is clear, allow CPU reads during a default transaction.

                   6                When this bit is set to 1, deny L3 reads during a default transaction.
                                    When this bit is clear, allow L3 reads during a default transaction.




 SDRAM Controller Subsystem                                                                                   Altera Corporation

         Send Feedback
<!-- p.12-20 (pdf 789) -->
                                                                                                                                cv_5v4
    12-20         Memory Protection                                                                                          2020.02.28

                      Bits                                                     Description

                      5:0               When this bit is set to 1, deny accesses from FPGA-to-SDRAM ports 0 through 5
                                        during a default transaction.
                                        When this bit is clear, allow accesses from FPGA-to-SDRAM ports 0 through 5
                                        during a default transaction.
                  2. The protruleid register gives the bounds of the AxID value that allows an access
                  3. The protruledata register configures the specific security characteristics for a rule.
                  Once the registers are configured, they can be committed to the internal protection table by programming
                  the ruleoffset field and setting the writerule bit in the protruledwr register.
                  Secure and non-secure regions are specified by rules containing a starting address and ending address with
                  1 MB boundaries for both addresses. You can override the port defaults and allow or disallow all transac‐
                  tions.
                  The following table lists the fields that you can specify for each rule.

      Table 12-8: Fields for Rules in Memory Protection Table

                       Field                      Width                                      Description

              Valid                                  1           Set to 1 to activate the rule. Set to 0 to deactivate the rule.

              Port Mask (29)                        10           Specifies the set of ports to which the rule applies, with
                                                                 one bit representing each port, as follows: bits 0 to 5
                                                                 correspond to FPGA fabric ports 0 to 5, bit 6 corresponds
                                                                 to AXI L3 interconnect read, bit 7 is the CPU read, bit 8 is
                                                                 L3 interconnect write, and bit 9 is the CPU write.

              AxID_low(29)                          12           Low transfer AxID of the rules to which this rule applies.
                                                                 Incoming transactions match if they are greater than or
                                                                 equal to this value. Ports with smaller AxIDs have the
                                                                 AxID shifted to the lower bits and zero padded at the top.

              AxID_high (29)                        12           High transfer AxID of the rules to which this rule applies.
                                                                 Incoming transactions match if they are less than or
                                                                 equal to this value.

              Address_low                           12           Points to a 1MB block and is the lower address. Incoming
                                                                 addresses match if they are greater than or equal to this
                                                                 value.

              Address_high                          12           Upper limit of address. Incoming addresses match if they
                                                                 are less than or equal to this value.



       (29)
               Although AxID and Port Mask could be redundant, including both in the table allows possible compression
               of rules. If masters connected to a port do not have contiguous AxIDs, a port-based rule might be more
               efficient than an AxID-based rule, in terms of the number of rules needed.


Altera Corporation                                                                                      SDRAM Controller Subsystem

                                                                                                                    Send Feedback
<!-- p.12-21 (pdf 790) -->
cv_5v4
2020.02.28                                                                                            Memory Protection       12-21


                      Field                       Width                                      Description

             Protection                              2            A value of 0x0 indicates that the rule applies to non-
                                                                  secure transactions; a value of 0x1 indicates the rule
                                                                  applies to non-secure transactions. Values 0x2 and 0x3
                                                                  set the region to shared, meaning both secure and non-
                                                                  secure accesses are valid.

             Fail/allow                              1            Set this value to 1 to force the operation to fail or succeed.


                 Each port has a default access status of either allow or fail. Rules with the opposite allow/fail value can
                 override the default. The system evaluates each transaction against every rule in the memory protection
                 table. If a transaction arrives at a port that defaults to access allowed, it fails only if a rule with the fail bit
                 matches the transaction. Conversely, if a transaction arrives at a port that has the default rule set to access
                 denied, it allows access only if there is a matching rule that forces accessed allowed. Transactions that fail
                 the protection rules return a slave error (SLVERR).
                 The recommended sequence for writing a rule is:
                 1. Write the protruledwr register fields as follows:
                    • ruleoffset = offset selected by user that points to indirect offset in an internal protection table..
                    • writerule = 0
                    • readrule = 0
                 2. Write the protruleaddr, protruleid, and protruledata registers so you configure the rule you
                    would like to enforce.
                 3. Write the protruledwr register fields as follows:
                    • ruleoffset = offset of the rule that needs to be written
                    • writerule = 1
                    • readrule = 0
                 Similarly, the recommended sequence for reading a rule is:
                 1. Write the protruledwr register fields as follows:
                    • ruleoffset = offset of the rule that needs to be written
                    • writerule = 0
                    • readrule = 0
                 2. Write the protruledwr register fields as follows:
                    • ruleoffset = offset of the rule that needs to be read
                    • writerule = 0
                    • readrule = 1
                 3. Read the values of the protruleaddr, protruleid, and protruledata registers to determine the rule
                    parameters.
                 The following figure represents an overview of how the protection rules are applied. There is no priority
                 among the 20 rules. All rules are always evaluated in parallel.




 SDRAM Controller Subsystem                                                                                          Altera Corporation

         Send Feedback
<!-- p.12-22 (pdf 791) -->
                                                                                                                                                                                   cv_5v4
    12-22      Memory Protection                                                                                                                                                2020.02.28

      Figure 12-7: SDRAM Protection Access Flow Diagram


                                                                                              Start



                                                                                        Evaluate all rules
                                                                                           for match



                                                                                       Ignore all rules that
                                                                                          do not match




                                                                      Allowed              Port default             Not Allowed
                                                                                             access



                                                   Ignore all “allow”                                                      Ignore all “fail” rules
                                                   rules that match                                                            that match




                                         yes        Any “fail” rule       no                                         yes      Any “allow” rule          no
                                                    that matches?                                                              that matches?




                                   Reject Access                        Allow Access                           Allow Access                          Reject Access




                                                                                               End




               Exclusive transactions are security checked on the read operation only. A write operation can occur only if
               a valid read is marked in the internal exclusive table. Consequently, a master performing an exclusive read
               followed by a write, can write to memory only if the exclusive read was successful.
               Related Information
               Arm TrustZone®
               For more information about TrustZone® refer to the Arm web page.




Altera Corporation                                                                                                                                           SDRAM Controller Subsystem

                                                                                                                                                                       Send Feedback
<!-- p.12-23 (pdf 792) -->
cv_5v4
2020.02.28                                                                        Example of Configuration for TrustZone      12-23

      Example of Configuration for TrustZone
                 For a TrustZone configuration, memory is TrustZone divided into a range of memory accessible by secure
                 masters and a range of memory accessible by non-secure masters. The two memory address ranges may
                 have a range of memory that overlaps.
                 This example implements the following memory configuration:
                 •    2 GB total RAM size
                 •    0—512 MB dedicated secure area
                 •    513—576 MB shared area
                 •    577—2048 MB dedicated non-secure area
      Figure 12-8: Example Memory Configuration

                                                     2048




                                                                    Non-Secure


                                                     1024                                  2 GB



                                                      576
                                                                      Shared
                                                      512


                                                                      Secure

                                                       0




                 In this example, each port is configured by default to disallow all accesses. The following table shows the
                 two rules programmed into the memory protection table.

      Table 12-9: Rules in Memory Protection Table for Example Configuration

        Rule #         Port Mask      AxID       AxID High       Address         Address          protruledata.security    Fail/Allow
                                      Low                         Low             High

             1       0x3FF (1023)   0x000    0xFFF (4095)       0                576          0x1                          Allow

             2       0x3FF (1023)   0x000    0xFFF (4095)       512              2047         0x0                          Allow


                 The port mask value, AxID Low, and AxID High, apply to all ports and all transfers within those ports.
                 Each access request is evaluated against the memory protection table, and will fail unless there is a rule
                 match allowing a transaction to complete successfully.



 SDRAM Controller Subsystem                                                                                          Altera Corporation

         Send Feedback
<!-- p.12-24 (pdf 793) -->
                                                                                                                      cv_5v4
    12-24      SDRAM Power Management                                                                              2020.02.28

      Table 12-10: Result for a Sample Set of Transactions

         Operation            Source           Address Accesses     Security    Result             Comments
                                                                     Access
                                                                      Type

            Read       CPU                   4096                    secure     Allow    Matches rule 1.

            Write      CPU                   536, 870, 912           secure     Allow    Matches rule 1.

            Write      L3 attached masters 605, 028, 350             secure      Fail    Does not match rule 1 (out
                                                                                         of range of the address
                                                                                         field), does not match rule
                                                                                         2 (protection bit incorrect).

            Read       L3 attached masters 4096                       non-       Fail    Does not match rule 1
                                                                     secure              (AxPROT signal value
                                                                                         wrong), does not match
                                                                                         rule 2 (not in address
                                                                                         range).

            Write      CPU                   536, 870, 912            non-      Allow    Matches rule 2.
                                                                     secure

            Write      L3 attached masters 605, 028, 350              non-      Allow    Matches rule 2.
                                                                     secure


               Note: If a master is using the Accelerator Coherency Port (ACP) to maintain cache coherency with the
                     Cortex-A9 MPCore processor, then the address ranges in the rules of the memory protection table
                     should be made mutually exclusive, such that the secure and non-secure regions do not overlap and
                     any area that is shared is part of the non-secure region. This configuration prevents coherency
                     issues from occurring.


      SDRAM Power Management
               The SDRAM controller subsystem supports the following power saving features in the SDRAM:
               • Partial array self-refresh (PASR)
               • Power down
               • Deep power down for LPDDR2
               To enable self-refresh for the memories of one or both chip selects, program the selfshreq bit and the
               sefrfshmask bit in the lowpwreq register.

               Power-saving mode initiates either due to a user command or from inactivity. The number of idle clock
               cycles after which a memory can be put into power-down mode is programmed through the autopdycy-
               cles field of the lowpwrtiming register.

               Power-down mode forces the SDRAM burst-scheduling bank-management logic to close all banks and
               issue the power down command. The SDRAM automatically reactivates when an active SDRAM
               command is received.



Altera Corporation                                                                             SDRAM Controller Subsystem

                                                                                                           Send Feedback
<!-- p.12-25 (pdf 794) -->
cv_5v4
2020.02.28                                                                                           DDR PHY       12-25

               To enable deep power down request for the LPDDR2 memories of one or both chip selects, program the
               deeppwrdnreq bit and the deepwrdnmask field of the lowpwreq register.

               Other power-down modes are performed only under user control.


      DDR PHY
               The DDR PHY connects the memory controller and external memory devices in the speed critical
               command path.
               The DDR PHY implements the following functions:
               • Calibration—the DDR PHY supports the JEDEC-specified steps to synchronize the memory timing
                 between the controller and the SDRAM chips. The calibration algorithm is implemented in software.
               • Memory device initialization—the DDR PHY performs the mode register write operations to initialize
                 the devices. The DDR PHY handles re-initialization after a deep power down.
               • Single-data-rate to double-data-rate conversion.

      DDR Calibration
               The SDRAM Controller calibrates across multiple SDRAM banks. An entire row is calibrated at bank 0
               and bank 7 in each rank. Thus, if you have a 4 Gb memory made up of two ranks, rank 0 is calibrated in
               banks 0 and 7, and rank 1 is calibrated in banks 0 and 7.
               You can refer to the "Interleaving Options" section to identify which memory locations are affected by
               calibration.
               Note: The SDRAM Controller does not preserve memory contents through a calibration cycle.
               Related Information
               Interleaving Options on page 12-17


      Clocks
               All clocks are assumed to be asynchronous with respect to the ddr_dqs_clk memory clock. All
               transactions are synchronized to memory clock domain.

      Table 12-11: SDRAM Controller Subsystem Clock Domains

                 Clock Name                                                Description

             ddr_dq_clk                 Clock for PHY


             ddr_dqs_clk                Clock for MPFE, single-port controller, CSR access, and PHY


             ddr_2x_dqs_clk             Clock for PHY that provides up to 2 times ddr_dq_clk frequency


             l4_sp_clk                  Clock for CSR interface




 SDRAM Controller Subsystem                                                                               Altera Corporation

         Send Feedback
<!-- p.12-26 (pdf 795) -->
                                                                                                                           cv_5v4
    12-26      Resets                                                                                                   2020.02.28

                 Clock Name                                                 Description

            mpu_l2_ram_clk               Clock for MPU interface


            l3_main_clk                  Clock for L3 interface


            f2h_sdram_clk[5:0]           Six separate clocks used for the FPGA-to-HPS SDRAM ports to the FPGA
                                         fabric


               In terms of clock relationships, the FPGA fabric connects the appropriate clocks to write data, read data,
               and command ports for the constructed ports.
               Related Information
               Clock Manager on page 3-1


      Resets
               The SDRAM controller subsystem supports a full reset (cold reset) and a warm reset. The SDRAM
               controller can be configured to preserve memory contents during a warm reset.
               To preserve memory contents, the reset manager can request that the single-port controller place the
               SDRAM in self-refresh mode prior to issuing the warm reset. If self-refresh mode is enabled before the
               warm reset to preserve memory contents, the PHY and the memory timing logic is not reset, but the rest
               of the controller is reset.
               Related Information
               Reset Manager on page 4-1

      Taking the SDRAM Controller Subsystem Out of Reset
               When a cold or warm reset is issued in the HPS, the Reset Manager resets this module and holds it in reset
               until software releases it.
               After the MPU boots up, it can deassert the reset signal by clearing the appropriate bits in the Reset
               Manager's corresponding reset trigger.
               Related Information
               Modules Requiring Software Deassert on page 4-9
               For more details about reset registers, refer to the Reset Manager.


      Port Mappings
               The memory interface controller has a set of command, read data, and write data ports that support AXI3,
               AXI4 and Avalon-MM. Tables are provided to identify port assignments and functions.




Altera Corporation                                                                                SDRAM Controller Subsystem

                                                                                                             Send Feedback
<!-- p.12-27 (pdf 796) -->
cv_5v4
2020.02.28                                                                                     Initialization     12-27

      Table 12-12: Command Port Assignments

              Command Port                                          Allowed Functions

                  0, 2, 4             FPGA fabric AXI read command ports
                                      FPGA fabric Avalon-MM read or write command ports

                  1, 3, 5             FPGA fabric AXI write command ports
                                      FPGA fabric Avalon-MM read or write command ports

                     6                L3 AXI read command port

                     7                MPU AXI read command port

                     8                L3 AXI write command port

                     9                MPU AXI write command port


      Table 12-13: Read Port Assignments

                 Read Port                                          Allowed Functions

                 0, 1, 2, 3           64-bit read data from the FPGA fabric. When 128-bit data read ports are
                                      created, then read data ports 0 and1 get paired as well as 2 and 3.

                     4                32-bit L3 read data port

                     5                64-bit MPU read data port


      Table 12-14: Write Port Assignments

                 Write Port                                         Allowed Functions

                 0, 1, 2, 3           64-bit write data from the FPGA fabric. When 128-bit data write ports are
                                      created, then write data ports 0 and 1 get paired as well as 2 and 3.

                     4                32-bit L3 write data port

                     5                64-bit MPU write data port



      Initialization
              The SDRAM controller subsystem has control and status registers (CSRs) which control the operation of
              the controller including DRAM type, DRAM timing parameters and relative port priorities. It also has a
              small set of bits which depend on the FPGA fabric to configure ports between the memory controller and



 SDRAM Controller Subsystem                                                                             Altera Corporation

         Send Feedback
<!-- p.12-28 (pdf 797) -->
                                                                                                                         cv_5v4
    12-28        FPGA-to-SDRAM Protocol Details                                                                       2020.02.28

                the FPGA fabric; these bits are set for you when you configure your implementation using the HPS GUI in
                Platform Designer (Standard).
                The CSRs are configured using a dedicated slave interface, which provides access to the registers. This
                region controls all SDRAM operation, MPFE scheduler configuration, and PHY calibration.
                The FPGA fabric interface configuration is programmed into the FPGA fabric and the values of these
                register bits can be read by software. The ports can be configured without software developers needing to
                know how the FPGA-to-HPS SDRAM interface has been configured.

      FPGA-to-SDRAM Protocol Details
                The following topics summarize signals for the Avalon-MM Bidirectional port, Avalon-MM Write Port,
                Avalon-MM Read Port, and AXI port.
                Note: If your device has multiple FPGA hardware images, then the same FPGA-to-SDRAM port configu‐
                      ration should be used across all designs.

      Avalon-MM Bidirectional Port
                The Avalon-MM bidirectional ports are standard Avalon-MM ports used to dispatch read and write
                operations.
                Each configured Avalon-MM bidirectional port consists of the signals listed in the following table.

      Table 12-15: Avalon-MM Bidirectional Port Signals

                    Name                 Bit Width         Input/Output                        Function
                                                             Direction

              clk                            1                   In        Clock for the Avalon-MM interface


              read                           1                   In        Indicates read transaction (30)


              write                          1                   In        Indicates write transaction (30)


              address                        32                  In        Address of the transaction


              readdata               32, 64, 128, or 256        Out        Read data return


              readdatavalid                  1                  Out        Indicates the readdata signal contains valid
                                                                           data in response to a previous read request.

              writedata              32, 64, 128, or 256         In        Write data for a transaction


              byteenable                4, 8, 16, 32             In        Byte enables for each write byte lane




       (30)
              The Avalon-MM protocol does not allow read and write transactions to be posted concurrently.


Altera Corporation                                                                                 SDRAM Controller Subsystem

                                                                                                              Send Feedback
<!-- p.12-29 (pdf 798) -->
cv_5v4
2020.02.28                                                                            Avalon-MM Write-Only Port       12-29


                   Name                  Bit Width         Input/Output                       Function
                                                             Direction

             waitrequest                     1                 Out        Indicates need for additional cycles to
                                                                          complete a transaction

             burstcount                      11                 In        Transaction burst length. The value of the
                                                                          maximum burstcount parameter must be a
                                                                          power of 2.


               The read and write interfaces are configured to the same size. The byte-enable size scales with the data bus
               size.
               Related Information
               Avalon Interface Specifications
               Information about the Avalon-MM protocol

      Avalon-MM Write-Only Port
               The Avalon-MM write-only ports are standard Avalon-MM ports used to dispatch write operations. Each
               configured Avalon-MM write port consists of the signals listed in the following table.

      Table 12-16: Avalon-MM Write-Only Port Signals

                   Name                     Bits            Direction                         Function

             reset                           1                  In        Reset


             clk                             1                  In        Clock


             write                           1                  In        Indicates write transaction


             address                         32                 In        Address of the transaction


             writedata               32, 64, 128, or 256        In        Write data for a transaction


             byteenable                 4, 8, 16, 32            In        Byte enables for each write byte


             waitrequest                     1                 Out        Indicates need for additional cycles to
                                                                          complete a transaction

             burstcount                      11                 In        Transaction burst length




 SDRAM Controller Subsystem                                                                                  Altera Corporation

         Send Feedback
<!-- p.12-30 (pdf 799) -->
                                                                                                                          cv_5v4
    12-30      Avalon-MM Read Port                                                                                     2020.02.28

               Related Information
               Avalon Interface Specifications
               Information about the Avalon-MM protocol

      Avalon-MM Read Port
               The Avalon-MM read ports are standard Avalon-MM ports used only to dispatch read operations. Each
               configured Avalon-MM read port consists of the signals listed in the following table.

      Table 12-17: Avalon-MM Read Port Signals

                   Name                     Bits                 Direction                       Function

             reset                           1                      In       Reset


             clk                             1                      In       Clock


             read                            1                      In       Indicates read transaction


             address                         32                     In       Address of the transaction


             readdata                32, 64, 128, or 256           Out       Read data return


             readdatavalid                   1                     Out       Flags valid cycles for read data return


             waitrequest                     1                     Out       Indicates the need for additional cycles to
                                                                             complete a transaction. Needed for read
                                                                             operations when delay is needed to accept
                                                                             the read command.

             burstcount                      11                     In       Transaction burst length



               Related Information
               Avalon Interface Specifications
               Information about the Avalon-MM protocol

      AXI Port
               The AXI port uses an AXI-3 interface. Each configured AXI port consists of the signals listed in the
               following table. Because the AXI protocol allows simultaneous read and write commands to be issued, two
               SDRAM control ports are required to form an AXI interface.

      Table 12-18: AXI Port Signals
             Name          Bits           Direction              Channel                         Function
            ARESETn          1                In           n/a               Reset



Altera Corporation                                                                                  SDRAM Controller Subsystem

                                                                                                               Send Feedback
<!-- p.12-31 (pdf 800) -->
cv_5v4
2020.02.28                                                                                           AXI Port     12-31

              Name          Bits        Direction         Channel                         Function
             ACLK             1            In       n/a              Clock
             AWID             4            In       Write address    Write identification tag
             AWADDR           32           In       Write address    Write address
             AWLEN            4            In       Write address    Write burst length
             AWSIZE           3            In       Write address    Width of the transfer size
             AWBURST          2            In       Write address    Burst type
             AWLOCK           2            In       Write address    Lock type signal which indicates if the
                                                                     access is exclusive; valid values are 0x0
                                                                     (normal access) and 0x1 (exclusive access)
             AWCACHE          4            In       Write address    Cache policy type
             AWPROT           3            In       Write address    Protection-type signal used to indicate
                                                                     whether a transaction is secure or non-
                                                                     secure
             AWREADY          1           Out       Write address    Indicates ready for a write command
             AWVALID          1            In       Write address    Indicates valid write command.
             WID              4            In       Write data       Write data transfer ID
             WDATA       32, 64, 128       In       Write data       Write data
                           or 256
             WSTRB       4, 8, 16, 32      In       Write data       Byte-based write data strobe. Each bit
                                                                     width corresponds to 8 bit wide transfer for
                                                                     32-bit wide to 256-bit wide transfer.
             WLAST            1            In       Write data       Last transfer in a burst
             WVALID           1            In       Write data       Indicates write data and strobes are valid
             WREADY           1           Out       Write data       Indicates ready for write data and strobes
             BID              4           Out       Write response   Write response transfer ID
             BRESP            2           Out       Write response   Write response status
             BVALID           1           Out       Write response   Write response valid signal
             BREADY           1            In       Write response   Write response ready signal
             ARID             4            In       Read address     Read identification tag
             ARADDR           32           In       Read address     Read address
             ARLEN            4            In       Read address     Read burst length
             ARSIZE           3            In       Read address     Width of the transfer size
             ARBURST          2            In       Read address     Burst type
             ARLOCK           2            In       Read address     Lock type signal which indicates if the
                                                                     access is exclusive; valid values are 0x0
                                                                     (normal access) and 0x1 (exclusive access)



 SDRAM Controller Subsystem                                                                              Altera Corporation

         Send Feedback
<!-- p.12-32 (pdf 801) -->
                                                                                                                           cv_5v4
    12-32         SDRAM Controller Subsystem Programming Model                                                          2020.02.28

             Name              Bits        Direction          Channel                            Function
            ARCACHE             4             In         Read address        Lock type signal which indicates if the
                                                                             access is exclusive; valid values are 0x0
                                                                             (normal access) and 0x1 (exclusive access)
            ARPROT              3             In         Read address        Protection-type signal used to indicate
                                                                             whether a transaction is secure or non-
                                                                             secure
            ARREADY             1            Out         Read address        Indicates ready for a read command
            ARVALID             1             In         Read address        Indicates valid read command
            RID                 4            Out         Read data           Read data transfer ID
            RDATA          32, 64, 128       Out         Read data           Read data
                             or 256
            RRESP               2            Out         Read data           Read response status
            RLAST               1            Out         Read data           Last transfer in a burst
            RVALID              1            Out         Read data           Indicates read data is valid
            RREADY              1             In         Read data           Read data channel ready signal


                  Related Information
                  Arm AMBA* Open Specification
                  AMBA Open Specifications, including information about the AXI-3 interface


      SDRAM Controller Subsystem Programming Model
                  SDRAM controller configuration occurs through software programming of the configuration registers
                  using the CSR interface.

      HPS Memory Interface Architecture
                  The configuration and initialization of the memory interface by the Arm processor is a significant
                  difference compared to the FPGA memory interfaces, and results in several key differences in the way the
                  HPS memory interface is defined and configured.
                  Boot-up configuration of the HPS memory interface is handled by the initial software boot code, not by
                  the FPGA programmer, as is the case for the FPGA memory interfaces. The Intel Quartus® Prime software
                  is involved in defining the configuration of I/O ports which is used by the boot-up code, as well as timing
                  analysis of the memory interface. Therefore, the memory interface must be configured with the correct
                  PHY-level timing information. Although configuration of the memory interface in Platform Designer
                  (Standard) is still necessary, it is limited to PHY- and board-level settings.

      HPS Memory Interface Configuration
                  To configure the external memory interface components of the HPS, open the HPS interface by selecting
                  the Arria V/Cyclone V Hard Processor System component in Platform Designer (Standard). Within the
                  HPS interface, select the EMIF tab to open the EMIF parameter editor.




Altera Corporation                                                                                   SDRAM Controller Subsystem

                                                                                                               Send Feedback
<!-- p.12-33 (pdf 802) -->
cv_5v4
2020.02.28                                                                     HPS Memory Interface Simulation     12-33

              The EMIF parameter editor contains four additional tabs: PHY Settings, Memory Parameters, Memory
              Timing, and Board Settings. The parameters available on these tabs are similar to those available in the
              parameter editors for non-SoC device families.
              There are significant differences between the EMIF parameter editor for the Hard Processor System and
              the parameter editors for non-SoC devices, as follows:
              • Because the HPS memory controller is not configurable through the Intel Quartus Prime software, the
                Controller and Diagnostic tabs, which exist for non-SoC devices, are not present in the EMIF
                parameter editor for the hard processor system.
              • Unlike the protocol-specific parameter editors for non-SoC devices, the EMIF parameter editor for the
                Hard Processor System supports multiple protocols, therefore there is an SDRAM Protocol parameter,
                where you can specify your external memory interface protocol. By default, the EMIF parameter editor
                assumes the DDR3 protocol, and other parameters are automatically populated with DDR3-
                appropriate values. If you select a protocol other than DDR3, change other associated parameter values
                appropriately.
              • Unlike the memory interface clocks in the FPGA, the memory interface clocks for the HPS are initial‐
                ized by the boot-up code using values provided by the configuration process. You may accept the values
                provided by UniPHY, or you may use your own PLL settings. If you choose to specify your own PLL
                settings, you must indicate that the clock frequency that UniPHY should use is the requested clock
                frequency, and not the achieved clock frequency calculated by UniPHY.
              Note: The HPS does not support EMIF synthesis generation, compilation, or timing analysis. The HPS
                    hard memory controller cannot be bonded with another hard memory controller on the FPGA
                    portion of the device.

      HPS Memory Interface Simulation
              Platform Designer (Standard) provides a complete simulation model of the HPS memory interface
              controller and PHY, providing cycle-level accuracy, comparable to the simulation models for the FPGA
              memory interface.
              The simulation model supports only the skip-cal simulation mode; quick-cal and full-cal are not
              supported. An example design is not provided. However, you can create a test design by adding the traffic
              generator component to your design using Platform Designer (Standard). Also, the HPS simulation model
              does not use external memory pins to connect to the DDR memory model; instead, the memory model is
              incorporated directly into the HPS SDRAM interface simulation modules. The memory instance incorpo‐
              rated into the HPS model is in the simulation model hierarchy at: hps_0/fpga_interfaces/
              f2sdram/hps_sdram_inst/mem/
              Simulation of the FPGA-to-SDRAM interfaces requires that you first bring the interfaces out of reset,
              otherwise transactions cannot occur. Connect the H2F reset to the F2S port resets and add a stage to your
              testbench to assert and deassert the H2F reset in the HPS. Appropriate Verilog code is shown below:

               initial
               begin
                   // Assert reset
                   <base name>.hps.fpga_interfaces.h2f_reset_inst.reset_assert();
                   // Delay
                   #1
                   // Deassert reset
                   <base name>.hps.fpga_interfaces.h2f_reset_inst.reset_deassert();
               end




 SDRAM Controller Subsystem                                                                               Altera Corporation

         Send Feedback
<!-- p.12-34 (pdf 803) -->
                                                                                                                     cv_5v4
    12-34      Generating a Preloader Image for HPS with EMIF                                                     2020.02.28

      Generating a Preloader Image for HPS with EMIF
               To generate a preloader image for an HPS-based external memory interface, you must complete the
               following tasks:

               •     Create a project in Platform Designer (Standard).
               •     Create a top-level file and add constraints.
               •     Create a preloader BSP file.
               •     Create a preloader image.

      Creating a Project in Platform Designer (Standard)
               Before you can generate a preloader image, you must create a project in Platform Designer (Standard), as
               follows:
               1. On the Tools menu in the Intel Quartus Prime software, click Platform Designer (Standard).
               2. Under Component library, expand Embedded Processor System, select Hard Processor System and
                  click Add.
               3. Specify parameters for the FPGA Interfaces, Peripheral Pin Multiplexing, and HPS Clocks, based on
                  your design requirements.
               4. On the SDRAM tab, select the SDRAM protocol for your interface.
               5. Populate the necessary parameter fields on the PHY Settings, Memory Parameters, Memory Timing,
                  and Board Settings tabs.
               6. Add other components in your design and make the appropriate bus connections.
               7. Save the project.
               8. Click Generate on the Generation tab. Platform Designer (Standard) generates the design.

      Creating a Top-Level File and Adding Constraints
               This topic describes adding your Platform Designer (Standard) system to your top-level design and adding
               constraints to your design.
               1. Add your Platform Designer (Standard) system to your top-level design.
               2. Add the Intel Quartus Prime IP files (.qip) generated in step 2, to your Intel Quartus Prime project.
               3. Perform analysis and synthesis on your design.
               4. Constrain your EMIF design by running the <variation_name>_p0_pin_assignments.tcl pin
                  constraints script.
               5. Add other necessary constraints—such as timing constraints, location assignments, and pin I/O
                  standard assignments—for your design.
               6. Compile your design to generate an SRAM object file (.sof) and the hardware handoff files necessary
                  for creating a preloader image.
                     Note: You must regenerate the hardware handoff files whenever the HPS configuration changes; for
                           example, due to changes in Peripheral Pin Multiplexing or I/O standard for HPS pins.

               Related Information
               Altera SoC Embedded Design Suite User Guide
               For more information on how to create a preloader BSP file and image.




Altera Corporation                                                                             SDRAM Controller Subsystem

                                                                                                         Send Feedback
<!-- p.12-35 (pdf 804) -->
cv_5v4
2020.02.28                                                                 Debugging HPS SDRAM in the Preloader     12-35



      Debugging HPS SDRAM in the Preloader
              To assist in debugging your design, tools are available at the preloader stage.
              •   UART or semihosting printout
              •   Simple memory test
              •   Debug report
              •   Predefined data patterns
              The following topics provide procedures for implementing each of the above tools.

      Enabling UART or Semihosting Printout
              UART printout is enabled by default. If UART is not available on your system, you can use semihosting
              together with the debugger tool. To enable semihosting in the Preloader, follow these steps:
              1. When you create the .bsp file in the BSP Editor, select SEMIHOSTING in the spl.debug window.




              2. Enable semihosting in the debugger, by typing set semihosting enabled true at the command line
                 in the debugger.




 SDRAM Controller Subsystem                                                                                Altera Corporation

         Send Feedback
<!-- p.12-36 (pdf 805) -->
                                                                                                                  cv_5v4
    12-36      Enabling Simple Memory Test                                                                     2020.02.28




      Enabling Simple Memory Test
               After the SDRAM is successfully calibrated, a simple memory test may be performed using the debugger.
               1. When you create the .bsp file in the BSP Editor, select HARDWARE_DIAGNOSTIC in the spl.debug
                  window..




               2. The simple memory test assumes SDRAM with a memory size of 1 GB. If your board contains a
                  different SDRAM memory size, open the file <design folder>\spl_bsp\uboot-socfpga\



Altera Corporation                                                                          SDRAM Controller Subsystem

                                                                                                       Send Feedback
<!-- p.12-37 (pdf 806) -->
cv_5v4
2020.02.28                                                                            Enabling the Debug Report     12-37

                 include\configs\socfpga_cyclone5.h in a text editor, and change the PHYS_SDRAM_1_SIZE
                 parameter at line 292 to specify your actual memory size in bytes.




      Enabling the Debug Report
              You can enable the SDRAM calibration sequencer to produce a debug report on the UART printout or
              semihosting output. To enable the debug report, follow these steps:
              1. After you have enabled the UART or semihosting, open the file <project directory>\hps_isw_
                 handoff\sequencer_defines.hin a text editor.
              2. Locate the line #define RUNTIME_CAL_REPORT 0 and change it to #define RUNTIME_CAL_REPORT 1.




 SDRAM Controller Subsystem                                                                                Altera Corporation

         Send Feedback
<!-- p.12-38 (pdf 807) -->
                                                                                                        cv_5v4
    12-38      Analysis of Debug Report                                                              2020.02.28

      Figure 12-9: Semihosting Printout With Debug Support Enabled




      Analysis of Debug Report
               The following analysis will help you interpret the debug report.




Altera Corporation                                                                SDRAM Controller Subsystem

                                                                                            Send Feedback
<!-- p.12-39 (pdf 808) -->
cv_5v4
2020.02.28                                                                            Analysis of Debug Report       12-39

              • The Read Deskew and Write Deskew results shown in the debug report are before calibration. (Before
                calibration results are actually from the window seen during calibration, and are most useful for
                debugging.)
              • For each DQ group, the Write Deskew, Read Deskew, DM Deskew, and Read after Write results map to
                the before-calibration margins reported in the EMIF Debug Toolkit.
                Note: The Write Deskew, Read Deskew, DM Deskew, and Read after Write results are reported in delay
                       steps (nominally 25ps, in Arria V and Cyclone V devices), not in picoseconds.
              • DQS Enable calibration is reported as a VFIFO setting (in one clock period steps), a phase tap (in one-
                eighth clock period steps), and a delay chain step (in 25ps steps).

                  SEQ.C: DQS Enable ; Group 0 ; Rank 0 ; Start VFIFO                5 ; Phase 6 ; Delay          4
                  SEQ.C: DQS Enable ; Group 0 ; Rank 0 ; End    VFIFO               6 ; Phase 5 ; Delay          9
                  SEQ.C: DQS Enable ; Group 0 ; Rank 0 ; Center VFIFO               6 ; Phase 2 ; Delay          1

                Analysis of DQS Enable results: A VFIFO tap is 1 clock period, a phase is 1/8 clock period (45 degrees)
                and delay is nominally 25ps per tap. The DQSen window is the difference between the start and end—
                for the above example, assuming a frequency of 400 MHz (2500ps), that calculates as follows: start is
                5*2500 + 6*2500/8 +4*25 = 14475ps. By the same calculation, the end is 16788ps. Consequently,
                the DQSen window is 2313ps.
              • The size of a read window or write window is equal to (left edge + right edge) * delay chain
                step size. Both the left edge and the right edge can be negative or positive.:

                  SEQ.C: Read Deskew ; DQ         0 ; Rank 0 ; Left edge        18 ; Right edge       27 ; DQ
                  delay 0 ; DQS delay 8
                  SEQ.C: Write Deskew ; DQ        0 ; Rank 0 ; Left edge        30 ; Right edge       17 ; DQ
                  delay 6 ; DQS delay 4

                Analysis of DQ and DQS delay results: The DQ and DQS output delay (write) is the D5 delay chain.
                The DQ input delay (read) is the D1 delay chain, the DQS input delay (read) is the D4 delay chain.
              • Consider the following example of latency results:

                  SEQ.C: LFIFO Calibration ; Latency 10

                Analysis of latency results: This is the calibrated PHY read latency. The EMIF Debug Toolkit does not
                report this figure. This latency is reported in clock cycles.
              • Consider the following example of FOM results:

                  SEQ.C: FOM IN = 83
                  SEQ.C: FOM OUT = 91

                Analysis of FOM results: The FOM IN value is a measure of the health of the read interface; it is
                calculated as the sum over all groups of the minimum margin on DQ plus the margin on DQS, divided
                by 2. The FOM OUT is a measure of the health of the write interface; it is calculated as the sum over all
                groups of the minimum margin on DQ plus the margin on DQS, divided by 2. You may refer to these
                values as indicators of improvement when you are experimenting with various termination schemes,
                assuming there are no individual misbehaving DQ pins.
              • The debug report does not provide delay chain step size values. The delay chain step size varies with
                device speed grade. Refer to your device data sheet for exact incremental delay values for delay chains.
              Related Information
              Functional Description–UniPHY
              For more information about calibration, refer to the Calibration Stages section in the Functional
              Description-UniPHY chapter of the External Memory Interface Handbook Volume 3: Reference Material .



 SDRAM Controller Subsystem                                                                               Altera Corporation

         Send Feedback
<!-- p.12-40 (pdf 809) -->
                                                                                                                     cv_5v4
    12-40      Writing a Predefined Data Pattern to SDRAM in the Preloader                                        2020.02.28

      Writing a Predefined Data Pattern to SDRAM in the Preloader
               You can include your own code to write a predefined data pattern to the SDRAM in the preloader for
               debugging purposes.
               1. Include your code in the file: <project_folder>\software\spl_bsp\uboot-socfpga\arch\
                  arm\cpu\armv7\socfpga\spl.c .
                  Adding the following code to the spl.c file causes the controller to write walking 1s and walking 0s,
                  repeated five times, to the SDRAM.

                     /*added for demo, place after the last #define statement in spl.c */
                     #define ROTATE_RIGHT(X) ( (X>>1) | (X&1?0X80000000:0) )
                     /*added for demo, place after the calibration code */
                       test_data_walk0((long *)0x100000,PHYS_SDRAM_1_SIZE);
                     int test_data_walk0(long *base, long maxsize)
                     {
                          volatile long *addr;
                          long           cnt;
                          ulong           data_temp[3];
                               ulong           expected_data[3];
                          ulong           read_data;
                              int            i = 0; //counter to loop different data pattern
                              int           num_address;

                             num_address=50;

                             data_temp[0]=0XFFFFFFFE; //initial data for walking 0 pattern
                             data_temp[1]=0X00000001; //initial data for walking 1 pattern
                             data_temp[2]=0XAAAAAAAA; //initial data for A->5 switching

                             expected_data[0]=0XFFFFFFFE; //initial data for walking 0 pattern
                             expected_data[1]=0X00000001; //initial data for walking 1 pattern
                             expected_data[2]=0XAAAAAAAA; //initial data for A->5 switching

                             for (i=0;i<3;i++) {

                         printf("\nSTARTED %08X DATA PATTERN !!!!\n",data_temp[i]);
                         /*write*/
                         for (cnt = (0+i*num_address); cnt < ((i+1)*num_address) ; cnt++ ) {
                             addr = base + cnt;    /* pointer arith! */
                             sync ();
                                 *addr = data_temp[i];
                             data_temp[i]=ROTATE_RIGHT(data_temp[i]);

                              }

                         /*read*/
                         for (cnt = (0+i*num_address); cnt < ((i+1)*num_address) ; cnt = cnt++ ) {
                             addr = base + cnt;     /* pointer arith! */
                             sync ();
                             read_data=*addr;
                                    printf("Address:%X Expected: %08X     Read:%08X \n",addr,
                     expected_data[i],read_data);
                                     if (expected_data[i] !=read_data) {
                                      puts("!!!!!!FAILED!!!!!!\n\n");
                             hang();
                                  }
                                      expected_data[i]=ROTATE_RIGHT(expected_data[i]);
                     }
                     }
                     }
                     ====//End Of Code//=====




Altera Corporation                                                                             SDRAM Controller Subsystem

                                                                                                         Send Feedback
<!-- p.12-41 (pdf 810) -->
cv_5v4
2020.02.28                                                  SDRAM Controller Address Map and Register Definitions     12-41

      Figure 12-10: Memory Contents After Executing Example Code




      SDRAM Controller Address Map and Register Definitions
                This section lists the SDRAM register address map and describes the registers.

                Related Information
                Introduction to the Hard Processor System on page 2-1
                Base addresses of all HPS modules

      SDRAM Controller Address Map
                Address map for the SDRAM Interface registers
                Base Address: 0xFFC20000

             SDRAM Controller Module

                   Register               Offset    Width Acces      Reset Value                  Description
                                                            s
             ctrlcfg on page 12-         0x5000       32      RW         0x0        Controller Configuration Register
             45

             dramtiming1 on page         0x5004       32      RW         0x0        DRAM Timings 1 Register
             12-48

             dramtiming2 on page         0x5008       32      RW         0x0        DRAM Timings 2 Register
             12-49

             dramtiming3 on page         0x500C       32      RW         0x0        DRAM Timings 3 Register
             12-50

             dramtiming4 on page         0x5010       32      RW         0x0        DRAM Timings 4 Register
             12-50

             lowpwrtiming on page        0x5014       32      RW         0x0        Lower Power Timing Register
             12-51

             dramodt on page 12-         0x5018       32      RW         0x0        ODT Control Register
             52



 SDRAM Controller Subsystem                                                                                  Altera Corporation

         Send Feedback
<!-- p.12-42 (pdf 811) -->
                                                                                                                  cv_5v4
    12-42      SDRAM Controller Address Map                                                                    2020.02.28

                     Register            Offset   Width Acces   Reset Value                Description
                                                          s
            dramaddrw on page 12-       0x502C     32    RW        0x0        DRAM Address Widths Register
            53

            dramifwidth on page         0x5030     32    RW        0x0        DRAM Interface Data Width
            12-54                                                             Register
            dramsts on page 12-         0x5038     32    RW        0x0        DRAM Status Register
            55

            dramintr on page 12-        0x503C     32    RW        0x0        ECC Interrupt Register
            56

            sbecount on page 12-        0x5040     32    RW        0x0        ECC Single Bit Error Count
            57                                                                Register
            dbecount on page 12-        0x5044     32    RW        0x0        ECC Double Bit Error Count
            58                                                                Register
            erraddr on page 12-         0x5048     32    RW        0x0        ECC Error Address Register
            58

            dropcount on page 12-       0x504C     32    RW        0x0        ECC Auto-correction Dropped
            59                                                                Count Register
            dropaddr on page 12-        0x5050     32    RW        0x0        ECC Auto-correction Dropped
            60                                                                Address Register
            lowpwreq on page 12-        0x5054     32    RW        0x0        Low Power Control Register
            60

            lowpwrack on page 12-       0x5058     32    RW        0x0        Low Power Acknowledge Register
            61

            staticcfg on page 12-       0x505C     32    RW        0x0        Static Configuration Register
            62

            ctrlwidth on page 12-       0x5060     32    RW        0x0        Memory Controller Width
            63                                                                Register
            portcfg on page 12-         0x507C     32    RW        0x0        Port Configuration Register
            64

            fpgaportrst on page         0x5080     32    RW        0x0        FPGA Ports Reset Control
            12-66                                                             Register
            protportdefault on          0x508C     32    RW        0x0        Memory Protection Port Default
            page 12-67                                                        Register
            protruleaddr on page        0x5090     32    RW        0x0        Memory Protection Address
            12-68                                                             Register
            protruleid on page          0x5094     32    RW        0x0        Memory Protection ID Register
            12-69

            protruledata on page        0x5098     32    RW        0x0        Memory Protection Rule Data
            12-70                                                             Register
            protrulerdwr on page        0x509C     32    RW        0x0        Memory Protection Rule Read-
            12-71                                                             Write Register



Altera Corporation                                                                        SDRAM Controller Subsystem

                                                                                                       Send Feedback
<!-- p.12-43 (pdf 812) -->
cv_5v4
2020.02.28                                                            SDRAM Controller Module Register Descriptions     12-43

                   Register                Offset    Width Acces       Reset Value                  Description
                                                             s
             mppriority on page           0x50AC       32      RW          0x0        Scheduler priority Register
             12-72

             remappriority on page        0x50E0       32      RW          0x0        Controller Command Pool
             12-73                                                                    Priority Remap Register


             Port Sum of Weight Register

                   Register                Offset    Width Acces       Reset Value                  Description
                                                             s
             mpweight_0_4 on page         0x50B0       32      RW          0x0        Port Sum of Weight Register[1/4]
             12-74

             mpweight_1_4 on page         0x50B4       32      RW          0x0        Port Sum of Weight Register[2/4]
             12-75

             mpweight_2_4 on page         0x50B8       32      RW          0x0        Port Sum of Weight Register[3/4]
             12-76

             mpweight_3_4 on page         0x50BC       32      RW          0x0        Port Sum of Weight Register[4/4]
             12-76


      SDRAM Controller Module Register Descriptions
                Address map for the SDRAM controller and multi-port front-end. All registers in this group reset to zero.
                Offset: 0x5000

                ctrlcfg on page 12-45
                The Controller Configuration Register determines the behavior of the controller.
                dramtiming1 on page 12-48
                This register implements JEDEC standardized timing parameters. It should be programmed in clock
                cycles, for the value specified by the memory vendor.
                dramtiming2 on page 12-49
                This register implements JEDEC standardized timing parameters. It should be programmed in clock
                cycles, for the value specified by the memory vendor.
                dramtiming3 on page 12-50
                This register implements JEDEC standardized timing parameters. It should be programmed in clock
                cycles, for the value specified by the memory vendor.
                dramtiming4 on page 12-50
                This register implements JEDEC standardized timing parameters. It should be programmed in clock
                cycles, for the value specified by the memory vendor.
                lowpwrtiming on page 12-51
                This register controls the behavior of the low power logic in the controller.




 SDRAM Controller Subsystem                                                                                    Altera Corporation

         Send Feedback
<!-- p.12-44 (pdf 813) -->
                                                                                                                        cv_5v4
    12-44      SDRAM Controller Module Register Descriptions                                                         2020.02.28

               dramodt on page 12-52
               This register controls which ODT pin asserts with chip select 0 (CS0) assertion and which ODT pin asserts
               with chip select 1 (CS1) assertion.
               dramaddrw on page 12-53
               This register configures the width of the various address fields of the DRAM. The values specified in this
               register must match the memory devices being used.
               dramifwidth on page 12-54
               This register controls the interface width of the SDRAM controller.
               dramsts on page 12-55
               This register provides the status of the calibration and ECC logic.
               dramintr on page 12-56
               This register can enable, disable and clear the SDRAM error interrupts.
               sbecount on page 12-57
               This register tracks the single-bit error count.
               dbecount on page 12-58
               This register tracks the double-bit error count.
               erraddr on page 12-58
               This register holds the address of the most recent ECC error.
               dropcount on page 12-59
               This register holds the address of the most recent ECC error.
               dropaddr on page 12-60
               This register holds the last dropped address.
               lowpwreq on page 12-60
               This register instructs the controller to put the DRAM into a power down state. Note that some commands
               are only valid for certain memory types.
               lowpwrack on page 12-61
               This register gives the status of the power down commands requested by the Low Power Control register.
               staticcfg on page 12-62
               This register controls configuration values which cannot be updated during active transfers. First configure
               the membl and eccn fields and then re-write these fields while setting the applycfg bit. The applycfg bit is
               write only.
               ctrlwidth on page 12-63
               This register controls the width of the physical DRAM interface.
               portcfg on page 12-64
               Each bit of the autopchen field maps to one of the control ports. If a port executes mostly sequential
               memory accesses, the corresponding autopchen bit should be 0. If the port has highly random accesses,
               then its autopchen bit should be set to 1.
               fpgaportrst on page 12-66
               This register implements functionality to allow the CPU to control when the MPFE will enable the ports to
               the FPGA fabric.




Altera Corporation                                                                               SDRAM Controller Subsystem

                                                                                                            Send Feedback
<!-- p.12-45 (pdf 814) -->
cv_5v4
2020.02.28                                                                                                         ctrlcfg     12-45

                   protportdefault on page 12-67
                   This register controls the default protection assignment for a port. Ports which have explicit rules which
                   define regions which are illegal to access should set the bits to pass by default. Ports which have explicit
                   rules which define legal areas should set the bit to force all transactions to fail. Leaving this register to all
                   zeros should be used for systems which do not desire any protection from the memory controller.
                   protruleaddr on page 12-68
                   This register is used to control the memory protection for port 0 transactions. Address ranges can either be
                   used to allow access to memory regions or disallow access to memory regions. If TrustZone is being used,
                   access can be enabled for protected transactions or disabled for unprotected transactions. The default state
                   of this register is to allow all access. Address values used for protection are only physical addresses.
                   protruleid on page 12-69
                   This register configures the AxID for a given protection rule.
                   protruledata on page 12-70
                   This register configures the protection memory characteristics of each protection rule.
                   protrulerdwr on page 12-71
                   This register is used to perform read and write operations to the internal protection table.
                   mppriority on page 12-72
                   This register is used to configure the DRAM burst operation scheduling.
                   remappriority on page 12-73
                   This register applies another level of port priority after a transaction is placed in the single port queue.
                   Port Sum of Weight Register Register Descriptions on page 12-74
                   This register is used to configure the DRAM burst operation scheduling.

             ctrlcfg
                 The Controller Configuration Register determines the behavior of the controller.


                        Module Instance                          Base Address                         Register Address
             sdr                                         0xFFC20000                     0xFFC25000


                   Offset: 0x5000
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.




 SDRAM Controller Subsystem                                                                                          Altera Corporation

         Send Feedback
<!-- p.12-46 (pdf 815) -->
                                                                                                                                  cv_5v4
    12-46         ctrlcfg                                                                                                      2020.02.28

                                                                  Bit Fields

            31         30     29       28   27   26     25     24         23     22      21    20   19       18         17      16

                            Reserved                  burst burst nodmp dqstr                       starvelimit
                                                      terme intre ins    ken
                                                                                                          RW 0x0
                                                         n     n
                                                                    RW    RW
                                                        RW    RW   0x0   0x0
                                                       0x0   0x0

            15         14     13       12   11   10      9      8          7     6       5     4    3         2         1       0

      reordere       gendb gensb cfg_ eccco eccen       addrorder                     membl                          memtype
          n             e     e  enabl rren
                                              RW         RW 0x0                       RW 0x0                         RW 0x0
                                   e_
        RW 0x0         RW    RW          RW  0x0
                                  ecc_
                      0x0   0x0         0x0
                                 code_
                                 overw
                                 rites
                                      RW
                                     0x0



            ctrlcfg Fields

            Bit                    Name                                    Description                            Access      Reset
            25       bursttermen                 Set to a one to enable the controller to issue burst              RW          0x0
                                                 terminate commands. This must only be set when the
                                                 DRAM memory type is LPDDR2.

            24       burstintren                 Set to a one to enable the controller to issue burst              RW          0x0
                                                 interrupt commands. This must only be set when the
                                                 DRAM memory type is LPDDR2.

            23       nodmpins                    Set to a one to enable DRAM operation if no DM pins               RW          0x0
                                                 are connected.

            22       dqstrken                    Enables DQS tracking in the PHY.                                  RW          0x0

        21:16        starvelimit                 Specifies the number of DRAM burst transactions an                RW          0x0
                                                 individual transaction will allow to reorder ahead of it
                                                 before its priority is raised in the memory controller.

            15       reorderen                   This bit controls whether the controller can re-order             RW          0x0
                                                 operations to optimize SDRAM bandwidth. It should
                                                 generally be set to a one.

            14       gendbe                      Enable the deliberate insertion of double bit errors in           RW          0x0
                                                 data written to memory. This should only be used for
                                                 testing purposes.

            13       gensbe                      Enable the deliberate insertion of single bit errors in           RW          0x0
                                                 data written to memory. This should only be used for
                                                 testing purposes.



Altera Corporation                                                                                       SDRAM Controller Subsystem

                                                                                                                     Send Feedback
<!-- p.12-47 (pdf 816) -->
cv_5v4
2020.02.28                                                                                             ctrlcfg    12-47

             Bit           Name                                  Description                           Access    Reset
             12    cfg_enable_ecc_code_   Set to a one to enable ECC overwrites. ECC                    RW        0x0
                   overwrites             overwrites occur when a correctable ECC error is
                                          seen and cause a new read/modify/write to be
                                          scheduled for that location to clear the ECC error.

             11    ecccorren              Enable auto correction of the read data returned              RW        0x0
                                          when single bit error is detected.

             10    eccen                  Enable the generation and checking of ECC. This bit           RW        0x0
                                          must only be set if the memory connected to the
                                          SDRAM interface is 24 or 40 bits wide. If you set this,
                                          you must clear the useeccasdata field in the staticcfg
                                          register.

             9:8   addrorder              This bit field selects the order for address interleaving.    RW        0x0
                                          Programming this field with different values gives
                                          different mappings between the AXI or Avalon-MM
                                          address and the SDRAM address. Program this field
                                          with the following binary values to select the
                                          ordering.

                                          Value      Description          Address Interleaving
                                          0x0     chip, row, bank,     Bank interleaved with no
                                                  column               rank (chip select)
                                                                       interleaving
                                          0x1     chip, bank, row,     No interleaving
                                                  column
                                          0x2     row, chip, bank,     Bank interleaved with
                                                  column               rank (chip select)
                                                                       interleaving
                                          0x3     reserved             N/A

                                          Intel recommends programming addrorder to 0x0 or
                                          0x2.

             7:3   membl                  Configures burst length as a static decimal value.            RW        0x0
                                          Legal values are valid for JEDEC allowed DRAM
                                          values for the DRAM selected in cfg_type. For DDR3,
                                          this should be programmed with 8 (binary "01000"),
                                          for DDR2 it can be either 4 or 8 depending on the
                                          exact DRAM chip. LPDDR2 can be programmed with
                                          4, 8, or 16 and LPDDR can be programmed with 2, 4,
                                          or 8. You must also program the membl field in the
                                          staticcfg register.




 SDRAM Controller Subsystem                                                                              Altera Corporation

         Send Feedback
<!-- p.12-48 (pdf 817) -->
                                                                                                                                                 cv_5v4
    12-48          dramtiming1                                                                                                                2020.02.28

            Bit                      Name                                        Description                                   Access        Reset
            2:0         memtype                         This bit field selects the memory type. This field can                  RW            0x0
                                                        be programmed with the following binary values:

                                                             Value                     Description
                                                        0x0           Reserved
                                                        0x1           Memory type is DDR2 SDRAM
                                                        0x2           Memory type is DDR3 SDRAM
                                                        0x3           reserved
                                                        0x4           Memory type is LPDDR2 SDRAM
                                                        0x5-0x7       Reserved



            dramtiming1
               This register implements JEDEC standardized timing parameters. It should be programmed in clock
               cycles, for the value specified by the memory vendor.


                         Module Instance                              Base Address                              Register Address
            sdr                                               0xFFC20000                       0xFFC25004


                   Offset: 0x5004
                   Access: RW

                                                                        Bit Fields

            31           30     29      28       27     26       25     24       23     22     21          20    19       18         17          16

                                        trfc                                                        tfaw                                  trrd
                                       RW 0x0                                                   RW 0x0                                    RW 0x0

            15           14     13      12       11     10       9      8        7      6       5          4      3        2         1           0

                 trrd                           tcl                                    tal                                      tcwl
             RW 0x0                            RW 0x0                                 RW 0x0                                   RW 0x0



            dramtiming1 Fields

            Bit                      Name                                        Description                                   Access        Reset
        31:24           trfc                            The refresh cycle timing parameter.                                     RW            0x0

        23:18           tfaw                            The four-activate window timing parameter.                              RW            0x0

        17:14           trrd                            The activate to activate, different banks timing                        RW            0x0
                                                        parameter.



Altera Corporation                                                                                                    SDRAM Controller Subsystem

                                                                                                                                  Send Feedback
<!-- p.12-49 (pdf 818) -->
cv_5v4
2020.02.28                                                                                                             dramtiming2          12-49

             Bit                     Name                                       Description                                      Access     Reset
         13:9         tcl                            Memory read latency.                                                         RW         0x0

             8:4      tal                            Memory additive latency.                                                     RW         0x0

             3:0      tcwl                           Memory write latency.                                                        RW         0x0



             dramtiming2
                This register implements JEDEC standardized timing parameters. It should be programmed in clock
                cycles, for the value specified by the memory vendor.


                        Module Instance                              Base Address                               Register Address
             sdr                                              0xFFC20000                           0xFFC25008


                   Offset: 0x5008
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                       Bit Fields

             31         30      29      28   27          26     25     24      23          22       21   20      19         18         17     16

                   Reserved                       twtr                               twr                              trp                    trcd
                                              RW 0x0                                RW 0x0                        RW 0x0                    RW 0x0

             15         14      13      12   11          10     9      8        7          6        5    4        3         2          1      0

                    trcd                                                                   trefi
                   RW 0x0                                                                  RW 0x0



             dramtiming2 Fields

             Bit                     Name                                       Description                                      Access     Reset
         28:25        twtr                           The write to read timing parameter.                                          RW         0x0

         24:21        twr                            The write recovery timing.                                                   RW         0x0

         20:17        trp                            The precharge to activate timing parameter.                                  RW         0x0

         16:13        trcd                           The activate to read/write timing parameter.                                 RW         0x0

         12:0         trefi                          The refresh interval timing parameter.                                       RW         0x0




 SDRAM Controller Subsystem                                                                                                        Altera Corporation

         Send Feedback
<!-- p.12-50 (pdf 819) -->
                                                                                                                                              cv_5v4
    12-50         dramtiming3                                                                                                              2020.02.28

            dramtiming3
               This register implements JEDEC standardized timing parameters. It should be programmed in clock
               cycles, for the value specified by the memory vendor.


                      Module Instance                              Base Address                               Register Address
            sdr                                             0xFFC20000                       0xFFC2500C


                  Offset: 0x500C
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                      Bit Fields

            31        30       29      28         27   26     25     24       23     22      21          20    19       18         17       16

                                           Reserved                                               tccd                             tmrd
                                                                                              RW 0x0                            RW 0x0

            15        14       13      12         11   10     9      8         7     6        5          4      3        2         1        0

         tmrd                               trc                                     tras                                      trtp
        RW 0x0                          RW 0x0                                     RW 0x0                                    RW 0x0



            dramtiming3 Fields

            Bit                     Name                                       Description                                   Access       Reset
        22:19        tccd                              The CAS to CAS delay time.                                             RW           0x0

        18:15        tmrd                              Mode register timing parameter.                                        RW           0x0

         14:9        trc                               The activate to activate timing parameter.                             RW           0x0

            8:4      tras                              The activate to precharge timing parameter.                            RW           0x0

            3:0      trtp                              The read to precharge timing parameter.                                RW           0x0



            dramtiming4
               This register implements JEDEC standardized timing parameters. It should be programmed in clock
               cycles, for the value specified by the memory vendor.


                      Module Instance                              Base Address                               Register Address
            sdr                                             0xFFC20000                       0xFFC25010




Altera Corporation                                                                                                  SDRAM Controller Subsystem

                                                                                                                                Send Feedback
<!-- p.12-51 (pdf 820) -->
cv_5v4
2020.02.28                                                                                                       lowpwrtiming       12-51

                   Offset: 0x5010
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                      Bit Fields

             31        30       29      28       27   26      25     24       23      22     21       20    19      18         17     16

                                      Reserved                                     minpwrsavecycles                 pwrdownexit
                                                                                       RW 0x0                            RW 0x0

             15        14       13      12       11   10      9      8         7       6      5       4      3      2          1      0

                            pwrdownexit                                                      selfrfshexit
                              RW 0x0                                                              RW 0x0



             dramtiming4 Fields

             Bit                     Name                                      Description                               Access     Reset
         23:20       minpwrsavecycles                 The minimum number of cycles to stay in a low                       RW         0x0
                                                      power state. This applies to both power down and
                                                      self-refresh and should be set to the greater of tPD
                                                      and tCKESR.

         19:10       pwrdownexit                      The power down exit cycles, tXPDLL.                                 RW         0x0

             9:0     selfrfshexit                     The self refresh exit cycles, tXS.                                  RW         0x0



             lowpwrtiming
                This register controls the behavior of the low power logic in the controller.


                       Module Instance                             Base Address                            Register Address
             sdr                                           0xFFC20000                        0xFFC25014


                   Offset: 0x5014
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.




 SDRAM Controller Subsystem                                                                                                Altera Corporation

         Send Feedback
<!-- p.12-52 (pdf 821) -->
                                                                                                                                           cv_5v4
    12-52         dramodt                                                                                                               2020.02.28

                                                                       Bit Fields

            31        30       29      28       27    26        25     24      23       22    21        20    19       18         17     16

                                                     Reserved                                                        clkdisablecycles
                                                                                                                            RW 0x0

            15        14       13      12       11    10        9      8        7       6      5        4      3        2         1      0

                                                                     autopdcycles
                                                                        RW 0x0



            lowpwrtiming Fields

            Bit                     Name                                        Description                                 Access     Reset
        19:16        clkdisablecycles                 Set to a the number of clocks after the execution of an                RW         0x0
                                                      self-refresh to stop the clock. This register is generally
                                                      set based on PHY design latency and should generally
                                                      not be changed.

         15:0        autopdcycles                     The number of idle clock cycles after which the                        RW         0x0
                                                      controller should place the memory into power-down
                                                      mode.


            dramodt
               This register controls which ODT pin asserts with chip select 0 (CS0) assertion and which ODT pin asserts
               with chip select 1 (CS1) assertion.


                      Module Instance                                Base Address                            Register Address
            sdr                                            0xFFC20000                         0xFFC25018


                  Offset: 0x5018
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                       Bit Fields

            31        30       29      28       27    26        25     24      23       22    21        20    19       18         17     16

                                                                       Reserved

            15        14       13      12       11    10        9      8        7       6      5        4      3        2         1      0

                                     Reserved                                       cfg_read_odt_chip               cfg_write_odt_chip
                                                                                         RW 0x0                             RW 0x0




Altera Corporation                                                                                                 SDRAM Controller Subsystem

                                                                                                                               Send Feedback
<!-- p.12-53 (pdf 822) -->
cv_5v4
2020.02.28                                                                                                          dramaddrw          12-53

              dramodt Fields

             Bit                 Name                                              Description                            Access      Reset
             7:4       cfg_read_odt_chip              This register controls which ODT pin is asserted during              RW          0x0
                                                      reads. Bits[5:4] select the ODT pin that asserts with CS0
                                                      and bits[7:6] select the ODT pin that asserts with CS1.
                                                      For example, a value of 0x9 asserts ODT[0] for
                                                      accesses CS0 and ODT[1] for accesses with CS1. This
                                                      field can be set to 0x1 is there is only one chip select
                                                      available.

             3:0       cfg_write_odt_chip             This register controls which ODT pin is asserted during              RW          0x0
                                                      writes. Bits[1:0] select the ODT pin that asserts with
                                                      CS0 and bits[3:2] select the ODT pin that asserts with
                                                      CS1. For example, a value of 0x9 asserts ODT[0] for
                                                      accesses CS0 and ODT[1] for accesses with CS1. This
                                                      field can be set to 0x1 is there is only one chip select
                                                      available.


              dramaddrw
                 This register configures the width of the various address fields of the DRAM. The values specified in this
                 register must match the memory devices being used.


                    Module Instance                       Base Address                                     Register Address
              sdr                                 0xFFC20000                            0xFFC2502C


                    Offset: 0x502C
                    Access: RW
                    Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                               software or hardware. Any area of the memory map that is not explicitly defined as a register
                               space or accessible memory is considered reserved.

                                                                        Bit Fields

         31          30     29       28      27      26    25      24         23       22        21   20      19     18        17       16

                                                                        Reserved

         15          14     13       12      11      10     9      8           7        6        5    4        3      2         1        0

                   csbits                 bankbits                        rowbits                                    colbits
                   RW 0x0                  RW 0x0                          RW 0x0                                    RW 0x0




 SDRAM Controller Subsystem                                                                                                   Altera Corporation

         Send Feedback
<!-- p.12-54 (pdf 823) -->
                                                                                                                          cv_5v4
    12-54         dramifwidth                                                                                          2020.02.28

            dramaddrw Fields

        Bit                    Name                                 Description                            Access    Reset
      15:13 csbits                           This field defines the number of chip select address bits.     RW         0x0
                                             Set this field to 0x0 for single chip select and to 0x1 for
                                             two chip selects.
                                             When this field is set to 0x1, you may use rank
                                             interleaved mode by programming the
                                             ctrlcfg.addrorder field to 0x2. If you are using a single
                                             rank memory interface (csbits=0x0), you may not
                                             enable the rank interleaved mode (ctrlcfg.addrorder
                                             must be set less than 0x2).
                                             When this field is set to 0x1 to enable dual ranks, the
                                             chip select (cs) bit of the incoming address is used to
                                             determine which chip select is active. When the chip
                                             select bit of the incoming address is 0, chip select 0
                                             becomes active. When the chip select bit of the
                                             incoming address is 1, chip select 1 becomes active.

      12:10 bankbits                         The number of bank address bits for the memory                 RW         0x0
                                             devices in your memory interface.

        9:5       rowbits                    The number of row address bits for the memory devices          RW         0x0
                                             in your memory interface.

        4:0       colbits                    The number of column address bits for the memory               RW         0x0
                                             devices in your memory interface.


            dramifwidth
               This register controls the interface width of the SDRAM controller.


                      Module Instance                       Base Address                        Register Address
            sdr                                     0xFFC20000                     0xFFC25030


                  Offset: 0x5030
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.




Altera Corporation                                                                                  SDRAM Controller Subsystem

                                                                                                              Send Feedback
<!-- p.12-55 (pdf 824) -->
cv_5v4
2020.02.28                                                                                                             dramsts      12-55

                                                                      Bit Fields

             31        30       29      28       27    26      25     24      23     22      21    20      19     18          17      16

                                                                      Reserved

             15        14       13      12       11    10      9      8        7     6        5    4        3      2          1       0

                                      Reserved                                                          ifwidth
                                                                                                        RW 0x0



             dramifwidth Fields

             Bit                     Name                                      Description                             Access      Reset
             7:0     ifwidth                          This register controls the width of the SDRAM                      RW          0x0
                                                      interface, including any bits used for ECC. For
                                                      example, for a 32-bit interface with ECC, program
                                                      this register to 0x28. The ctrlwidth register must
                                                      also be programmed.


             dramsts
                This register provides the status of the calibration and ECC logic.


                       Module Instance                              Base Address                          Register Address
             sdr                                             0xFFC20000                      0xFFC25038


                   Offset: 0x5038
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                      Bit Fields

             31        30       29      28       27    26      25     24      23     22      21    20      19     18          17      16

                                                                      Reserved

             15        14       13      12       11    10      9      8        7     6        5    4        3      2          1       0

                                                  Reserved                                        corrd dbeer sbeer calfa          calsucce
                                                                                                   rop    r     r     il              ss
                                                                                                   RW       RW     RW       RW      RW 0x0
                                                                                                  0x0      0x0    0x0      0x0




 SDRAM Controller Subsystem                                                                                               Altera Corporation

         Send Feedback
<!-- p.12-56 (pdf 825) -->
                                                                                                                                   cv_5v4
    12-56         dramintr                                                                                                      2020.02.28

            dramsts Fields

            Bit                     Name                                  Description                               Access     Reset
            4        corrdrop                    This bit is set to 1 when any auto-corrections have                 RW         0x0
                                                 been dropped.

            3        dbeerr                      This bit is set to 1 when any ECC double bit errors are             RW         0x0
                                                 detected.

            2        sbeerr                      This bit is set to 1 when any ECC single bit errors are             RW         0x0
                                                 detected.

            1        calfail                     This bit is set to 1 when the PHY is unable to                      RW         0x0
                                                 calibrate.

            0        calsuccess                  This bit will be set to 1 if the PHY was able to success‐           RW         0x0
                                                 fully calibrate.


            dramintr
               This register can enable, disable and clear the SDRAM error interrupts.


                       Module Instance                         Base Address                          Register Address
            sdr                                         0xFFC20000                      0xFFC2503C


                  Offset: 0x503C
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                 Bit Fields

            31        30       29      28   27    26      25     24      23     22      21    20      19       18         17     16

                                                                 Reserved

            15        14       13      12   11    10      9      8        7     6        5    4        3        2         1      0

                                             Reserved                                        intrc corrd dbema sbema           intren
                                                                                               lr  ropma   sk    sk
                                                                                                                               RW 0x0
                                                                                                     sk
                                                                                               RW          RW    RW
                                                                                              0x0    RW   0x0   0x0
                                                                                                    0x0




Altera Corporation                                                                                         SDRAM Controller Subsystem

                                                                                                                       Send Feedback
<!-- p.12-57 (pdf 826) -->
cv_5v4
2020.02.28                                                                                                        sbecount       12-57

             dramintr Fields

             Bit                     Name                                     Description                             Access     Reset
             4       intrclr                          Writing to this self-clearing bit clears the interrupt           RW         0x0
                                                      signal. Writing to this bit also clears the error count
                                                      and error address registers: sbecount, dbecount,
                                                      dropcount, erraddr, and dropaddr.

             3       corrdropmask                     Set this bit to a one to mask interrupts for an ECC              RW         0x0
                                                      correction write back needing to be dropped. This
                                                      indicates a burst of memory errors in a short period
                                                      of time.

             2       dbemask                          Mask the double bit error interrupt.                             RW         0x0

             1       sbemask                          Mask the single bit error interrupt.                             RW         0x0

             0       intren                           Enable the interrupt output.                                     RW         0x0



             sbecount
                This register tracks the single-bit error count.


                       Module Instance                            Base Address                           Register Address
             sdr                                           0xFFC20000                       0xFFC25040


                   Offset: 0x5040
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                     Bit Fields

             31        30       29      28       27   26     25      24      23     22      21    20      19     18         17     16

                                                                     Reserved

             15        14       13      12       11   10      9      8        7      6       5    4        3     2          1      0

                                      Reserved                                                         count
                                                                                                       RW 0x0




 SDRAM Controller Subsystem                                                                                             Altera Corporation

         Send Feedback
<!-- p.12-58 (pdf 827) -->
                                                                                                                                      cv_5v4
    12-58         dbecount                                                                                                         2020.02.28

            sbecount Fields

            Bit                     Name                                     Description                               Access     Reset
            7:0      count                           Reports the number of single bit errors that have                  RW         0x0
                                                     occurred since the status register counters were last
                                                     cleared.


            dbecount
               This register tracks the double-bit error count.


                      Module Instance                            Base Address                           Register Address
            sdr                                           0xFFC20000                       0xFFC25044


                  Offset: 0x5044
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                    Bit Fields

            31        30       29      28       27   26     25     24       23     22      21    20      19       18         17     16

                                                                   Reserved

            15        14       13      12       11   10      9      8        7     6        5    4        3        2         1      0

                                     Reserved                                                         count
                                                                                                      RW 0x0



            dbecount Fields

            Bit                     Name                                     Description                               Access     Reset
            7:0      count                           Reports the number of double bit errors that have                  RW         0x0
                                                     occurred since the status register counters were last
                                                     cleared.


            erraddr
                This register holds the address of the most recent ECC error.


                      Module Instance                            Base Address                           Register Address
            sdr                                           0xFFC20000                       0xFFC25048




Altera Corporation                                                                                            SDRAM Controller Subsystem

                                                                                                                          Send Feedback
<!-- p.12-59 (pdf 828) -->
cv_5v4
2020.02.28                                                                                                        dropcount        12-59

                   Offset: 0x5048
                   Access: RW

                                                                     Bit Fields

             31        30       29      28       27   26     25     24          23    22      21    20      19     18         17     16

                                                                         addr
                                                                     RW 0x0

             15        14       13      12       11   10     9      8           7     6        5    4        3     2          1      0

                                                                         addr
                                                                     RW 0x0



             erraddr Fields

             Bit                     Name                                       Description                             Access     Reset
         31:0        addr                             The address of the most recent ECC error.                          RW         0x0

                                                      Note: For a 32-bit interface, ECC is calculated across
                                                            a span of 8 bytes, meaning the error address is
                                                            a multiple of 8 bytes (4 bytes*2 burst length).
                                                            To find the byte address of the word that
                                                            contains the error, you must multiply the value
                                                            in the erraddr register by 8.


             dropcount
                This register holds the address of the most recent ECC error.


                       Module Instance                            Base Address                             Register Address
             sdr                                           0xFFC20000                         0xFFC2504C


                   Offset: 0x504C
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                     Bit Fields

             31        30       29      28       27   26     25     24          23    22      21    20      19     18         17     16

                                                                    Reserved

             15        14       13      12       11   10     9      8           7     6        5    4        3     2          1      0

                                      Reserved                                                     corrdropcount
                                                                                                         RW 0x0



 SDRAM Controller Subsystem                                                                                               Altera Corporation

         Send Feedback
<!-- p.12-60 (pdf 829) -->
                                                                                                                                  cv_5v4
    12-60         dropaddr                                                                                                     2020.02.28

            dropcount Fields

            Bit                     Name                                 Description                               Access     Reset
            7:0      corrdropcount               This gives the count of the number of ECC write back               RW         0x0
                                                 transactions dropped due to the internal FIFO
                                                 overflowing.


            dropaddr
               This register holds the last dropped address.


                      Module Instance                        Base Address                           Register Address
            sdr                                       0xFFC20000                       0xFFC25050


                  Offset: 0x5050
                  Access: RW

                                                                Bit Fields

            31        30       29      28   27   26     25     24       23     22      21    20      19       18         17     16

                                                             corrdropaddr
                                                                RW 0x0

            15        14       13      12   11   10      9      8        7     6        5    4        3        2         1      0

                                                             corrdropaddr
                                                                RW 0x0



            dropaddr Fields

            Bit                     Name                                 Description                               Access     Reset
         31:0        corrdropaddr                This register gives the last address which was                     RW         0x0
                                                 dropped.


            lowpwreq
               This register instructs the controller to put the DRAM into a power down state. Note that some commands
               are only valid for certain memory types.


                      Module Instance                        Base Address                           Register Address
            sdr                                       0xFFC20000                       0xFFC25054


                  Offset: 0x5054



Altera Corporation                                                                                        SDRAM Controller Subsystem

                                                                                                                      Send Feedback
<!-- p.12-61 (pdf 830) -->
cv_5v4
2020.02.28                                                                                                        lowpwrack        12-61

                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                      Bit Fields

             31        30       29      28    27        26     25     24      23     22       21    20     19     18         17      16

                                                                      Reserved

             15        14       13      12    11        10     9      8        7     6        5     4       3      2         1       0

                                             Reserved                                        selfrfshmas selfr deeppwrdnma        deeppwrd
                                                                                                  k      shreq      sk              nreq
                                                                                               RW 0x0       RW     RW 0x0         RW 0x0
                                                                                                           0x0



             lowpwreq Fields

             Bit                     Name                                      Description                             Access     Reset
             5:4     selfrfshmask                   Write a one to each bit of this field to have a self                RW          0x0
                                                    refresh request apply to both chips.

             3       selfrshreq                     Write a one to this bit to request the RAM be put into              RW          0x0
                                                    a self refresh state. This bit is treated as a static value
                                                    so the RAM will remain in self-refresh as long as this
                                                    register bit is set to a one. This power down mode can
                                                    be selected for all DRAMs supported by the
                                                    controller.

             2:1     deeppwrdnmask                  Write ones to this register to select which DRAM chip               RW          0x0
                                                    selects will be powered down. Typical usage is to set
                                                    both of these bits when deeppwrdnreq is set but the
                                                    controller does support putting a single chip into deep
                                                    power down and keeping the other chip running.

             0       deeppwrdnreq                   Write a one to this bit to request a deep power down.               RW          0x0
                                                    This bit should only be written with LPDDR2
                                                    DRAMs, DDR3 DRAMs do not support deep power
                                                    down.


             lowpwrack
                This register gives the status of the power down commands requested by the Low Power Control register.


                       Module Instance                              Base Address                          Register Address
             sdr                                             0xFFC20000                      0xFFC25058




 SDRAM Controller Subsystem                                                                                              Altera Corporation

         Send Feedback
<!-- p.12-62 (pdf 831) -->
                                                                                                                                   cv_5v4
    12-62         staticcfg                                                                                                     2020.02.28

                  Offset: 0x5058
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                 Bit Fields

            31         30      29      28   27   26      25      24      23     22      21    20     19       18         17      16

                                                                 Reserved

            15         14      13      12   11   10      9       8        7     6       5     4       3        2         1       0

                                                      Reserved                                                       selfr    deeppwrd
                                                                                                                     fshac      nack
                                                                                                                       k
                                                                                                                              RW 0x0
                                                                                                                       RW
                                                                                                                      0x0



            lowpwrack Fields

            Bit                     Name                                  Description                              Access     Reset
            1        selfrfshack                 This bit is a one to indicate that the controller is in a          RW          0x0
                                                 self-refresh state.

            0        deeppwrdnack                This bit is set to a one after a deep power down has               RW          0x0
                                                 been executed


            staticcfg
                This register controls configuration values which cannot be updated during active transfers. First configure
                the membl and eccn fields and then re-write these fields while setting the applycfg bit. The applycfg bit is
                write only.


                       Module Instance                                 Base Address                          Register Address
            sdr                                       0xFFC20000                                     0xFFC2505C


                  Offset: 0x505C
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.




Altera Corporation                                                                                        SDRAM Controller Subsystem

                                                                                                                      Send Feedback
<!-- p.12-63 (pdf 832) -->
cv_5v4
2020.02.28                                                                                                       ctrlwidth          12-63

                                                                    Bit Fields

             31        30       29      28   27    26        25     24      23     22      21    20      19     18         17        16

                                                                    Reserved

             15        14       13      12   11    10        9      8        7     6        5    4        3     2          1            0

                                                  Reserved                                              apply useec             membl
                                                                                                         cfg casda
                                                                                                                                RW 0x0
                                                                                                                ta
                                                                                                          RW
                                                                                                         0x0    RW
                                                                                                               0x0



             staticcfg Fields

             Bit                     Name                                    Description                             Access        Reset
             3       applycfg                      Write with this bit set to apply all the settings loaded           RW            0x0
                                                   in SDR registers to the memory interface. This bit is
                                                   write-only and always returns 0 if read.

             2       useeccasdata                  This field allows the FPGA ports to directly access the            RW            0x0
                                                   extra data bits that are normally used to hold the ECC
                                                   code. The interface width must be set to 24 or 40 in
                                                   the dramifwidth register. If you set this, you must
                                                   clear the eccen field in the ctrlcfg register.

             1:0     membl                         This field specifies the DRAM burst length. The                    RW            0x0
                                                   following encodings set the burst length:
                                                   •    0x0= Burst length of 2 clocks
                                                   •    0x1= Burst length of 4 clocks
                                                   •    0x2= Burst length of 8 clocks
                                                   •    0x3= Burst length of 16 clocks
                                                   If you program the this field, you must also set the
                                                   membl field in the ctrlcfg register.


             ctrlwidth
                 This register controls the width of the physical DRAM interface.


                       Module Instance                            Base Address                          Register Address
             sdr                                         0xFFC20000                        0xFFC25060


                   Offset: 0x5060
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.


 SDRAM Controller Subsystem                                                                                            Altera Corporation

         Send Feedback
<!-- p.12-64 (pdf 833) -->
                                                                                                                                       cv_5v4
    12-64         portcfg                                                                                                           2020.02.28

                                                                  Bit Fields

            31        30       29      28   27   26      25       24      23     22      21   20       19       18         17        16

                                                                  Reserved

            15        14       13      12   11   10      9        8        7      6      5    4         3        2         1          0

                                                       Reserved                                                                ctrlwidth
                                                                                                                                RW 0x0



            ctrlwidth Fields

            Bit                     Name                                   Description                               Access        Reset
            1:0      ctrlwidth                   This field specifies the SDRAM controller interface                  RW            0x0
                                                 width:

                                                 Value                         Description
                                                 0x0     8-bit interface width
                                                 0x1     16-bit (no ECC) or 24-bit (ECC enabled)
                                                         interface width
                                                 0x2     32-bit (no ECC) or 40-bit (ECC enabled)
                                                         interface width

                                                 Additionally, you must program the dramifwidth
                                                 register.


            portcfg
               Each bit of the autopchen field maps to one of the control ports. If a port executes mostly sequential
               memory accesses, the corresponding autopchen bit should be 0. If the port has highly random accesses,
               then its autopchen bit should be set to 1.


                  Module Instance                     Base Address                                 Register Address
            sdr                             0xFFC20000                           0xFFC2507C


                  Offset: 0x507C
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.




Altera Corporation                                                                                          SDRAM Controller Subsystem

                                                                                                                        Send Feedback
<!-- p.12-65 (pdf 834) -->
cv_5v4
2020.02.28                                                                                                        portcfg      12-65

                                                                 Bit Fields

         31        30    29      28   27    26     25       24         23       22        21   20   19      18        17        16

                                           Reserved                                                              autopchen
                                                                                                                  RW 0x0

         15        14    13      12   11    10      9       8           7        6        5    4    3       2         1          0

                        autopchen                           Reserved                                portprotocol
                          RW 0x0                                                                         RO 0x0



              portcfg Fields

         Bit                  Name                                   Description                           Access            Reset
       19:10 autopchen                     Auto-Precharge Enable: One bit is assigned to each                RW               0x0
                                           control port. For each bit, the encodings are as
                                           follows:

                                           Value                            Description
                                           0x0     The controller requests an automatic
                                                   precharge following a bus command
                                                   completion (close the row automatically)
                                           0x1     The controller attempts to keep a row open.
                                                   All active ports with random dominated
                                                   operations should set the autopchen bit to
                                                   1.

                                           The bits in this field correspond to the control ports
                                           as follows:

                                           Bit 9        CPU write
                                           Bit 8        L3 write
                                           Bit 7        CPU read
                                           Bit 6        L3 read
                                           Bit 5        FPGA-to-SDRAM port 5
                                           Bit 4        FPGA-to-SDRAM port 4
                                           Bit 3        FPGA-to-SDRAM port 3
                                           Bit 2        FPGA-to-SDRAM port 2
                                           Bit 1        FPGA-to-SDRAM port 1
                                           Bit 0        FPGA-to-SDRAM port 0




 SDRAM Controller Subsystem                                                                                          Altera Corporation

         Send Feedback
<!-- p.12-66 (pdf 835) -->
                                                                                                                            cv_5v4
    12-66         fpgaportrst                                                                                            2020.02.28

         Bit                    Name                               Description                          Access        Reset
        5:0       portprotocol               Port Protocol: You can read this field to determine          RO           0x0
                                             the protocol configuration of each of the FPGA-to-
                                             SDRAM ports. The bits in this field correspond to
                                             the control ports as follows:

                                              Bit 5     FPGA-to-SDRAM port 5
                                              Bit 4     FPGA-to-SDRAM port 4
                                              Bit 3     FPGA-to-SDRAM port 3
                                              Bit 2     FPGA-to-SDRAM port 2
                                              Bit 1     FPGA-to-SDRAM port 1
                                              Bit 0     FPGA-to-SDRAM port 0

                                             When you read the corresponding port bit after the
                                             FPGA has been configured, it will have one of the
                                             following values:

                                               Value           Protocol Configuration Type
                                              0x1       AXI (reset value for all ports)
                                              0x0       Avalon-MM

                                             Note: The value in this field is only valid after the
                                                   fabric has been configured.
                                             Note: The AXI protocol requires both a read and a
                                                   write port. Therefore, you must ensure that
                                                   AXI ports are allocated in the pairs (port 0,
                                                   port 1), (port 2, port 3), and (port 4, port 5).
                                             Aside from the requirement noted above, AXI and
                                             Avalon-MM ports can be mixed freely.


            fpgaportrst
               This register implements functionality to allow the CPU to control when the MPFE will enable the ports to
               the FPGA fabric.


                       Module Instance                      Base Address                         Register Address
            sdr                                       0xFFC20000                   0xFFC25080


                  Offset: 0x5080
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.



Altera Corporation                                                                                    SDRAM Controller Subsystem

                                                                                                                 Send Feedback
<!-- p.12-67 (pdf 836) -->
cv_5v4
2020.02.28                                                                                                   protportdefault      12-67

                                                                  Bit Fields

             31         30      29      28   27    26     25     24       23       22     21    20      19        18         17     16

                                                                 Reserved

             15         14      13      12   11    10     9       8        7       6       5    4        3        2          1      0

             Reserved                                                          portrstn
                                                                                RW 0x0



             fpgaportrst Fields

             Bit                     Name                                  Description                                 Access     Reset
         13:0        portrstn                     This register should be written to with a 1 to enable                 RW         0x0
                                                  the selected FPGA port to exit reset. Writing a bit to a
                                                  zero will stretch the port reset until the register is
                                                  written. Read data ports are connected to bits 3:0,
                                                  with read data port 0 at bit 0 to read data port 3 at bit
                                                  3. Write data ports 0 to 3 are mapped to 4 to 7, with
                                                  write data port 0 connected to bit 4 to write data port
                                                  3 at bit 7. Command ports are connected to bits 8 to
                                                  13, with command port 0 at bit 8 to command port 5
                                                  at bit 13. Expected usage would be to set all the bits at
                                                  the same time but setting some bits to a zero and
                                                  others to a one is supported.


             protportdefault
                This register controls the default protection assignment for a port. Ports which have explicit rules which
                define regions which are illegal to access should set the bits to pass by default. Ports which have explicit
                rules which define legal areas should set the bit to force all transactions to fail. Leaving this register to all
                zeros should be used for systems which do not desire any protection from the memory controller.


                        Module Instance                        Base Address                            Register Address
             sdr                                        0xFFC20000                        0xFFC2508C


                   Offset: 0x508C
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.




 SDRAM Controller Subsystem                                                                                              Altera Corporation

         Send Feedback
<!-- p.12-68 (pdf 837) -->
                                                                                                                                   cv_5v4
    12-68         protruleaddr                                                                                                  2020.02.28

                                                                Bit Fields

            31        30       29      28   27   26      25     24      23     22      21      20     19       18         17     16

                                                                Reserved

            15        14       13      12   11   10      9      8        7     6        5      4       3        2         1      0

                           Reserved                                                     portdefault
                                                                                            RW 0x0



            protportdefault Fields

            Bit                     Name                                 Description                                Access     Reset
            9:0      portdefault                 Determines the default action for specified transac‐                RW         0x0
                                                 tions. When a bit is zero, the specified access is
                                                 allowed by default. When a bit is one, the specified
                                                 access is denied by default.

                                                 Bit 9    CPU write
                                                 Bit 8    L3 write
                                                 Bit 7    CPU read
                                                 Bit 6    L3 read
                                                 Bit 5    Access to FPGA-to-SDRAM port 5
                                                 Bit 4    Access to FPGA-to-SDRAM port 4
                                                 Bit 3    Access to FPGA-to-SDRAM port 3
                                                 Bit 2    Access to FPGA-to-SDRAM port 2
                                                 Bit 1    Access to FPGA-to-SDRAM port 1
                                                 Bit 0    Access to FPGA-to-SDRAM port 0



            protruleaddr
               This register is used to control the memory protection for port 0 transactions. Address ranges can either be
               used to allow access to memory regions or disallow access to memory regions. If TrustZone is being used,
               access can be enabled for protected transactions or disabled for unprotected transactions. The default state
               of this register is to allow all access. Address values used for protection are only physical addresses.


                       Module Instance                        Base Address                           Register Address
            sdr                                       0xFFC20000                       0xFFC25090


                  Offset: 0x5090
                  Access: RW




Altera Corporation                                                                                         SDRAM Controller Subsystem

                                                                                                                       Send Feedback
<!-- p.12-69 (pdf 838) -->
cv_5v4
2020.02.28                                                                                                        protruleid      12-69

                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                    Bit Fields

             31        30       29      28       27   26     25     24      23     22      21     20       19     18         17     16

                                      Reserved                                                         highaddr
                                                                                                        RW 0x0

             15        14       13      12       11   10     9      8        7     6        5     4        3      2          1      0

                     highaddr                                                           lowaddr
                      RW 0x0                                                            RW 0x0



             protruleaddr Fields

             Bit                     Name                                    Description                               Access     Reset
         23:12       highaddr                         Upper 12 bits of the address for a check. Address is              RW         0x0
                                                      compared to be greater than or equal to the address of
                                                      a transaction. Note that since AXI transactions
                                                      cannot cross a 4K byte boundary, the transaction start
                                                      and transaction end address must also fall within the
                                                      same 1MByte block pointed to by this address pointer.

         11:0        lowaddr                          Lower 12 bits of the address for a check. Address is              RW         0x0
                                                      compared to be less than or equal to the address of a
                                                      transaction. Note that since AXI transactions cannot
                                                      cross a 4K byte boundary, the transaction start and
                                                      transaction end address must also fall within the same
                                                      1MByte block pointed to by this address pointer.


             protruleid
                This register configures the AxID for a given protection rule.


                       Module Instance                            Base Address                           Register Address
             sdr                                           0xFFC20000                      0xFFC25094


                   Offset: 0x5094
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.




 SDRAM Controller Subsystem                                                                                              Altera Corporation

         Send Feedback
<!-- p.12-70 (pdf 839) -->
                                                                                                                                           cv_5v4
    12-70         protruledata                                                                                                          2020.02.28

                                                                    Bit Fields

            31         30      29      28       27   26     25     24       23     22      21    20      19       18          17         16

                                     Reserved                                                         highid
                                                                                                      RW 0x0

            15         14      13      12       11   10      9      8        7     6        5    4        3        2          1          0

                     highid                                                             lowid
                     RW 0x0                                                             RW 0x0



            protruleid Fields

            Bit                     Name                                     Description                               Access          Reset
        23:12        highid                          AxID for the protection rule. Incoming AxID needs                   RW             0x0
                                                     to be less than or equal to this value. For all AxIDs
                                                     from a port, AxID high should be programmed to all
                                                     ones.

         11:0        lowid                           AxID for the protection rule. Incoming AxID needs                   RW             0x0
                                                     to be greater than or equal to this value. For all AxIDs
                                                     from a port, AxID high should be programmed to all
                                                     ones.


            protruledata
               This register configures the protection memory characteristics of each protection rule.


                       Module Instance                           Base Address                           Register Address
            sdr                                           0xFFC20000                       0xFFC25098


                  Offset: 0x5098
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                    Bit Fields

            31         30      29      28       27   26     25     24       23     22      21    20      19       18          17         16

                                                                   Reserved

            15         14      13      12       11   10      9      8        7     6        5    4        3        2          1          0

            Reserved         ruler                                 portmask                                      valid             security
                             esult                                                                                rule
                                                                    RW 0x0                                                          RW 0x0
                                RW                                                                                 RW
                               0x0                                                                                0x0




Altera Corporation                                                                                            SDRAM Controller Subsystem

                                                                                                                          Send Feedback
<!-- p.12-71 (pdf 840) -->
cv_5v4
2020.02.28                                                                                               protrulerdwr     12-71

             protruledata Fields

             Bit                Name                                    Description                            Access    Reset
             13      ruleresult                 Set this bit to a one to force a protection failure, zero       RW        0x0
                                                to allow the access the succeed

         12:3        portmask                   The bits in this field determine which ports the rule           RW        0x0
                                                applies to. If a port's bit is set, the rule applies to that
                                                port; if the bit is clear, the rule does not apply. The bits
                                                in this field correspond to the control ports as follows:

                                                 Bit 9      CPU write
                                                 Bit 8      L3 write
                                                 Bit 7      CPU read
                                                 Bit 6      L3 read
                                                 Bit 5      FPGA-to-SDRAM port 5
                                                 Bit 4      FPGA-to-SDRAM port 4
                                                 Bit 3      FPGA-to-SDRAM port 3
                                                 Bit 2      FPGA-to-SDRAM port 2
                                                 Bit 1      FPGA-to-SDRAM port 1
                                                 Bit 0      FPGA-to-SDRAM port 0

                                                &
             2       validrule                  Set to bit to a one to make a rule valid, set to a zero to      RW        0x0
                                                invalidate a rule.

             1:0     security                   Valid security field encodings are:                             RW        0x0

                                                    Value                     Description
                                                 0x0         Rule applies to secure transactions
                                                 0x1         Rule applies to non-secure transactions
                                                 0x2 or 0x3 Rule applies to secure and non-secure
                                                            transactions



             protrulerdwr
                This register is used to perform read and write operations to the internal protection table.


                       Module Instance                       Base Address                          Register Address
             sdr                                       0xFFC20000                     0xFFC2509C


                   Offset: 0x509C

 SDRAM Controller Subsystem                                                                                      Altera Corporation

         Send Feedback
<!-- p.12-72 (pdf 841) -->
                                                                                                                                        cv_5v4
    12-72         mppriority                                                                                                         2020.02.28

                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                      Bit Fields

            31        30       29      28       27    26     25      24       23     22      21    20      19       18         17     16

                                                                     Reserved

            15        14       13      12       11    10      9      8         7     6        5    4        3        2         1      0

                                           Reserved                                readr write                    ruleoffset
                                                                                    ule   rule
                                                                                                                    RW 0x0
                                                                                     RW       RW
                                                                                    0x0      0x0



            protrulerdwr Fields

            Bit                     Name                                       Description                               Access     Reset
            6        readrule                         Write to this bit to have the memory_prot_data                      RW         0x0
                                                      register loaded with the value from the internal
                                                      protection table at offset. Table value will be loaded
                                                      before a rdy is returned so read data from the register
                                                      will be correct for any follow-on reads to the
                                                      memory_prot_data register.

            5        writerule                        Write to this bit to have the memory_prot_data                      RW         0x0
                                                      register to the table at the offset specified by port_
                                                      offset. Bit automatically clears after a single cycle and
                                                      the write operation is complete.

            4:0      ruleoffset                       This field defines which of the 20 rules in the                     RW         0x0
                                                      protection table you want to read or write.


            mppriority
              This register is used to configure the DRAM burst operation scheduling.


                       Module Instance                            Base Address                            Register Address
            sdr                                            0xFFC20000                        0xFFC250AC


                  Offset: 0x50AC
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.



Altera Corporation                                                                                              SDRAM Controller Subsystem

                                                                                                                            Send Feedback
<!-- p.12-73 (pdf 842) -->
cv_5v4
2020.02.28                                                                                                      remappriority      12-73

                                                                     Bit Fields

             31         30      29      28       27   26     25      24      23      22     21    20      19       18         17     16

             Reserved                                                        userpriority
                                                                                  RW 0x0

             15         14      13      12       11   10      9      8        7      6       5    4        3        2         1      0

                                                                  userpriority
                                                                      RW 0x0



             mppriority Fields

             Bit                     Name                                     Description                               Access     Reset
         29:0        userpriority                     User Priority: This field sets the absolute user priority          RW         0x0
                                                      of each port, which is represented as a 3-bit value. 0x0
                                                      is the lowest priority and 0x7 is the highest priority.
                                                      Port 0 is configured by programming
                                                      userpriority[2:0], port 1 is configured by
                                                      programming userpriority[5:3], port 2 is
                                                      configured by programming userpriority[8:6],
                                                      and so on.


             remappriority
                This register applies another level of port priority after a transaction is placed in the single port queue.


                        Module Instance                           Base Address                           Register Address
             sdr                                           0xFFC20000                       0xFFC250E0


                   Offset: 0x50E0
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                     Bit Fields

             31         30      29      28       27   26     25      24      23      22     21    20      19       18         17     16

                                                                     Reserved

             15         14      13      12       11   10      9      8        7      6       5    4        3        2         1      0

                                      Reserved                                                   priorityremap
                                                                                                       RW 0x0




 SDRAM Controller Subsystem                                                                                               Altera Corporation

         Send Feedback
<!-- p.12-74 (pdf 843) -->
                                                                                                                                 cv_5v4
    12-74         Port Sum of Weight Register Register Descriptions                                                           2020.02.28

            remappriority Fields

            Bit                  Name                                      Description                             Access    Reset
            7:0      priorityremap                  Each bit of this field represents a priority level. If bit N    RW        0x0
                                                    in the priorityremap field is set, then any port
                                                    transaction with absolute user priority of N jumps to
                                                    the front of the single port queue and is serviced
                                                    ahead of any transactions in the queue. For example,
                                                    if bit 5 is set in the priorityremap field of the
                                                    remappriority register, then any port transaction
                                                    with a userpriority value of 0x5 in the mppriority
                                                    register is serviced ahead of any other transaction
                                                    already in the single port queue.


            Port Sum of Weight Register Register Descriptions
               This register is used to configure the DRAM burst operation scheduling.
                  Offset: 0xb0

                  mpweight_0_4 on page 12-74
                  This register is used to configure the DRAM burst operation scheduling.
                  mpweight_1_4 on page 12-75
                  This register is used to configure the DRAM burst operation scheduling.
                  mpweight_2_4 on page 12-76
                  This register is used to configure the DRAM burst operation scheduling.
                  mpweight_3_4 on page 12-76
                  This register is used to configure the DRAM burst operation scheduling.

            mpweight_0_4
              This register is used to configure the DRAM burst operation scheduling.


                       Module Instance                           Base Address                          Register Address
            sdr                                          0xFFC20000                      0xFFC250B0


                  Offset: 0x50B0
                  Access: RW




Altera Corporation                                                                                         SDRAM Controller Subsystem

                                                                                                                      Send Feedback
<!-- p.12-75 (pdf 844) -->
cv_5v4
2020.02.28                                                                                                    mpweight_1_4           12-75

                                                                    Bit Fields

             31        30       29      28   27   26      25       24       23     22      21    20      19      18         17        16

                                                               staticweight_31_0
                                                                    RW 0x0

             15        14       13      12   11   10      9        8         7     6        5    4        3       2         1         0

                                                               staticweight_31_0
                                                                    RW 0x0



             mpweight_0_4 Fields

             Bit                     Name                                    Description                              Access        Reset
         31:0        staticweight_31_0            Set static weight of the port. Each port is programmed               RW            0x0
                                                  with a 5 bit value. Port 0 is bits 4:0, port 1 is bits 9:5,
                                                  up to port 9 being bits 49:45


             mpweight_1_4
               This register is used to configure the DRAM burst operation scheduling.


                       Module Instance                           Base Address                           Register Address
             sdr                                       0xFFC20000                          0xFFC250B4


                   Offset: 0x50B4
                   Access: RW

                                                                    Bit Fields

             31        30       29      28   27   26      25       24       23     22      21    20      19      18         17        16

                                                  sumofweights_13_0                                                      staticweight_
                                                                                                                             49_32
                                                        RW 0x0
                                                                                                                                 RW 0x0

             15        14       13      12   11   10      9        8         7     6        5    4        3       2         1         0

                                                              staticweight_49_32
                                                                    RW 0x0




 SDRAM Controller Subsystem                                                                                             Altera Corporation

         Send Feedback
<!-- p.12-76 (pdf 845) -->
                                                                                                                                    cv_5v4
    12-76         mpweight_2_4                                                                                                   2020.02.28

            mpweight_1_4 Fields

            Bit                     Name                                   Description                               Access     Reset
        31:18        sumofweights_13_0           Set the sum of static weights for particular user                    RW         0x0
                                                 priority. This register is used as part of the deficit
                                                 round robin implementation. It should be set to the
                                                 sum of the weights for the ports

         17:0        staticweight_49_32          Set static weight of the port. Each port is programmed               RW         0x0
                                                 with a 5 bit value. Port 0 is bits 4:0, port 1 is bits 9:5,
                                                 up to port 9 being bits 49:45


            mpweight_2_4
              This register is used to configure the DRAM burst operation scheduling.


                      Module Instance                          Base Address                           Register Address
            sdr                                       0xFFC20000                         0xFFC250B8


                  Offset: 0x50B8
                  Access: RW

                                                                  Bit Fields

            31        30       29      28   27   26      25      24       23     22      21    20      19       18         17     16

                                                             sumofweights_45_14
                                                                   RW 0x0

            15        14       13      12   11   10      9        8        7      6       5    4        3        2         1      0

                                                             sumofweights_45_14
                                                                  RW 0x0



            mpweight_2_4 Fields

            Bit                     Name                                   Description                               Access     Reset
         31:0        sumofweights_45_14          Set the sum of static weights for particular user                    RW         0x0
                                                 priority. This register is used as part of the deficit
                                                 round robin implementation. It should be set to the
                                                 sum of the weights for the ports


            mpweight_3_4
              This register is used to configure the DRAM burst operation scheduling.




Altera Corporation                                                                                          SDRAM Controller Subsystem

                                                                                                                        Send Feedback
<!-- p.12-77 (pdf 846) -->
cv_5v4
2020.02.28                                                                                                   mpweight_3_4           12-77

                       Module Instance                          Base Address                           Register Address
             sdr                                       0xFFC20000                         0xFFC250BC


                   Offset: 0x50BC
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                   Bit Fields

             31        30       29      28   27   26     25       24       23     22      21    20      19      18         17        16

                                                       Reserved                                                         sumofweights_
                                                                                                                            63_46
                                                                                                                                RW 0x0

             15        14       13      12   11   10      9        8        7      6       5    4        3       2         1         0

                                                              sumofweights_63_46
                                                                   RW 0x0



             mpweight_3_4 Fields

             Bit                     Name                                   Description                              Access        Reset
         17:0        sumofweights_63_46           Set the sum of static weights for particular user                   RW            0x0
                                                  priority. This register is used as part of the deficit
                                                  round robin implementation. It should be set to the
                                                  sum of the weights for the ports




 SDRAM Controller Subsystem                                                                                            Altera Corporation

         Send Feedback
