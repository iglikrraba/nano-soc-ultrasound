<!-- source: cv_5v4.pdf | pdf pages 668-741 | printed pages 10-1 to 10-74 | revision 5v4 (2020.02.28, Quartus Prime 20.1) -->
<!-- cite as: chapter file + printed page, never the PDF page -->

# 10. Cortex-A9 Microprocessor Unit Subsystem

<!-- no printed page (pdf 668) -->
        2020.02.28
                                                Cortex-A9 Microprocessor Unit Subsystem
                                                                                                                                                                         10
       cv_5v4                       Subscribe                 Send Feedback


                The hard processor system (HPS) in the Intel SoC device includes a stand-alone, full-featured Arm
                Cortex-A9 MPCore, single- or dual-core 32-bit application processor. The Cortex-A9 microprocessor unit
                (MPU) subsystem is composed of a Cortex-A9 MPCore, a level 2 (L2) cache, an Accelerator Coherency
                Port (ACP) ID mapper, and debugging modules.


    Features of the Cortex-A9 MPU Subsystem
                The Intel Cortex-A9 MPU subsystem provides the following features:
                • One or two Arm Cortex-A9 processors each with the following support modules:
                     • Arm NEON single instruction, multiple data (SIMD) coprocesoor
                     • Memory Management Unit (MMU)
                     • 32 KB instruction cache
                     • 32 KB data cache
                     • Private interval timer
                     • Private watchdog timer
                •    Interrupt controller
                •    Global timer
                •    Snoop control unit (SCU)
                •    Accelerator Coherency Port (ACP)
                •    Arm L2 cache controller
                •    TrustZone system security extensions
                •    Symmetric multiprocessing (SMP) and asymmetric multiprocessing (AMP) modes
                •    Debugging modules
                The Cortex-A9 MPU incorporates the following core and L2 cache versions:

    Table 10-1: Cortex-A9 MPU Module Versions

                                           Feature                                                                                  Version

          Cortex-A9 Core                                                                      r3p0

          L2-310 Level 2 Cache Controller                                                     r3p3




     Intel Corporation. All rights reserved. Intel, the Intel logo, Altera, Arria, Cyclone, Enpirion, MAX, Nios, Quartus and Stratix words and logos are trademarks of
     Intel Corporation or its subsidiaries in the U.S. and/or other countries. Intel warrants performance of its FPGA and semiconductor products to current                 ISO
     specifications in accordance with Intel's standard warranty, but reserves the right to make changes to any products and services at any time without notice.        9001:2015
     Intel assumes no responsibility or liability arising out of the application or use of any information, product, or service described herein except as expressly     Registered
     agreed to in writing by Intel. Intel customers are advised to obtain the latest version of device specifications before relying on any published information
     and before placing orders for products or services.
     *Other names and brands may be claimed as the property of others.

www.altera.com
101 Innovation Drive, San Jose, CA 95134
<!-- p.10-2 (pdf 669) -->
                                                                                                                                   cv_5v4
    10-2       Cortex-A9 MPU Subsystem Block Diagram and System Integration                                                     2020.02.28



      Cortex-A9 MPU Subsystem Block Diagram and System Integration
      Cortex-A9 MPU Subsystem with System Interconnect
               This block diagram shows a dual-core MPU subsystem in the context of the HPS, with the L2 cache. The
               L2 cache can access either the system interconnect or the SDRAM.
      Figure 10-1: Cortex-A9 MPU Subsystem with Interconnect Block Diagram


                             System                  MPU Subsystem
                          Interconnect                               Arm Cortex-A9 MPCore
                                                                                                 Interrupts
                                                                        CPU0        CPU1

                                                        ACP ID                                   Debug Infrastructure
                                                                      ACP         SCU
                                                        Mapper


                                                                            L2 Cache
                                                   M0
                                                                             M1




                                                                              SDRAM
                                                                             Controller
                                                                            Subsystem




Altera Corporation                                                                          Cortex-A9 Microprocessor Unit Subsystem

                                                                                                                        Send Feedback
<!-- p.10-3 (pdf 670) -->
cv_5v4
2020.02.28                                                                                          Cortex-A9 MPU Subsystem Internals           10-3

      Cortex-A9 MPU Subsystem Internals
      Figure 10-2: Cortex-A9 MPU Subsystem Block Diagram


                           Cortex-A9 MPU Subsystem
                              Arm Cortex-A9 MPCore
                                CPU0                                                    CPU1 (Dual-Core HPS Only)




                                            Arm Cortex-A9 Processor                                Arm Cortex-A9 Processor




                                               NEON Media SIMD                                         NEON Media SIMD
                                           Processing Engine with FPU                              Processing Engine with FPU

                                                     MMU                                                       MMU


                                          32 KB                  32 KB                           32 KB                   32 KB
                                       Instruction                Data                        Instruction                 Data
                                          Cache                  Cache                           Cache                   Cache


                                   CPU0 Private               CPU0 Private                 CPU1 Private               CPU1 Private
                                  Interval Timer             Watchdog Timer               Interval Timer             Watchdog Timer
                                                                  GIC (Generic Interrupt Controller)
                                                                           Global Timer
                               Accelerator Coherency Port                                Snoop Control Unit

                                  ACP ID Mapper                                              512 KB L2 Cache

                             Debugging Modules
                                                                      CoreSight Multicore Debug and Trace
                                                                              Cross Triggering
                                                                               Event Trace
                                              CPU0 Performance Monitor                               CPU1 Performance Monitor
                                                CPU0 Program Trace                                     CPU1 Program Trace




 Cortex-A9 Microprocessor Unit Subsystem                                                                                              Altera Corporation

         Send Feedback
<!-- p.10-4 (pdf 671) -->
                                                                                                                     cv_5v4
    10-4       Cortex-A9 MPCore                                                                                   2020.02.28



      Cortex-A9 MPCore
               The MPU subsystem includes a stand-alone, full-featured Arm Cortex-A9 MPCore single- or dual-core
               32-bit application processor. The processor, like other HPS masters, can access IP in the FPGA fabric
               through the HPS-to-FPGA bridges.

      Functional Description
               The Arm Cortex-A9 MPCore contains the following sub-modules:
               •     One or two Cortex-A9 Revision r3p0 processors operating in SMP or AMP mode
               •     Snoop control unit (SCU)
               •     Private interval timer for each processor core
               •     Private watchdog timer for each processor core
               •     Global timer
               •     Interrupt controller
               Each transaction originating from the Cortex-A9 MPU subsystem can be flagged as secure or non-secure.

               Related Information
               Cortex-A9 MPU Subsystem Register Implementation on page 10-71
               For more information regarding the Cortex MPU Subsystem Address Map, refer to the Cortex-A9 MPU
               Subsystem Register Implementation section.




Altera Corporation                                                                 Cortex-A9 Microprocessor Unit Subsystem

                                                                                                         Send Feedback
<!-- p.10-5 (pdf 672) -->
cv_5v4
2020.02.28                                                                                    Implementation Details      10-5

      Implementation Details

      Table 10-2: Cortex-A9 MPCore Processor Configuration
                   This table shows the parameter settings for the Cortex-A9 MPCore.
                                    Feature                                                   Options

               Cortex-A9 processors                                   1 or 2

               Instruction cache size per Cortex-A9 processor         32 KB

               Data cache size per Cortex-A9 processor                32 KB

               TLB size per Cortex-A9 processor                       128 entries

               Media Processing Engine with NEON technology           Included
               per Cortex-A9 processor(22)

               Preload Engine per Cortex-A9 processor                 Included

               Number of entries in the Preload Engine FIFO per       16
               Cortex-A9 processor

               Jazelle DBX extension per Cortex-A9 processor          Full

               Program Trace Macrocell (PTM) interface per            Included
               Cortex-A9 processor

               Support for parity error detection(23)                 Included

               Master ports                                           Two

               Accelerator Coherency Port                             Included


                   Related Information
                   Arm Infocenter
                   For more information regarding the Cortex-A9 MPCore features and functions.




        (22)
                Includes support for floating-point operations.
        (23)
                For a description of the parity error scheme and parity error signals, refer to the Cortex-A9 Technical
                Reference Manual, available on the Arm website (infocenter.arm.com).

 Cortex-A9 Microprocessor Unit Subsystem                                                                        Altera Corporation

          Send Feedback
<!-- p.10-6 (pdf 673) -->
                                                                                                                        cv_5v4
    10-6       Cortex-A9 Processor                                                                                   2020.02.28

      Cortex-A9 Processor
               Each Cortex-A9 processor includes the following hardware blocks:
               • Arm NEON single instruction, multiple data (SIMD) coprocessor with vector floating-point (VFP) v3
                 double-precision floating point unit for media and signal processing acceleration
                 • Single- and double-precision IEEE-754 floating point math support
                 • Integer and polynomial math support
               • Level 1 (L1) cache with parity checking
                 • 32 KB four-way set-associative instruction cache
                 • 32 KB four-way set-associative data cache
               • CoreSight Program Trace Macrocell (PTM) supporting instruction trace
               Each Cortex-A9 processor supports the following features:
               •     Dual-issue superscalar pipeline with advanced branch prediction
               •     Out-of-order (OoO) dispatch and speculative instruction execution
               •     2.5 million instructions per second (MIPS) per MHz, based on the Dhrystone 2.1 benchmark
               •     128-entry translation lookaside buffer (TLB)
               •     TrustZone security extensions
               •     Configurable data endianness
               •     Jazelle* DBX Extensions for byte-code dynamic compiler support
               •     The Cortex-A9 processor architecture supports the following instruction sets:
                     • The Armv7-A performance-optimized instruction set
                     • The memory-optimized Thumb*-2 mixed instruction set
                    • Improves energy efficiency
                    • 31% smaller memory footprint
                    • 38% faster than the original Thumb instruction set
                 • The Thumb instruction set—supported for legacy applications
               • Each processor core in the Intel HPS includes an MMU to support the memory management require‐
                 ments of common modern operating systems.
               The Cortex-A9 processors are designated CPU0 and CPU1.

               Related Information
               Arm Infocenter
               Detailed documentation of Arm Cortex-A9 series processors is available on the Arm Infocenter website.

      Reset
               When a cold or warm reset is issued in the MPU, CPU0 is released from reset automatically. If CPU1 is
               present, then its reset signals are left asserted when a cold or warm reset is issued. After CPU0 comes out
               of reset, it can deassert CPU1's reset signals by clearing the CPU1 bit in the MPU Module Reset
               (mpumodrst) register in the Reset Manager.

               Related Information
               Reset Manager on page 4-1




Altera Corporation                                                                    Cortex-A9 Microprocessor Unit Subsystem

                                                                                                            Send Feedback
<!-- p.10-7 (pdf 674) -->
cv_5v4
2020.02.28                                                                        Interactive Debugging Features      10-7

      Interactive Debugging Features
              Each Cortex-A9 processor has built-in debugging capabilities, including six hardware breakpoints (two
              with Context ID comparison capability) and four watchpoints. The interactive debugging features can be
              controlled by external JTAG tools or by processor-based monitor code.

              Related Information
              Arm Infocenter
              For more information about the interactive debugging system, refer to the Debug chapter of the Cortex-A9
              Technical Reference Manual, available on the Arm Infocenter website.

      L1 Caches
              Cache memory that is closely coupled with an associated processor is called level 1, or L1 cache. Each
              Cortex-A9 processor has two independent 32 KB L1 caches—one for instructions and one for data—
              allowing simultaneous instruction fetches and data access. Each L1 cache is four-way set associative, with
              32 bytes per line, and supports parity checking.
              Note: A parity error cannot be recovered and is indicated by one of the parity error interrupt signals. On a
                    parity error interrupt, you can reset the system or perform further actions depending on the
                    indication of the interrupt signals.

      Cache Latency
              Latency for cache hits and misses varies.
              The latency for an L1 cache hit is 1 clock. The latency for an L1 cache miss and L2 cache hit is 6 clocks best
              case. Latency in the L2 cache can vary depending on other operations in the L2. Parity and ECC settings
              have no effect on latency. A single-bit ECC error is corrected during the L2 read, but is not re-written to
              the L2 RAM.

      Preload Engine
              The preload engine (PLE) is a hardware block that enables the L2 cache to preload selected regions of
              memory.
              The PLE signals the L2 cache when a cache line is needed in the L2 cache, by making the processor data
              master port start fetching the data. The processor data master does not complete the fetch or return the
              data to the processor. However, the L2 cache can then proceed to load the cache line. The data is only
              loaded to the L2 cache, not to the L1 cache or processor registers.
              The preload functionality is under software control. The following PLE control parameters must be
              programmed:
              • Programmed parameters, including the following:
                  • Base address
                  • Length of stride
                  • Number of blocks
              •   A valid bit
              •   TrustZone memory protection for the cache memory, with an NS (non-secure) state bit
              •   A translation table base (TTB) address
              •   An Address Space Identifier (ASID) value



 Cortex-A9 Microprocessor Unit Subsystem                                                                    Altera Corporation

         Send Feedback
<!-- p.10-8 (pdf 675) -->
                                                                                                                           cv_5v4
    10-8       Floating Point Unit                                                                                      2020.02.28

               Related Information
               Arm Infocenter
               For more information about the PLE, refer to the Preload Engine chapter of the Cortex-A9 Technical
               Reference Manual, available on the Arm Infocenter website.

      Floating Point Unit
               Each Arm Cortex-A9 processor includes full support for IEEE-754 floating point operations.
               The floating-point unit (FPU) can execute half-, single-, and double-precision variants of the following
               operations:
               •      Add
               •      Subtract
               •      Multiply
               •      Divide
               •      Multiply and accumulate (MAC)
               •      Square root
               The FPU also converts between floating-point data formats and integers, including special operations to
               round towards zero required by high-level languages.

      NEON Multimedia Processing Engine
               The NEON multimedia processing engine (MPE) provides hardware acceleration for media and signal
               processing applications. Each CPU includes an Arm NEON MPE that supports SIMD processing.

      Single Instruction, Multiple Data (SIMD) Processing

                   Single Instruction                      Multiple Data




                                                                                                      Source Register

                                                                                                      Source Register




                                        Op            Op                   Op             Op



                                                                                                      Destination Register




Altera Corporation                                                                   Cortex-A9 Microprocessor Unit Subsystem

                                                                                                             Send Feedback
<!-- p.10-9 (pdf 676) -->
cv_5v4
2020.02.28                                                                             Features of the NEON MPE       10-9

      Features of the NEON MPE
                The NEON processing engine accelerates multimedia and signal processing algorithms such as video
                encoding and decoding, 2-D and 3-D graphics, audio and speech processing, image processing, telephony,
                and sound synthesis.
                The Cortex-A9 NEON MPE performs the following types of operations:
                •    SIMD and scalar single-precision floating-point computations
                •    Scalar double-precision floating-point computation
                •    SIMD and scalar half-precision floating-point conversion
                •    8-, 16-, 32-, and 64-bit signed and unsigned integer SIMD computation
                •    8-bit or 16-bit polynomial computation for single-bit coefficients
                The following operations are available:
                •    Addition and subtraction
                •    Multiplication with optional accumulation (MAC)
                •    Maximum- or minimum-value driven lane selection operations
                •    Inverse square root approximation
                •    Comprehensive data-structure load instructions, including register-bank-resident table lookup

                Related Information
                Arm Infocenter
                For more information about the Cortex-A9 NEON MPE, refer to the Cortex-A9 NEON Media Processing
                Engine Technical Reference Manual, which you can download from the Arm Infocenter website.

      Memory Management Unit
                The MMU is used in conjunction with the L1 and L2 caches to translate virtual addresses used by software
                to physical addresses used by hardware. Each processor has a private MMU.

      TLBs Supported By the MMU


                    TLB Type                 Memory Type                Number of Entries             Associativity

             Micro TLB                Instruction                 32                           Fully associative

             Micro TLB                Data                        32                           Fully associative

             Main TLB                 Instruction and Data        128                          Two-way associative


      TLB Features
                The main TLB has the following features:
                • Lockable entries using the lock-by-entry model
                • Supports hardware page table walks to perform look-ups in the L1 data cache




 Cortex-A9 Microprocessor Unit Subsystem                                                                   Altera Corporation

         Send Feedback
<!-- p.10-10 (pdf 677) -->
                                                                                                                        cv_5v4
    10-10      The Boot Region                                                                                       2020.02.28

               The MPU address map is divided into the following regions:
               •     The boot region
               •     The SDRAM region
               •     The FPGA slaves region
               •     The HPS peripherals region
               Note: The SMP bit in the ACTLR register must be set before enabling the MMU.

               Related Information
               Arm Infocenter
               For more information about the MMU, refer to the Memory Management Unit chapter of the Cortex-A9
               Technical Reference Manual, available on the Arm Infocenter website.

      The Boot Region
               The boot region is 1 MB in size, based at address 0. After power-on, or after reset of the system intercon‐
               nect, the boot region is occupied by the boot ROM, allowing the Cortex-A9 MPCore to boot. Although
               the boot region size is 1 MB, accesses beyond 64 KB are illegal because the boot ROM is only 64 KB.
               The 1 MB boot region can be subsequently remapped to the bottom 1 MB of SDRAM region by adjusting
               the L2 cache address filter.
               Note: Alternatively, the boot region can be mapped to the 64 KB on-chip RAM.

               Related Information
               • Address Remapping on page 8-11
                 For more information about address remapping
               • System Interconnect on page 8-1




Altera Corporation                                                                    Cortex-A9 Microprocessor Unit Subsystem

                                                                                                            Send Feedback
