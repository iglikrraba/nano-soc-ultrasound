<!-- source: cv_5v4.pdf | pdf pages 478-610 | printed pages 8-1 to 8-133 | revision 5v4 (2020.02.28, Quartus Prime 20.1) -->
<!-- cite as: chapter file + printed page, never the PDF page -->

# 8. System Interconnect

<!-- no printed page (pdf 478) -->
        2020.02.28
                                                                                                            System Interconnect
                                                                                                                                                                             8
       cv_5v4                       Subscribe                 Send Feedback


                The components of the hard processor system (HPS) communicate with one another, and with other
                portions of the SoC device, through the system interconnect. The system interconnect consists of the
                following blocks:
                • The main level 3 (L3) interconnect
                • The level 4 (L4) buses
                The system interconnect is implemented with the Arm CoreLink* Network Interconnect (NIC-301). The
                NIC-301 provides a foundation for a high-performance HPS system interconnect based on the Arm
                Advanced Microcontroller Bus Architecture (AMBA) Advanced eXtensible Interface (AXI), Advanced
                High-Performance Bus (AHB), and Advanced Peripheral Bus (APB) protocols. The system interconnect
                implements a multilayer, nonblocking architecture that supports multiple simultaneous transactions
                between masters and slaves, including the Cortex-A9 microprocessor unit (MPU) subsystem. The system
                interconnect provides five independent L4 buses to access control and status registers (CSRs) of
                peripherals, managers, and memory controllers.


    Features of the System Interconnect
                The system interconnect supports high-throughput peripheral devices. The system interconnect has the
                following characteristics:
                •    Main internal data width of 64 bits
                •    Programmable master priority with single-cycle arbitration
                •    Full pipelining to prevent master stalls
                •    Programmable control for FIFO buffer transaction release
                •    Arm TrustZone* compliant, with additional security features configurable per master
                •    Multiple independent L4 buses




     Intel Corporation. All rights reserved. Intel, the Intel logo, Altera, Arria, Cyclone, Enpirion, MAX, Nios, Quartus and Stratix words and logos are trademarks of
     Intel Corporation or its subsidiaries in the U.S. and/or other countries. Intel warrants performance of its FPGA and semiconductor products to current                 ISO
     specifications in accordance with Intel's standard warranty, but reserves the right to make changes to any products and services at any time without notice.        9001:2015
     Intel assumes no responsibility or liability arising out of the application or use of any information, product, or service described herein except as expressly     Registered
     agreed to in writing by Intel. Intel customers are advised to obtain the latest version of device specifications before relying on any published information
     and before placing orders for products or services.
     *Other names and brands may be claimed as the property of others.

www.altera.com
101 Innovation Drive, San Jose, CA 95134
<!-- p.8-2 (pdf 479) -->
                                                                                                                                                                                                                                                                              cv_5v4
     8-2        System Interconnect Block Diagram and System Integration                                                                                                                                                                                                   2020.02.28



      System Interconnect Block Diagram and System Integration
      Interconnect Block Diagram
      Figure 8-1: L3 Interconnect and L4 Buses


                                                                                                     S                                                                Lightweight                                                                                  Legend
                                                                                                        FPGA          FPGA-to-HPS      HPS-to-FPGA                 HPS-to-FPGA Bridge                                                                   M: Master
              32-Bit APB Bus                                                                         Manager             Bridge           Bridge                       S                                                                                S: Slave
              (L4_MP, l4_mp_clk)                                                                          S                 M                 S                     (GPV)                                                                                  Switch Connection
                                                                                             32-Bit AXI         64-Bit AXI       64-Bit AXI
                                                                                             (cfg_clk)       (l3_main_clk) (l3_main_clk)                                   32-Bit AXI
                              GPIO                                                                                                                                       (l4_mp_clk)
                               (3)                        L3 Interconnect                                                                                                                             MPU Subsystem
                          S                                                                                   M                     S                  M
                                                             (NIC-301)                                                            (GPV)                                                                 (mpu_clk)
                                                                                                                                                                                                                                                   Arm Cortex-A9
                              DAP                                                                                                                                                                                                                     MPCore
                                                        32-Bit AHB (dbg_clk)                                                                                                                                                                  CPU0           CPU1
                                                                                                                                                                                                          ACP ID
                          S          M                                                                   S (GPV)                                                             64-Bit AXI                   Mapper            64-Bit AXI                SCU
                                                                      L3 Master                                                                                          (mpu_l2_ram_clk)                               (mpu_l2_ram_clk)
                              ETR          32-Bit AXI                                                                                                          M                                          S     M                          S ACP        M          M
                                                                      Peripheral                                                                                                                                S
                                         (dbg_at_clk)                                                                                                                                                                                      64-Bit AXI                  64-Bit AXI
                                     M                         S       Switch
                                                                      l3_mp_clk                                                 L3 Main Switch   (1)                                                                                       (mpu_clk)                   (mpu_clk)
                           SD/MMC                                                                                                l3_main_clk                                                                                                            S          S
                                          32-Bit AHB                                                                                                                         64-Bit AXI
                                                                                                                                                                                                                                                                    L2
                                         (l4_mp_clk)                                                                                                                     (mpu_l2_ram_clk)
                          S          M                         S                                                                                        (GPV) S                                                                              M                     Cache
                                                                                                                                                                                                                                                            M
                                                                                                                                                                              32-Bit AXI
                              EMAC                                                                                                                                          (dbg_at_clk)
                                           32-Bit AXI                                   32-Bit AXI                                                             M                                          S      STM
                               (2)       (l4_mp_clk)                                  (l3_mp_clk)                                                                             32-Bit AXI                                                                            64-Bit AXI
                          S          M                         S                 M                       S                                                                 (l3_main_clk)                                                                        (mpu_l2_ram_clk)
                                                                                                                                                                                                                Boot
                                                                                                                                                               M                                          S
                                                                                                                                                                                                                ROM
                            USB     32-Bit AHB                                                                                                                                64-Bit AXI
                            OTG                                                                                                                                            (l3_main_clk)                       On-Chip                                      S
                                  (usb_mp_clk)                                                                                                                 M                                          S
                          S (2) M                              S                                                                                                                                                RAM
                                                                                                                                                                         32-Bit AXI (l3_main_clk)                                                        SDRAM
                                           32-Bit AXI                                                                       M                    S             M                                                                                   S    Controller
                              NAND                                                                                                                                                                            DMA
                                         (nand_x_clk)                                                          32-Bit AXI                                                                                                                               Subsystem
                          S          M                         S                                                                                                                                      M
                                                                                                             (l3_sp_clk)                                                           64-Bit AXI
                               S
                                                                              L3 Slave Peripheral Switch                    S                                                   (l4_main_clk)                       S                                       S
                                   32-Bit AXI
                                                                              l3_sp_clk
                                   (nand_x_clk)                                                                                                                M                                                    S
                                                                         M
                     32-Bit AXI (nand_x_clk)                                                                                                                           32-Bit APB (l4_main_clk)
                                                                         M                                                                                     M
                     32-Bit AHB (usb_mp_clk)                                                                                                                                                                   32-Bit APB Bus
                                                                         M
                     32-Bit APB (l4_mp_clk)                                                                                                                                              SPI Slave                 (L4_MAIN,
                                                                         M                                                                                                                  (2)                 l4_main_clk)
                          S      S                                       M                      M                           M                              M                                      S
                           Quad SPI 32-Bit AHB
                            Flash (l4_mp_clk)         32-Bit APB Bus                                                                32-Bit APB Bus                                32-Bit APB Bus
                                                   (L4_OSC1, osc1_clk)                                                          (L4_SPI_M, spi_m_clk)                           (L4_SP, I4_sp_clk)


                                       S              S                S              S            S                          S              S                         S                S                S                    S
                                     System          OSC1          Watchdog         Clock        Reset                       Scan           SPI                        SP              I2 C            UART                 CAN
                                     Manager       Timer (2)          (2)          Manager      Manager                     Manager       Master (2)                Timer (2)          (4)              (2)                  (2)




               Note: System interconnect slaves are available for connection from peripheral masters. System intercon‐
                     nect masters connect to peripheral slaves. This terminology is the reverse of conventional
                     terminology used in Platform Designer (Standard).

               Related Information
               • Master to Slave Connectivity Matrix on page 8-4
               • Main Connectivity Matrix on page 8-3

      System Interconnect Architecture
               The L3 interconnect is a partially-connected switch fabric. Not all masters can access all slaves.




Altera Corporation                                                                                                                                                                                                                          System Interconnect

                                                                                                                                                                                                                                                   Send Feedback
<!-- p.8-3 (pdf 480) -->
cv_5v4
2020.02.28                                                                                  Main Connectivity Matrix      8-3

                  Internally, the L3 interconnect is partitioned into the following subswitches:
                  • L3 interconnect
                    • Interconnect used to transfer high-throughput 64-bit data
                    • Operates at up to half the MPU main clock frequency
                    • Provides masters with low-latency connectivity to AXI bridges, on-chip memories, SDRAM, and
                       FPGA manager
                  • L3 master peripheral switch
                    • Used to connect memory-mastering peripherals to the interconnect
                    • 32-bit data width
                    • Operates at up to half the interconnect clock frequency
                  • L3 slave peripheral switch
                     • Used to provide access to level 3 and 4 slave interfaces for masters of the master peripheral and
                       interconnects
                     • 32-bit data width
                     • Five independent L4 buses
                  The L3 master and slave peripheral switches are fully-connected crossbars. The L3 interconnect is a
                  partially-connected crossbar. The following table shows the connectivity matrix of all the master and slave
                  interfaces of the L3 interconnect.

      Main Connectivity Matrix
                  The L3 master and slave peripheral switches are fully-connected crossbars. The L3 interconnect is a
                  partially-connected crossbar. The following table shows the connectivity matrix of all the master and slave
                  interfaces of the L3 interconnect.




        (14)
               For details of the masters and slaves connected to the L3 master peripheral switch and L3 master peripheral
               switch, refer to "Interconnect Block Diagram".

 System Interconnect                                                                                            Altera Corporation

          Send Feedback
<!-- p.8-4 (pdf 481) -->
                                                                                                                                                                                                                                                   cv_5v4
     8-4       Functional Description of the Interconnect                                                                                                                                                                                       2020.02.28

      Figure 8-2: Main Connectivity Matrix

                                                                                                                                                      Slaves




                                                                                                                                                                                                SDRAM Controller Subsystem L3 Data
                                                                       L3 Slave Peripheral Switch (1)



                                                                                                                       HPS-to-FPGA Bridge

                                                                                                                                            ACP ID Mapper Data
                                                                                                        FPGA Manager




                                                                                                                                                                                  On-Chip RAM
                                                                                                                                                                       Boot ROM
                                                                                                                                                                 STM
                                                 Masters
                                     L3 Master Peripheral Switch (1)
                                     L2 Cache Master 0
                                     FPGA-to-HPS Bridge
                                     DMA
                                     DAP



               Related Information
               Interconnect Block Diagram on page 8-2


      Functional Description of the Interconnect
      Master to Slave Connectivity Matrix
               The interconnect is a partially-connected crossbar. The following table shows the connectivity matrix of all
               the master and slave interfaces of the interconnect.




Altera Corporation                                                                                                                                                                                                                   System Interconnect

                                                                                                                                                                                                                                       Send Feedback
<!-- p.8-5 (pdf 482) -->
cv_5v4
2020.02.28                                                                                                                                                                                                          System Interconnect Address Spaces                                                                                                      8-5

      Figure 8-3: Interconnect Connectivity Matrix


                                                                                                                                                                                                 Slaves




                                                                                                                                                                                                  NAND Command and Data
                                                                                                                                          Lightweight HPS-to-FPGA




                                                                                                                                                                                                                                                               HPS-to-FPGA Bridge

                                                                                                                                                                                                                                                                                    ACP ID Mapper Data
                                                                                                                                                                                                                          Quad SPI Flash Data
                                                                                                L4 MAIN Bus Slaves




                                                                                                                                                                                                                                                                                                                                        Subsystem L3 Data
                                                                           L4 OSC1 Bus Slaves



                                                                                                                     L4 SPIM Bus Slaves




                                                                                                                                                                                                                                                                                                                                        SDRAM Controller
                                                        L4 MP Bus Slaves




                                                                                                                                                                    USB OTG 0/1 CSR
                                     L4 SP Bus Slaves




                                                                                                                                                                                                                                                FPGA Manager




                                                                                                                                                                                                                                                                                                                          On-Chip RAM
                                                                                                                                                                                      NAND CSR




                                                                                                                                                                                                                                                                                                               Boot ROM
                                                                                                                                          Bridge




                                                                                                                                                                                                                                                                                                         STM
                         Masters
                L2 Cache Master 0
                FPGA-to-HPS Bridge
                DMA
                EMAC 0/1
                USB OTG 0/1
                NAND
                SD/MMC
                ETR
                DAP



      System Interconnect Address Spaces
              The system interconnect supports multiple address spaces.
              Each address space uses some or all of the 4 GB address range. The address spaces overlap. Depending on
              the configuration, different address spaces are visible in different regions for each master.
              The following address spaces are available:
              • The L3 address space
              • The MPU address space
              • The SDRAM address space

      Available Address Maps
              The following figure shows the default system interconnect address maps for all masters. The figure is not
              to scale.




 System Interconnect                                                                                                                                                                                                                                                                                                      Altera Corporation

         Send Feedback
<!-- p.8-6 (pdf 483) -->
                                                                                                                                         cv_5v4
     8-6       Available Address Maps                                                                                                 2020.02.28

      Figure 8-4: Address Maps for System Interconnect Masters

                                                                  Master                    FPGA-to-HPS
                                                DMA           Peripherals (6) DAP              Bridge      MPU
                                 0xFFFFFFFF
                                 0xFFFF0000 On-Chip RAM       On-Chip RAM On-Chip RAM      On-Chip RAM On-Chip RAM
                                                                                                           SCU and L2
                                                                                                           Registers (1)
                                 0xFFFEC000
                                 0xFFFD0000                                                                Boot ROM
                                              Peripherals                    Peripherals    Peripherals   Peripherals
                                              and L3 GPV                     and L3 GPV     and L3 GPV    and L3 GPV
                                 0xFF400000
                                              LW H-to-F (2)                  LW H-to-F (2) LW H-to-F (2) LW H-to-F (2)
                                 0xFF200000
                                                  DAP                           DAP            DAP            DAP
                                 0xFF000000

                                                  STM                                          STM            STM
                                 0xFC000000

                                                H-to-F (3)      H-to-F (3)    H-to-F (3)                    H-to-F (3)

                                 0xC0000000


                                                  ACP             ACP           ACP            ACP

                                 0x80000000


                                                                                                             SDRAM (4)

                                                SDRAM           SDRAM          SDRAM          SDRAM



                                 0x00100000
                                 0x00010000
                                 0x00000000     SDRAM (5)       SDRAM (5)     SDRAM (5)      SDRAM (5)      Boot ROM



           Notes on Address Maps
               (1) Transactions on these addresses are directly decoded by the SCU and L2 cache.

               (2) This region can be configured to access slaves on the lightweight HPS-to-FPGA bridge, by using the
               remap register.
               (3) This region can be configured to access slaves on the HPS-to-FPGA bridge, by using the remap register.

               (4) The MPU accesses SDRAM through a dedicated port.

               (5) This region can be configured to access on-chip RAM, by using the remap register.




Altera Corporation                                                                                                         System Interconnect

                                                                                                                             Send Feedback
<!-- p.8-7 (pdf 484) -->
cv_5v4
2020.02.28                                                                                       L3 Address Space       8-7

                  (6) The following peripherals can master the interconnect:

                  •    Ethernet MACs
                  •    USB-2 OTG controllers
                  •    NAND controllers
                  •    ETR
                  •    SD/MMC controller
                  For the MPU master, either the boot ROM or on-chip RAM maps to address 0x0 and obscures the lowest
                  64 KB of SDRAM.
                  At boot time, the MPU does not have access to the SDRAM address space from 0x00010000 to
                  0x00100000. This is because the MPU's SDRAM access is controlled by the MPU L2 filter registers, which
                  only have a granularity of 1 MB. After booting completes, the MPU can change address filtering to use the
                  lowest 1 MB of SDRAM.
                  For non-MPU masters, either the on-chip RAM or the SDRAM maps to address 0x0. When mapped to
                  address 0x0, the on-chip RAM obscures the lowest 64 KB of SDRAM for non-MPU masters.
                  Related Information
                  • remap on page 8-31
                    Description of the remap register
                  • Cortex-A9 MPU Subsystem Register Implementation on page 10-71
                    More information about MPU register implementation, including the SCU and L2 cache registers
                  • The SDRAM Region on page 10-11
                    More information about using L2 address filtering to control SDRAM access
                  • Address Remapping on page 8-11
                    Information about controlling the system interconnect memory maps

      L3 Address Space
                  The L3 address space is 4 GB and applies to all L3 masters except the MPU subsystem.
                  The L3 address space configurations contain the regions shown in the following table:

      Table 8-1: L3 Address Space Regions
                      Description                  Condition            Base Address    End Address             Size
               SDRAM window              When remap.nonmpuzero(15) 0x00000000          0xBFFFFFFF 3 GB
               (without on-chip RAM)     is clear
               On-chip RAM               When remap.nonmpuzero(15) 0x00000000          0x0000FFFF     64 KB
                                         is set
               SDRAM window (with        When remap.nonmpuzero(15) 0x00010000          0xBFFFFFFF 3145664 KB
               on-chip RAM)              is set
                                                                                                      = 3 GB - 64 KB

               ACP window                Always visible                 0x80000000     0xBFFFFFFF 1 GB
               HPS-to-FPGA               When remap.hps2fpga(15) is 0xC0000000         0xFBFFFFFF 960 MB
                                         set. Not visible to FPGA-to-
                                         HPS bridge.


        (15)
               For details about the remap register, refer to "Bit Fields for Modifying the Memory Map"

 System Interconnect                                                                                          Altera Corporation

          Send Feedback
<!-- p.8-8 (pdf 485) -->
                                                                                                                      cv_5v4
     8-8       L3 Address Space                                                                                    2020.02.28

                Description                     Condition             Base Address   End Address            Size
           System trace macrocell     Always visible to DMA and       0xFC000000     0xFEFFFFFF 48 KB
                                      FPGA-to-HPS
           Debug access port          Not visible to master           0xFF000000     0xFF1FFFFF 2 MB
                                      peripherals. Always visible
                                      to other masters.
           Lightweight HPS-to-        Not visible to master           0xFF200000     0xFF3FFFFF 2 MB
           FPGA                       peripherals. Visible to other
                                      masters when
                                      remap.hps2fpga(15) is set.

           Peripherals                Not visible to master           0xFF400000     0xFFFCFFFF 12096 KB
                                      peripherals. Always visible
                                      to other masters.
           On-chip RAM                Always visible                  0xFFFF0000     0xFFFFFFFF 64 KB


               The boot ROM and internal MPU registers (SCU and L2) are not accessible to L3 masters.

           SDRAM Window Region
               The SDRAM window region is 3 GB and provides access to the bottom 3 GB of the SDRAM address space.
               Any L3 master can access a cache-coherent view of SDRAM by performing a cacheable access through the
               ACP.

           On-Chip RAM Region
               The system interconnect remap register, in the l3regs group, determines if the 64 KB starting at address
               0x0 is mapped to the on-chip RAM or the SDRAM. The SDRAM is mapped to address 0x0 on reset.

           ACP Window Region
               The ACP window region is 1 GB and provides access to a configurable gigabyte-aligned region of the MPU
               address space. Registers in the ACP ID mapper control which gigabyte-aligned region of the MPU address
               space is accessed by the ACP window region. The ACP window region is used by L3 masters to perform
               coherent accesses into the MPU address space. For more information about the ACP ID mapper, refer to
               the Cortex-A9 Microprocessor Unit Subsystem chapter.

           HPS-to-FPGA Slaves Region
               The HPS-to-FPGA slaves region provides access to 960 MB of slaves in the FPGA fabric through the HPS-
               to-FPGA bridge.

           Lightweight HPS-to-FPGA Slaves Region
               The lightweight HPS-to-FPGA slaves provide access to slaves in the FPGA fabric through the lightweight
               HPS-to-FPGA bridge.

           Peripherals Region
               The peripherals region includes slaves connected to the L3 interconnect and L4 buses.




Altera Corporation                                                                                     System Interconnect

                                                                                                          Send Feedback
<!-- p.8-9 (pdf 486) -->
cv_5v4
2020.02.28                                                                                      MPU Address Space        8-9

               On-Chip RAM Region
                   The on-chip RAM is always mapped (independent of the boot region contents).
                   Related Information
                   • Bit Fields for Modifying the Memory Map on page 8-12
                   • Cortex-A9 Microprocessor Unit Subsystem on page 10-1
                     For general information about the MPU subsystem, refer to the Cortex-A9 Microprocessor Unit
                     Subsystem chapter.

      MPU Address Space
                   The MPU address space is 4 GB and applies to MPU masters.
                   Addresses generated by the MPU are decoded in three ways:
                   • By default, MPU accesses to locations between 0x100000 (1 MB) to 0xC0000000 (3 GB) are made to
                     the SDRAM controller.
                   • Addresses in the SCU and L2 register region (0xFFFEC000 to 0xFFFF0000) are the SCU and L2 bus.
                   • Accesses to all other locations are made to the L3 interconnect.
                   The MPU L2 cache controller contains a master connected to the system interconnect and a master
                   connected to the SDRAM.
                   The MPU address space contains the following regions:

      Table 8-2: MPU Default Address Space Regions
                Description                 Condition        Base Address            End Address                 Size

               Boot ROM           Always visible         0x00000000             0x000FFFFF             1 MB

               SDRAM window Always visible               0x00100000             0xBFFFFFFF             3047 MB (3 GB –
                                                                                                       1 MB)

               HPS-to-FPGA        When                   0xC0000000             0xFBFFFFFF             348 KB
                                  remap.hps2fpga(16)
                                  is set.
               System trace       Always visible         0xFC000000             0xFFEFFFFF             48 KB
               macrocell
               Debug access       Always visible         0xFF000000             0xFF1FFFFF             2 MB
               port
               Lightweight HPS- Visible when             0xFF200000             0xFF3FFFFF             2 MB
               to-FPGA          remap.hps2fpga(16)
                                is set.
               Peripherals        Always visible         0xFF400000             0xFFFCFFFF             12096 KB
               Boot ROM           Always visible         0xFFFD0000             0xFFFEBFFF             112 KB


        (16)
                For details about the remap register, refer to "Bit Fields for Modifying the Memory Map"

 System Interconnect                                                                                           Altera Corporation

          Send Feedback
<!-- p.8-10 (pdf 487) -->
                                                                                                                           cv_5v4
    8-10       MPU Address Space                                                                                        2020.02.28

            Description              Condition             Base Address             End Address                 Size

           SCU and L2          Always visible          0xFFFEC000              0xFFFEFFFF              16 KB
           registers
           On-chip RAM         Always visible          0xFFFF0000              0xFFFFFFFF              64 KB


           Boot Region
               The boot region is 1 MB, based at address 0x0. The boot region is visible to the MPU only when the L2
               address filter start register is set to 0x100000. The L3 remap control register determines if the boot region is
               mapped to the on-chip RAM or the boot ROM.
               The boot region is mapped to the boot ROM on reset. Only the lowest 64 KB of the boot region are legal
               addresses because the on-chip RAM and boot ROM are only 64 KB.
               When the L2 address filter start register is set to 0, SDRAM obscures access to the boot region. This
               technique can be used to gain access to the lowest SDRAM addresses after booting completes.

           SDRAM Window Region
               The SDRAM window region provides access to a large, configurable portion of the 4 GB SDRAM address
               space. The address filtering start and end registers in the L2 cache controller define the SDRAM window
               boundaries.
               The boundaries are megabyte-aligned. Addresses within the boundaries map to the SDRAM controller,
               which queues the read and write transactions for execution. Addresses that fall outside the boundaries
               route to the system interconnect, to access peripherals, bridges, and other HPS resources.
               Addresses in the SDRAM window match addresses in the SDRAM address space. Thus, the lowest 1 MB of
               the SDRAM is not visible to the MPU unless the L2 address filter start register is set to 0.

           HPS-to-FPGA Slaves Region
               The HPS-to-FPGA slaves region provides access to slaves in the FPGA fabric through the HPS-to-FPGA
               bridge. Software can move the top of the SDRAM window by writing to the L2 address filter end register. If
               higher addresses are made available in the SDRAM window, part of the FPGA slaves region might be
               inaccessible to the MPU.

           Lightweight HPS-to-FPGA Slaves Region
               The lightweight FPGA slaves provide access to slaves in the FPGA fabric through the lightweight HPS-to-
               FPGA bridge.

           Peripherals Region
               The peripherals region is near the top of the address space. The peripheral region includes slaves
               connected to the L3 interconnect and L4 buses.

           Boot ROM Region
               The boot ROM is always mapped near the top of the address space, independent of the boot region
               contents.




Altera Corporation                                                                                          System Interconnect

                                                                                                               Send Feedback
<!-- p.8-11 (pdf 488) -->
cv_5v4
2020.02.28                                                                                   SDRAM Address Space        8-11

             SCU and L2 Registers Region
                The SCU and L2 registers region provides access to internally-decoded MPU registers (SCU and L2).

             On-Chip RAM Region
                The on-chip RAM is always mapped near the top of the address space, independent of the boot region
                contents.
                Related Information
                • HPS Address Spaces on page 2-15
                  Figure showing the SDRAM window boundaries at reset
                • The SDRAM Region on page 10-11
                  Information about L2 cache filtering, including the address filter start and address filter end registers
                • Bit Fields for Modifying the Memory Map on page 8-12

      SDRAM Address Space
                The SDRAM address space is 4 GB. Depending on register settings, portions of it are visible to all masters.

                Related Information
                HPS Address Spaces on page 2-15
                Figure showing the SDRAM window boundaries at reset

      Address Remapping
                The system interconnect supports address remapping through the remap register in the l3regs group.
                Remapping allows software to control which memory device (SDRAM, on-chip RAM, or boot ROM) is
                accessible at address 0x0 and the accessibility of the HPS-to-FPGA and lightweight HPS-to-FPGA bridges.
                The remap register is one of the NIC-301 Global Programmers View (GPV) registers. The following L3
                masters can manipulate remap, because it maps into their address space:
                • MPU
                • FPGA-to-HPS bridge
                • DAP
                The remapping bits in the remap register are not mutually exclusive. The lowest order remap bit has higher
                priority when multiple slaves are remapped to the same address. Each bit allows different combinations of
                address maps to be formed. There is only one remapping register available in the GPV, so modifying the
                remap register affects all memory maps of all the masters of the system interconnect.

                The effects of the remap bits can be categorized in the following groups:
                • MPU master interface
                  • L2 cache master 0 interface
                • Non-MPU master interfaces
                   •   DMA master interface
                   •   Master peripheral interfaces
                   •   Debug Access Port (DAP) master interface
                   •   FPGA-to-HPS bridge master interface



 System Interconnect                                                                                          Altera Corporation

         Send Feedback
