<!-- source: cv_5v4.pdf | pdf pages 41-60 | printed pages 2-1 to 2-20 | revision 5v4 (2020.02.28, Quartus Prime 20.1) -->
<!-- cite as: chapter file + printed page, never the PDF page -->

# 2. Introduction to the Hard Processor System

<!-- no printed page (pdf 41) -->
        2020.02.28
                                                Introduction to the Hard Processor System
                                                                                                                                                                             2
       cv_5v4                       Subscribe                 Send Feedback


                The Cyclone® V system-on-a-chip (SoC) is composed of two distinct portions- a single- or dual-core Arm
                Cortex-A9 hard processor system (HPS) and an FPGA. The HPS architecture integrates a wide set of
                peripherals that reduce board size and increase performance within a system.
                The SoC features the FPGA I/O, which is I/O pins dedicated to the FPGA fabric.
    Figure 2-1: Intel SoC Device Block Diagram


                                                                               Altera SoC Device
                                                           HPS Portion                                             FPGA Portion

                                               Flash           SDRAM Controller
                                             Controllers          Subsystem                                 Control      User             HSSI
                                                                                                             Block       I/O          Transceivers
                                               Cortex-A9 MPU Subsystem
                                                                                          HPS-FPGA
                                                                                          Interfaces                 FPGA Fabric
                                               On-Chip         Support                                    (LUTs, RAMs, Multipliers & Routing)
                                              Memories       Peripherals
                                              PLLs     Interface     Debug                                  PLLs       Hard        Hard Memory
                                                      Peripherals                                                      PCIe         Controllers




                The HPS consists of the following types of modules:
                •    Microprocessor unit (MPU) subsystem with single or dual Arm Cortex-A9 MPCore processors
                •    Flash memory controllers
                •    SDRAM controller subsystem
                •    System interconnect
                •    On-chip memories
                •    Support peripherals
                •    Interface peripherals
                •    Debug components
                •    Phase-locked loops (PLLs)


     Intel Corporation. All rights reserved. Intel, the Intel logo, Altera, Arria, Cyclone, Enpirion, MAX, Nios, Quartus and Stratix words and logos are trademarks of
     Intel Corporation or its subsidiaries in the U.S. and/or other countries. Intel warrants performance of its FPGA and semiconductor products to current                 ISO
     specifications in accordance with Intel's standard warranty, but reserves the right to make changes to any products and services at any time without notice.        9001:2015
     Intel assumes no responsibility or liability arising out of the application or use of any information, product, or service described herein except as expressly     Registered
     agreed to in writing by Intel. Intel customers are advised to obtain the latest version of device specifications before relying on any published information
     and before placing orders for products or services.
     *Other names and brands may be claimed as the property of others.

www.altera.com
101 Innovation Drive, San Jose, CA 95134
<!-- p.2-2 (pdf 42) -->
                                                                                                                          cv_5v4
     2-2         Introduction to the Hard Processor System                                                             2020.02.28

                 The HPS incorporates third-party intellectual property (IP) from several vendors.
                 The dual-processor HPS supports symmetric (SMP) and asymmetric (AMP) multiprocessing.
                 The FPGA portion of the device contains:
                 •   FPGA fabric
                 •   Control block (CB)
                 •   PLLs
                 •   High-speed serial interface (HSSI) transceivers, depending on the device variant
                 •   Hard PCI Express* (PCI-e) controllers
                 •   Hard memory controllers
                 The HPS and FPGA communicate with each other through bus interfaces that bridge the two distinct
                 portions. On a power-on reset, the HPS can boot from multiple sources, including the FPGA fabric and
                 external flash. The FPGA can be configured through the HPS or an externally supported device.
                 The HPS and FPGA portions of the device each have their own pins. Pins are not freely shared between
                 the HPS and the FPGA fabric. The HPS I/O pins are configured by boot software executed by the MPU in
                 the HPS. Software executing on the HPS accesses control registers in the system manager to assign HPS
                 I/O pins to the available HPS modules. The FPGA I/O pins are configured by an FPGA configuration
                 image through the HPS or any external source supported by the device.
                 The MPU subsystem can boot from flash devices connected to the HPS pins. When the FPGA portion is
                 configured by an external source, the MPU subsystem can boot from flash memory devices available to the
                 FPGA portion of the device.
                 The HPS and FPGA portions of the device have separate external power supplies and independently
                 power on. You can power on the HPS without powering on the FPGA portion of the device. However, to
                 power on the FPGA portion, the HPS must already be on or powered at the same time as the FPGA
                 portion. You can also turn off the FPGA portion of the device while leaving the HPS power on.

      Table 2-1: Valid SoC Power Modes
                       HPS                                   FPGA                               Valid?
           Off                              Off                            Yes
           Off                              On                             No
           On                               Off                            Yes
           On                               On                             Yes


                 Related Information
                 • Booting and Configuration on page 31-1
                 • Cyclone V Device Datasheet




Altera Corporation                                                                    Introduction to the Hard Processor System

                                                                                                              Send Feedback