<!-- p.10-11 (pdf 678) -->
cv_5v4
2020.02.28                                                                                            Boot ROM Mapping             10-11

              Boot ROM Mapping

             Addresses Are Not To Scale
                          0xFFFF FFFF
                                                   HPS Peripherals (64 MB)
                           0xFC00 0000

                                                       HPS-to-FPGA
                                                  (FPGA-Based Peripherals)

                   0xC000 0000 (3 GB)                                                       L2 Cache Filtering




                    0x8000 0000 (2 GB)
                                                           SDRAM
                                                                                              Mapping Options
                                                                                                            On-Chip RAM (64 KB)
                    0x4000 0000 (1 GB)
                                                                                                             Boot ROM (64 KB)


                                                                                                               SDRAM (1 MB)
                    0x0010 0000 (1 MB)                                                                      (Mapping Provided by
                                                         Boot Region                                         L2 Cache Filtering)
                                        0


      The SDRAM Region
                   The SDRAM region starts at address 0x100000 (1 MB). The top of the region is determined by the L2
                   cache filter.
                   The L2 cache contains a filtering mechanism that routes accesses to the SDRAM and system interconnect.
                   The filter defines a filter range with start and end addresses. Any access within this filter range is routed to
                   the SDRAM subsystem. Accesses outside of this filter range are routed to the system interconnect.
                   The start and end addresses are specified in the following register fields:
                   • reg12_addr_filtering_start.address_filtering_start
                   • reg12_address_filtering_end.address_filtering_end
                   To remap the lower 1MB of SDRAM into the boot region, set the filter start address to 0x0 to ensure
                   accesses between 0x0 and 0xFFFFF are routed to the SDRAM. Independently, you can set the filter end
                   address in 1 MB increments above 0xC0000000 to extend the upper bounds of the SDRAM region.
                   However, you achieve this extended range at the expense of the FPGA peripheral address span. Depending
                   on the address filter settings in the L2 cache, the top of the SDRAM region can range from 0xBFFFFFFF to
                   0xFBFFFFFF.




 Cortex-A9 Microprocessor Unit Subsystem                                                                                Altera Corporation

         Send Feedback
<!-- p.10-12 (pdf 679) -->
                                                                                                                         cv_5v4
    10-12      The FPGA Slaves Region                                                                                 2020.02.28

               Related Information
               L2 Cache on page 10-62

      The FPGA Slaves Region
               The Cortex-A9 MPU subsystem supports the variable-sized FPGA slaves region to communicate with
               FPGA-based peripherals. This region can start as low as 0xC0000000, depending on the L2 cache filter
               settings. The top of the FPGA slaves region is located at 0xFBFFFFFF. As a result, the size of the FPGA
               slaves region can range from 0 to 0x3C000000 bytes.

      The HPS Peripherals Region
               The HPS peripherals region is the top 64 MB in the address space, starting at 0xFC000000 and extending
               to 0xFFFFFFFF. The HPS peripherals region is always allocated to the HPS dedicated peripherals for the
               Cortex-A9 MPU subsystem.

      Performance Monitoring Unit
               Each Cortex-A9 processor has a Performance Monitoring Unit (PMU). The PMU supports 58 events to
               gather statistics on the operation of the processor and memory system. Six counters in the PMU
               accumulate the events in real time. The PMU counters are accessible either from the processor itself, using
               the Coprocessor 14 (CP14) interface, or from an external debugger. The events are also supplied to the
               PTM and can be used for trigger or trace.

               Related Information
               Arm Infocenter
               For more information about the PMU, refer to the Performance Monitoring Unit chapter of the Cortex-A9
               Technical Reference Manual, available on the Arm Infocenter website.

      Arm Cortex-A9 MPCore Timers
               There is one interval timer and one watchdog timer for each processor.

      Functional Description
               Each timer is private, meaning that only its associated processor can access it. If the watchdog timer is not
               needed, it can be configured as a second interval timer.
               Each private interval and watchdog timer has the following features:
               • A 32-bit counter that optionally generates an interrupt when it reaches zero
               • Configurable starting values for the counter
               • An eight-bit prescaler value to qualify the clock period

      Implementation Details
               The timers are configurable to either single-shot or auto-reload mode. The timer blocks are clocked by
               mpu_periph_clk running at ¼ the rate of the mpu_clk.




Altera Corporation                                                                    Cortex-A9 Microprocessor Unit Subsystem

                                                                                                             Send Feedback
<!-- p.10-13 (pdf 680) -->
cv_5v4
2020.02.28                                                                             Generic Interrupt Controller    10-13

                  Related Information
                  Arm Infocenter
                  For more information about private timers, refer to “About the private timer and watchdog blocks” in the
                  Global timer, Private timers, and Watchdog registers chapter of the Cortex-A9 MPCore Technical Reference
                  Manual, available on the Arm Infocenter website.

      Generic Interrupt Controller
      Functional Description
                  The PL390 Generic Interrupt Controller (GIC) supports up to 180 interrupt sources, including dedicated
                  peripherals and IP implemented in the FPGA fabric. In a dual-core system, the GIC is shared by both
                  Cortex-A9 processors. Each processor also has 16 banked software-generated interrupts and 16 banked
                  private peripheral interrupts, which occupy GIC interrupt numbers 0 to 31.

      Implementation Details
                  The configuration and control for the GIC is memory-mapped and accessed through the SCU. The GIC
                  are clocked by mpu_periph_clk, running at ¼ the rate of mpu_clk.
                  Related Information
                  • GIC Interrupt Map for the Cyclone V SoC HPS on page 10-13
                  • Arm Infocenter
                    For more information about the PL390 GIC, refer to the Interrupt Controller chapter of the Cortex-A9
                    MPCore Technical Reference Manual, available on the Arm Infocenter website.

             GIC Interrupt Map for the Cyclone V SoC HPS
                  Note: To ensure that you are using the correct GIC interrupt number, your code should refer to the
                        symbolic interrupt name, as shown in the Interrupt Name column. Symbolic interrupt names are
                        defined in a header file distributed with the source installation for your operating system

      Table 10-3: GIC Interrupt Map

           GIC         Source Block            Interrupt Name                  Combined Interrupts               Triggering
        Interrupt
         Number

             32       CortexA9_0        cpu0_parityfail                 This interrupt combines the          Edge
                                                                        interrupts named: cpu0_
                                                                        parityfail_*.

             33       CortexA9_0        cpu0_parityfail_BTAC            —                                    Edge

             34       CortexA9_0        cpu0_parityfail_GHB             —                                    Edge

             35       CortexA9_0        cpu0_parityfail_I_Tag           —                                    Edge

             36       CortexA9_0        cpu0_parityfail_I_Data          —                                    Edge



 Cortex-A9 Microprocessor Unit Subsystem                                                                      Altera Corporation

         Send Feedback
<!-- p.10-14 (pdf 681) -->
                                                                                                                 cv_5v4
    10-14        GIC Interrupt Map for the Cyclone V SoC HPS                                                  2020.02.28

          GIC         Source Block               Interrupt Name         Combined Interrupts            Triggering
       Interrupt
        Number

            37       CortexA9_0        cpu0_parityfail_TLB        —                                 Edge

            38       CortexA9_0        cpu0_parityfail_D_Outer    —                                 Edge

            39       CortexA9_0        cpu0_parityfail_D_Tag      —                                 Edge

            40       CortexA9_0        cpu0_parityfail_D_Data     —                                 Edge

            41       CortexA9_0        cpu0_deflags0              —                                 Level

            42       CortexA9_0        cpu0_deflags1              —                                 Level

            43       CortexA9_0        cpu0_deflags2              —                                 Level

            44       CortexA9_0        cpu0_deflags3              —                                 Level

            45       CortexA9_0        cpu0_deflags4              —                                 Level

            46       CortexA9_0        cpu0_deflags5              —                                 Level

            47       CortexA9_0        cpu0_deflags6              —                                 Level

            48       CortexA9_1        cpu1_parityfail            This interrupt combines the       Edge
                                                                  interrupts named: cpu0_
                                                                  parityfail_*.

            49       CortexA9_1        cpu1_parityfail_BTAC       —                                 Edge

            50       CortexA9_1        cpu1_parityfail_GHB        —                                 Edge

            51       CortexA9_1        cpu1_parityfail_I_Tag      —                                 Edge

            52       CortexA9_1        cpu1_parityfail_I_Data     —                                 Edge

            53       CortexA9_1        cpu1_parityfail_TLB        —                                 Edge

            54       CortexA9_1        cpu1_parityfail_D_Outer    —                                 Edge

            55       CortexA9_1        cpu1_parityfail_D_Tag      —                                 Edge

            56       CortexA9_1        cpu1_parityfail_D_Data     —                                 Edge

            57       CortexA9_1        cpu1_deflags0              —                                 Level



Altera Corporation                                                             Cortex-A9 Microprocessor Unit Subsystem

                                                                                                     Send Feedback
<!-- p.10-15 (pdf 682) -->
cv_5v4
2020.02.28                                                  GIC Interrupt Map for the Cyclone V SoC HPS      10-15


           GIC      Source Block           Interrupt Name         Combined Interrupts                Triggering
        Interrupt
         Number

             58     CortexA9_1     cpu1_deflags1            —                                     Level

             59     CortexA9_1     cpu1_deflags2            —                                     Level

             60     CortexA9_1     cpu1_deflags3            —                                     Level

             61     CortexA9_1     cpu1_deflags4            —                                     Level

             62     CortexA9_1     cpu1_deflags5            —                                     Level

             63     CortexA9_1     cpu1_deflags6            —                                     Level

             64     SCU            scu_parityfail0          —                                     Edge

             65     SCU            scu_parityfail1          —                                     Edge

             66     SCU            scu_ev_abort             —                                     Edge

             67     L2-Cache       l2_ecc_byte_wr_IRQ       —                                     Edge

             68     L2-Cache       l2_ecc_corrected_IRQ     —                                     Edge

             69     L2-Cache       l2_ecc_uncorrected_IRQ   —                                     Edge

             70     L2-Cache       l2_combined_IRQ          This interrupt combines:              Level
                                                            DECERRINTR, ECNTRINTR,
                                                            ERRRDINTR, ERRRTINTR,
                                                            ERRWDINTR, ERRWTINTR,
                                                            PARRDINTR, PARRTINTR, and
                                                            SLVERRINTR.

             71     DDR            ddr_ecc_error_IRQ        —                                     Level

             72     FPGA           FPGA_IRQ0                —                                     Level or
                                                                                                  Edge

             73     FPGA           FPGA_IRQ1                —                                     Level or
                                                                                                  Edge

             74     FPGA           FPGA_IRQ2                —                                     Level or
                                                                                                  Edge




 Cortex-A9 Microprocessor Unit Subsystem                                                           Altera Corporation

         Send Feedback
<!-- p.10-16 (pdf 683) -->
                                                                                                                cv_5v4
    10-16        GIC Interrupt Map for the Cyclone V SoC HPS                                                 2020.02.28

          GIC         Source Block               Interrupt Name       Combined Interrupts            Triggering
       Interrupt
        Number

            75       FPGA              FPGA_IRQ3                  —                               Level or
                                                                                                  Edge

            76       FPGA              FPGA_IRQ4                  —                               Level or
                                                                                                  Edge

            77       FPGA              FPGA_IRQ5                  —                               Level or
                                                                                                  Edge

            78       FPGA              FPGA_IRQ6                  —                               Level or
                                                                                                  Edge

            79       FPGA              FPGA_IRQ7                  —                               Level or
                                                                                                  Edge

            80       FPGA              FPGA_IRQ8                  —                               Level or
                                                                                                  Edge

            81       FPGA              FPGA_IRQ9                  —                               Level or
                                                                                                  Edge

            82       FPGA              FPGA_IRQ10                 —                               Level or
                                                                                                  Edge

            83       FPGA              FPGA_IRQ11                 —                               Level or
                                                                                                  Edge

            84       FPGA              FPGA_IRQ12                 —                               Level or
                                                                                                  Edge

            85       FPGA              FPGA_IRQ13                 —                               Level or
                                                                                                  Edge

            86       FPGA              FPGA_IRQ14                 —                               Level or
                                                                                                  Edge

            87       FPGA              FPGA_IRQ15                 —                               Level or
                                                                                                  Edge

            88       FPGA              FPGA_IRQ16                 —                               Level or
                                                                                                  Edge




Altera Corporation                                                           Cortex-A9 Microprocessor Unit Subsystem

                                                                                                   Send Feedback
<!-- p.10-17 (pdf 684) -->
cv_5v4
2020.02.28                                                  GIC Interrupt Map for the Cyclone V SoC HPS      10-17


           GIC      Source Block           Interrupt Name         Combined Interrupts                Triggering
        Interrupt
         Number

             89     FPGA           FPGA_IRQ17               —                                     Level or
                                                                                                  Edge

             90     FPGA           FPGA_IRQ18               —                                     Level or
                                                                                                  Edge

             91     FPGA           FPGA_IRQ19               —                                     Level or
                                                                                                  Edge

             92     FPGA           FPGA_IRQ20               —                                     Level or
                                                                                                  Edge

             93     FPGA           FPGA_IRQ21               —                                     Level or
                                                                                                  Edge

             94     FPGA           FPGA_IRQ22               —                                     Level or
                                                                                                  Edge

             95     FPGA           FPGA_IRQ23               —                                     Level or
                                                                                                  Edge

             96     FPGA           FPGA_IRQ24               —                                     Level or
                                                                                                  Edge

             97     FPGA           FPGA_IRQ25               —                                     Level or
                                                                                                  Edge

             98     FPGA           FPGA_IRQ26               —                                     Level or
                                                                                                  Edge

             99     FPGA           FPGA_IRQ27               —                                     Level or
                                                                                                  Edge

             100    FPGA           FPGA_IRQ28               —                                     Level or
                                                                                                  Edge

             101    FPGA           FPGA_IRQ29               —                                     Level or
                                                                                                  Edge

             102    FPGA           FPGA_IRQ30               —                                     Level or
                                                                                                  Edge




 Cortex-A9 Microprocessor Unit Subsystem                                                           Altera Corporation

         Send Feedback
<!-- p.10-18 (pdf 685) -->
                                                                                                                 cv_5v4
    10-18         GIC Interrupt Map for the Cyclone V SoC HPS                                                 2020.02.28

          GIC          Source Block               Interrupt Name       Combined Interrupts            Triggering
       Interrupt
        Number

            103       FPGA              FPGA_IRQ31                 —                               Level or
                                                                                                   Edge

            104       FPGA              FPGA_IRQ32                 —                               Level or
                                                                                                   Edge

            105       FPGA              FPGA_IRQ33                 —                               Level or
                                                                                                   Edge

            106       FPGA              FPGA_IRQ34                 —                               Level or
                                                                                                   Edge

            107       FPGA              FPGA_IRQ35                 —                               Level or
                                                                                                   Edge

            108       FPGA              FPGA_IRQ36                 —                               Level or
                                                                                                   Edge

            109       FPGA              FPGA_IRQ37                 —                               Level or
                                                                                                   Edge

            110       FPGA              FPGA_IRQ38                 —                               Level or
                                                                                                   Edge

            111       FPGA              FPGA_IRQ39                 —                               Level or
                                                                                                   Edge

            112       FPGA              FPGA_IRQ40                 —                               Level or
                                                                                                   Edge

            113       FPGA              FPGA_IRQ41                 —                               Level or
                                                                                                   Edge

            114       FPGA              FPGA_IRQ42                 —                               Level or
                                                                                                   Edge

            115       FPGA              FPGA_IRQ43                 —                               Level or
                                                                                                   Edge

            116       FPGA              FPGA_IRQ44                 —                               Level or
                                                                                                   Edge




Altera Corporation                                                            Cortex-A9 Microprocessor Unit Subsystem

                                                                                                    Send Feedback
<!-- p.10-19 (pdf 686) -->
cv_5v4
2020.02.28                                                  GIC Interrupt Map for the Cyclone V SoC HPS      10-19


           GIC      Source Block           Interrupt Name         Combined Interrupts                Triggering
        Interrupt
         Number

             117    FPGA           FPGA_IRQ45               —                                     Level or
                                                                                                  Edge

             118    FPGA           FPGA_IRQ46               —                                     Level or
                                                                                                  Edge

             119    FPGA           FPGA_IRQ47               —                                     Level or
                                                                                                  Edge

             120    FPGA           FPGA_IRQ48               —                                     Level or
                                                                                                  Edge

             121    FPGA           FPGA_IRQ49               —                                     Level or
                                                                                                  Edge

             122    FPGA           FPGA_IRQ50               —                                     Level or
                                                                                                  Edge

             123    FPGA           FPGA_IRQ51               —                                     Level or
                                                                                                  Edge

             124    FPGA           FPGA_IRQ52               —                                     Level or
                                                                                                  Edge

             125    FPGA           FPGA_IRQ53               —                                     Level or
                                                                                                  Edge

             126    FPGA           FPGA_IRQ54               —                                     Level or
                                                                                                  Edge

             127    FPGA           FPGA_IRQ55               —                                     Level or
                                                                                                  Edge

             128    FPGA           FPGA_IRQ56               —                                     Level or
                                                                                                  Edge

             129    FPGA           FPGA_IRQ57               —                                     Level or
                                                                                                  Edge

             130    FPGA           FPGA_IRQ58               —                                     Level or
                                                                                                  Edge




 Cortex-A9 Microprocessor Unit Subsystem                                                           Altera Corporation

         Send Feedback
<!-- p.10-20 (pdf 687) -->
                                                                                                                     cv_5v4
    10-20         GIC Interrupt Map for the Cyclone V SoC HPS                                                     2020.02.28

          GIC          Source Block               Interrupt Name           Combined Interrupts            Triggering
       Interrupt
        Number

            131       FPGA              FPGA_IRQ59                   —                                 Level or
                                                                                                       Edge

            132       FPGA              FPGA_IRQ60                   —                                 Level or
                                                                                                       Edge

            133       FPGA              FPGA_IRQ61                   —                                 Level or
                                                                                                       Edge

            134       FPGA              FPGA_IRQ62                   —                                 Level or
                                                                                                       Edge

            135       FPGA              FPGA_IRQ63                   —                                 Level or
                                                                                                       Edge

            136       DMA               dma_IRQ0                     —                                 Level

            137       DMA               dma_IRQ1                     —                                 Level

            138       DMA               dma_IRQ2                     —                                 Level

            139       DMA               dma_IRQ3                     —                                 Level

            140       DMA               dma_IRQ4                     —                                 Level

            141       DMA               dma_IRQ5                     —                                 Level

            142       DMA               dma_IRQ6                     —                                 Level

            143       DMA               dma_IRQ7                     —                                 Level

            144       DMA               dma_irq_abort                —                                 Level

            145       DMA               dma_ecc_corrected_IRQ        —                                 Level

            146       DMA               dma_ecc_uncorrected_IRQ      —                                 Level

            147       EMAC0             emac0_IRQ                    This interrupt combines: sbd_     Level
                                                                     intr_o and lpi_intr_o.

            148       EMAC0             emac0_tx_ecc_corrected_IRQ   —                                 Level

            149       EMAC0             emac0_tx_ecc_uncorrected_    —                                 Level
                                        IRQ