<!-- p.8-12 (pdf 489) -->
                                                                                                                         cv_5v4
    8-12       Bit Fields for Modifying the Memory Map                                                                2020.02.28

               Note: L2 filter registers in the MPU subsystem, not the interconnect, allow the SDRAM to be remapped to
                     address 0x0 for the MPU.

               Related Information
               • L3 (NIC-301) GPV Registers Address Map on page 8-22
                 Information about the GPV registers
               • remap on page 8-31
                 Description of the remap register
               • The SDRAM Region on page 10-11
                 Information about L2 cache filtering, including the address filter start and address filter end registers
               • Cortex-A9 Microprocessor Unit Subsystem on page 10-1
                 For general information about the MPU subsystem, refer to the Cortex-A9 Microprocessor Unit
                 Subsystem chapter.
               • HPS Peripheral Master Input IDs on page 10-35
                 For information about virtual ID mapping in the ACP ID mapper, refer to "HPS Peripheral Master
                 Input IDs" in the Cortex-A9 Microprocessor Unit Subsystem chapter.

           Bit Fields for Modifying the Memory Map

      Table 8-3: remap Bit Fields

             Bit Name             Bit Offset                                   Description

           mpuzero            0                 Value Meaning
                                                0        The boot ROM maps to address 0x0 for the MPU L3 master
                                                1        The on-chip RAM maps to address 0x0 for the MPU L3 master

                                                This bit has no effect on non-MPU masters.
                                                Note: Regardless of this setting, the boot ROM also always maps to
                                                      address 0xFFFF0000 and the on-chip RAM also always
                                                      maps to address 0xFFFD0000 for the MPU L3 master.

           nonmpuzero         1                 Value Meaning
                                                0        The SDRAM maps to address 0x0 for the non-MPU L3 masters
                                                1        The on-chip RAM maps to address 0x0 for the non-MPU
                                                         masters

                                                This bit has no effect on the MPU L3 master.
                                                Note that regardless of this setting, the on-chip RAM also always maps
                                                to address 0xFFFD0000 for the non-MPU L3 masters.

           Reserved           2                 Must always be 0.




Altera Corporation                                                                                        System Interconnect

                                                                                                             Send Feedback
<!-- p.8-13 (pdf 490) -->
cv_5v4
2020.02.28                                                                    Master Caching and Buffering Overrides      8-13


              Bit Name              Bit Offset                                   Description

             hps2fpga         3                    Value Meaning
                                                   0      Accesses to the associated address range return an AXI decode
                                                          error to the master
                                                   1      The HPS-to-FPGA bridge slave port is visible to the L3 masters

             lwhp2fpga        4                    Value Meaning
                                                   0      Accesses to the associated address range return an AXI decode
                                                          error to the master
                                                   1      The lightweight HPS-to-FPGA bridge slave port is visible to
                                                          the L3 masters


             Reserved         31:5                 Must always be 0.


                Related Information
                remap on page 8-31
                Description of the remap register

      Master Caching and Buffering Overrides
                Some of the peripheral masters connected to the system interconnect do not have the ability to drive the
                caching and buffering signals of their interfaces. The system manager provides registers so that you can
                enable cacheable and bufferable transactions for these masters. The system manager drives the caching
                and buffering signals of the following masters:


                Master Peripheral                System Manager Register                          Register
                                                         Group
             EMAC0 and EMAC1                emacgrp                          l3master

             USB OTG 0 and USB OTG usbgrp                                    l3master
             1
             NAND flash                     nandgrp                          l3master

             SD/MMC                         sdmmcgrp                         l3master


                At reset time, the system manager drives the cache and buffering signals for these masters low. In other
                words, the masters listed do not support cacheable or bufferable accesses until you enable them after reset.
                There is no synchronization between the system manager and the system interconnect, so avoid changing
                these settings when any of the masters are active.




 System Interconnect                                                                                            Altera Corporation

         Send Feedback
<!-- p.8-14 (pdf 491) -->
                                                                                                                          cv_5v4
    8-14       Security                                                                                                2020.02.28

               Related Information
               System Manager on page 6-1
               For more information about enabling or disabling these features, refer to the System Manager chapter.

      Security
      Slave Security
               The interconnect enforces security through the slave settings. The slave settings are controlled by the
               address region control registers accessible through the GPV registers. Each L3 and L4 slave has its own
               security check and programmable security settings. After reset, every slave of the interconnect is set to a
               secure state (referred to as boot secure). The only accesses allowed to secure slaves are by secure masters.
               The GPV can only be accessed by secure masters. The security state of the interconnect is not accessible
               through the GPV as the security registers are write-only. Any nonsecure accesses to the GPV receive a
               DECERR response, and no register access is provided. Updates to the security settings through the GPV do
               not take effect until all transactions to the affected slave have completed.

      Master Security
               Masters of the system interconnect are either secure, nonsecure, or the security is set on a per transaction
               basis. The DAP and Ethernet masters only perform secure accesses. The L2 cache master 0, FPGA-to-HPS-
               bridge, and DMA perform secure and nonsecure accesses on a per transaction basis. All other system
               interconnect masters perform nonsecure accesses.
               Accesses to secure slaves by unsecure masters result in a response of DECERR and the transaction does not
               reach the slave.
               All masters are secure at reset.

               Related Information
               System Interconnect Master Properties on page 8-15

      Configuring the Quality of Service Logic
               You can programmatically configure the QoS generator for each master through the QoS registers.
               Note: Before accessing the registers for any QoS generator, you must ensure that the corresponding
                     peripheral is not in reset. Otherwise, the register access results in a bus error, causing a CPU fault.

               Related Information
               L3 (NIC-301) GPV Registers Address Map on page 8-22
               Information about the GPV write_qos registers

      Cyclic Dependency Avoidance Schemes
               The AXI protocol permits re-ordering of transactions. As a result, when routing concurrent multiple
               transactions from a single point of divergence to multiple slaves, the interconnect might need to enforce
               rules to prevent deadlock.
               Each master of the interconnect is configured with one of three possible cyclic dependency avoidance
               schemes (CDAS). The same CDAS scheme is configured for both read and write transactions, but they
               operate independently.



Altera Corporation                                                                                         System Interconnect

                                                                                                              Send Feedback
<!-- p.8-15 (pdf 492) -->
cv_5v4
2020.02.28                                                                                           Single Slave     8-15

              Single Slave on page 8-15
              Single Slave Per ID on page 8-15
              Single Active Slave on page 8-15

              Related Information
              System Interconnect Master Properties on page 8-15
              Contains descriptions of the CDAS implementation for the masters.

      Single Slave
              Single slave (SS) ensures the following conditions at a slave interface of a switch:
              • All outstanding read transactions are to a single end destination.
              • All outstanding write transactions are to a single end destination.
              If a master issues another transaction to a different destination than the current destination for that
              transaction type (read or write), the network stalls the transactions until all the outstanding transactions of
              that type have completed.

      Single Slave Per ID
              Single slave per ID (SSPID) ensures the following conditions at a slave interface of a switch:
              • All outstanding read transactions with the same ID go the same destination.
              • All outstanding write transactions with the same ID go the same destination.
              When a master issues a transaction, the following situations can occur:
              • If the transaction has an ID that does not match any outstanding transactions, it passes the CDAS.
              • If the transaction has an ID that matches the ID of an outstanding transaction, and the destinations
                also match, it passes the CDAS.
              • If the transaction has an ID that matches the ID of an outstanding transaction, and the destinations do
                not match, the transaction fails the CDAS check and stalls.

      Single Active Slave
              Single active slave (SAS) is the same as the SSPID scheme, with an added check for write transactions. SAS
              ensures that a master cannot issue a new write address until all of the data from the previous write transac‐
              tion has been sent.

      System Interconnect Master Properties
              The system interconnect connects to various slave interfaces through the L3 interconnect and L3 slave
              peripheral switch.

      Table 8-4: System Interconnect Master Interfaces
              TrustZone security:
              • Secure: All transactions are marked TrustZone secure
              • Nonsecure: All transactions are marked TrustZone non-secure
              • Per transaction: Transactions can be marked TrustZone secure or TrustZone non-secure, depending on
                the state of the system interconnect master.

 System Interconnect                                                                                        Altera Corporation

         Send Feedback
<!-- p.8-16 (pdf 493) -->
                                                                                                                        cv_5v4
    8-16         System Interconnect Master Properties                                                               2020.02.28

                 Issuance is based on the number of read, write, and total transactions.
                 The FIFO buffer depth for AXI is based on the AW, AR, R, W, and B channels. For AHB and APB, the
                 depth is based on W, A, and D channels.
         Master       Width           Clock              Switch   TrustZone  GPV       CDAS   Issuance    FIFO       Type
                                                                   Security Access                       Buffer
                                                                                                         Depth(1
                                                                                                             7)


              L2      64       mpu_l2_ram_clk        L3           Per        Yes     SSPID    7, 12, 19 2, 2, 2,    AXI
              cache                                  intercon‐    Transac‐                              2, 2
              M0                                     nect         tion

              FPGA 64          l3_main_clk           L3           Per        Yes     SAS      16, 16,    2, 2, 6,   AXI
              -to-                                   intercon‐    Transac‐                    32         6, 2
              HPS                                    nect         tion
              bridge

              DMA     64       l4_main_clk           L3           Per        No      SSPID    8, 8, 8    2, 2, 2,   AXI
                                                     intercon‐    Transac‐                               2, 2
                                                     nect         tion

              EMA     32       l4_main_clk           L3 master Secure        No      SSPID    16, 16,    2, 2, 2,   AXI
              C 0/1                                  peripheral                               32         2, 2
                                                     switch

              USB     32       usb_mp_clk            L3 master Nonsecur No           SSPID    2, 2, 4    2, 2, 2    AH
              OTG                                    peripheral e                                                   B
              0/1                                    switch

              NAN     32       nand_x_clk            L3 master Nonsecur No           SSPID    1, 8, 9    2, 2, 2,   AXI
              D                                      peripheral e                                        2, 2
                                                     switch

              SD/ 32           l4_mp_clk             L3 master Nonsecur No           SSPID    2, 2, 4    2, 2, 2    AH
              MMC                                    peripheral e                                                   B
                                                     switch

              ETR     32       dbg_at_clk            L3 master Per           No      SSPID    32, 1, 32 2, 2, 2,    AXI
                                                     peripheral Transac‐                                2, 2
                                                     switch     tion

              DAP     32       dbg_clk               L3           Secure     Yes     SS       1, 1, 1    2, 2, 2    AH
                                                     intercon‐                                                      B
                                                     nect


                 The AXI IDs of the HPS peripheral masters identify transactions from the HPS to soft logic over the HPS-
                 to-FPGA bridge. Soft logic in the FPGA can monitor the AXI IDs to determine which master issued each
                 transaction. For HPS peripheral AXI IDs, refer to "HPS Peripheral Master Input IDs".

       (17)
              Each channel has a dedicated FIFO buffer. This allows the channels to function as independent streams.


Altera Corporation                                                                                        System Interconnect

                                                                                                             Send Feedback
<!-- p.8-17 (pdf 494) -->
cv_5v4
2020.02.28                                                                              Interconnect Slave Properties        8-17

                  Related Information
                  HPS Peripheral Master Input IDs on page 10-35
                  For a list of HPS peripheral AXI IDs, refer to the Cortex-A9 Microprocessor Unit Subsystem chapter.

      Interconnect Slave Properties
                  The interconnect connects to various slave interfaces through the L3 interconnect, L3 slave peripheral
                  switch, and the five L4 peripheral buses. After reset, all slave interfaces are set to the secure state.
                  The interconnect provides FIFO buffers with clock crossing adapters. Refer to "FIFO Buffers and Clock
                  Crossing" for details.

      Table 8-5: Interconnect Slave Interfaces

                 Slave       I/F Width         Clock                Mastered By          Acceptance         Buffer          Type
                                                                                              (18)          Depth
                                                                                                              (19)


               SDRAM         32          l4_sp_clk           L4 SP bus master           1, 1, 1          2, 2, 2         APB
               subsystem
               CSR

               SP timer 0/1 32           l4_sp_clk           L4 SP bus master           1, 1, 1          2, 2, 2         APB

               I2C 0/1/2/3   32          l4_sp_clk           L4 SP bus master           1, 1, 1          2, 2, 2         APB

               UART 0/1      32          l4_sp_clk           L4 SP bus master           1, 1, 1          2, 2, 2         APB

               CAN 0/1       32          l4_sp_clk           L4 SP bus master           1, 1, 1          2, 2, 2         APB

               GPIO 0/1/2    32          l4_mp_clk           L4 SP bus master           1, 1, 1          2, 2, 2         APB

               ACP ID     32             l4_mp_clk           L4 SP bus master           1, 1, 1          2, 2, 2         APB
               mapper CSR

               FPGA          32          l4_mp_clk           L4 SP bus master           1, 1, 1          2, 2, 2         APB
               manager
               CSR

               DAP CSR       32          l4_mp_clk           L4 SP bus master           1, 1, 1          2, 2, 2         APB

               Quad SPI      32          l4_mp_clk           L4 SP bus master           1, 1, 1          2, 2, 2         APB
               flash CSR

               SD/MMC        32          l4_mp_clk           L4 SP bus master           1, 1, 1          2, 2, 2         APB
               CSR


        (18)
                Acceptance is based on the number of read, write, and total transactions.
        (19)
                The FIFO buffer depth for AXI is based on the AW, AR, R, W, and B channels. For AHB and APB, the depth
                is based on W, A, and D channels.

 System Interconnect                                                                                               Altera Corporation

          Send Feedback
<!-- p.8-18 (pdf 495) -->
                                                                                                                       cv_5v4
    8-18         Interconnect Slave Properties                                                                      2020.02.28

                Slave        I/F Width           Clock         Mastered By         Acceptance      Buffer          Type
                                                                                       (18)        Depth
                                                                                                     (19)


              EMAC 0/1      32           l4_mp_clk       L4 MP bus master        1, 1, 1        2, 2, 2          APB
              CSR

              System        32           osc1_clk        L4 OSC1 bus master      1, 1, 1        2, 2, 2          APB
              manager

              OSC1 timer    32           osc1_clk        L4 OSC1 bus master      1, 1, 1        2, 2, 2          APB
              0/1

              Watchdog 0/ 32             osc1_clk        L4 OSC1 bus master      1, 1, 1        2, 2, 2          APB
              1

              Clock         32           osc1_clk        L4 OSC1 bus master      1, 1, 1        2, 2, 2          APB
              manager

              Reset         32           osc1_clk        L4 OSC1 bus master      1, 1, 1        2, 2, 2          APB
              manager

              DMA secure 32              l4_main_clk     L4 main bus master      1, 1, 1        2, 2, 2          APB
              CSR

              DMA           32           l4_main_clk     L4 main bus master      1, 1, 1        2, 2, 2          APB
              nonsecure
              CSR

              SPI slave 0/1 32           l4_main_clk     L4 main bus master      1, 1, 1        2, 2, 2          APB

              Scan          32           spi_m_clk       L4 main bus master      1, 1, 1        2, 2, 2          APB
              manager

              SPI master    32           spi_m_clk       L4 main bus master      1, 1, 1        2, 2, 2          APB
              0/1

              Lightweight   32           l4_main_clk     L3 slave peripheral     16, 16, 32     2, 2, 2, 2, 2 AXI
              HPS-to-                                    switch
              FPGA
              bridge

              USB OTG 0/ 32              usb_mp_clk      L3 slave peripheral     1, 1, 1        2, 2, 2          AHB
              1                                          switch




       (18)
              Acceptance is based on the number of read, write, and total transactions.
       (19)
              The FIFO buffer depth for AXI is based on the AW, AR, R, W, and B channels. For AHB and APB, the depth
              is based on W, A, and D channels.


Altera Corporation                                                                                   System Interconnect

                                                                                                            Send Feedback
<!-- p.8-19 (pdf 496) -->
cv_5v4
2020.02.28                                                                            Upsizing Data Width Function         8-19


                 Slave        I/F Width         Clock              Mastered By          Acceptance        Buffer          Type
                                                                                             (18)         Depth
                                                                                                            (19)


               NAND CSR      32           nand_x_clk         L3 slave peripheral       1, 1, 1         2, 2, 2         AXI
                                                             switch

               NAND          32           nand_x_clk         L3 slave peripheral       1, 1, 1         2, 2, 2         AXI
               command                                       switch
               and data

               Quad SPI      32           l4_mp_clk          L3 slave peripheral       1, 1, 1         2, 2, 2         AHB
               flash data                                    switch

               FPGA          32           cfg_clk            L3 interconnect           1, 2, 3         2, 2, 2, 32,    AXI
               manager                                                                                 2
               data

               HPS-to-       64           l3_main_clk        L3 interconnect           16, 16, 32      2, 2, 6, 6, 2 AXI
               FPGA
               bridge

               ACP ID      64             mpu_l2_ram_clk     L3 interconnect           13, 5, 18       2, 2, 2, 2, 2 AXI
               mapper data

               STM           32           dbg_at_clk         L3 interconnect           1, 2, 2         2, 2, 2, 2, 2 AXI

               On-chip       32           l3_main_clk        L3 interconnect           1, 1, 2         0, 0, 0, 0, 0 AXI
               boot ROM

               On-chip       64           l3_main_clk        L3 interconnect           2, 2, 2         0, 0, 0, 8, 0 AXI
               RAM

               SDRAM         32           l3_main_clk        L3 interconnect           16, 16, 16      2, 2, 2, 2, 2 AXI
               subsystem
               L3 data


                   Related Information
                   FIFO Buffers and Clock Crossing on page 8-21

      Upsizing Data Width Function
                   The upsizing function combines narrow transactions into wider transactions to increase the overall system
                   bandwidth. Upsizing only packs data for read or write transactions that are cacheable. If the interconnect



        (18)
                Acceptance is based on the number of read, write, and total transactions.
        (19)
                The FIFO buffer depth for AXI is based on the AW, AR, R, W, and B channels. For AHB and APB, the depth
                is based on W, A, and D channels.

 System Interconnect                                                                                             Altera Corporation

          Send Feedback
<!-- p.8-20 (pdf 497) -->
                                                                                                                       cv_5v4
    8-20       Incrementing Bursts                                                                                  2020.02.28

               splits input-exclusive transactions into more than one output bus transaction, it removes the exclusive
               information from the multiple transactions it creates.
               The upsizing function can expand the data width by the following ratios:
               • 1:2
               • 1:4
               If multiple responses from created transactions are combined into one response, then the following order
               of priority applies:
               • DECERR is the highest priority
               • SLVERR is the next highest priority
               • OKAY is the lowest priority.

      Incrementing Bursts
               The interconnect converts all input INCR bursts that complete within a single output data width to an
               INCR1 burst of the minimum SIZE possible, and packs all INCR bursts into INCR bursts of the optimal size
               possible for maximum data throughout.

      Wrapping Bursts
               All WRAP bursts are either passed through unconverted as WRAP bursts, or converted to one or two INCR
               bursts of the output bus. The interconnect converts input WRAP bursts that have a total payload less than
               the output data width to a single INCR burst.

      Fixed Bursts
               All FIXED bursts pass through unconverted.

      Bypass Merge
               Bypass merge is accessible through the GPV registers and is only accessible to secure masters. If the
               programmable bit bypass_merge is enabled, the interconnect does not alter any transactions that could
               pass through legally without alteration.

      Downsizing Data Width Function
               The downsizing function reduces the data width of a transaction to match the optimal data width at the
               destination. Downsizing does not merge multiple-transaction data narrower than the destination bus if
               the transactions are marked as noncacheable.
               The downsizing function reduces the data width by the following ratios:
               • 2:1
               • 4:1

      Incrementing Bursts
               The interconnect converts INCR bursts that fall within the maximum payload size of the output data bus to
               a single INCR burst. It converts INCR bursts that are greater than the maximum payload size of the output
               data bus to multiple INCR bursts.



Altera Corporation                                                                                       System Interconnect

                                                                                                            Send Feedback
<!-- p.8-21 (pdf 498) -->
cv_5v4
2020.02.28                                                                                      Wrapping Bursts      8-21

              INCR bursts with a size that matches the output data width pass through unconverted.

              The interconnect packs INCR bursts with a SIZE smaller than the output data width to match the output
              width whenever possible, using the upsizing function.

              Related Information
              Upsizing Data Width Function on page 8-19
              For more information about AXI terms such as DECERR, WRAP, and INCR, refer to the AMBA AXI Protocol
              Specification v1.0, which you can download from the Arm website.

      Wrapping Bursts
              The interconnect always converts WRAP bursts to WRAP bursts of twice the length, up to the output data
              width maximum size of WRAP16, and treats the WRAP burst as two INCR bursts that can each be converted
              into one or more INCR bursts.

      Fixed Bursts
              The interconnect converts FIXED bursts to one or more INCR1 or INCRn bursts depending on the downsize
              ratio.

      Bypass Merge
              Bypass merge is accessible through the GPV registers and is only accessible to secure masters. If the
              programmable bit bypass_merge in the fn_mod2 register is enabled, the interconnect does not perform
              any packing of beats to match the optimal size for maximum throughput, up to the output data width size.
              If an exclusive transaction is split into multiple transactions at the output of the downsizing function, the
              exclusive flag is removed and the master never receives an EXOKAY response. Response priority is the same
              as for the upsizing function.

              Related Information
              • fn_mod2 on page 8-98
              • Upsizing Data Width Function on page 8-19
                For more information about AXI terms such as DECERR, WRAP, and INCR, refer to the AMBA AXI
                Protocol Specification v1.0, which you can download from the Arm website.

      Lock Support
              Lock is not supported by the interconnect. For atomic accesses, masters can perform exclusive accesses
              when sharing data located in the HPS SDRAM.

              Related Information
              SDRAM Controller Subsystem on page 12-1
              For more information about exclusive access support, refer to the SDRAM Controller Subsystem chapter.

      FIFO Buffers and Clock Crossing
              The interconnect provides FIFO buffers in the following locations:
              • On interfaces to all HPS master and slaves except onchip RAM and boot ROM
              • Between subswitches


 System Interconnect                                                                                       Altera Corporation

         Send Feedback
<!-- p.8-22 (pdf 499) -->
                                                                                                                           cv_5v4
    8-22       Data Release Mechanism                                                                                   2020.02.28

               In addition to buffering, these FIFOs also provide clock domain crossing where masters and slaves operate
               at a different clock frequency from the switch they connect to.

      Data Release Mechanism
               For system interconnect ports with data FIFO buffers whose depth is greater than zero, you can set a write
               tidemark function, wr_tidemark. This tidemark level stalls the release of the transaction until one of the
               following situations occurs:
               • The system interconnect receives the WLAST beat of a burst.
               • The write data FIFO buffer becomes full.
               • The number of occupied slots in the write data FIFO buffer exceeds the write tidemark.

               Related Information
               • System Interconnect Master Properties on page 8-15
                 Indicates which master interfaces have data FIFO buffers with a nonzero depth
               • Interconnect Slave Properties on page 8-17
                 Indicates which slave interfaces have data FIFO buffers with a nonzero depth

      System Interconnect Resets
               The system interconnect has one reset signal. The reset manager drives this signal to the system intercon‐
               nect on a cold or warm reset.

               Related Information
               Reset Manager on page 4-1


      System Interconnect Address Map and Register Definitions
               This section lists the system interconnect register address map and describes the registers.
               Note: System interconnect slaves are available for connection from peripheral masters. System intercon‐
                     nect masters connect to peripheral slaves. This terminology is the reverse of conventional
                     terminology used in Platform Designer (Standard).

               Related Information
               • Introduction to the Hard Processor System on page 2-1
                 The base addresses of all modules are also listed in the Introduction to the Hard Processor chapter.
               • Cyclone V Address Map and Register Definitions
                 Web-based address map and register definitions

      L3 (NIC-301) GPV Registers Address Map
               Registers to control L3 interconnect settings
               Base Address: 0xFF800000




Altera Corporation                                                                                        System Interconnect

                                                                                                              Send Feedback