<!-- p.2-3 (pdf 43) -->
cv_5v4
2020.02.28                                                                               Features of the HPS      2-3



      Features of the HPS
                  The main modules of the HPS are:
                  •   MPU subsystem featuring a single- or dual-core Arm Cortex-A9 MPCore processor
                  •   General-purpose direct memory access (DMA) controller
                  •   Two ethernet media access controllers (EMACs)
                  •   Two USB 2.0 on-the-go (OTG) controllers
                  •   NAND flash controller
                  •   Quad SPI flash controller
                  •   Secure digital/multimedia card (SD/MMC) controller
                  •   Two serial peripheral interface (SPI) master controllers
                  •   Two SPI slave controllers
                  •   Four inter-integrated circuit (I2C) controllers
                  •   64 KB on-chip RAM
                  •   64 KB on-chip boot ROM
                  •   Two UARTs
                  •   Four timers
                  •   Two watchdog timers
                  •   Three general-purpose I/O (GPIO) interfaces
                  •   Two controller area network (CAN) controllers
                  •   Arm CoreSight debug components:
                      • Debug access port (DAP)
                      • Trace port interface unit (TPIU)
                      • System trace macrocell (STM)
                      • Program trace macrocell (PTM)
                      • Embedded trace router (ETR)
                      • Embedded cross trigger (ECT)
                  •   System manager
                  •   Clock manager
                  •   Reset manager
                  •   Scan manager
                  •   FPGA manager
                  •   SDRAM controller subsystem




         (1)
               Two of the four I2Cs, provide support for general purpose.

 Introduction to the Hard Processor System                                                              Altera Corporation

          Send Feedback
<!-- p.2-4 (pdf 44) -->
                                                                                                                                                                                                                                                                      cv_5v4
     2-4         HPS Block Diagram and System Integration                                                                                                                                                                                                          2020.02.28



      HPS Block Diagram and System Integration
      HPS Block Diagram
      Figure 2-2: HPS Block Diagram

             FPGA Portion                                                                          FPGA to HPS                HPS to FPGA           Lightweight HPS to FPGA

                                                                                    Control           Masters                     Slaves                        Slaves                                                                    1-6
                                                                                     Block                                                                                                                                               Masters

                                                                                                            32-, 64-, 128-Bit AXI       32-, 64-, 128-Bit AXI       32-Bit AXI



                                                                                    FPGA           FPGA-to-HPS                 HPS-to-FPGA                Lightweight
                                                                                   Manager            Bridge                     Bridge                HPS-to-FPGA Bridge

                                                                                32-Bit        64-Bit AXI                   64-Bit AXI              32-Bit AXI
                L4, 32-Bit Bus

                                                        L3 Interconnect                                                                                                  MPU Subsystem
                                                           (NIC-301)                                                                                                                        Arm Cortex-A9
                                                                                                                                                                                               MPCore
                                               32-Bit                                                                                                                                      CPU0       CPU1
                                    DAP
                                                                                                                                                   64-Bit                  ACP ID                  SCU
                                                                                                                                                                                         ACP
                                               32-Bit                                                                                                                      Mapper
                                        ETR
                                                                                                           L3 Main
                                               32-Bit                                                       Switch                                                                                L2
                                  SD/MMC                                                                                                           64-Bit                                        Cache
                                                             L3 Master
                                                             Peripheral                                                                            32-Bit
                                    EMAC       32-Bit                                                                                                                             STM
                                                              Switch      32-Bit
                                     (2)                                                                                                           32-Bit
                                                                                                                                                                             Boot ROM          SDRAM Controller Subsystem
                                    USB        32-Bit
                                    OTG                                                                                                            64-Bit
                                                                                                                                                                           On-Chip RAM           SDRAM Controller
                                    (2)                                                                                                                                                                                     Altera PHY
                                                                                                                                                   32-Bit                                                Single-Port        Interface         DDR
                                               32-Bit                                                                                                                                                     Memory                              PHY
                                    NAND                                                                                                                                                                 Controller
                                    Flash                                                 32-Bit                                                   64-Bit                 DMA


                                               32-Bit
                                               32-Bit                                                                                                                                                                                      HPS I/O Pins
                                                                                   L3 Slave Peripheral Switch                                      32-Bit                 Quad
                                               32-Bit                                                                                                                      SPI
                                                                                                                                                                          Flash
                                                                                                                                                                                                                                         External Memory


                                    L4, 32-Bit Bus



                                 CAN          Timer        I2 C      Watchdog         UART          GPIO             SPI          Clock         Reset        Scan           System
                                  (2)           (4)        (4)        Timer            (2)           (3)             (4)         Manager       Manager      Manager         Manager
                                                                        (2)




Altera Corporation                                                                                                                                                                                  Introduction to the Hard Processor System

                                                                                                                                                                                                                                                           Send Feedback