Altera Corporation                                                                Cortex-A9 Microprocessor Unit Subsystem

                                                                                                        Send Feedback
<!-- p.10-21 (pdf 688) -->
cv_5v4
2020.02.28                                                      GIC Interrupt Map for the Cyclone V SoC HPS     10-21


           GIC      Source Block           Interrupt Name             Combined Interrupts                Triggering
        Interrupt
         Number

             150    EMAC0          emac0_rx_ecc_corrected_IRQ   —                                     Level

             151    EMAC0          emac0_rx_ecc_uncorrected_    —                                     Level
                                   IRQ

             152    EMAC1          emac1_IRQ                    This interrupt combines: sbd_         Level
                                                                intr_o and lpi_intr_o.

             153    EMAC1          emac1_tx_ecc_corrected_IRQ   —                                     Level

             154    EMAC1          emac1_tx_ecc_uncorrected_    —                                     Level
                                   IRQ

             155    EMAC1          emac1_rx_ecc_corrected_IRQ   —                                     Level

             156    EMAC1          emac1_rx_ecc_uncorrected_    —                                     Level
                                   IRQ

             157    USB0           usb0_IRQ                     —                                     Level

             158    USB0           usb0_ecc_corrected_IRQ       —                                     Level

             159    USB0           usb0_ecc_uncorrected_IRQ     —                                     Level

             160    USB1           usb1_IRQ                     —                                     Level

             161    USB1           usb1_ecc_corrected_IRQ       —                                     Level

             162    USB1           usb1_ecc_uncorrected_IRQ     —                                     Level

             163    CAN0           can0_sts_IRQ                 —                                     Level

             164    CAN0           can0_mo_IRQ                  —                                     Level

             165    CAN0           can0_ecc_corrected_IRQ       —                                     Level

             166    CAN0           can0_ecc_uncorrected_IRQ     —                                     Level

             167    CAN1           can1_sts_IRQ                 —                                     Level

             168    CAN1           can1_mo_IRQ                  —                                     Level

             169    CAN1           can1_ecc_corrected_IRQ       —                                     Level

             170    CAN1           can1_ecc_uncorrected_IRQ     —                                     Level


 Cortex-A9 Microprocessor Unit Subsystem                                                               Altera Corporation

         Send Feedback
<!-- p.10-22 (pdf 689) -->
                                                                                                                    cv_5v4
    10-22         GIC Interrupt Map for the Cyclone V SoC HPS                                                    2020.02.28

          GIC          Source Block               Interrupt Name          Combined Interrupts             Triggering
       Interrupt
        Number

            171       SDMMC             sdmmc_IRQ                    —                                 Level

            172       SDMMC             sdmmc_porta_ecc_corrected_   —                                 Level
                                        IRQ

            173       SDMMC             sdmmc_porta_ecc_             —                                 Level
                                        uncorrected_IRQ

            174       SDMMC             sdmmc_portb_ecc_corrected_   —                                 Level
                                        IRQ

            175       SDMMC             sdmmc_portb_ecc_             —                                 Level
                                        uncorrected_IRQ

            176       NAND              nand_IRQ                     —                                 Level

            177       NAND              nandr_ecc_corrected_IRQ      —                                 Level

            178       NAND              nandr_ecc_uncorrected_IRQ    —                                 Level

            179       NAND              nandw_ecc_corrected_IRQ      —                                 Level

            180       NAND              nandw_ecc_uncorrected_IRQ    —                                 Level

            181       NAND              nande_ecc_corrected_IRQ      —                                 Level

            182       NAND              nande_ecc_uncorrected_IRQ    —                                 Level

            183       QSPI              qspi_IRQ                     —                                 Level

            184       QSPI              qspi_ecc_corrected_IRQ       —                                 Level

            185       QSPI              qspi_ecc_uncorrected_IRQ     —                                 Level

            186       SPI0              spi0_IRQ                     This interrupt combines: ssi_     Level
                                                                     txe_intr, ssi_txo_intr, ssi_
                                                                     rxf_intr, ssi_rxo_intr, ssi_
                                                                     rxu_intr, and ssi_mst_intr.

            187       SPI1              spi1_IRQ                     This interrupt combines: ssi_     Level
                                                                     txe_intr, ssi_txo_intr, ssi_
                                                                     rxf_intr, ssi_rxo_intr, ssi_
                                                                     rxu_intr, and ssi_mst_intr.




Altera Corporation                                                                Cortex-A9 Microprocessor Unit Subsystem

                                                                                                        Send Feedback
<!-- p.10-23 (pdf 690) -->
cv_5v4
2020.02.28                                                  GIC Interrupt Map for the Cyclone V SoC HPS     10-23


           GIC      Source Block           Interrupt Name         Combined Interrupts                Triggering
        Interrupt
         Number

             188    SPI2           spi2_IRQ                 This interrupt combines: ssi_         Level
                                                            txe_intr, ssi_txo_intr, ssi_
                                                            rxf_intr, ssi_rxo_intr, ssi_
                                                            rxu_intr, and ssi_mst_intr.

             189    SPI3           spi3_IRQ                 This interrupt combines: ssi_         Level
                                                            txe_intr, ssi_txo_intr, ssi_
                                                            rxf_intr, ssi_rxo_intr, ssi_
                                                            rxu_intr, and ssi_mst_intr.

             190    I2C0           i2c0_IRQ                 This interrupt combines: ic_rx_ Level
                                                            under_intr, ic_rx_full_intr,
                                                            ic_tx_over_intr, ic_tx_
                                                            empty_intr, ic_rd_req_intr,
                                                            ic_tx_abrt_intr, ic_rx_done_
                                                            intr, ic_activity_intr, ic_
                                                            stop_det_intr, ic_start_det_
                                                            intr, and ic_gen_call_intr.

             191    I2C1           i2c1_IRQ                 This interrupt combines: ic_rx_ Level
                                                            under_intr, ic_rx_full_intr,
                                                            ic_tx_over_intr, ic_tx_
                                                            empty_intr, ic_rd_req_intr,
                                                            ic_tx_abrt_intr, ic_rx_done_
                                                            intr, ic_activity_intr, ic_
                                                            stop_det_intr, ic_start_det_
                                                            intr, and ic_gen_call_intr.

             192    I2C2           i2c2_IRQ                 This interrupt combines: ic_rx_ Level
                                                            under_intr, ic_rx_full_intr,
                                                            ic_tx_over_intr, ic_tx_
                                                            empty_intr, ic_rd_req_intr,
                                                            ic_tx_abrt_intr, ic_rx_done_
                                                            intr, ic_activity_intr, ic_
                                                            stop_det_intr, ic_start_det_
                                                            intr, and ic_gen_call_intr.




 Cortex-A9 Microprocessor Unit Subsystem                                                           Altera Corporation

         Send Feedback
<!-- p.10-24 (pdf 691) -->
                                                                                                                  cv_5v4
    10-24         GIC Interrupt Map for the Cyclone V SoC HPS                                                  2020.02.28

          GIC          Source Block               Interrupt Name         Combined Interrupts            Triggering
       Interrupt
        Number

            193       I2C3              i2c3_IRQ                   This interrupt combines: ic_rx_   Level
                                                                   under_intr, ic_rx_full_intr,
                                                                   ic_tx_over_intr, ic_tx_
                                                                   empty_intr, ic_rd_req_intr,
                                                                   ic_tx_abrt_intr, ic_rx_done_
                                                                   intr, ic_activity_intr, ic_
                                                                   stop_det_intr, ic_start_det_
                                                                   intr, and ic_gen_call_intr.

            194       UART0             uart0_IRQ                  —                                 Level

            195       UART1             uart1_IRQ                  —                                 Level

            196       GPIO0             gpio0_IRQ                  —                                 Level

            197       GPIO1             gpio1_IRQ                  —                                 Level

            198       GPIO2             gpio2_IRQ                  —                                 Level

            199       Timer0            timer_l4sp_0_IRQ           This interrupt combines:          Level
                                                                   TIMINT1 and TIMINT2.

            200       Timer1            timer_l4sp_1_IRQ           This interrupt combines:          Level
                                                                   TIMINT1 and TIMINT2.

            201       Timer2            timer_osc1_0_IRQ           This interrupt combines:          Level
                                                                   TIMINT1 and TIMINT2.

            202       Timer3            timer_osc1_1_IRQ           This interrupt combines:          Level
                                                                   TIMINT1 and TIMINT2.

            203       Watchdog0         wdog0_IRQ                  —                                 Level

            204       Watchdog1         wdog1_IRQ                  —                                 Level

            205       Clock             clkmgr_IRQ                 —                                 Level
                      manager

            206       Clock             mpuwakeup_IRQ              —                                 Level
                      manager




Altera Corporation                                                              Cortex-A9 Microprocessor Unit Subsystem

                                                                                                      Send Feedback
<!-- p.10-25 (pdf 692) -->
cv_5v4
2020.02.28                                                                                              Global Timer      10-25


           GIC          Source Block             Interrupt Name                   Combined Interrupts              Triggering
        Interrupt
         Number

             207       FPGA              fpga_man_IRQ                       This interrupt combines: fpga_ Level
                       manager                                              man_irq[7] through fpga_man_
                                                                            irq[0].

             208       CoreSight         nCTIIRQ[0]                         —                                   Level

             209       CoreSight         nCTIIRQ[1]                         —                                   Level

             210       On-chip RAM ram_ecc_corrected_IRQ                    —                                   Level

             211       On-chip RAM ram_ecc_uncorrected_IRQ                  —                                   Level


                   Related Information
                   Implementation Details on page 10-13

      Global Timer
                   The MPU features a global 64-bit, auto-incrementing timer, which is primarily used by the operating
                   system.

      Functional Description
                   The global timer is accessible by the processors using memory-mapped access through the SCU. The
                   global timer has the following features:
                   • 64-bit incrementing counter with an auto-incrementing feature. It continues incrementing after
                     sending interrupts.
                   • Memory-mapped in the private memory region.
                   • Accessed at reset in Secure State only. It can only be set once, but secure code can read it at any time.
                   • Accessible to both Cortex-A9 processors in the MPCore.
                   • Clocked by mpu_periph_clk, running at ¼ the rate of mpu_clk.

      Implementation Details
                   Each Cortex-A9 processor has a private 64-bit comparator that generates a private interrupt when the
                   counter reaches the specified value. Each Cortex-A9 processor uses the banked ID, ID27, for this
                   interrupt. ID27 is sent to the GIC as a Private Peripheral Interrupt (PPI).
                   The global timer is clocked by mpu_periph_clk, running at ¼ the rate of mpu_clk.
                   Related Information
                   Arm Infocenter
                   For more information about the global timer, refer to “About the Global Timer” in the Global timer, Private
                   timers, and Watchdog registers chapter of the Cortex-A9 MPCore Technical Reference Manual, available on
                   the Arm Infocenter website.


 Cortex-A9 Microprocessor Unit Subsystem                                                                        Altera Corporation

         Send Feedback
<!-- p.10-26 (pdf 693) -->
                                                                                                                                        cv_5v4
    10-26      Snoop Control Unit                                                                                                    2020.02.28

      Snoop Control Unit
               The SCU manages data traffic for the Cortex-A9 processors and the memory system, including the L2
               cache. In a multi-master system, the processors and other masters can operate on shared data. The SCU
               ensures that each processor operates on the most up-to-date copy of data, maintaining cache coherency.

      Functional Description
               The SCU is used to connect the Cortex-A9 processors and the ACP to the L2 cache controller. The SCU
               performs the following functions:
               • When the processors are set to SMP mode, the SCU maintains data cache coherency between the
                 processors.
                 Note: The SCU does not maintain coherency of the instruction caches.
               • Initiates L2 cache memory accesses
               • Arbitrates between processors requesting L2 access
               • Manages ACP access with cache coherency capabilities.

               Related Information
               Arm Infocenter
               For more information about the SCU, refer to the Snoop Control Unit chapter of the Cortex-A9 MPCore
               Technical Reference Manual, available on the Arm Infocenter website.

            Coherent Memory, Snoop Control Unit, and Accelerator Coherency Port
      Figure 10-3: Data Flow Between L1 Caches and SCU

               This diagram illustrates the flow of data among the L1 data caches and the SCU.


                                                                                   Arm Cortex-A9                      Arm Cortex-A9
                                                                                  32-Bit Dual-Issue                  32-Bit Dual-Issue
                                                                                    Superscalar                        Superscalar
                                                                                  RISC Processor                     RISC Processor
                                                                                L1 Data        32 KB              L1 Data        32 KB
                                                                                 Cache       Instruction           Cache       Instruction
                                    FPGA Fabric                                                Cache                             Cache


                                                                                          Snoop Control Unit (SCU)
                                                  ID Mapper




                   HPS             System                     Accelerator
                 Mastering      Interconnect                  Coherency
                Peripherals                                   Port (ACP)                       Level 2 (L2) Unified Cache
                                                  ACP




                                                                            Unidirectional                  Bidirectional         Coherent
                                                                            Coherency                       Coherency             Memory


               Related Information
               Accelerator Coherency Port on page 10-27


Altera Corporation                                                                            Cortex-A9 Microprocessor Unit Subsystem

                                                                                                                            Send Feedback
<!-- p.10-27 (pdf 694) -->
cv_5v4
2020.02.28                                                                                Implementation Details     10-27

      Implementation Details
              When the processor writes to any coherent memory location, the SCU ensures that the relevant data is
              coherent (updated, tagged or invalidated). Similarly, the SCU monitors read operations from a coherent
              memory location. If the required data is already stored within the other processor’s L1 cache, the data is
              returned directly to the requesting processor. If the data is not in L1 cache, the SCU issues a read to the L2
              cache. If the data is not in the L2 cache memory, the read is finally forwarded to main memory. The
              primary goal is to maximize overall memory performance and minimize power consumption.
              The SCU maintains bidirectional coherency between the L1 data caches belonging to the processors.
              When one processor performs a cacheable write, if the same location is cached in the other L1 cache, the
              SCU updates it.
              Non-coherent data passes through as a standard read or write operation.
              The SCU also arbitrates between the Cortex-A9 processors if both attempt simultaneous access to the L2
              cache, and manages accesses from the ACP.
              In rare circumstances, when the aggregate memory throughput requested by two cores exceeds the
              memory subsystem capacity and the Acceleration Coherency Port (ACP) is not being used, you may
              observe that the SCU master arbitration fairness is reduced. This reduction occurs because unused ACP
              arbitration shares are reassigned to CPU0, resulting in CPU0 gaining twice the memory bandwidth of
              CPU1. If your application requires a balanced throughput between CPU0 and CPU1, you must design the
              code that runs on CPU0 so that it prevents CPU0 from using more than 50% of the available memory
              bandwidth.

      Accelerator Coherency Port
              The ACP allows master peripherals—including FPGA-based peripherals—to maintain data coherency
              with the Cortex-A9 MPCore processors and the SCU. Dedicated master peripherals in the HPS, and those
              built in FPGA logic, access the coherent memory through the ACP ID mapper and the ACP.
              The ACP port allows one-way coherency. One-way coherency allows an external ACP master to see the
              coherent memory of the Cortex-A9 processors but does not allow the Cortex-A9 processors to see
              memory changes outside of the cache.
              A master on the ACP port can read coherent memory directly from the L1 and L2 caches, but cannot write
              directly to the L1 cache. The possible ACP master read and write scenarios are as follows:




 Cortex-A9 Microprocessor Unit Subsystem                                                                    Altera Corporation

         Send Feedback
<!-- p.10-28 (pdf 695) -->
                                                                                                                       cv_5v4
    10-28      AxUSER and AxCACHE Attributes                                                                        2020.02.28

               • ACP master read with coherent data in the L1 cache: The ACP gets data directly from the L1 cache and
                 the read is interleaved with a processor access to the L1 cache.
               • ACP master read with coherent data in L2 cache: The ACP request is queued in the SCU and the
                 transaction is sent to the L2 cache.
               • ACP master read with coherent data not in L1 or L2 cache: Depending on the previous state of the
                 data, the L1 or L2 cache may request the data from the L3 system interconnect. The ACP is stalled until
                 data is available, however ACP support of multiple outstanding transactions minimizes bottlenecks.
               • ACP master write with coherent data in the L1 cache: The L1 cache data is marked as invalid in the
                 Cortex-A9 MPU and the line is evicted from the L1 cache and sent to L2 memory. The ACP write data
                 is scheduled in the SCU and is eventually written to the L2 cache. Later, when the Cortex-A9 processor
                 accesses the same memory location, a cache miss in the L1 occurs.
               • ACP master write, with coherent data in the L2 cache: The ACP write is scheduled in the SCU and then
                 is written into the L2 cache.
               • ACP master write, with coherent data not in L1 or L2 cache: ACP write is scheduled.
               Note: The entire 4 GB address space can be accessed coherently through the ACP through a 1 GB
                     coherent window implemented through the ACP ID mapper.
               Note: Refer to the Cyclone V SoC device errata for details on Arm errata that directly affect the ACP.

               Related Information
               • ACP ID Mapper on page 10-32
               • Coherent Memory, Snoop Control Unit, and Accelerator Coherency Port on page 10-26
               • Cyclone V SX, ST and SE SoC Device Errata

      AxUSER and AxCACHE Attributes

            ARUSER[0] and AWUSER[0] Bits
               The table below shows how the AxUSER[0] bit determines whether a request is shared or non-shared.
               ARUSER[0] applies to read transactions, and AWUSER[0] applies to write transactions.

      Table 10-4: ARUSER[0] or AWUSER[0] Sideband Signal Information

                      ARUSER[0] or AWUSER[0]                                   Sideband Signal Information

                                     1                                                Shared request
                                     0                                             Non-shared request


               Other AxUSER bits from the ACP are not interpreted by the SCU but are forwarded to the L2 cache.
               Note: Except for the FPGA-to-HPS masters, the ACP ID mapper provides the AxUSER signals for all other
                     masters.

            ARCACHE[4:0] and AWCACHE[4:0] Bits
               The Cortex-A9 MPU only interprets ARCACHE[1] and AWCACHE[1] from ACP requests. All other attributes
               are forwarded to the L2 cache. AxCACHE[1] is used in combination with AxUSER[0] to detect a coherent
               access. If AxCACHE[1]=0x1, (normal memory) and AxUSER[0]=0x1, then the access is considered
               coherent. All ACP requests with AxCACHE[1]=0x0 or AxUSER[0]=0x0 are seen as non-coherent requests.