<!-- p.8-23 (pdf 500) -->
cv_5v4
2020.02.28                                                            L3 (NIC-301) GPV Registers Address Map      8-23

             L3 (NIC-301) GPV Registers

                   Register               Offset   Width Acces   Reset Value                 Description
                                                           s
             remap on page 8-31            0x0      32    WO        0x0        Remap


             Security Register Group

                   Register               Offset   Width Acces   Reset Value                 Description
                                                           s
             l4main on page 8-34           0x8      32    WO        0x0        L4 main peripherals security
             l4sp on page 8-36             0xC      32    WO        0x0        L4 SP Peripherals Security
             l4mp on page 8-39            0x10      32    WO        0x0        L4 MP Peripherals Security
             l4osc1 on page 8-42          0x14      32    WO        0x0        L4 OSC1 Peripherals Security
             l4spim on page 8-44          0x18      32    WO        0x0        L4 SPIM Peripherals Security
             stm on page 8-46             0x1C      32    WO        0x0        STM Peripheral Security
             lwhps2fpgaregs on            0x20      32    WO        0x0        LWHPS2FPGA AXI Bridge
             page 8-47                                                         Registers Peripheral Security
             usb1 on page 8-48            0x28      32    WO        0x0        USB1 Registers Peripheral
                                                                               Security
             nanddata on page 8-          0x2C      32    WO        0x0        NAND Flash Controller Data
             49                                                                Peripheral Security
             usb0 on page 8-50            0x80      32    WO        0x0        USB0 Registers Peripheral
                                                                               Security
             nandregs on page 8-          0x84      32    WO        0x0        NAND Flash Controller Registers
             51                                                                Peripheral Security
             qspidata on page 8-          0x88      32    WO        0x0        QSPI Flash Controller Data
             52                                                                Peripheral Security
             fpgamgrdata on page          0x8C      32    WO        0x0        FPGA Manager Data Peripheral
             8-53                                                              Security
             hps2fpgaregs on page         0x90      32    WO        0x0        HPS2FPGA AXI Bridge Registers
             8-54                                                              Peripheral Security
             acp on page 8-55             0x94      32    WO        0x0        MPU ACP Peripheral Security
             rom on page 8-56             0x98      32    WO        0x0        ROM Peripheral Security
             ocram on page 8-57           0x9C      32    WO        0x0        On-chip RAM Peripheral Security
             sdrdata on page 8-58         0xA0      32    WO        0x0        SDRAM Data Peripheral Security




 System Interconnect                                                                                    Altera Corporation

         Send Feedback
<!-- p.8-24 (pdf 501) -->
                                                                                                                         cv_5v4
    8-24       L3 (NIC-301) GPV Registers Address Map                                                                 2020.02.28

           ID Register Group

                     Register              Offset       Width Acces   Reset Value                Description
                                                                s
           periph_id_4 on page            0x1FD0         32    RO        0x4        Peripheral ID4 Register
           8-59

           periph_id_0 on page            0x1FE0         32    RO        0x1        Peripheral ID0 Register
           8-60

           periph_id_1 on page            0x1FE4         32    RO        0xB3       Peripheral ID1 Register
           8-61

           periph_id_2 on page            0x1FE8         32    RO        0x6B       Peripheral ID2 Register
           8-61

           periph_id_3 on page            0x1FEC         32    RO        0x0        Peripheral ID3 Register
           8-62

           comp_id_0 on page 8-           0x1FF0         32    RO        0xD        Component ID0 Register
           63

           comp_id_1 on page 8-           0x1FF4         32    RO        0xF0       Component ID1 Register
           63

           comp_id_2 on page 8-           0x1FF8         32    RO        0x5        Component ID2 Register
           64

           comp_id_3 on page 8-           0x1FFC         32    RO        0xB1       Component ID3 Register
           65


           L4 MAIN

                     Register              Offset       Width Acces   Reset Value                Description
                                                                s
           fn_mod_bm_iss on page          0x2008         32    RW        0x0        Bus Matrix Issuing Functionality
           8-66                                                                     Modification Register


           L4 SP

                     Register              Offset       Width Acces   Reset Value                Description
                                                                s
           fn_mod_bm_iss on page          0x3008         32    RW        0x0        Bus Matrix Issuing Functionality
           8-67                                                                     Modification Register




Altera Corporation                                                                                      System Interconnect

                                                                                                              Send Feedback
<!-- p.8-25 (pdf 502) -->
cv_5v4
2020.02.28                                                       L3 (NIC-301) GPV Registers Address Map      8-25

             L4 MP

                     Register        Offset   Width Acces   Reset Value                 Description
                                                      s
             fn_mod_bm_iss on page   0x4008    32    RW        0x0        Bus Matrix Issuing Functionality
             8-68                                                         Modification Register


             L4 OSC1

                     Register        Offset   Width Acces   Reset Value                 Description
                                                      s
             fn_mod_bm_iss on page   0x5008    32    RW        0x0        Bus Matrix Issuing Functionality
             8-69                                                         Modification Register


             L4 SPIM

                     Register        Offset   Width Acces   Reset Value                 Description
                                                      s
             fn_mod_bm_iss on page   0x6008    32    RW        0x0        Bus Matrix Issuing Functionality
             8-70                                                         Modification Register


             STM

                     Register        Offset   Width Acces   Reset Value                 Description
                                                      s
             fn_mod_bm_iss on page   0x7008    32    RW        0x0        Bus Matrix Issuing Functionality
             8-71                                                         Modification Register
             fn_mod on page 8-72     0x7108    32    RW        0x0        Issuing Functionality Modification
                                                                          Register


             LWHPS2FPGA

                     Register        Offset   Width Acces   Reset Value                 Description
                                                      s
             fn_mod_bm_iss on page   0x8008    32    RW        0x0        Bus Matrix Issuing Functionality
             8-73                                                         Modification Register
             fn_mod on page 8-74     0x8108    32    RW        0x0        Issuing Functionality Modification
                                                                          Register




 System Interconnect                                                                               Altera Corporation

         Send Feedback
<!-- p.8-26 (pdf 503) -->
                                                                                                                      cv_5v4
    8-26       L3 (NIC-301) GPV Registers Address Map                                                              2020.02.28

           USB1

                     Register              Offset       Width Acces   Reset Value                Description
                                                                s
           fn_mod_bm_iss on page          0xA008         32    RW        0x0        Bus Matrix Issuing Functionality
           8-75                                                                     Modification Register
           ahb_cntl on page 8-            0xA044         32    RW        0x0        AHB Control Register
           76


           NANDDATA

                     Register              Offset       Width Acces   Reset Value                Description
                                                                s
           fn_mod_bm_iss on page          0xB008         32    RW        0x0        Bus Matrix Issuing Functionality
           8-77                                                                     Modification Register
           fn_mod on page 8-78            0xB108         32    RW        0x0        Issuing Functionality Modification
                                                                                    Register


           USB0

                     Register              Offset       Width Acces   Reset Value                Description
                                                                s
           fn_mod_bm_iss on page         0x20008         32    RW        0x0        Bus Matrix Issuing Functionality
           8-79                                                                     Modification Register
           ahb_cntl on page 8-           0x20044         32    RW        0x0        AHB Control Register
           80


           NANDREGS

                     Register              Offset       Width Acces   Reset Value                Description
                                                                s
           fn_mod_bm_iss on page         0x21008         32    RW        0x0        Bus Matrix Issuing Functionality
           8-81                                                                     Modification Register
           fn_mod on page 8-82           0x21108         32    RW        0x0        Issuing Functionality Modification
                                                                                    Register




Altera Corporation                                                                                      System Interconnect

                                                                                                           Send Feedback
<!-- p.8-27 (pdf 504) -->
cv_5v4
2020.02.28                                                        L3 (NIC-301) GPV Registers Address Map      8-27

             QSPIDATA

                   Register           Offset   Width Acces   Reset Value                 Description
                                                       s
             fn_mod_bm_iss on page   0x22008    32    RW        0x0        Bus Matrix Issuing Functionality
             8-83                                                          Modification Register
             ahb_cntl on page 8-     0x22044    32    RW        0x0        AHB Control Register
             84


             FPGAMGRDATA

                   Register           Offset   Width Acces   Reset Value                 Description
                                                       s
             fn_mod_bm_iss on page   0x23008    32    RW        0x0        Bus Matrix Issuing Functionality
             8-86                                                          Modification Register
             wr_tidemark on page     0x23040    32    RW        0x4        Write Tidemark
             8-86

             fn_mod on page 8-87     0x23108    32    RW        0x0        Issuing Functionality Modification
                                                                           Register


             HPS2FPGA

                   Register           Offset   Width Acces   Reset Value                 Description
                                                       s
             fn_mod_bm_iss on page   0x24008    32    RW        0x0        Bus Matrix Issuing Functionality
             8-88                                                          Modification Register
             wr_tidemark on page     0x24040    32    RW        0x4        Write Tidemark
             8-89

             fn_mod on page 8-90     0x24108    32    RW        0x0        Issuing Functionality Modification
                                                                           Register


             ACP

                   Register           Offset   Width Acces   Reset Value                 Description
                                                       s
             fn_mod_bm_iss on page   0x25008    32    RW        0x0        Bus Matrix Issuing Functionality
             8-91                                                          Modification Register
             fn_mod on page 8-92     0x25108    32    RW        0x0        Issuing Functionality Modification
                                                                           Register




 System Interconnect                                                                                Altera Corporation

         Send Feedback
<!-- p.8-28 (pdf 505) -->
                                                                                                                      cv_5v4
    8-28       L3 (NIC-301) GPV Registers Address Map                                                              2020.02.28

           Boot ROM

                     Register              Offset       Width Acces   Reset Value                Description
                                                                s
           fn_mod_bm_iss on page         0x26008         32    RW        0x0        Bus Matrix Issuing Functionality
           8-93                                                                     Modification Register
           fn_mod on page 8-94           0x26108         32    RW        0x0        Issuing Functionality Modification
                                                                                    Register


           On-chip RAM

                     Register              Offset       Width Acces   Reset Value                Description
                                                                s
           fn_mod_bm_iss on page         0x27008         32    RW        0x0        Bus Matrix Issuing Functionality
           8-95                                                                     Modification Register
           wr_tidemark on page           0x27040         32    RW        0x4        Write Tidemark
           8-96

           fn_mod on page 8-97           0x27108         32    RW        0x0        Issuing Functionality Modification
                                                                                    Register


           DAP

                     Register              Offset       Width Acces   Reset Value                Description
                                                                s
           fn_mod2 on page 8-98          0x42024         32    RW        0x0        Functionality Modification 2
                                                                                    Register
           fn_mod_ahb on page 8-         0x42028         32    RW        0x0        Functionality Modification AHB
           99                                                                       Register
           read_qos on page 8-           0x42100         32    RW        0x0        Read Channel QoS Value
           100

           write_qos on page 8-          0x42104         32    RW        0x0        Write Channel QoS Value
           101

           fn_mod on page 8-102          0x42108         32    RW        0x0        Issuing Functionality Modification
                                                                                    Register


           MPU

                     Register              Offset       Width Acces   Reset Value                Description
                                                                s
           read_qos on page 8-           0x43100         32    RW        0x0        Read Channel QoS Value
           103




Altera Corporation                                                                                      System Interconnect

                                                                                                           Send Feedback
<!-- p.8-29 (pdf 506) -->
cv_5v4
2020.02.28                                                        L3 (NIC-301) GPV Registers Address Map      8-29

                   Register           Offset   Width Acces   Reset Value                 Description
                                                       s
             write_qos on page 8-    0x43104    32    RW        0x0        Write Channel QoS Value
             103

             fn_mod on page 8-104    0x43108    32    RW        0x0        Issuing Functionality Modification
                                                                           Register


             SDMMC

                   Register           Offset   Width Acces   Reset Value                 Description
                                                       s
             fn_mod_ahb on page 8-   0x44028    32    RW        0x0        Functionality Modification AHB
             105                                                           Register
             read_qos on page 8-     0x44100    32    RW        0x0        Read Channel QoS Value
             106

             write_qos on page 8-    0x44104    32    RW        0x0        Write Channel QoS Value
             107

             fn_mod on page 8-108    0x44108    32    RW        0x0        Issuing Functionality Modification
                                                                           Register


             DMA

                   Register           Offset   Width Acces   Reset Value                 Description
                                                       s
             read_qos on page 8-     0x45100    32    RW        0x0        Read Channel QoS Value
             109

             write_qos on page 8-    0x45104    32    RW        0x0        Write Channel QoS Value
             110

             fn_mod on page 8-111    0x45108    32    RW        0x0        Issuing Functionality Modification
                                                                           Register


             FPGA2HPS

                   Register           Offset   Width Acces   Reset Value                 Description
                                                       s
             wr_tidemark on page     0x46040    32    RW        0x4        Write Tidemark
             8-112

             read_qos on page 8-     0x46100    32    RW        0x0        Read Channel QoS Value
             112

             write_qos on page 8-    0x46104    32    RW        0x0        Write Channel QoS Value
             113



 System Interconnect                                                                                Altera Corporation

         Send Feedback
<!-- p.8-30 (pdf 507) -->
                                                                                                                        cv_5v4
    8-30         L3 (NIC-301) GPV Registers Address Map                                                              2020.02.28

                     Register                Offset       Width Acces   Reset Value                Description
                                                                  s
           fn_mod on page 8-114            0x46108         32    RW        0x0        Issuing Functionality Modification
                                                                                      Register


           ETR

                     Register                Offset       Width Acces   Reset Value                Description
                                                                  s
           read_qos on page 8-             0x47100         32    RW        0x0        Read Channel QoS Value
           115

           write_qos on page 8-            0x47104         32    RW        0x0        Write Channel QoS Value
           115

           fn_mod on page 8-116            0x47108         32    RW        0x0        Issuing Functionality Modification
                                                                                      Register


           EMAC0

                     Register                Offset       Width Acces   Reset Value                Description
                                                                  s
           read_qos on page 8-             0x48100         32    RW        0x0        Read Channel QoS Value
           117

           write_qos on page 8-            0x48104         32    RW        0x0        Write Channel QoS Value
           118

           fn_mod on page 8-119            0x48108         32    RW        0x0        Issuing Functionality Modification
                                                                                      Register


           EMAC1

                     Register                Offset       Width Acces   Reset Value                Description
                                                                  s
           read_qos on page 8-             0x49100         32    RW        0x0        Read Channel QoS Value
           120

           write_qos on page 8-            0x49104         32    RW        0x0        Write Channel QoS Value
           120

           fn_mod on page 8-121            0x49108         32    RW        0x0        Issuing Functionality Modification
                                                                                      Register




Altera Corporation                                                                                        System Interconnect

                                                                                                             Send Feedback
<!-- p.8-31 (pdf 508) -->
cv_5v4
2020.02.28                                                                                              remap       8-31

             USB0

                    Register              Offset    Width Acces      Reset Value                 Description
                                                            s
             fn_mod_ahb on page 8-       0x4A028      32     RW          0x0       Functionality Modification AHB
             122                                                                   Register
             read_qos on page 8-         0x4A100      32     RW          0x0       Read Channel QoS Value
             123

             write_qos on page 8-        0x4A104      32     RW          0x0       Write Channel QoS Value
             124

             fn_mod on page 8-125        0x4A108      32     RW          0x0       Issuing Functionality Modification
                                                                                   Register


             NAND

                    Register              Offset    Width Acces      Reset Value                 Description
                                                            s
             read_qos on page 8-         0x4B100      32     RW          0x0       Read Channel QoS Value
             126

             write_qos on page 8-        0x4B104      32     RW          0x0       Write Channel QoS Value
             127

             fn_mod on page 8-128        0x4B108      32     RW          0x0       Issuing Functionality Modification
                                                                                   Register


             USB1

                    Register              Offset    Width Acces      Reset Value                 Description
                                                            s
             fn_mod_ahb on page 8-       0x4C028      32     RW          0x0       Functionality Modification AHB
             129                                                                   Register
             read_qos on page 8-         0x4C100      32     RW          0x0       Read Channel QoS Value
             130

             write_qos on page 8-        0x4C104      32     RW          0x0       Write Channel QoS Value
             131

             fn_mod on page 8-132        0x4C108      32     RW          0x0       Issuing Functionality Modification
                                                                                   Register


      remap
                The L3 interconnect has separate address maps for the various L3 Masters. Generally, the addresses are the
                same for most masters. However, the sparse interconnect of the L3 switch causes some masters to have
                holes in their memory maps. The remap bits are not mutually exclusive. Each bit can be set independently


 System Interconnect                                                                                      Altera Corporation

         Send Feedback
<!-- p.8-32 (pdf 509) -->
                                                                                                                                 cv_5v4
    8-32         remap                                                                                                        2020.02.28

                 and in combinations. Priority for the bits is determined by the bit offset: lower offset bits take precedence
                 over higher offset bits.


                      Module Instance                          Base Address                          Register Address
           l3regs                                       0xFF800000                      0xFF800000


                 Offset: 0x0
                 Access: WO
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.

                                                                 Bit Fields

           31         30       29      28   27    26      25     24      23     22      21    20      19     18         17     16

                                                                 Reserved

           15         14       13      12   11    10      9      8        7      6       5    4        3     2          1       0

                                             Reserved                                        lwhps hps2f Reser nonmp         mpuzero
                                                                                             2fpga pga    ved uzero
                                                                                                                             WO 0x0
                                                                                              WO       WO             WO
                                                                                             0x0      0x0            0x0



           remap Fields

           Bit                      Name                                  Description                             Access     Reset
           4         lwhps2fpga                  Controls whether the Lightweight HPS2FPGA AXI                     WO         0x0
                                                 Bridge is visible to L3 masters or not.

                                                  Value                       Description
                                                  0x0     The LWHPS2FPGA AXI Bridge is not visible
                                                          to L3 masters. Accesses to the associated
                                                          address range return an AXI decode error to
                                                          the master.
                                                  0x1     The LWHPS2FPGA AXI Bridge is visible to
                                                          L3 masters.




Altera Corporation                                                                                                System Interconnect

                                                                                                                     Send Feedback
<!-- p.8-33 (pdf 510) -->
cv_5v4
2020.02.28                                                                 Security Register Group Register Descriptions     8-33

             Bit                 Name                                    Description                            Access     Reset
             3        hps2fpga                     Controls whether the HPS2FPGA AXI Bridge is                    WO        0x0
                                                   visible to L3 masters or not.

                                                    Value                    Description
                                                    0x0     The HPS2FPGA AXI Bridge is not visible to
                                                            L3 masters. Accesses to the associated address
                                                            range return an AXI decode error to the
                                                            master.
                                                    0x1     The HPS2FPGA AXI Bridge is visible to L3
                                                            masters.

             1        nonmpuzero                   Controls the mapping of address 0x0 for L3 masters             WO        0x0
                                                   other than the MPU. Determines whether address 0x0
                                                   for these masters is mapped to the SDRAM or on-
                                                   chip RAM. Only affects the following masters: DMA
                                                   controllers (standalone and those built in to
                                                   peripherals), FPGA-to-HPS Bridge, and DAP.

                                                    Value                    Description
                                                    0x0     Maps the SDRAM to address 0x0 for the non-
                                                            MPU L3 masters.
                                                    0x1     Maps the On-chip RAM to address 0x0 for
                                                            the non-MPU L3 masters. Note that the On-
                                                            chip RAM is also always mapped to address
                                                            0xffff_0000 for the non-MPU L3 masters
                                                            independent of this field's value.

             0        mpuzero                      Controls whether address 0x0 for the MPU L3 master             WO        0x0
                                                   is mapped to the Boot ROM or On-chip RAM. This
                                                   field only has an effect on the MPU L3 master.

                                                    Value                    Description
                                                    0x0     Maps the Boot ROM to address 0x0 for the
                                                            MPU L3 master. Note that the Boot ROM is
                                                            also always mapped to address 0xfffd_0000
                                                            for the MPU L3 master independent of this
                                                            field's value.
                                                    0x1     Maps the On-chip RAM to address 0x0 for
                                                            the MPU L3 master. Note that the On-chip
                                                            RAM is also always mapped to address 0xffff_
                                                            0000 for the MPU L3 master independent of
                                                            this field's value.



      Security Register Group Register Descriptions
                   Registers that control slave security.


 System Interconnect                                                                                               Altera Corporation

         Send Feedback
<!-- p.8-34 (pdf 511) -->
                                                                                                          cv_5v4
    8-34       l4main                                                                                  2020.02.28

               Offset: 0x8

               l4main on page 8-34
               Controls security settings for L4 main peripherals
               l4sp on page 8-36
               Controls security settings for L4 SP peripherals.
               l4mp on page 8-39
               Controls security settings for L4 MP peripherals.
               l4osc1 on page 8-42
               Controls security settings for L4 OSC1 peripherals.
               l4spim on page 8-44
               Controls security settings for L4 SPIM peripherals.
               stm on page 8-46
               Controls security settings for STM peripheral.
               lwhps2fpgaregs on page 8-47
               Controls security settings for LWHPS2FPGA AXI Bridge Registers peripheral.
               usb1 on page 8-48
               Controls security settings for USB1 Registers peripheral.
               nanddata on page 8-49
               Controls security settings for NAND Flash Controller Data peripheral.
               usb0 on page 8-50
               Controls security settings for USB0 Registers peripheral.
               nandregs on page 8-51
               Controls security settings for NAND Flash Controller Registers peripheral.
               qspidata on page 8-52
               Controls security settings for QSPI Flash Controller Data peripheral.
               fpgamgrdata on page 8-53
               Controls security settings for FPGA Manager Data peripheral.
               hps2fpgaregs on page 8-54
               Controls security settings for HPS2FPGA AXI Bridge Registers peripheral.
               acp on page 8-55
               Controls security settings for MPU ACP peripheral.
               rom on page 8-56
               Controls security settings for ROM peripheral.
               ocram on page 8-57
               Controls security settings for On-chip RAM peripheral.
               sdrdata on page 8-58
               Controls security settings for SDRAM Data peripheral.

           l4main
              Controls security settings for L4 main peripherals



Altera Corporation                                                                          System Interconnect

                                                                                              Send Feedback
<!-- p.8-35 (pdf 512) -->
cv_5v4
2020.02.28                                                                                                            l4main      8-35

                        Module Instance                            Base Address                          Register Address
             l3regs                                       0xFF800000                        0xFF800008


                   Offset: 0x8
                   Access: WO
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                     Bit Fields

             31        30        29      28   27    26        25     24      23     22      21    20      19     18         17     16

                                                                     Reserved

             15        14        13      12   11    10        9      8        7      6       5    4        3     2          1      0

                                                   Reserved                                              dmano dmase spis1       spis0
                                                                                                         nsecu cure
                                                                                                                       WO        WO 0x0
                                                                                                           re
                                                                                                                 WO   0x0
                                                                                                           WO   0x0
                                                                                                          0x0



             l4main Fields

             Bit                      Name                                    Description                             Access     Reset
             3        dmanonsecure                  Controls whether secure or non-secure masters can                  WO         0x0
                                                    access the DMA Non-secure slave.

                                                    Value                         Description
                                                    0x0       The slave can only be accessed by a secure
                                                              master.
                                                    0x1       The slave can only be accessed by a secure or
                                                              non-secure masters.

             2        dmasecure                     Controls whether secure or non-secure masters can                  WO         0x0
                                                    access the DMA Secure slave.

                                                    Value                         Description
                                                    0x0       The slave can only be accessed by a secure
                                                              master.
                                                    0x1       The slave can only be accessed by a secure or
                                                              non-secure masters.




 System Interconnect                                                                                                    Altera Corporation

         Send Feedback
<!-- p.8-36 (pdf 513) -->
                                                                                                                                     cv_5v4
    8-36         l4sp                                                                                                             2020.02.28

           Bit                      Name                                    Description                              Access      Reset
           1         spis1                        Controls whether secure or non-secure masters can                    WO         0x0
                                                  access the SPI Slave 1 slave.

                                                  Value                         Description
                                                  0x0      The slave can only be accessed by a secure
                                                           master.
                                                  0x1      The slave can only be accessed by a secure or
                                                           non-secure masters.

           0         spis0                        Controls whether secure or non-secure masters can                    WO         0x0
                                                  access the SPI Slave 0 slave.

                                                  Value                         Description
                                                  0x0      The slave can only be accessed by a secure
                                                           master.
                                                  0x1      The slave can only be accessed by a secure or
                                                           non-secure masters.



           l4sp
               Controls security settings for L4 SP peripherals.


                        Module Instance                          Base Address                           Register Address
           l3regs                                        0xFF800000                       0xFF80000C


                 Offset: 0xC
                 Access: WO
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.

                                                                   Bit Fields

           31           30     29      28   27    26       25      24      23     22       21     20     19     18          17     16

                                                                   Reserved

           15           14     13      12   11    10       9       8        7      6       5      4       3     2           1       0

                         Reserved                sptim    can1   can0    uart1 uart0      i2c3   i2c2   i2c1   i2c0     sptim    sdrregs
                                                  er1                                                                    er0
                                                           WO      WO      WO      WO      WO     WO      WO    WO               WO 0x0
                                                   WO     0x0     0x0     0x0     0x0     0x0    0x0     0x0   0x0        WO
                                                  0x0                                                                    0x0




Altera Corporation                                                                                                    System Interconnect

                                                                                                                        Send Feedback
<!-- p.8-37 (pdf 514) -->
cv_5v4
2020.02.28                                                                                     l4sp      8-37

             l4sp Fields

             Bit              Name                        Description                        Access    Reset
             10    sptimer1          Controls whether secure or non-secure masters can        WO        0x0
                                     access the SP Timer 1 slave.

                                     Value                    Description
                                     0x0     The slave can only be accessed by a secure
                                             master.
                                     0x1     The slave can only be accessed by a secure or
                                             non-secure masters.

             9     can1              Controls whether secure or non-secure masters can        WO        0x0
                                     access the CAN 1 slave.

                                     Value                    Description
                                     0x0     The slave can only be accessed by a secure
                                             master.
                                     0x1     The slave can only be accessed by a secure or
                                             non-secure masters.

             8     can0              Controls whether secure or non-secure masters can        WO        0x0
                                     access the CAN 0 slave.

                                     Value                    Description
                                     0x0     The slave can only be accessed by a secure
                                             master.
                                     0x1     The slave can only be accessed by a secure or
                                             non-secure masters.

             7     uart1             Controls whether secure or non-secure masters can        WO        0x0
                                     access the UART 1 slave.

                                     Value                    Description
                                     0x0     The slave can only be accessed by a secure
                                             master.
                                     0x1     The slave can only be accessed by a secure or
                                             non-secure masters.




 System Interconnect                                                                           Altera Corporation

         Send Feedback