<!-- p.2-5 (pdf 45) -->
cv_5v4
2020.02.28                                                                                   Cortex-A9 MPCore        2-5

      Cortex-A9 MPCore
              The MPU subsystem provides the following functionality:
              • Arm Cortex-A9 MPCore
                • One or two Arm Cortex-A9 processors
                • NEON™ single instruction, multiple data (SIMD) coprocessor and vector floating-point v3 (VFPv3)
                  per processor
                • Snoop control unit (SCU) to ensure coherency between processors
                • Accelerator coherency port (ACP) that accepts coherency memory access requests
                • Interrupt controller
                • One general-purpose timer and one watchdog timer per processor
                • Debug and trace features
                • 32 KB instruction and 32 KB data level 1 (L1) caches per processor
                • Memory management unit (MMU) per processor
              • Arm L2-310 level 2 (L2) cache
                • Shared 512 KB L2 cache
              • ACP ID mapper
                  • Maps the 12-bit ID from the level 3 (L3) interconnect to the 3-bit ID supported by the ACP
              A programmable address filter in the L2 cache controls which portions of the 32-bit physical address space
              can be accessed by each master.
              Related Information
              HPS Block Diagram on page 2-4

      HPS Interfaces
              The Cyclone V device family provides multiple communication channels to the HPS.

      HPS–FPGA Memory-Mapped Interfaces
              The HPS–FPGA memory-mapped interfaces provide the major communication channels between the
              HPS and the FPGA fabric. The HPS–FPGA memory-mapped interfaces include:
              • FPGA–to–HPS bridge—a high–performance bus with a configurable data width of 32, 64, or 128 bits,
                allowing the FPGA fabric to master transactions to the slaves in the HPS. This interface allows the
                FPGA fabric to have full visibility into the HPS address space. This interface also provides access to the
                coherent memory interface
              • HPS–to–FPGA bridge—a high–performance interface with a configurable data width of 32, 64, or 128
                bits, allowing the HPS to master transactions to slaves in the FPGA fabric
              • Lightweight HPS–to–FPGA bridge—an interface with a 32–bit fixed data width, allowing the HPS to
                master transactions to slaves in the FPGA fabric
              Related Information
              HPS-FPGA Bridges on page 9-1




 Introduction to the Hard Processor System                                                                Altera Corporation

         Send Feedback
<!-- p.2-6 (pdf 46) -->
                                                                                                                       cv_5v4
     2-6       Other HPS Interfaces                                                                                 2020.02.28

      Other HPS Interfaces
               • TPIU trace—sends trace data created in the HPS to the FPGA fabric
               • FPGA System Trace Macrocell (STM) —an interface that allows the FPGA fabric to send hardware
                 events to be stored in the HPS trace data
               • FPGA cross–trigger—an interface that allows the CoreSight trigger system to send triggers to IP cores
                 in the FPGA, and vise versa
               • DMA peripheral interface—multiple peripheral–request channels
               • FPGA manager interface—signals that communicate with the FPGA fabric for boot and configuration
               • Interrupts—allow soft IP cores to supply interrupts directly to the MPU interrupt controller
               • MPU standby and events—signals that notify the FPGA fabric that the MPU is in standby mode and
                 signals that wake up Cortex-A9 processors from a wait for event (WFE) state
               • HPS debug interface – an interface that allows the HPS debug control domain (debug APB) to extend
                 into FPGA
               Other HPS–FPGA communications channels:
               • FPGA clocks and resets
               • HPS–to–FPGA JTAG—allows the HPS to master the FPGA JTAG chain

      System Interconnect
               The system interconnect consists of the main L3 interconnect and level 4 (L4) buses. The L3 interconnect
               is an Arm NIC-301 module composed of the following switches:
               • L3 main switch
                 • Connects the master, slaves, and other subswitches
                 • Provides 64-bit switching capabilities
               • L3 master peripheral switch
                 • Connects master ports of peripherals with integrated DMA controllers to the L3 main switch
               • L3 slave peripheral switch
                     • Connects slave ports of peripherals to the L3 main switch
               Related Information
               System Interconnect on page 8-1

      SDRAM Controller Subsystem
               HPS and FPGA fabric masters have access to the SDRAM controller subsystem.
               The SDRAM controller subsystem implements the following high-level features:
               • Support for double data rate 2 (DDR2), DDR3, and low-power double data rate 2 (LPDDR2) devices
               • Error correction code (ECC) support, including calculation, single-bit error correction and write-back,
                 and error counters
               • Fully-programmable timing parameter support for all JEDEC-specified timing parameters
               • All ports support memory protection and mutual accesses
               • FPGA fabric interface with up to six ports that can be combined for a data width up to 256-bits wide
                 using Avalon-MM and AXI interfaces.
               The SDRAM controller subsystem is composed of the SDRAM controller, DDR PHY, control and status
               registers and their associated interfaces.



Altera Corporation                                                                 Introduction to the Hard Processor System

                                                                                                           Send Feedback
<!-- p.2-7 (pdf 47) -->
cv_5v4
2020.02.28                                                                                 SDRAM Controller      2-7

                Related Information
                SDRAM Controller Subsystem on page 12-1

             SDRAM Controller
                The SDRAM controller contains a multiport front end (MPFE) that accepts requests from HPS masters
                and from soft logic in the FPGA fabric through the FPGA-to-HPS SDRAM interface.
                The SDRAM controller offers the following features:
                •   Up to 4 GB address range
                •   8-, 16-, and 32-bit data widths
                •   Optional ECC support
                •   Low-voltage 1.35V DDR3L and 1.2V DDR3U support
                •   Full memory device power management support
                •   Two chip selects (DDR2 and DDR3)
                The SDRAM controller provides the following features to maximize memory performance:
                •   Command reordering (look-ahead bank management)
                •   Data reordering (out of order transactions)
                •   Deficit round-robin arbitration with aging for bandwidth management
                •   High-priority bypass for latency sensitive traffic

                Related Information
                SDRAM Controller Subsystem on page 12-1

             DDR PHY
                The DDR PHY interfaces the single port memory controller to the HPS memory I/O.

                Related Information
                SDRAM Controller Subsystem on page 12-1

      On-Chip Memory
      On-Chip RAM
                The on-chip RAM offers the following features:
                • 64 KB size
                • 64-bit slave interface
                • High performance for all burst lengths
                Related Information
                On-Chip Memory on page 13-1

      Boot ROM
                The boot ROM offers the following features:
                • 64 KB size
                • Contains the code required to support HPS boot from cold or warm reset
                • Used exclusively for booting the HPS

 Introduction to the Hard Processor System                                                             Altera Corporation

         Send Feedback
