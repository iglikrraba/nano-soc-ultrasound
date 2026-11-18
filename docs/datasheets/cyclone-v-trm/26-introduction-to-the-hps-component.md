<!-- source: cv_5v4.pdf | pdf pages 3418-3421 | printed pages 27-1 to 27-4 | revision 5v4 (2020.02.28, Quartus Prime 20.1) -->
<!-- cite as: chapter file + printed page, never the PDF page -->

# 27. Introduction to the HPS Component

<!-- no printed page (pdf 3418) -->
        2020.02.28
                                                                 Introduction to the HPS Component
                                                                                                                                                                         27
       cv_5v4                       Subscribe                 Send Feedback


                The hard processor system (HPS) component is a wrapper that interfaces logic in the user design to the
                HPS hard logic, simulation models, BFMs, and software handoff files. It instantiates the HPS hard logic in
                the user design; and enables other soft components to interface with the HPS hard logic. The HPS
                component itself has a small footprint in the FPGA fabric, because its only purpose is to enable soft logic
                to connect to the extensive hard logic in the HPS. You can connect soft logic to the HPS.
                After the soft logic is connected to the HPS, Platform Designer (Standard) ensures the following features:
                • Interoperability by adapting Avalon Memory-Mapped (Avalon-MM) interfaces to AXI
                • Handle data width mismatches
                • Clock domain transfer crossing
                This allows you to integrate IP from Intel, 3rd party IP cores, and custom IP cores to the HPS without
                having to create integration logic.
                For a description of the HPS and its integration into the system on a chip (SoC), refer to the Cyclone V
                Device Datasheet.
                For a description of the HPS system architecture and features, refer to the "Introduction to the Hard
                Processor" and the CoreSight Debug and Trace chapters in volume 3 of the Cyclone V Device Handbook.
                For more information about instantiating the HPS component, refer to the Instantiating the HPS
                Component chapter in the Hard Processor System Technical Reference Manual.
                For more information about the HPS component interfaces, refer to the HPS Component Interfaces chapter
                in the Hard Processor System Technical Reference Manual.
                For more information about simulating the HPS component, refer to the Simulating the HPS Component
                chapter in the Hard Processor System Technical Reference Manual.
                Related Information
                •    Intel Cyclone V Device Datasheet
                •    Simulating the HPS Component on page 30-1
                •    HPS Component Interfaces on page 29-1
                •    Instantiating the HPS Component on page 28-1
                •    Introduction to the Hard Processor System on page 2-1
                •    CoreSight Debug and Trace on page 11-1




     Intel Corporation. All rights reserved. Intel, the Intel logo, Altera, Arria, Cyclone, Enpirion, MAX, Nios, Quartus and Stratix words and logos are trademarks of
     Intel Corporation or its subsidiaries in the U.S. and/or other countries. Intel warrants performance of its FPGA and semiconductor products to current                 ISO
     specifications in accordance with Intel's standard warranty, but reserves the right to make changes to any products and services at any time without notice.        9001:2015
     Intel assumes no responsibility or liability arising out of the application or use of any information, product, or service described herein except as expressly     Registered
     agreed to in writing by Intel. Intel customers are advised to obtain the latest version of device specifications before relying on any published information
     and before placing orders for products or services.
     *Other names and brands may be claimed as the property of others.

www.altera.com
101 Innovation Drive, San Jose, CA 95134
<!-- p.27-2 (pdf 3419) -->
                                                                                                                     cv_5v4
    27-2       MPU Subsystem                                                                                      2020.02.28



      MPU Subsystem
               The MPU subsystem features the dual Arm Cortex-A9 MPCore processors.

               Related Information
               Cortex-A9 Microprocessor Unit Subsystem on page 10-1


      Arm CoreSight Debug Components
               The following lists the Arm CoreSight debug components:
               •     Debug Access Port (DAP)
               •     System Trace Macrocell (STM)
               •     Trace Funnel
               •     Embedded Trace FIFO (ETF)
               •     AMBA Trace Bus Replicator (Replicator)
               •     Embedded Trace Router (ETR)
               •     Trace Port Interface Unit (TPIU)
               •     Embedded Cross Trigger (ECT)
               •     Program Trace Macrocell (PTM)

               Related Information
               CoreSight Debug and Trace on page 11-1


      Interconnect
               The interconnect consists of the L3 interconnect, SDRAM L3 interconnect, and level 4 (L4) buses. The L3
               interconnect is a partially-connected switch fabric.
               Related Information
               System Interconnect on page 8-1


      HPS-to-FPGA Interfaces
               The HPS-to-FPGA interfaces provide a variety of communication channels between the HPS and the
               FPGA fabric. The HPS is highly integrated with the FPGA fabric, resulting in thousands of connecting
               signals. Some of the HPS-to-FPGA interfaces include:
               •     FPGA-to-HPS port
               •     HPS-to-FPGA port
               •     Lightweight HPS-to-FPGA port
               •     FPGA-to-SDRAM interface
               Related Information
               HPS-FPGA Bridges on page 9-1




Altera Corporation                                                                      Introduction to the HPS Component

                                                                                                         Send Feedback
<!-- p.27-3 (pdf 3420) -->
cv_5v4
2020.02.28                                                             Memory Controllers      27-3



      Memory Controllers
              The following lists the memory controller peripherals:
              •   SDRAM L3 Interconnect
              •   NAND Flash Controller
              •   Quad SPI Controller
              •   SD/MMC Controller

              Related Information
              •   System Interconnect on page 8-1
              •   SDRAM Controller Subsystem on page 12-1
              •   NAND Flash Controller on page 14-1
              •   SD/MMC Controller on page 15-1
              •   Quad SPI Flash Controller on page 16-1


      Support Peripherals
              The following lists the support peripherals:
              •   Clock Manager
              •   Reset Manager
              •   Timers
              •   Watchdog Timers
              •   Direct Memory Access (DMA) Controller
              •   FPGA Manager
              Related Information
              •   Clock Manager on page 3-1
              •   Reset Manager on page 4-1
              •   FPGA Manager on page 5-1
              •   System Manager on page 6-1
              •   DMA Controller on page 17-1
              •   Timer on page 24-1
              •   Watchdog Timer on page 25-1


      Interface Peripherals
              The following lists the interface peripherals:
              •   Ethernet Media Access Controller
              •   USB 2.0 On-The-Go (OTG) Controllers
              •   I2C Controllers
              •   UART



 Introduction to the HPS Component                                                   Altera Corporation

         Send Feedback
<!-- p.27-4 (pdf 3421) -->
                                                                                                  cv_5v4
    27-4       On-Chip Memories                                                                2020.02.28

               • SPI Master Controllers
               • SPI Slave Controllers
               • GPIO Interfaces

               Related Information
               •     Ethernet Media Access Controller on page 18-1
               •     USB 2.0 OTG Controller on page 19-1
               •     SPI Controller on page 20-1
               •     I2C Controller on page 21-1
               •     UART Controller on page 22-1
               •     General-Purpose I/O Interface on page 23-1


      On-Chip Memories
               The following lists the on-chip memories:
               • On-Chip RAM
               • Boot ROM

               Related Information
               On-Chip Memory on page 13-1




Altera Corporation                                                   Introduction to the HPS Component

                                                                                      Send Feedback