<!-- p.8-38 (pdf 515) -->
                                                                                                          cv_5v4
    8-38         l4sp                                                                                  2020.02.28

           Bit               Name                        Description                        Access    Reset
           6         uart0          Controls whether secure or non-secure masters can        WO        0x0
                                    access the UART 0 slave.

                                    Value                    Description
                                    0x0     The slave can only be accessed by a secure
                                            master.
                                    0x1     The slave can only be accessed by a secure or
                                            non-secure masters.

           5         i2c3           Controls whether secure or non-secure masters can        WO        0x0
                                    access the I2C3 (EMAC 1) slave.

                                    Value                    Description
                                    0x0     The slave can only be accessed by a secure
                                            master.
                                    0x1     The slave can only be accessed by a secure or
                                            non-secure masters.

           4         i2c2           Controls whether secure or non-secure masters can        WO        0x0
                                    access the I2C2 (EMAC 0) slave.

                                    Value                    Description
                                    0x0     The slave can only be accessed by a secure
                                            master.
                                    0x1     The slave can only be accessed by a secure or
                                            non-secure masters.

           3         i2c1           Controls whether secure or non-secure masters can        WO        0x0
                                    access the I2C1 slave.

                                    Value                    Description
                                    0x0     The slave can only be accessed by a secure
                                            master.
                                    0x1     The slave can only be accessed by a secure or
                                            non-secure masters.




Altera Corporation                                                                          System Interconnect

                                                                                               Send Feedback
<!-- p.8-39 (pdf 516) -->
cv_5v4
2020.02.28                                                                                                   l4mp       8-39

             Bit                  Name                                Description                          Access     Reset
             2       i2c0                        Controls whether secure or non-secure masters can           WO        0x0
                                                 access the I2C0 slave.

                                                 Value                    Description
                                                 0x0     The slave can only be accessed by a secure
                                                         master.
                                                 0x1     The slave can only be accessed by a secure or
                                                         non-secure masters.

             1       sptimer0                    Controls whether secure or non-secure masters can           WO        0x0
                                                 access the SP Timer 0 slave.

                                                 Value                    Description
                                                 0x0     The slave can only be accessed by a secure
                                                         master.
                                                 0x1     The slave can only be accessed by a secure or
                                                         non-secure masters.

             0       sdrregs                     Controls whether secure or non-secure masters can           WO        0x0
                                                 access the SDRAM Registers slave.

                                                 Value                    Description
                                                 0x0     The slave can only be accessed by a secure
                                                         master.
                                                 0x1     The slave can only be accessed by a secure or
                                                         non-secure masters.



             l4mp
                Controls security settings for L4 MP peripherals.


                        Module Instance                      Base Address                        Register Address
             l3regs                                    0xFF800000                   0xFF800010


                   Offset: 0x10
                   Access: WO
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.




 System Interconnect                                                                                          Altera Corporation

         Send Feedback
<!-- p.8-40 (pdf 517) -->
                                                                                                                               cv_5v4
    8-40         l4mp                                                                                                       2020.02.28

                                                                 Bit Fields

           31         30      29        28   27   26      25    24       23     22      21   20   19      18         17      16

                                                                Reserved

           15         14      13        12   11   10      9      8        7      6      5    4     3      2          1       0

                             Reserved                   gpio2 gpio1 gpio0 acpid emac1 emac0 sdmmc qspir           dap     fpgamgr-
                                                                           map                     egs                      regs
                                                          WO    WO    WO          WO    WO    WO                   WO
                                                         0x0   0x0   0x0    WO   0x0   0x0   0x0    WO            0x0      WO 0x0
                                                                           0x0                     0x0



           l4mp Fields

           Bit                     Name                                   Description                          Access     Reset
           9         gpio2                        Controls whether secure or non-secure masters can             WO          0x0
                                                  access the GPIO 2 slave.

                                                  Value                       Description
                                                  0x0     The slave can only be accessed by a secure
                                                          master.
                                                  0x1     The slave can only be accessed by a secure or
                                                          non-secure masters.

           8         gpio1                        Controls whether secure or non-secure masters can             WO          0x0
                                                  access the GPIO 1 slave.

                                                  Value                       Description
                                                  0x0     The slave can only be accessed by a secure
                                                          master.
                                                  0x1     The slave can only be accessed by a secure or
                                                          non-secure masters.

           7         gpio0                        Controls whether secure or non-secure masters can             WO          0x0
                                                  access the GPIO 0 slave.

                                                  Value                       Description
                                                  0x0     The slave can only be accessed by a secure
                                                          master.
                                                  0x1     The slave can only be accessed by a secure or
                                                          non-secure masters.




Altera Corporation                                                                                             System Interconnect

                                                                                                                  Send Feedback
<!-- p.8-41 (pdf 518) -->
cv_5v4
2020.02.28                                                                                     l4mp      8-41

             Bit              Name                        Description                        Access    Reset
             6     acpidmap          Controls whether secure or non-secure masters can        WO        0x0
                                     access the ACP ID Mapper slave.

                                     Value                    Description
                                     0x0     The slave can only be accessed by a secure
                                             master.
                                     0x1     The slave can only be accessed by a secure or
                                             non-secure masters.

             5     emac1             Controls whether secure or non-secure masters can        WO        0x0
                                     access the EMAC 1 slave.

                                     Value                    Description
                                     0x0     The slave can only be accessed by a secure
                                             master.
                                     0x1     The slave can only be accessed by a secure or
                                             non-secure masters.

             4     emac0             Controls whether secure or non-secure masters can        WO        0x0
                                     access the EMAC 0 slave.

                                     Value                    Description
                                     0x0     The slave can only be accessed by a secure
                                             master.
                                     0x1     The slave can only be accessed by a secure or
                                             non-secure masters.

             3     sdmmc             Controls whether secure or non-secure masters can        WO        0x0
                                     access the SDMMC slave.

                                     Value                    Description
                                     0x0     The slave can only be accessed by a secure
                                             master.
                                     0x1     The slave can only be accessed by a secure or
                                             non-secure masters.




 System Interconnect                                                                           Altera Corporation

         Send Feedback
<!-- p.8-42 (pdf 519) -->
                                                                                                                         cv_5v4
    8-42         l4osc1                                                                                               2020.02.28

           Bit                  Name                                 Description                          Access     Reset
           2         qspiregs                  Controls whether secure or non-secure masters can            WO        0x0
                                               access the QSPI Registers slave.

                                               Value                    Description
                                               0x0     The slave can only be accessed by a secure
                                                       master.
                                               0x1     The slave can only be accessed by a secure or
                                                       non-secure masters.

           1         dap                       Controls whether secure or non-secure masters can            WO        0x0
                                               access the DAP slave.

                                               Value                    Description
                                               0x0     The slave can only be accessed by a secure
                                                       master.
                                               0x1     The slave can only be accessed by a secure or
                                                       non-secure masters.

           0         fpgamgrregs               Controls whether secure or non-secure masters can            WO        0x0
                                               access the FPGA Manager Register slave.

                                               Value                    Description
                                               0x0     The slave can only be accessed by a secure
                                                       master.
                                               0x1     The slave can only be accessed by a secure or
                                                       non-secure masters.



           l4osc1
               Controls security settings for L4 OSC1 peripherals.


                      Module Instance                      Base Address                         Register Address
           l3regs                                    0xFF800000                    0xFF800014


                 Offset: 0x14
                 Access: WO
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.




Altera Corporation                                                                                         System Interconnect

                                                                                                              Send Feedback
<!-- p.8-43 (pdf 520) -->
cv_5v4
2020.02.28                                                                                                       l4osc1      8-43

                                                                   Bit Fields

             31      30      29      28       27    26      25    24       23     22      21   20   19      18         17     16

                                                                  Reserved

             15      14      13      12       11    10      9      8        7      6      5    4     3      2          1      0

                                         Reserved                                osc1t osc1t sysmg rstmg clkmg l4wd1        l4wd0
                                                                                 imer1 imer0   r      r    r
                                                                                                                 WO         WO 0x0
                                                                                   WO    WO    WO    WO    WO   0x0
                                                                                  0x0   0x0   0x0   0x0   0x0



             l4osc1 Fields

             Bit                  Name                                      Description                          Access     Reset
             6     osc1timer1                       Controls whether secure or non-secure masters can             WO         0x0
                                                    access the OSC1 Timer 1 slave.

                                                    Value                       Description
                                                    0x0     The slave can only be accessed by a secure
                                                            master.
                                                    0x1     The slave can only be accessed by a secure or
                                                            non-secure masters.

             5     osc1timer0                       Controls whether secure or non-secure masters can             WO         0x0
                                                    access the OSC1 Timer 0 slave.

                                                    Value                       Description
                                                    0x0     The slave can only be accessed by a secure
                                                            master.
                                                    0x1     The slave can only be accessed by a secure or
                                                            non-secure masters.

             4     sysmgr                           Controls whether secure or non-secure masters can             WO         0x0
                                                    access the System Manager slave.

                                                    Value                       Description
                                                    0x0     The slave can only be accessed by a secure
                                                            master.
                                                    0x1     The slave can only be accessed by a secure or
                                                            non-secure masters.




 System Interconnect                                                                                               Altera Corporation

         Send Feedback
<!-- p.8-44 (pdf 521) -->
                                                                                                                         cv_5v4
    8-44         l4spim                                                                                               2020.02.28

           Bit                Name                                   Description                          Access     Reset
           3         rstmgr                   Controls whether secure or non-secure masters can             WO        0x0
                                              access the Reset Manager slave.

                                              Value                     Description
                                              0x0     The slave can only be accessed by a secure
                                                      master.
                                              0x1     The slave can only be accessed by a secure or
                                                      non-secure masters.

           2         clkmgr                   Controls whether secure or non-secure masters can             WO        0x0
                                              access the Clock Manager slave.

                                              Value                     Description
                                              0x0     The slave can only be accessed by a secure
                                                      master.
                                              0x1     The slave can only be accessed by a secure or
                                                      non-secure masters.

           1         l4wd1                    Controls whether secure or non-secure masters can             WO        0x0
                                              access the L4 Watchdog Timer 0 slave.

                                              Value                     Description
                                              0x0     The slave can only be accessed by a secure
                                                      master.
                                              0x1     The slave can only be accessed by a secure or
                                                      non-secure masters.

           0         l4wd0                    Controls whether secure or non-secure masters can             WO        0x0
                                              access the L4 Watchdog Timer 0 slave.

                                              Value                     Description
                                              0x0     The slave can only be accessed by a secure
                                                      master.
                                              0x1     The slave can only be accessed by a secure or
                                                      non-secure masters.



           l4spim
               Controls security settings for L4 SPIM peripherals.


                      Module Instance                     Base Address                          Register Address
           l3regs                                   0xFF800000                     0xFF800018




Altera Corporation                                                                                         System Interconnect

                                                                                                              Send Feedback
<!-- p.8-45 (pdf 522) -->
cv_5v4
2020.02.28                                                                                                      l4spim      8-45

                   Offset: 0x18
                   Access: WO
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                 Bit Fields

             31        30       29      28   27   26      25    24       23     22      21   20   19       18         17     16

                                                                Reserved

             15        14       13      12   11   10      9      8        7      6      5    4     3        2         1      0

                                                   Reserved                                               scanm spim1      spim0
                                                                                                            gr
                                                                                                                  WO       WO 0x0
                                                                                                            WO   0x0
                                                                                                           0x0



             l4spim Fields

             Bit                     Name                                 Description                           Access     Reset
             2       scanmgr                      Controls whether secure or non-secure masters can              WO         0x0
                                                  access the Scan Manager slave.

                                                  Value                       Description
                                                  0x0     The slave can only be accessed by a secure
                                                          master.
                                                  0x1     The slave can only be accessed by a secure or
                                                          non-secure masters.

             1       spim1                        Controls whether secure or non-secure masters can              WO         0x0
                                                  access the SPI Master 1 slave.

                                                  Value                       Description
                                                  0x0     The slave can only be accessed by a secure
                                                          master.
                                                  0x1     The slave can only be accessed by a secure or
                                                          non-secure masters.




 System Interconnect                                                                                              Altera Corporation

         Send Feedback
<!-- p.8-46 (pdf 523) -->
                                                                                                                                 cv_5v4
    8-46         stm                                                                                                          2020.02.28

           Bit                     Name                                   Description                             Access     Reset
           0         spim0                      Controls whether secure or non-secure masters can                  WO         0x0
                                                access the SPI Master 0 slave.

                                                Value                         Description
                                                0x0     The slave can only be accessed by a secure
                                                        master.
                                                0x1     The slave can only be accessed by a secure or
                                                        non-secure masters.



           stm
                 Controls security settings for STM peripheral.


                       Module Instance                        Base Address                           Register Address
           l3regs                                     0xFF800000                        0xFF80001C


                 Offset: 0x1C
                 Access: WO
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.

                                                                 Bit Fields

           31          30     29      28   27   26      25       24      23     22      21    20      19     18         17     16

                                                                 Reserved

           15          14     13      12   11   10      9        8        7      6       5    4        3     2          1      0

                                                            Reserved                                                           s
                                                                                                                             WO 0x0




Altera Corporation                                                                                                System Interconnect

                                                                                                                     Send Feedback
<!-- p.8-47 (pdf 524) -->
cv_5v4
2020.02.28                                                                                                   lwhps2fpgaregs        8-47

             stm Fields

             Bit                     Name                                   Description                                Access     Reset
             0       s                            Controls whether secure or non-secure masters can                     WO         0x0
                                                  access the STM slave.

                                                  Value                         Description
                                                  0x0     The slave can only be accessed by a secure
                                                          master.
                                                  0x1     The slave can only be accessed by a secure or
                                                          non-secure masters.



             lwhps2fpgaregs
                Controls security settings for LWHPS2FPGA AXI Bridge Registers peripheral.


                         Module Instance                        Base Address                           Register Address
             l3regs                                     0xFF800000                        0xFF800020


                   Offset: 0x20
                   Access: WO
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                   Bit Fields

             31          30     29      28   27   26      25       24      23     22      21    20      19        18         17     16

                                                                   Reserved

             15          14     13      12   11   10      9        8        7      6       5    4        3        2          1      0

                                                              Reserved                                                              s
                                                                                                                                  WO 0x0




 System Interconnect                                                                                                     Altera Corporation

         Send Feedback
<!-- p.8-48 (pdf 525) -->
                                                                                                                                 cv_5v4
    8-48         usb1                                                                                                         2020.02.28

           lwhps2fpgaregs Fields

           Bit                     Name                                   Description                             Access     Reset
           0         s                          Controls whether secure or non-secure masters can                  WO         0x0
                                                access the LWHPS2FPGA AXI Bridge Registers slave.

                                                Value                         Description
                                                0x0     The slave can only be accessed by a secure
                                                        master.
                                                0x1     The slave can only be accessed by a secure or
                                                        non-secure masters.



           usb1
              Controls security settings for USB1 Registers peripheral.


                         Module Instance                      Base Address                           Register Address
           l3regs                                     0xFF800000                        0xFF800028


                 Offset: 0x28
                 Access: WO
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.

                                                                 Bit Fields

           31            30   29      28   27   26      25       24      23     22      21    20      19     18         17     16

                                                                 Reserved

           15            14   13      12   11   10      9        8        7      6       5    4        3     2          1      0

                                                            Reserved                                                           s
                                                                                                                             WO 0x0




Altera Corporation                                                                                                System Interconnect

                                                                                                                     Send Feedback
<!-- p.8-49 (pdf 526) -->
cv_5v4
2020.02.28                                                                                                     nanddata         8-49

             usb1 Fields

             Bit                     Name                                   Description                             Access     Reset
             0       s                            Controls whether secure or non-secure masters can                  WO         0x0
                                                  access the USB1 Registers slave.

                                                  Value                         Description
                                                  0x0     The slave can only be accessed by a secure
                                                          master.
                                                  0x1     The slave can only be accessed by a secure or
                                                          non-secure masters.



             nanddata
                Controls security settings for NAND Flash Controller Data peripheral.


                         Module Instance                        Base Address                           Register Address
             l3regs                                     0xFF800000                        0xFF80002C


                   Offset: 0x2C
                   Access: WO
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                   Bit Fields

             31          30     29      28   27   26      25       24      23     22      21    20      19     18         17     16

                                                                   Reserved

             15          14     13      12   11   10      9        8        7      6       5    4        3     2          1      0

                                                              Reserved                                                           s
                                                                                                                               WO 0x0




 System Interconnect                                                                                                  Altera Corporation

         Send Feedback
<!-- p.8-50 (pdf 527) -->
                                                                                                                                 cv_5v4
    8-50         usb0                                                                                                         2020.02.28

           nanddata Fields

           Bit                     Name                                   Description                             Access     Reset
           0         s                          Controls whether secure or non-secure masters can                  WO         0x0
                                                access the NAND Flash Controller Data slave.

                                                Value                         Description
                                                0x0     The slave can only be accessed by a secure
                                                        master.
                                                0x1     The slave can only be accessed by a secure or
                                                        non-secure masters.



           usb0
              Controls security settings for USB0 Registers peripheral.


                         Module Instance                      Base Address                           Register Address
           l3regs                                     0xFF800000                        0xFF800080


                 Offset: 0x80
                 Access: WO
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.

                                                                 Bit Fields

           31            30   29      28   27   26      25       24      23     22      21    20      19     18         17     16

                                                                 Reserved

           15            14   13      12   11   10      9        8        7      6       5    4        3     2          1      0

                                                            Reserved                                                           s
                                                                                                                             WO 0x0




Altera Corporation                                                                                                System Interconnect

                                                                                                                     Send Feedback
<!-- p.8-51 (pdf 528) -->
cv_5v4
2020.02.28                                                                                                     nandregs         8-51

             usb0 Fields

             Bit                     Name                                   Description                             Access     Reset
             0       s                            Controls whether secure or non-secure masters can                  WO         0x0
                                                  access the USB0 Registers slave.

                                                  Value                         Description
                                                  0x0     The slave can only be accessed by a secure
                                                          master.
                                                  0x1     The slave can only be accessed by a secure or
                                                          non-secure masters.



             nandregs
                Controls security settings for NAND Flash Controller Registers peripheral.


                         Module Instance                        Base Address                           Register Address
             l3regs                                     0xFF800000                        0xFF800084


                   Offset: 0x84
                   Access: WO
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                   Bit Fields

             31          30     29      28   27   26      25       24      23     22      21    20      19     18         17     16

                                                                   Reserved

             15          14     13      12   11   10      9        8        7      6       5    4        3     2          1      0

                                                              Reserved                                                           s
                                                                                                                               WO 0x0




 System Interconnect                                                                                                  Altera Corporation

         Send Feedback
<!-- p.8-52 (pdf 529) -->
                                                                                                                                 cv_5v4
    8-52         qspidata                                                                                                     2020.02.28

           nandregs Fields

           Bit                     Name                                   Description                             Access     Reset
           0         s                          Controls whether secure or non-secure masters can                  WO         0x0
                                                access the NAND Flash Controller Registers slave.

                                                Value                         Description
                                                0x0     The slave can only be accessed by a secure
                                                        master.
                                                0x1     The slave can only be accessed by a secure or
                                                        non-secure masters.



           qspidata
              Controls security settings for QSPI Flash Controller Data peripheral.


                         Module Instance                      Base Address                           Register Address
           l3regs                                     0xFF800000                        0xFF800088


                 Offset: 0x88
                 Access: WO
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.

                                                                 Bit Fields

           31            30   29      28   27   26      25       24      23     22      21    20      19     18         17     16

                                                                 Reserved

           15            14   13      12   11   10      9        8        7      6       5    4        3     2          1      0

                                                            Reserved                                                           s
                                                                                                                             WO 0x0




Altera Corporation                                                                                                System Interconnect

                                                                                                                     Send Feedback
<!-- p.8-53 (pdf 530) -->
cv_5v4
2020.02.28                                                                                                   fpgamgrdata        8-53

             qspidata Fields

             Bit                     Name                                   Description                             Access     Reset
             0       s                            Controls whether secure or non-secure masters can                  WO         0x0
                                                  access the QSPI Flash Controller Data slave.

                                                  Value                         Description
                                                  0x0     The slave can only be accessed by a secure
                                                          master.
                                                  0x1     The slave can only be accessed by a secure or
                                                          non-secure masters.



             fpgamgrdata
                Controls security settings for FPGA Manager Data peripheral.


                         Module Instance                        Base Address                           Register Address
             l3regs                                     0xFF800000                        0xFF80008C


                   Offset: 0x8C
                   Access: WO
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                   Bit Fields

             31          30     29      28   27   26      25       24      23     22      21    20      19     18         17     16

                                                                   Reserved

             15          14     13      12   11   10      9        8        7      6       5    4        3     2          1      0

                                                              Reserved                                                           s
                                                                                                                               WO 0x0




 System Interconnect                                                                                                  Altera Corporation

         Send Feedback
<!-- p.8-54 (pdf 531) -->
                                                                                                                                 cv_5v4
    8-54         hps2fpgaregs                                                                                                 2020.02.28

           fpgamgrdata Fields

           Bit                     Name                                   Description                             Access     Reset
           0         s                          Controls whether secure or non-secure masters can                  WO         0x0
                                                access the FPGA Manager Data slave.

                                                Value                         Description
                                                0x0     The slave can only be accessed by a secure
                                                        master.
                                                0x1     The slave can only be accessed by a secure or
                                                        non-secure masters.



           hps2fpgaregs
              Controls security settings for HPS2FPGA AXI Bridge Registers peripheral.


                         Module Instance                      Base Address                           Register Address
           l3regs                                     0xFF800000                        0xFF800090


                 Offset: 0x90
                 Access: WO
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.

                                                                 Bit Fields

           31            30   29      28   27   26      25       24      23     22      21    20      19     18         17     16

                                                                 Reserved

           15            14   13      12   11   10      9        8        7      6       5    4        3     2          1      0

                                                            Reserved                                                           s
                                                                                                                             WO 0x0




Altera Corporation                                                                                                System Interconnect

                                                                                                                     Send Feedback
<!-- p.8-55 (pdf 532) -->
cv_5v4
2020.02.28                                                                                                             acp      8-55

             hps2fpgaregs Fields

             Bit                     Name                                   Description                             Access     Reset
             0       s                            Controls whether secure or non-secure masters can                  WO         0x0
                                                  access the HPS2FPGA AXI Bridge Registers slave.

                                                  Value                         Description
                                                  0x0     The slave can only be accessed by a secure
                                                          master.
                                                  0x1     The slave can only be accessed by a secure or
                                                          non-secure masters.



             acp
                   Controls security settings for MPU ACP peripheral.


                         Module Instance                        Base Address                           Register Address
             l3regs                                     0xFF800000                        0xFF800094


                   Offset: 0x94
                   Access: WO
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                   Bit Fields

             31          30     29      28   27   26      25       24      23     22      21    20      19     18         17     16

                                                                   Reserved

             15          14     13      12   11   10      9        8        7      6       5    4        3     2          1      0

                                                              Reserved                                                           s
                                                                                                                               WO 0x0




 System Interconnect                                                                                                  Altera Corporation

         Send Feedback
<!-- p.8-56 (pdf 533) -->
                                                                                                                                 cv_5v4
    8-56         rom                                                                                                          2020.02.28

           acp Fields

           Bit                     Name                                   Description                             Access     Reset
           0         s                          Controls whether secure or non-secure masters can                  WO         0x0
                                                access the MPU ACP slave.

                                                Value                         Description
                                                0x0     The slave can only be accessed by a secure
                                                        master.
                                                0x1     The slave can only be accessed by a secure or
                                                        non-secure masters.



           rom
              Controls security settings for ROM peripheral.


                         Module Instance                      Base Address                           Register Address
           l3regs                                     0xFF800000                        0xFF800098


                 Offset: 0x98
                 Access: WO
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.

                                                                 Bit Fields

           31            30   29      28   27   26      25       24      23     22      21    20      19     18         17     16

                                                                 Reserved

           15            14   13      12   11   10      9        8        7      6       5    4        3     2          1      0

                                                            Reserved                                                           s
                                                                                                                             WO 0x0




Altera Corporation                                                                                                System Interconnect

                                                                                                                     Send Feedback
<!-- p.8-57 (pdf 534) -->
cv_5v4
2020.02.28                                                                                                           ocram      8-57

             rom Fields

             Bit                     Name                                   Description                             Access     Reset
             0       s                            Controls whether secure or non-secure masters can                  WO         0x0
                                                  access the ROM slave.

                                                  Value                         Description
                                                  0x0     The slave can only be accessed by a secure
                                                          master.
                                                  0x1     The slave can only be accessed by a secure or
                                                          non-secure masters.



             ocram
                 Controls security settings for On-chip RAM peripheral.


                         Module Instance                        Base Address                           Register Address
             l3regs                                     0xFF800000                        0xFF80009C


                   Offset: 0x9C
                   Access: WO
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                   Bit Fields

             31          30     29      28   27   26      25       24      23     22      21    20      19     18         17     16

                                                                   Reserved

             15          14     13      12   11   10      9        8        7      6       5    4        3     2          1      0

                                                              Reserved                                                           s
                                                                                                                               WO 0x0




 System Interconnect                                                                                                  Altera Corporation

         Send Feedback
<!-- p.8-58 (pdf 535) -->
                                                                                                                                 cv_5v4
    8-58         sdrdata                                                                                                      2020.02.28

           ocram Fields

           Bit                     Name                                   Description                             Access     Reset
           0         s                          Controls whether secure or non-secure masters can                  WO         0x0
                                                access the On-chip RAM slave.

                                                Value                         Description
                                                0x0     The slave can only be accessed by a secure
                                                        master.
                                                0x1     The slave can only be accessed by a secure or
                                                        non-secure masters.



           sdrdata
               Controls security settings for SDRAM Data peripheral.


                         Module Instance                      Base Address                           Register Address
           l3regs                                     0xFF800000                        0xFF8000A0


                 Offset: 0xA0
                 Access: WO
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.

                                                                 Bit Fields

           31            30   29      28   27   26      25       24      23     22      21    20      19     18         17     16

                                                                 Reserved

           15            14   13      12   11   10      9        8        7      6       5    4        3     2          1      0

                                                            Reserved                                                           s
                                                                                                                             WO 0x0




Altera Corporation                                                                                                System Interconnect

                                                                                                                     Send Feedback