<!-- p.2-8 (pdf 48) -->
                                                                                                                          cv_5v4
     2-8       Flash Memory Controllers                                                                                2020.02.28

               Related Information
               • On-Chip Memory on page 13-1
               • Booting and Configuration on page 31-1

      Flash Memory Controllers
      NAND Flash Controller
               The NAND flash controller is based on the Cadence® Design IP® NAND Flash Memory Controller and
               offers the following functionality and features:
               •     Supports one x8 NAND flash device
               •     Supports Open NAND Flash Interface (ONFI) 1.0
               •     Supports NAND flash memories from Hynix, Samsung, Toshiba, Micron, and ST Micro
               •     Supports programmable 512 byte (4-, 8-, or 16-bit correction) or 1024 byte (24-bit correction) ECC
                     sector size
               •     Supports pipeline read-ahead and write commands for enhanced read/write throughput
               •     Supports devices with 32, 64, 128, 256, 384, or 512 pages per block
               •     Supports multiplane devices
               •     Supports page sizes of 512 bytes, 2 kilobytes (KB), 4 KB, or 8 KB
               •     Supports single-level cell (SLC) and multi-level cell (MLC) devices with programmable correction
                     capabilities
               •     Provides internal DMA
               •     Provides programmable access timing
               Related Information
               NAND Flash Controller on page 14-1

      Quad SPI Flash Controller
               The quad SPI flash controller is based on the Cadence Quad SPI Flash Controller and offers the following
               features:
               •     Supports SPIx1, SPIx2, or SPIx4 (Quad SPI) serial NOR flash devices
               •     Supports direct access and indirect access modes
               •     Supports single, dual, and quad I/O instructions
               •     Support up to four chip selects
               •     Programmable write-protected regions
               •     Programmable delays between transactions
               •     Programmable device sizes
               •     Support eXecute-In-Place (XIP) mode
               •     Programmable baud rate generator to generate device clocks
               Related Information
               Quad SPI Flash Controller on page 16-1




Altera Corporation                                                                    Introduction to the Hard Processor System

                                                                                                              Send Feedback
<!-- p.2-9 (pdf 49) -->
cv_5v4
2020.02.28                                                                                SD/MMC Controller      2-9

      SD/MMC Controller
               The Secure Digital (SD), Multimedia Card (MMC), (SD/MMC) and CE-ATA host controller is based on
               the Synopsys DesignWare* Mobile Storage Host controller and offers the following features:
               •   Integrated descriptor-based DMA
               •   Supports CE-ATA digital protocol commands
               •   Supports single card
               •   Single data rate (SDR) mode only
               •   Programmable card width: 1-, 4-, and 8-bit
               •   Programmable card types: SD, SDIO, or MMC
               •   Up to 64 KB programmable block size
               •   Supports the following standards and card types:
                 • SD, including eSD—version 3.0(2)
                 • SDIO, including embedded SDIO (eSDIO)—version 3.0(3)
                 • CE-ATA—version 1.1
               • Supports various types of multimedia cards, MMC version 4.41(4)
                 • MMC: 1-bit data bus
                 • Reduced-size MMC (RSMMC): 1-bit and 4-bit data bus
                 • MMCMobile: 1-bit data bus
                 • MMCPlus: 1-bit, 4-bit, and 8-bit data bus
                 • Default speed and high speed
               • Supports embedded MMC (eMMC) version 4.41(5)
                   • 1-bit, 4-bit and 8-bit data bus
               Note: For an inclusive list of the programmable card types and versions supported, refer to the SD/MMC
                     Controller chapter.
               Related Information
               SD/MMC Controller on page 15-1

      Support Peripherals
      Clock Manager
               The clock manager offers the following features:
               • Manages clocks for HPS
               • Supports dynamic clock tuning
               Related Information
               Clock Manager on page 3-1




         (2)
             Does not support SDR50, SDR104, and DDR50 modes.
         (3)
             Does not support SDR50, SDR104, and DDR50 modes.
         (4)
             Does not support DDR mode.
         (5)
             Does not support DDR mode.

 Introduction to the Hard Processor System                                                             Altera Corporation

          Send Feedback
