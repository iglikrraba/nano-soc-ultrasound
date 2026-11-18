<!-- source: cv_5v4.pdf | pdf pages 847-850 | printed pages 13-1 to 13-4 | revision 5v4 (2020.02.28, Quartus Prime 20.1) -->
<!-- cite as: chapter file + printed page, never the PDF page -->

# 13. On-Chip Memory

<!-- no printed page (pdf 847) -->
        2020.02.28
                                                                                                                     On-Chip Memory
                                                                                                                                                                         13
       cv_5v4                       Subscribe                 Send Feedback


                The hard processor system (HPS) contains two types of on-chip memory. The on-chip memory types are:
                • On-chip RAM—The on-chip RAM provides 64 KB of general-purpose RAM
                • Boot ROM—The boot ROM contains the code required to boot the HPS from cold or warm reset
                Both on-chip memories connect to the level 3 (L3) interconnect.
                The hard processor system (HPS) contains on-chip RAM. The on-chip RAM provides 64 KB of general-
                purpose single-port RAM and connects to the level 3 (L3) interconnect.
                Related Information
                • On-Chip RAM on page 13-1
                • Boot ROM on page 13-3


    On-Chip RAM
    Features of the On-Chip RAM
                The on-chip RAM offers the following features:
                •    64-bit slave interface
                •    64 KB of single-ported RAM
                •    Read acceptance of two, write acceptance of two, and a total acceptance of four
                •    Error correction code (ECC) support
                •    High throughput - read or write every clock cycle.

                Related Information
                Clock Manager on page 3-1

    On-Chip RAM Block Diagram and System Integration
                Transfers between memory and the NIC-301 L3 interconnect happen through a 64-bit interface, gated by
                the l3_main_clk interconnect clock. ECC logic detects single-bit, corrected and double-bit, uncorrected
                errors. For memory, read acceptance is two, write acceptance is two, and total acceptance is two with a
                round-robin arbitration.
                The entire RAM is either secure or non-secure. Security is enforced by the NIC-301 L3 interconnect.


     Intel Corporation. All rights reserved. Intel, the Intel logo, Altera, Arria, Cyclone, Enpirion, MAX, Nios, Quartus and Stratix words and logos are trademarks of
     Intel Corporation or its subsidiaries in the U.S. and/or other countries. Intel warrants performance of its FPGA and semiconductor products to current                 ISO
     specifications in accordance with Intel's standard warranty, but reserves the right to make changes to any products and services at any time without notice.        9001:2015
     Intel assumes no responsibility or liability arising out of the application or use of any information, product, or service described herein except as expressly     Registered
     agreed to in writing by Intel. Intel customers are advised to obtain the latest version of device specifications before relying on any published information
     and before placing orders for products or services.
     *Other names and brands may be claimed as the property of others.

www.altera.com
101 Innovation Drive, San Jose, CA 95134
<!-- p.13-2 (pdf 848) -->
                                                                                                                          cv_5v4
    13-2       Functional Description of the On-Chip RAM                                                               2020.02.28

      Figure 13-1: On-Chip RAM Block Diagram


                              NIC-301                                    On-Chip RAM
                          L3 Interconnect                                                       ECC Error Injections
                                                                                                from System Manager
                                                Data Interface
                                       M                             S

                                            ECC Register Interface                              ECC Interrupts
                                                                                                to System Manager



               Note: You must initialize the on-chip RAM before you enable the ECC support to prevent false ECC
                     interrupts triggered by uninitialized bits.

      Functional Description of the On-Chip RAM
               The on-chip RAM uses an 64-bit slave interface. The slave interface supports transfers between memory
               and the NIC-301 L3 interconnect. All reads and writes are serviced in order.

               Related Information
               Clock Manager on page 3-1

      On-Chip RAM Clocks
               The on-chip RAM is driven by the l3_main_clk interconnect clock.
               The on-chip RAM uses an 64-bit slave interface. The slave interface supports transfers between memory
               and the NIC-301 L3 interconnect. All reads and writes are serviced in order.

      On-Chip RAM Resets

      On-Chip RAM Initialization
               You must initialize the on-chip RAM before you enable the ECC. Failure to do so triggers spurious
               interrupts.
               Follow these steps to enable ECC:
               1. Turn on the ECC hardware, but disable the interrupts.
               2. Initialize the SRAM in the NAND.
               3. Clear the ECC event bits, because these bits may have become asserted after Step 1.
               4. Enable the ECC interrupts now that the ECC bits have been set.
               Initialize the on-chip RAM using the following steps:
               •     Disable ECC interrupts
               •     Enable ECC generation
               •     Initialize memory by clearing the contents by writing 0x0 in the address space
               •     Enable ECC interrupts