Altera Corporation                                                                   Cortex-A9 Microprocessor Unit Subsystem

                                                                                                           Send Feedback
<!-- p.10-29 (pdf 696) -->
cv_5v4
2020.02.28                                                               Cache Coherency for ACP Shared Requests     10-29

      Table 10-5: ARUSER[0] or AWUSER[0] Sideband Signal Information

             ARCACHE[1] or AWCACHE[1]               ARUSER[0] or AWUSER[0]                        Access Type

                         1                                      1                               Coherent request
                         0                                      0                             Non-coherent request


               Related Information
               Control of the AXI User Sideband Signals on page 10-36

      Cache Coherency for ACP Shared Requests
               When a shared access is received on the ACP, caches are checked for coherency of the requested address. A
               shared access occurs when two masters access the same memory space.
               This coherency check is performed by the SCU. If a cache hit occurs during a write access, the affected
               cache lines are cleaned and invalidated. This event may cause an eviction from the L1 cache to be sent to
               L2 memory if the L1 cache line is dirty. Once the invalidation and possible eviction is completed, the ACP
               write request is written to L2 memory. If an eviction was executed from L1 cache, then two consecutive
               writes to L2 memory occur over the AXI bus: the write from the eviction and the write from the ACP.
               For a cache hit during a read access, the L1 cache line is provided by the CPU and is returned to the ACP.
               For a cache miss during a write access, the invalidation is considered as complete and the ACP request is
               sent to L2 memory.
               For a cache miss during a read access, the request is forwarded to L2 memory, which returns the data
               directly to the ACP.
               Note: Shared write requests are always transferred to the L2 memory once the cache line is potentially
                     clean and invalidated in the L1 cache memory. Reads are observed on the L2 only if they miss in the
                     L1 cache.

      AXI Master Configuration for ACP Access
               To use the ACP for coherent accesses, the following configurations apply:
               ACP master configurations must be as follows:
               • The master module must target the ACP in physical memory (address 0x80000000 to 0xC0000000)
               • For coherent ACP read accesses, the AXI bits must be programmed as follows to avoid compromising
                 coherency:
                  • AxCACHE[3:0] attributes must match the properties defined in the Cortex-A9 MPCore MMU page
                    tables for the relevant memory region.
                  • Shareable attribute AxUSER[0] must be set to 0x1
               The Cortex-A9 MPCore configuration for ACP use should be as follows:
               • The Snoop Control Unit must be enabled (by setting the SCU enable bit in the SCU Control Register at
                 0xFFFEC000).
               • Coherent memory must be marked cacheable and shareable.
               • The SMP bit of the ACTLR register must be set in the Cortex-A9 processor that shares data over the ACP.
               Note: It is recommended that the shared attribute override enable bit [22] in the Auxiliary
                     Control register is set. Enabling this bit disables optimizations in the L2 cache controller that can


 Cortex-A9 Microprocessor Unit Subsystem                                                                    Altera Corporation

         Send Feedback
<!-- p.10-30 (pdf 697) -->
                                                                                                                       cv_5v4
    10-30      Configuring AxCACHE[3:0] Sideband Signals for Coherent Accesses                                      2020.02.28

                      change the point of coherency and cause errors. If this bit is clear, non-cacheable accesses from the
                      MPU cores or ACP port may be transformed into cacheable non-allocated accesses and the point of
                      coherency moves from the SDRAM to the L2 cache.
               Note: To achieve maximum performance on the ACP, avoid switching from shared to non-shared
                     requests and vice-versa. When a shared request is latched in the ACP and there are non-shared
                     requests still pending, the non-shared requests must be completed before the shared request can
                     proceed.
               The following sections detail the attribute configurations necessary to support coherency.
               Related Information
               CoreLink Level 2 Cache Controller L2C-310, Revision: r3p3 Technical Reference Manual
               For more information about shareable attributes

            Configuring AxCACHE[3:0] Sideband Signals for Coherent Accesses

               The following list highlights how to correctly derive and apply the correct AxCACHE settings for coherent
               accesses.
               • The correct AxCACHE[3:0] setting is dependent on the MMU page table settings. However, for coherent
                 accesses, AxCACHE[1] must be set to 0x1.
               • If an HPS peripheral uses the ACP for coherent master accesses, then the AxCACHE properties must be
                 configured in the corresponding System Manager register for that peripheral and the ACP ID mapper
                 must be configured for the appropriate AxUSER properties.
               • For FPGA masters, AxCACHE[3:0] is applied in the FPGA fabric and can be set for each access.
               Related Information
               • System Manager on page 6-1
                 For more information about programming AxCACHE[3:0] through the System Manager
               • Arm Architecture Reference Manual Armv7-A and Armv7-R Edition
                 For more information about the memory types and attributes and the memory order model.
               • Cortex-A9 MPCore Technical Reference Manual
                 For more information about the Accelerator Coherency Port

            Configuring AxUSER[4:0] Sideband Signals
               The following list highlights how to correctly derive and apply the correct AxUSER settings for coherent
               accesses.
               • AxUSER[0] (shared attribute) must be set to 0x1 for coherent accesses.
               • Because the ACP has no inner cache policy, AxUSER[3:1] is not interpreted by the SCU. AxUSER[3:1]
                 attributes pass to the L2 cache controller and are used when the cache is operating in exclusive mode.
               • For HPS masters, AxUSER[4:0] is applied on the ACP ID Mapper.
               • For FPGA masters, AxUSER[4:0] is applied in the FPGA fabric and can be set for each access.
               Related Information
               Cortex-A9 MPCore Technical Reference Manual
               For more information about the Accelerator Coherency Port




Altera Corporation                                                                   Cortex-A9 Microprocessor Unit Subsystem

                                                                                                            Send Feedback
<!-- p.10-31 (pdf 698) -->
cv_5v4
2020.02.28                                                                               Burst Sizes and Byte Strobes    10-31

      Burst Sizes and Byte Strobes
                The ACP improves system performance for hardware accelerators in the FPGA fabric. However, in order
                to achieve high levels of performance, you must use the one of the optimized burst types. Other burst
                configurations have significantly lower performance.

             Recommended Burst Types

      Table 10-6: Recommended Burst Types for Optimized Bursts

              Burst Type                Beats                Width (Bits)            Address Type             Byte Strobes

             Wrapping           4                       64                      64-bit aligned           Asserted

             Incrementing       4                       64                      32-bit aligned           Asserted


                Note: If the slave port of the FPGA-to-HPS bridge is not 64 bits wide, you must supply bursts to the
                      FPGA-to-HPS bridge that are upsized or downsized to the burst types above. For example, if the
                      slave data width of the FPGA-to-HPS bridge is 32 bits, then bursts of eight beats by 32 bits are
                      required to access the ACP efficiently.
                Note: If the address and burst size of the transaction to the ACP matches either of the conditions shown
                      in the table "Recommended Burst Types for Optimized Bursts", the logic in the MPU assumes the
                      transaction has all its byte strobes set. If the byte strobes are not all set, then the write does not
                      actually overwrite all the bytes in the word. Instead, the cache assumes the whole cache line is valid.
                      If this line is dirty (and therefore gets written out to SDRAM), data corruption might occur.
                In addition to optimizing performance, using a 64-bit access width will allow you to use ECC. ECC is only
                supported for 64-bit accesses that are 64-bit aligned..
                Related Information
                Single Event Upset Protection on page 10-65

      Exclusive and Locked Accesses
                The ACP does not support exclusive accesses to coherent memory. Exclusive accesses to non-coherent
                memory can be generated, however, it is important that the exclusive access transaction is not affected by
                the upsizing and downsizing logic of the FPGA-to-HPS bridge or the system interconnect. If the exclusive
                access is broken into multiple transactions due to the sizing logic, the exclusive access bit is cleared by the
                bridge or interconnect and the exclusive access fails.
                Note: Intel recommends that exclusive accesses bypass the ACP altogether, either through the 32-bit slave
                      port of the SDRAM controller connected directly to the system interconnect or through the FPGA-
                      to-SDRAM interface.
                The ACP ID mapper does not support locked accesses. To ensure mutually exclusive access to shared data,
                use the exclusive access support built into the SDRAM controller.

                Related Information
                SDRAM Controller Subsystem on page 12-1
                For more information about the exclusive access support of the SDRAM controller subsystem, refer to the
                SDRAM Controller Subsystem chapter.


 Cortex-A9 Microprocessor Unit Subsystem                                                                        Altera Corporation

         Send Feedback
<!-- p.10-32 (pdf 699) -->
                                                                                                                       cv_5v4
    10-32      Avoiding ACP Dependency Lockup                                                                       2020.02.28

      Avoiding ACP Dependency Lockup
               Certain coherent access scenarios can create deadlock through the ACP and the CPU. However, you can
               avoid this type of deadlock with a simple access strategy.
               In the following example, the CPU creates deadlock by initiating an access to the HPS through the FPGA
               fabric:
               1. The CPU initiates a device memory access to the FPGA fabric. The CPU pipeline must stall until this
                  type of access is complete.
               2. Before the FPGA fabric state machine can respond to the device memory access, it must access the HPS
                  coherently. It initiates a coherent access, which requires the ACP.
               3. The ACP must perform a cache maintenance operation before it can complete the access. However, the
                  CPU’s pipeline stall prevents it from performing the cache maintenance operation. The system
                  deadlocks.
               You can implement the desired access without deadlock, by breaking it into smaller pieces. For example,
               you can initiate the operation with one access, then determine the operation status with a second access.


      ACP ID Mapper
               The ACP ID mapper is situated between the level 3 (L3) interconnect and the MPU subsystem ACP slave.
               It is responsible for mapping 12-bit Advanced Microcontroller Bus Architecture (AMBA) Advanced
               eXtensible Interface (AXI) IDs (input IDs) from the system interconnect to 3-bit AXI IDs (output IDs)
               supported by the ACP slave port.
               The ACP ID mapper also implements a 1 GB coherent window into the 4 GB Arm Cortex-A9 MPCore
               address space.

      Functional Description
               The ACP slave supports up to six masters. However, custom peripherals implemented in the FPGA fabric
               can have a larger number of masters that need to access the ACP slave. The ACP ID mapper allows these
               masters to access the ACP.
               The ACP ID mapper resides between the interconnect and the ACP slave of the MPU subsystem. It has the
               following characteristics:
               • Support for up to six concurrent ID mappings
               • 1 GB coherent window into 4 GB Arm Cortex-A9 MPCore address space
               • Remaps the 5-bit user sideband signals used by the Snoop Control Unit (SCU) and L2 cache

               Related Information
               Arm Infocenter
               For more information about AXI user sideband signals, refer to the CoreLink Level 2 Cache Controller
               L2C-310 Technical Reference Manual, available from the Arm Infocenter website.

      Implementation Details
               The ACP is accessed by masters that require access to coherent memory. The ACP slave port can be
               accessed by the master peripherals of the L3 interconnect, as well as by masters implemented in the FPGA
               fabric (via the FPGA-to-HPS bridge).


Altera Corporation                                                                   Cortex-A9 Microprocessor Unit Subsystem

                                                                                                           Send Feedback
<!-- p.10-33 (pdf 700) -->
cv_5v4
2020.02.28                                                                                        ID Intended Usage      10-33

                 The ACP ID mapper supports the following ID mapping modes:
                 • Dynamic mapping
                 • Fixed mapping
                 Software can select the ID mapping on a per-ID basis. For input IDs that are configured for fixed mapping,
                 there is a one-to-one mapping from input IDs to output IDs. When an input ID is configured for dynamic
                 mapping, it is automatically mapped to an available output ID. The dynamic mode is more flexible because
                 the hardware handles the mapping. The hardware mapping allows you to use one output ID for more than
                 one input ID. Output IDs are assigned to input IDs on a first-come, first-served basis.
                 Note: If the number of differently configured masters exceeds the number available in fixed mode, you
                       must use dynamic mode and ensure that the same AxUSER settings are used among all dynamic
                       masters.
                 Out of the total of eight output IDs, only six are available to masters of the system interconnect. The first
                 two output IDs (0 and 1) are dedicated to the Cortex-A9 processor cores in the MPU subsystem, leaving
                 the last six output IDs (2-7) available to the ACP ID mapper. Output IDs 2-6 support fixed and dynamic
                 modes of operation while output ID 7 supports dynamic only.
                 The operating modes are programmable through accesses to the control and status registers in the ACP ID
                 mapper. At reset time, the ACP ID mapper defaults to dynamic ID mapping for all output IDs except ID 2,
                 which resets to a fixed mapping for the Debug Access Port (DAP) input ID.

                 Related Information
                 Cortex-A9 MPU Subsystem with System Interconnect on page 10-2

      ID Intended Usage
                 Table 10-7 summarizes the expected usage of the 3-bit output IDs, and their settings at reset.

      Table 10-7: ID Intended Usage

                       Output ID                              Reset State                            Intended Use

             7                                   Dynamic                                 Dynamic mapping only

             6

             5
                                                                                         Fixed or dynamic, programmed
                                                 Dynamic
                                                                                         by software.
             4

             3

             2                                   Statistically assigned to DAP (ID       Assigned to the input ID of the
                                                 0x005)                                  DAP at reset. After reset, can be
                                                                                         either fixed or dynamic,
                                                                                         programmed by software.




 Cortex-A9 Microprocessor Unit Subsystem                                                                        Altera Corporation

         Send Feedback
<!-- p.10-34 (pdf 701) -->
                                                                                                                             cv_5v4
    10-34       AXI User Sideband Override                                                                                2020.02.28

                      Output ID                               Reset State                            Intended Use

            1                                                                            Not used by the ACP ID Mapper
                                                                                         because these IDs are assigned to
                                                                  —
            0                                                                            CPU0 and CPU1. ID=0 is for
                                                                                         CPU0 and ID=1 is for CPU1.


      AXI User Sideband Override
                For masters that cannot drive the AXI user sideband signal of incoming transactions, the ACP ID mapper
                can control overriding this signal. The ACP ID mapper can also control which 1 GB coherent window into
                memory is accessed by masters of the system interconnect. Each fixed mapping can be assigned a different
                user sideband signal and memory window to allow specific settings for different masters. All dynamic
                mappings share a common user sideband signal and memory window setting.

      Transaction Capabilities
                At any one time, the ACP ID mapper can accept and issue up to 15 transactions per ID mapping. Read
                and write ID mappings are managed in separate lists, allowing more unique input IDs to be remapped at
                any given time. If a master issues a series of reads and writes with the same input ID, there are no ordering
                restrictions.
                Because there are only six output IDs available, there can be no more than six read and six write transac‐
                tions with unique IDs in progress at any one time. The write acceptance of the ACP slave is five transac‐
                tions, and the read acceptance is 13 transactions. Only four coherent read transactions per ID mapping
                can be outstanding at one time.

      Dynamic Mapping Mode
                In dynamic mode, every unique input ID that is received from the L3 master port is assigned to an unused
                output ID. The new output ID is applied to the transaction as it is issued to the ACP slave of the SCU. Any
                transaction that arrives to the ACP ID mapper with an input ID that matches an already-in-progress
                transaction is mapped to the same output ID. Once all transactions on an ID mapping have completed,
                that output ID is released and can be used again for other input IDs.

      Fixed Mapping Mode
                In fixed mode, output IDs 2 through 6 can be assigned by software to specific 12-bit input IDs. This ability
                makes it possible to use the lock-by-master feature of the L2 cache controller, because the input transac‐
                tion ID from the master is always assigned to a specific output ID. ID 7 is not available for fixed mapping
                because it is reserved for dynamic mode only to avoid system deadlocks.
                The ACP ID mapper can control the behavior of read and write virtual fixed ID mappings through the
                vid*rd and vid*wr registers. By programming the force bit to 0x1 in the vid*rd and vid*wr registers,
                the 12-bit mid field is forced to a specific 3-bit virtual ID. The mid field can be different between the read
                and write AXI Master Mapping registers. When these registers are programmed, hardware examines the
                request, and only applies the change when safe to do so, which is when there are no outstanding transac‐
                tions with the output ID. When the change is applied, the status register is updated. Software should check
                that the change has actually taken place by polling the corresponding status register.




Altera Corporation                                                                       Cortex-A9 Microprocessor Unit Subsystem

                                                                                                                Send Feedback