<!-- p.2-10 (pdf 50) -->
                                                                                                                        cv_5v4
    2-10       Reset Manager                                                                                         2020.02.28

      Reset Manager
               The reset manager manages both hardware and software reset sources in the HPS. Reset status is also
               provided. Reset types include cold, warm, and debug. Reset behavior depends on the type.
               Related Information
               Reset Manager on page 4-1

      System Manager
               The system manager controls system functions and modules that need external control signals. The system
               manager offers the following features:
               • ECC monitoring and control
               • Low-level control of peripheral features not accessible through the control and status registers (CSRs)
               • Freeze controller that places I/O elements into a safe state for configuration
               Related Information
               System Manager on page 6-1

      Scan Manager
               The scan manager is used to configure and manage HPS I/O pins and to communicate with the FPGA
               JTAG.
               Related Information
               Scan Manager on page 7-1

      Timers
               The four timers are based on the Synopsys DesignWare APB Timer peripheral and offer the following
               features:
               •     32-bit timer resolution
               •     Free-running timer mode
               •     Supports a time-out period of up to 43 seconds when the timer clock frequency is 100 MHz
               •     Interrupt generation
               Related Information
               Timer on page 24-1

      Watchdog Timers
               The two watchdog timers are based on the Synopsys DesignWare APB Watchdog Timer peripheral and
               offer the following features:
               •     32-bit timer resolution
               •     Interrupt request
               •     Reset request
               •     Programmable time-out period up to approximately 86 seconds (assuming a 50 MHz input clock
                     frequency)
               Related Information
               Watchdog Timer on page 25-1



Altera Corporation                                                                  Introduction to the Hard Processor System

                                                                                                            Send Feedback
<!-- p.2-11 (pdf 51) -->
cv_5v4
2020.02.28                                                                                    DMA Controller        2-11

      DMA Controller
              The DMA controller provides high-bandwidth data transfers for modules without integrated DMA
              controllers. The DMA controller is based on the Arm Corelink* DMA Controller (DMA-330) and offers
              the following features:
              • Micro-coded to support flexible transfer types
                  • Memory-to-memory
                  • Memory-to-peripheral
                  • Peripheral-to-memory
                  • Scatter-gather
              •   Supports up to eight channels
              •   Supports flow control with 31 peripheral handshake interfaces
              •   Software can schedule up to 16 outstanding read and 16 outstanding write instructions
              •   Supports nine interrupt lines: one for DMA thread abort and eight for external events
              Related Information
              DMA Controller on page 17-1

      FPGA Manager
              The FPGA manager offers the following features:
              •   Manages configuration of the FPGA portion of the device
              •   32-bit fast passive parallel configuration interface to the FPGA CSS block
              •   Partial reconfiguration
              •   Compressed FPGA configuration images
              •   Advanced Encryption Standard (AES) encrypted FPGA configuration images
              •   Monitors configuration-related signals in FPGA
              •   Provides 32 general-purpose inputs and 32 general-purpose outputs to the FPGA fabric
              Related Information
              FPGA Manager on page 5-1

      Interface Peripherals
      EMACs
              The two EMACs are based on the Synopsys DesignWare 3504-0 Universal 10/100/1000 Ethernet MAC and
              offer the following features:
              • Supports 10, 100, and 1000 Mbps standard
              • Integrated DMA controller
              • Supports the PHY interfaces using the HPS I/O pins:
                • Reduced gigabit media independent interface (RGMII)
              • Supports the PHY interfaces using adaptor logic to route signals to the FPGA I/O pins:
                  •   Media independent interface (MII)
                  •   Gigabit media independent interface (GMII)
                  •   Reduced gigabit media independent interface (RGMII)
                  •   Serial gigabit media independent interface (SGMII) supported through the GMII to FPGA fabric
                      with additional external conversion logic

 Introduction to the Hard Processor System                                                                Altera Corporation

         Send Feedback
<!-- p.2-12 (pdf 52) -->
                                                                                                                         cv_5v4
    2-12       USB Controllers                                                                                        2020.02.28

               • The Ethernet Controller has two choices for the management control interface used for configuration
                 and status monitoring of the PHY
                     • Management data input/output (MDIO)
                     • I2C PHY management through a separate I2C module within the HPS
               •     Supports IEEE 1588-2002 and IEEE 1588-2008 standards for precision networked clock synchroniza‐
                     tion
               •     IEEE 802.3-az, version D2.0 of Energy Efficient Ethernet
               •     Supports IEEE 802.1Q VLAN tag detection for reception frames
               •     Supports a variety of address filtering modes
               Related Information
               Ethernet Media Access Controller on page 18-1

      USB Controllers
               The HPS provides two USB 2.0 Hi-Speed On-the-Go (OTG) controllers from Synopsys DesignWare. The
               USB controller signals cannot be routed to the FPGA like those of other peripherals; instead they are
               routed to the dedicated I/O.
               Each of the USB controllers offers the following features:
               • Complies with the following specifications:
                 • USB OTG Revision 1.3
                 • USB OTG Revision 2.0
                 • Embedded Host Supplement to the USB Revision 2.0 Specification
               • Supports software-configurable modes of operation between OTG 1.3 and OTG 2.0
               • Supports all USB 2.0 speeds:
                     • High speed (HS, 480-Mbps)
                     • Full speed (FS, 12-Mbps)
                     • Low speed (LS, 1.5-Mbps)
                    Note: In host mode, all speeds are supported; however, in device mode, only high speed and full
                           speed are supported.
               • Local buffering with Error Correction Code (ECC) support
                     Note: The USB 2.0 OTG controller does not support the following interface standards:
                      • Enhanced Host Controller Interface (EHCI)
                      • Open Host Controller Interface (OHCI)
                      • Universal Host Controller Interface (UHCI)
               • Supports USB 2.0 Transceiver Macrocell Interface Plus (UTMI+) Low Pin Interface (ULPI) PHYs (SDR
                 mode only)
               • Supports up to 16 bidirectional endpoints, including control endpoint 0
                 Note: Only seven periodic device IN endpoints are supported.
               • Supports up to 16 host channels
                 Note: In host mode, when the number of device endpoints is greater than the number of host
                       channels, software can reprogram the channels to support up to 127 devices, each having 32
                       endpoints (IN + OUT), for a maximum of 4,064 endpoints.
               • Supports generic root hub
               • Supports automatic ping capability