<!-- p.8-59 (pdf 536) -->
cv_5v4
2020.02.28                                                                     ID Register Group Register Descriptions     8-59

             sdrdata Fields

             Bit                Name                                  Description                             Access     Reset
             0       s                           Controls whether secure or non-secure masters can              WO        0x0
                                                 access the SDRAM Data slave.

                                                 Value                    Description
                                                 0x0     The slave can only be accessed by a secure
                                                         master.
                                                 0x1     The slave can only be accessed by a secure or
                                                         non-secure masters.



      ID Register Group Register Descriptions
                   Contains registers that identify the Arm NIC-301 IP Core.
                   Offset: 0x1000

                   periph_id_4 on page 8-59
                   JEP106 continuation code
                   periph_id_0 on page 8-60
                   Peripheral ID0
                   periph_id_1 on page 8-61
                   Peripheral ID1
                   periph_id_2 on page 8-61
                   Peripheral ID2
                   periph_id_3 on page 8-62
                   Peripheral ID3
                   comp_id_0 on page 8-63
                   Component ID0
                   comp_id_1 on page 8-63
                   Component ID1
                   comp_id_2 on page 8-64
                   Component ID2
                   comp_id_3 on page 8-65
                   Component ID3

             periph_id_4
                 JEP106 continuation code


                         Module Instance                     Base Address                         Register Address
             l3regs                                    0xFF800000                   0xFF801FD0



 System Interconnect                                                                                             Altera Corporation

         Send Feedback
<!-- p.8-60 (pdf 537) -->
                                                                                                                                   cv_5v4
    8-60         periph_id_0                                                                                                    2020.02.28

                 Offset: 0x1FD0
                 Access: RO
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.

                                                                   Bit Fields

           31         30       29      28       27   26     25     24      23     22      21    20      19     18         17     16

                                                                   Reserved

           15         14       13      12       11   10     9      8        7     6        5    4        3     2          1      0

                                     Reserved                                                   periph_id_4
                                                                                                     RO 0x4



           periph_id_4 Fields

           Bit                      Name                                    Description                             Access     Reset
           7:0       periph_id_4                     JEP106 continuation code                                        RO         0x4



           periph_id_0
               Peripheral ID0


                      Module Instance                            Base Address                          Register Address
           l3regs                                         0xFF800000                      0xFF801FE0


                 Offset: 0x1FE0
                 Access: RO
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.

                                                                   Bit Fields

           31         30       29      28       27   26     25     24      23     22      21    20      19     18         17     16

                                                                   Reserved

           15         14       13      12       11   10     9      8        7     6        5    4        3     2          1      0

                                     Reserved                                                        pn7to0
                                                                                                     RO 0x1




Altera Corporation                                                                                                  System Interconnect

                                                                                                                       Send Feedback
<!-- p.8-61 (pdf 538) -->
cv_5v4
2020.02.28                                                                                                      periph_id_1       8-61

             periph_id_0 Fields

             Bit                     Name                                    Description                              Access     Reset
             7:0     pn7to0                           Part Number [7:0]                                                RO         0x1



             periph_id_1
                 Peripheral ID1


                       Module Instance                            Base Address                          Register Address
             l3regs                                        0xFF800000                      0xFF801FE4


                   Offset: 0x1FE4
                   Access: RO
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                    Bit Fields

             31        30       29      28       27   26     25     24      23     22      21    20      19      18         17     16

                                                                    Reserved

             15        14       13      12       11   10     9      8        7     6        5    4        3       2         1      0

                                      Reserved                                                  jep3to0_pn11to8
                                                                                                      RO 0xB3



             periph_id_1 Fields

             Bit                     Name                                    Description                              Access     Reset
             7:0     jep3to0_pn11to8                  JEP106[3:0], Part Number [11:8]                                  RO        0xB3



             periph_id_2
                 Peripheral ID2


                       Module Instance                            Base Address                          Register Address
             l3regs                                        0xFF800000                      0xFF801FE8


                   Offset: 0x1FE8
                   Access: RO


 System Interconnect                                                                                                    Altera Corporation

         Send Feedback
<!-- p.8-62 (pdf 539) -->
                                                                                                                                     cv_5v4
    8-62         periph_id_3                                                                                                      2020.02.28

                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.

                                                                   Bit Fields

           31         30       29      28       27   26     25     24      23     22      21      20      19     18         17     16

                                                                   Reserved

           15         14       13      12       11   10     9      8        7     6        5      4        3     2          1      0

                                     Reserved                                                  rev_jepcode_jep6to4
                                                                                                       RO 0x6B



           periph_id_2 Fields

           Bit                      Name                                    Description                               Access     Reset
           7:0       rev_jepcode_jep6to4             Revision, JEP106 code flag, JEP106[6:4]                           RO        0x6B



           periph_id_3
               Peripheral ID3


                      Module Instance                            Base Address                            Register Address
           l3regs                                         0xFF800000                      0xFF801FEC


                 Offset: 0x1FEC
                 Access: RO
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.

                                                                   Bit Fields

           31         30       29      28       27   26     25     24      23     22      21      20      19     18         17     16

                                                                   Reserved

           15         14       13      12       11   10     9      8        7     6        5      4        3     2          1      0

                                     Reserved                                     rev_and                        cust_mod_num
                                                                                   RO 0x0                             RO 0x0




Altera Corporation                                                                                                    System Interconnect

                                                                                                                         Send Feedback
<!-- p.8-63 (pdf 540) -->
cv_5v4
2020.02.28                                                                                                       comp_id_0        8-63

             periph_id_3 Fields

             Bit                     Name                                    Description                              Access     Reset
             7:4     rev_and                          Revision                                                         RO         0x0

             3:0     cust_mod_num                     Customer Model Number                                            RO         0x0



             comp_id_0
                Component ID0


                       Module Instance                            Base Address                          Register Address
             l3regs                                        0xFF800000                      0xFF801FF0


                   Offset: 0x1FF0
                   Access: RO
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                    Bit Fields

             31        30       29      28       27   26     25     24      23     22      21    20       19     18         17     16

                                                                    Reserved

             15        14       13      12       11   10     9      8        7     6        5    4        3       2         1      0

                                      Reserved                                                        preamble
                                                                                                       RO 0xD



             comp_id_0 Fields

             Bit                     Name                                    Description                              Access     Reset
             7:0     preamble                         Preamble                                                         RO         0xD



             comp_id_1
                Component ID1


                       Module Instance                            Base Address                          Register Address
             l3regs                                        0xFF800000                      0xFF801FF4


                   Offset: 0x1FF4


 System Interconnect                                                                                                    Altera Corporation

         Send Feedback
<!-- p.8-64 (pdf 541) -->
                                                                                                                                      cv_5v4
    8-64         comp_id_2                                                                                                         2020.02.28

                 Access: RO
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.

                                                                  Bit Fields

           31         30      29      28       27   26     25     24      23     22      21       20       19     18         17     16

                                                                  Reserved

           15         14      13      12       11   10     9      8        7     6        5       4        3      2          1      0

                                    Reserved                                                  genipcompcls_preamble
                                                                                                       RO 0xF0



           comp_id_1 Fields

           Bit                     Name                                    Description                                 Access     Reset
           7:0       genipcompcls_preamble          Generic IP component class, Preamble                                RO        0xF0



           comp_id_2
              Component ID2


                      Module Instance                           Base Address                             Register Address
           l3regs                                        0xFF800000                      0xFF801FF8


                 Offset: 0x1FF8
                 Access: RO
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.

                                                                  Bit Fields

           31         30      29      28       27   26     25     24      23     22      21       20       19     18         17     16

                                                                  Reserved

           15         14      13      12       11   10     9      8        7     6        5       4        3      2          1      0

                                    Reserved                                                           preamble
                                                                                                        RO 0x5




Altera Corporation                                                                                                     System Interconnect

                                                                                                                          Send Feedback
<!-- p.8-65 (pdf 542) -->
cv_5v4
2020.02.28                                                                                                        comp_id_3        8-65

             comp_id_2 Fields

             Bit                      Name                                    Description                              Access     Reset
             7:0      preamble                         Preamble                                                         RO         0x5



             comp_id_3
                Component ID3


                        Module Instance                            Base Address                          Register Address
             l3regs                                         0xFF800000                      0xFF801FFC


                   Offset: 0x1FFC
                   Access: RO
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                     Bit Fields

             31        30        29      28       27   26     25     24      23     22      21    20       19     18         17     16

                                                                     Reserved

             15        14        13      12       11   10     9      8        7     6        5    4        3       2         1      0

                                       Reserved                                                        preamble
                                                                                                       RO 0xB1



             comp_id_3 Fields

             Bit                      Name                                    Description                              Access     Reset
             7:0      preamble                         Preamble                                                         RO        0xB1



      Master Register Group Register Descriptions
                   Registers associated with master interfaces in the L3 Interconnect. Note that a master in the L3
                   Interconnect connects to a slave in a module.
                   Offset: 0x2000

             L4 MAIN Register Descriptions
                Registers associated with the L4 MAIN master. This master is used to access the APB slaves on the L4
                MAIN bus.
                   Offset: 0x0



 System Interconnect                                                                                                     Altera Corporation

         Send Feedback
<!-- p.8-66 (pdf 543) -->
                                                                                                                                  cv_5v4
    8-66         fn_mod_bm_iss                                                                                                 2020.02.28

                 fn_mod_bm_iss on page 8-66
                 Sets the issuing capability of the preceding switch arbitration scheme to multiple or single outstanding
                 transactions.

           fn_mod_bm_iss
              Sets the issuing capability of the preceding switch arbitration scheme to multiple or single outstanding
              transactions.


                      Module Instance                         Base Address                            Register Address
           l3regs                                      0xFF800000                        0xFF802008


                 Offset: 0x2008
                 Access: RW
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.

                                                                  Bit Fields

           31         30      29      28   27    26      25       24      23     22      21    20      19     18         17     16

                                                                  Reserved

           15         14      13      12   11    10      9        8        7     6        5    4        3     2          1      0

                                                       Reserved                                                        wr       rd
                                                                                                                       RW     RW 0x0
                                                                                                                      0x0



           fn_mod_bm_iss Fields

           Bit                     Name                                    Description                             Access     Reset
           1         wr                                                                                             RW         0x0
                                                 Value                         Description
                                                 0x0     Multiple outstanding write transactions
                                                 0x1     Only a single outstanding write transaction

           0         rd                                                                                             RW         0x0
                                                 Value                         Description
                                                 0x0     Multiple outstanding read transactions
                                                 0x1     Only a single outstanding read transaction



           L4 SP Register Descriptions
               Registers associated with the L4 SP master. This master is used to access the APB slaves on the L4 SP bus.



Altera Corporation                                                                                                 System Interconnect

                                                                                                                      Send Feedback
<!-- p.8-67 (pdf 544) -->
cv_5v4
2020.02.28                                                                                                    fn_mod_bm_iss        8-67

                   Offset: 0x1000

                   fn_mod_bm_iss on page 8-67
                   Sets the issuing capability of the preceding switch arbitration scheme to multiple or single outstanding
                   transactions.

             fn_mod_bm_iss
                Sets the issuing capability of the preceding switch arbitration scheme to multiple or single outstanding
                transactions.


                        Module Instance                         Base Address                            Register Address
             l3regs                                      0xFF800000                        0xFF803008


                   Offset: 0x3008
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                    Bit Fields

             31        30       29      28   27    26      25       24      23     22      21    20      19       18         17     16

                                                                    Reserved

             15        14       13      12   11    10      9        8        7     6        5    4        3        2         1      0

                                                         Reserved                                                          wr       rd
                                                                                                                           RW     RW 0x0
                                                                                                                          0x0



             fn_mod_bm_iss Fields

             Bit                     Name                                    Description                               Access     Reset
             1        wr                                                                                                RW         0x0
                                                   Value                         Description
                                                   0x0     Multiple outstanding write transactions
                                                   0x1     Only a single outstanding write transaction

             0        rd                                                                                                RW         0x0
                                                   Value                         Description
                                                   0x0     Multiple outstanding read transactions
                                                   0x1     Only a single outstanding read transaction




 System Interconnect                                                                                                     Altera Corporation

         Send Feedback
<!-- p.8-68 (pdf 545) -->
                                                                                                                                  cv_5v4
    8-68         L4 MP Register Descriptions                                                                                   2020.02.28

           L4 MP Register Descriptions
              Registers associated with the L4 MP master. This master is used to access the APB slaves on the L4 MP
              bus.
                 Offset: 0x2000

                 fn_mod_bm_iss on page 8-68
                 Sets the issuing capability of the preceding switch arbitration scheme to multiple or single outstanding
                 transactions.

           fn_mod_bm_iss
              Sets the issuing capability of the preceding switch arbitration scheme to multiple or single outstanding
              transactions.


                      Module Instance                         Base Address                            Register Address
           l3regs                                      0xFF800000                        0xFF804008


                 Offset: 0x4008
                 Access: RW
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.

                                                                  Bit Fields

           31         30      29      28   27    26      25       24      23     22      21    20      19     18         17     16

                                                                  Reserved

           15         14      13      12   11    10      9        8        7     6        5    4        3     2          1      0

                                                       Reserved                                                        wr       rd
                                                                                                                       RW     RW 0x0
                                                                                                                      0x0



           fn_mod_bm_iss Fields

           Bit                     Name                                    Description                             Access     Reset
           1         wr                                                                                             RW         0x0
                                                 Value                         Description
                                                 0x0     Multiple outstanding write transactions
                                                 0x1     Only a single outstanding write transaction




Altera Corporation                                                                                                 System Interconnect

                                                                                                                      Send Feedback
<!-- p.8-69 (pdf 546) -->
cv_5v4
2020.02.28                                                                                      L4 OSC1 Register Descriptions       8-69

             Bit                     Name                                    Description                                Access     Reset
             0        rd                                                                                                 RW         0x0
                                                   Value                         Description
                                                   0x0     Multiple outstanding read transactions
                                                   0x1     Only a single outstanding read transaction



             L4 OSC1 Register Descriptions
                 Registers associated with the L4 OSC1 master. This master is used to access the APB slaves on the L4
                 OSC1 bus.
                   Offset: 0x3000

                   fn_mod_bm_iss on page 8-69
                   Sets the issuing capability of the preceding switch arbitration scheme to multiple or single outstanding
                   transactions.

             fn_mod_bm_iss
                Sets the issuing capability of the preceding switch arbitration scheme to multiple or single outstanding
                transactions.


                        Module Instance                         Base Address                             Register Address
             l3regs                                      0xFF800000                        0xFF805008


                   Offset: 0x5008
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                    Bit Fields

             31        30       29      28   27    26      25       24      23     22      21       20     19      18         17     16

                                                                    Reserved

             15        14       13      12   11    10      9        8        7     6        5       4       3      2          1      0

                                                         Reserved                                                           wr       rd
                                                                                                                            RW     RW 0x0
                                                                                                                           0x0




 System Interconnect                                                                                                      Altera Corporation

         Send Feedback
<!-- p.8-70 (pdf 547) -->
                                                                                                                          cv_5v4
    8-70         L4 SPIM Register Descriptions                                                                         2020.02.28

           fn_mod_bm_iss Fields

           Bit                 Name                                   Description                          Access     Reset
           1         wr                                                                                      RW        0x0
                                                 Value                     Description
                                                 0x0     Multiple outstanding write transactions
                                                 0x1     Only a single outstanding write transaction

           0         rd                                                                                      RW        0x0
                                                 Value                     Description
                                                 0x0     Multiple outstanding read transactions
                                                 0x1     Only a single outstanding read transaction



           L4 SPIM Register Descriptions
               Registers associated with the L4 SPIM master. This master is used to access the APB slaves on the L4 SPIM
               bus.
                 Offset: 0x4000

                 fn_mod_bm_iss on page 8-70
                 Sets the issuing capability of the preceding switch arbitration scheme to multiple or single outstanding
                 transactions.

           fn_mod_bm_iss
              Sets the issuing capability of the preceding switch arbitration scheme to multiple or single outstanding
              transactions.


                      Module Instance                       Base Address                         Register Address
           l3regs                                      0xFF800000                   0xFF806008


                 Offset: 0x6008
                 Access: RW
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.




Altera Corporation                                                                                          System Interconnect

                                                                                                               Send Feedback
<!-- p.8-71 (pdf 548) -->
cv_5v4
2020.02.28                                                                                      STM Register Descriptions        8-71

                                                                    Bit Fields

             31        30       29      28   27    26      25       24      23     22      21    20      19     18         17     16

                                                                    Reserved

             15        14       13      12   11    10      9        8        7     6        5    4        3     2          1      0

                                                         Reserved                                                        wr       rd
                                                                                                                         RW     RW 0x0
                                                                                                                        0x0



             fn_mod_bm_iss Fields

             Bit                     Name                                    Description                             Access     Reset
             1        wr                                                                                              RW         0x0
                                                   Value                         Description
                                                   0x0     Multiple outstanding write transactions
                                                   0x1     Only a single outstanding write transaction

             0        rd                                                                                              RW         0x0
                                                   Value                         Description
                                                   0x0     Multiple outstanding read transactions
                                                   0x1     Only a single outstanding read transaction



             STM Register Descriptions
                Registers associated with the STM master. This master is used to access the STM AXI slave.
                   Offset: 0x5000

                   fn_mod_bm_iss on page 8-71
                   Sets the issuing capability of the preceding switch arbitration scheme to multiple or single outstanding
                   transactions.
                   fn_mod on page 8-72
                   Sets the block issuing capability to multiple or single outstanding transactions.

             fn_mod_bm_iss
                Sets the issuing capability of the preceding switch arbitration scheme to multiple or single outstanding
                transactions.


                        Module Instance                         Base Address                            Register Address
             l3regs                                      0xFF800000                        0xFF807008


                   Offset: 0x7008
                   Access: RW


 System Interconnect                                                                                                   Altera Corporation

         Send Feedback
<!-- p.8-72 (pdf 549) -->
                                                                                                                                 cv_5v4
    8-72         fn_mod                                                                                                       2020.02.28

                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.

                                                                 Bit Fields

           31         30      29      28   27   26      25       24      23     22      21    20      19     18         17     16

                                                                 Reserved

           15         14      13      12   11   10      9        8        7     6        5    4        3     2          1      0

                                                      Reserved                                                        wr       rd
                                                                                                                      RW     RW 0x0
                                                                                                                     0x0



           fn_mod_bm_iss Fields

           Bit                     Name                                   Description                             Access     Reset
           1         wr                                                                                            RW         0x0
                                                Value                         Description
                                                0x0     Multiple outstanding write transactions
                                                0x1     Only a single outstanding write transaction

           0         rd                                                                                            RW         0x0
                                                Value                         Description
                                                0x0     Multiple outstanding read transactions
                                                0x1     Only a single outstanding read transaction



           fn_mod
              Sets the block issuing capability to multiple or single outstanding transactions.


                      Module Instance                        Base Address                            Register Address
           l3regs                                     0xFF800000                        0xFF807108


                 Offset: 0x7108
                 Access: RW
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.




Altera Corporation                                                                                                System Interconnect

                                                                                                                     Send Feedback
<!-- p.8-73 (pdf 550) -->
cv_5v4
2020.02.28                                                                              LWHPS2FPGA Register Descriptions         8-73

                                                                    Bit Fields

             31        30     29      28    27     26      25       24      23     22      21    20      19     18         17     16

                                                                    Reserved

             15        14     13      12    11     10      9        8        7     6        5    4        3     2          1      0

                                                         Reserved                                                        wr       rd
                                                                                                                         RW     RW 0x0
                                                                                                                        0x0



             fn_mod Fields

             Bit                   Name                                      Description                             Access     Reset
             1        wr                                                                                              RW         0x0
                                                   Value                         Description
                                                   0x0     Multiple outstanding write transactions
                                                   0x1     Only a single outstanding write transaction

             0        rd                                                                                              RW         0x0
                                                   Value                         Description
                                                   0x0     Multiple outstanding read transactions
                                                   0x1     Only a single outstanding read transaction



             LWHPS2FPGA Register Descriptions
                Registers associated with the LWHPS2FPGA AXI Bridge master. This master is used to access the
                LWHPS2FPGA AXI Bridge slave. This slave is used to access the registers for all 3 AXI bridges and to
                access slaves in the FPGA connected to the LWHPS2FPGA AXI Bridge.
                   Offset: 0x6000

                   fn_mod_bm_iss on page 8-73
                   Sets the issuing capability of the preceding switch arbitration scheme to multiple or single outstanding
                   transactions.
                   fn_mod on page 8-74
                   Sets the block issuing capability to multiple or single outstanding transactions.

             fn_mod_bm_iss
                Sets the issuing capability of the preceding switch arbitration scheme to multiple or single outstanding
                transactions.


                        Module Instance                         Base Address                            Register Address
             l3regs                                      0xFF800000                        0xFF808008


                   Offset: 0x8008

 System Interconnect                                                                                                   Altera Corporation

         Send Feedback
<!-- p.8-74 (pdf 551) -->
                                                                                                                                 cv_5v4
    8-74         fn_mod                                                                                                       2020.02.28

                 Access: RW
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.

                                                                 Bit Fields

           31         30      29      28   27   26      25       24      23     22      21    20      19     18         17     16

                                                                 Reserved

           15         14      13      12   11   10      9        8        7     6        5    4        3     2          1      0

                                                      Reserved                                                        wr       rd
                                                                                                                      RW     RW 0x0
                                                                                                                     0x0



           fn_mod_bm_iss Fields

           Bit                     Name                                   Description                             Access     Reset
           1         wr                                                                                            RW         0x0
                                                Value                         Description
                                                0x0     Multiple outstanding write transactions
                                                0x1     Only a single outstanding write transaction

           0         rd                                                                                            RW         0x0
                                                Value                         Description
                                                0x0     Multiple outstanding read transactions
                                                0x1     Only a single outstanding read transaction



           fn_mod
              Sets the block issuing capability to multiple or single outstanding transactions.


                      Module Instance                        Base Address                            Register Address
           l3regs                                     0xFF800000                        0xFF808108


                 Offset: 0x8108
                 Access: RW
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.




Altera Corporation                                                                                                System Interconnect

                                                                                                                     Send Feedback
<!-- p.8-75 (pdf 552) -->
cv_5v4
2020.02.28                                                                                      USB1 Register Descriptions       8-75

                                                                    Bit Fields

             31        30       29      28   27    26      25       24      23     22      21    20      19     18         17     16

                                                                    Reserved

             15        14       13      12   11    10      9        8        7     6        5     4       3     2          1      0

                                                         Reserved                                                        wr       rd
                                                                                                                         RW     RW 0x0
                                                                                                                        0x0



             fn_mod Fields

             Bit                     Name                                    Description                             Access     Reset
             1        wr                                                                                              RW         0x0
                                                   Value                         Description
                                                   0x0     Multiple outstanding write transactions
                                                   0x1     Only a single outstanding write transaction

             0        rd                                                                                              RW         0x0
                                                   Value                         Description
                                                   0x0     Multiple outstanding read transactions
                                                   0x1     Only a single outstanding read transaction



             USB1 Register Descriptions
                Registers associated with the USB1 master. This master is used to access the registers in USB1.
                   Offset: 0x8000

                   fn_mod_bm_iss on page 8-75
                   Sets the issuing capability of the preceding switch arbitration scheme to multiple or single outstanding
                   transactions.
                   ahb_cntl on page 8-76
                   Sets the block issuing capability to one outstanding transaction.

             fn_mod_bm_iss
                Sets the issuing capability of the preceding switch arbitration scheme to multiple or single outstanding
                transactions.


                        Module Instance                         Base Address                            Register Address
             l3regs                                      0xFF800000                        0xFF80A008


                   Offset: 0xA008
                   Access: RW


 System Interconnect                                                                                                   Altera Corporation

         Send Feedback
<!-- p.8-76 (pdf 553) -->
                                                                                                                                 cv_5v4
    8-76         ahb_cntl                                                                                                     2020.02.28

                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.

                                                                 Bit Fields

           31         30      29      28   27   26      25       24      23     22      21    20      19     18         17     16

                                                                 Reserved

           15         14      13      12   11   10      9        8        7     6        5    4        3     2          1      0

                                                      Reserved                                                        wr       rd
                                                                                                                      RW     RW 0x0
                                                                                                                     0x0



           fn_mod_bm_iss Fields

           Bit                     Name                                   Description                             Access     Reset
           1         wr                                                                                            RW         0x0
                                                Value                         Description
                                                0x0     Multiple outstanding write transactions
                                                0x1     Only a single outstanding write transaction

           0         rd                                                                                            RW         0x0
                                                Value                         Description
                                                0x0     Multiple outstanding read transactions
                                                0x1     Only a single outstanding read transaction



           ahb_cntl
              Sets the block issuing capability to one outstanding transaction.


                      Module Instance                        Base Address                            Register Address
           l3regs                                     0xFF800000                        0xFF80A044


                 Offset: 0xA044
                 Access: RW
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.




Altera Corporation                                                                                                System Interconnect

                                                                                                                     Send Feedback
<!-- p.8-77 (pdf 554) -->
cv_5v4
2020.02.28                                                                                 NANDDATA Register Descriptions       8-77

                                                                    Bit Fields

             31        30     29      28    27     26      25       24      23     22      21     20     19    18         17     16

                                                                    Reserved

             15        14     13      12    11     10      9        8        7      6      5      4      3      2         1       0

                                                         Reserved                                                     force    decerr_
                                                                                                                      _incr       en
                                                                                                                        RW     RW 0x0
                                                                                                                       0x0



             ahb_cntl Fields

             Bit                   Name                                      Description                            Access     Reset
             1        force_incr                                                                                     RW         0x0
                                                   Value                         Description
                                                   0x0     Multiple outstanding write transactions
                                                   0x1     If a beat is received that has no write data
                                                           strobes set, that write data beat is replaced
                                                           with an IDLE beat. Also, causes all transac‐
                                                           tions that are to be output to the AHB
                                                           domain to be an undefined length INCR.

             0        decerr_en                                                                                      RW         0x0
                                                   Value                         Description
                                                   0x0     No DECERR response.
                                                   0x1     If the AHB protocol conversion function
                                                           receives an unaligned address or a write data
                                                           beat without all the byte strobes set, creates a
                                                           DECERR response.



             NANDDATA Register Descriptions
               Registers associated with the NANDDATA master. This master is used to access data in the NAND flash
               controller.
                   Offset: 0x9000

                   fn_mod_bm_iss on page 8-77
                   Sets the issuing capability of the preceding switch arbitration scheme to multiple or single outstanding
                   transactions.
                   fn_mod on page 8-78
                   Sets the block issuing capability to multiple or single outstanding transactions.

             fn_mod_bm_iss
                Sets the issuing capability of the preceding switch arbitration scheme to multiple or single outstanding
                transactions.


 System Interconnect                                                                                                  Altera Corporation

         Send Feedback