<!-- p.10-35 (pdf 702) -->
cv_5v4
2020.02.28                                                                            HPS Peripheral Master Input IDs     10-35

               HPS Peripheral Master Input IDs
                  The following table identifies the ID that must be programmed in the mid field of the vid*rd and vid*wr
                  registers, if an HPS master requires a fixed ACP mapping. The first column of the table gives the generic
                  ID encoding, where the "x"s represent bits that change based on if the vid*rd or vid*wr register is being
                  configured.

      Table 10-8: HPS Peripheral Master Input IDs
                  The input IDs issued by the interconnect for each HPS peripheral master that can access the ACP ID
                  mapper
             Interconnect            ID (24)                    vid*rd.mid                             vid*wr.mid
                Master

               DMA            0000 0xxx x001        "x" should indicate the total         "x" should indicate the number
                                                    number of DMA channels. When          of the channel performing the
                                                    the DMA performs an ACP read,         write. When a DMA channel
                                                    the DMA controller signals the x      performs and an ACP write, the
                                                    values to be the same number as       DMA controller signals the x
                                                    the number of DMA channels that       values to be the same number
                                                    the DMA controller provides. For      as the DMA channel. For
                                                    example, if the DMA controller        example, when DMA channel 5
                                                    provides eight DMA channels, the      performs a DMA store
                                                    x values must be set to 4'b1000.      operation, the DMA Controller
                                                                                          sets the x values to 4'b0101.

               EMAC0          1000 0000 x001        When x=0, this indicates the      When x=0, this indicates the
                                                    EMAC0 Rx channel is accessing     EMAC0 Rx channel is accessing
                                                    memory and when x=1, this         memory and when x=1, this
                                                    indicates the EMAC0 Tx channel is indicates the EMAC0 Tx
                                                    accessing memory.                 channel is accessing memory.
                                                    Each channel, Rx and Tx, requires Each channel, Rx and Tx,
                                                    read access to memory. This       requires write access to
                                                    requirement exists because each   memory. This requirement
                                                    channel DMA controller reads      exists because each channel
                                                    descriptors from memory when the DMA controller writes descrip‐
                                                    packet is moved to or from        tors to memory when the
                                                    memory. If you use static ACP ID packet is moved to or from
                                                    mapping, you must allocate two    memory. If you use static ACP
                                                    static mappings for EMAC0: one    ID mapping, then you need to
                                                    for x=0 and one for x=1.          allocate two static mappings for
                                                                                      EMAC0: one for x=0 and one
                                                                                      for x=1.




        (24)
               Values are in binary. The letter x denotes variable ID bits that each master passes with each transaction.

 Cortex-A9 Microprocessor Unit Subsystem                                                                         Altera Corporation

          Send Feedback
<!-- p.10-36 (pdf 703) -->
                                                                                                                               cv_5v4
    10-36        Control of the AXI User Sideband Signals                                                                   2020.02.28

         Interconnect                ID (24)                      vid*rd.mid                          vid*wr.mid
            Master

              EMAC1           1000 0000 x010          When x=0, this indicates the      When x=0, this indicates the
                                                      EMAC1 Rx channel is accessing     EMAC1 Rx channel is accessing
                                                      memory and when x=1, this         memory and when x=1, this
                                                      indicates the EMAC1 Tx channel is indicates the EMAC1 Tx
                                                      accessing memory.                 channel is accessing memory.
                                                      Each channel, Rx and Tx, requires Each channel, Rx and Tx,
                                                      read access to memory. This       requires write access to
                                                      requirement exists because each   memory. This requirement
                                                      channel DMA controller reads      exists because each channel
                                                      descriptors from memory when the DMA controller writes descrip‐
                                                      packet is moved to or from        tors to memory when the
                                                      memory. If you use static ACP ID packet is moved to or from
                                                      mapping, then you must allocate   memory. If you use static ACP
                                                      two static mappings for EMAC1:    ID mapping, then you must
                                                      one for x=0 and one for x=1.      allocate two static mappings for
                                                                                        EMAC1: one for x=0 and one
                                                                                        for x=1.

              USB0            1000 0000 0011           1000 0000 0011                      1000 0000 0011


              USB1            1000 0000 0110           1000 0000 0110                      1000 0000 0110


              NAND            1000 0000 0100           1000 0000 0100                      1000 0000 0100


              ETR             1000 0000 0000           1000 0000 0000                      1000 0000 0000


              DAP             0000 0000 0100           0000 0000 0100                      0000 0000 0100


              SD/MMC          1000 0000 0101           1000 0000 0101                      1000 0000 0101


              FPGA-to-                                The "x"s in this field are user-   The "x"s in this field are user-
              HPS bridge
                              0xxx xxxx x000
                                                      defined.                           defined.


                 Related Information
                 ACP ID Mapper Address Map and Register Definitions on page 10-37
                 This section lists the ACP ID Mapper register address map and describes the registers.

      Control of the AXI User Sideband Signals
                 The ACP ID mapper module allows control of the AXI user sideband signal values. Not all masters drive
                 these signals, so the ACP ID mapper makes it possible to drive the 5-bit user sideband signal with either a

       (24)
              Values are in binary. The letter x denotes variable ID bits that each master passes with each transaction.


Altera Corporation                                                                       Cortex-A9 Microprocessor Unit Subsystem

                                                                                                                Send Feedback
<!-- p.10-37 (pdf 704) -->
cv_5v4
2020.02.28                                                                                    Memory Region Remap        10-37

                 default value (in dynamic mode) or specific values (in fixed mode). The sideband signals are controlled
                 through the ACP port. Sideband signals AWUSER[4:1] convey the inner cache attributes and AWUSER[0]
                 determines whether the transaction is a shared cache access.
                 There are registers available to configure the default values of the user sideband signals for all transactions,
                 and fixed values of these signals for particular transactions in fixed mapping mode. In dynamic mode, the
                 user sideband signals of incoming transactions are mapped with the default values stored in the register. In
                 fixed mapping mode, the input ID of the transaction is mapped to the 3-bit output ID and the user
                 sideband signals of the transaction are mapped with the values stored in the register that corresponds to
                 the output ID. One important exception, however, is that the ACP ID mapper always allows user sideband
                 signals from the FPGA-to-HPS bridge to pass through to the ACP regardless of the user sideband value
                 associated with the ID.
                 Note: For coherent, cacheable reads or writes, the user field of the vid*rd and vid*wr registers must be
                       set to a binary value of 5'b11111 (coherent write back, write allocate inner cache attribute). This
                       configuration ensures that the inner cache policy matches the policy used for cacheable data written
                       by the processor.

      Memory Region Remap
                 The ACP ID mapper has 1 GB of address space, which is by default a view into the bottom 1 GB of
                 SDRAM. The mapper also allows transactions to be routed to different 1 GB-sized memory regions, called
                 pages, in both dynamic and fixed modes. The two most significant bits of incoming 32-bit AXI address
                 signals are replaced with the 2-bit user-configured address page decode information. The page decoder
                 uses the values shown in Table 10-9.

      Table 10-9: Page Decoder Values

                                   Page                                                    Address Range

             0                                                       0x00000000—0x3FFFFFFF

             1                                                       0x40000000—0x7FFFFFFF

             2                                                       0x80000000—0xBFFFFFFF

             3                                                       0xC0000000—0xFFFFFFFF



                 With this page decode information, a master can read or write to any 1 GB region of the 4 GB memory
                 space while maintaining cache coherency with the MPU subsystem.
                 Using this feature, a debugger can have a coherent view into main memory, without having to stop the
                 processor. For example, at reset the DAP input ID (0x001) is mapped to output ID 2, so the debugger can
                 vary the 1 GB window that the DAP accesses without affecting any other traffic flow to the ACP.

      ACP ID Mapper Address Map and Register Definitions
                 This section lists the ACP ID Mapper register address map and describes the registers.

      ACP ID Mapper Registers Address Map
                 Registers in the ACP ID Mapper module


 Cortex-A9 Microprocessor Unit Subsystem                                                                        Altera Corporation

         Send Feedback
<!-- p.10-38 (pdf 705) -->
                                                                                                                      cv_5v4
    10-38      ACP ID Mapper Registers Address Map                                                                 2020.02.28

               Base Address: 0xFF707000

            ACP ID Mapper Registers

                     Register             Offset     Width Acces   Reset Value                Description
                                                             s
            vid2rd on page 10-39           0x0        32    RW     0x80040010    Read AXI Master Mapping
                                                                                 Register for Fixed Virtual ID 2
            vid2wr on page 10-40           0x4        32    RW     0x80040010    Write AXI Master Mapping
                                                                                 Register for Fixed Virtual ID 2
            vid3rd on page 10-41           0x8        32    RW        0x0        Read AXI Master Mapping
                                                                                 Register for Fixed Virtual ID 3
            vid3wr on page 10-42           0xC        32    RW        0x0        Write AXI Master Mapping
                                                                                 Register for Fixed Virtual ID 3
            vid4rd on page 10-43          0x10        32    RW        0x0        Read AXI Master Mapping
                                                                                 Register for Fixed Virtual ID 4
            vid4wr on page 10-44          0x14        32    RW        0x0        Write AXI Master Mapping
                                                                                 Register for Fixed Virtual ID 4
            vid5rd on page 10-45          0x18        32    RW        0x0        Read AXI Master Mapping
                                                                                 Register for Fixed Virtual ID 5
            vid5wr on page 10-46          0x1C        32    RW        0x0        Write AXI Master Mapping
                                                                                 Register for Fixed Virtual ID 5
            vid6rd on page 10-47          0x20        32    RW        0x0        Read AXI Master Mapping
                                                                                 Register for Fixed Virtual ID 6
            vid6wr on page 10-48          0x24        32    RW        0x0        Write AXI Master Mapping
                                                                                 Register for Fixed Virtual ID 6
            dynrd on page 10-49           0x28        32    RW        0x0        Read AXI Master Mapping
                                                                                 Register for Dynamic Virtual ID
                                                                                 Remap
            dynwr on page 10-50           0x2C        32    RW        0x0        Write AXI Master Mapping
                                                                                 Register for Dynamic Virtual ID
                                                                                 Remap
            vid2rd_s on page 10-          0x30        32    RO     0x80040010    Read AXI Master Mapping Status
            50                                                                   Register for Fixed Virtual ID 2
            vid2wr_s on page 10-          0x34        32    RO     0x80040010    Write AXI Master Mapping Status
            51                                                                   Register for Fixed Virtual ID 2
            vid3rd_s on page 10-          0x38        32    RO        0x0        Read AXI Master Mapping Status
            52                                                                   Register for Fixed Virtual ID 3
            vid3wr_s on page 10-          0x3C        32    RO        0x0        Write AXI Master Mapping Status
            53                                                                   Register for Fixed Virtual ID 3
            vid4rd_s on page 10-          0x40        32    RO        0x0        Read AXI Master Mapping Status
            54                                                                   Register for Fixed Virtual ID 4




Altera Corporation                                                                Cortex-A9 Microprocessor Unit Subsystem

                                                                                                         Send Feedback
<!-- p.10-39 (pdf 706) -->
cv_5v4
2020.02.28                                                                                                                        vid2rd     10-39

                     Register                         Offset    Width Acces           Reset Value                       Description
                                                                        s
             vid4wr_s on page 10-                     0x44        32      RO             0x0             Write AXI Master Mapping Status
             55                                                                                          Register for Fixed Virtual ID 4
             vid5rd_s on page 10-                     0x48        32      RO             0x0             Read AXI Master Mapping Status
             56                                                                                          Register for Fixed Virtual ID 5
             vid5wr_s on page 10-                     0x4C        32      RO             0x0             Write AXI Master Mapping Status
             57                                                                                          Register for Fixed Virtual ID 5
             vid6rd_s on page 10-                     0x50        32      RO             0x0             Read AXI Master Mapping Status
             58                                                                                          Register for Fixed Virtual ID 6
             vid6wr_s on page 10-                     0x54        32      RO             0x0             Write AXI Master Mapping Status
             59                                                                                          Register for Fixed Virtual ID 6
             dynrd_s on page 10-                      0x58        32      RO             0x0             Read AXI Master Mapping Status
             60                                                                                          Register for Dynamic Virtual ID
                                                                                                         Remap
             dynwr_s on page 10-                      0x5C        32      RO             0x0             Write AXI Master Mapping Status
             61                                                                                          Register for Dynamic Virtual ID
                                                                                                         Remap


             vid2rd
                 The Read AXI Master Mapping Register contains the USER, ADDR page, and ID signals mapping values
                 for particular transaction with 12-bit ID which locks the fixed 3-bit virtual ID.


                        Module Instance                                Base Address                              Register Address
             acpidmap                                           0xFF707000                        0xFF707000


                  Offset: 0x0
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                         Bit Fields

             31         30      29          28   27        26     25     24      23       22        21      20     19       18       17        16

         force               Reserved                                                            mid
        RW 0x1                                                                                  RW 0x4

             15         14      13          12   11        10     9      8        7        6        5        4     3        2         1        0

             Reserved                page              Reserved                          user                                    Reserved
                                 RW 0x0                                                 RW 0x1




 Cortex-A9 Microprocessor Unit Subsystem                                                                                            Altera Corporation

         Send Feedback
<!-- p.10-40 (pdf 707) -->
                                                                                                                                           cv_5v4
    10-40         vid2wr                                                                                                                2020.02.28

            vid2rd Fields

            Bit                      Name                                        Description                               Access      Reset
            31       force                              Set to 1 to force the mapping between the 12-bit ID                  RW         0x1
                                                        and 3-bit virtual ID N. Set to 0 to allow the 3-bit ID N
                                                        to be dynamically allocated.

        27:16        mid                                The 12-bit ID of the master to remap to 3-bit virtual                RW         0x4
                                                        ID N, where N is the 3-bit ID to use.

        13:12        page                               ARADDR remap to 1st, 2nd, 3rd, or 4th 1GB memory                     RW         0x0
                                                        region.

            8:4      user                               This value is propagated to SCU as ARUSERS.                          RW         0x1



            vid2wr
                The Write AXI Master Mapping Register contains the USER, ADDR page, and ID signals mapping values
                for particular transaction with 12-bit ID which locks the fixed 3-bit virtual ID.


                       Module Instance                                Base Address                           Register Address
            acpidmap                                          0xFF707000                       0xFF707004


                  Offset: 0x4
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                        Bit Fields

            31         30       29          28   27      26      25     24      23     22       21      20     19     18          17     16

        force               Reserved                                                          mid
        RW 0x1                                                                               RW 0x4

            15         14       13          12   11      10      9      8        7     6        5        4      3      2          1      0

            Reserved                 page             Reserved                        user                                 Reserved
                                 RW 0x0                                              RW 0x1




Altera Corporation                                                                                    Cortex-A9 Microprocessor Unit Subsystem

                                                                                                                              Send Feedback
<!-- p.10-41 (pdf 708) -->
cv_5v4
2020.02.28                                                                                                                 vid3rd     10-41

             vid2wr Fields

             Bit                      Name                                        Description                             Access      Reset
             31       force                              Set to 1 to force the mapping between the 12-bit ID                RW         0x1
                                                         and 3-bit virtual ID N. Set to 0 to allow the 3-bit ID N
                                                         to be dynamically allocated.

         27:16        mid                                The 12-bit ID of the master to remap to 3-bit virtual              RW         0x4
                                                         ID N, where N is the 3-bit ID to use.

         13:12        page                               AWADDR remap to 1st, 2nd, 3rd, or 4th 1GB                          RW         0x0
                                                         memory region.

             8:4      user                               This value is propagated to SCU as AWUSERS.                        RW         0x1



             vid3rd
                 The Read AXI Master Mapping Register contains the USER, ADDR page, and ID signals mapping values
                 for particular transaction with 12-bit ID which locks the fixed 3-bit virtual ID.


                        Module Instance                                Base Address                          Register Address
             acpidmap                                          0xFF707000                       0xFF707008


                   Offset: 0x8
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                         Bit Fields

             31         30       29          28   27      26      25     24      23     22       21    20     19     18          17     16

         force               Reserved                                                          mid
        RW 0x0                                                                                RW 0x0

             15         14       13          12   11      10      9      8        7     6        5     4       3     2           1      0

             Reserved                 page             Reserved                        user                               Reserved
                                  RW 0x0                                              RW 0x0




 Cortex-A9 Microprocessor Unit Subsystem                                                                                     Altera Corporation

         Send Feedback
<!-- p.10-42 (pdf 709) -->
                                                                                                                                           cv_5v4
    10-42         vid3wr                                                                                                                2020.02.28

            vid3rd Fields

            Bit                      Name                                        Description                               Access      Reset
            31       force                              Set to 1 to force the mapping between the 12-bit ID                  RW         0x0
                                                        and 3-bit virtual ID N. Set to 0 to allow the 3-bit ID N
                                                        to be dynamically allocated.

        27:16        mid                                The 12-bit ID of the master to remap to 3-bit virtual                RW         0x0
                                                        ID N, where N is the 3-bit ID to use.

        13:12        page                               ARADDR remap to 1st, 2nd, 3rd, or 4th 1GB memory                     RW         0x0
                                                        region.

            8:4      user                               This value is propagated to SCU as ARUSERS.                          RW         0x0



            vid3wr
                The Write AXI Master Mapping Register contains the USER, ADDR page, and ID signals mapping values
                for particular transaction with 12-bit ID which locks the fixed 3-bit virtual ID.


                       Module Instance                                Base Address                           Register Address
            acpidmap                                          0xFF707000                       0xFF70700C


                  Offset: 0xC
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                        Bit Fields

            31         30       29          28   27      26      25     24      23     22       21      20     19     18          17     16

        force               Reserved                                                          mid
        RW 0x0                                                                               RW 0x0

            15         14       13          12   11      10      9      8        7     6        5        4      3      2          1      0

            Reserved                 page             Reserved                        user                                 Reserved
                                 RW 0x0                                              RW 0x0




Altera Corporation                                                                                    Cortex-A9 Microprocessor Unit Subsystem

                                                                                                                              Send Feedback
<!-- p.10-43 (pdf 710) -->
cv_5v4
2020.02.28                                                                                                                vid4rd     10-43

             vid3wr Fields

             Bit                     Name                                        Description                             Access      Reset
             31      force                              Set to 1 to force the mapping between the 12-bit ID                RW         0x0
                                                        and 3-bit virtual ID N. Set to 0 to allow the 3-bit ID N
                                                        to be dynamically allocated.

         27:16       mid                                The 12-bit ID of the master to remap to 3-bit virtual              RW         0x0
                                                        ID N, where N is the 3-bit ID to use.

         13:12       page                               AWADDR remap to 1st, 2nd, 3rd, or 4th 1GB                          RW         0x0
                                                        memory region.

             8:4     user                               This value is propagated to SCU as AWUSERS.                        RW         0x0



             vid4rd
                 The Read AXI Master Mapping Register contains the USER, ADDR page, and ID signals mapping values
                 for particular transaction with 12-bit ID which locks the fixed 3-bit virtual ID.


                        Module Instance                               Base Address                          Register Address
             acpidmap                                         0xFF707000                       0xFF707010


                   Offset: 0x10
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                        Bit Fields

             31         30      29          28   27      26      25     24      23     22       21    20     19     18          17     16

         force               Reserved                                                         mid
        RW 0x0                                                                               RW 0x0

             15         14      13          12   11      10      9      8        7     6        5     4       3     2           1      0

             Reserved                page             Reserved                        user                               Reserved
                                  RW 0x0                                             RW 0x0




 Cortex-A9 Microprocessor Unit Subsystem                                                                                    Altera Corporation

         Send Feedback