Altera Corporation                                                                   Introduction to the Hard Processor System

                                                                                                             Send Feedback
<!-- p.2-13 (pdf 53) -->
cv_5v4
2020.02.28                                                                                   I2C Controllers     2-13

              Related Information
              • USB 2.0 OTG Controller on page 19-1
              • Universal Serial Bus (USB) website
                Additional information is available in the On The Go and Embedded Host Supplement to the USB
                Revision 2.0 Specification, which you can download from the USB Implementers Forum website.

      I2C Controllers
              The four I2C controllers are based on Synopsys DesignWare APB I2C controller which offer the following
              features:
              •   Two controllers support I2C management interfaces for use by the EMAC controllers
              •   Support both 100 KBps and 400 KBps modes
              •   Support both 7-bit and 10-bit addressing modes
              •   Support master and slave operating mode
              •   Direct access for host processor
              •   DMA controller may be used for large transfers
              Related Information
              I2C Controller on page 21-1

      UARTs
              The HPS provides two UART controllers to provide asynchronous serial communications. The two UART
              modules are based on Synopsys DesignWare APB Universal Asynchronous Receiver/ Transmitter
              peripheral and offer the following features:
              •   16550-compatible UART
              •   Support automatic flow control as specified in 16750 standard
              •   Programmable baud rate up to 6.25 MBaud (with 100MHz reference clock)
              •   Direct access for host processor
              •   DMA controller may be used for large transfers
              •   128-byte transmit and receive FIFO buffers
              Related Information
              UART Controller on page 22-1

      CAN Controllers
              The two CAN controllers are based on the Bosch D_CAN controller and offer the following features:
              •   Compliant with CAN protocol specification 2.0 part A & B
              •   Programmable communication rate up to 1 Mbps
              •   Holds up to 128 messages
              •   Supports 11-bit standard and 29-bit extended identifiers
              •   Programmable interrupt scheme
              •   Direct access for host processor
              •   DMA controller may be used for large transfers
              Related Information
              CAN Controller on page 26-1



 Introduction to the Hard Processor System                                                             Altera Corporation

         Send Feedback
<!-- p.2-14 (pdf 54) -->
                                                                                                                         cv_5v4
    2-14       SPI Master Controllers                                                                                 2020.02.28

      SPI Master Controllers
               The two SPI master controllers are based on Synopsys DesignWare Synchronous Serial Interface (SSI)
               controller and offer the following features:
               • Choice of Motorola* SPI, Texas Instruments* Synchronous Serial Protocol or National Semiconductor*
                 Microwire protocol
               • Programmable data frame size from 4 bits to 16 bits
               • Supports full- and half-duplex modes
               • Supports up to four chip selects
               • Direct access for host processor
               • DMA controller may be used for large transfers
               • Programmable master serial bit rate
               • Support for rxd sample delay
               • Transmit and receive FIFO buffers are 256 words deep
               Related Information
               SPI Controller on page 20-1

      SPI Slave Controllers
               The two SPI slave controllers are based on Synopsys DesignWare Synchronous Serial Interface (SSI)
               controller and offer the following features:
               •     Programmable data frame size from 4 bits to 16 bits
               •     Supports full- and half-duplex moces
               •     Direct access for host processor
               •     DMA controller may be used for large transfers
               •     Transmit and receive FIFO buffers are 256 words deep
               Related Information
               SPI Controller on page 20-1

      GPIO Interfaces
               The HPS provides three GPIO interfaces that are based on Synopsys DesignWare APB General Purpose
               Programming I/O peripheral and offer the following features:
               • Supports digital de-bounce
               • Configurable interrupt mode
               • Supports up to 67 dedicated I/O pins and an additional 14 input-only pins
               Related Information
               General-Purpose I/O Interface on page 23-1

      CoreSight Debug and Trace
               The CoreSight debug and trace system offers the following features:




Altera Corporation                                                                   Introduction to the Hard Processor System

                                                                                                             Send Feedback