<!-- p.8-78 (pdf 555) -->
                                                                                                                                 cv_5v4
    8-78         fn_mod                                                                                                       2020.02.28

                      Module Instance                        Base Address                            Register Address
           l3regs                                     0xFF800000                        0xFF80B008


                 Offset: 0xB008
                 Access: RW
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.

                                                                 Bit Fields

           31         30      29      28   27   26      25       24      23     22      21    20      19     18         17     16

                                                                 Reserved

           15         14      13      12   11   10      9        8        7     6        5    4        3     2          1      0

                                                      Reserved                                                        wr       rd
                                                                                                                      RW     RW 0x0
                                                                                                                     0x0



           fn_mod_bm_iss Fields

           Bit                     Name                                   Description                             Access     Reset
           1         wr                                                                                            RW         0x0
                                                Value                         Description
                                                0x0     Multiple outstanding write transactions
                                                0x1     Only a single outstanding write transaction

           0         rd                                                                                            RW         0x0
                                                Value                         Description
                                                0x0     Multiple outstanding read transactions
                                                0x1     Only a single outstanding read transaction



           fn_mod
              Sets the block issuing capability to multiple or single outstanding transactions.


                      Module Instance                        Base Address                            Register Address
           l3regs                                     0xFF800000                        0xFF80B108


                 Offset: 0xB108
                 Access: RW



Altera Corporation                                                                                                System Interconnect

                                                                                                                     Send Feedback
<!-- p.8-79 (pdf 556) -->
cv_5v4
2020.02.28                                                                                      USB0 Register Descriptions       8-79

                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                    Bit Fields

             31        30     29      28    27     26      25       24      23     22      21    20      19     18         17     16

                                                                    Reserved

             15        14     13      12    11     10      9        8        7     6        5     4       3     2          1      0

                                                         Reserved                                                        wr       rd
                                                                                                                         RW     RW 0x0
                                                                                                                        0x0



             fn_mod Fields

             Bit                   Name                                      Description                             Access     Reset
             1        wr                                                                                              RW         0x0
                                                   Value                         Description
                                                   0x0     Multiple outstanding write transactions
                                                   0x1     Only a single outstanding write transaction

             0        rd                                                                                              RW         0x0
                                                   Value                         Description
                                                   0x0     Multiple outstanding read transactions
                                                   0x1     Only a single outstanding read transaction



             USB0 Register Descriptions
                Registers associated with the USB0 master. This master is used to access the registers in USB0.
                   Offset: 0x1e000

                   fn_mod_bm_iss on page 8-79
                   Sets the issuing capability of the preceding switch arbitration scheme to multiple or single outstanding
                   transactions.
                   ahb_cntl on page 8-80
                   Sets the block issuing capability to one outstanding transaction.

             fn_mod_bm_iss
                Sets the issuing capability of the preceding switch arbitration scheme to multiple or single outstanding
                transactions.


                        Module Instance                         Base Address                            Register Address
             l3regs                                      0xFF800000                        0xFF820008


 System Interconnect                                                                                                   Altera Corporation

         Send Feedback
<!-- p.8-80 (pdf 557) -->
                                                                                                                                 cv_5v4
    8-80         ahb_cntl                                                                                                     2020.02.28

                 Offset: 0x20008
                 Access: RW
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.

                                                                 Bit Fields

           31         30      29      28   27   26      25       24      23     22      21    20      19     18         17     16

                                                                 Reserved

           15         14      13      12   11   10      9        8        7     6        5    4        3     2          1      0

                                                      Reserved                                                        wr       rd
                                                                                                                      RW     RW 0x0
                                                                                                                     0x0



           fn_mod_bm_iss Fields

           Bit                     Name                                   Description                             Access     Reset
           1         wr                                                                                            RW         0x0
                                                Value                         Description
                                                0x0     Multiple outstanding write transactions
                                                0x1     Only a single outstanding write transaction

           0         rd                                                                                            RW         0x0
                                                Value                         Description
                                                0x0     Multiple outstanding read transactions
                                                0x1     Only a single outstanding read transaction



           ahb_cntl
              Sets the block issuing capability to one outstanding transaction.


                      Module Instance                        Base Address                            Register Address
           l3regs                                     0xFF800000                        0xFF820044


                 Offset: 0x20044
                 Access: RW
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.




Altera Corporation                                                                                                System Interconnect

                                                                                                                     Send Feedback
<!-- p.8-81 (pdf 558) -->
cv_5v4
2020.02.28                                                                                 NANDREGS Register Descriptions       8-81

                                                                    Bit Fields

             31        30     29      28    27     26      25       24      23     22      21     20    19     18         17     16

                                                                    Reserved

             15        14     13      12    11     10      9        8        7      6      5      4      3      2         1       0

                                                         Reserved                                                     force    decerr_
                                                                                                                      _incr       en
                                                                                                                        RW     RW 0x0
                                                                                                                       0x0



             ahb_cntl Fields

             Bit                   Name                                      Description                            Access     Reset
             1        force_incr                                                                                     RW         0x0
                                                   Value                         Description
                                                   0x0     Multiple outstanding write transactions
                                                   0x1     If a beat is received that has no write data
                                                           strobes set, that write data beat is replaced
                                                           with an IDLE beat. Also, causes all transac‐
                                                           tions that are to be output to the AHB
                                                           domain to be an undefined length INCR.

             0        decerr_en                                                                                      RW         0x0
                                                   Value                         Description
                                                   0x0     No DECERR response.
                                                   0x1     If the AHB protocol conversion function
                                                           receives an unaligned address or a write data
                                                           beat without all the byte strobes set, creates a
                                                           DECERR response.



             NANDREGS Register Descriptions
               Registers associated with the NANDREGS master. This master is used to access the registers in the NAND
               flash controller.
                   Offset: 0x1f000

                   fn_mod_bm_iss on page 8-81
                   Sets the issuing capability of the preceding switch arbitration scheme to multiple or single outstanding
                   transactions.
                   fn_mod on page 8-82
                   Sets the block issuing capability to multiple or single outstanding transactions.

             fn_mod_bm_iss
                Sets the issuing capability of the preceding switch arbitration scheme to multiple or single outstanding
                transactions.


 System Interconnect                                                                                                  Altera Corporation

         Send Feedback
<!-- p.8-82 (pdf 559) -->
                                                                                                                                 cv_5v4
    8-82         fn_mod                                                                                                       2020.02.28

                      Module Instance                        Base Address                            Register Address
           l3regs                                     0xFF800000                        0xFF821008


                 Offset: 0x21008
                 Access: RW
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.

                                                                 Bit Fields

           31         30      29      28   27   26      25       24      23     22      21    20      19     18         17     16

                                                                 Reserved

           15         14      13      12   11   10      9        8        7     6        5    4        3     2          1      0

                                                      Reserved                                                        wr       rd
                                                                                                                      RW     RW 0x0
                                                                                                                     0x0



           fn_mod_bm_iss Fields

           Bit                     Name                                   Description                             Access     Reset
           1         wr                                                                                            RW         0x0
                                                Value                         Description
                                                0x0     Multiple outstanding write transactions
                                                0x1     Only a single outstanding write transaction

           0         rd                                                                                            RW         0x0
                                                Value                         Description
                                                0x0     Multiple outstanding read transactions
                                                0x1     Only a single outstanding read transaction



           fn_mod
              Sets the block issuing capability to multiple or single outstanding transactions.


                      Module Instance                        Base Address                            Register Address
           l3regs                                     0xFF800000                        0xFF821108


                 Offset: 0x21108
                 Access: RW



Altera Corporation                                                                                                System Interconnect

                                                                                                                     Send Feedback
<!-- p.8-83 (pdf 560) -->
cv_5v4
2020.02.28                                                                                  QSPIDATA Register Descriptions       8-83

                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                    Bit Fields

             31        30     29      28    27     26      25       24      23     22      21     20     19     18         17     16

                                                                    Reserved

             15        14     13      12    11     10      9        8        7     6       5      4      3      2          1      0

                                                         Reserved                                                        wr       rd
                                                                                                                         RW     RW 0x0
                                                                                                                        0x0



             fn_mod Fields

             Bit                   Name                                      Description                             Access     Reset
             1        wr                                                                                              RW         0x0
                                                   Value                         Description
                                                   0x0     Multiple outstanding write transactions
                                                   0x1     Only a single outstanding write transaction

             0        rd                                                                                              RW         0x0
                                                   Value                         Description
                                                   0x0     Multiple outstanding read transactions
                                                   0x1     Only a single outstanding read transaction



             QSPIDATA Register Descriptions
                Registers associated with the QSPIDATA master. This master is used to access data in the QSPI flash
                controller.
                   Offset: 0x20000

                   fn_mod_bm_iss on page 8-83
                   Sets the issuing capability of the preceding switch arbitration scheme to multiple or single outstanding
                   transactions.
                   ahb_cntl on page 8-84
                   Sets the block issuing capability to one outstanding transaction.

             fn_mod_bm_iss
                Sets the issuing capability of the preceding switch arbitration scheme to multiple or single outstanding
                transactions.




 System Interconnect                                                                                                   Altera Corporation

         Send Feedback
<!-- p.8-84 (pdf 561) -->
                                                                                                                                 cv_5v4
    8-84         ahb_cntl                                                                                                     2020.02.28

                      Module Instance                        Base Address                            Register Address
           l3regs                                     0xFF800000                        0xFF822008


                 Offset: 0x22008
                 Access: RW
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.

                                                                 Bit Fields

           31         30      29      28   27   26      25       24      23     22      21    20      19     18         17     16

                                                                 Reserved

           15         14      13      12   11   10      9        8        7     6        5    4        3     2          1      0

                                                      Reserved                                                        wr       rd
                                                                                                                      RW     RW 0x0
                                                                                                                     0x0



           fn_mod_bm_iss Fields

           Bit                     Name                                   Description                             Access     Reset
           1         wr                                                                                            RW         0x0
                                                Value                         Description
                                                0x0     Multiple outstanding write transactions
                                                0x1     Only a single outstanding write transaction

           0         rd                                                                                            RW         0x0
                                                Value                         Description
                                                0x0     Multiple outstanding read transactions
                                                0x1     Only a single outstanding read transaction



           ahb_cntl
              Sets the block issuing capability to one outstanding transaction.


                      Module Instance                        Base Address                            Register Address
           l3regs                                     0xFF800000                        0xFF822044


                 Offset: 0x22044
                 Access: RW



Altera Corporation                                                                                                System Interconnect

                                                                                                                     Send Feedback
<!-- p.8-85 (pdf 562) -->
cv_5v4
2020.02.28                                                                              FPGAMGRDATA Register Descriptions        8-85

                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                    Bit Fields

             31        30     29      28    27     26      25       24      23     22      21     20     19     18         17     16

                                                                    Reserved

             15        14     13      12    11     10      9        8        7      6       5      4     3      2          1       0

                                                         Reserved                                                      force    decerr_
                                                                                                                       _incr       en
                                                                                                                         RW     RW 0x0
                                                                                                                        0x0



             ahb_cntl Fields

             Bit                   Name                                      Description                             Access     Reset
             1        force_incr                                                                                      RW         0x0
                                                   Value                         Description
                                                   0x0     Multiple outstanding write transactions
                                                   0x1     If a beat is received that has no write data
                                                           strobes set, that write data beat is replaced
                                                           with an IDLE beat. Also, causes all transac‐
                                                           tions that are to be output to the AHB
                                                           domain to be an undefined length INCR.

             0        decerr_en                                                                                       RW         0x0
                                                   Value                         Description
                                                   0x0     No DECERR response.
                                                   0x1     If the AHB protocol conversion function
                                                           receives an unaligned address or a write data
                                                           beat without all the byte strobes set, creates a
                                                           DECERR response.



             FPGAMGRDATA Register Descriptions
                Registers associated with the FPGAMGRDATA master. This master is used to send FPGA configuration
                image data to the FPGA Manager.
                   Offset: 0x21000

                   fn_mod_bm_iss on page 8-86
                   Sets the issuing capability of the preceding switch arbitration scheme to multiple or single outstanding
                   transactions.
                   wr_tidemark on page 8-86
                   Controls the release of the transaction in the write data FIFO.

 System Interconnect                                                                                                   Altera Corporation

         Send Feedback
<!-- p.8-86 (pdf 563) -->
                                                                                                                                  cv_5v4
    8-86         fn_mod_bm_iss                                                                                                 2020.02.28

                 fn_mod on page 8-87
                 Sets the block issuing capability to multiple or single outstanding transactions.

           fn_mod_bm_iss
              Sets the issuing capability of the preceding switch arbitration scheme to multiple or single outstanding
              transactions.


                      Module Instance                         Base Address                            Register Address
           l3regs                                      0xFF800000                        0xFF823008


                 Offset: 0x23008
                 Access: RW
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.

                                                                  Bit Fields

           31         30      29      28   27    26      25       24      23     22      21    20      19     18         17     16

                                                                  Reserved

           15         14      13      12   11    10      9        8        7     6        5    4        3     2          1      0

                                                       Reserved                                                        wr       rd
                                                                                                                       RW     RW 0x0
                                                                                                                      0x0



           fn_mod_bm_iss Fields

           Bit                     Name                                    Description                             Access     Reset
           1         wr                                                                                             RW         0x0
                                                 Value                         Description
                                                 0x0     Multiple outstanding write transactions
                                                 0x1     Only a single outstanding write transaction

           0         rd                                                                                             RW         0x0
                                                 Value                         Description
                                                 0x0     Multiple outstanding read transactions
                                                 0x1     Only a single outstanding read transaction



           wr_tidemark
              Controls the release of the transaction in the write data FIFO.




Altera Corporation                                                                                                 System Interconnect

                                                                                                                      Send Feedback
<!-- p.8-87 (pdf 564) -->
cv_5v4
2020.02.28                                                                                                           fn_mod      8-87

                       Module Instance                            Base Address                          Register Address
             l3regs                                     0xFF800000                         0xFF823040


                   Offset: 0x23040
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                    Bit Fields

             31        30       29      28   27    26        25     24      23     22      21    20      19     18         17     16

                                                                    Reserved

             15        14       13      12   11    10        9      8        7     6        5    4        3     2          1      0

                                                  Reserved                                                            level
                                                                                                                     RW 0x4



             wr_tidemark Fields

             Bit                     Name                                    Description                             Access     Reset
             3:0     level                         Stalls the transaction in the write data FIFO until the            RW         0x4
                                                   number of occupied slots in the write data FIFO
                                                   exceeds the level. Note that the transaction is released
                                                   before this level is achieved if the network receives the
                                                   WLAST beat or the write FIFO becomes full.


             fn_mod
                Sets the block issuing capability to multiple or single outstanding transactions.


                       Module Instance                            Base Address                          Register Address
             l3regs                                     0xFF800000                         0xFF823108


                   Offset: 0x23108
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.




 System Interconnect                                                                                                   Altera Corporation

         Send Feedback
<!-- p.8-88 (pdf 565) -->
                                                                                                                                   cv_5v4
    8-88         HPS2FPGA Register Descriptions                                                                                 2020.02.28

                                                                   Bit Fields

           31         30    29      28    27      26      25       24      23     22      21    20      19     18         17     16

                                                                   Reserved

           15         14    13      12    11      10      9        8        7     6        5    4        3     2          1      0

                                                        Reserved                                                        wr       rd
                                                                                                                        RW     RW 0x0
                                                                                                                       0x0



           fn_mod Fields

           Bit                   Name                                       Description                             Access     Reset
           1         wr                                                                                              RW         0x0
                                                  Value                         Description
                                                  0x0     Multiple outstanding write transactions
                                                  0x1     Only a single outstanding write transaction

           0         rd                                                                                              RW         0x0
                                                  Value                         Description
                                                  0x0     Multiple outstanding read transactions
                                                  0x1     Only a single outstanding read transaction



           HPS2FPGA Register Descriptions
              Registers associated with the HPS2FPGA AXI Bridge master. This master is used to access the HPS2FPGA
              AXI Bridge slave. This slave is used to access slaves in the FPGA connected to the HPS2FPGA AXI Bridge.
                 Offset: 0x22000

                 fn_mod_bm_iss on page 8-88
                 Sets the issuing capability of the preceding switch arbitration scheme to multiple or single outstanding
                 transactions.
                 wr_tidemark on page 8-89
                 Controls the release of the transaction in the write data FIFO.
                 fn_mod on page 8-90
                 Sets the block issuing capability to multiple or single outstanding transactions.

           fn_mod_bm_iss
              Sets the issuing capability of the preceding switch arbitration scheme to multiple or single outstanding
              transactions.


                      Module Instance                          Base Address                            Register Address
           l3regs                                       0xFF800000                        0xFF824008




Altera Corporation                                                                                                  System Interconnect

                                                                                                                       Send Feedback
<!-- p.8-89 (pdf 566) -->
cv_5v4
2020.02.28                                                                                                   wr_tidemark        8-89

                   Offset: 0x24008
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                   Bit Fields

             31        30       29      28   27   26      25       24      23     22      21    20      19     18         17     16

                                                                   Reserved

             15        14       13      12   11   10      9        8        7     6        5    4        3     2          1      0

                                                        Reserved                                                        wr       rd
                                                                                                                        RW     RW 0x0
                                                                                                                       0x0



             fn_mod_bm_iss Fields

             Bit                     Name                                   Description                             Access     Reset
             1       wr                                                                                              RW         0x0
                                                  Value                         Description
                                                  0x0     Multiple outstanding write transactions
                                                  0x1     Only a single outstanding write transaction

             0       rd                                                                                              RW         0x0
                                                  Value                         Description
                                                  0x0     Multiple outstanding read transactions
                                                  0x1     Only a single outstanding read transaction



             wr_tidemark
                Controls the release of the transaction in the write data FIFO.


                       Module Instance                         Base Address                            Register Address
             l3regs                                     0xFF800000                        0xFF824040


                   Offset: 0x24040
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.



 System Interconnect                                                                                                  Altera Corporation

         Send Feedback
<!-- p.8-90 (pdf 567) -->
                                                                                                                                  cv_5v4
    8-90         fn_mod                                                                                                        2020.02.28

                                                                  Bit Fields

           31         30      29      28   27    26        25     24      23     22      21    20      19     18         17     16

                                                                  Reserved

           15         14      13      12   11    10        9      8        7     6        5    4        3     2          1      0

                                                Reserved                                                            level
                                                                                                                   RW 0x4



           wr_tidemark Fields

           Bit                     Name                                    Description                             Access     Reset
           3:0       level                       Stalls the transaction in the write data FIFO until the            RW         0x4
                                                 number of occupied slots in the write data FIFO
                                                 exceeds the level. Note that the transaction is released
                                                 before this level is achieved if the network receives the
                                                 WLAST beat or the write FIFO becomes full.


           fn_mod
              Sets the block issuing capability to multiple or single outstanding transactions.


                      Module Instance                           Base Address                          Register Address
           l3regs                                     0xFF800000                         0xFF824108


                 Offset: 0x24108
                 Access: RW
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.

                                                                  Bit Fields

           31         30      29      28   27    26        25     24      23     22      21    20      19     18         17     16

                                                                  Reserved

           15         14      13      12   11    10        9      8        7     6        5    4        3     2          1      0

                                                      Reserved                                                         wr       rd
                                                                                                                       RW     RW 0x0
                                                                                                                      0x0




Altera Corporation                                                                                                 System Interconnect

                                                                                                                      Send Feedback
<!-- p.8-91 (pdf 568) -->
cv_5v4
2020.02.28                                                                                   ACP Register Descriptions      8-91

             fn_mod Fields

             Bit                Name                                     Description                          Access      Reset
             1        wr                                                                                        RW         0x0
                                                   Value                      Description
                                                   0x0     Multiple outstanding write transactions
                                                   0x1     Only a single outstanding write transaction

             0        rd                                                                                        RW         0x0
                                                   Value                      Description
                                                   0x0     Multiple outstanding read transactions
                                                   0x1     Only a single outstanding read transaction



             ACP Register Descriptions
                Registers associated with the ACP master. This master is used to access the MPU ACP slave via the ACP
                ID Mapper.
                   Offset: 0x23000

                   fn_mod_bm_iss on page 8-91
                   Sets the issuing capability of the preceding switch arbitration scheme to multiple or single outstanding
                   transactions.
                   fn_mod on page 8-92
                   Sets the block issuing capability to multiple or single outstanding transactions.

             fn_mod_bm_iss
                Sets the issuing capability of the preceding switch arbitration scheme to multiple or single outstanding
                transactions.


                        Module Instance                        Base Address                         Register Address
             l3regs                                      0xFF800000                    0xFF825008


                   Offset: 0x25008
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.




 System Interconnect                                                                                              Altera Corporation

         Send Feedback
<!-- p.8-92 (pdf 569) -->
                                                                                                                                 cv_5v4
    8-92         fn_mod                                                                                                       2020.02.28

                                                                 Bit Fields

           31         30      29      28   27   26      25       24      23     22      21    20      19     18         17     16

                                                                 Reserved

           15         14      13      12   11   10      9        8        7     6        5    4        3     2          1      0

                                                      Reserved                                                        wr       rd
                                                                                                                      RW     RW 0x0
                                                                                                                     0x0



           fn_mod_bm_iss Fields

           Bit                     Name                                   Description                             Access     Reset
           1         wr                                                                                            RW         0x0
                                                Value                         Description
                                                0x0     Multiple outstanding write transactions
                                                0x1     Only a single outstanding write transaction

           0         rd                                                                                            RW         0x0
                                                Value                         Description
                                                0x0     Multiple outstanding read transactions
                                                0x1     Only a single outstanding read transaction



           fn_mod
              Sets the block issuing capability to multiple or single outstanding transactions.


                      Module Instance                        Base Address                            Register Address
           l3regs                                     0xFF800000                        0xFF825108


                 Offset: 0x25108
                 Access: RW
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.




Altera Corporation                                                                                                System Interconnect

                                                                                                                     Send Feedback
<!-- p.8-93 (pdf 570) -->
cv_5v4
2020.02.28                                                                                  Boot ROM Register Descriptions       8-93

                                                                    Bit Fields

             31        30     29      28    27     26      25       24      23     22      21     20     19     18         17     16

                                                                    Reserved

             15        14     13      12    11     10      9        8        7     6        5     4       3     2          1      0

                                                         Reserved                                                        wr       rd
                                                                                                                         RW     RW 0x0
                                                                                                                        0x0



             fn_mod Fields

             Bit                   Name                                      Description                             Access     Reset
             1        wr                                                                                              RW         0x0
                                                   Value                         Description
                                                   0x0     Multiple outstanding write transactions
                                                   0x1     Only a single outstanding write transaction

             0        rd                                                                                              RW         0x0
                                                   Value                         Description
                                                   0x0     Multiple outstanding read transactions
                                                   0x1     Only a single outstanding read transaction



             Boot ROM Register Descriptions
                Registers associated with the Boot ROM master. This master is used to access the contents of the Boot
                ROM.
                   Offset: 0x24000

                   fn_mod_bm_iss on page 8-93
                   Sets the issuing capability of the preceding switch arbitration scheme to multiple or single outstanding
                   transactions.
                   fn_mod on page 8-94
                   Sets the block issuing capability to multiple or single outstanding transactions.

             fn_mod_bm_iss
                Sets the issuing capability of the preceding switch arbitration scheme to multiple or single outstanding
                transactions.


                        Module Instance                         Base Address                            Register Address
             l3regs                                      0xFF800000                        0xFF826008


                   Offset: 0x26008


 System Interconnect                                                                                                   Altera Corporation

         Send Feedback
<!-- p.8-94 (pdf 571) -->
                                                                                                                                 cv_5v4
    8-94         fn_mod                                                                                                       2020.02.28

                 Access: RW
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.

                                                                 Bit Fields

           31         30      29      28   27   26      25       24      23     22      21    20      19     18         17     16

                                                                 Reserved

           15         14      13      12   11   10      9        8        7     6        5    4        3     2          1      0

                                                      Reserved                                                        wr       rd
                                                                                                                      RW     RW 0x0
                                                                                                                     0x0



           fn_mod_bm_iss Fields

           Bit                     Name                                   Description                             Access     Reset
           1         wr                                                                                            RW         0x0
                                                Value                         Description
                                                0x0     Multiple outstanding write transactions
                                                0x1     Only a single outstanding write transaction

           0         rd                                                                                            RW         0x0
                                                Value                         Description
                                                0x0     Multiple outstanding read transactions
                                                0x1     Only a single outstanding read transaction



           fn_mod
              Sets the block issuing capability to multiple or single outstanding transactions.


                      Module Instance                        Base Address                            Register Address
           l3regs                                     0xFF800000                        0xFF826108


                 Offset: 0x26108
                 Access: RW
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.




Altera Corporation                                                                                                System Interconnect

                                                                                                                     Send Feedback
<!-- p.8-95 (pdf 572) -->
cv_5v4
2020.02.28                                                                              On-chip RAM Register Descriptions        8-95

                                                                    Bit Fields

             31        30     29      28    27     26      25       24      23     22      21    20      19     18         17     16

                                                                    Reserved

             15        14     13      12    11     10      9        8        7     6        5    4        3     2          1      0

                                                         Reserved                                                        wr       rd
                                                                                                                         RW     RW 0x0
                                                                                                                        0x0



             fn_mod Fields

             Bit                   Name                                      Description                             Access     Reset
             1        wr                                                                                              RW         0x0
                                                   Value                         Description
                                                   0x0     Multiple outstanding write transactions
                                                   0x1     Only a single outstanding write transaction

             0        rd                                                                                              RW         0x0
                                                   Value                         Description
                                                   0x0     Multiple outstanding read transactions
                                                   0x1     Only a single outstanding read transaction



             On-chip RAM Register Descriptions
                Registers associated with the On-chip RAM master. This master is used to access the contents of the On-
                chip RAM.
                   Offset: 0x25000

                   fn_mod_bm_iss on page 8-95
                   Sets the issuing capability of the preceding switch arbitration scheme to multiple or single outstanding
                   transactions.
                   wr_tidemark on page 8-96
                   Controls the release of the transaction in the write data FIFO.
                   fn_mod on page 8-97
                   Sets the block issuing capability to multiple or single outstanding transactions.

             fn_mod_bm_iss
                Sets the issuing capability of the preceding switch arbitration scheme to multiple or single outstanding
                transactions.


                        Module Instance                         Base Address                            Register Address
             l3regs                                      0xFF800000                        0xFF827008



 System Interconnect                                                                                                   Altera Corporation

         Send Feedback