Altera Corporation                                                                                             On-Chip Memory

                                                                                                               Send Feedback
<!-- p.13-3 (pdf 849) -->
cv_5v4
2020.02.28                                                                                        Boot ROM         13-3

              Related Information
              • On-Chip Memory Address Map and Register Definitions on page 13-4
              • System Manager on page 6-1
                For more information about ECC, refer to the System Manager chapter of the Cyclone V Device
                Handbook.


      Boot ROM
      Features of the Boot ROM
              The boot ROM offers the following features:
              •   32-bit interface
              •   64 KB size
              •   Single-ported ROM
              •   Read acceptance of two
              •   High throughput - read every clock cycle.

              Related Information
              Clock Manager on page 3-1

      Boot ROM Block Diagram and System Integration
              Transfers between memory and the NIC-301 L3 interconnect happen through a 32-bit data interface,
              gated by the l3_main_clk interconnect clock.
              The entire RAM is either secure or nonsecure. Security is enforced by the NIC-301 L3 interconnect.
      Figure 13-2: Boot ROM Block Diagram


                                         NIC-301                               Boot ROM
                                     L3 Interconnect

                                                       Data Interface
                                                  M                      S




      Functional Description of the Boot ROM
              The boot ROM uses an 32-bit slave interface. The slave interface supports transfers between memory and
              the NIC-301 L3 interconnect. All writes return an error response.
              Related Information
              • Clock Manager on page 3-1
              • Booting and Configuration on page 31-1


 On-Chip Memory                                                                                        Altera Corporation

         Send Feedback
<!-- p.13-4 (pdf 850) -->
                                                                                                                        cv_5v4
    13-4       Boot ROM Clocks                                                                                       2020.02.28

      Boot ROM Clocks
               Related Information
               Clock Manager on page 3-1

      Boot ROM Resets
               The boot ROM reset is driven by the boot_rom_rst_n interconnect clock.


      On-Chip Memory Address Map and Register Definitions
               The address map and register definitions for the on-chip memories consist of the following regions:
               • Boot ROM Module
               • On-chip RAM Module
               Related Information
               • On-chip RAM Address Map on page 13-4
               This is the address space allocated to the on-chip RAM. The on-chip RAM can be used by the HPS for
               storing data or user code.
               • Boot ROM Address Map on page 13-4
               This address range is allocated for the boot ROM.
               • Introduction to the Hard Processor System on page 2-1

      On-chip RAM Address Map
               This is the address space allocated to the on-chip RAM. The on-chip RAM can be used by the HPS for
               storing data or user code.

      Table 13-1: On-chip RAM Address Range
              Memory Instance                            Start Address                             End Address
           OCRAM                        0xFFFF0000                                       0xFFFFFFFF



      Boot ROM Address Map
               This address range is allocated for the boot ROM.

      Table 13-2: Boot ROM Address Range
               Module Instance                           Start Address                             End Address
           bootROM                      0xFFFD0000                                       0xFFFDFFFF




Altera Corporation                                                                                        On-Chip Memory

                                                                                                          Send Feedback