<!-- p.2-15 (pdf 55) -->
cv_5v4
2020.02.28                                                                                      Endian Support       2-15

              • Real-time program flow instruction trace through a separate PTM for each processor
              • Host debugger JTAG interface
              • Connections for cross-trigger and STM-to-FPGA interfaces, which enable soft IP cores to generate of
                triggers and system trace messages
              • Custom message injection through STM into trace stream for delivery to host debugger
              • Capability to route trace data to any slave accessible to the ETR master, which is connected to the level
                3 (L3) interconnect
              Related Information
              CoreSight Debug and Trace on page 11-1


      Endian Support
              The HPS is natively a little–endian system. All HPS slaves are little endian.
              The processor masters are software configurable to interpret data as little endian, big endian, or byte–
              invariant (BE8). All other masters, including the USB 2.0 interface, are little endian. Registers in the MPU
              and L2 cache are little endian regardless of the endian mode of the CPUs.
              Note: Intel strongly recommends that you only use little endian.
              The FPGA–to–HPS, HPS–to–FPGA, FPGA–to–SDRAM, and lightweight HPS–to–FPGA interfaces are
              little endian.
              If a processor is set to BE8 mode, software must convert endianness for accesses to peripherals and DMA
              linked lists in memory. The processor provides instructions to swap byte lanes for various sizes of data.
              The Arm Cortex-A9 MPU supports a single instruction to change the endianness of the processor and
              provides the REV and REV16 instructions to swap the endianness of bytes or half–words respectively. The
              MMU page tables are software configurable to be organized as little–endian or BE8.
              The Arm DMA controller is software configurable to perform byte lane swapping during a transfer.


      Introduction to the Hard Processor System Address Map
              The address map specifies the addresses of slaves, such as memory and peripherals, as viewed by the MPU
              and other masters. The HPS has multiple address spaces, defined in the following section.

              Related Information
              System Interconnect on page 8-1

      HPS Address Spaces
              The following table shows the HPS address spaces and their sizes.
              Address spaces are divided into one or more nonoverlapping regions. For example, the MPU address space
              has the peripheral, FPGA slaves, SDRAM window, and boot regions.
              The following figure shows the relationships between the HPS address spaces. The figure is not to scale.




 Introduction to the Hard Processor System                                                                 Altera Corporation

         Send Feedback
<!-- p.2-16 (pdf 56) -->
                                                                                                                        cv_5v4
    2-16       HPS Address Spaces                                                                                    2020.02.28

      Figure 2-3: HPS Address Space Relationships

                                                                                                      4 GB
                          Peripheral Region   Lightweight Peripheral Region
                                                 FPGA
                                FPGA             Slaves         FPGA
                               Slaves                           Slaves
                               Region                          Region                                 3 GB

                               ACP
                              Window
                                                                                      SDRAM           2 GB
                                                               SDRAM                  Region
                                                               Window
                              SDRAM
                              Window                                                                  1 GB


                                                             Boot Region
                            RAM / SDRAM                   (ROM/RAM/SDRAM)                             0 GB
                              L3                              MPU             FPGA-to-SDRAM


               The window regions provide access to other address spaces. The thin black arrows indicate which address
               space is accessed by a window region (arrows point to accessed address space). For example, accesses to
               the ACP window in the L3 address space map to a 1 GB region of the MPU address space.
               The SDRAM window in the MPU address space can grow and shrink at the top and bottom (short, blue
               vertical arrows) at the expense of the FPGA slaves and boot regions. For specific details, refer to “MPU
               Address Space”.
               The ACP window can be mapped to any 1 GB region in the MPU address space (blue vertical bidirectional
               arrow), on gigabyte-aligned boundaries.
               The following table shows the base address and size of each region that is common to the L3 and MPU
               address spaces.

      Table 2-2: Common Address Space Regions

                     Region Name                             Base Address                            Size

           FPGA slaves                          0xC0000000                          960 MB

           Peripheral                           0xFC000000                          64 MB

           Lightweight FPGA slaves              0xFF200000                          2 MB




Altera Corporation                                                                  Introduction to the Hard Processor System

                                                                                                             Send Feedback
<!-- p.2-17 (pdf 57) -->
cv_5v4
2020.02.28                                                                                 SDRAM Address Space        2-17

      SDRAM Address Space
               The SDRAM address space is up to 4 GB. The entire address space can be accessed through the
               FPGA-to-HPS SDRAM interface from the FPGA fabric. The total amount of SDRAM addressable from
               the other address spaces can be configured at runtime.

               Related Information
               System Interconnect on page 8-1
               For more information about how to configure SDRAM address space.

      MPU Address Space
               The MPU address space is 4 GB and applies to addresses generated inside the MPU.
               The MPU address space contains the following regions:
               • The SDRAM window region provides access to a large, configurable portion of the 4 GB SDRAM
                 address space.
               The address filtering start and end registers in the L2 cache controller define the SDRAM window
               boundaries. The boundaries are megabyte-aligned. Addresses within the boundaries route to the SDRAM
               master. Addresses outside the boundaries route to the system interconnect master.
               Related Information
               • HPS Address Spaces on page 2-15
                 For more information, refer to the "HPS Address Space Relationships" table.
               • System Interconnect on page 8-1
                 For more information regarding SDRAM address mapping, refer to the System Interconnect chapter.
               • Cortex-A9 Microprocessor Unit Subsystem on page 10-1
               • HPS Address Spaces on page 2-15

      L3 Address Space
               The L3 address space is 4 GB and applies to all L3 masters except the MPU. The L3 address space has more
               configuration options than the other address spaces.
               Related Information
               System Interconnect on page 8-1
               For more information about configuring the L3 address space, refer to the System Interconnect chapter.

      HPS Peripheral Region Address Map
               Each peripheral slave interface has a dedicated address range in the peripheral region. The table below lists
               the base address and address range size for each slave.

      Table 2-3: Peripheral Region Address Map

              Slave Identifier               Description                 Base Address                      Size

             STM                      Space Trace Macrocell       0xFC000000                   48 MB

             DAP                      Debug Access Port           0xFF000000                   2 MB


 Introduction to the Hard Processor System                                                                  Altera Corporation

         Send Feedback