<!-- p.8-96 (pdf 573) -->
                                                                                                                                 cv_5v4
    8-96         wr_tidemark                                                                                                  2020.02.28

                 Offset: 0x27008
                 Access: RW
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.

                                                                 Bit Fields

           31         30      29      28   27   26      25       24      23     22      21    20      19     18         17     16

                                                                 Reserved

           15         14      13      12   11   10      9        8        7     6        5    4        3     2          1      0

                                                      Reserved                                                        wr       rd
                                                                                                                      RW     RW 0x0
                                                                                                                     0x0



           fn_mod_bm_iss Fields

           Bit                     Name                                   Description                             Access     Reset
           1         wr                                                                                            RW         0x0
                                                Value                         Description
                                                0x0     Multiple outstanding write transactions
                                                0x1     Only a single outstanding write transaction

           0         rd                                                                                            RW         0x0
                                                Value                         Description
                                                0x0     Multiple outstanding read transactions
                                                0x1     Only a single outstanding read transaction



           wr_tidemark
              Controls the release of the transaction in the write data FIFO.


                      Module Instance                        Base Address                            Register Address
           l3regs                                     0xFF800000                        0xFF827040


                 Offset: 0x27040
                 Access: RW
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.




Altera Corporation                                                                                                System Interconnect

                                                                                                                     Send Feedback
<!-- p.8-97 (pdf 574) -->
cv_5v4
2020.02.28                                                                                                           fn_mod      8-97

                                                                    Bit Fields

             31        30       29      28   27    26        25     24      23     22      21    20      19     18         17     16

                                                                    Reserved

             15        14       13      12   11    10        9      8        7     6        5    4        3     2          1      0

                                                  Reserved                                                            level
                                                                                                                     RW 0x4



             wr_tidemark Fields

             Bit                     Name                                    Description                             Access     Reset
             3:0     level                         Stalls the transaction in the write data FIFO until the            RW         0x4
                                                   number of occupied slots in the write data FIFO
                                                   exceeds the level. Note that the transaction is released
                                                   before this level is achieved if the network receives the
                                                   WLAST beat or the write FIFO becomes full.


             fn_mod
                Sets the block issuing capability to multiple or single outstanding transactions.


                       Module Instance                            Base Address                          Register Address
             l3regs                                     0xFF800000                         0xFF827108


                   Offset: 0x27108
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                    Bit Fields

             31        30       29      28   27    26        25     24      23     22      21    20      19     18         17     16

                                                                    Reserved

             15        14       13      12   11    10        9      8        7     6        5    4        3     2          1      0

                                                        Reserved                                                         wr       rd
                                                                                                                         RW     RW 0x0
                                                                                                                        0x0




 System Interconnect                                                                                                   Altera Corporation

         Send Feedback
<!-- p.8-98 (pdf 575) -->
                                                                                                                               cv_5v4
    8-98         Slave Register Group Register Descriptions                                                                 2020.02.28

           fn_mod Fields

           Bit                 Name                                        Description                          Access     Reset
           1         wr                                                                                           RW        0x0
                                                    Value                       Description
                                                   0x0        Multiple outstanding write transactions
                                                   0x1        Only a single outstanding write transaction

           0         rd                                                                                           RW        0x0
                                                    Value                       Description
                                                   0x0        Multiple outstanding read transactions
                                                   0x1        Only a single outstanding read transaction



      Slave Register Group Register Descriptions
                 Registers associated with slave interfaces.
                 Offset: 0x42000

           DAP Register Descriptions
              Registers associated with the DAP slave interface. This slave is used by the DAP to access slaves attached to
              the L3/L4 Interconnect.
                 Offset: 0x0

                 fn_mod2 on page 8-98
                 Controls bypass merge of upsizing/downsizing.
                 fn_mod_ahb on page 8-99
                 Controls how AHB-lite burst transactions are converted to AXI tranactions.
                 read_qos on page 8-100
                 QoS (Quality of Service) value for the read channel.
                 write_qos on page 8-101
                 QoS (Quality of Service) value for the write channel.
                 fn_mod on page 8-102
                 Sets the block issuing capability to multiple or single outstanding transactions.

           fn_mod2
              Controls bypass merge of upsizing/downsizing.


                      Module Instance                            Base Address                         Register Address
           l3regs                                        0xFF800000                      0xFF842024


                 Offset: 0x42024



Altera Corporation                                                                                               System Interconnect

                                                                                                                    Send Feedback
<!-- p.8-99 (pdf 576) -->
cv_5v4
2020.02.28                                                                                                   fn_mod_ahb         8-99

                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                   Bit Fields

             31        30       29      28   27   26      25       24      23     22      21    20      19     18         17     16

                                                                   Reserved

             15        14       13      12   11   10      9        8        7      6       5    4        3     2          1       0

                                                              Reserved                                                         bypass_
                                                                                                                                merge
                                                                                                                               RW 0x0



             fn_mod2 Fields

             Bit                     Name                                   Description                             Access     Reset
             0       bypass_merge                 Controls bypass merge of upsizing/downsizing.                      RW         0x0

                                                  Value                         Description
                                                  0x0     The network can alter transactions.
                                                  0x1     The network does not alter any transactions
                                                          that could pass through the upsizer legally
                                                          without alteration.



             fn_mod_ahb
                Controls how AHB-lite burst transactions are converted to AXI tranactions.


                       Module Instance                          Base Address                           Register Address
             l3regs                                     0xFF800000                        0xFF842028


                   Offset: 0x42028
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.




 System Interconnect                                                                                                  Altera Corporation

         Send Feedback
<!-- p.8-100 (pdf 577) -->
                                                                                                                                 cv_5v4
    8-100         read_qos                                                                                                    2020.02.28

                                                                Bit Fields

            31        30     29      28   27   26      25       24      23     22      21    20      19     18         17      16

                                                                Reserved

            15        14     13      12   11   10      9        8        7      6       5    4        3     2          1       0

                                                     Reserved                                                       wr_     rd_incr_
                                                                                                                   incr_    override
                                                                                                                   overr
                                                                                                                            RW 0x0
                                                                                                                    ide
                                                                                                                     RW
                                                                                                                    0x0



            fn_mod_ahb Fields

            Bit                   Name                                   Description                             Access     Reset
            1        wr_incr_override          Controls how AHB-lite write burst transactions are                 RW          0x0
                                               converted to AXI tranactions.

                                               Value                         Description
                                               0x0     The L3 Interconnect converts AHB-lite write
                                                       bursts to AXI transactions in accordance with
                                                       the default behavior as specified in the Arm
                                                       NIC-301 documentation.
                                               0x1     The L3 Interconnect converts AHB-lite write
                                                       bursts to AXI single transactions.

            0        rd_incr_override          Controls how AHB-lite read burst transactions are                  RW          0x0
                                               converted to AXI tranactions.

                                               Value                         Description
                                               0x0     The L3 Interconnect converts AHB-lite read
                                                       bursts to AXI transactions in accordance with
                                                       the default behavior as specified in the Arm
                                                       NIC-301 documentation.
                                               0x1     The L3 Interconnect converts AHB-lite read
                                                       bursts to AXI single transactions.



            read_qos
               QoS (Quality of Service) value for the read channel.


                      Module Instance                       Base Address                            Register Address
            l3regs                                   0xFF800000                        0xFF842100


                  Offset: 0x42100



Altera Corporation                                                                                               System Interconnect

                                                                                                                    Send Feedback
<!-- p.8-101 (pdf 578) -->
cv_5v4
2020.02.28                                                                                                      write_qos       8-101

                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                    Bit Fields

             31        30       29      28   27    26        25     24      23     22      21    20      19     18         17     16

                                                                    Reserved

             15        14       13      12   11    10        9      8        7     6        5    4        3     2          1      0

                                                  Reserved                                                             pri
                                                                                                                     RW 0x0



             read_qos Fields

             Bit                     Name                                    Description                             Access     Reset
             3:0     pri                           QoS (Quality of Service) value for the read channel. A             RW         0x0
                                                   higher value has a higher priority.


             write_qos
                 QoS (Quality of Service) value for the write channel.


                       Module Instance                            Base Address                          Register Address
             l3regs                                     0xFF800000                         0xFF842104


                   Offset: 0x42104
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                    Bit Fields

             31        30       29      28   27    26        25     24      23     22      21    20      19     18         17     16

                                                                    Reserved

             15        14       13      12   11    10        9      8        7     6        5    4        3     2          1      0

                                                  Reserved                                                             pri
                                                                                                                     RW 0x0




 System Interconnect                                                                                                   Altera Corporation

         Send Feedback
<!-- p.8-102 (pdf 579) -->
                                                                                                                                  cv_5v4
    8-102         fn_mod                                                                                                       2020.02.28

            write_qos Fields

            Bit                     Name                                   Description                             Access     Reset
            3:0      pri                         QoS (Quality of Service) value for the write channel.              RW         0x0
                                                 A higher value has a higher priority.


            fn_mod
               Sets the block issuing capability to multiple or single outstanding transactions.


                      Module Instance                         Base Address                            Register Address
            l3regs                                     0xFF800000                        0xFF842108


                  Offset: 0x42108
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                  Bit Fields

            31        30       29      28   27   26      25       24      23     22      21    20      19     18         17     16

                                                                  Reserved

            15        14       13      12   11   10      9        8        7     6        5    4        3     2          1      0

                                                       Reserved                                                        wr       rd
                                                                                                                       RW     RW 0x0
                                                                                                                      0x0



            fn_mod Fields

            Bit                     Name                                   Description                             Access     Reset
            1        wr                                                                                             RW         0x0
                                                 Value                         Description
                                                 0x0     Multiple outstanding write transactions
                                                 0x1     Only a single outstanding write transaction

            0        rd                                                                                             RW         0x0
                                                 Value                         Description
                                                 0x0     Multiple outstanding read transactions
                                                 0x1     Only a single outstanding read transaction




Altera Corporation                                                                                                 System Interconnect

                                                                                                                      Send Feedback
<!-- p.8-103 (pdf 580) -->
cv_5v4
2020.02.28                                                                                      MPU Register Descriptions       8-103

             MPU Register Descriptions
               Registers associated with the MPU slave interface. This slave is used by the MPU to access slaves attached
               to the L3/L4 Interconnect.
                   Offset: 0x1000

                   read_qos on page 8-103
                   QoS (Quality of Service) value for the read channel.
                   write_qos on page 8-103
                   QoS (Quality of Service) value for the write channel.
                   fn_mod on page 8-104
                   Sets the block issuing capability to multiple or single outstanding transactions.

             read_qos
                QoS (Quality of Service) value for the read channel.


                        Module Instance                           Base Address                          Register Address
             l3regs                                     0xFF800000                         0xFF843100


                   Offset: 0x43100
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                    Bit Fields

             31        30       29      28   27    26        25     24      23     22      21    20      19     18         17     16

                                                                    Reserved

             15        14       13      12   11    10        9      8        7     6        5    4        3     2          1      0

                                                  Reserved                                                             pri
                                                                                                                     RW 0x0



             read_qos Fields

             Bit                     Name                                    Description                             Access     Reset
             3:0      pri                          QoS (Quality of Service) value for the read channel. A             RW         0x0
                                                   higher value has a higher priority.


             write_qos
                 QoS (Quality of Service) value for the write channel.




 System Interconnect                                                                                                   Altera Corporation

         Send Feedback
<!-- p.8-104 (pdf 581) -->
                                                                                                                                   cv_5v4
    8-104         fn_mod                                                                                                        2020.02.28

                      Module Instance                            Base Address                          Register Address
            l3regs                                     0xFF800000                         0xFF843104


                  Offset: 0x43104
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                   Bit Fields

            31        30       29      28   27    26        25     24      23     22      21    20      19     18         17     16

                                                                   Reserved

            15        14       13      12   11    10        9      8        7     6        5    4        3     2          1      0

                                                 Reserved                                                             pri
                                                                                                                    RW 0x0



            write_qos Fields

            Bit                     Name                                    Description                             Access     Reset
            3:0      pri                          QoS (Quality of Service) value for the write channel.              RW         0x0
                                                  A higher value has a higher priority.


            fn_mod
               Sets the block issuing capability to multiple or single outstanding transactions.


                      Module Instance                            Base Address                          Register Address
            l3regs                                     0xFF800000                         0xFF843108


                  Offset: 0x43108
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.




Altera Corporation                                                                                                  System Interconnect

                                                                                                                       Send Feedback
<!-- p.8-105 (pdf 582) -->
cv_5v4
2020.02.28                                                                                      SDMMC Register Descriptions      8-105

                                                                    Bit Fields

             31        30     29      28    27     26      25       24      23     22      21      20     19     18         17     16

                                                                    Reserved

             15        14     13      12    11     10      9        8        7     6        5       4      3      2         1      0

                                                         Reserved                                                         wr       rd
                                                                                                                          RW     RW 0x0
                                                                                                                         0x0



             fn_mod Fields

             Bit                   Name                                      Description                              Access     Reset
             1        wr                                                                                               RW         0x0
                                                   Value                         Description
                                                   0x0     Multiple outstanding write transactions
                                                   0x1     Only a single outstanding write transaction

             0        rd                                                                                               RW         0x0
                                                   Value                         Description
                                                   0x0     Multiple outstanding read transactions
                                                   0x1     Only a single outstanding read transaction



             SDMMC Register Descriptions
                Registers associated with the SDMMC slave interface. This slave is used by the DMA controller built into
                the SDMMC to access slaves attached to the L3/L4 Interconnect.
                   Offset: 0x2000

                   fn_mod_ahb on page 8-105
                   Controls how AHB-lite burst transactions are converted to AXI tranactions.
                   read_qos on page 8-106
                   QoS (Quality of Service) value for the read channel.
                   write_qos on page 8-107
                   QoS (Quality of Service) value for the write channel.
                   fn_mod on page 8-108
                   Sets the block issuing capability to multiple or single outstanding transactions.

             fn_mod_ahb
                Controls how AHB-lite burst transactions are converted to AXI tranactions.


                        Module Instance                         Base Address                            Register Address
             l3regs                                      0xFF800000                        0xFF844028


 System Interconnect                                                                                                    Altera Corporation

         Send Feedback
<!-- p.8-106 (pdf 583) -->
                                                                                                                              cv_5v4
    8-106         read_qos                                                                                                 2020.02.28

                  Offset: 0x44028
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                  Bit Fields

            31        30       29      28   27   26      25       24      23     22      21   20   19    18         17      16

                                                                  Reserved

            15        14       13      12   11   10      9        8        7      6      5    4    3     2          1       0

                                                       Reserved                                                  wr_     rd_incr_
                                                                                                                incr_    override
                                                                                                                overr
                                                                                                                         RW 0x0
                                                                                                                 ide
                                                                                                                  RW
                                                                                                                 0x0



            fn_mod_ahb Fields

            Bit                     Name                                   Description                        Access     Reset
            1        wr_incr_override            Controls how AHB-lite write burst transactions are            RW          0x0
                                                 converted to AXI tranactions.

                                                 Value                         Description
                                                 0x0     The L3 Interconnect converts AHB-lite write
                                                         bursts to AXI transactions in accordance with
                                                         the default behavior as specified in the Arm
                                                         NIC-301 documentation.
                                                 0x1     The L3 Interconnect converts AHB-lite write
                                                         bursts to AXI single transactions.

            0        rd_incr_override            Controls how AHB-lite read burst transactions are             RW          0x0
                                                 converted to AXI tranactions.

                                                 Value                         Description
                                                 0x0     The L3 Interconnect converts AHB-lite read
                                                         bursts to AXI transactions in accordance with
                                                         the default behavior as specified in the Arm
                                                         NIC-301 documentation.
                                                 0x1     The L3 Interconnect converts AHB-lite read
                                                         bursts to AXI single transactions.



            read_qos
               QoS (Quality of Service) value for the read channel.


Altera Corporation                                                                                            System Interconnect

                                                                                                                 Send Feedback
<!-- p.8-107 (pdf 584) -->
cv_5v4
2020.02.28                                                                                                      write_qos       8-107

                       Module Instance                            Base Address                          Register Address
             l3regs                                     0xFF800000                         0xFF844100


                   Offset: 0x44100
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                    Bit Fields

             31        30       29      28   27    26        25     24      23     22      21    20      19     18         17     16

                                                                    Reserved

             15        14       13      12   11    10        9      8        7     6        5    4        3     2          1      0

                                                  Reserved                                                             pri
                                                                                                                     RW 0x0



             read_qos Fields

             Bit                     Name                                    Description                             Access     Reset
             3:0     pri                           QoS (Quality of Service) value for the read channel. A             RW         0x0
                                                   higher value has a higher priority.


             write_qos
                 QoS (Quality of Service) value for the write channel.


                       Module Instance                            Base Address                          Register Address
             l3regs                                     0xFF800000                         0xFF844104


                   Offset: 0x44104
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.




 System Interconnect                                                                                                   Altera Corporation

         Send Feedback
<!-- p.8-108 (pdf 585) -->
                                                                                                                                   cv_5v4
    8-108         fn_mod                                                                                                        2020.02.28

                                                                   Bit Fields

            31        30       29      28   27    26        25     24      23     22      21    20      19     18         17     16

                                                                   Reserved

            15        14       13      12   11    10        9      8        7     6        5    4        3     2          1      0

                                                 Reserved                                                             pri
                                                                                                                    RW 0x0



            write_qos Fields

            Bit                     Name                                    Description                             Access     Reset
            3:0      pri                          QoS (Quality of Service) value for the write channel.              RW         0x0
                                                  A higher value has a higher priority.


            fn_mod
               Sets the block issuing capability to multiple or single outstanding transactions.


                      Module Instance                            Base Address                          Register Address
            l3regs                                     0xFF800000                         0xFF844108


                  Offset: 0x44108
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                   Bit Fields

            31        30       29      28   27    26        25     24      23     22      21    20      19     18         17     16

                                                                   Reserved

            15        14       13      12   11    10        9      8        7     6        5    4        3     2          1      0

                                                       Reserved                                                         wr       rd
                                                                                                                        RW     RW 0x0
                                                                                                                       0x0




Altera Corporation                                                                                                  System Interconnect

                                                                                                                       Send Feedback
<!-- p.8-109 (pdf 586) -->
cv_5v4
2020.02.28                                                                                   DMA Register Descriptions     8-109

             fn_mod Fields

             Bit                Name                                      Description                          Access     Reset
             1        wr                                                                                         RW        0x0
                                                   Value                      Description
                                                   0x0     Multiple outstanding write transactions
                                                   0x1     Only a single outstanding write transaction

             0        rd                                                                                         RW        0x0
                                                   Value                      Description
                                                   0x0     Multiple outstanding read transactions
                                                   0x1     Only a single outstanding read transaction



             DMA Register Descriptions
               Registers associated with the DMA Controller slave interface. This slave is used by the DMA Controller to
               access slaves attached to the L3/L4 Interconnect.
                   Offset: 0x3000

                   read_qos on page 8-109
                   QoS (Quality of Service) value for the read channel.
                   write_qos on page 8-110
                   QoS (Quality of Service) value for the write channel.
                   fn_mod on page 8-111
                   Sets the block issuing capability to multiple or single outstanding transactions.

             read_qos
                QoS (Quality of Service) value for the read channel.


                        Module Instance                        Base Address                          Register Address
             l3regs                                      0xFF800000                     0xFF845100


                   Offset: 0x45100
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.




 System Interconnect                                                                                              Altera Corporation

         Send Feedback
<!-- p.8-110 (pdf 587) -->
                                                                                                                                   cv_5v4
    8-110         write_qos                                                                                                     2020.02.28

                                                                   Bit Fields

            31        30       29      28   27    26        25     24      23     22      21    20      19     18         17     16

                                                                   Reserved

            15        14       13      12   11    10        9      8        7     6        5    4        3     2          1      0

                                                 Reserved                                                             pri
                                                                                                                    RW 0x0



            read_qos Fields

            Bit                     Name                                    Description                             Access     Reset
            3:0      pri                          QoS (Quality of Service) value for the read channel. A             RW         0x0
                                                  higher value has a higher priority.


            write_qos
                QoS (Quality of Service) value for the write channel.


                       Module Instance                           Base Address                          Register Address
            l3regs                                     0xFF800000                         0xFF845104


                  Offset: 0x45104
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                   Bit Fields

            31        30       29      28   27    26        25     24      23     22      21    20      19     18         17     16

                                                                   Reserved

            15        14       13      12   11    10        9      8        7     6        5    4        3     2          1      0

                                                 Reserved                                                             pri
                                                                                                                    RW 0x0



            write_qos Fields

            Bit                     Name                                    Description                             Access     Reset
            3:0      pri                          QoS (Quality of Service) value for the write channel.              RW         0x0
                                                  A higher value has a higher priority.




Altera Corporation                                                                                                  System Interconnect

                                                                                                                       Send Feedback
<!-- p.8-111 (pdf 588) -->
cv_5v4
2020.02.28                                                                                                           fn_mod     8-111

             fn_mod
                Sets the block issuing capability to multiple or single outstanding transactions.


                        Module Instance                         Base Address                            Register Address
             l3regs                                      0xFF800000                        0xFF845108


                   Offset: 0x45108
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                    Bit Fields

             31        30       29      28   27    26      25       24      23     22      21    20      19     18         17     16

                                                                    Reserved

             15        14       13      12   11    10      9        8        7     6        5    4        3     2          1      0

                                                         Reserved                                                        wr       rd
                                                                                                                         RW     RW 0x0
                                                                                                                        0x0



             fn_mod Fields

             Bit                     Name                                    Description                             Access     Reset
             1        wr                                                                                              RW         0x0
                                                   Value                         Description
                                                   0x0     Multiple outstanding write transactions
                                                   0x1     Only a single outstanding write transaction

             0        rd                                                                                              RW         0x0
                                                   Value                         Description
                                                   0x0     Multiple outstanding read transactions
                                                   0x1     Only a single outstanding read transaction



             FPGA2HPS Register Descriptions
                Registers associated with the FPGA2HPS AXI Bridge slave interface. This slave is used by the FPGA2HPS
                AXI Bridge to access slaves attached to the L3/L4 Interconnect.
                   Offset: 0x4000

                   wr_tidemark on page 8-112
                   Controls the release of the transaction in the write data FIFO.

 System Interconnect                                                                                                   Altera Corporation

         Send Feedback
<!-- p.8-112 (pdf 589) -->
                                                                                                                                   cv_5v4
    8-112         wr_tidemark                                                                                                   2020.02.28

                  read_qos on page 8-112
                  QoS (Quality of Service) value for the read channel.
                  write_qos on page 8-113
                  QoS (Quality of Service) value for the write channel.
                  fn_mod on page 8-114
                  Sets the block issuing capability to multiple or single outstanding transactions.

            wr_tidemark
               Controls the release of the transaction in the write data FIFO.


                       Module Instance                           Base Address                          Register Address
            l3regs                                     0xFF800000                         0xFF846040


                  Offset: 0x46040
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                   Bit Fields

            31        30       29      28   27    26        25     24      23     22      21    20      19     18         17     16

                                                                   Reserved

            15        14       13      12   11    10        9      8        7     6        5    4        3     2          1      0

                                                 Reserved                                                            level
                                                                                                                    RW 0x4



            wr_tidemark Fields

            Bit                     Name                                    Description                             Access     Reset
            3:0      level                        Stalls the transaction in the write data FIFO until the            RW         0x4
                                                  number of occupied slots in the write data FIFO
                                                  exceeds the level. Note that the transaction is released
                                                  before this level is achieved if the network receives the
                                                  WLAST beat or the write FIFO becomes full.


            read_qos
               QoS (Quality of Service) value for the read channel.


                       Module Instance                           Base Address                          Register Address
            l3regs                                     0xFF800000                         0xFF846100




Altera Corporation                                                                                                  System Interconnect

                                                                                                                       Send Feedback
<!-- p.8-113 (pdf 590) -->
cv_5v4
2020.02.28                                                                                                      write_qos       8-113

                   Offset: 0x46100
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                    Bit Fields

             31        30       29      28   27    26        25     24      23     22      21    20      19     18         17     16

                                                                    Reserved

             15        14       13      12   11    10        9      8        7     6        5    4        3     2          1      0

                                                  Reserved                                                             pri
                                                                                                                     RW 0x0



             read_qos Fields

             Bit                     Name                                    Description                             Access     Reset
             3:0     pri                           QoS (Quality of Service) value for the read channel. A             RW         0x0
                                                   higher value has a higher priority.


             write_qos
                 QoS (Quality of Service) value for the write channel.


                       Module Instance                            Base Address                          Register Address
             l3regs                                     0xFF800000                         0xFF846104


                   Offset: 0x46104
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                    Bit Fields

             31        30       29      28   27    26        25     24      23     22      21    20      19     18         17     16

                                                                    Reserved

             15        14       13      12   11    10        9      8        7     6        5    4        3     2          1      0

                                                  Reserved                                                             pri
                                                                                                                     RW 0x0




 System Interconnect                                                                                                   Altera Corporation

         Send Feedback