<!-- p.10-44 (pdf 711) -->
                                                                                                                                          cv_5v4
    10-44         vid4wr                                                                                                               2020.02.28

            vid4rd Fields

            Bit                     Name                                        Description                               Access      Reset
            31       force                             Set to 1 to force the mapping between the 12-bit ID                  RW         0x0
                                                       and 3-bit virtual ID N. Set to 0 to allow the 3-bit ID N
                                                       to be dynamically allocated.

        27:16        mid                               The 12-bit ID of the master to remap to 3-bit virtual                RW         0x0
                                                       ID N, where N is the 3-bit ID to use.

        13:12        page                              ARADDR remap to 1st, 2nd, 3rd, or 4th 1GB memory                     RW         0x0
                                                       region.

            8:4      user                              This value is propagated to SCU as ARUSERS.                          RW         0x0



            vid4wr
                The Write AXI Master Mapping Register contains the USER, ADDR page, and ID signals mapping values
                for particular transaction with 12-bit ID which locks the fixed 3-bit virtual ID.


                       Module Instance                               Base Address                           Register Address
            acpidmap                                         0xFF707000                       0xFF707014


                  Offset: 0x14
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                       Bit Fields

            31         30      29          28   27      26      25     24      23     22       21      20     19     18          17     16

        force               Reserved                                                         mid
        RW 0x0                                                                              RW 0x0

            15         14      13          12   11      10      9      8        7     6        5        4      3      2          1      0

            Reserved                page             Reserved                        user                                 Reserved
                                 RW 0x0                                             RW 0x0




Altera Corporation                                                                                   Cortex-A9 Microprocessor Unit Subsystem

                                                                                                                             Send Feedback
<!-- p.10-45 (pdf 712) -->
cv_5v4
2020.02.28                                                                                                                vid5rd     10-45

             vid4wr Fields

             Bit                     Name                                        Description                             Access      Reset
             31      force                              Set to 1 to force the mapping between the 12-bit ID                RW         0x0
                                                        and 3-bit virtual ID N. Set to 0 to allow the 3-bit ID N
                                                        to be dynamically allocated.

         27:16       mid                                The 12-bit ID of the master to remap to 3-bit virtual              RW         0x0
                                                        ID N, where N is the 3-bit ID to use.

         13:12       page                               AWADDR remap to 1st, 2nd, 3rd, or 4th 1GB                          RW         0x0
                                                        memory region.

             8:4     user                               This value is propagated to SCU as AWUSERS.                        RW         0x0



             vid5rd
                 The Read AXI Master Mapping Register contains the USER, ADDR page, and ID signals mapping values
                 for particular transaction with 12-bit ID which locks the fixed 3-bit virtual ID.


                        Module Instance                               Base Address                          Register Address
             acpidmap                                         0xFF707000                       0xFF707018


                   Offset: 0x18
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                        Bit Fields

             31         30      29          28   27      26      25     24      23     22       21    20     19     18          17     16

         force               Reserved                                                         mid
        RW 0x0                                                                               RW 0x0

             15         14      13          12   11      10      9      8        7     6        5     4       3     2           1      0

             Reserved                page             Reserved                        user                               Reserved
                                  RW 0x0                                             RW 0x0




 Cortex-A9 Microprocessor Unit Subsystem                                                                                    Altera Corporation

         Send Feedback
<!-- p.10-46 (pdf 713) -->
                                                                                                                                          cv_5v4
    10-46         vid5wr                                                                                                               2020.02.28

            vid5rd Fields

            Bit                     Name                                        Description                               Access      Reset
            31       force                             Set to 1 to force the mapping between the 12-bit ID                  RW         0x0
                                                       and 3-bit virtual ID N. Set to 0 to allow the 3-bit ID N
                                                       to be dynamically allocated.

        27:16        mid                               The 12-bit ID of the master to remap to 3-bit virtual                RW         0x0
                                                       ID N, where N is the 3-bit ID to use.

        13:12        page                              ARADDR remap to 1st, 2nd, 3rd, or 4th 1GB memory                     RW         0x0
                                                       region.

            8:4      user                              This value is propagated to SCU as ARUSERS.                          RW         0x0



            vid5wr
                The Write AXI Master Mapping Register contains the USER, ADDR page, and ID signals mapping values
                for particular transaction with 12-bit ID which locks the fixed 3-bit virtual ID.


                       Module Instance                               Base Address                           Register Address
            acpidmap                                         0xFF707000                       0xFF70701C


                  Offset: 0x1C
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                       Bit Fields

            31         30      29          28   27      26      25     24      23     22       21      20     19     18          17     16

        force               Reserved                                                         mid
        RW 0x0                                                                              RW 0x0

            15         14      13          12   11      10      9      8        7     6        5        4      3      2          1      0

            Reserved                page             Reserved                        user                                 Reserved
                                 RW 0x0                                             RW 0x0




Altera Corporation                                                                                   Cortex-A9 Microprocessor Unit Subsystem

                                                                                                                             Send Feedback
<!-- p.10-47 (pdf 714) -->
cv_5v4
2020.02.28                                                                                                                vid6rd     10-47

             vid5wr Fields

             Bit                     Name                                        Description                             Access      Reset
             31      force                              Set to 1 to force the mapping between the 12-bit ID                RW         0x0
                                                        and 3-bit virtual ID N. Set to 0 to allow the 3-bit ID N
                                                        to be dynamically allocated.

         27:16       mid                                The 12-bit ID of the master to remap to 3-bit virtual              RW         0x0
                                                        ID N, where N is the 3-bit ID to use.

         13:12       page                               AWADDR remap to 1st, 2nd, 3rd, or 4th 1GB                          RW         0x0
                                                        memory region.

             8:4     user                               This value is propagated to SCU as AWUSERS.                        RW         0x0



             vid6rd
                 The Read AXI Master Mapping Register contains the USER, ADDR page, and ID signals mapping values
                 for particular transaction with 12-bit ID which locks the fixed 3-bit virtual ID.


                        Module Instance                               Base Address                          Register Address
             acpidmap                                         0xFF707000                       0xFF707020


                   Offset: 0x20
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                        Bit Fields

             31         30      29          28   27      26      25     24      23     22       21    20     19     18          17     16

         force               Reserved                                                         mid
        RW 0x0                                                                               RW 0x0

             15         14      13          12   11      10      9      8        7     6        5     4       3     2           1      0

             Reserved                page             Reserved                        user                               Reserved
                                  RW 0x0                                             RW 0x0




 Cortex-A9 Microprocessor Unit Subsystem                                                                                    Altera Corporation

         Send Feedback
<!-- p.10-48 (pdf 715) -->
                                                                                                                                          cv_5v4
    10-48         vid6wr                                                                                                               2020.02.28

            vid6rd Fields

            Bit                     Name                                        Description                               Access      Reset
            31       force                             Set to 1 to force the mapping between the 12-bit ID                  RW         0x0
                                                       and 3-bit virtual ID N. Set to 0 to allow the 3-bit ID N
                                                       to be dynamically allocated.

        27:16        mid                               The 12-bit ID of the master to remap to 3-bit virtual                RW         0x0
                                                       ID N, where N is the 3-bit ID to use.

        13:12        page                              ARADDR remap to 1st, 2nd, 3rd, or 4th 1GB memory                     RW         0x0
                                                       region.

            8:4      user                              This value is propagated to SCU as ARUSERS.                          RW         0x0



            vid6wr
                The Write AXI Master Mapping Register contains the USER, ADDR page, and ID signals mapping values
                for particular transaction with 12-bit ID which locks the fixed 3-bit virtual ID.


                       Module Instance                               Base Address                           Register Address
            acpidmap                                         0xFF707000                       0xFF707024


                  Offset: 0x24
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                       Bit Fields

            31         30      29          28   27      26      25     24      23     22       21      20     19     18          17     16

        force               Reserved                                                         mid
        RW 0x0                                                                              RW 0x0

            15         14      13          12   11      10      9      8        7     6        5        4      3      2          1      0

            Reserved                page             Reserved                        user                                 Reserved
                                 RW 0x0                                             RW 0x0




Altera Corporation                                                                                   Cortex-A9 Microprocessor Unit Subsystem

                                                                                                                             Send Feedback
<!-- p.10-49 (pdf 716) -->
cv_5v4
2020.02.28                                                                                                                dynrd      10-49

             vid6wr Fields

             Bit                     Name                                        Description                             Access      Reset
             31      force                              Set to 1 to force the mapping between the 12-bit ID                RW         0x0
                                                        and 3-bit virtual ID N. Set to 0 to allow the 3-bit ID N
                                                        to be dynamically allocated.

         27:16       mid                                The 12-bit ID of the master to remap to 3-bit virtual              RW         0x0
                                                        ID N, where N is the 3-bit ID to use.

         13:12       page                               AWADDR remap to 1st, 2nd, 3rd, or 4th 1GB                          RW         0x0
                                                        memory region.

             8:4     user                               This value is propagated to SCU as AWUSERS.                        RW         0x0



             dynrd
                The Read AXI Master Mapping Register contains the USER, and ADDR page signals mapping values for
                transaction that dynamically remapped to one of the available 3-bit virtual IDs.


                        Module Instance                               Base Address                          Register Address
             acpidmap                                         0xFF707000                       0xFF707028


                   Offset: 0x28
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                        Bit Fields

             31         30      29          28   27      26      25     24      23     22      21    20      19     18          17     16

                                                                        Reserved

             15         14      13          12   11      10      9      8        7     6        5    4        3     2           1      0

             Reserved                page             Reserved                        user                               Reserved
                                  RW 0x0                                             RW 0x0



             dynrd Fields

             Bit                     Name                                        Description                             Access      Reset
         13:12       page                               ARADDR remap to 1st, 2nd, 3rd, or 4th 1GB memory                   RW         0x0
                                                        region.



 Cortex-A9 Microprocessor Unit Subsystem                                                                                    Altera Corporation

         Send Feedback
<!-- p.10-50 (pdf 717) -->
                                                                                                                                        cv_5v4
    10-50         dynwr                                                                                                              2020.02.28

            Bit                     Name                                        Description                             Access      Reset
            8:4      user                              This value is propagated to SCU as ARUSERS.                        RW         0x0



            dynwr
               The Write AXI Master Mapping Register contains the USER, and ADDR page signals mapping values for
               transaction that dynamically remapped to one of the available 3-bit virtual IDs.


                       Module Instance                               Base Address                          Register Address
            acpidmap                                         0xFF707000                       0xFF70702C


                  Offset: 0x2C
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                       Bit Fields

            31         30      29          28   27      26      25     24      23     22      21     20     19     18          17     16

                                                                       Reserved

            15         14      13          12   11      10      9      8        7     6        5      4      3      2          1      0

            Reserved                page             Reserved                        user                               Reserved
                                 RW 0x0                                             RW 0x0



            dynwr Fields

            Bit                     Name                                        Description                             Access      Reset
        13:12        page                              AWADDR remap to 1st, 2nd, 3rd, or 4th 1GB                          RW         0x0
                                                       memory region.

            8:4      user                              This value is propagated to SCU as AWUSERS.                        RW         0x0



            vid2rd_s
                The Read AXI Master Mapping Status Register contains the configured USER, ADDR page, and ID signals
                mapping values for particular transaction with 12-bit ID which locks the fixed 3-bit virtual ID.


                       Module Instance                               Base Address                          Register Address
            acpidmap                                         0xFF707000                       0xFF707030


                  Offset: 0x30


Altera Corporation                                                                                 Cortex-A9 Microprocessor Unit Subsystem

                                                                                                                           Send Feedback
<!-- p.10-51 (pdf 718) -->
cv_5v4
2020.02.28                                                                                                           vid2wr_s        10-51

                   Access: RO
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                        Bit Fields

             31         30      29          28   27      26      25     24      23     22       21    20     19     18          17     16

         force               Reserved                                                         mid
        RO 0x1                                                                               RO 0x4

             15         14      13          12   11      10      9      8        7     6        5     4       3     2           1      0

             Reserved                page             Reserved                        user                               Reserved
                                  RO 0x0                                             RO 0x1



             vid2rd_s Fields

             Bit                     Name                                        Description                             Access      Reset
             31      force                              Set to 1 to force the mapping between the 12-bit ID                RO         0x1
                                                        and 3-bit virtual ID N. Set to 0 to allow the 3-bit ID N
                                                        to be dynamically allocated.

         27:16       mid                                The 12-bit ID of the master to remap to 3-bit virtual              RO         0x4
                                                        ID N, where N is the 3-bit ID to use.

         13:12       page                               ARADDR remap to 1st, 2nd, 3rd, or 4th 1GB memory                   RO         0x0
                                                        region.

             8:4     user                               This value is propagated to SCU as ARUSERS.                        RO         0x1



             vid2wr_s
                 The Write AXI Master Mapping Status Register contains the configured USER, ADDR page, and ID
                 signals mapping values for particular transaction with 12-bit ID which locks the fixed 3-bit virtual ID.


                        Module Instance                               Base Address                          Register Address
             acpidmap                                         0xFF707000                       0xFF707034


                   Offset: 0x34
                   Access: RO
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.




 Cortex-A9 Microprocessor Unit Subsystem                                                                                    Altera Corporation

         Send Feedback
<!-- p.10-52 (pdf 719) -->
                                                                                                                                           cv_5v4
    10-52         vid3rd_s                                                                                                              2020.02.28

                                                                        Bit Fields

            31         30       29          28   27      26      25     24      23     22       21      20     19     18          17     16

        force                Reserved                                                         mid
        RO 0x1                                                                               RO 0x4

            15         14       13          12   11      10      9      8        7     6        5        4      3      2          1      0

            Reserved                 page             Reserved                        user                                 Reserved
                                 RO 0x0                                              RO 0x1



            vid2wr_s Fields

            Bit                      Name                                        Description                               Access      Reset
            31       force                              Set to 1 to force the mapping between the 12-bit ID                  RO         0x1
                                                        and 3-bit virtual ID N. Set to 0 to allow the 3-bit ID N
                                                        to be dynamically allocated.

        27:16        mid                                The 12-bit ID of the master to remap to 3-bit virtual                RO         0x4
                                                        ID N, where N is the 3-bit ID to use.

        13:12        page                               AWADDR remap to 1st, 2nd, 3rd, or 4th 1GB                            RO         0x0
                                                        memory region.

            8:4      user                               This value is propagated to SCU as AWUSERS.                          RO         0x1



            vid3rd_s
                The Read AXI Master Mapping Status Register contains the configured USER, ADDR page, and ID signals
                mapping values for particular transaction with 12-bit ID which locks the fixed 3-bit virtual ID.


                       Module Instance                                Base Address                           Register Address
            acpidmap                                          0xFF707000                       0xFF707038


                  Offset: 0x38
                  Access: RO
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.




Altera Corporation                                                                                    Cortex-A9 Microprocessor Unit Subsystem

                                                                                                                              Send Feedback
<!-- p.10-53 (pdf 720) -->
cv_5v4
2020.02.28                                                                                                           vid3wr_s        10-53

                                                                        Bit Fields

             31         30      29          28   27      26      25     24      23     22       21    20     19     18          17     16

         force               Reserved                                                         mid
        RO 0x0                                                                               RO 0x0

             15         14      13          12   11      10      9      8        7     6        5     4       3     2           1      0

             Reserved                page             Reserved                        user                               Reserved
                                  RO 0x0                                             RO 0x0



             vid3rd_s Fields

             Bit                     Name                                        Description                             Access      Reset
             31      force                              Set to 1 to force the mapping between the 12-bit ID                RO         0x0
                                                        and 3-bit virtual ID N. Set to 0 to allow the 3-bit ID N
                                                        to be dynamically allocated.

         27:16       mid                                The 12-bit ID of the master to remap to 3-bit virtual              RO         0x0
                                                        ID N, where N is the 3-bit ID to use.

         13:12       page                               ARADDR remap to 1st, 2nd, 3rd, or 4th 1GB memory                   RO         0x0
                                                        region.

             8:4     user                               This value is propagated to SCU as ARUSERS.                        RO         0x0



             vid3wr_s
                 The Write AXI Master Mapping Status Register contains the configured USER, ADDR page, and ID
                 signals mapping values for particular transaction with 12-bit ID which locks the fixed 3-bit virtual ID.


                        Module Instance                               Base Address                          Register Address
             acpidmap                                         0xFF707000                       0xFF70703C


                   Offset: 0x3C
                   Access: RO
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.




 Cortex-A9 Microprocessor Unit Subsystem                                                                                    Altera Corporation

         Send Feedback
<!-- p.10-54 (pdf 721) -->
                                                                                                                                           cv_5v4
    10-54         vid4rd_s                                                                                                              2020.02.28

                                                                        Bit Fields

            31         30       29          28   27      26      25     24      23     22       21      20     19     18          17     16

        force                Reserved                                                         mid
        RO 0x0                                                                               RO 0x0

            15         14       13          12   11      10      9      8        7     6        5        4      3      2          1      0

            Reserved                 page             Reserved                        user                                 Reserved
                                 RO 0x0                                              RO 0x0



            vid3wr_s Fields

            Bit                      Name                                        Description                               Access      Reset
            31       force                              Set to 1 to force the mapping between the 12-bit ID                  RO         0x0
                                                        and 3-bit virtual ID N. Set to 0 to allow the 3-bit ID N
                                                        to be dynamically allocated.

        27:16        mid                                The 12-bit ID of the master to remap to 3-bit virtual                RO         0x0
                                                        ID N, where N is the 3-bit ID to use.

        13:12        page                               AWADDR remap to 1st, 2nd, 3rd, or 4th 1GB                            RO         0x0
                                                        memory region.

            8:4      user                               This value is propagated to SCU as AWUSERS.                          RO         0x0



            vid4rd_s
                The Read AXI Master Mapping Status Register contains the configured USER, ADDR page, and ID signals
                mapping values for particular transaction with 12-bit ID which locks the fixed 3-bit virtual ID.


                       Module Instance                                Base Address                           Register Address
            acpidmap                                          0xFF707000                       0xFF707040


                  Offset: 0x40
                  Access: RO
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.