<!-- p.2-18 (pdf 58) -->
                                                                                                                    cv_5v4
    2-18       HPS Peripheral Region Address Map                                                                 2020.02.28

             Slave Identifier                Description             Base Address                      Size

           LWFPGASLAVES             FPGA slaves accessed with 0xFF200000                  2 MB
                                    lightweight HPS-to-FPGA
                                    bridge

           LWHPS2FPGAREGS           Lightweight HPS-to-FPGA 0xFF400000                    1 MB
                                    bridge global programm‐
                                    er's view (GPV) registers

           HPS2FPGAREGS             HPS-to-FPGA bridge GPV 0xFF500000                     1 MB
                                    registers

           FPGA2HPSREGS             FPGA-to-HPS bridge GPV 0xFF600000                     1 MB
                                    registers

           EMAC0                    Ethernet MAC 0              0xFF700000                8 KB

           EMAC1                    Ethernet MAC 1              0xFF702000                8 KB

           SDMMC                    SD/MMC                      0xFF704000                4 KB

           QSPIREGS                 Quad SPI flash controller   0xFF705000                4 KB
                                    registers

           FPGAMGRREGS              FPGA manager registers      0xFF706000                4 KB

           ACPIDMAP                 ACP ID mapper registers     0xFF707000                4 KB

           GPIO0                    GPIO 0                      0xFF708000                4 KB

           GPIO1                    GPIO 1                      0xFF709000                4 KB

           GPIO2                    GPIO 2                      0xFF70A000                4 KB

           L3REGS                   L3 interconnect GPV         0xFF800000                1 MB

           NANDDATA                 NAND flash controller       0xFF900000                64 KB
                                    data

           QSPIDATA                 Quad SPI flash data         0xFFA00000                1 MB

           USB0                     USB 2.0 OTG 0 controller    0xFFB00000                256 KB
                                    registers

           USB1                     USB 2.0 OTG 1 controller    0xFFB40000                256 KB
                                    registers

           NANDREGS                 NAND flash controller       0xFFB80000                64 KB
                                    registers



Altera Corporation                                                              Introduction to the Hard Processor System

                                                                                                        Send Feedback
<!-- p.2-19 (pdf 59) -->
cv_5v4
2020.02.28                                                                    HPS Peripheral Region Address Map      2-19


               Slave Identifier               Description            Base Address                         Size

             FPGAMGRDATA              FPGA manager configura‐ 0xFFB90000                      4 KB
                                      tion data

             CAN0                     CAN 0 controller registers 0xFFC00000                   4 KB

             CAN1                     CAN 1 controller registers 0xFFC01000                   4 KB

             UART0                    UART 0                    0xFFC02000                    4 KB

             UART1                    UART 1                    0xFFC03000                    4 KB

             I2C0                     I2C controller 0          0xFFC04000                    4 KB

             I2C1                     I2C controller 1          0xFFC05000                    4 KB

             I2C2                     I2C controller 2          0xFFC06000                    4 KB

             I2C3                     I2C controller 3          0xFFC07000                    4 KB

             SPTIMER0                 SP Timer 0                0xFFC08000                    4 KB

             SPTIMER1                 SP Timer 1                0xFFC09000                    4 KB

             SDRREGS                  SDRAM controller          0xFFC20000                    128 KB
                                      subsystem registers

             OSC1TIMER0               OSC1 Timer 0              0xFFD00000                    4 KB

             OSC1TIMER1               OSC1 Timer 1              0xFFD01000                    4 KB

             L4WD0                    Watchdog Timer 0          0xFFD02000                    4 KB

             L4WD1                    Watchdog Timer 1          0xFFD03000                    4 KB

             CLKMGR                   Clock manager             0xFFD04000                    4 KB

             RSTMGR                   Reset manager             0xFFD05000                    4 KB

             SYSMGR                   System manager            0xFFD08000                    16 KB

             DMANONSECURE             DMA nonsecure registers   0xFFE00000                    4 KB

             DMASECURE                DMA secure registers      0xFFE01000                    4 KB

             SPIS0                    SPI slave 0               0xFFE02000                    4 KB

             SPIS1                    SPI slave 1               0xFFE03000                    4 KB


 Introduction to the Hard Processor System                                                                 Altera Corporation

         Send Feedback
<!-- p.2-20 (pdf 60) -->
                                                                                                                   cv_5v4
    2-20       HPS Peripheral Region Address Map                                                                2020.02.28

             Slave Identifier                Description            Base Address                      Size

           SPIM0                     SPI master 0              0xFFF00000                4 KB

           SPIM1                     SPI master 1              0xFFF01000                4 KB

           SCANMGR                   Scan manager registers    0xFFF02000                4 KB

           ROM                       Boot ROM                  0xFFFD0000                64 KB

           MPU                       MPU registers             0xFFFEC000                8 KB

           MPUL2                     MPU L2 cache controller   0xFFFEF000                4 KB
                                     registers

           OCRAM                     On-chip RAM               0xFFFF0000                64 KB


               Related Information
               Cyclone V Address Map and Register Definitions
               Web-based address map and register definitions




Altera Corporation                                                             Introduction to the Hard Processor System

                                                                                                       Send Feedback