<!-- p.8-114 (pdf 591) -->
                                                                                                                                  cv_5v4
    8-114         fn_mod                                                                                                       2020.02.28

            write_qos Fields

            Bit                     Name                                   Description                             Access     Reset
            3:0      pri                         QoS (Quality of Service) value for the write channel.              RW         0x0
                                                 A higher value has a higher priority.


            fn_mod
               Sets the block issuing capability to multiple or single outstanding transactions.


                      Module Instance                         Base Address                            Register Address
            l3regs                                     0xFF800000                        0xFF846108


                  Offset: 0x46108
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                  Bit Fields

            31        30       29      28   27   26      25       24      23     22      21    20      19     18         17     16

                                                                  Reserved

            15        14       13      12   11   10      9        8        7     6        5    4        3     2          1      0

                                                       Reserved                                                        wr       rd
                                                                                                                       RW     RW 0x0
                                                                                                                      0x0



            fn_mod Fields

            Bit                     Name                                   Description                             Access     Reset
            1        wr                                                                                             RW         0x0
                                                 Value                         Description
                                                 0x0     Multiple outstanding write transactions
                                                 0x1     Only a single outstanding write transaction

            0        rd                                                                                             RW         0x0
                                                 Value                         Description
                                                 0x0     Multiple outstanding read transactions
                                                 0x1     Only a single outstanding read transaction




Altera Corporation                                                                                                 System Interconnect

                                                                                                                      Send Feedback
<!-- p.8-115 (pdf 592) -->
cv_5v4
2020.02.28                                                                                       ETR Register Descriptions      8-115

             ETR Register Descriptions
                Registers associated with the ETR (TMC) slave interface. This slave is used by the ETR to access slaves
                attached to the L3/L4 Interconnect.
                   Offset: 0x5000

                   read_qos on page 8-115
                   QoS (Quality of Service) value for the read channel.
                   write_qos on page 8-115
                   QoS (Quality of Service) value for the write channel.
                   fn_mod on page 8-116
                   Sets the block issuing capability to multiple or single outstanding transactions.

             read_qos
                QoS (Quality of Service) value for the read channel.


                        Module Instance                           Base Address                          Register Address
             l3regs                                     0xFF800000                         0xFF847100


                   Offset: 0x47100
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                    Bit Fields

             31        30       29      28   27    26        25     24      23     22      21    20      19     18         17     16

                                                                    Reserved

             15        14       13      12   11    10        9      8        7     6        5    4        3     2          1      0

                                                  Reserved                                                             pri
                                                                                                                     RW 0x0



             read_qos Fields

             Bit                     Name                                    Description                             Access     Reset
             3:0      pri                          QoS (Quality of Service) value for the read channel. A             RW         0x0
                                                   higher value has a higher priority.


             write_qos
                 QoS (Quality of Service) value for the write channel.




 System Interconnect                                                                                                   Altera Corporation

         Send Feedback
<!-- p.8-116 (pdf 593) -->
                                                                                                                                   cv_5v4
    8-116         fn_mod                                                                                                        2020.02.28

                      Module Instance                            Base Address                          Register Address
            l3regs                                     0xFF800000                         0xFF847104


                  Offset: 0x47104
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                   Bit Fields

            31        30       29      28   27    26        25     24      23     22      21    20      19     18         17     16

                                                                   Reserved

            15        14       13      12   11    10        9      8        7     6        5    4        3     2          1      0

                                                 Reserved                                                             pri
                                                                                                                    RW 0x0



            write_qos Fields

            Bit                     Name                                    Description                             Access     Reset
            3:0      pri                          QoS (Quality of Service) value for the write channel.              RW         0x0
                                                  A higher value has a higher priority.


            fn_mod
               Sets the block issuing capability to multiple or single outstanding transactions.


                      Module Instance                            Base Address                          Register Address
            l3regs                                     0xFF800000                         0xFF847108


                  Offset: 0x47108
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.




Altera Corporation                                                                                                  System Interconnect

                                                                                                                       Send Feedback
<!-- p.8-117 (pdf 594) -->
cv_5v4
2020.02.28                                                                                      EMAC0 Register Descriptions      8-117

                                                                    Bit Fields

             31        30     29      28    27     26      25       24      23     22      21      20     19     18         17     16

                                                                    Reserved

             15        14     13      12    11     10      9        8        7     6        5      4      3       2         1      0

                                                         Reserved                                                         wr       rd
                                                                                                                          RW     RW 0x0
                                                                                                                         0x0



             fn_mod Fields

             Bit                   Name                                      Description                              Access     Reset
             1        wr                                                                                               RW         0x0
                                                   Value                         Description
                                                   0x0     Multiple outstanding write transactions
                                                   0x1     Only a single outstanding write transaction

             0        rd                                                                                               RW         0x0
                                                   Value                         Description
                                                   0x0     Multiple outstanding read transactions
                                                   0x1     Only a single outstanding read transaction



             EMAC0 Register Descriptions
               Registers associated with the EMAC0 slave interface. This slave is used by the DMA controller built into
               the EMAC0 to access slaves attached to the L3/L4 Interconnect.
                   Offset: 0x6000

                   read_qos on page 8-117
                   QoS (Quality of Service) value for the read channel.
                   write_qos on page 8-118
                   QoS (Quality of Service) value for the write channel.
                   fn_mod on page 8-119
                   Sets the block issuing capability to multiple or single outstanding transactions.

             read_qos
                QoS (Quality of Service) value for the read channel.


                        Module Instance                         Base Address                            Register Address
             l3regs                                      0xFF800000                        0xFF848100


                   Offset: 0x48100


 System Interconnect                                                                                                    Altera Corporation

         Send Feedback
<!-- p.8-118 (pdf 595) -->
                                                                                                                                   cv_5v4
    8-118         write_qos                                                                                                     2020.02.28

                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                   Bit Fields

            31        30       29      28   27    26        25     24      23     22      21    20      19     18         17     16

                                                                   Reserved

            15        14       13      12   11    10        9      8        7     6        5    4        3     2          1      0

                                                 Reserved                                                             pri
                                                                                                                    RW 0x0



            read_qos Fields

            Bit                     Name                                    Description                             Access     Reset
            3:0      pri                          QoS (Quality of Service) value for the read channel. A             RW         0x0
                                                  higher value has a higher priority.


            write_qos
                QoS (Quality of Service) value for the write channel.


                       Module Instance                           Base Address                          Register Address
            l3regs                                     0xFF800000                         0xFF848104


                  Offset: 0x48104
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                   Bit Fields

            31        30       29      28   27    26        25     24      23     22      21    20      19     18         17     16

                                                                   Reserved

            15        14       13      12   11    10        9      8        7     6        5    4        3     2          1      0

                                                 Reserved                                                             pri
                                                                                                                    RW 0x0




Altera Corporation                                                                                                  System Interconnect

                                                                                                                       Send Feedback
<!-- p.8-119 (pdf 596) -->
cv_5v4
2020.02.28                                                                                                          fn_mod     8-119

             write_qos Fields

             Bit                     Name                                   Description                             Access     Reset
             3:0     pri                          QoS (Quality of Service) value for the write channel.              RW         0x0
                                                  A higher value has a higher priority.


             fn_mod
                Sets the block issuing capability to multiple or single outstanding transactions.


                       Module Instance                         Base Address                            Register Address
             l3regs                                     0xFF800000                        0xFF848108


                   Offset: 0x48108
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                   Bit Fields

             31        30       29      28   27   26      25       24      23     22      21    20      19     18         17     16

                                                                   Reserved

             15        14       13      12   11   10      9        8        7     6        5    4        3     2          1      0

                                                        Reserved                                                        wr       rd
                                                                                                                        RW     RW 0x0
                                                                                                                       0x0



             fn_mod Fields

             Bit                     Name                                   Description                             Access     Reset
             1       wr                                                                                              RW         0x0
                                                  Value                         Description
                                                  0x0     Multiple outstanding write transactions
                                                  0x1     Only a single outstanding write transaction

             0       rd                                                                                              RW         0x0
                                                  Value                         Description
                                                  0x0     Multiple outstanding read transactions
                                                  0x1     Only a single outstanding read transaction



 System Interconnect                                                                                                  Altera Corporation

         Send Feedback
<!-- p.8-120 (pdf 597) -->
                                                                                                                                   cv_5v4
    8-120         EMAC1 Register Descriptions                                                                                   2020.02.28

            EMAC1 Register Descriptions
              Registers associated with the EMAC1 slave interface. This slave is used by the DMA controller built into
              the EMAC1 to access slaves attached to the L3/L4 Interconnect.
                  Offset: 0x7000

                  read_qos on page 8-120
                  QoS (Quality of Service) value for the read channel.
                  write_qos on page 8-120
                  QoS (Quality of Service) value for the write channel.
                  fn_mod on page 8-121
                  Sets the block issuing capability to multiple or single outstanding transactions.

            read_qos
               QoS (Quality of Service) value for the read channel.


                       Module Instance                           Base Address                          Register Address
            l3regs                                     0xFF800000                         0xFF849100


                  Offset: 0x49100
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                   Bit Fields

            31        30       29      28   27    26        25     24      23     22      21    20      19     18         17     16

                                                                   Reserved

            15        14       13      12   11    10        9      8        7     6        5    4        3     2          1      0

                                                 Reserved                                                             pri
                                                                                                                    RW 0x0



            read_qos Fields

            Bit                     Name                                    Description                             Access     Reset
            3:0      pri                          QoS (Quality of Service) value for the read channel. A             RW         0x0
                                                  higher value has a higher priority.


            write_qos
                QoS (Quality of Service) value for the write channel.




Altera Corporation                                                                                                  System Interconnect

                                                                                                                       Send Feedback
<!-- p.8-121 (pdf 598) -->
cv_5v4
2020.02.28                                                                                                           fn_mod     8-121

                       Module Instance                            Base Address                          Register Address
             l3regs                                     0xFF800000                         0xFF849104


                   Offset: 0x49104
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                    Bit Fields

             31        30       29      28   27    26        25     24      23     22      21    20      19     18         17     16

                                                                    Reserved

             15        14       13      12   11    10        9      8        7     6        5    4        3     2          1      0

                                                  Reserved                                                             pri
                                                                                                                     RW 0x0



             write_qos Fields

             Bit                     Name                                    Description                             Access     Reset
             3:0     pri                           QoS (Quality of Service) value for the write channel.              RW         0x0
                                                   A higher value has a higher priority.


             fn_mod
                Sets the block issuing capability to multiple or single outstanding transactions.


                       Module Instance                            Base Address                          Register Address
             l3regs                                     0xFF800000                         0xFF849108


                   Offset: 0x49108
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.




 System Interconnect                                                                                                   Altera Corporation

         Send Feedback
<!-- p.8-122 (pdf 599) -->
                                                                                                                                     cv_5v4
    8-122         USB0 Register Descriptions                                                                                      2020.02.28

                                                                     Bit Fields

            31        30      29      28       27   26      25       24      23     22      21    20      19     18         17     16

                                                                     Reserved

            15        14      13      12       11   10      9        8        7     6        5    4        3     2          1      0

                                                          Reserved                                                        wr       rd
                                                                                                                          RW     RW 0x0
                                                                                                                         0x0



            fn_mod Fields

            Bit                    Name                                       Description                             Access     Reset
            1        wr                                                                                                RW         0x0
                                                    Value                         Description
                                                    0x0     Multiple outstanding write transactions
                                                    0x1     Only a single outstanding write transaction

            0        rd                                                                                                RW         0x0
                                                    Value                         Description
                                                    0x0     Multiple outstanding read transactions
                                                    0x1     Only a single outstanding read transaction



            USB0 Register Descriptions
               Registers associated with the USB0 slave interface. This slave is used by the DMA controller built into the
               USB0 to access slaves attached to the L3/L4 Interconnect.
                  Offset: 0x8000

                  fn_mod_ahb on page 8-122
                  Controls how AHB-lite burst transactions are converted to AXI tranactions.
                  read_qos on page 8-123
                  QoS (Quality of Service) value for the read channel.
                  write_qos on page 8-124
                  QoS (Quality of Service) value for the write channel.
                  fn_mod on page 8-125
                  Sets the block issuing capability to multiple or single outstanding transactions.

            fn_mod_ahb
               Controls how AHB-lite burst transactions are converted to AXI tranactions.


                       Module Instance                           Base Address                            Register Address
            l3regs                                        0xFF800000                        0xFF84A028




Altera Corporation                                                                                                    System Interconnect

                                                                                                                         Send Feedback
<!-- p.8-123 (pdf 600) -->
cv_5v4
2020.02.28                                                                                                read_qos         8-123

                   Offset: 0x4A028
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                   Bit Fields

             31        30       29      28   27   26      25       24      23     22      21   20   19    18         17      16

                                                                   Reserved

             15        14       13      12   11   10      9        8        7      6      5    4    3     2          1       0

                                                        Reserved                                                  wr_     rd_incr_
                                                                                                                 incr_    override
                                                                                                                 overr
                                                                                                                          RW 0x0
                                                                                                                  ide
                                                                                                                   RW
                                                                                                                  0x0



             fn_mod_ahb Fields

             Bit                     Name                                   Description                        Access     Reset
             1       wr_incr_override             Controls how AHB-lite write burst transactions are            RW          0x0
                                                  converted to AXI tranactions.

                                                  Value                         Description
                                                  0x0     The L3 Interconnect converts AHB-lite write
                                                          bursts to AXI transactions in accordance with
                                                          the default behavior as specified in the Arm
                                                          NIC-301 documentation.
                                                  0x1     The L3 Interconnect converts AHB-lite write
                                                          bursts to AXI single transactions.

             0       rd_incr_override             Controls how AHB-lite read burst transactions are             RW          0x0
                                                  converted to AXI tranactions.

                                                  Value                         Description
                                                  0x0     The L3 Interconnect converts AHB-lite read
                                                          bursts to AXI transactions in accordance with
                                                          the default behavior as specified in the Arm
                                                          NIC-301 documentation.
                                                  0x1     The L3 Interconnect converts AHB-lite read
                                                          bursts to AXI single transactions.



             read_qos
                QoS (Quality of Service) value for the read channel.

 System Interconnect                                                                                             Altera Corporation

         Send Feedback
<!-- p.8-124 (pdf 601) -->
                                                                                                                                   cv_5v4
    8-124         write_qos                                                                                                     2020.02.28

                       Module Instance                           Base Address                          Register Address
            l3regs                                     0xFF800000                         0xFF84A100


                  Offset: 0x4A100
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                   Bit Fields

            31        30       29      28   27    26        25     24      23     22      21    20      19     18         17     16

                                                                   Reserved

            15        14       13      12   11    10        9      8        7     6        5    4        3     2          1      0

                                                 Reserved                                                             pri
                                                                                                                    RW 0x0



            read_qos Fields

            Bit                     Name                                    Description                             Access     Reset
            3:0      pri                          QoS (Quality of Service) value for the read channel. A             RW         0x0
                                                  higher value has a higher priority.


            write_qos
                QoS (Quality of Service) value for the write channel.


                       Module Instance                           Base Address                          Register Address
            l3regs                                     0xFF800000                         0xFF84A104


                  Offset: 0x4A104
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.




Altera Corporation                                                                                                  System Interconnect

                                                                                                                       Send Feedback
<!-- p.8-125 (pdf 602) -->
cv_5v4
2020.02.28                                                                                                           fn_mod     8-125

                                                                    Bit Fields

             31        30       29      28   27    26        25     24      23     22      21    20      19     18         17     16

                                                                    Reserved

             15        14       13      12   11    10        9      8        7     6        5    4        3     2          1      0

                                                  Reserved                                                             pri
                                                                                                                     RW 0x0



             write_qos Fields

             Bit                     Name                                    Description                             Access     Reset
             3:0     pri                           QoS (Quality of Service) value for the write channel.              RW         0x0
                                                   A higher value has a higher priority.


             fn_mod
                Sets the block issuing capability to multiple or single outstanding transactions.


                       Module Instance                            Base Address                          Register Address
             l3regs                                     0xFF800000                         0xFF84A108


                   Offset: 0x4A108
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                    Bit Fields

             31        30       29      28   27    26        25     24      23     22      21    20      19     18         17     16

                                                                    Reserved

             15        14       13      12   11    10        9      8        7     6        5    4        3     2          1      0

                                                        Reserved                                                         wr       rd
                                                                                                                         RW     RW 0x0
                                                                                                                        0x0




 System Interconnect                                                                                                   Altera Corporation

         Send Feedback
<!-- p.8-126 (pdf 603) -->
                                                                                                                             cv_5v4
    8-126         NAND Register Descriptions                                                                              2020.02.28

            fn_mod Fields

            Bit                Name                                      Description                          Access     Reset
            1        wr                                                                                         RW        0x0
                                                  Value                      Description
                                                  0x0     Multiple outstanding write transactions
                                                  0x1     Only a single outstanding write transaction

            0        rd                                                                                         RW        0x0
                                                  Value                      Description
                                                  0x0     Multiple outstanding read transactions
                                                  0x1     Only a single outstanding read transaction



            NAND Register Descriptions
              Registers associated with the NAND slave interface. This slave is used by the DMA controller built into the
              NAND flash controller to access slaves attached to the L3/L4 Interconnect.
                  Offset: 0x9000

                  read_qos on page 8-126
                  QoS (Quality of Service) value for the read channel.
                  write_qos on page 8-127
                  QoS (Quality of Service) value for the write channel.
                  fn_mod on page 8-128
                  Sets the block issuing capability to multiple or single outstanding transactions.

            read_qos
               QoS (Quality of Service) value for the read channel.


                       Module Instance                        Base Address                          Register Address
            l3regs                                      0xFF800000                     0xFF84B100


                  Offset: 0x4B100
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.




Altera Corporation                                                                                             System Interconnect

                                                                                                                  Send Feedback
<!-- p.8-127 (pdf 604) -->
cv_5v4
2020.02.28                                                                                                      write_qos       8-127

                                                                    Bit Fields

             31        30       29      28   27    26        25     24      23     22      21    20      19     18         17     16

                                                                    Reserved

             15        14       13      12   11    10        9      8        7     6        5    4        3     2          1      0

                                                  Reserved                                                             pri
                                                                                                                     RW 0x0



             read_qos Fields

             Bit                     Name                                    Description                             Access     Reset
             3:0     pri                           QoS (Quality of Service) value for the read channel. A             RW         0x0
                                                   higher value has a higher priority.


             write_qos
                 QoS (Quality of Service) value for the write channel.


                       Module Instance                            Base Address                          Register Address
             l3regs                                     0xFF800000                         0xFF84B104


                   Offset: 0x4B104
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                    Bit Fields

             31        30       29      28   27    26        25     24      23     22      21    20      19     18         17     16

                                                                    Reserved

             15        14       13      12   11    10        9      8        7     6        5    4        3     2          1      0

                                                  Reserved                                                             pri
                                                                                                                     RW 0x0



             write_qos Fields

             Bit                     Name                                    Description                             Access     Reset
             3:0     pri                           QoS (Quality of Service) value for the write channel.              RW         0x0
                                                   A higher value has a higher priority.




 System Interconnect                                                                                                   Altera Corporation

         Send Feedback
<!-- p.8-128 (pdf 605) -->
                                                                                                                                  cv_5v4
    8-128         fn_mod                                                                                                       2020.02.28

            fn_mod
               Sets the block issuing capability to multiple or single outstanding transactions.


                      Module Instance                         Base Address                            Register Address
            l3regs                                     0xFF800000                        0xFF84B108


                  Offset: 0x4B108
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                  Bit Fields

            31        30       29      28   27   26      25       24      23     22      21    20      19     18         17     16

                                                                  Reserved

            15        14       13      12   11   10      9        8        7     6        5    4        3     2          1      0

                                                       Reserved                                                        wr       rd
                                                                                                                       RW     RW 0x0
                                                                                                                      0x0



            fn_mod Fields

            Bit                     Name                                   Description                             Access     Reset
            1        wr                                                                                             RW         0x0
                                                 Value                         Description
                                                 0x0     Multiple outstanding write transactions
                                                 0x1     Only a single outstanding write transaction

            0        rd                                                                                             RW         0x0
                                                 Value                         Description
                                                 0x0     Multiple outstanding read transactions
                                                 0x1     Only a single outstanding read transaction



            USB1 Register Descriptions
               Registers associated with the USB1 slave interface. This slave is used by the DMA controller built into the
               USB1 to access slaves attached to the L3/L4 Interconnect.
                  Offset: 0xa000

                  fn_mod_ahb on page 8-129
                  Controls how AHB-lite burst transactions are converted to AXI tranactions.


Altera Corporation                                                                                                 System Interconnect

                                                                                                                      Send Feedback
<!-- p.8-129 (pdf 606) -->
cv_5v4
2020.02.28                                                                                                 fn_mod_ahb      8-129

                  read_qos on page 8-130
                  QoS (Quality of Service) value for the read channel.
                  write_qos on page 8-131
                  QoS (Quality of Service) value for the write channel.
                  fn_mod on page 8-132
                  Sets the block issuing capability to multiple or single outstanding transactions.

             fn_mod_ahb
                Controls how AHB-lite burst transactions are converted to AXI tranactions.


                       Module Instance                        Base Address                       Register Address
             l3regs                                    0xFF800000                   0xFF84C028


                  Offset: 0x4C028
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                  Bit Fields

             31       30       29   28     27     26     25       24      23   22    21     20        19     18    17        16

                                                                  Reserved

             15       14       13   12     11     10      9       8        7   6      5     4         3      2      1        0

                                                       Reserved                                                    wr_    rd_incr_
                                                                                                                  incr_   override
                                                                                                                  overr
                                                                                                                          RW 0x0
                                                                                                                   ide
                                                                                                                    RW
                                                                                                                   0x0




 System Interconnect                                                                                              Altera Corporation

         Send Feedback
<!-- p.8-130 (pdf 607) -->
                                                                                                                          cv_5v4
    8-130         read_qos                                                                                             2020.02.28

            fn_mod_ahb Fields

            Bit                Name                                   Description                          Access     Reset
            1        wr_incr_override           Controls how AHB-lite write burst transactions are           RW        0x0
                                                converted to AXI tranactions.

                                                Value                    Description
                                                0x0     The L3 Interconnect converts AHB-lite write
                                                        bursts to AXI transactions in accordance with
                                                        the default behavior as specified in the Arm
                                                        NIC-301 documentation.
                                                0x1     The L3 Interconnect converts AHB-lite write
                                                        bursts to AXI single transactions.

            0        rd_incr_override           Controls how AHB-lite read burst transactions are            RW        0x0
                                                converted to AXI tranactions.

                                                Value                    Description
                                                0x0     The L3 Interconnect converts AHB-lite read
                                                        bursts to AXI transactions in accordance with
                                                        the default behavior as specified in the Arm
                                                        NIC-301 documentation.
                                                0x1     The L3 Interconnect converts AHB-lite read
                                                        bursts to AXI single transactions.



            read_qos
               QoS (Quality of Service) value for the read channel.


                      Module Instance                       Base Address                         Register Address
            l3regs                                    0xFF800000                    0xFF84C100


                  Offset: 0x4C100
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.




Altera Corporation                                                                                          System Interconnect

                                                                                                               Send Feedback
<!-- p.8-131 (pdf 608) -->
cv_5v4
2020.02.28                                                                                                      write_qos       8-131

                                                                    Bit Fields

             31        30       29      28   27    26        25     24      23     22      21    20      19     18         17     16

                                                                    Reserved

             15        14       13      12   11    10        9      8        7     6        5    4        3     2          1      0

                                                  Reserved                                                             pri
                                                                                                                     RW 0x0



             read_qos Fields

             Bit                     Name                                    Description                             Access     Reset
             3:0     pri                           QoS (Quality of Service) value for the read channel. A             RW         0x0
                                                   higher value has a higher priority.


             write_qos
                 QoS (Quality of Service) value for the write channel.


                       Module Instance                            Base Address                          Register Address
             l3regs                                     0xFF800000                         0xFF84C104


                   Offset: 0x4C104
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                    Bit Fields

             31        30       29      28   27    26        25     24      23     22      21    20      19     18         17     16

                                                                    Reserved

             15        14       13      12   11    10        9      8        7     6        5    4        3     2          1      0

                                                  Reserved                                                             pri
                                                                                                                     RW 0x0



             write_qos Fields

             Bit                     Name                                    Description                             Access     Reset
             3:0     pri                           QoS (Quality of Service) value for the write channel.              RW         0x0
                                                   A higher value has a higher priority.




 System Interconnect                                                                                                   Altera Corporation

         Send Feedback
<!-- p.8-132 (pdf 609) -->
                                                                                                                                  cv_5v4
    8-132         fn_mod                                                                                                       2020.02.28

            fn_mod
               Sets the block issuing capability to multiple or single outstanding transactions.


                      Module Instance                         Base Address                            Register Address
            l3regs                                     0xFF800000                        0xFF84C108


                  Offset: 0x4C108
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                  Bit Fields

            31        30       29      28   27   26      25       24      23     22      21    20      19     18         17     16

                                                                  Reserved

            15        14       13      12   11   10      9        8        7     6        5    4        3     2          1      0

                                                       Reserved                                                        wr       rd
                                                                                                                       RW     RW 0x0
                                                                                                                      0x0



            fn_mod Fields

            Bit                     Name                                   Description                             Access     Reset
            1        wr                                                                                             RW         0x0
                                                 Value                         Description
                                                 0x0     Multiple outstanding write transactions
                                                 0x1     Only a single outstanding write transaction

            0        rd                                                                                             RW         0x0
                                                 Value                         Description
                                                 0x0     Multiple outstanding read transactions
                                                 0x1     Only a single outstanding read transaction




Altera Corporation                                                                                                 System Interconnect

                                                                                                                      Send Feedback
<!-- p.8-133 (pdf 610) -->
cv_5v4
2020.02.28                                                               System Interconnect Revision History     8-133



      System Interconnect Revision History

      Table 8-6: System Interconnect Revision History

              Document Version                                         Changes

             2015.05.04          • Reference AXI ID encoding in MPU chapter
                                 • Add information about the SDRAM address space

             2014.12.15          • Minor correction to table in "Available Address Maps"
                                 • Add detail to "L3 Address Space"

             2014.06.30          • Corrected master interconnect security properties for:
                                   • Ethernet MAC
                                   • ETR
                                 • Added address map and register descriptions

             2014.02.28          Maintenance release
             2013.12.30          Maintenance release

             1.2                 Minor updates.

             1.1                 •   Added interconnect connectivity matrix.
                                 •   Rearranged functional description sections.
                                 •   Simplified address remapping section.
                                 •   Added address map and register definitions section.

             1.0                 Initial release.




 System Interconnect                                                                                     Altera Corporation

         Send Feedback