Altera Corporation                                                                                    Cortex-A9 Microprocessor Unit Subsystem

                                                                                                                              Send Feedback
<!-- p.10-55 (pdf 722) -->
cv_5v4
2020.02.28                                                                                                           vid4wr_s        10-55

                                                                        Bit Fields

             31         30      29          28   27      26      25     24      23     22       21    20     19     18          17     16

         force               Reserved                                                         mid
        RO 0x0                                                                               RO 0x0

             15         14      13          12   11      10      9      8        7     6        5     4       3     2           1      0

             Reserved                page             Reserved                        user                               Reserved
                                  RO 0x0                                             RO 0x0



             vid4rd_s Fields

             Bit                     Name                                        Description                             Access      Reset
             31      force                              Set to 1 to force the mapping between the 12-bit ID                RO         0x0
                                                        and 3-bit virtual ID N. Set to 0 to allow the 3-bit ID N
                                                        to be dynamically allocated.

         27:16       mid                                The 12-bit ID of the master to remap to 3-bit virtual              RO         0x0
                                                        ID N, where N is the 3-bit ID to use.

         13:12       page                               ARADDR remap to 1st, 2nd, 3rd, or 4th 1GB memory                   RO         0x0
                                                        region.

             8:4     user                               This value is propagated to SCU as ARUSERS.                        RO         0x0



             vid4wr_s
                 The Write AXI Master Mapping Status Register contains the configured USER, ADDR page, and ID
                 signals mapping values for particular transaction with 12-bit ID which locks the fixed 3-bit virtual ID.


                        Module Instance                               Base Address                          Register Address
             acpidmap                                         0xFF707000                       0xFF707044


                   Offset: 0x44
                   Access: RO
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.




 Cortex-A9 Microprocessor Unit Subsystem                                                                                    Altera Corporation

         Send Feedback
<!-- p.10-56 (pdf 723) -->
                                                                                                                                           cv_5v4
    10-56         vid5rd_s                                                                                                              2020.02.28

                                                                        Bit Fields

            31         30       29          28   27      26      25     24      23     22       21      20     19     18          17     16

        force                Reserved                                                         mid
        RO 0x0                                                                               RO 0x0

            15         14       13          12   11      10      9      8        7     6        5        4      3      2          1      0

            Reserved                 page             Reserved                        user                                 Reserved
                                 RO 0x0                                              RO 0x0



            vid4wr_s Fields

            Bit                      Name                                        Description                               Access      Reset
            31       force                              Set to 1 to force the mapping between the 12-bit ID                  RO         0x0
                                                        and 3-bit virtual ID N. Set to 0 to allow the 3-bit ID N
                                                        to be dynamically allocated.

        27:16        mid                                The 12-bit ID of the master to remap to 3-bit virtual                RO         0x0
                                                        ID N, where N is the 3-bit ID to use.

        13:12        page                               AWADDR remap to 1st, 2nd, 3rd, or 4th 1GB                            RO         0x0
                                                        memory region.

            8:4      user                               This value is propagated to SCU as AWUSERS.                          RO         0x0



            vid5rd_s
                The Read AXI Master Mapping Status Register contains the configured USER, ADDR page, and ID signals
                mapping values for particular transaction with 12-bit ID which locks the fixed 3-bit virtual ID.


                       Module Instance                                Base Address                           Register Address
            acpidmap                                          0xFF707000                       0xFF707048


                  Offset: 0x48
                  Access: RO
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.




Altera Corporation                                                                                    Cortex-A9 Microprocessor Unit Subsystem

                                                                                                                              Send Feedback
<!-- p.10-57 (pdf 724) -->
cv_5v4
2020.02.28                                                                                                           vid5wr_s        10-57

                                                                        Bit Fields

             31         30      29          28   27      26      25     24      23     22       21    20     19     18          17     16

         force               Reserved                                                         mid
        RO 0x0                                                                               RO 0x0

             15         14      13          12   11      10      9      8        7     6        5     4       3     2           1      0

             Reserved                page             Reserved                        user                               Reserved
                                  RO 0x0                                             RO 0x0



             vid5rd_s Fields

             Bit                     Name                                        Description                             Access      Reset
             31      force                              Set to 1 to force the mapping between the 12-bit ID                RO         0x0
                                                        and 3-bit virtual ID N. Set to 0 to allow the 3-bit ID N
                                                        to be dynamically allocated.

         27:16       mid                                The 12-bit ID of the master to remap to 3-bit virtual              RO         0x0
                                                        ID N, where N is the 3-bit ID to use.

         13:12       page                               ARADDR remap to 1st, 2nd, 3rd, or 4th 1GB memory                   RO         0x0
                                                        region.

             8:4     user                               This value is propagated to SCU as ARUSERS.                        RO         0x0



             vid5wr_s
                 The Write AXI Master Mapping Status Register contains the configured USER, ADDR page, and ID
                 signals mapping values for particular transaction with 12-bit ID which locks the fixed 3-bit virtual ID.


                        Module Instance                               Base Address                          Register Address
             acpidmap                                         0xFF707000                       0xFF70704C


                   Offset: 0x4C
                   Access: RO
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.




 Cortex-A9 Microprocessor Unit Subsystem                                                                                    Altera Corporation

         Send Feedback
<!-- p.10-58 (pdf 725) -->
                                                                                                                                           cv_5v4
    10-58         vid6rd_s                                                                                                              2020.02.28

                                                                        Bit Fields

            31         30       29          28   27      26      25     24      23     22       21      20     19     18          17     16

        force                Reserved                                                         mid
        RO 0x0                                                                               RO 0x0

            15         14       13          12   11      10      9      8        7     6        5        4      3      2          1      0

            Reserved                 page             Reserved                        user                                 Reserved
                                 RO 0x0                                              RO 0x0



            vid5wr_s Fields

            Bit                      Name                                        Description                               Access      Reset
            31       force                              Set to 1 to force the mapping between the 12-bit ID                  RO         0x0
                                                        and 3-bit virtual ID N. Set to 0 to allow the 3-bit ID N
                                                        to be dynamically allocated.

        27:16        mid                                The 12-bit ID of the master to remap to 3-bit virtual                RO         0x0
                                                        ID N, where N is the 3-bit ID to use.

        13:12        page                               AWADDR remap to 1st, 2nd, 3rd, or 4th 1GB                            RO         0x0
                                                        memory region.

            8:4      user                               This value is propagated to SCU as AWUSERS.                          RO         0x0



            vid6rd_s
                The Read AXI Master Mapping Status Register contains the configured USER, ADDR page, and ID signals
                mapping values for particular transaction with 12-bit ID which locks the fixed 3-bit virtual ID.


                       Module Instance                                Base Address                           Register Address
            acpidmap                                          0xFF707000                       0xFF707050


                  Offset: 0x50
                  Access: RO
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.




Altera Corporation                                                                                    Cortex-A9 Microprocessor Unit Subsystem

                                                                                                                              Send Feedback
<!-- p.10-59 (pdf 726) -->
cv_5v4
2020.02.28                                                                                                           vid6wr_s        10-59

                                                                        Bit Fields

             31         30      29          28   27      26      25     24      23     22       21    20     19     18          17     16

         force               Reserved                                                         mid
        RO 0x0                                                                               RO 0x0

             15         14      13          12   11      10      9      8        7     6        5     4       3     2           1      0

             Reserved                page             Reserved                        user                               Reserved
                                  RO 0x0                                             RO 0x0



             vid6rd_s Fields

             Bit                     Name                                        Description                             Access      Reset
             31      force                              Set to 1 to force the mapping between the 12-bit ID                RO         0x0
                                                        and 3-bit virtual ID N. Set to 0 to allow the 3-bit ID N
                                                        to be dynamically allocated.

         27:16       mid                                The 12-bit ID of the master to remap to 3-bit virtual              RO         0x0
                                                        ID N, where N is the 3-bit ID to use.

         13:12       page                               ARADDR remap to 1st, 2nd, 3rd, or 4th 1GB memory                   RO         0x0
                                                        region.

             8:4     user                               This value is propagated to SCU as ARUSERS.                        RO         0x0



             vid6wr_s
                 The Write AXI Master Mapping Status Register contains the configured USER, ADDR page, and ID
                 signals mapping values for particular transaction with 12-bit ID which locks the fixed 3-bit virtual ID.


                        Module Instance                               Base Address                          Register Address
             acpidmap                                         0xFF707000                       0xFF707054


                   Offset: 0x54
                   Access: RO
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.




 Cortex-A9 Microprocessor Unit Subsystem                                                                                    Altera Corporation

         Send Feedback
<!-- p.10-60 (pdf 727) -->
                                                                                                                                          cv_5v4
    10-60         dynrd_s                                                                                                              2020.02.28

                                                                       Bit Fields

            31         30      29          28   27      26      25     24      23     22       21      20     19     18          17     16

        force               Reserved                                                         mid
        RO 0x0                                                                              RO 0x0

            15         14      13          12   11      10      9      8        7     6        5        4      3      2          1      0

            Reserved                page             Reserved                        user                                 Reserved
                                 RO 0x0                                             RO 0x0



            vid6wr_s Fields

            Bit                     Name                                        Description                               Access      Reset
            31       force                             Set to 1 to force the mapping between the 12-bit ID                  RO         0x0
                                                       and 3-bit virtual ID N. Set to 0 to allow the 3-bit ID N
                                                       to be dynamically allocated.

        27:16        mid                               The 12-bit ID of the master to remap to 3-bit virtual                RO         0x0
                                                       ID N, where N is the 3-bit ID to use.

        13:12        page                              AWADDR remap to 1st, 2nd, 3rd, or 4th 1GB                            RO         0x0
                                                       memory region.

            8:4      user                              This value is propagated to SCU as AWUSERS.                          RO         0x0



            dynrd_s
               The Read AXI Master Mapping Status Register contains the configured USER, and ADDR page signals
               mapping values for transaction that dynamically remapped to one of the available 3-bit virtual IDs.


                       Module Instance                               Base Address                           Register Address
            acpidmap                                         0xFF707000                       0xFF707058


                  Offset: 0x58
                  Access: RO
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.




Altera Corporation                                                                                   Cortex-A9 Microprocessor Unit Subsystem

                                                                                                                             Send Feedback
<!-- p.10-61 (pdf 728) -->
cv_5v4
2020.02.28                                                                                                              dynwr_s      10-61

                                                                        Bit Fields

             31         30      29          28   27      26      25     24      23     22      21    20      19     18          17     16

                                                                        Reserved

             15         14      13          12   11      10      9      8        7     6        5    4        3     2           1      0

             Reserved                page             Reserved                        user                               Reserved
                                  RO 0x0                                             RO 0x0



             dynrd_s Fields

             Bit                     Name                                        Description                             Access      Reset
         13:12       page                               ARADDR remap to 1st, 2nd, 3rd, or 4th 1GB memory                   RO         0x0
                                                        region.

             8:4     user                               This value is propagated to SCU as ARUSERS.                        RO         0x0



             dynwr_s
                The Write AXI Master Mapping Status Register contains the configured USER, and ADDR page signals
                mapping values for transaction that dynamically remapped to one of the available 3-bit virtual IDs.


                        Module Instance                               Base Address                          Register Address
             acpidmap                                         0xFF707000                       0xFF70705C


                   Offset: 0x5C
                   Access: RO
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                        Bit Fields

             31         30      29          28   27      26      25     24      23     22      21    20      19     18          17     16

                                                                        Reserved

             15         14      13          12   11      10      9      8        7     6        5    4        3     2           1      0

             Reserved                page             Reserved                        user                               Reserved
                                  RO 0x0                                             RO 0x0




 Cortex-A9 Microprocessor Unit Subsystem                                                                                    Altera Corporation

         Send Feedback
<!-- p.10-62 (pdf 729) -->
                                                                                                                        cv_5v4
    10-62         L2 Cache                                                                                           2020.02.28

            dynwr_s Fields

            Bit                 Name                                 Description                         Access     Reset
        13:12         page                       AWADDR remap to 1st, 2nd, 3rd, or 4th 1GB                 RO        0x0
                                                 memory region.

            8:4       user                       This value is propagated to SCU as AWUSERS.               RO        0x0




      L2 Cache
                  The MPU subsystem includes a secondary 512 KB L2 shared, unified cache memory.

      Functional Description
                  The L2 cache is much larger than the L1 cache. The L2 cache has significantly lower latency than external
                  memory. The L2 cache is up to eight-way associative, configurable down to one-way (direct mapped). Like
                  the L1 cache, the L2 cache can be locked by cache line, locked by way, or locked by master (CPU and ACP
                  masters).
                  The L2 cache implements error correction codes (ECCs) and ECC error reporting. The cache can report a
                  number of events to the processor and operating system.

                  Related Information
                  Cortex-A9 MPU Subsystem Register Implementation on page 10-71
                  For more information regarding the L2 Cache Controller Address Map, refer to the Cortex-A9 MPU
                  Subsystem Register Implementation section.

      Cache Controller Configuration
                  The L2 cache consists of the Arm L2C-310 L2 cache controller configured as follows:
                  •   512 KB total memory
                  •   Eight-way associativity
                  •   Physically addressed, physically tagged
                  •   Line length of 32 bytes
                  •   Critical first word linefills
                  •   Support for all AXI cache modes
                    • Write-through
                    • Write-back
                    • Read allocate
                    • Write allocate
                    • Read and write allocate
                  • Single event upset (SEU) protection
                    • Parity on Tag RAM
                    • ECC on L2 Data RAM
                  • Two slave ports mastered by the SCU



Altera Corporation                                                                    Cortex-A9 Microprocessor Unit Subsystem

                                                                                                            Send Feedback
<!-- p.10-63 (pdf 730) -->
cv_5v4
2020.02.28                                                                                    Implementation Details     10-63

                 • Two master ports connected to the following slave ports:
                   • SDRAM controller, 64-bit slave port width
                   • L3 interconnect, 64-bit slave port width
                 • Cache lockdown capabilities as follows:
                   • Line lockdown
                   • Lockdown by way
                   • Lockdown by master (both processors and ACP masters)
                 • TrustZone support
                 • Cache event monitoring
                 Related Information
                 • L2 Cache Event Monitoring on page 10-64
                 • System Manager on page 6-1
                   For more information about SEU errors, refer to the System Manager chapter.
                 • Arm Infocenter
                   For more information about AXI user sideband signals, refer to the CoreLink Level 2 Cache Controller
                   L2C-310 Technical Reference Manual, which you can download from the Arm Infocenter website.

             Implementation Details
                 The following table shows the parameter settings for the cache controller.

      Table 10-10: Cache Controller Configuration

                                 Feature                                                      Meaning

             Cache way size                                        64 KB

             Number of cache ways                                  8 ways

             Tag RAM write latency                                 1

             Tag RAM read latency                                  1

             Tag RAM setup latency                                 1

             Data RAM write latency                                1

             Data RAM read latency                                 2

             Data RAM setup latency                                1

             Parity logic                                          Parity logic enabled

             Lockdown by master                                    Lockdown by master enabled

             Lockdown by line                                      Lockdown by line enabled



 Cortex-A9 Microprocessor Unit Subsystem                                                                        Altera Corporation

         Send Feedback
<!-- p.10-64 (pdf 731) -->
                                                                                                                          cv_5v4
    10-64        L2 Cache Event Monitoring                                                                             2020.02.28

                                  Feature                                                 Meaning

            AXI ID width on slave ports                           6 AXI ID bits on slave ports

            Address filtering                                     Address filtering logic enabled

            Speculative read                                      Logic for supporting speculative read enabled

            Presence of ARUSERMx and AWUSERMx sideband Sideband signals enabled
            signals


                 Related Information
                 Arm Infocenter
                 For further information about cache controller configurable options, refer to the CoreLink Level 2 Cache
                 Controller L2C-310 Technical Reference Manual, available on the Arm Infocenter website.

            L2 Cache Event Monitoring
                 The L2 cache supports the built-in cache event monitoring signals shown in the table below. The L2 cache
                 can count two of the events at any one time.

      Table 10-11: L2 Cache Events

                                   Event                                                 Description

            CO                                                    Eviction (cast out) of a line from the L2 cache.

            DRHIT                                                 Data read hit in the L2 cache.

            DRREQ                                                 Data read lookup to the L2 cache. Subsequently
                                                                  results in a hit or miss.

            DWHIT                                                 Data write hit in the L2 cache.

            DWREQ                                                 Data write lookup to the L2 cache. Subsequently
                                                                  results in a hit or miss.

            DWTREQ                                                Data write lookup to the L2 cache with
                                                                  write-through attribute. Subsequently results in a hit
                                                                  or miss.

            EPFALLOC                                              Prefetch hint allocated into the L2 cache.

            EPFHIT                                                Prefetch hint hits in the L2 cache.

            EPFRCVDS0                                             Prefetch hint received by slave port S0.




Altera Corporation                                                                    Cortex-A9 Microprocessor Unit Subsystem

                                                                                                               Send Feedback
<!-- p.10-65 (pdf 732) -->
cv_5v4
2020.02.28                                                                            Single Event Upset Protection     10-65


                                   Event                                                   Description

             EPFRCVDS1                                              Prefetch hint received by slave port S1.

             IPFALLOC                                               Allocation of a prefetch generated by L2 cache
                                                                    controller into the L2 cache.

             IRHIT                                                  Instruction read hit in the L2 cache.

             IRREQ                                                  Instruction read lookup to the L2 cache.
                                                                    Subsequently results in a hit or miss.

             SPNIDEN                                                Secure privileged non-invasive debug enable.

             SRCONFS0                                               Speculative read confirmed in slave port S0.

             SRCONFS1                                               Speculative read confirmed in slave port S1.

             SRRCVDS0                                               Speculative read received by slave port S0.

             SRRCVDS1                                               Speculative read received by slave port S1.

             WA                                                     Allocation into the L2 cache caused by a write (with
                                                                    write-allocate attribute) miss.


                  In addition, the L2 cache events can be captured and timestamped using dedicated debugging circuitry.

                  Related Information
                  Arm Infocenter
                  For more information about L2 event capture, refer to the Debug chapter of the Cortex-A9 MPCore
                  Technical Reference Manual, available on the Arm Infocenter website.

      Single Event Upset Protection
                  The L2 cache has the option of using ECCs to protect against Single Event Upset (SEU) errors in the cache
                  RAM.
                  The L2 cache has two types of protection:
                  • The L2 cache tag RAMs are protected by parity.
                  • The L2 cache data RAMs are protected using single error correction, double error detection (SECDED)
                    ECC Hamming code.
                  Enabling ECCs does not affect the performance of the L2 cache. The ECC bits are calculated only for
                  writes to the data RAM that are 64 bits wide (8 bytes, or one-quarter of the cache line length). The ECC
                  logic does not perform a read-modify-write when calculating the ECC bits.




 Cortex-A9 Microprocessor Unit Subsystem                                                                       Altera Corporation

         Send Feedback
<!-- p.10-66 (pdf 733) -->
                                                                                                                         cv_5v4
    10-66      L2 Cache Parity                                                                                        2020.02.28

               The ECC protection bits are not valid in the following cases:
               • Data is written that is not 64-bit aligned in memory
               • Data is written that is less than 64 bits in width
               In these cases the Byte Write Error interrupt is asserted. Cache data is still written when such an error
               occurs. However, the ECC error detection and correction continues to function. Therefore, the cache data
               is likely to be incorrect on subsequent reads.
               To use ECCs, the software and system must meet the following requirements:
               • L1 and L2 cache must be configured as write-back and write-allocate for any cacheable memory region
               • Level 3 interconnect masters using the ACP must only perform the following types of data writes:
                     • 64-bit aligned in memory
                     • 64-bit wide accesses
                     Note that system interconnect masters can include masters in the FPGA accessing the FPGA-to-HPS
                     bridge.
               If a correctable ECC error occurs, the ECC corrects the read data in parallel to asserting a correctable
               error signal on the AXI bus. If an uncorrectable error occurs in the L2 cache, the uncorrected data remains
               in the L2 cache and an AXI slave error (SLVERR) is sent to the L1 memory system. In addition, interrupts
               can be enabled for correctable and uncorrectable ECC errors through the GIC.

               Related Information
               System Manager on page 6-1
               For more information about SEU errors, refer to the System Manager chapter.

      L2 Cache Parity
               Because the L2 data RAM is ECC-protected, parity checking on the data RAM is not required. However,
               because the tag RAM is not ECC protected, it requires parity checking. Because parity cannot be
               configured independently, parity checking for both the data RAM and tag RAM must be enabled.
               Ideally, parity should be enabled before the L2 cache is enabled. If the cache is already enabled, you must
               clean the cache and disable it before parity is enabled. After enabling parity, the cache is invalidated and
               enabled. To enable parity:
               1. Set the Parity_on bit in the L2 Auxiliary Control register.
               2. Invalidate the L2 cache through the Cache Maintenance Operations registers.
               3. Enable the cache through the L2_Cache_enable bit of the L2 Control register.
               Note: If you would like the parity errors to be reported you must enable the parity interrupts in the L2
                     Interrupt Mask register along with the corresponding interrupts in the general interrupt
                     controller (GIC).
               Refer to the Arm Infocenter website for more information regarding L2 cache registers and programming.

            Parity Error Handling
               If a parity error occurs in the tag or data RAM during AXI read transactions, a SLVERR response is
               reported through the event bus and interrupt signals. If a parity error occurs on tag or data RAM during
               AXI write transactions, a SLVERR response is reported back through a SLVERRINTR interrupt signal. For
               cache maintenance operations, if a parity error occurs on tag or data RAM, the error is reported back


Altera Corporation                                                                     Cortex-A9 Microprocessor Unit Subsystem

                                                                                                             Send Feedback
<!-- p.10-67 (pdf 734) -->
cv_5v4
2020.02.28                                                                          L2 Cache Lockdown Capabilities        10-67

                  through the interrupt lines only. In addition, the L2 Cache cannot refill a line from external memory due
                  to a parity error.
                  Related Information
                  Arm Infocenter

      L2 Cache Lockdown Capabilities
                  The L2 cache has three methods to lock data in the cache RAMs:
                  • Lockdown by line—Used to lock lines in the cache. This is commonly used for loading critical sections
                    of software into the cache temporarily.
                  • Lockdown by way—Allows any or all of the eight cache ways to be locked. This is commonly used for
                    loading critical data or code into the cache.
                  • Lockdown by master—Allows cache ways to be dedicated to a single master port. This allows a large
                    cache to look like smaller caches to multiple master ports. The L2 cache can be mastered by CPU0,
                    CPU1, or the six ACP masters, for a total of eight possible master ports.

                  Related Information
                  Arm Infocenter
                  For more information about L2 cache lockdown capabilities, refer to “Cache operation” in the Functional
                  Overview chapter of the CoreLink Level 2 Cache Controller L2C-310 Technical Reference Manual, available
                  on the Arm Infocenter website.

      L2 Cache Event Monitoring
                  The L2 cache supports the built-in cache event monitoring signals shown in the table below. The L2 cache
                  can count two of the events at any one time.

      Table 10-12: L2 Cache Events

                                   Event                                                   Description

             CO                                                     Eviction (cast out) of a line from the L2 cache.

             DRHIT                                                  Data read hit in the L2 cache.

             DRREQ                                                  Data read lookup to the L2 cache. Subsequently
                                                                    results in a hit or miss.

             DWHIT                                                  Data write hit in the L2 cache.

             DWREQ                                                  Data write lookup to the L2 cache. Subsequently
                                                                    results in a hit or miss.

             DWTREQ                                                 Data write lookup to the L2 cache with
                                                                    write-through attribute. Subsequently results in a hit
                                                                    or miss.

             EPFALLOC                                               Prefetch hint allocated into the L2 cache.

 Cortex-A9 Microprocessor Unit Subsystem                                                                         Altera Corporation

         Send Feedback
<!-- p.10-68 (pdf 735) -->
                                                                                                                        cv_5v4
    10-68        L2 Cache Address Filtering                                                                          2020.02.28

                                    Event                                                Description

            EPFHIT                                                Prefetch hint hits in the L2 cache.

            EPFRCVDS0                                             Prefetch hint received by slave port S0.

            EPFRCVDS1                                             Prefetch hint received by slave port S1.

            IPFALLOC                                              Allocation of a prefetch generated by L2 cache
                                                                  controller into the L2 cache.

            IRHIT                                                 Instruction read hit in the L2 cache.

            IRREQ                                                 Instruction read lookup to the L2 cache.
                                                                  Subsequently results in a hit or miss.

            SPNIDEN                                               Secure privileged non-invasive debug enable.

            SRCONFS0                                              Speculative read confirmed in slave port S0.

            SRCONFS1                                              Speculative read confirmed in slave port S1.

            SRRCVDS0                                              Speculative read received by slave port S0.

            SRRCVDS1                                              Speculative read received by slave port S1.

            WA                                                    Allocation into the L2 cache caused by a write (with
                                                                  write-allocate attribute) miss.


                 In addition, the L2 cache events can be captured and timestamped using dedicated debugging circuitry.

                 Related Information
                 Arm Infocenter
                 For more information about L2 event capture, refer to the Debug chapter of the Cortex-A9 MPCore
                 Technical Reference Manual, available on the Arm Infocenter website.

      L2 Cache Address Filtering
                 The L2 cache can access either the system interconnect fabric or the SDRAM. The L2 cache address
                 filtering determines how much address space is allocated to the HPS-to-FPGA bridge and how much is
                 allocated to SDRAM, depending on the configuration of the memory management unit.

                 Related Information
                 • Cortex-A9 MPU Subsystem with System Interconnect on page 10-2
                 • Memory Management Unit on page 10-9
                   Information about how the address space is set based on L2 cache address filtering.




Altera Corporation                                                                    Cortex-A9 Microprocessor Unit Subsystem

                                                                                                             Send Feedback
<!-- p.10-69 (pdf 736) -->
cv_5v4
2020.02.28                                                                                           Cache Latency      10-69

      Cache Latency
                 Latency for cache hits and misses varies.
                 The latency for an L1 cache hit is 1 clock. The latency for an L1 cache miss and L2 cache hit is 6 clocks best
                 case. Latency in the L2 cache can vary depending on other operations in the L2. Parity and ECC settings
                 have no effect on latency. A single-bit ECC error is corrected during the L2 read, but is not re-written to
                 the L2 RAM.


      CPU Prefetch
                 The Cortex-A9 performs instruction and data prefetches regardless of the state of the MMU.
                 A prefetch occurs when any address that is 4 KB above the current instruction pointer is accessed. The
                 system has been designed to ensure that the system bus does not lock on prefetches. Any prefetches to
                 unmapped memory space produce a decode error on the system interconnect.


      Debugging Modules
                 The MPU subsystem includes debugging resources through Arm CoreSight on-chip debugging and trace.
                 The following functionality is included:
                 • Individual program trace for each processor
                 • Event trace for the Cortex-A9 MPCore
                 • Cross triggering between processors and other HPS debugging features

      Program Trace
                 Each processor has an independent program trace monitor (PTM) that provides real-time instruction flow
                 trace. The PTM is compatible with a number of third-party debugging tools.
                 The PTM provides trace data in a highly compressed format. The trace data includes tags for specific
                 points in the program execution flow, called waypoints. Waypoints are specific events or changes in the
                 program flow.
                 The PTM recognizes and tags the waypoints listed in Table 10-13.

      Table 10-13: Waypoints Supported by the PTM

                                   Type                                         Additional Waypoint Information

             Indirect branches                                      Target address and condition code

             Direct branches                                        Condition code

             Instruction barrier instructions                       —

             Exceptions                                             Location where the exception occurred

             Changes in processor instruction set state             —



 Cortex-A9 Microprocessor Unit Subsystem                                                                       Altera Corporation

         Send Feedback
<!-- p.10-70 (pdf 737) -->
                                                                                                                     cv_5v4
    10-70       Event Trace                                                                                       2020.02.28

                                  Type                                      Additional Waypoint Information

            Changes in processor security state                 —

            Context ID changes                                  —

            Entry to and return from debug state when Halting   —
            debug mode is enabled


                The PTM optionally provides additional information for waypoints, including the following:
                • Processor cycle count between waypoints
                • Global timestamp values
                • Target addresses for direct branches

                Related Information
                • CoreSight Debug and Trace on page 11-1
                • Arm Infocenter
                  For more information about the PTM, refer to the CoreSight PTM-A9 Technical Reference Manual,
                  available on the Arm Infocenter website.

      Event Trace
                Events from each processor can be used as inputs to the PTM. The PTM can use these events as trace and
                trigger conditions.

                Related Information
                • Performance Monitoring Unit on page 10-12
                • Arm Infocenter
                  For more information about the trigger and trace capabilities, refer to the CoreSight PTM-A9
                  Technical Reference Manual, Revision r1p0, available on the Arm Infocenter website.

      Cross-Triggering
                The PTM can export trigger events and perform actions on trigger inputs. The cross-trigger signals
                interface with other HPS debugging components including the FPGA fabric. Also, a breakpoint in one
                processor can trigger a break in the other.

                Related Information
                CoreSight Debug and Trace on page 11-1
                For detailed information about cross-triggering and about debugging hardware in the MPU, refer to the
                CoreSight Debug and Trace chapter.




Altera Corporation                                                                 Cortex-A9 Microprocessor Unit Subsystem

                                                                                                         Send Feedback
<!-- p.10-71 (pdf 738) -->
cv_5v4
2020.02.28                                                                                                 Clocks     10-71



      Clocks
                Four synchronous clocks and two debug clocks are provided to the MPU subsystem.

      Table 10-14: MPU Subsystem Clocks

                          System Clock Name                                                Use

             mpu_clk                                             Main clock for the MPU subsystem

             mpu_periph_clk                                      Clock for peripherals inside the MPU subsystem

             mpu_l2_ram_clk                                      Clock for the L2 cache and Accelerator Coherency
                                                                 Port (ACP) ID mapper

             l4_mp_clk                                           Clock for the ACP ID mapper control slave

             dbg_at_clk                                          Trace bus clock

             dbg_clk                                             Debug clock


                Related Information
                Clock Manager on page 3-1


      Cortex-A9 MPU Subsystem Register Implementation
                The following configurations are available through registers in the Cortex-A9 subsystem:
                • All processor-related controls, including the MMU and L1 caches, are controlled using the
                  Coprocessor 15 (CP15) registers of each individual processor.
                • All SCU registers, including control for the timers and GIC, are memory mapped.
                • All L2 cache registers are memory-mapped.
                Related Information
                Arm Infocenter
                For detailed definitions of the registers for the Cortex-A9 MPU subsystem, refer to the Cortex-A9 MPCore
                Technical Reference Manual, Revision r3p0 and the CoreLink Level 2 Cache Controller L2C-310 Technical
                Reference Manual, Revision r3p3, available on the Arm Infocenter website.




 Cortex-A9 Microprocessor Unit Subsystem                                                                     Altera Corporation

         Send Feedback
<!-- p.10-72 (pdf 739) -->
                                                                                                                    cv_5v4
    10-72       Cortex-A9 MPU Subsystem Address Map                                                              2020.02.28

      Cortex-A9 MPU Subsystem Address Map
                The Cortex-A9 MPU subsystem registers reside within the address range from 0xFFFEC000 to
                0xFFFEEFFF.

      Table 10-15: MPU Module Address Range
              Module Instance                   Start Address                           End Address

            MPU                      0xFFFEC000                          0xFFFEEFFF



      Table 10-16: Cortex-A9 MPU Submodule Register Space
         Submodule Instance            Description              Start Address                 End Address

            SCU                  This address space is   0xFFFEC000              0xFFFEC0FF
                                 allocated for the Snoop
                                 Control Unit registers.

            GIC                  This address space is    0xFFFEC100             0xFFFEC1FF
                                 allocated for the
                                 Generic Interrupt
                                 Controller (GIC)
                                 registers.

            Global Timer         This address space is    0xFFFC200              0xFFFEC2FF
                                 allocated for the Global
                                 Timer registers.

            Reserved             This address space is    0xFFFEC300             0xFFFEC5FF
                                 reserved.

            Private Timers and   This is the address      0xFFFEC600             0xFFFEC6FF
            Watchdog Timers      space is allocated for
                                 private timer and
                                 watchdog timer
                                 registers.

            Reserved             This address space is    0xFFFEC700             0xFFFEC7FF
                                 reserved.
                                 Note: Any access to
                                       this region
                                       causes a
                                       SLVERR abort
                                       exception.

            Interrupt Distrib‐   This address space is    0xFFFED000             0xFFFEDFFF
            utor                 allocated for the
                                 interrupt distributor
                                 registers.

            Reserved             This address space is    0xFFFEE000             0xFFFEEFFF
                                 reserved.




Altera Corporation                                                                Cortex-A9 Microprocessor Unit Subsystem

                                                                                                        Send Feedback
<!-- p.10-73 (pdf 740) -->
cv_5v4
2020.02.28                                                                      L2 Cache Controller Address Map     10-73

                Related Information
                Cortex-A9 MPCore Technical Reference Manual
                For more information about the use of the MPU address space, refer to the Cortex-A9 MPCore Technical
                Reference Manual, available on the Arm Infocenter website.

      L2 Cache Controller Address Map
                The register space for the L2 cache controller ranges from 0xFFEF000 to 0xFFFEFFFF.

      Table 10-17: MPU L2 Cache Controller Address Range
                Module Instance                           Start Address                             End Address

             MPUL2                         0xFFFEF000                                    0xFFFEFFFF



      Table 10-18: MPU L2 Cache Controller Register Range
              Register Group            Description             Start Address                    End Address

             Cache ID and Cache This address space is     0xFFFEF000                0xFFFEF0FF
             Type               allocated for the cache
                                ID and cache type
                                registers.

             Control              This is the address     0xFFFEF100                0xFFFEF1FF
                                  space for the cache
                                  control registers.

             Interrupt/Counter    This address space is   0xFFFEF200                0xFFFEF2FF
             Control              allocated for the
                                  Interrupt/Counter
                                  control registers.

             Reserved             This address space is   0xFFFEF300                0xFFFEF6FF
                                  reserved.

             Cache Maintenance This is the address        0xFFFEF700                0xFFFEF7FF
             Operations        space is allocated for
                               the cache maintenance
                               operation registers.

             Reserved             This address space is   0xFFFEF800                0xFFFEF8FF
                                  reserved.

             Cache Lockdown       This address space is   0xFFFEF900                0xFFFEF9FF
                                  allocated for cache
                                  lockdown registers.

             Reserved             This address space is   0xFFFEFA00                0xFFFEFBFF
                                  reserved.




 Cortex-A9 Microprocessor Unit Subsystem                                                                   Altera Corporation

         Send Feedback
<!-- p.10-74 (pdf 741) -->
                                                                                                                      cv_5v4
    10-74       L2 Cache Controller Address Map                                                                    2020.02.28

             Register Group              Description            Start Address                    End Address

            Address Filtering      This address space is   0xFFFEFC00               0xFFFEFCFF
                                   allocated for address
                                   filtering registers.

            Reserved               This address space is   0xFFFEFD00               0xFFFEFEFF
                                   reserved.

            Debug, Prefetch,       This address space is   0xFFFEFF00               0xFFFEFFFF
            Power                  allocated for debug,
                                   prefetch and power
                                   registers.


                Related Information
                Cortex-A9 MPCore Technical Reference Manual
                For more information about the use of the L2 Cache Controller address space, refer to the Cortex-A9
                MPCore Technical Reference Manual, available on the Arm Infocenter website.




Altera Corporation                                                                  Cortex-A9 Microprocessor Unit Subsystem

                                                                                                          Send Feedback
