<!-- source: cv_5v4.pdf | pdf pages 975-1117 | printed pages 15-1 to 15-143 | revision 5v4 (2020.02.28, Quartus Prime 20.1) -->
<!-- cite as: chapter file + printed page, never the PDF page -->

# 15. SD/MMC Controller

<!-- no printed page (pdf 975) -->
        2020.02.28
                                                                                                               SD/MMC Controller
                                                                                                                                                                         15
       cv_5v4                       Subscribe                 Send Feedback


                The hard processor system (HPS) provides a Secure Digital/Multimedia Card (SD/MMC) controller for
                interfacing to external SD and MMC flash cards, secure digital I/O (SDIO) devices, and Consumer
                Electronics Advanced Transport Architecture (CE-ATA) hard drives. The SD/MMC controller enables you
                to store boot images and boot the processor system from the removable flash card. You can also use the
                flash card to expand the on-board storage capacity for larger applications or user data. Other applications
                include interfacing to embedded SD (eSD) and embedded MMC (eMMC) non-removable flash devices.
                The SD/MMC controller is based on the Synopsys DesignWare Mobile Storage Host (SD/MMC controller)
                controller.
                This document refers to SD/SDIO commands, which are documented in detail in the Physical Layer
                Simplified Specification, Version 3.01 and the SDIO Simplified Specification, Version 2.00 described on the
                SD Association website.
                Related Information
                SD Association
                To learn more about how SD technology works, visit the SD Association website (www.sdcard.org).


    Features of the SD/MMC Controller
                The HPS SD/MMC controller offers the following features:
                • Supports HPS boot from mobile storage
                • Supports the following standards or card types:(41)
                  • SD, including eSD—version 3.0
                  • SDIO, including embedded SDIO (eSDIO)—version 3.0
                  • CE-ATA—version 1.1
                • Supports various types of multimedia cards, MMC version 4.41(42)
                  • MMC: 1-bit data bus
                  • Reduced-size MMC (RSMMC): 1-bit and 4-bit data bus
                  • MMCPlus: 1-bit, 4-bit, and optional 8-bit data bus
                  • MMCMobile: 1-bit data bus
                  • Embedded MMC (eMMC): 1-bit, 4-bit, and 8-bit data bus
                • Integrated descriptor-based direct memory access (DMA)
                • Internal 4 KB receive and transmit FIFO buffer



     Intel Corporation. All rights reserved. Intel, the Intel logo, Altera, Arria, Cyclone, Enpirion, MAX, Nios, Quartus and Stratix words and logos are trademarks of
     Intel Corporation or its subsidiaries in the U.S. and/or other countries. Intel warrants performance of its FPGA and semiconductor products to current                 ISO
     specifications in accordance with Intel's standard warranty, but reserves the right to make changes to any products and services at any time without notice.        9001:2015
     Intel assumes no responsibility or liability arising out of the application or use of any information, product, or service described herein except as expressly     Registered
     agreed to in writing by Intel. Intel customers are advised to obtain the latest version of device specifications before relying on any published information
     and before placing orders for products or services.
     *Other names and brands may be claimed as the property of others.

www.altera.com
101 Innovation Drive, San Jose, CA 95134
<!-- p.15-2 (pdf 976) -->
                                                                                                                                      cv_5v4
    15-2            SD Card Support Matrix                                                                                         2020.02.28

              Unsupported Features
                    • Card Detect is only supported on interfaces routed via the FPGA fabric. The Card Detect Interface
                      signals are not included if the interface is pinned out to HPS I/O.
                    • The SD/MMC controller does not directly support voltage switching, card interrupts, or back-end
                      power control of eSDIO card devices. However, you can connect these signals to general-purpose I/Os
                      (GPIOs).
                    • The SD/MMC controller does not contain a reset output as part of the external card interface. To reset
                      the flash card device, consider using a general purpose output pin.
                    Related Information
                    • MMC Support Matrix on page 15-3
                      For more information on what is supported, refer to the MMC Support Matrix table.
                    • Supported Flash Devices for Cyclone V and Arria V SoC
                      For more information, refer to the supported SD/SDHC/SDXC/MMC/eMMC flash devices section on
                      this page.

      SD Card Support Matrix

      Table 15-1: SD Card Support Matrix
                                                                                           Bus Speed Modes Supported
                                   Voltages            Bus Modes
                                 Supported(43)         Supported                Default    High Speed         SDR12           SDR25(44)
         Device Card
                                                                                Speed
            Type
                              3.0 V    1.8 V(45)   1 bit   4 bit   8 bit       12.5 MBps       25 MBps       12.5 MBps        25 MBps
                                                                                25 MHz         50 MHz         25 MHz          50 MHz
              SDSC (SD) √                          √                       √               √
              SDHC           √         √           √       √               √               √             √                √
              SDXC           √         √           √       √               √               √             √                √
              eSD            √         √           √       √               √               √             √                √
              SDIO           √         √           √       √               √               √             √                √
              eSDIO          √         √           √       √       √       √               √             √                √


                    Note: Card form factors (such as mini and micro) are not enumerated in the above table because they do
                          not impact the card interface functionality.




       (41)
            SD and SDIO do not support SDR50, SDR104, and DDR50 modes.
       (42)
            DDR timing is optional for MMCPlus, MMCMobile, and eMMC; but not supported for MMC and RSMMC.
       (43)
            Because SD cards initially operate at 3.0 V and can switch to 1.8V after power-up and the BSEL values are
            constant during the boot process, transceivers are required to support level-shifting and isolation.
       (44)
            SDR25 speed mode requires 1.8-V signaling. Note that even if a card supports UHS-I modes (for example
            SDR50, SDR104, DDR50) it can still communicate at the lower speeds (for example SDR12, SDR25).
       (45)
            Where supported, external transceivers are needed to switch the voltage.


Altera Corporation                                                                                                    SD/MMC Controller

                                                                                                                         Send Feedback
<!-- p.15-3 (pdf 977) -->
cv_5v4
2020.02.28                                                                                          MMC Support Matrix           15-3

      MMC Support Matrix

      Table 15-2: MMC Support Matrix
                                                                Voltages              Bus Modes                Bus Speed Modes
                              Max Clock   Max Data             Supported              Supported                   Supported
        Card Device Type
                             Speed (MHz) Rate (MBps)        3.3 V    1.8 V    1 bit     4 bit    8 bit       Default      High Speed
                                                                                                             Speed
               MMC           20             2.5            √                 √                           √
               RSMMC         20             10             √                 √          √                √               √
               MMCPlus       50(46)         25             √                 √          √       √(47)    √               √
               MMCMobile     50             6.5            √        √        √                           √               √
               eMMC          50             25             √        √        √          √       √        √               √



      SD/MMC Controller Block Diagram and System Integration
                 The SD/MMC controller includes a bus interface unit (BIU) and a card interface unit (CIU). The BIU
                 provides a slave interface for a host to access the control and status registers (CSRs). Additionally, this unit
                 also provides independent FIFO buffer access through a DMA interface. The DMA controller is
                 responsible for exchanging data between the system memory and FIFO buffer. The DMA registers are
                 accessible by the host to control the DMA operation. The CIU supports the SD, MMC, and CE-ATA
                 protocols on the controller, and provides clock management through the clock control block. The interrupt
                 control block for generating an interrupt connects to the generic interrupt controller in the Arm Cortex-
                 A9 microprocessor unit (MPU) subsystem.




        (46)
               Supports a maximum clock rate of 50 MHz instead of 52 MHz (specified in MMC specification).
        (47)
               Optional 8-bit bus mode not supported in all packages.

 SD/MMC Controller                                                                                                     Altera Corporation

          Send Feedback
<!-- p.15-4 (pdf 978) -->
                                                                                                                                                     cv_5v4
    15-4          SD/MMC Controller Signal Description                                                                                            2020.02.28

      Figure 15-1: SD/MMC Controller Connectivity

                                                                              SD/MMC Controller

                                                         Bus Interface Unit                                           Card Interface Unit

                   L3                Master              DMA
              Interconnect          Interface          Controller                                                         Data Path
                                                                                                                           Control


                                                                     FIFO                                    FIFO         Command
                                                                     Buffer         Synchronizer             Buffer      Path Control
                                                                    Control                                 Control                            I/O Pins
              L                                                                                                                                (Card Bus)
              4
                                                                                                                            Clock
              B                       Slave            Register                                                            Control
              U                     Interface           Block
              S
                                                                                 Transmit/Receive
                                                                                      FIFO
                       MPU                 Interrupt
                     Subsystem              Control

                                                                                            ECC Interrupt

                                                                                       System
                                                                                       Manager




      SD/MMC Controller Signal Description
               The following table shows the SD/MMC controller signals that are routed to the FPGA and the HPS I/O.
               Note: The last five signals in the table are not routed to HPS I/O, but only to the FPGA.

      Table 15-3: SD/MMC Controller Interface I/O Pins

                     Signal                             Width                              Direction                             Description

           sdmmc_cclk_out                1                                     Out                                    Clock from controller
                                                                                                                      to the card

           sdmmc_cmd_i                   1                                     In

           sdmmc_cmd_o                   1                                     Out                                    Card command

           sdmmc_cmd_oe                                                        Out
           sdmmc_pwr_ena_o               1                                     Out                                    External device power
                                                                                                                      enable




Altera Corporation                                                                                                                      SD/MMC Controller

                                                                                                                                         Send Feedback
<!-- p.15-5 (pdf 979) -->
cv_5v4
2020.02.28                                                         Functional Description of the SD/MMC Controller      15-5


                   Signal                       Width                      Direction                     Description

             sdmmc_data_i            8                            In

             sdmmc_data_o            8                            Out                           Card data

             sdmmc_data_oe           1                            Out
             sdmmc_cdn_i             1                            In                            Card detect signal
             sdmmc_wp_i              1                            In                            Card write protect
                                                                                                signal
             sdmmc_vs_o              1                            Out                           Voltage switching
                                                                                                between 3.3V and 1.8V
             sdmmc_rstn_o            1                            Out                           Card reset signal used
                                                                                                in MMC mode
             sdmmc_card_intn_i       1                            In                            Card interrupt signal



      Functional Description of the SD/MMC Controller
                This section describes the SD/MMC controller components and how the controller operates.

      SD/MMC/CE-ATA Protocol
                The SD/MMC/CE-ATA protocol is based on command and data bit streams that are initiated by a start bit
                and terminated by a stop bit. Additionally, the SD/MMC controller provides a reference clock and is the
                only master interface that can initiate a transaction.†
                • Command—a token transmitted serially on the CMD pin that starts an operation.†
                • Response—a token from the card transmitted serially on the CMD pin in response to certain
                  commands.†
                • Data—transferred serially using the data pins for data movement commands.†
                In the following figure, the clock is a representative only and does not show the exact number of clock
                cycles.




 SD/MMC Controller                                                                                            Altera Corporation

         Send Feedback
<!-- p.15-6 (pdf 980) -->
                                                                                                                                          cv_5v4
    15-6       BIU                                                                                                                     2020.02.28

      Figure 15-2: Multiple–Block Read Operation†

                                 From Host     From Card         Data from                                         Stop Command
                                   to Card       to Host        Card to Host                                     Stops Data Transfer

              sdmmc_cclk_out


                     sdmmc_cmd   Command       Response                                                     Command           Response

                 sdmmc_data                        Data Block       CRC        Data Block     CRC   Data Block    CRC


                                        Block Read Operation                                                     Data Stop Operation

                                                    Multiple Block Read Operation



               The following figure illustrates an example of a command token sent by the host in a multiple-block write
               operation.
      Figure 15-3: Multiple‑–Block Write Operation†

                                 From Host     From Card         Data from        OK Response &                    Stop Command
                                   to Card       to Host        Host to Card      Busy from Card                 Stops Data Transfer

              sdmmc_cclk_out


                     sdmmc_cmd   Command       Response                                                     Command           Response

                 sdmmc_data                                     Data Block      CRC    Busy         Data Block    CRC     Busy


                                                 Block Write Operation                                           Data Stop Operation

                                                                  Multiple Block Read Operation



      BIU
               The Bus Interface Unit (BIU) interfaces with the Card Interface Unit (CIU), and is connected to the level 3
               (L3) interconnect and level 4 (L4) peripheral buses. The BIU consists of the following primary functional
               blocks, which are defined in the following sections:




Altera Corporation                                                                                                       SD/MMC Controller

                                                                                                                           Send Feedback
<!-- p.15-7 (pdf 981) -->
cv_5v4
2020.02.28                                                                                            Slave Interface     15-7

                 •   Slave interface
                 •   Register block
                 •   FIFO buffer
                 •   Interrupt control
                 •   Internal DMA controller

      Slave Interface
                 The host processor accesses the SD/MMC controller registers and data FIFO buffers through the slave
                 interface.

      Register Block
                 The register block is part of the BIU and provides read and write access to the CSRs.
                 All registers reside in the BIU clock domain, l4_mp_clk. When a command is sent to a card by setting the
                 start command bit (start_cmd) of the command register (cmd) to 1, all relevant registers needed for the
                 CIU operation are copied to the CIU block. During this time, software must not write to the registers that
                 are transferred from the BIU to the CIU. The software must wait for the hardware to reset the start_cmd
                 bit to 0 before writing to these registers again. The register unit has a hardware locking feature to prevent
                 illegal writes to registers.

             Registers Locked Out Pending Command Acceptance
                After a command start is issued by setting the start_cmd bit of the cmd register, the following registers
                cannot be rewritten until the command is accepted by the CIU:†
                 •   Command (cmd)†
                 •   Command argument (cmdarg)†
                 •   Byte count (bytcnt)†
                 •   Block size (blksiz)†
                 •   Clock divider (clkdiv)†
                 •   Clock enable (clkena)†
                 •   Clock source (clksrc)†
                 •   Timeout (tmout)†
                 •   Card type (ctype)†
                 The hardware resets the start_cmd bit after the CIU accepts the command. If a host write to any of these
                 registers is attempted during this locked time, the write is ignored and the hardware lock write error bit
                 (hle) is set to 1 in the raw interrupt status register (rintsts). Additionally, if the interrupt is enabled and
                 not masked for a hardware lock error, an interrupt is sent to the host.†
                 Once a command is accepted, you can send another command to the CIU—which has a one-deep
                 command queue—under the following conditions:†
                 • If the previous command is not a data transfer command, the new command is sent to the
                   SD/MMC/CE-ATA card once the previous command completes.†
                 • If the previous command is a data transfer command and if the wait previous data complete bit
                   (wait_prvdata_complete) of the cmd register is set to 1 for the new command, the new command is
                   sent to the SD/MMC/CE-ATA card only when the data transfer completes.†
                 • If the wait_prvdata_complete bit is 0, the new command is sent to the SD/MMC/CE-ATA card as
                   soon as the previous command is sent. Typically, use this feature to stop or abort a previous data
                   transfer or query the card status in the middle of a data transfer.†



 SD/MMC Controller                                                                                              Altera Corporation

         Send Feedback
<!-- p.15-8 (pdf 982) -->
                                                                                                                             cv_5v4
    15-8          Interrupt Controller Unit                                                                               2020.02.28

      Interrupt Controller Unit
                  The interrupt controller unit generates an interrupt that depends on the rintsts register, the interrupt
                  mask register (intmask), and the interrupt enable bit (int_enable) of the control register (ctrl). Once an
                  interrupt condition is detected, the controller sets the corresponding interrupt bit in the rintsts register.
                  The bit in the rintsts register remains set until the software clears the bit by writing a 1 to the interrupt
                  bit; writing a 0 leaves the bit untouched.
                  The interrupt controller unit generates active high, level sensitive interrupts that are asserted only when at
                  least one bit in the rintsts register is set to 1, the corresponding intmask register bit is 1, and the
                  int_enable bit of the ctrl register is 1.

                  The int_enable bit of the ctrl register is cleared during a power-on reset, and the intmask register bits
                  are set to 0x0000000, which masks all the interrupts.

      Table 15-4: Interrupt Status Register Bits†
           Bits                               Interrupt                                         Description
           16         SDIO Interrupts†                                     Interrupts from SDIO cards.†
           15         End Bit Error (read)/Write no CRC (EBE)†             Error in end-bit during read operation, or no
                                                                           data CRC received during write operation.†
                                                                           Note: For MMC CMD19, there may be no
                                                                                 CRC status returned by the card.
                                                                                 Hence, EBE is set for CMD19. The
                                                                                 application should not treat this as
                                                                                 an error. †

           14         Auto Command Done (ACD)†                             Stop/abort commands automatically sent by
                                                                           card unit and not initiated by host; similar to
                                                                           Command Done (CD) interrupt. †
                                                                           Recommendation: Software typically need not
                                                                           enable this for non CE-ATA accesses; Data
                                                                           Transfer Over (DTO) interrupt that comes
                                                                           after this interrupt determines whether data
                                                                           transfer has correctly competed. For CE-ATA
                                                                           accesses, if the software sets send_auto_stop_
                                                                           ccsd bit in the control register, then software
                                                                           should enable this bit.†

           13         Start Bit Error (SBE)                                Error in data start bit when data is read from a
                                                                           card. In 4-bit mode, if all data bits do not have
                                                                           start bit, then this error is set.

           12         Hardware Locked write Error (HLE)†                   During hardware-lock period, write attempted
                                                                           to one of locked registers. †




Altera Corporation                                                                                             SD/MMC Controller

                                                                                                                 Send Feedback
<!-- p.15-9 (pdf 983) -->
cv_5v4
2020.02.28                                                                     Interrupt Controller Unit     15-9

             Bits                     Interrupt                                  Description
             11     FIFO Underrun/Overrun Error (FRUN)†      Host tried to push data when FIFO was full, or
                                                             host tried to read data when FIFO was empty.
                                                             Typically this should not happen, except due
                                                             to error in software. †
                                                             Card unit never pushes data into FIFO when
                                                             FIFO is full, and pop data when FIFO is
                                                             empty. †
                                                             If IDMAC (Internal Direct Memory Access
                                                             Controller) is enabled, FIFO underrun/
                                                             overrun can occur due to a programming
                                                             error on MSIZE and watermark values in
                                                             FIFOTH register; for more information, refer
                                                             to Internal Direct Memory Access Controller
                                                             (IDMAC) section in the "Synopsys
                                                             DesignWare Cores Mobile Storage Host
                                                             Databook".†

             10     Data Starvation by Host Timeout (HTO)†   To avoid data loss, card clock out (cclk_out)
                                                             is stopped if FIFO is empty when writing to
                                                             card, or FIFO is full when reading from card.
                                                             Whenever card clock is stopped to avoid data
                                                             loss, data-starvation timeout counter is started
                                                             with data-timeout value. This interrupt is set if
                                                             host does not fill data into FIFO during write
                                                             to card, or does not read from FIFO during
                                                             read from card before timeout period. †
                                                             Even after timeout, card clock stays in stopped
                                                             state, with CIU state machines waiting. It is
                                                             responsibility of host to push or pop data into
                                                             FIFO upon interrupt, which automatically
                                                             restarts cclk_out and card state machines. †
                                                             Even if host wants to send stop/abort
                                                             command, it still must ensure to push or pop
                                                             FIFO so that clock starts in order for stop/
                                                             abort command to send on cmd signal along
                                                             with data that is sent or received on data line. †




 SD/MMC Controller                                                                                 Altera Corporation

         Send Feedback
<!-- p.15-10 (pdf 984) -->
                                                                                                                   cv_5v4
    15-10          Interrupt Controller Unit                                                                    2020.02.28

            Bits                               Interrupt                              Description
            9          Data Read Timeout (DRTO)/Boot Data Start    • In Normal functioning mode: Data read
                       (BDS)†                                        timeout (DRTO) Data timeout occurred.
                                                                     Data Transfer Over (DTO) also set if data
                                                                     timeout occurs. †
                                                                   • In Boot Mode: Boot Data Start (BDS)
                                                                     When set, indicates that SD/MMC
                                                                     controller has started to receive boot data
                                                                     from the card. A write to this register with a
                                                                     value of 1 clears this interrupt.†

            8          Response Timeout (RTO)/ Boot Ack Received   • In Normal functioning mode: Response
                       (BAR)†                                        timeout (RTO) Response timeout occurred.
                                                                     Command Done (CD) also set if response
                                                                     timeout occurs. If command involves data
                                                                     transfer and when response times out, no
                                                                     data transfer is attempted by SD/MMC
                                                                     controller.†
                                                                   • In Boot Mode: Boot Ack Received (BAR)
                                                                     When expect_boot_ack is set, on reception
                                                                     of a boot acknowledge pattern—0-1-0—
                                                                     this interrupt is asserted. A write to this
                                                                     register with a value of 1 clears this
                                                                     interrupt.†

            7          Data CRC Error (DCRC)†                      Received Data CRC does not match with
                                                                   locally-generated CRC in CIU; expected when
                                                                   a negative CRC is received. †

            6          Response CRC Error (RCRC)†                  Response CRC does not match with locally-
                                                                   generated CRC in CIU.†

            5          Receive FIFO Data Request (RXDR)†           Interrupt set during read operation from card
                                                                   when FIFO level is greater than Receive-
                                                                   Threshold level.†
                                                                   Recommendation: In DMA modes, this
                                                                   interrupt should not be enabled.†
                                                                   ISR, in non-DMA mode:

                                                                       pop RX_WMark + 1 data from FIFO

                                                                   †




Altera Corporation                                                                                   SD/MMC Controller

                                                                                                       Send Feedback
<!-- p.15-11 (pdf 985) -->
cv_5v4
2020.02.28                                                                 Interrupt Controller Unit    15-11

             Bits                     Interrupt                              Description
             4      Transmit FIFO Data Request (TXDR)†   Interrupt set during write operation to card
                                                         when FIFO level reaches less than or equal to
                                                         Transmit-Threshold level.†
                                                         Recommendation: In DMA modes, this
                                                         interrupt should not be enabled.†
                                                         ISR in non-DMA mode: †


                                                              if (pending_bytes > \†
                                                              (FIFO_DEPTH - TX_WMark))†
                                                                    push (FIFO_DEPTH - \†
                                                                    TX_WMark) data into FIFO†
                                                              else†
                                                                    push pending_bytes data \†
                                                                    into FIFO†

             3      Data Transfer (DTO)†                 Data transfer completed, even if there is Start
                                                         Bit Error or CRC error. This bit is also set
                                                         when “read data-timeout” occurs or CCS is
                                                         sampled from CE-ATA device.†
                                                         Recommendation: In non-DMA mode, when
                                                         data is read from card, on seeing interrupt,
                                                         host should read any pending data from FIFO.
                                                         In DMA mode, DMA controllers guarantee
                                                         FIFO is flushed before interrupt.†
                                                         Note: DTO bit is set at the end of the last
                                                               data block, even if the device asserts
                                                               MMC busy after the last data
                                                               block.†

             2      Command Done (CD)†                   Command sent to card and received response
                                                         from card, even if Response Error or CRC
                                                         error occurs. Also set when response timeout
                                                         occurs or CCSD sent to CE-ATA device.†

             1      Response Error (RE)†                 Error in received response set if one of
                                                         following occurs:†
                                                         • Transmission bit != 0†
                                                         • Command index mismatch†
                                                         • End-bit != 1†




 SD/MMC Controller                                                                             Altera Corporation

         Send Feedback
<!-- p.15-12 (pdf 986) -->
                                                                                                                           cv_5v4
    15-12          Interrupt Setting and Clearing                                                                       2020.02.28

            Bits                              Interrupt                                         Description
            0          Card-Detect (CDT)†                                   When one or more cards inserted or removed,
                                                                            this interrupt occurs. Software should read
                                                                            card-detect register (CDETECT, 0x50) to
                                                                            determine current card status.†
                                                                            Recommendation: After power-on and before
                                                                            enabling interrupts, software should read card
                                                                            detect register and store it in memory. When
                                                                            interrupt occurs, it should read card detect
                                                                            register and compare it with value stored in
                                                                            memory to determine which card(s) were
                                                                            removed/inserted. Before exiting ISR, software
                                                                            should update memory with new card-detect
                                                                            value.†


            Interrupt Setting and Clearing
                The SDIO Interrupts, Receive FIFO Data Request, and Transmit FIFO Data Request interrupts are set by
                level-sensitive interrupt sources. Therefore, the interrupt source must be first cleared before you can reset
                the interrupt’s corresponding bit in the rintsts register to 0.†
                   For example, on receiving the Receive FIFO Data Request interrupt, the FIFO buffer must be emptied so
                   that the FIFO buffer count is not greater than the RX watermark, which causes the interrupt to be
                   triggered.†
                   The rest of the interrupts are triggered by single clock-pulse-width sources.†

      FIFO Buffer
                   The SD/MMC controller has a 4 KB data FIFO buffer for storing transmit and receive data. The FIFO
                   buffer memory supports error correction codes (ECCs). Both interfaces to the FIFO buffer support single
                   and double bit error injection. The enable and error injection pins are inputs driven by the system
                   manager and the status pins are outputs driven to the MPU subsystem.
                   The SD/MMC controller provides outputs to notify the system manager when single-bit correctable errors
                   are detected (and corrected), and when double-bit (uncorrectable) errors are detected. The system
                   manager generates an interrupt to the GIC when an ECC error is detected.
                   Note: Initialization of memory data before enabling ECC prevents spurious ECC interrupts when you
                         enable ECC for the first time.
                   Related Information
                   System Manager on page 6-1

      Internal DMA Controller
                   Internal DMA controller (AHB Master) enables the core to act as a Master on the AHB to transfer data to
                   and from the AHB.




Altera Corporation                                                                                            SD/MMC Controller

                                                                                                               Send Feedback
<!-- p.15-13 (pdf 987) -->
cv_5v4
2020.02.28                                                                        Internal DMA Controller Descriptors     15-13

                 •   Supports 32-bit data
                 •   Supports split, retry, and error AHB responses, but does not support wrap
                 •   Configurable for little-endian or big-endian mode
                 •   Allows the selection of AHB burst type through software
                 The internal DMA controller has a CSR and a single transmit or receive engine, which transfers data from
                 system memory to the card and vice versa. The controller uses a descriptor mechanism to efficiently move
                 data from source to destination with minimal host processor intervention. You can configure the
                 controller to interrupt the host processor in situations such as transmit and receive data transfer
                 completion from the card, as well as other normal or error conditions. The DMA controller and the host
                 driver communicate through a single data structure.†
                 The internal DMA controller transfers the data received from the card to the data buffer in the system
                 memory, and transfers transmit data from the data buffer in the memory to the controller’s FIFO buffer.
                 Descriptors that reside in the system memory act as pointers to these buffers.†
                 A data buffer resides in the physical memory space of the system memory and consists of complete or
                 partial data. The buffer status is maintained in the descriptor. Data chaining refers to data that spans
                 multiple data buffers. However, a single descriptor cannot span multiple data buffers.†
                 A single descriptor is used for both reception and transmission. The base address of the list is written into
                 the descriptor list base address register (dbaddr). A descriptor list is forward linked. The last descriptor
                 can point back to the first entry to create a ring structure. The descriptor list resides in the physical
                 memory address space of the host. Each descriptor can point to a maximum of two data buffers.†

             Internal DMA Controller Descriptors
                 The internal DMA controller uses these types of descriptor structures:†
                 • Dual-buffer structure—The distance between two descriptors is determined by the skip length value
                   written to the descriptor skip length field (dsl) of the bus mode register (bmod).†
      Figure 15-4: Dual‑Buffer Descriptor Structure†


                                                                                             Data Buffer 1
                                                                  Descriptor A
                                                                                             Data Buffer 2


                                 The Distance Between 2
                                                                                             Data Buffer 1
                                 Descriptors Is Determined
                                                                  Descriptor B
                                 by the DSL Value Programmed
                                 in the BMOD Register                                        Data Buffer 2


                                                                                             Data Buffer 1
                                                                  Descriptor C
                                                                                             Data Buffer 2


                 • Chain structure—Each descriptor points to a unique buffer, and to the next descriptor in a linked list.†


 SD/MMC Controller                                                                                               Altera Corporation

         Send Feedback
<!-- p.15-14 (pdf 988) -->
                                                                                                                                  cv_5v4
    15-14      Internal DMA Controller Descriptor Address                                                                      2020.02.28

      Figure 15-5: Chain Descriptor Structure†


                                                                                     Data Buffer
                                                      Descriptor A



                                                                                     Data Buffer
                                                      Descriptor B



                                                                                     Data Buffer
                                                      Descriptor C



            Internal DMA Controller Descriptor Address
               The descriptor address must be aligned to the 32-bit bus. Each descriptor contains 16 bytes of control and
               status information.†

      Table 15-5: Descriptor Format
            Name     Off-   31     30     29:27     26      25:14        13   12:7         6       5    4     3      2     1       0
                     set
            DES0     0      OW CES                                   —                             ER   CH    FS    LD   DIC       —
                             N
            DES1     4                  —                        BS2                                    BS1
            DES2     8                                                        BAP1
            DES3     12                                      BAP2 or Next Descriptor Address


               Related Information
               Internal DMA Controller Descriptor Fields on page 15-14
               Refer to this table for information about each of the bits of the descriptor.

            Internal DMA Controller Descriptor Fields
               The DES0 field in the internal DMA controller descriptor contains control and status information.




Altera Corporation                                                                                                 SD/MMC Controller

                                                                                                                    Send Feedback
<!-- p.15-15 (pdf 989) -->
cv_5v4
2020.02.28                                                           Internal DMA Controller Descriptor Fields      15-15

      Table 15-6: Internal DMA Controller DES0 Descriptor Field†
             Bits                   Name                                          Description

             31      OWN                               When set to 1, this bit indicates that the descriptor is
                                                       owned by the internal DMA controller.
                                                       When this bit is set to 0, it indicates that the descriptor is
                                                       owned by the host. The internal DMA controller resets
                                                       this bit to 0 when it completes the data transfer.

             30      Card Error Summary (CES)          The CES bit indicates whether a transaction error
                                                       occurred. The CES bit is the logical OR of the following
                                                       error bits in the rintsts register.
                                                       •   End-bit error (ebe)
                                                       •   Response timeout (rto)
                                                       •   Response CRC (rcrc)
                                                       •   Start-bit error (sbe)
                                                       •   Data read timeout (drto)
                                                       •   Data CRC for receive (dcrc)
                                                       •   Response error (re)

             29:6    Reserved                          —

             5       End of Ring (ER)                  When set to 1, this bit indicates that the descriptor list
                                                       reached its final descriptor. The internal DMA controller
                                                       returns to the base address of the list, creating a
                                                       descriptor ring. ER is meaningful for only a dual-buffer
                                                       descriptor structure.

             4       Second Address Chained (CH)       When set to 1, this bit indicates that the second address
                                                       in the descriptor is the next descriptor address rather
                                                       than the second buffer address. When this bit is set to 1,
                                                       BS2 (DES1[25:13]) must be all zeros.

             3       First Descriptor (FD)             When set to 1, this bit indicates that this descriptor
                                                       contains the first buffer of the data. If the size of the first
                                                       buffer is 0, next descriptor contains the beginning of the
                                                       data.

             2       Last Descriptor (LD)              When set to 1, this bit indicates that the buffers pointed
                                                       to by this descriptor are the last buffers of the data.

             1       Disable Interrupt on Completion   When set to 1, this bit prevents the setting of the TI/RI
                     (DIC)                             bit of the internal DMA controller status register (idsts)
                                                       for the data that ends in the buffer pointed to by this
                                                       descriptor.

             0       Reserved                          —




 SD/MMC Controller                                                                                        Altera Corporation

         Send Feedback
<!-- p.15-16 (pdf 990) -->
                                                                                                                             cv_5v4
    15-16          Internal DMA Controller Descriptor Fields                                                              2020.02.28

      Table 15-7: Internal DMA Controller DES1 Descriptor Field†
                The DES1 descriptor field contains the buffer size.
              Bits                            Name                                       Description

            31:26           Reserved                             —

            25:13           Buffer 2 Size (BS2)                  This field indicates the second data buffer byte size.
                                                                 The buffer size must be a multiple of four. When the
                                                                 buffer size is not a multiple of four, the resulting
                                                                 behavior is undefined. This field is not valid if DES0[4]
                                                                 is set to 1.

            12:0            Buffer 1 Size (BS1)                  Indicates the data buffer byte size, which must be a
                                                                 multiple of four bytes. When the buffer size is not a
                                                                 multiple of four, the resulting behavior is undefined. If
                                                                 this field is 0, the DMA ignores the buffer and
                                                                 proceeds to the next descriptor for a chain structure,
                                                                 or to the next buffer for a dual-buffer structure.
                                                                 If there is only one descriptor and only one buffer to
                                                                 be programmed, you need to use only buffer 1 and not
                                                                 buffer 2.


      Table 15-8: Internal DMA Controller DES2 Descriptor Field†
                The DES2 descriptor field contains the address pointer to the data buffer.
            Bits                           Name                                         Description

            31:0         Buffer Address Pointer 1 (BAP1)       These bits indicate the physical address of the first data
                                                               buffer. The internal DMA controller ignores DES2 [1:0],
                                                               because it only performs 32-bit aligned accesses.


      Table 15-9: Internal DMA Controller DES3 Descriptor Field†
                The DES3 descriptor field contains the address pointer to the next descriptor if the present descriptor is
                not the last descriptor in a chained descriptor structure or the second buffer address for a dual-buffer
                structure.†
            Bits                           Name                                         Description

            31:0         Buffer Address Pointer 2 (BAP2) or    These bits indicate the physical address of the second
                         Next Descriptor Address               buffer when the dual-buffer structure is used. If the
                                                               Second Address Chained (DES0[4]) bit is set to 1, this
                                                               address contains the pointer to the physical memory
                                                               where the next descriptor is present.
                                                               If this is not the last descriptor, the next descriptor
                                                               address pointer must be aligned to 32 bits. Bits 1 and 0
                                                               are ignored.




Altera Corporation                                                                                           SD/MMC Controller

                                                                                                              Send Feedback
<!-- p.15-17 (pdf 991) -->
cv_5v4
2020.02.28                                                                                       Host Bus Burst Access     15-17

             Host Bus Burst Access
                The internal DMA controller attempts to issue fixed-length burst transfers on the master interface if
                configured using the fixed burst bit (fb) of the bmod register. The maximum burst length is indicated and
                limited by the programmable burst length (pbl) field of the bmod register. When descriptors are being
                fetched, the master interface always presents a burst size of four to the interconnect.†
                 The internal DMA controller initiates a data transfer only when sufficient space to accommodate the
                 configured burst is available in the FIFO buffer or the number of bytes to the end of transfer is less than
                 the configured burst-length. When the DMA master interface is configured for fixed-length bursts, it
                 transfers data using the most efficient combination of INCR4, INCR8 or INCR16 and SINGLE transac‐
                 tions. If the DMA master interface is not configured for fixed length bursts, it transfers data using INCR
                 (undefined length) and SINGLE transactions.†

             Host Data Buffer Alignment
                The transmit and receive data buffers in system memory must be aligned to a 32-bit boundary.

             Buffer Size Calculations
                 The driver knows the amount of data to transmit or receive. For transmitting to the card, the internal
                 DMA controller transfers the exact number of bytes from the FIFO buffer, indicated by the buffer size field
                 of the DES1 descriptor field.†
                 If a descriptor is not marked as last (with the LD bit of the DES0 field set to 0) then the corresponding
                 buffer(s) of the descriptor are considered full, and the amount of valid data in a buffer is accurately
                 indicated by its buffer size field. If a descriptor is marked as last, the buffer might or might not be full, as
                 indicated by the buffer size in the DES1 field. The driver is aware of the number of locations that are valid.†
                 The driver is expected to ignore the remaining, invalid bytes.

             Internal DMA Controller Interrupts
                 Interrupts can be generated as a result of various events. The idsts register contains all the bits that might
                 cause an interrupt. The internal DMA controller interrupt enable register (idinten) contains an enable bit
                 for each of the events that can cause an interrupt to occur.†
                 There are two summary interrupts—the normal interrupt summary bit (nis) and the abnormal interrupt
                 summary bit (ais)—in the idsts register.† The nis bit results from a logical OR of the transmit interrupt
                 (ti) and receive interrupt (ri) bits in the idsts register. The ais bit is a logical OR result of the fatal bus
                 error interrupt (fbe), descriptor unavailable interrupt (du), and card error summary interrupt (ces) bits in
                 the idsts register.
                 Interrupts are cleared by writing a 1 to the corresponding bit position.† If a 0 is written to an interrupt’s bit
                 position, the write is ignored, and does not clear the interrupt. When all the enabled interrupts within a
                 group are cleared, the corresponding summary bit is set to 0. When both the summary bits are set to 0, the
                 interrupt signal is de-asserted.†
                 Interrupts are not queued. If another interrupt event occurs before the driver has responded to the
                 previous interrupt, no additional interrupts are generated. For example, the ri bit of the idsts register
                 indicates that one or more data has been transferred to the host buffer.†
                 An interrupt is generated only once for simultaneous, multiple events. The driver must scan the idsts
                 register for the interrupt cause.† The final interrupt signal from the controller is a logical OR of the
                 interrupts from the BIU and internal DMA controller.




 SD/MMC Controller                                                                                                Altera Corporation

         Send Feedback
<!-- p.15-18 (pdf 992) -->
                                                                                                                       cv_5v4
    15-18      Internal DMA Controller Functional State Machine†                                                    2020.02.28

            Internal DMA Controller Functional State Machine†




               The following list explains each state of the functional state machine:†
               1. The internal DMA controller performs four accesses to fetch a descriptor.†
               2. The DMA controller stores the descriptor information internally. If it is the first descriptor, the
                  controller issues a FIFO buffer reset and waits until the reset is complete.†
               3. The internal DMA controller checks each bit of the descriptor for the correctness. If bit mismatches are
                  found, the appropriate error bit is set to 1 and the descriptor is closed by setting the OWN bit in the
                  DES0 field to 1.†
                     The rintsts register indicates one of the following conditions:†



Altera Corporation                                                                                       SD/MMC Controller

                                                                                                           Send Feedback
<!-- p.15-19 (pdf 993) -->
cv_5v4
2020.02.28                                                                         Abort During Internal DMA Transfer     15-19

                    • Response timeout†
                    • Response CRC error†
                    • Data receive timeout†
                    • Response error†
                 4. The DMA waits for the RX watermark to be reached before writing data to system memory, or the TX
                    watermark to be reached before reading data from system memory. The RX watermark represents the
                    number of bytes to be locally stored in the FIFO buffer before the DMA writes to memory. The TX
                    watermark represents the number of free bytes in the local FIFO buffer before the DMA reads data
                    from memory.†
                 5. If the value of the programmable burst length (PBL) field is larger than the remaining amount of data
                    in the buffer, single transfers are initiated. If dual buffers are being used, and the second buffer contains
                    no data (buffer size = 0), the buffer is skipped and the descriptor is closed.†
                 6. The OWN bit in descriptor is set to 0 by the internal DMA controller after the data transfer for one
                    descriptor is completed. If the transfer spans more than one descriptor, the DMA controller fetches the
                    next descriptor. If the transfer ends with the current descriptor, the internal DMA controller goes to
                    idle state after setting the ri bit or the ti bit of the idsts register. Depending on the descriptor
                    structure (dual buffer or chained), the appropriate starting address of descriptor is loaded. If it is the
                    second data buffer of dual buffer descriptor, the descriptor is not fetched again.†

      Abort During Internal DMA Transfer
                 If the host issues an SD/SDIO STOP_TRANSMISSION command (CMD12) to the card while data
                 transfer is in progress, the internal DMA controller closes the present descriptor after completing the data
                 transfer until a Data Transfer Over (DTO) interrupt is asserted. Once a STOP_TRANSMISSION
                 command is issued, the DMA controller performs single burst transfers.†
                 • For a card write operation, the internal DMA controller keeps writing data to the FIFO buffer after
                   fetching it from the system memory until a DTO interrupt is asserted. This is done to keep the card
                   clock running so that the STOP_TRANSMISSION command is reliably sent to the card.†
                 • For a card read operation, the internal DMA controller keeps reading data from the FIFO buffer and
                   writes to the system memory until a DTO interrupt is generated. This is required because DTO
                   interrupt is not generated until and unless all the FIFO buffer data is emptied.†
                 Note: For a card write abort, only the current descriptor during which a STOP_TRANSMISSION
                       command is issued is closed by the internal DMA controller. The remaining unread descriptors are
                       not closed by the internal DMA controller.†
                 Note: For a card read abort, the internal DMA controller reads the data out of the FIFO buffer and writes
                       them to the corresponding descriptor data buffers. The remaining unread descriptors are not
                       closed.†

      Fatal Bus Error Scenarios
                 A fatal bus error occurs when the master interface issues an error response. This error is a system error, so
                 the software driver must not perform any further setup on the controller. The only recovery mechanism
                 from such scenarios is to perform one of the following tasks:†
                 • Issue a reset to the controller through the reset manager.†
                 • Issue a program controller reset by writing to the controller reset bit (controller_reset) of the ctrl
                   register.†

             FIFO Buffer Overflow and Underflow
                 During normal data transfer conditions, FIFO buffer overflow and underflow does not occur. However, if
                 there is a programming error, a FIFO buffer overflow or underflow can result. For example, consider the
                 following scenarios.†

 SD/MMC Controller                                                                                               Altera Corporation

         Send Feedback
<!-- p.15-20 (pdf 994) -->
                                                                                                                       cv_5v4
    15-20      PBL and Watermark Levels                                                                             2020.02.28

               For transmit:†
               • PBL=4†
               • TX watermark = 1†
               For these programming values, if the FIFO buffer has only one location empty, the DMA attempts to read
               four words from memory even though there is only one word of storage available. This results in a FIFO
               Buffer Overflow interrupt.†
               For receive:†
               • PBL=4†
               • RX watermark = 1†
               For these programming values, if the FIFO buffer has only one location filled, the DMA attempts to write
               four words, even though only one word is available. This results in a FIFO Buffer Underflow interrupt.†
               The driver must ensure that the number of bytes to be transferred, as indicated in the descriptor, is a
               multiple of four bytes. For example, if the bytcnt register = 13, the number of bytes indicated in the
               descriptor must be rounded up to 16 because the length field must always be a multiple of four bytes.†

            PBL and Watermark Levels
               This table shows legal PBL and FIFO buffer watermark values for internal DMA controller data transfer
               operations.†

      Table 15-10: PBL and Watermark Levels†
                       PBL (Number of transfers)                            TX/RX FIFO Buffer Watermark Value

                                  1                              greater than or equal to 1

                                  4                              greater than or equal to 4

                                  8                              greater than or equal to 8

                                  16                             greater than or equal to 16

                                  32                             greater than or equal to 32

                                  64                             greater than or equal to 64

                                 128                             greater than or equal to 128

                                 256                             greater than or equal to 256


      CIU
               The Card Interface Unit (CIU) interfaces with the BIU and SD/MMC cards or devices. The host processor
               writes command parameters to the SD/MMC controller’s BIU control registers and these parameters are
               then passed to the CIU. Depending on control register values, the CIU generates SD/MMC command and
               data traffic on the card bus according to the SD/MMC protocol. The control register values also decide
               whether the command and data traffic is directed to the CE-ATA card, and the SD/MMC controller
               controls the command and data path accordingly.†


Altera Corporation                                                                                        SD/MMC Controller

                                                                                                           Send Feedback
<!-- p.15-21 (pdf 995) -->
cv_5v4
2020.02.28                                                                                        Command Path       15-21

              The following list describes the CIU operation restrictions:†
              • After a command is issued, the CIU accepts another command only to check read status or to stop the
                transfer.†
              • Only one data transfer command can be issued at a time.†
              • During an open-ended card write operation, if the card clock is stopped because the FIFO buffer is
                empty, the software must first fill the data into the FIFO buffer and start the card clock. It can then issue
                only an SD/SDIO STOP_TRANSMISSION (CMD12) command to the card.†
              • During an SDIO/COMBO card transfer, if the card function is suspended and the software wants to
                resume the suspended transfer, it must first reset the FIFO buffer and start the resume command as if it
                were a new data transfer command.†
              • When issuing SD/SDIO card reset commands (GO_IDLE_STATE, GO_INACTIVE_STATE or
                CMD52_reset) while a card data transfer is in progress, the software must set the stop abort command
                bit (stop_abort_cmd) in the cmd register to 1 so that the controller can stop the data transfer after
                issuing the card reset command.†
              • If the card clock is stopped because the FIFO buffer is full during a card read, the software must read at
                least two FIFO buffer locations to start the card clock.†
              • If CE-ATA card device interrupts are enabled (the nIEN bit is set to 0 in the ATA control register), a
                new RW_BLK command must not be sent to the same card device if there is a pending RW_BLK
                command in progress (the RW_BLK command used in this document is the RW_MULTIPLE_BLOCK
                MMC command defined by the CE-ATA specification). Only the Command Completion Signal
                Disable (CCSD) command can be sent while waiting for the Command Completion Signal (CCS).†
              • For the same card device, a new command is allowed for reading status information, if interrupts are
                disabled in the CE-ATA card (the nIEN bit is set to 1 in the ATA control register).†
              • Open-ended transfers are not supported for the CE-ATA card devices.†
              • The send_auto_stop signal is not supported (software must not set the send_auto_stop bit in the cmd
                register) for CE-ATA transfers.†
              The CIU consists of the following primary functional blocks:†
              • Command path†
              • Data path†
              • Clock control†

      Command Path
              The command path performs the following functions:†
              •   Load card command parameters†
              •   Send commands to card bus†
              •   Receive responses from card bus†
              •   Send responses to BIU†
              •   Load clock parameters†
              •   Drives the P-bit on command pin†
              A new command is issued to the controller by writing to the BIU registers and setting the start_cmd bit in
              the cmd register. The command path loads the new command (command, command argument, timeout)
              and sends an acknowledgement to the BIU.†
              After the new command is loaded, the command path state machine sends a command to the card bus—
              including the internally generated seven-term CRC (CRC-7)—and receives a response, if any. The state
              machine then sends the received response and signals to the BIU that the command is done, and then
              waits for eight clock cycles before loading a new command. In CE-ATA data payload transfer
              (RW_MULTIPLE_BLOCK) commands, if the card device interrupts are enabled (the nIEN bit is set to 0


 SD/MMC Controller                                                                                          Altera Corporation

         Send Feedback
<!-- p.15-22 (pdf 996) -->
                                                                                                                                 cv_5v4
    15-22       Load Command Parameters                                                                                       2020.02.28

               in the ATA control register), the state machine performs the following actions after receiving the
               response:†
               • Does not drive the P-bit; it waits for CCS, decodes and goes back to idle state, and then drives the
                 P-bit.†
               • If the host wants to send the CCSD command and if eight clock cycles are expired after the response, it
                 sends the CCSD pattern on the command pin.†

            Load Command Parameters
               Commands or responses are loaded in the command path in the following situations:†
               • New command from BIU—When the BIU sends a new command to the CIU, the start_cmd bit is set
                 to 1 in the cmd register.†
               • Internally-generated send_auto_stop—When the data path ends, the SD/SDIO STOP command
                 request is loaded.†
               • Interrupt request (IRQ) response with relative card address (RCA) 0x000—When the command path is
                 waiting for an IRQ response from the MMC and a “send irq response” request is signaled by the BIU,
                 the send IRQ request bit (send_irq_response) is set to 1 in the ctrl register.†
               Loading a new command from the BIU in the command path depends on the following cmd register bit
               settings:†
               • update_clock_registers_only—If this bit is set to 1 in the cmd register, the command path updates
                 only the clkena, clkdiv, and clksrc registers. If this bit is set to 0, the command path loads the cmd,
                 cmdarg, and tmout registers. It then processes the new command, which is sent to the card.†
               • wait_prvdata_complete—If this bit is set to 1, the command path loads the new command under one
                 of the following conditions:†
                     • Immediately, if the data path is free (that is, there is no data transfer in progress), or if an
                       open-ended data transfer is in progress (bytcnt = 0).†
                     • After completion of the current data transfer, if a predefined data transfer is in progress.†

            Send Command and Receive Response
               After a new command is loaded in the command path (the update_clock_registers_only bit in the cmd
               register is set to 0), the command path state machine sends out a command on the card bus.†
      Figure 15-6: Command Path State Machine†


                                          load_new_cmd              Command          tNCC Done
                                                                      Idle


                                                     response_expected = 0
                                       Transmit                                          wait_tncc
                                      Command
                                                                         Send IRQ
                                                                         Response
                                                                         Request
                                                                                                 Response Done/
                                                                     Receive                     Response Timeout
                                          response_expected = 1     Response




Altera Corporation                                                                                                  SD/MMC Controller

                                                                                                                     Send Feedback
<!-- p.15-23 (pdf 997) -->
cv_5v4
2020.02.28                                                                                    Send Response to BIU      15-23

                 The command path state machine performs the following functions, according to cmd register bit values:†
                 1. send_initialization—Initialization sequence of 80 clock cycles is sent before sending the
                    command.†
                 2. response_expected—A response is expected for the command. After the command is sent out, the
                    command path state machine receives a 48-bit or 136-bit response and sends it to the BIU. If the start
                    bit of the card response is not received within the number of clock cycles (as set up in the tmout
                    register), the rto bit and command done (CD) bit are set to 1 in the rintsts register, to signal to the
                    BIU. If the response-expected bit is set to 0, the command path sends out a command and signals a
                    response done to the BIU, which causes the cmd bit to be set to 1 in the rintsts register.†
                 3. response_length—If this bit is set to 1, a 136-bit long response is received; if it is set to 0, a 48-bit
                    short response is received.†
                 4. check_response_crc—If this bit is set to 1, the command path compares CRC-7 received in the
                    response with the internally-generated CRC-7. If the two do not match, the response CRC error is
                    signaled to the BIU, that is, the rcrc bit is set to 1 in the rintsts register.†

             Send Response to BIU
                If the response_expected bit is set to 1 in the cmd register, the received response is sent to the BIU.
                Response register 0 (resp0) is updated for a short response, and the response register 3 (resp3), response
                register 2 (resp2), response register 1 (resp1), and resp0 registers are updated on a long response, after
                which the cmd bit is set to 1 in the rintsts register. If the response is for an AUTO_STOP command sent
                by the CIU, the response is written to the resp1 register, after which the auto command done bit (acd) is
                set to 1 in the rintsts register.†
                 The command path verifies the contents of the card response.

      Table 15-11: Card Response Fields†
                                   Field                                                     Contents

             Response transmission bit                              0

             Command index                                          Command index of the sent command

             End bit                                                1


                 The command index is not checked for a 136-bit response or if the check_response_crc bit in the cmd
                 register is set to 0. For a 136-bit response and reserved CRC 48-bit responses, the command index is
                 reserved, that is, 0b111111.†
                 Related Information
                 SD Association
                 For more information about response values, refer to Physical Layer Simplified Specification, Version 3.01
                 as described on the SD Association website.

             Driving P-bit to the CMD Pin
                 The command path drives a one-cycle pull-up bit (P-bit) to 1 on the CMD pin between two commands if a
                 response is not expected. If a response is expected, the P-bit is driven after the response is received and
                 before the start of the next command. While accessing a CE-ATA card device, for commands that expect a
                 CCS, the P-bit is driven after the response only if the interrupts are disabled in the CE-ATA card (the nIEN


 SD/MMC Controller                                                                                             Altera Corporation

         Send Feedback
<!-- p.15-24 (pdf 998) -->
                                                                                                                             cv_5v4
    15-24       Polling the CCS                                                                                           2020.02.28

               bit is set to 1 in the ATA control register), that is, the CCS expected bit (ccs_expected) in the cmd register
               is set to 0. If the command expects the CCS, the P-bit is driven only after receiving the CCS.†

            Polling the CCS
                CE-ATA card devices generate the CCS to notify the host controller of the normal ATA command
                completion or ATA command termination. After receiving the response from the card, the command path
                state machine performs the functions illustrated in the following figure according to cmd register bit
                values.†
      Figure 15-7: CE‑ATA Command Path State Machine†


                                         ccs_expected = 1       Response                Transmit
                                                                 End Bit                 CMD12

                                                                     ccs_expected = 0


                                                 cmd_in = 0                             Command     send_auto_stop_ccsd
                                   wait_CCS                     wait_tncc
                                                                                          Idle
                     okay_to_send_ccsd

                                                 counter_zero
                                  send_CCSD



               The above figure illustrates:
               • Response end bit state—The state machine receives the end bit of the response from the card device. If
                 the ccs_expected bit of the cmd register is set to 1, the state machine enters the wait CCS state.†
               • Wait CCS—The state machine waits for the CCS from the CE-ATA card device. While waiting for the
                 CCS, the following events can happen:†
                 1. Software sets the send CCSD bit (send_ccsd) in the ctrl register, indicating not to wait for CCS
                    and to send the CCSD pattern on the command line.†
                 2. Receive the CCS on the CMD line.†
               • Send CCSD command—Sends the CCSD pattern (0b00001) on the CMD line.†

            CCS Detection and Interrupt to Host Processor

               If the ccs_expected bit in the cmd register is set to 1, the CCS from the CE-ATA card device is indicated
               by setting the data transfer over bit (dto) in the rintsts register. The controller generates a DTO interrupt
               if this interrupt is not masked.†
               For the RW_MULTIPLE_BLOCK commands, if the CE-ATA card device interrupts are disabled (the nIEN
               bit is set to 1 in the ATA control register)— that is, the ccs_expected bit is set to 0 in the cmd register—
               there are no CCSs from the card. When the data transfer is over—that is, when the requested number of
               bytes are transferred—the dto bit in the rintsts register is set to 1.†




Altera Corporation                                                                                          SD/MMC Controller

                                                                                                             Send Feedback
<!-- p.15-25 (pdf 999) -->
cv_5v4
2020.02.28                                                                                             CCS Timeout      15-25

             CCS Timeout
                If the command expects a CCS from the card device (the ccs_expected bit is set to 1 in the cmd register),
                the command state machine waits for the CCS and remains in the wait CCS state. If the CE-ATA card fails
                to send out the CCS, the host software must implement a timeout mechanism to free the command and
                data path. The controller does not implement a hardware timer; it is the responsibility of the host software
                to maintain a software timer.†
                 In the event of a CCS timeout, the host must issue a CCSD command by setting the send_ccsd bit in the
                 ctrl register. The controller command path state machine sends the CCSD command to the CE-ATA card
                 device and exits to an idle state. After sending the CCSD command, the host must also send an SD/SDIO
                 STOP_TRANSMISSION command to the CE-ATA card to abort the outstanding ATA command.†

             Send CCSD Command
                If the send_ccsd bit in the ctrl register is set to 1, the controller sends a CCSD pattern on the CMD line.
                The host can send the CCSD command while waiting for the CCS or after a CCS timeout happens.†
                 After sending the CCSD pattern, the controller sets the cmd bit in the rintsts register and also generates
                 an interrupt to the host if the Command Done interrupt is not masked.†
                 Note: Within the CIU block, if the send_ccsd bit in the ctrl register is set to 1 on the same clock cycle as
                       CCS is sampled, the CIU block does not send a CCSD pattern on the CMD line. In this case, the
                       dto and cmd bits in the rintsts register are set to 1.†

                 Note: Due to asynchronous boundaries, the CCS might have already happened and the send_ccsd bit is
                       set to 1. In this case, the CCSD command does not go to the CE-ATA card device and the
                       send_ccsd bit is not set to 0. The host must reset the send_ccsd bit to 0 before the next command
                       is issued.†
                 If the send auto stop CCSD (send_auto_stop_ccsd) bit in the ctrl register is set to 1, the controller
                 sends an internally generated STOP_TRANSMISSION command (CMD12) after sending the CCSD
                 pattern. The controller sets the acd bit in the rintsts register.†

             I/O transmission delay (NACIO Timeout)
                 The host software maintains the timeout mechanism for handling the I/O transmission delay (NACIO
                 cycles) time-outs while reading from the CE-ATA card device. The controller neither maintains any
                 timeout mechanism nor indicates that NACIO cycles are elapsed while waiting for the start bit of a data
                 token. The I/O transmission delay is applicable for read transfers using the RW_REG and RW_BLK
                 commands; the RW_REG and RW_BLK commands used in this document refer to the
                 RW_MULTIPLE_REGISTER and RW_MULTIPLE_BLOCK MMC commands defined by the CE-ATA
                 specification.†
                 Note: After the NACIO timeout, the application must abort the command by sending the CCSD and STOP
                       commands, or the STOP command. The Data Read Timeout (DRTO) interrupt might be set to 1
                       while a STOP_TRANSMISSION command is transmitted out of the controller, in which case the
                       data read timeout boot data start bit (bds) and the dto bit in the rintsts register are set to 1.†

      Data Path
                 The data path block reads the data FIFO buffer and transmits data on the card bus during a write data
                 transfer, or receives data and writes it to the FIFO buffer during a read data transfer. The data path loads
                 new data parameters—data expected, read/write data transfer, stream/block transfer, block size, byte
                 count, card type, timeout registers—whenever a data transfer command is not in progress. If the data


 SD/MMC Controller                                                                                             Altera Corporation

         Send Feedback
<!-- p.15-26 (pdf 1000) -->
                                                                                                                                      cv_5v4
    15-26       Data Transmit                                                                                                      2020.02.28

                transfer expected bit (data_expected) in the cmd register is set to 1, the new command is a data transfer
                command and the data path starts one of the following actions:†
                • Transmits data if the read/write bit = 1†
                • Receives data if read/write bit = 0†

            Data Transmit
               The data transmit state machine starts data transmission two clock cycles after a response for the data
               write command is received. This occurs even if the command path detects a response error or response
               CRC error. If a response is not received from the card because of a response timeout, data is not
               transmitted. Depending upon the value of the transfer mode bit (transfer_mode) in the cmd register, the
               data transmit state machine puts data on the card data bus in a stream or in blocks.†
      Figure 15-8: Data Transmit State Machine†

                                         load_new_cmd,
                                         data_expected, Write
                                         Data & Block Transfer         Data Tx            Stop Data Command
                                                                        Idle

                                                                                  load_new_command,
                                                                                  data_expected, Write
                                                                                  Data & Stream Transfer
                                                 Stop Data Command
                                      Tx                                                                        Tx
                                  Data Block                                 Byte Count                    Data Stream
                                                          Byte Count
                                                      Remaining != 0         Remaining = 0
                                                       Data Not Busy         or Suspend/Stop
                                                                             Data Command

                                                                         Rx
                                         Block Done                  CRC Status



            Stream Data Transmit
                If the transfer_mode bit in the cmd register is set to 1, the transfer is a stream-write data transfer. The data
                path reads data from the FIFO buffer from the BIU and transmits in a stream to the card data bus. If the
                FIFO buffer becomes empty, the card clock is stopped and restarted once data is available in the FIFO
                buffer.†
                If the bytcnt register is reset to 0, the transfer is an open-ended stream-write data transfer. During this
                data transfer, the data path continuously transmits data in a stream until the host software issues an SD/
                SDIO STOP command. A stream data transfer is terminated when the end bit of the STOP command and
                end bit of the data match over two clock cycles.†
                If the bytcnt register is written with a nonzero value and the send_auto_stop bit in the cmd register is set
                to 1, the STOP command is internally generated and loaded in the command path when the end bit of the
                STOP command occurs after the last byte of the stream write transfer matches. This data transfer can also
                terminate if the host issues a STOP command before all the data bytes are transferred to the card bus.†



Altera Corporation                                                                                                       SD/MMC Controller

                                                                                                                          Send Feedback
<!-- p.15-27 (pdf 1001) -->
cv_5v4
2020.02.28                                                                                              Single Block Data      15-27

             Single Block Data
                 If the transfer_mode bit in the cmd register is set to 0 and the bytcnt register value is equal to the value of
                 the block_size register, a single-block write-data transfer occurs. The data transmit state machine sends
                 data in a single block, where the number of bytes equals the block size, including the internally-generated
                 16-term CRC (CRC-16).†
                 If the ctype register is set for a 1-bit, 4-bit, or 8-bit data transfer, the data is transmitted on 1, 4, or 8 data
                 lines, respectively, and CRC-16 is separately generated and transmitted for 1, 4, or 8 data lines,
                 respectively.†
                 After a single data block is transmitted, the data transmit state machine receives the CRC status from the
                 card and signals a data transfer to the BIU. This happens when the dto bit in the rintsts register is set to
                 1.†
                 If a negative CRC status is received from the card, the data path signals a data CRC error to the BIU by
                 setting the dcrc bit in the rintsts register.†
                 Additionally, if the start bit of the CRC status is not received by two clock cycles after the end of the data
                 block, a CRC status start-bit error (SBE) is signaled to the BIU by setting the sbe bit in the rintsts
                 register.†

             Multiple Block Data
                A multiple-block write-data transfer occurs if the transfer_mode bit in the cmd register is set to 0 and the
                value in the bytcnt register is not equal to the value of the block_size register. The data transmit state
                machine sends data in blocks, where the number of bytes in a block equals the block size, including the
                internally-generated CRC-16 value.†
                 If the ctype register is set to 1-bit, 4-bit, or 8-bit data transfer, the data is transmitted on 1-, 4-, or 8-data
                 lines, respectively, and CRC-16 is separately generated and transmitted on 1-, 4-, or 8-data lines,
                 respectively.†
                 After one data block is transmitted, the data transmit state machine receives the CRC status from the card.
                 If the remaining byte count becomes 0, the data path signals to the BIU that the data transfer is done. This
                 happens when the dto bit in the rintsts register is set to 1.†
                 If the remaining data bytes are greater than zero, the data path state machine starts to transmit another
                 data block.†
                 If a negative CRC status is received from the card, the data path signals a data CRC error to the BIU by
                 setting the dcrc bit in the rintsts register, and continues further data transmission until all the bytes are
                 transmitted.†
                 If the CRC status start bit is not received by two clock cycles after the end of a data block, a CRC status
                 SBE is signaled to the BIU by setting the ebe bit in the rintsts register and further data transfer is
                 terminated.†
                 If the send_auto_stop bit is set to 1 in the cmd register, the SD/SDIO STOP command is internally
                 generated during the transfer of the last data block, where no extra bytes are transferred to the card. The
                 end bit of the STOP command might not exactly match the end bit of the CRC status in the last data
                 block.†
                 If the block size is less than 4, 16, or 32 for card data widths of 1 bit, 4 bits, or 8 bits, respectively, the data
                 transmit state machine terminates the data transfer when all the data is transferred, at which time the
                 internally-generated STOP command is loaded in the command path.†


 SD/MMC Controller                                                                                                   Altera Corporation

         Send Feedback
<!-- p.15-28 (pdf 1002) -->
                                                                                                                                      cv_5v4
    15-28       Data Receive                                                                                                       2020.02.28

                If the bytcnt is zero (the block size must be greater than zero) the transfer is an open-ended block
                transfer. The data transmit state machine for this type of data transfer continues the block-write data
                transfer until the host software issues an SD/SDIO STOP or STOP_TRANSMISSION (CMD12)
                command.†

            Data Receive
               The data-receive state machine receives data two clock cycles after the end bit of a data read command,
               even if the command path detects a response error or response CRC error. If a response is not received
               from the card because a response timeout occurs, the BIU does not receive a signal that the data transfer is
               complete. This happens if the command sent by the controller is an illegal operation for the card, which
               keeps the card from starting a read data transfer.†
                If data is not received before the data timeout, the data path signals a data timeout to the BIU and an end
                to the data transfer done. Based on the value of the transfer_mode bit in the cmd register, the data-receive
                state machine gets data from the card data bus in a stream or block(s).†
      Figure 15-9: Data Receive State Machine†

                                      load_new_cmd,
                                      data_expected, Read
                                      Data & Block Transfer                                 Stop Data Command
                                                                        Data Rx
                                                                         Idle

                                                                                  load_new_command,
                                                                                  data_expected, Read
                                                                                  Data & Stream Transfer
                                                   Stop Data Command
                                    Rx                                                                          Rx
                                 Data Block                                                                Data Stream
                                                          Byte Count        Byte Count
                                                       Remaining != 0       Remaining = 0
                                                                            or Stop Data Command

                                                                         Read
                                      Block Done                         Wait



            Stream Data Read
                A stream-read data transfer occurs if the transfer_mode bit in the cmd register is set to 1, at which time
                the data path receives data from the card and writes it to the FIFO buffer. If the FIFO buffer becomes full,
                the card clock stops and restarts once the FIFO buffer is no longer full.†
                An open-ended stream-read data transfer occurs if the bytcnt register is set to 0. During this type of data
                transfer, the data path continuously receives data in a stream until the host software issues an SD/SDIO
                STOP command. A stream data transfer terminates two clock cycles after the end bit of the STOP
                command.†
                If the bytcnt register contains a nonzero value and the send_auto_stop bit in the cmd register is set to 1, a
                STOP command is internally generated and loaded into the command path, where the end bit of the
                STOP command occurs after the last byte of the stream data transfer is received. This data transfer can




Altera Corporation                                                                                                       SD/MMC Controller

                                                                                                                          Send Feedback
<!-- p.15-29 (pdf 1003) -->
cv_5v4
2020.02.28                                                                                        Single-block Data Read      15-29

                 terminate if the host issues an SD/SDIO STOP or STOP_TRANSMISSION (CMD12) command before all
                 the data bytes are received from the card.†

             Single-block Data Read
                 If the ctype register is set to a 1-bit, 4-bit, or 8-bit data transfer, data is received from 1, 4, or 8 data lines,
                 respectively, and CRC-16 is separately generated and checked for 1, 4, or 8 data lines, respectively. If there
                 is a CRC-16 mismatch, the data path signals a data CRC error to the BIU. If the received end bit is not 1,
                 the BIU receives an End-bit Error (EBE).†

             Multiple-block Data Read
                If the transfer_mode bit in the cmd register is clear and the value of the bytcnt register is not equal to the
                value of the block_size register, the transfer is a multiple-block read-data transfer. The data-receive state
                machine receives data in blocks, where the number of bytes in a block is equal to the block size, including
                the internally-generated CRC-16.†
                 If the ctype register is set to a 1-bit, 4-bit, or 8-bit data transfer, data is received from 1, 4, or 8 data lines,
                 respectively, and CRC-16 is separately generated and checked for 1, 4, or 8 data lines, respectively. After a
                 data block is received, if the remaining byte count becomes zero, the data path signals a data transfer to the
                 BIU.†
                 If the remaining data bytes are greater than zero, the data path state machine causes another data block to
                 be received. If CRC-16 of a received data block does not match the internally-generated CRC-16, a data
                 CRC error to the BIU and data reception continue further data transmission until all bytes are
                 transmitted. Additionally, if the end of a received data block is not 1, data on the data path signals
                 terminate the bit error to the CIU and the data-receive state machine terminates data reception, waits for
                 data timeout, and signals to the BIU that the data transfer is complete.†
                 If the send_auto_stop bit in the cmd register is set to 1, the SD/SDIO STOP command is internally
                 generated when the last data block is transferred, where no extra bytes are transferred from the card. The
                 end bit of the STOP command might not exactly match the end bit of the last data block.†
                 If the requested block size for data transfers to cards is less than 4, 16, or 32 bytes for 1-bit, 4-bit, or 8-bit
                 data transfer modes, respectively, the data-transmit state machine terminates the data transfer when all
                 data is transferred, at which point the internally-generated STOP command is loaded in the command
                 path. Data received from the card after that are then ignored by the data path.†
                 If the bytcnt register is 0 (the block size must be greater than zero), the transfer is an open-ended block
                 transfer. For this type of data transfer, the data-receive state machine continues the block-read data
                 transfer until the host software issues an SD/SDIO STOP or STOP_TRANSMISSION (CMD12)
                 command.†

             Auto-Stop
                The controller internally generates an SD/SDIO STOP command and is loaded in the command path
                when the send_auto_stop bit in the cmd register is set to 1. The AUTO_STOP command helps to send an
                exact number of data bytes using a stream read or write for the MMC, and a multiple-block read or write
                for SD memory transfer for SD cards. The software must set the send_auto_stop bit according to the
                following details: †
                 The following list describes conditions for the AUTO_STOP command:†




 SD/MMC Controller                                                                                                   Altera Corporation

         Send Feedback
<!-- p.15-30 (pdf 1004) -->
                                                                                                                           cv_5v4
    15-30         Auto-Stop Generation for MMC Cards                                                                    2020.02.28

                  • Stream-read for MMC with byte count greater than zero—The controller generates an internal STOP
                    command and loads it into the command path so that the end bit of the STOP command is sent when
                    the last byte of data is read from the card and no extra data byte is received. If the byte count is less
                    than six (48 bits), a few extra data bytes are received from the card before the end bit of the STOP
                    command is sent.†
                  • Stream-write for MMC with byte count greater than zero—The controller generates an internal STOP
                    command and loads it into the command path so that the end bit of the STOP command is sent when
                    the last byte of data is transmitted on the card bus and no extra data byte is transmitted. If the byte
                    count is less than six (48 bits), the data path transmits the data last to meet these condition.†
                  • Multiple-block read memory for SD card with byte count greater than zero—If the block size is less
                    than four (single-bit data bus), 16 (4-bit data bus), or 32 (8-bit data bus), the AUTO_STOP command
                    is loaded in the command path after all the bytes are read. Otherwise, the STOP command is loaded in
                    the command path so that the end bit of the STOP command is sent after the last data block is
                    received.†
                  • Multiple-block write memory for SD card with byte count greater than zero—If the block size is less
                    than three (single-bit data bus), 12 (4-bit data bus), or 24 (8-bit data bus), the AUTO_STOP command
                    is loaded in the command path after all data blocks are transmitted. Otherwise, the STOP command is
                    loaded in the command path so that the end bit of the STOP command is sent after the end bit of the
                    CRC status is received.†
                  • Precaution for host software during auto-stop—When an AUTO_STOP command is issued, the host
                    software must not issue a new command to the controller until the AUTO_STOP command is sent by
                    the controller and the data transfer is complete. If the host issues a new command during a data
                    transfer with the AUTO_STOP command in progress, an AUTO_STOP command might be sent after
                    the new command is sent and its response is received. This can delay sending the STOP command,
                    which transfers extra data bytes. For a stream write, extra data bytes are erroneous data that can
                    corrupt the card data. If the host wants to terminate the data transfer before the data transfer is
                    complete, it can issue an SD/SDIO STOP or STOP_TRANSMISSION (CMD12) command, in which
                    case the controller does not generate an AUTO_STOP command.†

              Auto-Stop Generation for MMC Cards

      Table 15-12: Auto-Stop Generation for MMC Cards†
                     Transfer Type                  Byte Count    send_auto_stop bit                 Comments
                                                                         set
              Stream read                       0                No                    Open-ended stream
              Stream read                       >0               Yes                   Auto-stop after all bytes transfer
              Stream write                      0                No                    Open-ended stream
              Stream write                      >0               Yes                   Auto-stop after all bytes transfer
              Single-block read                 >0               No                    Byte count = 0 is illegal
              Single-block write                >0               No                    Byte count = 0 is illegal
              Multiple-block read               0                No                    Open-ended multiple block
              Multiple-block read               >0               Yes(48)†              Pre-defined multiple block

       (48)
               The condition under which the transfer mode is set to block transfer and byte_count is equal to block size is
               treated as a single-block data transfer command for both MMC and SD cards. If byte_count = n*block_size
               (n = 2, 3, …), the condition is treated as a predefined multiple-block data transfer command. In the case of


Altera Corporation                                                                                           SD/MMC Controller

                                                                                                               Send Feedback
<!-- p.15-31 (pdf 1005) -->
cv_5v4
2020.02.28                                                                     Auto-Stop Generation for SD Cards      15-31

                    Transfer Type                Byte Count    send_auto_stop bit                 Comments
                                                                      set
             Multiple-block write            0                No                    Open-ended multiple block
             Multiple-block write            >0               Yes (48)†             Pre-defined multiple block


             Auto-Stop Generation for SD Cards

      Table 15-13: Auto-Stop Generation for SD Cards†
                    Transfer Type                Byte Count    send_auto_stop bit                 Comments
                                                                      set
             Single-block read               >0               No                    Byte count = 0 is illegal
             Single-block write              >0               No                    Byte count = 0 illegal
             Multiple-block read             0                No                    Open-ended multiple block
             Multiple-block read             >0               Yes                   Auto-stop after all bytes transfer
             Multiple-block write            0                No                    Open-ended multiple block
             Multiple-block write            >0               Yes                   Auto-stop after all bytes transfer


             Auto-Stop Generation for SDIO Cards

      Table 15-14: Auto-Stop Generation for SDIO Cards†
                    Transfer Type                Byte Count    send_auto_stop bit                 Comments
                                                                      set
             Single-block read               >0               No                    Byte count = 0 is illegal
             Single-block write              >0               No                    Byte count = 0 illegal
             Multiple-block read             0                No                    Open-ended multiple block
             Multiple-block read             >0               No                    Pre-defined multiple block
             Multiple-block write            0                No                    Open-ended multiple block
             Multiple-block write            >0               No                    Pre-defined multiple block


             Non-Data Transfer Commands that Use Data Path
                Some SD/SDIO non-data transfer commands (commands other than read and write commands) also use
                the data path.

              an MMC card, the host software can perform a predefined data transfer in two ways: 1) Issue the CMD23
              command before issuing CMD18/CMD25 commands to the card – in this case, issue CMD18/CMD25
              commands without setting the send_auto_stop bit. 2) Issue CMD18/CMD25 commands without issuing
              CMD23 command to the card, with the send_auto_stop bit set. In this case, the multiple-block data transfer
              is terminated by an internally-generated auto-stop command after the programmed byte count.†

 SD/MMC Controller                                                                                           Altera Corporation

         Send Feedback
<!-- p.15-32 (pdf 1006) -->
                                                                                                                     cv_5v4
    15-32      Non-Data Transfer Commands that Use Data Path                                                      2020.02.28

      Table 15-15: Non-Data Transfer Commands and Requirements†
                               PROGRAM_       SEND_WRITE_           LOCK_       SD_     SEND_NUM_        SEND_SCR
                              CSD (CMD27)     PROT (CMD30)         UNLOCK     STATUS    WR_BLOCKS        (ACMD51)
                                                                   (CMD42)   (ACMD1      (ACMD22)
                                                                                 3)
                                                  Command register programming†

            Cmd_index        0x1B=27          0x1E=30          0x2A=42       0x0D=1 0x16=22         0x33=51
                                                                             3

            Response_        1                1                1             1         1            1
            expect†

            Response_        0                0                0             0         0            0
            length†

            Check_           1                1                1             1         1            1
            response_crc†

            Data_expected†   1                1                1             1         1            1

            Read/write†      1                0                1             0         0            0

            Transfer_mode†   0                0                0             0         0            0

            Send_auto_       0                0                0             0         0            0
            stop†

            Wait_            0                0                0             0         0            0
            prevdata_
            complete†

            Stop_abort_      0                0                0             0         0            0
            cmd†



      Table 15-16: Non-Data Transfer Commands and Requirements (Cont.)†
                               PROGRAM_       SEND_WRITE_           LOCK_       SD_     SEND_NUM_        SEND_SCR
                              CSD (CMD27)     PROT (CMD30)         UNLOCK     STATUS    WR_BLOCKS        (ACMD51)
                                                                   (CMD42)   (ACMD1      (ACMD22)
                                                                                 3)
                                          Command Argument register programming†

                             Stuff bits       32-bit write     Stuff bits    Stuff     Stuff bits   Stuff bits
                                              protect data                   bits
                                              address




Altera Corporation                                                                                      SD/MMC Controller

                                                                                                         Send Feedback
<!-- p.15-33 (pdf 1007) -->
cv_5v4
2020.02.28                                                                                         Clock Control Block     15-33

      Table 15-17: Non-Data Transfer Commands and Requirements†
        PROGRAM_CSD (CMD27)                   SEND_WRITE_       LOCK_         SD_            SEND_NUM_      SEND_SCR (ACMD51)
                                              PROT (CMD30)     UNLOCK       STATUS           WR_BLOCKS
                                                               (CMD42)     (ACMD13            (ACMD22)
                                                                               )
                                                       Block Size register programing†
               16                         4                  Num_          64            4                8
                                                             bytes(49)


      Table 15-18: Non-Data Transfer Commands and Requirements†
        PROGRAM_CSD (CMD27)                   SEND_WRITE_       LOCK_         SD_            SEND_NUM_      SEND_SCR (ACMD51)
                                              PROT (CMD30)     UNLOCK       STATUS           WR_BLOCKS
                                                               (CMD42)     (ACMD13            (ACMD22)
                                                                               )
                                                      Byte Count register programming†
               16                         4                  Num_          64            4                8
                                                             bytes(50)


                    Related Information
                    • SD Association
                      For more information, the SD specification can be purchased from this organization.
                    • JEDEC Global Standards of the Microelectronics Industry
                      For more information, the MMC specification can be purchased from this organization.

      Clock Control Block
                    The clock control block provides different clock frequencies required for SD/MMC/CE-ATA cards. The
                    clock control block has one clock divider, which is used to generate different card clock frequencies.†
                    The clock frequency of a card depends on the following clock ctrl register settings:†




        (49)
             Num_bytes = Number of bytes specified as per the lock card data structure. Refer to the SD specification and
             the MMC specification.†
        (50)
             Num_bytes = Number of bytes specified as per the lock card data structure. Refer to the SD specification and
             the MMC specification.†

 SD/MMC Controller                                                                                                Altera Corporation

          Send Feedback
<!-- p.15-34 (pdf 1008) -->
                                                                                                                         cv_5v4
    15-34      Error Detection                                                                                        2020.02.28

               • clkdiv register—Internal clock dividers are used to generate different clock frequencies required for
                 the cards. The division factor for the clock divider can be set by writing to the clkdiv register. The
                 clock divider is an 8-bit value that provides a clock division factor from 1 to 510; a value of 0 represents
                 a clock-divider bypass, a value of 1 represents a divide by 2, a value of 2 represents a divide by 4, and so
                 on.†
               • clksrc register—Set this register to 0 as clock is divided by clock divider 0.†
               • clkena register—The cclk_out card output clock can be enabled or disabled under the following
                 conditions:†
                     • cclk_out is enabled when the cclk_enable bit in the clkena register is set to 1 and disabled when
                       set to 0.†
                     • Low-power mode can be enabled by setting the cclk_low_power bit of the clkena register to 1. If
                       low-power mode is enabled to save card power, the cclk_out signal is disabled when the card is idle
                       for at least eight card clock cycles. Low-power mode is enabled when a new command is loaded and
                       the command path goes to a non-idle state.†
               Under the following conditions, the card clock is stopped or disabled:†
               • Clock can be disabled by writing to the clkena register.†
               • When low-power mode is selected and the card is idle for at least eight clock cycles.†
               • FIFO buffer is full, data path cannot accept more data from the card, and data transfer is incomplete—
                 to avoid FIFO buffer overflow.†
               • FIFO buffer is empty, data path cannot transmit more data to the card, and data transfer is incomplete
                 —to avoid FIFO buffer underflow.†
               Note: The card clock must be disabled through the clkena register before the host software changes the
                     values of the clkdiv and clksrc registers.†

      Error Detection
               Errors can occur during card operations within the CIU in the following situations.

            Response†
               • Response timeout—did not receive the response expected with response start bit within the specified
                 number of clock cycles in the timeout register.†
               • Response CRC error—response is expected and check response CRC requested; response CRC-7 does
                 not match with the internally-generated CRC-7.†
               • Response error—response transmission bit is not 0, command index does not match with the
                 command index of the send command, or response end bit is not 1.†

            Data Transmit†
               • No CRC status—during a write data transfer, if the CRC status start bit is not received for two clock
                 cycles after the end bit of the data block is sent out, the data path performs the following actions:†
                 • Signals no CRC status error to the BIU†
                 • Terminates further data transfer†
                 • Signals data transfer done to the BIU†
               • Negative CRC—if the CRC status received after the write data block is negative (that is, not 0b010), the
                 data path signals a data CRC error to the BIU and continues with the data transfer.†
               • Data starvation due to empty FIFO buffer—if the FIFO buffer becomes empty during a write data
                 transmission, or if the card clock stopped and the FIFO buffer remains empty for a data-timeout
                 number of clock cycles, the data path signals a data-starvation error to the BIU and the data path
                 continues to wait for data in the FIFO buffer.†



Altera Corporation                                                                                          SD/MMC Controller

                                                                                                             Send Feedback
<!-- p.15-35 (pdf 1009) -->
cv_5v4
2020.02.28                                                                                              Data Receive     15-35

             Data Receive
                • Data timeout—during a read-data transfer, if the data start bit is not received before the number of
                  clock cycles specified in the timeout register, the data path does the following action: †
                    • Signals a data-timeout error to the BIU†
                    • Terminates further data transfer†
                    • Signals data transfer done to BIU†
                •   Data SBE—during a 4-bit or 8-bit read-data transfer, if the all-bit data line does not have a start bit, the
                    data path signals a data SBE to the BIU and waits for a data timeout, after which it signals that the data
                    transfer is done.†
                •   Data CRC error—during a read-data-block transfer, if the CRC-16 received does not match with the
                    internally generated CRC-16, the data path signals a data CRC error to the BIU and continues with the
                    data transfer.†
                •   Data EBE—during a read-data transfer, if the end bit of the received data is not 1, the data path signals
                    an EBE to the BIU, terminates further data transfer, and signals to the BIU that the data transfer is
                    done.†
                •   Data starvation due to FIFO buffer full—during a read data transmission and when the FIFO buffer
                    becomes full, the card clock stops. If the FIFO buffer remains full for a data-timeout number of clock
                    cycles, the data path signals a data starvation error to the BIU, by setting the data starvation host
                    timeout bit (hto) in rintsts register to 1, and the data path continues to wait for the FIFO buffer to
                    empty.†

      Clocks

      Table 15-19: SD/MMC Controller Clocks

                         Clock Name                          Direction                        Description

             l4_mp_clk                                  In               Clock for SD/MMC controller BIU

             sdmmc_clk                                  In               Clock for SD/MMC controller

             sdmmc_cclk_out                             Out              Generated output clock for card

             sdmmc_clk_divided                          Internal         Divide-by-four clock of sdmmc_clk

             sdmmc_sample_clk                           Internal         Phase-shifted clock of sdmmc_clk_divided used
                                                                         to sample the command and data from the card

             sdmmc_drv_clk                              Internal         Phase-shifted clock of sdmmc_clk_divided for
                                                                         controller to drive command and data to the card
                                                                         to meet hold time requirements




 SD/MMC Controller                                                                                              Altera Corporation

         Send Feedback
<!-- p.15-36 (pdf 1010) -->
                                                                                                                      cv_5v4
    15-36      Resets                                                                                              2020.02.28

      Figure 15-10: SD/MMC Controller Clock Connections


                l4_mp_clk                                                                             sdmmc_cclk_out

                sdmmc_clk            Divide                     sdmmc_clk_divided
                                      by 4

                                                                                          SD/MMC
                                                                                         Controller
                                                                sdmmc_drv_clk              Core
                                                      Phase
                                                      Shifter
                                                                sdmmc_sample_clk




               The sdmmc_clk clock from the clock manager is divided by four and becomes the sdmmc_clk_divided
               clock before passing to the phase shifters and the SD/MMC controller CIU. The phase shifters are used to
               generate the sdmmc_drv_clk and sdmmc_sample_clk clocks. These phase shifters provide up to eight
               phases shift which include 0, 45, 90, 135, 180, 225, 270, and 315 degrees. The sdmmc_sample_clk clock can
               be driven by the output from the phase shifter.
               Note: The selections of phase shift degree and sdmmc_sample_clk source are done in the system manager.
                     For information about setting the phase shift and selecting the source of the sdmmc_sample_clk
                     clock, refer to the "Clock Setup" section within this document.
               The controller generates the sdmmc_cclk_out clock, which is driven to the card. For more information
               about the generation of the sdmmc_cclk_out clock, refer to the "Clock Control Block" section within this
               document.
               Related Information
               • Clock Setup on page 15-46
                 Refer to this section for information about setting the phase shift.
               • Clock Control Block on page 15-33
                 Refer to this section for information about the generation of the sdmmc_cclk_outclock.

      Resets
               The SD/MMC controller has one reset signal. The reset manager drives this signal to the SD/MMC
               controller on a cold or warm reset.

               Related Information
               Reset Manager on page 4-1

      Taking the SD/MMC Controller Out of Reset
               When a cold or warm reset is issued in the HPS, the reset manager resets this module and holds it in reset
               until software releases it.


Altera Corporation                                                                                       SD/MMC Controller

                                                                                                          Send Feedback
<!-- p.15-37 (pdf 1011) -->
cv_5v4
2020.02.28                                                                                     Voltage Switching      15-37

              After the Cortex-A9 MPCore CPU boots, it can deassert the reset signal by clearing the appropriate bits in
              the reset manager's corresponding reset register. For details about reset registers, refer to "Module Reset
              Signals".
              Related Information
              Module Reset Signals on page 4-5

      Voltage Switching
              This section describes the general steps to switch voltage level.
              The SD/MMC cards support various operating voltages, for example 1.8V and 3.3V. If you have a card
              which is at 1.8V and you eject it and replace it with another card, which is 3.3V, then voltage switching is
              required.
              In order to have the right voltage level to power the card, separate devices on the board are required:
              voltage translation transceiver and power regulator/supply. When the software is aware that voltage
              switching is needed, it notifies the power regulator that it needs to supply another voltage level to the card
              (switching between 1.8V and 3.3V).
              Many SD cards have an option to signal at 1.8 or 3.3 V, however the initial power-up voltage requirement
              is 3.3V. To support these different voltage requirements, external transceivers are needed.
              The general steps to switch the voltage level requires you to use a SD/MMC voltage-translation transceiver
              in between the HPS and the SD/MMC card.




 SD/MMC Controller                                                                                          Altera Corporation

         Send Feedback
<!-- p.15-38 (pdf 1012) -->
                                                                                                                      cv_5v4
    15-38      Voltage Switching                                                                                   2020.02.28

      Figure 15-11: Voltage Switching Command Flow Diagram†




               (*1) Note: Card returns busy when:†
               • Card executes internal initializaiton process†
               • Card is High or Extended capacity SD Memory Card and host does not support High†
               The following outlines the steps for the voltage switch programming sequence.†
               1. Software Driver starts CMD0, which selects the bus mode as SD.†
               2. After the bus is in SD card mode, CMD8 is started in order to verify if the card is compatible with the
                  SD Memory Card Specification, Version 2.00.†
                  CMD8 determines if the card is capable of working within the host supply voltage specified in the VHS
                  (19:16) field of the CMD; the card supports the current host voltage if a response to CMD8 is received.†
               3. ACMD 41 is started.†
                  The response to this command informs the software if the card supports voltage switching; bits 38, 36,
                  and 32 are checked by the card argument of ACMD41.†




Altera Corporation                                                                                       SD/MMC Controller

                                                                                                          Send Feedback
<!-- p.15-39 (pdf 1013) -->
cv_5v4
2020.02.28                                                                  SD/MMC Controller Programming Model         15-39

      Figure 15-12: ACMD41 Argument




                 a. Bit 30 informs the card if host supports SDHC/SDXC or not; this bit should be set to 1'b1.†
                 b. Bit 28 can be either 1 or 0.†
                 c. Bit 24 should be set to 1'b1, indicating that the host is capable of voltage switching.†
      Figure 15-13: ACMD41 Response (R3)†




                 d. Bit 30 – If set to 1'b1, card supports SDHC/SDXC; if set to 1'b0, card supports only SDSC.†
                 e. Bit 24 – If set to 1'b1, card supports voltage switching and is ready for the switch.†
                 f. Bit 31 – If set to 1'b1, initialization is over; if set to 1'b0, means initialization in process†
              4. If the card supports voltage switching, then the software must perform the steps discussed for either the
                 “Voltage Switch Normal Scenario” or the “Voltage Switch Error Scenario”, located in the Synopsys
                 DesignWare Cores Mobile Storage Host Databook.

              Related Information
              Synopsys DesignWare Cores Mobile Storage Host Databook
              For more information about Voltage Switching


      SD/MMC Controller Programming Model
      Software and Hardware Restrictions†
              Only one data transfer command should be issued at one time. For CE-ATA devices, if CE-ATA device
              interrupts are enabled (nIEN=0), only one RW_MULTIPLE_BLOCK command (RW_BLK) should be

 SD/MMC Controller                                                                                            Altera Corporation

         Send Feedback
<!-- p.15-40 (pdf 1014) -->
                                                                                                                          cv_5v4
    15-40      Avoiding Glitches in the Card Clock Outputs†                                                            2020.02.28

               issued; no other commands (including a new RW_BLK) should be issued before the Data Transfer Over
               status is set for the outstanding RW_BLK.†
               Before issuing a new data transfer command, the software should ensure that the card is not busy due to
               any previous data transfer command. Before changing the card clock frequency, the software must ensure
               that there are no data or command transfers in progress.†
               If the card is enumerated in SDR12 or SDR25 mode, the application must program the use_hold_reg
               bit[29] in the CMD register to 1’b1.†
               This programming should be done for all data transfer commands and non-data commands that are sent
               to the card. When the use_hold_reg bit is programmed to 1’b0, the SD/MMC controller bypasses the
               Hold Registers in the transmit path. The value of this bit should not be changed when a Command or Data
               Transfer is in progress.†
               For more information on using the use_hold_reg and the implementation requirements for meeting the
               card input hold time, refer to the latest version of the Synopsys DesignWare Cores Mobile Storage Host
               Databook.

      Avoiding Glitches in the Card Clock Outputs†
               To avoid glitches in the card clock outputs (sdmmc_cclk_out), the software should use the following steps
               when changing the card clock frequency:†
               1. Before disabling the clocks, ensure that the card is not busy due to any previous data command. To
                  determine this, check for 0 in bit 9 of the STATUS register.†
               2. Update the Clock Enable register to disable all clocks. To ensure completion of any previous command
                  before this update, send a command to the CIU to update the clock registers by setting:†
                     • start_cmd bit†
                     • "update clock registers only" bits†
                     • "wait_previous data complete"†
                      Note: Wait for the CIU to take the command by polling for 0 on the start_cmd bit.†
               3. Set the start_cmd bit to update the Clock Divider or Clock Source register, or both, Send a command
                  to the CIU to update the clock registers. Wait for the CIU to take the command.
               4. Set start_cmd to update the Clock Enable register in order to enable the required clocks and send a
                  command to the CIU to update the clock registers; wait for the CIU to take the command.†

      Reading from a Card in Non-DMA Mode†
               When a card is read in non-DMA mode, the Data Transfer Over (RINTSTS[3]) interrupt occurs as soon
               as the data transfer from the card is over. There still could be some data left in the FIFO, and the
               RX_WMark interrupt may or may not occur, depending on the remaining bytes in the FIFO. Software
               should read any remaining bytes upon seeing the Data Transfer Over (DTO) interrupt. While using the
               external DMA interface for reading from a card, the DTO interrupt occurs only after all the data is flushed
               to memory by the DMA Interface unit.†

      Writing to a Card in External DMA Mode†
               While writing to a card in external DMA mode, if an undefined-length transfer is selected by setting the
               Byte Count register to 0, the DMA logic will likely request more data than it will send to the card, since it
               has no way of knowing at which point the software will stop the transfer. The DMA request stops as soon
               as the DTO is set by the CIU.†


Altera Corporation                                                                                          SD/MMC Controller

                                                                                                              Send Feedback
<!-- p.15-41 (pdf 1015) -->
cv_5v4
2020.02.28                                                      Software Issues a Controller_Reset Command†           15-41

      Software Issues a Controller_Reset Command†
              If the software issues a controller_reset command by setting control register bit[0] to 1, all the CIU
              state machines are reset; the FIFO is not cleared. The DMA sends all remaining bytes to the host. In
              addition to a card-reset, if a FIFO reset is also issued, then:†
              • Any pending DMA transfer on the bus completes correctly†
              • DMA data read is ignored†
              • Write data is unknown (x)†
              Additionally, if dma_reset is also issued, any pending DMA transfer is abruptly terminated. When the
              DW-DMA/Non-DW-DMA is used, the DMA controller channel should also be reset and reprogrammed.†
              If any of the previous data commands do not properly terminate, then the software should issue the FIFO
              reset in order to remove any residual data, if any, in the FIFO. After asserting the FIFO reset, you should
              wait until this bit is cleared.†

      Data-Transfer Requirement Between the FIFO and Host†
              One data-transfer requirement between the FIFO and host is that the number of transfers should be a
              multiple of the FIFO data width (F_DATA_WIDTH). For example, if F_DATA_WIDTH = 32 and you want to
              write only 15 bytes to an SD_MMC_CEATA card (BYTCNT), the host should write 16 bytes to the FIFO or
              program the DMA to do 16-byte transfers, if external DMA mode is enabled. The software can still
              program the Byte Count register to only 15, at which point only 15 bytes will be transferred to the card.
              Similarly, when 15 bytes are read from a card, the host should still read all 16 bytes from the FIFO.†
              It is recommended that you not change the FIFO threshold register in the middle of data transfers when
              DW-DMA/Non-DW-DMA mode is chosen.†

      Initialization†
              After the power and clock to the controller are stable, the controller active-low reset is asserted. The reset
              sequence initializes the registers, FIFO buffer pointers, DMA interface controls, and state machines in the
              controller.†




 SD/MMC Controller                                                                                          Altera Corporation

         Send Feedback
<!-- p.15-42 (pdf 1016) -->
                                                                                                                         cv_5v4
    15-42      Power-On Reset Sequence                                                                                2020.02.28

      Figure 15-14: SD/MMC Controller Initialization Sequence†


                                                          Assert Active-Low Reset



                                                            Enable Power to Card



                                                             Set Interrupt Masks



                                                           Enumerate Card Stack



                                                      Set the Clock Source Assignments



                                                        Set Other Controller Registers



      Power-On Reset Sequence
               Software must perform the following steps after the power-on-reset:
               1. Before enabling power to the card, confirm that the voltage setting to the voltage regulator is correct. †
               2. Enable power to the card by setting the power enable bit (power_enable) in the power enable register
                  (pwren) to 1. Wait for the power ramp-up time before proceeding to the next step.†
               3. Set the interrupt masks by resetting the appropriate bits to 0 in the intmask register.†
               4. Set the int_enable bit of the ctrl register to 1.†
                  Note: Intel recommends that you write 0xFFFFFFFF to the rintsts register to clear any pending
                         interrupts before setting the int_enable bit to 1.†
               5. Discover the card stack according to the card type. For discovery, you must restrict the clock frequency
                  to 400 kHz in accordance with SD/MMC/CE-ATA standards. For more information, refer to
                  Enumerated Card Stack.†
               6. Set the clock source assignments. Set the card frequency using the clkdiv and clksrc registers of the
                  controller. For more information, refer to Clock Setup.†
               7. The following common registers and fields can be set during initialization process:†




Altera Corporation                                                                                          SD/MMC Controller

                                                                                                             Send Feedback
<!-- p.15-43 (pdf 1017) -->
cv_5v4
2020.02.28                                                                                  Enumerated Card Stack     15-43

                     • The response timeout field (response_timeout) of the tmout register. A typical value is 0x40.†
                     • The data timeout field (data_timeout) of the tmout register, highest of the following:†
                        • 10 * NAC†
                           NAC = card device total access time†
                           = 10 * ((TAAC * FOP) + (100 * NSAC))†
                           where:†
                           TAAC = Time-dependent factor of the data access time†
                           FOP = The card clock frequency used for the card operation†
                          NSAC = Worst-case clock rate-dependent factor of the data access time†
                        • Host FIFO buffer latency†
                           On read: Time elapsed before host starts reading from a full FIFO buffer†
                          On write: Time elapsed before host starts writing to an empty FIFO buffer†
                     • Debounce counter register (debnce). A typical debounce value is 25 ms.†
                     • TX watermark field (tx_wmark) of the FIFO threshold watermark register (fifoth). Typically, the
                       threshold value is set to 512, which is half the FIFO buffer depth.†
                     • RX watermark field (rx_wmark) of the fifoth register. Typically, the threshold value is set to 511.†
                 These registers do not need to be changed with every SD/MMC/CE-ATA command. Set them to a typical
                 value according to the SD/MMC/CE-ATA specifications.
                 Related Information
                 • Clock Setup on page 15-46
                   Refer to this section for information on setting the clock source assignments.
                 • Enumerated Card Stack on page 15-43
                   Refer to this section for information on discovering the card stack according to the card type.

      Enumerated Card Stack
                 The card stack performs the following tasks:
                 •   Discovers the connected card †
                 •   Sets the relative Card Address Register (RCA) in the connected card†
                 •   Reads the card specific information†
                 •   Stores the card specific information locally†
                 The card connected to the controller can be an MMC, CE-ATA, SD or SDIO (including IO ONLY, MEM
                 ONLY and COMBO) card.

             Identifying the Connected Card Type
                To identify the connected card type, the following discovery sequence is needed:
                 1. Reset the card width 1 or 4 bit (card_width2) and card width 8 bit (card_width1) fields in the ctype
                    register to 0.
                 2. Identify the card type as SD, MMC, SDIO or SDIO-COMBO:




 SD/MMC Controller                                                                                           Altera Corporation

         Send Feedback
<!-- p.15-44 (pdf 1018) -->
                                                                                                                      cv_5v4
    15-44       Card Type is Either SDIO COMBO or Still in Initialization                                          2020.02.28

                     a. Send an SD/SDIO IO_SEND_OP_COND (CMD5) command with argument 0 to the card.
                     b. Read resp0 on the controller. The response to the IO_SEND_OP_COND command gives the
                        voltage that the card supports.
                     c. Send the IO_SEND_OP_COND command, with the desired voltage window in the arguments. This
                        command sets the voltage window and makes the card exit the initialization state.
                     d. Check bit 27 in resp0:
                     • If bit 27 is 0, the SDIO card is IO ONLY. In this case, proceed to step 5.
                     • If bit 27 is 1, the card type is SDIO COMBO. Continue with the following steps.
               3. Go to Card Type is Either SDIO COMBO or Still in Initialization on page 15-44.
               4. Go to Determine if Card is a CE-ATA 1.1, CE-ATA 1.0, or MMC Device on page 15-45.
               5. At this point, the software has determined the card type as SD/SDHC, SDIO or SDIO-COMBO. Now it
                  must enumerate the card stack according to the type that has been discovered.
               6. Set the card clock source frequency to the frequency of identification clock rate, 400 KHz. Use one of
                  the following discovery command sequences:
                     • For an SD card or an SDIO memory section, send the following SD/SDIO command sequence:
                       • GO_IDLE_STATE
                       • SEND_IF_COND
                       • SD_SEND_OP_COND (ACMD41)
                       • ALL_SEND_CID (CMD2)
                       • SEND_RELATIVE_ADDR (CMD3)
                     • For an SDIO card, send the following command sequence:
                       • IO_SEND_OP_COND
                       • If the function count is valid, send the SEND_RELATIVE_ADDR command.
                     • For an MMC, send the following command sequence:
                     • GO_IDLE_STATE
                     • SEND_OP_COND (CMD1)
                     • ALL_SEND_CID
                     • SEND_RELATIVE_ADDR
               7. You can change the card clock frequency after discovery by writing a value to the clkdiv register that
                  divides down the sdmmc_clk clock.
                     The following list shows typical clock frequencies for various types of cards:
                     •   SD memory card, 25 MHz†
                     •   MMC card device, 12.5 MHz†
                     •   Full speed SDIO, 25 MHz†
                     •   Low speed SDIO, 400 kHz†
               Related Information
               SD Association
               To learn more about how SD technology works, visit the SD Association website (www.sdcard.org).

            Card Type is Either SDIO COMBO or Still in Initialization
               Only continue with this step if the SDIO card type is COMBO or there is no response received from the
               previous IO_SEND_OP_COND command. Otherwise, skip to step 5 of the Identifying the Connected Card
               Type section.
               1. Send the SD/SDIO SEND_IF_COND (CMD8) command with the following arguments:


Altera Corporation                                                                                       SD/MMC Controller

                                                                                                          Send Feedback
<!-- p.15-45 (pdf 1019) -->
cv_5v4
2020.02.28                                                Determine if Card is a CE-ATA 1.1, CE-ATA 1.0, or MMC Device    15-45

                   • Bit[31:12] = 0x0 (reserved bits)†
                   • Bit[11:8] = 0x1 (supply voltage value)†
                   • Bit[7:0] = 0xAA (preferred check pattern by SD memory cards compliant with SDIO Simplified
                     Specification Version 2.00 and later.)†
                   Refer to SDIO Simplified Specification Version 2.00 as described on the SD Association website.
                   • If a response is received to the previous SEND_IF_COND command, the card supports SD High-
                      Capacity, compliant with SD Specifications, Part 1, Physical Layer Simplified Specification Version
                      2.00.
                   • If no response is received, proceed to the next decision statement.
                2. Send the SD_SEND_OP_COND (ACMD41) command with the following arguments:
                   •   Bit[31] = 0x0 (reserved bits)†
                   •   Bit[30] = 0x1 (high capacity status)†
                   •   Bit[29:25] = 0x0 (reserved bits)†
                   •   Bit[24] = 0x1 (S18R --supports voltage switching for 1.8V)†
                   •   Bit[23:0] = supported voltage range†
                   • If the previous SD_SEND_OP_COND command receives a response, then the card type is SDHC.
                      Otherwise, the card is MMC or CE-ATA. In either case, skip the following steps and proceed to step
                      5 of the "Identifying the Connected Card Type" section.
                   • If the initial SEND_IF_COND command does not receive a response, then the card does not
                      support High Capacity SD2.0. Now, proceed to step step 3.
                3. Next, issue the GO_IDLE_STATE command followed by the SD_SEND_OP_COND command with
                   the following arguments:
                   •   Bit[31] = 0x0 (reserved bits)†
                   •   Bit[30] = 0x0 (high capacity status)†
                   •   Bit[29:24] = 0x0 (reserved bits)†
                   •   Bit[23:0] = supported voltage range†
                   If a response is received to the previous SD_SEND_OP_COND command, the card is SD type.
                   Otherwise, the card is MMC or CE-ATA.
                   Note: You must issue the SEND_IF_COND command prior to the first SD_SEND_OP_COND
                         command, to initialize the High Capacity SD memory card. The card returns busy as a response
                         to the SD_SEND_OP_COND command when any of the following conditions are true:
                          • The card executes its internal initialization process.
                          • A SEND_IF_COND command is not issued before the SD_SEND_OP_COND command.
                          • The ACMD41 command is issued. In the command argument, the Host Capacity Support
                            (HCS) bit is set to 0, for a high capacity SD card.

             Determine if Card is a CE-ATA 1.1, CE-ATA 1.0, or MMC Device
                Use the following sequence to determine whether the card is a CE-ATA 1.1, CE-ATA 1.0, or MMC device:
                Determine whether the card is a CE-ATA v1.1 card device by attempting to select ATA mode.
                1. Send the SD/SDIO SEND_IF_COND command, querying byte 504 (S_CMD_SET) of the EXT_CSD
                   register block in the external card.


 SD/MMC Controller                                                                                               Altera Corporation

         Send Feedback
<!-- p.15-46 (pdf 1020) -->
                                                                                                                        cv_5v4
    15-46       Clock Setup                                                                                          2020.02.28

                   If bit 4 is set to 1, the card device supports ATA mode.
                2. Send the SWITCH_FUNC (CMD6) command, setting the ATA bit (bit 4) of the EXT_CSD register
                   slice 191 (CMD_SET) to 1.
                   This command selects ATA mode and activates the ATA command set.
                3. You can verify the currently selected mode by reading it back from byte 191 of the EXT_CSD register.
                4. Skip to step 5 of the Identifying the Connected Card Type section.
                     If the card device does not support ATA mode, it might be an MMC card or a CE-ATA v1.0 card.
                     Proceed to the next section to determine whether the card is a CE-ATA 1.0 card device or an MMC
                     card device.
                Determine whether the card is a CE-ATA 1.0 card device or an MMC card device by sending the
                RW_REG command.
                If a response is received and the response data contains the CE-ATA signature, the card is a CE-ATA 1.0
                card device. Otherwise, the card is an MMC card device.

      Clock Setup
                The following registers of the SD/MMC controller allow software to select the desired clock frequency for
                the card:
                • clksrc
                • clkdiv
                • clkena
                The controller loads these registers when it receives an update clocks command.

            Changing the Card Clock Frequency
               To change the card clock frequency, perform the following steps:
                1. Before disabling the clocks, ensure that the card is not busy with any previous data command. To do so,
                   verify that the data_busy bit of the status register (status) is 0.
                2. Reset the cclk_enable bit of the clkena register to 0, to disable the card clock generation.
                3. Reset the clksrc register to 0.
                4. Set the following bits in the cmd register to 1:
                   • update_clk_regs_only—Specifies the update clocks command†
                   • wait_prvdata_complete—Ensures that clock parameters do not change until any ongoing data
                      transfer is complete†
                   • start_cmd—Initiates the command†
                5. Wait until the start_cmd and update_clk_regs_only bits change to 0. There is no interrupt when the
                   clock modification completes. The controller does not set the command_done bit in the rintsts register
                   upon command completion. The controller might signal a hardware lock error if it already has another
                   command in the queue. In this case, return to Step 4.
                   For information about hardware lock errors, refer to the "Interrupt and Error Handling" chapter.
                6. Reset the sdmmc_clk_enable bit to 0 in the enable register of the clock manager peripheral PLL group
                   (perpllgrp).
                7. In the control register (ctrl) of the SDMMC controller group (sdmmcgrp) in the system manager, set
                   the drive clock phase shift select (drvsel) and sample clock phase shift select (smplsel) bits to specify
                   the required phase shift value.
                8. Set the sdmmc_clk_enable bit in the Enable register of the clock manager perpllgrp group to 1.
                9. Set the clkdiv register of the controller to the correct divider value for the required clock frequency.
                10.Set the cclk_enable bit of the clkena register to 1, to enable the card clock generation.


Altera Corporation                                                                                         SD/MMC Controller

                                                                                                             Send Feedback
<!-- p.15-47 (pdf 1021) -->
cv_5v4
2020.02.28                                                                      Controller/DMA/FIFO Buffer Reset Usage      15-47

                    You can also use the clkena register to enable low-power mode, which automatically stops the
                    sdmmc_cclk_out clock when the card is idle for more than eight clock cycles.

                 Related Information
                 Interrupt and Error Handling on page 15-73
                 Refer to this section for information about hardware lock errors.

      Controller/DMA/FIFO Buffer Reset Usage
                 The following list shows the effect of reset on various parts in the SD/MMC controller:†
                 • Controller reset—resets the controller by setting the controller_reset bit in the ctrl register to 1.
                   Controller reset resets the CIU and state machines, and also resets the BIU-to-CIU interface. Because
                   this reset bit is self-clearing, after issuing the reset, wait until this bit changes to 0.†
                 • FIFO buffer reset—resets the FIFO buffer by setting the FIFO reset bit (fifo_reset) in the ctrl
                   register to 1. FIFO buffer reset resets the FIFO buffer pointers and counters in the FIFO buffer. Because
                   this reset bit is self-clearing, after issuing the reset, wait until this bit changes to 0.†
                 • DMA reset—resets the internal DMA controller logic by setting the DMA reset bit (dma_reset) in the
                   ctrl register to 1, which immediately terminates any DMA transfer in progress. Because this reset bit
                   is self-clearing, after issuing the reset, wait until this bit changes to 0.†
                 Note: Ensure that the DMA is idle before performing a DMA reset. Otherwise, the L3 interconnect might
                       be left in an indeterminate state.†
                 Intel recommends setting the controller_reset, fifo_reset, and dma_reset bits in the ctrl register to
                 1 first, and then resetting the rintsts register to 0 using another write, to clear any resultant interrupt.

      Enabling ECC
                 1. Turn on the ECC hardware, but disable the interrupts.
                 2. Initialize the SRAM in the peripheral.(51)
                 3. Clear the ECC event bits, because these bits may have become asserted after Step 1.
                 4. Enable the ECC interrupts now that the ECC bits have been set.

      Enabling FIFO Buffer ECC
                 To protect the FIFO buffer data with ECC, you must enable the ECC feature before performing any
                 operations with the SD/MMC controller. Perform the following steps to enable the FIFO buffer ECC
                 feature:
                 1. Verify there are no commands committed to the controller.
                 2. Ensure that the FIFO buffer is initialized. Initialize the FIFO buffer by writing 0 to all 1024 FIFO buffer
                    locations. A FIFO buffer write to any address from 0x200 to the maximum FIFO buffer size is valid.
                 3. Set the SDMMC RAM ECC single and double, correctable error interrupt status bits (serrporta,
                    derrporta, serrportb, and derrportb) to 1 in the sdmmc register in the eccgrp group of the system
                    manager, to clear any previously-detected ECC errors.
                 4. Reset the FIFO buffer by setting the fifo_reset bit to 1 in the ctrl register. This action resets pointers
                    and counters in the FIFO buffer. This reset bit is self-clearing, so after issuing the reset, wait until the bit
                    changes to 0.
                 5. Set the en bit in sdmmc register in eccgrp group of the system manager to 1, to enable ECC for the
                    FIFO buffer in SD/MMC controller.

        (51)
               This is the case for the following peripherals: SD/MMC, NAND, On-Chip, DMA, USB, and EMAC.

 SD/MMC Controller                                                                                                 Altera Corporation

          Send Feedback
<!-- p.15-48 (pdf 1022) -->
                                                                                                                          cv_5v4
    15-48      Non-Data Transfer Commands                                                                              2020.02.28

      Non-Data Transfer Commands
               To send any non-data transfer command, the software needs to write the cmd register and the cmdarg
               register with appropriate parameters. Using these two registers, the controller forms the command and
               sends it to the CMD pin. The controller reports errors in the command response through the error bits of
               the rintsts register.†
               When a response is received—either erroneous or valid—the controller sets the command_done bit in the
               rintsts register to 1. A short response is copied to resp0, while a long response is copied to all four
               response registers (resp0, resp1, resp2, and resp3).† For long responses, bit 31 of resp3 represents the
               MSB and bit 0 of resp0 represents the LSB.†
               For basic and non-data transfer commands, perform the following steps:
               1. Write the cmdarg register with the appropriate command argument parameter.†
               2. Write the cmd register with the settings in Register Settings for Non-Data Transfer Command.†
               3. Wait for the controller to accept the command. The start_cmd bit changes to 0 when the command is
                  accepted.†
                     The following actions occur when the command is loaded into the controller:†
                  • If no previous command is being processed, the controller accepts the command for execution and
                      resets the start_cmd bit in the cmd register to 0. If a previous command is being processed, the
                      controller loads the new command in the command buffer.†
                  • If the controller is unable to load the new command—that is, a command is already in progress, a
                      second command is in the buffer, and a third command is attempted—the controller generates a
                      hardware lock error.†
               4. Check if there is a hardware lock error.†
               5. Wait for command execution to complete. After receiving either a response from a card or response
                  timeout, the controller sets the command_done bit in the rintsts register to 1. Software can either poll
                  for this bit or respond to a generated interrupt (if enabled).†
               6. Check if the response timeout boot acknowledge received (bar), rcrc, or re bit is set to 1. Software can
                  either respond to an interrupt raised by these errors or poll the re, rcrc, and bar bits of the rintsts
                  register. If no response error is received, the response is valid. If required, software can copy the
                  response from the response registers.†
               Note: Software cannot modify clock parameters while a command is being executed.†
               Related Information
               cmd Register Settings for Non-Data Transfer Command† on page 15-48
               Refer to this table for information about Non-Data Transfer commands.

      cmd Register Settings for Non-Data Transfer Command†

      Table 15-20: Default
                          Parameter                      Value                             Comment
            start_cmd                                1              This bit resets itself to 0 after the command is
                                                                    committed.

            use_hold_reg                             1 or 0         Choose the value based on the speed mode used.




Altera Corporation                                                                                          SD/MMC Controller

                                                                                                             Send Feedback
<!-- p.15-49 (pdf 1023) -->
cv_5v4
2020.02.28                                    cmd Register Settings for Non-Data Transfer Command†     15-49

                         Parameter       Value                              Comment
             update_clk_regs_only    0               Indicates that the command is not a clock update
                                                     command

             data_expected           0               Indicates that the command is not a data
                                                     command

             card_number             1               For one card

             cmd_index               Command         Set this parameter to the command number. For
                                     Index           example, set to 8 for the SD/SDIO SEND_IF_
                                                     COND (CMD8) command.

             send_initialization     0 or 1          1 for card reset commands such as the SD/SDIO
                                                     GO_IDLE_STATE command
                                                     0 otherwise

             stop_abort_cmd          0 or 1          1 for a command to stop data transfer, such as the
                                                     SD/SDIO STOP_TRANSMISSION command
                                                     0 otherwise

             response_length         0 or 1          1 for R2 (long) response
                                                     0 for short response

             response_expect         0 or 1          0 for commands with no response, such as SD/
                                                     SDIO GO_IDLE_STATE, SET_DSR (CMD4), or
                                                     GO_INACTIVE_STATE (CMD15).
                                                     1 otherwise


      Table 15-21: User Selectable
                         Parameter       Value                              Comment
             wait_prvdata_complete   1               Before sending a command on the command line,
                                                     the host must wait for completion of any data
                                                     command already in process. Intel recommends
                                                     that you set this bit to 1, unless the current
                                                     command is to query status or stop data transfer
                                                     when transfer is in progress.

             check_response_crc      1 or 0          1 if the response includes a valid CRC, and the
                                                     software is required to crosscheck the response
                                                     CRC bits.
                                                     0 otherwise




 SD/MMC Controller                                                                            Altera Corporation

         Send Feedback
<!-- p.15-50 (pdf 1024) -->
                                                                                                                         cv_5v4
    15-50      Data Transfer Commands                                                                                 2020.02.28

      Data Transfer Commands
               Data transfer commands transfer data between the memory card and the controller. To issue a data
               command, the controller requires a command argument, total data size, and block size. Data transferred to
               or from the memory card is buffered by the controller FIFO buffer.†

      Confirming Transfer State
               Before issuing a data transfer command, software must confirm that the card is not busy and is in a
               transfer state, by performing the following steps:†
               1. Issue an SD/SDIO SEND_STATUS (CMD13) command. The controller sends the status of the card as
                  the response to the command.†
               2. Check the card’s busy status.†
               3. Wait until the card is not busy.†
               4. Check the card’s transfer status. If the card is in the stand-by state, issue an SD/SDIO SELECT/
                  DESELECT_CARD (CMD7) command to place it in the transfer state.†

      Busy Signal After CE-ATA RW_BLK Write Transfer
               During CE-ATA RW_BLK write transfers, the MMC busy signal might be asserted after the last block. If
               the CE-ATA card device interrupt is disabled (the nIEN bit in the card device’s ATA control register is set
               to 1), the dto bit in the rintsts register is set to 1 even though the card sends MMC BUSY. The host
               cannot issue the CMD60 command to check the ATA busy status after a CMD61 command. Instead, the
               host must perform one of the following actions:†
               • Issue the SEND_STATUS command and check the MMC busy status before issuing a new CMD60
                 command†
               • Issue the CMD39 command and check the ATA busy status before issuing a new CMD60 command†
               For the data transfer commands, software must set the ctype register to the bus width that is programmed
               in the card.†

      Data Transfer Interrupts
               The controller generates an interrupt for different conditions during data transfer, which are reflected in
               the following rintsts register bits:†
               1. dto—Data transfer is over or terminated. If there is a response timeout error, the controller does not
                  attempt any data transfer and the Data Transfer Over bit is never set.†
               2. Transmit FIFO data request bit (txdr)—The FIFO buffer threshold for transmitting data is reached;
                  software is expected to write data, if available, into the FIFO buffer.†
               3. Receive FIFO data request bit (rxdr)—The FIFO buffer threshold for receiving data is reached;
                  software is expected to read data from the FIFO buffer.†
               4. hto—The FIFO buffer is empty during transmission or is full during reception. Unless software
                  corrects this condition by writing data for empty condition, or reading data for full condition, the
                  controller cannot continue with data transfer. The clock to the card is stopped.†
               5. bds—The card has not sent data within the timeout period.†
               6. dcrc—A CRC error occurred during data reception.†
               7. sbe—The start bit is not received during data reception.†
               8. ebe—The end bit is not received during data reception, or for a write operation. A CRC error is
                  indicated by the card.†
               dcrc, sbe, and ebe indicate that the received data might have errors. If there is a response timeout, no data
               transfer occurs.†



Altera Corporation                                                                                         SD/MMC Controller

                                                                                                             Send Feedback
<!-- p.15-51 (pdf 1025) -->
cv_5v4
2020.02.28                                                                     Single-Block or Multiple-Block Read     15-51

      Single-Block or Multiple-Block Read
              To implement a single-block or multiple-block read, the software performs the following steps:†
              1. Write the data size in bytes to the bytcnt register. For a multi-block read, bytcnt must be a multiple of
                 the block size.†
              2. Write the block size in bytes to the blksiz register. The controller expects data to return from the card
                 in blocks of size blksiz.†
              3. If the read round trip delay, including the card delay, is greater than half of sdmmc_clk_divided, write
                 to the card threshold control register (cardthrctl) to ensure that the card clock does not stop in the
                 middle of a block of data being transferred from the card to the host. For more information, refer to
                 Card Read Threshold.†
                 Note: If the card read threshold enable bit (cardrdthren) is 0, the host system must ensure that the
                         RX FIFO buffer does not become full during a read data transfer by ensuring that the RX FIFO
                         buffer is read at a rate faster than that at which data is written into the FIFO buffer. Otherwise,
                         an overflow might occur.†
              4. Write the cmdarg register with the beginning data address for the data read.†
              5. Write the cmd register with the parameters listed in cmd Register Settings for Single-Block and Multiple-
                 Block Reads. For SD and MMC cards, use the SD/SDIO READ_SINGLE_BLOCK (CMD17) command
                 for a single-block read and the READ_MULTIPLE_BLOCK (CMD18) command for a multiple-block
                 read. For SDIO cards, use the IO_RW_EXTENDED (CMD53) command for both single-block and
                 multiple-block transfers. The command argument for (CMD53) is shown in the figure, below. After
                 writing to the cmd register, the controller starts executing the command. When the command is sent to
                 the bus, the Command Done interrupt is generated.†
              6. Software must check for data error interrupts, reported in the dcrc, bds, sbe, and ebe bits of the
                 rintsts register. If required, software can terminate the data transfer by sending an SD/SDIO STOP
                 command.†
              7. Software must check for host timeout conditions in the rintsts register:†
                 • Receive FIFO buffer data request†
                 • Data starvation from host—the host is not reading from the FIFO buffer fast enough to keep up
                   with data from the card. To correct this condition, software must perform the following steps:†
                     • Read the fifo_count field of the status register†
                     • Read the corresponding amount of data out of the FIFO buffer†
                 In both cases, the software must read data from the FIFO buffer and make space in the FIFO buffer for
                 receiving more data.†
              8. When a DTO interrupt is received, the software must read the remaining data from the FIFO buffer.†




 SD/MMC Controller                                                                                            Altera Corporation

         Send Feedback
<!-- p.15-52 (pdf 1026) -->
                                                                                                                                 cv_5v4
    15-52      cmd Register Settings for Single-Block and Multiple-Block Reads†                                               2020.02.28

      Figure 15-15: Command Argument for IO_RW_EXTENDED (CMD53)†

                                                             6         1    3     1 1        17                   9




                       Command Index
                              R/W/Flag
                      Function Number
                            Block Mode
                               OP code
                       Register address
                      Byte/Block Count




               Related Information
               • Card Read Threshold on page 15-70
                 Refer to this section for information about the thresholds for a card read.
               • cmd Register Settings for Single-Block and Multiple-Block Reads† on page 15-52
                 Refer to this table for information about the settings for Single-Block and Multiple-Block Reads.

            cmd Register Settings for Single-Block and Multiple-Block Reads†

      Table 15-22: cmd Register Settings for Single-Block and Multiple-Block Reads (Default)
                            Parameter                            Value                            Comment
                           start_cmd                               1       This bit resets itself to 0 after the command is
                                                                           committed.
                         use_hold_reg                            1 or 0    Choose the value based on speed mode used.
                     update_clk_regs_only                          0       Does not need to update clock parameters
                        data_expected                              1       Data command
                          card_number                              1       For one card
                        transfer_mode                              0       Block transfer




Altera Corporation                                                                                               SD/MMC Controller

                                                                                                                   Send Feedback
<!-- p.15-53 (pdf 1027) -->
cv_5v4
2020.02.28                                                                  Single-Block or Multiple-Block Write    15-53

                          Parameter                      Value                            Comment
                 send_initialization                       0       1 for a card reset command such as the SD/SDIO
                                                                   GO_IDLE_STATE command
                                                                   0 otherwise

                       stop_abort_cmd                      0       1 for a command to stop data transfer such as the
                                                                   SD/SDIO STOP_TRANSMISSION command
                                                                   0 otherwise

                       send_auto_stop                    0 or 1    Refer to Auto Stop for information about how to
                                                                   set this parameter.
                         read_write                        0       Read from card
                      response_length                      0       1 for R2 (long) response
                                                                   0 for short response

                      response_expect                    1 or 0    0 for commands with no response, such as SD/
                                                                   SDIO GO_IDLE_STATE, SET_DSR, and GO_
                                                                   INACTIVE_STATE.
                                                                   1 otherwise


      Table 15-23: cmd Register Settings for Single-Block and Multiple-Block Reads (User Selectable)
                          Parameter                      Value                            Comment
                wait_prvdata_complete                    1 or 0    0 - sends command to CIU immediately
                                                                   1 - sends command after previous data transfer
                                                                   ends

                     check_response_crc                  1 or 0    0 - Controller must not check response CRC
                                                                   1 - Controller must check response CRC

                         cmd_index                     Comman Set this parameter to the command number. For
                                                        d Index example, set to 17 or 18 for SD/SDIO READ_
                                                                SINGLE_BLOCK (CMS17) or READ_
                                                                MULTIPLE_BLOCK (CMD18)



              Related Information
              Auto-Stop on page 15-29
              Refer to this table for information about setting the send_auto_stop parameter.

      Single-Block or Multiple-Block Write
              The following steps comprise a single-block or multiple-block write:

 SD/MMC Controller                                                                                         Altera Corporation

         Send Feedback
<!-- p.15-54 (pdf 1028) -->
                                                                                                                            cv_5v4
    15-54      cmd Register Settings for Single-Block and Multiple-Block Write                                           2020.02.28

               1. Write the data size in bytes to the bytcnt register. For a multi-block write, bytcnt must be a multiple
                  of the block size.†
               2. Write the block size in bytes to the blksiz register. The controller sends data in blocks of size blksiz
                  each.†
               3. Write the cmdarg register with the data address to which data must be written.†
               4. Write data into the FIFO buffer. For best performance, the host software should write data continu‐
                  ously until the FIFO buffer is full.†
               5. Write the cmd register with the parameters listed in cmd Register Settings for Single-Block and Multiple-
                  Block Write. For SD and MMC cards, use the SD/SDIO WRITE_BLOCK (CMD24) command for a
                  single-block write and the WRITE_MULTIPLE_BLOCK (CMD25) command for a multiple-block
                  writes. For SDIO cards, use the IO_RW_EXTENDED command for both single-block and
                  multiple-block transfers.†
                  After writing to the cmd register, the controller starts executing a command if there is no other
                  command already being processed. When the command is sent to the bus, a Command Done interrupt
                  is generated.†
               6. Software must check for data error interrupts; that is, for dcrc, bds, and ebe bits of the rintsts
                  register. If required, software can terminate the data transfer early by sending the SD/SDIO STOP
                  command.†
               7. Software must check for host timeout conditions in the rintsts register: †
                     • Transmit FIFO buffer data request.†
                     • Data starvation by the host—the controller wrote data to the card faster than the host could supply
                       the data.†
                     In both cases, the software must write data into the FIFO buffer.†
                     There are two types of transfers: open-ended and fixed length.†
                     • Open-ended transfers—For an open-ended block transfer, the byte count is 0. At the end of the data
                       transfer, software must send the STOP_TRANSMISSION command (CMD12).†
                     • Fixed-length transfers—The byte count is nonzero. You must already have written the number of
                       bytes to the bytcnt register. The controller issues the STOP command for you if you set the
                       send_auto_stop bit of the cmd register to 1. After completion of a transfer of a given number of
                       bytes, the controller sends the STOP command. Completion of the AUTO_STOP command is
                       reflected by the Auto Command Done interrupt. A response to the AUTO_STOP command is
                       written to the resp1 register. If software does not set the send_auto_stop bit in the cmd register to
                       1, software must issue the STOP command just like in the open-ended case.†
               When the dto bit of the rintsts register is set, the data command is complete.†

            cmd Register Settings for Single-Block and Multiple-Block Write

      Table 15-24: cmd Register Settings for Single-Block and Multiple-Block Write (Default)†
                       Parameter                      Value                                Comment
                       start_cmd                        1         This bit resets itself to 0 after the command is committed
                                                                  (accepted by the BIU).

                     use_hold_reg                     1 or 0      Choose the value based on speed mode used.

              update_clk_regs_only                      0         Does not need to update clock parameters




Altera Corporation                                                                                            SD/MMC Controller

                                                                                                                Send Feedback
<!-- p.15-55 (pdf 1029) -->
cv_5v4
2020.02.28                                                                             Stream Read and Write     15-55

                      Parameter                 Value                               Comment
                 data_expected                    1        Data command

                  card_number                     1        For one card

                 transfer_mode                    0        Block transfer

             send_initialization                  0        Can be 1, but only for card reset commands such as SD/
                                                           SDIO GO_IDLE_STATE

                stop_abort_cmd                    0        Can be 1 for commands to stop data transfer such as SD/
                                                           SDIO STOP_TRANSMISSION

                send_auto_stop                  0 or 1     Refer to Auto Stop for information about how to set this
                                                           parameter.

                     read_write                   1        Write to card

               response_length                    0        Can be 1 for R2 (long) responses

                response_expect                   1        Can be 0 for commands with no response. For example,
                                                           SD/SDIO GO_IDLE_STATE, SET_DSR, GO_
                                                           INACTIVE_STATE etc.


      Table 15-25: cmd Register Settings for Single-Block and Multiple-Block Write (User Selectable)†
                      Parameter                 Value                               Comment
             wait_prvdata_complete                1        0—Sends command to the CIU immediately
                                                           1—Sends command after previous data transfer ends

              check_response_crc                  1        0—Controller must not check response CRC
                                                           1—Controller must check response CRC

                     cmd_index               Command Set this parameter to the command number. For
                                               Index example, set to 24 for SD/SDIO WRITE_BLOCK
                                                     (CMD24) or 25 for WRITE_MULTIPLE_BLOCK
                                                     (CMD25).


              Related Information
              Auto-Stop on page 15-29
              Refer to this table for information about setting the send_auto_stop parameter.

      Stream Read and Write
              In a stream transfer, if the byte count is equal to 0, the software must also send the SD/SDIO STOP
              command. If the byte count is not 0, when a given number of bytes completes a transfer, the controller
              sends the STOP command automatically. Completion of this AUTO_STOP command is reflected by the

 SD/MMC Controller                                                                                      Altera Corporation

         Send Feedback
<!-- p.15-56 (pdf 1030) -->
                                                                                                                      cv_5v4
    15-56      Packed Commands                                                                                     2020.02.28

               Auto_command_done interrupt. A response to an AUTO_STOP command is written to the resp1
               register. A stream transfer is allowed only for card interfaces with a 1-bit data bus.†
               A stream read requires the same steps as the block read described in Single-Block or Multiple-Block Read,
               except for the following bits in the cmd register:†
               • transfer_mode = 0x1 (for stream transfer)†
               • cmd_index = 20 (SD/SDIO CMD20)†
               A stream write requires the same steps as the block write mentioned in Single-Block or Multiple-Block
               Write, except for the following bits in the cmd register:†
               • transfer_mode = 0x1 (for stream transfer)†
               • cmd_index = 11 (SD/SDIO CMD11)†
               Related Information
               • Single-Block or Multiple-Block Read on page 15-51
                 Refer to this section for more information about a stream read.
               • Single-Block or Multiple-Block Write on page 15-53
                 Refer to this section for more information about a stream write.

      Packed Commands
               To reduce overhead, read and write commands can be packed in groups of commands—either all read or
               all write—that transfer the data for all commands in the group in one transfer on the bus. Use the SD/
               SDIO SET_BLOCK_COUNT (CMD23) command to state ahead of time how many blocks will be
               transferred. Then issue a single READ_MULTIPLE_BLOCK or WRITE_MULTIPLE_BLOCK command
               to read or write multiple blocks.†
               • SET_BLOCK_COUNT—set block count (number of blocks transferred using the
                 READ_MULTIPLE_BLOCK or WRITE_MULTIPLE_BLOCK command) †
               • READ_MULTIPLE_BLOCK—multiple-block read command †
               • WRITE_MULTIPLE_BLOCK—multiple-block write command†
               Packed commands are organized in packets by the application software and are transparent to the
               controller.†
               Related Information
               JEDEC Global Standards of the Microelectronics Industry
               For more information about packed commands, refer to JEDEC Standard No. 84-A441, available on the
               JEDEC website.

      Transfer Stop and Abort Commands
               This section describes stop and abort commands. The SD/SDIO STOP_TRANSMISSION command can
               terminate a data transfer between a memory card and the controller. The ABORT command can terminate
               an I/O data transfer for only an SDIO card. †

      STOP_TRANSMISSION (CMD12)
               The host can send the STOP_TRANSMISSION (CMD12) command on the CMD pin at any time while a
               data transfer is in progress. Perform the following steps to send the STOP_TRANSMISSION command to
               the SD/SDIO card device:†




Altera Corporation                                                                                       SD/MMC Controller

                                                                                                           Send Feedback
<!-- p.15-57 (pdf 1031) -->
cv_5v4
2020.02.28                                                                                                 ABORT        15-57

                  1. Set the wait_prvdata_complete bit of the cmd register to 0.†
                  2. Set the stop_abort_cmd in the cmd register to 1, which ensures that the CIU stops.†
                  The STOP_TRANSMISSION command is a non-data transfer command.†
                  Related Information
                  Non-Data Transfer Commands on page 15-48
                  Refer to this section for information on the STOP_TRANSMISSION command.

      ABORT
                  The ABORT command can only be used with SDIO cards. To abort the function that is transferring data,
                  program the ABORT function number in the ASx[2:0] bits at address 0x06 of the card common control
                  register (CCCR) in the card device, using the IO_RW_DIRECT (CMD52) command. The CCCR is
                  located at the base of the card space 0x00 – 0xFF.†

                  Note: The ABORT command is a non-data transfer command.†

                  Related Information
                  Non-Data Transfer Commands on page 15-48
                  Refer to this section for information on the ABORT command.

             Sending the ABORT Command
                Perform the following steps to send the ABORT command to the SDIO card device:†

                  1. Set the cmdarg register to include the appropriate command argument parameters listed in cmdarg
                     Register Settings for SD/SDIO ABORT Command.†
                  2. Send the IO_RW_DIRECT command by setting the following fields of the cmd register:†
                     • Set the command index to 0x52 (IO_RW_DIRECT).†
                     • Set the stop_abort_cmd bit of the cmd register to 1 to inform the controller that the host aborted
                        the data transfer.†
                     • Set the wait_prvdata_complete bit of the cmd register to 0.†
                  3. Wait for the cmd bit in the rintsts register to change to 1.†
                  4. Read the response to the IO_RW_DIRECT command (R5) in the response registers for any errors.†
                  For more information about response values, refer to the Physical Layer Simplified Specification, Version
                  3.01, available on the SD Association website.
                  Related Information
                  SD Association
                  To learn more about how SD technology works, visit the SD Association website (www.sdcard.org).

             cmdarg Register Settings for SD/SDIO ABORT Command†

      Table 15-26: cmdarg Register Settings for SD/SDIO ABORT Command
                      Bits                         Contents                                     Value

             31                         R/W flag                         1

             30:28                      Function number                  0, for access to the CCCR in the card device


 SD/MMC Controller                                                                                            Altera Corporation

         Send Feedback
<!-- p.15-58 (pdf 1032) -->
                                                                                                                            cv_5v4
    15-58          Internal DMA Controller Operations                                                                    2020.02.28

                        Bits                            Contents                                  Value

            27                            RAW flag                        1, if needed to read after write

            26                            Don't care                                                 -

            25:9                          Register address                0x06

            8                             Don't care                                                 -

            7:0                           Write data                      Function number to abort


      Internal DMA Controller Operations
                  For better performance, you can use the internal DMA controller to transfer data between the host and the
                  controller. This section describes the internal DMA controller’s initialization process, and transmission
                  sequence, and reception sequence.

      Internal DMA Controller Initialization
                  To initialize the internal DMA controller, perform the following steps:†
                  1. Set the required bmod register bits: †
                     • If the internal DMA controller enable bit (de) of the bmod register is set to 0 during the middle of a
                        DMA transfer, the change has no effect. Disabling only takes effect for a new data transfer
                        command.†
                     • Issuing a software reset immediately terminates the transfer. Prior to issuing a software reset, Intel
                        recommends the host reset the DMA interface by setting the dma_reset bit of the ctrl register to
                        1.†
                     • The pbl field of the bmod register is read-only and a direct reflection of the contents of the DMA
                        multiple transaction size field (dw_dma_multiple_transaction_size) in the fifoth register.†
                     • The fb bit of the bmod register has to be set appropriately for system performance.†
                  2. Write to the idinten register to mask unnecessary interrupt causes according to the following
                     guidelines:†
                     • When a Descriptor Unavailable interrupt is asserted, the software needs to form the descriptor,
                        appropriately set its own bit, and then write to the poll demand register (pldmnd) for the internal
                        DMA controller to re-fetch the descriptor.†
                     • It is always appropriate for the software to enable abnormal interrupts because any errors related to
                        the transfer are reported to the software.†
                  3. Populate either a transmit or receive descriptor list in memory. Then write the base address of the first
                     descriptor in the list to the internal DMA controller’s descriptor list base address register (dbaddr). The
                     DMA controller then proceeds to load the descriptor list from memory. Internal DMA Controller
                     Transmission Sequences and Internal DMA Controller Reception Sequences describe this step in detail. †
                  Related Information
                  • Internal DMA Controller Transmission Sequences on page 15-59
                    Refer to this section for information about the Internal DMA Controller Transmission Sequences.
                  • Internal DMA Controller Reception Sequences on page 15-59
                    Refer to this section for information about the Internal DMA Controller Reception Sequences.




Altera Corporation                                                                                             SD/MMC Controller

                                                                                                                Send Feedback
<!-- p.15-59 (pdf 1033) -->
cv_5v4
2020.02.28                                                        Internal DMA Controller Transmission Sequences     15-59

      Internal DMA Controller Transmission Sequences
              To use the internal DMA controller to transmit data, perform the following steps:
              1. The host sets up the Descriptor fields (DES0—DES3) for transmission and sets the OWN bit
                 (DES0[31]) to 1. The host also loads the data buffer in system memory with the data to be written to
                 the SD card.†
              2. The host writes the appropriate write data command (SD/SDIO WRITE_BLOCK or
                 WRITE_MULTIPLE_BLOCK) to the cmd register. The internal DMA controller determines that a write
                 data transfer needs to be performed.†
              3. The host sets the required transmit threshold level in the tx_wmark field in the fifoth register.†
              4. The internal DMA controller engine fetches the descriptor and checks the OWN bit. If the OWN bit is
                 set to 0, the host owns the descriptor. In this case, the internal DMA controller enters the suspend state
                 and asserts the Descriptor Unable interrupt. The host then needs to set the descriptor OWN bit to 1
                 and release the DMA controller by writing any value to the pldmnd register.†
              5. The host must write the descriptor base address to the dbaddr register.†
              6. The internal DMA controller waits for the Command Done (CD) bit in the rintsts register to be set to
                 1, with no errors from the BIU. This condition indicates that a transfer can be done.†
              7. The internal DMA controller engine waits for a DMA interface request from BIU. The BIU divides each
                 transfer into smaller chunks. Each chunk is an internal request to the DMA. This request is generated
                 based on the transmit threshold value.†
              8. The internal DMA controller fetches the transmit data from the data buffer in the system memory and
                 transfers the data to the FIFO buffer in preparation for transmission to the card.†
              9. When data spans across multiple descriptors, the internal DMA controller fetches the next descriptor
                 and continues with its operation with the next descriptor. The Last Descriptor bit in the descriptor
                 DES0 field indicates whether the data spans multiple descriptors or not.†
              10.When data transmission is complete, status information is updated in the idsts register by setting the
                 ti bit to 1, if enabled. Also, the OWN bit is set to 0 by the DMA controller by updating the DES0 field
                 of the descriptor.†

      Internal DMA Controller Reception Sequences
              To use the internal DMA controller to receive data, perform the following steps:
              1. The host sets up the descriptor fields (DES0—DES3) for reception and sets the OWN (DES0 [31]) to 1.†
              2. The host writes the read data command to the cmd register in BIU. The internal DMA controller
                 determines that a read data transfer needs to be performed.†
              3. The host sets the required receive threshold level in the rx_wmark field in the fifoth register.†
              4. The internal DMA controller engine fetches the descriptor and checks the OWN bit. If the OWN bit is
                 set to 0, the host owns the descriptor. In this case, the internal DMA controller enters suspend state and
                 asserts the Descriptor Unable interrupt. The host then must set the descriptor OWN bit to 1 and release
                 the DMA controller by writing any value to the pldmnd register.†
              5. The host must write the descriptor base address to the dbaddr register.†
              6. The internal DMA controller waits for the CD bit in the rintsts register to be set to 1, with no errors
                 from the BIU. This condition indicates that a transfer can be done.†
              7. The internal DMA controller engine waits for a DMA interface request from the BIU. The BIU divides
                 each transfer into smaller chunks. Each chunk is an internal request to the DMA. This request is
                 generated based on the receive threshold value.†



 SD/MMC Controller                                                                                          Altera Corporation

         Send Feedback
<!-- p.15-60 (pdf 1034) -->
                                                                                                                          cv_5v4
    15-60       Commands for SDIO Card Devices                                                                         2020.02.28

                8. The internal DMA controller fetches the data from the FIFO buffer and transfers the data to system
                   memory.†
                9. When data spans across multiple descriptors, the internal DMA controller fetches the next descriptor
                   and continues with its operation with the next descriptor. The Last Descriptor bit in the descriptor
                   indicates whether the data spans multiple descriptors or not.†
                10.When data reception is complete, status information is updated in the idsts register by setting the ri
                   bit to 1, if enabled. Also, the OWN bit is set to 0 by the DMA controller by updating the DES0 field of
                   the descriptor.†

      Commands for SDIO Card Devices
                This section describes the commands to temporarily halt the transfers between the controller and SDIO
                card device.

      Suspend and Resume Sequence
                For SDIO cards, a data transfer between an I/O function and the controller can be temporarily halted
                using the SUSPEND command. This capability might be required to perform a high-priority data transfer
                with another function. When desired, the suspended data transfer can be resumed using the RESUME
                command.†
                The SUSPEND and RESUME operations are implemented by writing to the appropriate bits in the CCCR
                (Function 0) of the SDIO card. To read from or write to the CCCR, use the controller’s IO_RW_DIRECT
                command.†

            Suspend
               To suspend data transfer, perform the following steps:†
                1. Check if the SDIO card supports the SUSPEND/RESUME protocol by reading the SBS bit in the CCCR
                   at offset 0x08 of the card.†
                2. Check if the data transfer for the required function number is in process. The function number that is
                   currently active is reflected in the function select bits (FSx) of the CCCR, bits 3:0 at offset 0x0D of the
                   card.†
                   Note: If the bus status bit (BS), bit 0 at address 0xC, is 1, only the function number given by the FSx
                           bits is valid.†
                3. To suspend the transfer, set the bus release bit (BR), bit 2 at address 0xC, to 1.†
                4. Poll the BR and BS bits of the CCCR at offset 0x0C of the card until they are set to 0. The BS bit is 1
                   when the currently-selected function is using the data bus. The BR bit remains 1 until the bus release is
                   complete. When the BR and BS bits are 0, the data transfer from the selected function is suspended.†
                5. During a read-data transfer, the controller can be waiting for the data from the card. If the data transfer
                   is a read from a card, the controller must be informed after the successful completion of the SUSPEND
                   command. The controller then resets the data state machine and comes out of the wait state. To
                   accomplish this, set the abort read data bit (abort_read_data) in the ctrl register to 1.†
                6. Wait for data completion, by polling until the dto bit is set to 1 in the rintsts register. To determine
                   the number of pending bytes to transfer, read the transferred CIU card byte count (tcbcnt) register of
                   the controller. Subtract this value from the total transfer size. You use this number to resume the
                   transfer properly.†

            Resume
               To resume the data transfer, perform the following steps:†




Altera Corporation                                                                                          SD/MMC Controller

                                                                                                              Send Feedback
<!-- p.15-61 (pdf 1035) -->
cv_5v4
2020.02.28                                                                                                      Resume       15-61

                   1. Check that the card is not in a transfer state, which confirms that the bus is free for data transfer.†
                   2. If the card is in a disconnect state, select it using the SD/SDIO SELECT/DESELECT_CARD command.
                      The card status can be retrieved in response to an IO_RW_DIRECT or IO_RW_EXTENDED
                      command.†
                   3. Check that a function to be resumed is ready for data transfer. Determine this state by reading the
                      corresponding RF<n> flag in CCCR at offset 0x0F of the card. If RF<n> = 1, the function is ready for
                      data transfer.†
                      Note: For detailed information about the RF<n> flags, refer to SDIO Simplified Specification Version
                             2.00, available on the SD Association website.†
                   4. To resume transfer, use the IO_RW_DIRECT command to write the function number at the FSx bits in
                      the CCCR, bits 3:0 at offset 0x0D of the card. Form the command argument for the IO_RW_DIRECT
                      command and write it to the cmdarg register. Bit values are listed in the following table.†

      Table 15-27: cmdarg Bit Values for RESUME Command†
                            Bits                                  Content                                  Value

             31                                    R/W flag                               1

             30:28                                 Function number                        0, for CCCR access

             27                                    RAW flag                               1, read after write

             26                                    Don't care                                                   -

             25:9                                  Register address                       0x0D

             8                                     Don't care                                                   -

             7:0                                   Write data                             Function number that is to be
                                                                                          resumed
                   5. Write the block size value to the blksiz register. Data is transferred in units of this block size.†
                   6. Write the byte count value to the bytcnt register. Specify the total size of the data that is the remaining
                      bytes to be transferred. It is the responsibility of the software to handle the data.†
                      To determine the number of pending bytes to transfer, read the transferred CIU card byte count
                      register (tcbcnt). Subtract this value from the total transfer size to calculate the number of remaining
                      bytes to transfer.†
                   7. Write to the cmd register similar to a block transfer operation. When the cmd register is written, the
                      command is sent and the function resumes data transfer. For more information, refer to Single-Block or
                      Multiple-Block Read and Single-Block or Multiple-Block Write.†
                   8. Read the resume data flag (DF) of the SDIO card device. Interpret the DF flag as follows:†
                      • DF=1—The function has data for the transfer and begins a data transfer as soon as the function or
                        memory is resumed.†
                      • DF=0—The function has no data for the transfer. If the data transfer is a read, the controller waits
                        for data. After the data timeout period, it issues a data timeout error.†
                   Related Information
                   • SD Association
                     To learn more about how SD technology works, visit the SD Association website (www.sdcard.org).

 SD/MMC Controller                                                                                                  Altera Corporation

         Send Feedback
<!-- p.15-62 (pdf 1036) -->
                                                                                                                                cv_5v4
    15-62       Read-Wait Sequence                                                                                           2020.02.28

                • Single-Block or Multiple-Block Read on page 15-51
                  Refer to this section for more information about writing to the cmd register.
                • Single-Block or Multiple-Block Write on page 15-53
                  Refer to this section for more information about writing to the cmd register.

      Read-Wait Sequence
                Read_wait is used with SDIO cards only. It temporarily stalls the data transfer, either from functions or
                memory, and allows the host to send commands to any function within the SDIO card device. The host
                can stall this transfer for as long as required. The controller provides the facility to signal this stall transfer
                to the card.†

            Signaling a Stall
                To signal the stall, perform the following steps:†
                1. Check if the card supports the read_wait facility by reading the SDIO card’s SRW bit, bit 2 at offset 0x8
                   in the CCCR.†
                2. If this bit is 1, all functions in the card support the read_wait facility. Use the SD/SDIO
                   IO_RW_DIRECT command to read this bit.†
                3. If the card supports the read_wait signal, assert it by setting the read wait bit (read_wait) in the ctrl
                   register to 1.†
                4. Reset the read_wait bit to 0 in the ctrl register.†

      CE-ATA Data Transfer Commands
                This section describes CE-ATA data transfer commands.

                Related Information
                Data Transfer Commands on page 15-50
                Refer to this section for information about the basic settings and interrupts generated for different
                conditions.

      ATA Task File Transfer Overview
                ATA task file registers are mapped to addresses 0x00h through 0x10h in the MMC register space. The
                RW_REG command is used to issue the ATA command, and the ATA task file is transmitted in a single
                RW_REG MMC command sequence.†
                The host software stack must write the task file image to the FIFO buffer before setting the cmdarg and cmd
                registers in the controller. The host processor then writes the address and byte count to the cmdarg register
                before setting the cmd register bits.†
                For the RW_REG command, there is no CCS from the CE-ATA card device. †

      ATA Task File Transfer Using the RW_MULTIPLE_REGISTER (RW_REG) Command
                This command involves data transfer between the CE-ATA card device and the controller. To send a data
                command, the controller needs a command argument, total data size, and block size. Software receives or
                sends data through the FIFO buffer.†

            Implementing ATA Task File Transfer
               To implement an ATA task file transfer (read or write), perform the following steps:†




Altera Corporation                                                                                               SD/MMC Controller

                                                                                                                   Send Feedback
<!-- p.15-63 (pdf 1037) -->
cv_5v4
2020.02.28                                                                    Register Settings for ATA Task File Transfer    15-63

                   1. Write the data size in bytes to the bytcnt register. bytcnt must equal the block size, because the
                      controller expects a single block transfer.†
                   2. Write the block size in bytes to the blksiz register.†
                   3. Write the cmdarg register with the beginning register address.†
                   You must set the cmdarg, cmd, blksiz, and bytcnt registers according to the tables in Register Settings for
                   ATA Task File Transfer.†
                   Related Information
                   Register Settings for ATA Task File Transfer on page 15-63
                   Refer to this table for information on how to set these registers.

             Register Settings for ATA Task File Transfer

      Table 15-28: cmdarg Register Settings for ATA Task File Transfer†
                     Bit                  Value                                         Comment

             31                     1 or 0             Set to 0 for read operation or set to 1 for write operation

             30:24                  0                  Reserved (bits set to 0 by host processor)

             23:18                  0                  Starting register address for read or write (DWORD aligned)

             17:16                  0                  Register address (DWORD aligned)

             15:8                   0                  Reserved (bits set to 0 by host processor)

             7:2                    16                 Number of bytes to read or write (integral number of DWORD)

             1:0                    0                  Byte count in integral number of DWORD


      Table 15-29: cmd Register Settings for ATA Task File Transfer†
                             Bit                       Value                                 Comment
             start_cmd                             1

             ccs_expected                          0             CCS is not expected

             read_ceata_device                     0 or 1        Set to 1 if RW_BLK or RW_REG read

             update_clk_regs_only                  0             No clock parameters update command

             card_num                              0

             send_initialization                   0             No initialization sequence

             stop_abort_cmd                        0



 SD/MMC Controller                                                                                                   Altera Corporation

         Send Feedback
<!-- p.15-64 (pdf 1038) -->
                                                                                                                                  cv_5v4
    15-64          Reset and Card Device Discovery Overview                                                                    2020.02.28

                             Bit                       Value                                     Comment
            send_auto_stop                         0

            transfer_mode                          0                Block transfer mode. Block size and byte count must
                                                                    match number of bytes to read or write

            read_write                             1 or 0           1 for write and 0 for read

            data_expected                          1                Data is expected

            response_length                        0

            response_expect                        1

            cmd_index                              Command          Set this parameter to the command number. For
                                                   index            example, set to 24 for SD/SDIO WRITE_BLOCK
                                                                    (CMD24) or 25 for WRITE_MULTIPLE_BLOCK
                                                                    (CMD25).

            wait_prvdata_complete                  1                • 0 for send command immediately
                                                                    • 1 for send command after previous DTO interrupt

            check_response_crc                     1                • 0 for not checking response CRC
                                                                    • 1 for checking response CRC


      Table 15-30: blksiz Register Settings for ATA Task File Transfer†
                              Bit                           Value                                Comment

            31:16                                      0              Reserved bits set to 0

            15:0 (block_size)                          16             For accessing entire task file (16, 8-bit registers). Block
                                                                      size of 16 bytes


      Table 15-31: bytcnt Register Settings for ATA Task File Transfer
                             Bit                            Value                                Comment

            31:0                                     16               For accessing entire task file (16, 8-bit registers). Byte
                                                                      count value of 16 is used with the block size set to 16.


            Reset and Card Device Discovery Overview
               Before starting any CE-ATA operations, the host must perform a MMC reset and initialization procedure.
               The host and card device must negotiate the MMC transfer (MMC TRAN) state before the card enters the
               MMC TRAN state.†




Altera Corporation                                                                                                  SD/MMC Controller

                                                                                                                      Send Feedback
<!-- p.15-65 (pdf 1039) -->
cv_5v4
2020.02.28                                       ATA Payload Transfer Using the RW_MULTIPLE_BLOCK (RW_BLK) Command        15-65

                   The host must follow the existing MMC discovery procedure to negotiate the MMC TRAN state. After
                   completing normal MMC reset and initialization procedures, the host must query the initial ATA task file
                   values using the RW_REG or CMD39 command.†
                   By default, the MMC block size is 512 bytes—indicated by bits 1:0 of the srcControl register inside the
                   CE-ATA card device. The host can negotiate the use of a 1 KB or 4 KB MMC block sizes. The card
                   indicates MMC block sizes that it can support through the srcCapabilities register in the MMC; the host
                   reads this register to negotiate the MMC block size. Negotiation is complete when the host controller
                   writes the MMC block size into the srcControl register bits 1:0 of the card.†

                   Related Information
                   JEDEC Global Standards of the Microelectronics Industry
                   For information about the (MMC TRAN) state, MMC reset and initialization, refer to JEDEC Standard
                   No. 84-A441, available on the JEDEC website.

      ATA Payload Transfer Using the RW_MULTIPLE_BLOCK (RW_BLK) Command
                   This command involves data transfer between the CE-ATA card device and the controller. To send a data
                   command, the controller needs a command argument, total data size, and block size. Software receives or
                   sends data through the FIFO buffer. †

             Implementing ATA Payload Transfer
                To implement an ATA payload transfer (read or write), perform the following steps:†
                   1. Write the data size in bytes to the bytcnt register.†
                   2. Write the block size in bytes to the blksiz register. The controller expects a single/multiple block
                      transfer.†
                   3. Write to the cmdarg register to indicate the data unit count.†

             Register Settings for ATA Payload Transfer
                You must set the cmdarg, cmd, blksiz, and bytcnt registers according to the following tables.†

      Table 15-32: cmdarg Register Settings for ATA Payload Transfer†
                     Bits                    Value                                      Comment

             31                     1 or 0                 Set to 0 for read operation or set to 1 for write operation

             30:24                  0                      Reserved (bits set to 0 by host processor)

             23:16                  0                      Reserved (bits set to 0 by host processor)

             15:8                   Data count             Data Count Unit [15:8]

             7:0                    Data count             Data Count Unit [7:0]


      Table 15-33: cmd Register Settings for ATA Payload Transfer†
                             Bits                          Value                               Comment
             start_cmd                               1                                              -


 SD/MMC Controller                                                                                               Altera Corporation

         Send Feedback
<!-- p.15-66 (pdf 1040) -->
                                                                                                                                     cv_5v4
    15-66      Register Settings for ATA Payload Transfer                                                                         2020.02.28

                          Bits                                Value                                   Comment
            ccs_expected                             1                        CCS is expected. Set to 1 for the RW_BLK
                                                                              command if interrupts are enabled in CE-ATA
                                                                              card device (the nIEN bit is set to 0 in the ATA
                                                                              control register)

            read_ceata_device                        0 or 1                   Set to 1 for a RW_BLK or RW_REG read
                                                                              command

            update_clk_regs_only                     0                        No clock parameters update command

            card_num                                 0                                                     -

            send_initialization                      0                        No initialization sequence

            stop_abort_cmd                           0                                                     -

            send_auto_stop                           0                                                     -

            transfer_mode                            0                        Block transfer mode. Byte count must be integer
                                                                              multiple of 4kB. Block size can be 512, 1k or 4k
                                                                              bytes

            read_write                               1 or 0                   1 for write and 0 for read

            data_expected                            1                        Data is expected

            response_length                          0                                                     -

            response_expect                          1                                                     -

            cmd_index                                Command index Set this parameter to the command number. For
                                                                   example, set to 24 for SD/SDIO WRITE_BLOCK
                                                                   (CMD24) or 25 for WRITE_MULTIPLE_BLOCK
                                                                   (CMD25).

            wait_prvdata_complete                    1                        • 0 for send command immediately
                                                                              • 1 for send command after previous DTO
                                                                                interrupt

            check_response_crc                       1                        • 0 for not checking response CRC
                                                                              • 1 for checking response CRC


      Table 15-34: blksiz Register Settings for ATA Payload Transfer†
                         Bits                                         Value                                    Comment

            31:16                                0                                               Reserved bits set to 0




Altera Corporation                                                                                                    SD/MMC Controller

                                                                                                                          Send Feedback
<!-- p.15-67 (pdf 1041) -->
cv_5v4
2020.02.28                                                                                               CE-ATA CCS      15-67

                         Bits                                    Value                                 Comment

             15:0 (block_size)                  512, 1024 or 4096                       MMC block size can be 512,
                                                                                        1024 or 4096 bytes as negotiated
                                                                                        by host


      Table 15-35: bytcnt Register Settings for ATA Payload Transfer
                         Bits                                    Value                                 Comment

             31:0                               <n>*block_size                          Byte count must be an integer
                                                                                        multiple of the block size. For
                                                                                        ATA media access commands,
                                                                                        byte count must be a multiple of
                                                                                        4 KB.
                                                                                        (<n>*block_size = <x>*4 KB,
                                                                                        where <n> and <x> are integers)


      CE-ATA CCS
                This section describes disabling the CCS, recovery after CCS timeout, and recovery after I/O read
                transmission delay (NACIO) timeout. †

             Disabling the CCS
                 While waiting for the CCS for an outstanding RW_BLK command, the host can disable the CCS by
                 sending a CCSD command:†
                • Send a CCSD command—the controller sends the CCSD command to the CE-ATA card device if the
                  send_ccsd bit is set to 1 in the ctrl register of the controller. This bit can be set only after a response is
                  received for the RW_BLK command.†
                • Send an internal stop command—send an internally-generated SD/SDIO STOP_TRANSMISSION
                  (CMD12) command after sending the CCSD pattern. If the send_auto_stop_ccsd bit of the ctrl
                  register is also set to 1 when the controller is set to send the CCSD pattern, the controller sends the
                  internally-generated STOP command to the CMD pin. After sending the STOP command, the controller
                  sets the acd bit in the rintsts register to 1.†

             Recovery after CCS Timeout
                If a timeout occurs while waiting for the CCS, the host needs to send the CCSD command followed by a
                STOP command to abort the pending ATA command. The host can set up the controller to send an
                internally-generated STOP command after sending the CCSD pattern:†
                • Send CCSD command—set the send_ccsd bit in the ctrl register to 1.†
                • Send external STOP command—terminate the data transfer between the CE-ATA card device and the
                  controller. For more information about sending the STOP command, refer to Transfer Stop and Abort
                  Commands.†
                • Send internal STOP command—set the send_auto_stop_ccsd bit in the ctrl register to 1, which tells
                  the controller to send the internally-generated STOP command. After sending the STOP command,
                  the controller sets the acd bit in the rintsts register to 1. The send_auto_stop_ccsd bit must be set
                  to 1 along with setting the send_ccsd bit.†




 SD/MMC Controller                                                                                             Altera Corporation

         Send Feedback
<!-- p.15-68 (pdf 1042) -->
                                                                                                                     cv_5v4
    15-68       Recovery after I/O Read Transmission Delay (NACIO) Timeout                                        2020.02.28

               Related Information
               Transfer Stop and Abort Commands on page 15-56
               Refer to this section for more information about sending the STOP command.

            Recovery after I/O Read Transmission Delay (NACIO) Timeout
               If the I/O read transmission delay (NACIO) timeout occurs for the CE-ATA card device, perform one of the
               following steps to recover from the timeout:†
               • If the CCS is expected from the CE-ATA card device (that is, the ccs_expected bit is set to 1 in the cmd
                 register), follow the steps in Recovery after CCS Timeout.†
               • If the CCS is not expected from the CE-ATA card device, perform the following steps: †
                     1. Send an external STOP command. †
                     2. Terminate the data transfer between the controller and CE-ATA card device. †
               Related Information
               Recovery after CCS Timeout on page 15-67
               For more information about what steps to take if the CCS is expected from the CE-ATA card device.

      Reduced ATA Command Set
               It is necessary for the CE-ATA card device to support the reduced ATA command subset. This section
               describes the reduced command set.†

            The IDENTIFY DEVICE Command
               The IDENTIFY DEVICE command returns a 512-byte data structure to the host that describes
               device-specific information and capabilities. The host issues the IDENTIFY DEVICE command only if the
               MMC block size is set to 512 bytes. Any other MMC block size has indeterminate results.†
               The host issues a RW_REG command for the ATA command, and the data is retrieved with the RW_BLK
               command.†
               The host controller uses the following settings while sending a RW_REG command for the IDENTIFY
               DEVICE ATA command. The following list shows the primary bit settings:†
               • cmd register setting: data_expected bit set to 0†
               • cmdarg register settings: †
                 • Bit [31] set to 0†
                 • Bits [7:2] set to 128 †
                 • All other bits set to 0†
               • Task file settings: †
                 • Command field of the ATA task file set to 0xEC†
                 • Reserved fields of the task file set to 0†
               • bytcnt register and block_size field of the blksiz register: set to 16†
               The host controller uses the following settings for data retrieval (RW_BLK command):†




Altera Corporation                                                                                      SD/MMC Controller

                                                                                                         Send Feedback
<!-- p.15-69 (pdf 1043) -->
cv_5v4
2020.02.28                                                                          The READ DMA EXT Command       15-69

                 • cmd register settings:†
                   • ccs_expected set to 1†
                   • data_expected set to 1†
                 • cmdarg register settings: †
                   • Bit [31] set to 0 (read operation) †
                   • Bits [15:0] set to 1 (data unit count = 1)†
                   • All other bits set to 0†
                 • bytcnt register and block_size field of the blksiz register: set to 512†

             The READ DMA EXT Command
                The READ DMA EXT command reads a number of logical blocks of data from the card device using the
                Data-In data transfer protocol. The host uses a RW_REG command to issue the ATA command and the
                RW_BLK command for the data transfer.†

             The WRITE DMA EXT Command
                The WRITE DMA EXT command writes a number of logical blocks of data to the card device using the
                Data-Out data transfer protocol. The host uses a RW_REG command to issue the ATA command and the
                RW_BLK command for the data transfer.†

             The STANDBY IMMEDIATE Command
                This ATA command causes the card device to immediately enter the most aggressive power management
                mode that still retains internal device context. No data transfer (RW_BLK) is expected for this command.†
                 For card devices that do not provide a power savings mode, the STANDBY IMMEDIATE command
                 returns a successful status indication. The host issues a RW_REG command for the ATA command, and
                 the status is retrieved with the SD/SDIO CMD39 or RW_REG command. Only the status field of the ATA
                 task file contains the success status; there is no error status.†
                 The host controller uses the following settings while sending the RW_REG command for the STANDBY
                 IMMEDIATE ATA command: †
                 • cmd register setting: data_expected bit set to 0†
                 • cmdarg register settings: †
                   • Bit [31] set to 1 †
                   • Bits [7:2] set to 4 †
                   • All other bits set to 0 †
                 • Task file settings: †
                   • Command field of the ATA task file set to 0xE0†
                   • Reserved fields of the task file set to 0†
                 • bytcnt register and block_size field of the blksiz register: set to 16 †

             The FLUSH CACHE EXT Command
                For card devices that buffer/cache written data, the FLUSH CACHE EXT command ensures that buffered
                data is written to the card media. For cards that do not buffer written data, the FLUSH CACHE EXT
                command returns a success status. No data transfer (RW_BLK) is expected for this ATA command. †
                 The host issues a RW_REG command for the ATA command, and the status is retrieved with the SD/SDIO
                 CMD39 or RW_REG command. There can be error status for this ATA command, in which case fields
                 other than the status field of the ATA task file are valid.†



 SD/MMC Controller                                                                                        Altera Corporation

         Send Feedback
<!-- p.15-70 (pdf 1044) -->
                                                                                                                          cv_5v4
    15-70        Card Read Threshold                                                                                   2020.02.28

                 The host controller uses the following settings while sending the RW_REG command for the STANDBY
                 IMMEDIATE ATA command:†
                 • cmd register setting: data_expected bit set to 0 †
                 • cmdarg register settings: †
                   • Bit [31] set to 1 †
                   • Bits [7:2] set to 4†
                   • All other bits set to 0†
                 • Task file settings: †
                   • Command field of the ATA task file set to 0xEA †
                   • Reserved fields of the task file set to 0†
                 • bytcnt register and block_size field of the blksiz register: set to 16 †

      Card Read Threshold
                 When an application needs to perform a single or multiple block read command, the application must set
                 the cardthrctl register with the appropriate card read threshold size in the card read threshold field
                 (cardrdthreshold) and set the cardrdthren bit to 1. This additional information specified in the
                 controller ensures that the controller sends a read command only if there is space equal to the card read
                 threshold available in the RX FIFO buffer. This in turn ensures that the card clock is not stopped in the
                 middle a block of data being transmitted from the card. Set the card read threshold to the block size of the
                 transfer to guarantee there is a minimum of one block size of space in the RX FIFO buffer before the
                 controller enables the card clock. †
                 The card read threshold is required when the round trip delay is greater than half of sdmmc_clk_divided.†

      Table 15-36: Card Read Threshold Guidelines†
              Bus Speed         Round Trip Delay (Delay_R) (52)     Is Stopping of Card     Card Read Threshold Required?
               Modes                                                   Clock Allowed?

              SDR25         Delay_R > 0.5 * (sdmmc_clk/4)          No                     Yes
                            Delay_R < 0.5 * (sdmmc_clk/4)          Yes                    No

              SDR12         Delay_R > 0.5 * (sdmmc_clk/4)          No                     Yes
                            Delay_R < 0.5 * (sdmmc_clk/4)          Yes                    No


                 Related Information
                 Intel Cyclone V Device Datasheet

       (52)
              Delay_R = Delay_O + tODLY + Delay_I †
              Where: †
              Delay_O = sdmmc_clk to sdmmc_cclk_out delay (including I/O pin delay) †
              Delay_I = Input I/O pin delay + routing delay to the input register †
              tODLY = sdmmc_cclk_out to card output delay (varies across card manufactures and speed modes) †
              For the delay numbers needed for above calculation, refer to Cyclone V Datasheet. †


Altera Corporation                                                                                          SD/MMC Controller

                                                                                                              Send Feedback
<!-- p.15-71 (pdf 1045) -->
cv_5v4
2020.02.28                                                   Recommended Usage Guidelines for Card Read Threshold          15-71

      Recommended Usage Guidelines for Card Read Threshold
              1. The cardthrctl register must be set before setting the cmd register for a data read command.†
              2. The cardthrctl register must not be set while a data transfer command is in progress.†
              3. The cardrdthreshold field of the cardthrctl register must be set to at the least the block size of a
                 single or multiblock transfer. A cardrdthreshold field setting greater than or equal to the block size of
                 the read transfer ensures that the card clock does not stop in the middle of a block of data.†
              4. If the round trip delay is greater than half of the card clock period, card read threshold must be enabled
                 and the card threshold must be set as per guideline 3 to guarantee that the card clock does not stop in
                 the middle of a block of data.†
              5. If the cardrdthreshold field is set to less than the block size of the transfer, the host must ensure that
                 the receive FIFO buffer never overflows during the read transfer. Overflow can cause the card clock
                 from the controller to stop. The controller is not able to guarantee that the card clock does not stop
                 during a read transfer.†
              Note: If the cardrdthreshold field of the cardthrctl register, and the rx_wmark and
                    dw_dma_multiple_transaction_size fields of the fifoth register are set incorrectly, the card
                    clock might stop indefinitely, with no interrupts generated by the controller.†

      Card Read Threshold Programming Sequence
              Most cards, such as SDHC or SDXC, support block sizes that are either specified in the card or are fixed to
              512 bytes. For SDIO, MMC, and standard capacity SD cards that support partial block read
              (READ_BL_PARTIAL set to 1 in the CSD register of the card device), the block size is variable and can be
              chosen by the application.†
              To use the card read threshold feature effectively and to guarantee that the card clock does not stop
              because of a FIFO Full condition in the middle of a block of data being read from the card, follow these
              steps:†
              1. Choose a block size that is a multiple of four bytes.†
              2. Enable card read threshold feature. The card read threshold can be enabled only if the block size for the
                 given transfer is less than or equal to the total depth of the FIFO buffer:†
                 (block size / 4) ≤ 1024†
              3. Choose the card read threshold value: †
                 • If (block size / 4) ≥ 512, choose cardrdthreshold such that:†
                   • cardrdthreshold ≤ (block size / 4) in bytes†
                 • If (block size / 4) < 512, choose cardrdthreshold such that:†
                     • cardrdthreshold = (block size / 4) in bytes†
              4. Set the dw_dma_multiple_transaction_size field in the fifoth register to the number of transfers
                 that make up a DMA transaction. For example, size = 1 means 4 bytes are moved. The possible values
                 for the size are 1, 4, 8, 16, 32, 64, 128, and 256 transfers. Select the size so that the value (block size / 4)
                 is evenly divided by the size.†
              5. Set the rx_wmark field in the fifoth register to the size – 1.†
              For example, if your block size is 512 bytes, legal values of dw_dma_multiple_transaction_size and
              rx_wmark are listed in the following table.




 SD/MMC Controller                                                                                               Altera Corporation

         Send Feedback
<!-- p.15-72 (pdf 1046) -->
                                                                                                                                  cv_5v4
    15-72         Card Read Threshold Programming Examples                                                                     2020.02.28

      Table 15-37: Legal Values of dw_dma_multiple_transaction_size and rx_wmark for Block Size = 512†
                     Block Size               dw_dma_multiple_transaction_size                            rx_wmark

            512                               1                                          0

            512                               4                                          3

            512                               8                                          7

            512                               16                                         15

            512                               32                                         31

            512                               64                                         63

            512                               128                                        127


      Card Read Threshold Programming Examples
                  This section shows examples of how to program the card read threshold.†
                  • Choose a block size that is a multiple of 4 (the number of bytes per FIFO location), and less than 4096
                    (1024 FIFO locations). For example, a block size of 3072 bytes is legal, because 3072 / 4 = 768 FIFO
                    locations.†
                  • For DMA mode, choose the size so that block size is a multiple of the size. For example size = 128,
                    where block size%size = 0.†
                  • Set the rx_wmark field = size – 1. For example, the rx_wmark field = 128 – 1 = 127.†
                  • Because block size > ½ FifoDepth, set the cardrdthreshold field to the block size. For example, the
                    cardrdthreshold field = 3072 bytes.†

      Figure 15-16: FIFO Buffer content when Card Read Threshold is set to 768†

                                                                                                             SIZE = 128
                                                                                                           FIFO Locations


            Read Data        256 FIFO Locations                                                                              Data Read
              to Host        Unfilled During One                                                                             from Card
                             Block Read


                                                                     Block Size = cardrdthreshold = 768

                                                     One Block of Data Filled 768 FIFO Locations
                                                                FIFO Depth = 1,024
                                                                                                           rx_wmark = 127
                                                                                                           FIFO Locations




Altera Corporation                                                                                                   SD/MMC Controller

                                                                                                                       Send Feedback
<!-- p.15-73 (pdf 1047) -->
cv_5v4
2020.02.28                                                                           Interrupt and Error Handling      15-73

      Interrupt and Error Handling
              This section describes how to use interrupts to handle errors. On power-on or reset, interrupts are
              disabled (the int_enable bit in the ctrl register is set to 0), and all the interrupts are masked (the
              intmask register default is 0). The controller error handling includes the following types of errors:

              • Response and data timeout errors—For response time-outs, the host software can retry the command.
                For data time-outs, the controller has not received the data start bit from the card, so software can
                either retry the whole data transfer again or retry from a specified block onwards. By reading the
                contents of the tcbcnt register later, the software can decide how many bytes remain to be copied
                (read). †
              • Response errors—Set to 1 when an error is received during response reception. If the response received
                is invalid, the software can retry the command. †
              • Data errors—Set to 1 when a data receive error occurs. Examples of data receive errors: †
                  • Data CRC†
                  • Start bit not found †
                  • End bit not found †
                  These errors can be occur on any block. On receipt of an error, the software can issue an SD/SDIO
                  STOP or SEND_IF_COND command, and retry the command for either the whole data or partial
                  data.†
              •   Hardware locked error—Set to 1 when the controller cannot load a command issued by software.
                  When software sets the start_cmd bit in the cmd register to 1, the controller tries to load the command.
                  If the command buffer already contains a command, this error is raised, and the new command is
                  discarded, requiring the software to reload the command.†
              •   FIFO buffer underrun/overrun error—If the FIFO buffer is full and software tries to write data to the
                  FIFO buffer, an overrun error is set. Conversely, if the FIFO buffer is empty and the software tries to
                  read data from the FIFO buffer, an underrun error is set. Before reading or writing data in the FIFO
                  buffer, the software must read the FIFO buffer empty bit (fifo_empty) or FIFO buffer full bit
                  (fifo_full) in the status register.†
              •   Data starvation by host timeout—This condition occurs when software does not service the FIFO
                  buffer fast enough to keep up with the controller. Under this condition and when a read transfer is in
                  process, the software must read data from the FIFO buffer, which creates space for further data
                  reception. When a transmit operation is in process, the software must write data to fill the FIFO buffer
                  so that the controller can write the data to the card.†
              •   CE-ATA errors†
              •   CRC error on command—If a CRC error is detected for a command, the CE-ATA card device does not
                  send a response, and a response timeout is expected from the controller. The ATA layer is notified that
                  an MMC transport layer error occurred.




 SD/MMC Controller                                                                                           Altera Corporation

         Send Feedback
<!-- p.15-74 (pdf 1048) -->
                                                                                                                               cv_5v4
    15-74      Booting Operation for eMMC and MMC                                                                           2020.02.28

               • CRC error on command—If a CRC error is detected for a command, the CE-ATA card device does not
                 send a response, and a response timeout is expected from the controller. The ATA layer is notified that
                 an MMC transport layer error occurred.†
               • Write operation—Any MMC transport layer error known to the card device causes an outstanding
                 ATA command to be terminated. The ERR bits are set in the ATA status registers and the appropriate
                 error code is sent to the Error Register (Error) on the ATA card device.†
                     If the device interrupt bit of the CE-ATA card (the nIEN bit in the ATA control register) is set to 0, the
                     CCS is sent to the host.†
                     If the device interrupt bit is set to 1, the card device completes the entire data unit count if the host
                     controller does not abort the ongoing transfer.†
                 Note: During a multiple-block data transfer, if a negative CRC status is received from the card device,
                        the data path signals a data CRC error to the BIU by setting the dcrc bit in the rintsts register
                        to 1. It then continues further data transmission until all the bytes are transmitted.†
               • Read operation—If MMC transport layer errors are detected by the host controller, the host completes
                 the ATA command with an error status. The host controller can issue a CCSD command followed by a
                 STOP_TRANSMISSION (CMD12) command to abort the read transfer. The host can also transfer the
                 entire data unit count bytes without aborting the data transfer.†

      Booting Operation for eMMC and MMC
               This section describes how to set up the controller for eMMC and MMC boot operation.
               Note: The BootROM and initial software do not use the boot partitions that are in the MMC card. This
                     means that there is no boot partition support of the SD/MMC controller.

      Boot Operation by Holding Down the CMD Line
               The controller can boot from MMC4.3, MMC4.4, and MMC4.41 cards by holding down the CMD line.
               For information about this boot method, refer to the following specifications, available on the JEDEC
               website:
               • JEDEC Standard No. 84-A441
               • JEDEC Standard No. 84-A44
               • JEDEC Standard No. JESD84-A43

               Related Information
               JEDEC Global Standards of the Microelectronics Industry
               For more information about this boot method, refer to the following JEDEC Standards available on the
               JEDEC website: No. 84-A441, No. 84-A44, and No. JESD84-A43.

      Boot Operation for eMMC Card Device
               The following figure illustrates the steps to perform the boot process for eMMC card devices. The detailed
               steps are described following the flow chart.




Altera Corporation                                                                                               SD/MMC Controller

                                                                                                                   Send Feedback
<!-- p.15-75 (pdf 1049) -->
cv_5v4
2020.02.28                                                                               Boot Operation for eMMC Card Device           15-75

      Figure 15-17: Flow for eMMC Boot Operation†

                                                                    Start


                                                                   Step 1


                                                              Step 2 to Step 10

                           expect_boot_ack = 1                                                     expect_boot_ack = 0

                                           Step 11                                             Step 12

                     No Start                    Start Pattern & No Start Pattern &                No Boot Data        Boot Data
                     Pattern                     Boot Data Received Boot Data Received             Received            Received

                         Step 11.a        Step 11.b            Step 11.c                      Step 12.a           Step 12.b
                                                    Successfully           NAC Timeout
                                                  Received Boot                                                        Successfully
                                                           Data    Step 11.f                                           Received Boot
                                                                                                                       Data



                                                                    Stop


              1. The software driver performs the following checks: †
                 • If the eMMC card device supports boot operation (the BOOT_PARTITION_ENABLE bit is set to 1
                    in the EXT_CSD register of the eMMC card).†
                 • The BOOT_SIZE_MULT and BOOT_BUS_WIDTH values in the EXT_CSD register, to be used
                    during the boot process.†
              2. The software sets the following bits: †
                 • Sets masks for interrupts, by setting the appropriate bits to 0 in the intmask register.†
                 • Sets the global int_enable bit of the ctrl register to 1. Other bits in the ctrl register must be set
                   to 0. †
                     Note: Intel recommends that you write 0xFFFFFFFF to the rintsts and idsts registers to clear
                            any pending interrupts before setting the int_enable bit. For internal DMA controller
                            mode, the software driver needs to unmask all the relevant fields in the idinten register.†
              3. If the software driver needs to use the internal DMA controller to transfer the boot data received, it
                 must perform the following steps: †




 SD/MMC Controller                                                                                                            Altera Corporation

         Send Feedback
<!-- p.15-76 (pdf 1050) -->
                                                                                                                           cv_5v4
    15-76      Boot Operation for eMMC Card Device                                                                      2020.02.28

                  • Set up the descriptors as described in Internal DMA Controller Transmission Sequences and Internal
                     DMA Controller Reception Sequences”. †
                  • Set the use_internal_dmac bit of the ctrl register to 1.†
               4. Set the card device frequency to 400 kHz using the clkdiv registers. For more information, refer to
                  Clock Setup.†
               5. Set the data_timeout field of the tmout register equal to the card device total access time, NAC. †
               6. Set the blksiz register to 0x200 (512 bytes). †
               7. Set the bytcnt register to a multiple of 128 KB, as indicated by the BOOT_SIZE_MULT value in the
                  card device.†
               8. Set the rx_wmark field in the fifoth register. Typically, the threshold value can be set to 512, which is
                  half the FIFO buffer depth.†
               9. Set the following fields in the cmd register:†
                     • Initiate the command by setting start_cmd = 1†
                     • Enable boot (enable_boot) = 1†
                     • Expect boot acknowledge (expect_boot_ack): †
                      • If a start-acknowledge pattern is expected from the card device, set expect_boot_ack to 1.†
                      • If a start-acknowledge pattern is not expected from the card device, set expect_boot_ack to 0.†
                  • Card number (card_number) = 0†
                  • data_expected = 1†
                  • Reset the remainder of cmd register bits to 0†
               10.If no start-acknowledge pattern is expected from the card device (expect_boot_ack set to 0) proceed
                  to step 12.†
               11.This step handles the case where a start-acknowledge pattern is expected (expect_boot_ack was set to
                  1 in step 9).†
                     a. If the Boot ACK Received interrupt is not received from the controller within 50 ms of initiating the
                        command (step 9), the software driver must set the following cmd register fields: †
                        •   start_cmd = 1†
                        •   Disable boot (disable_boot)= 1†
                        •   card_number = 0 †
                        •   All other fields = 0†
                        The controller generates a Command Done interrupt after deasserting the CMD pin of the card
                        interface.†
                        If internal DMA controller mode is used for the boot process, the controller performs the following
                        steps after the Boot ACK Received timeout:†
                        • The DMA descriptor is closed.†
                        • The ces bit in the idsts register is set, indicating the Boot ACK Received timeout.†
                        • The ri bit of the idsts register is not set.†
                     b. If the Boot ACK Received interrupt is received, the software driver must clear this interrupt by
                        writing 1 to the ces bit in the idsts register.†
                        Within 0.95 seconds of the Boot ACK Received interrupt, the Boot Data Start interrupt must be
                        received from the controller. If this does not occur, the software driver must write the following cmd
                        register fields:†
                        •   start_cmd = 1†
                        •   disable_boot = 1†
                        •   card_number = 0†
                        •   All other fields = 0†


Altera Corporation                                                                                           SD/MMC Controller

                                                                                                               Send Feedback
<!-- p.15-77 (pdf 1051) -->
cv_5v4
2020.02.28                                                                   Boot Operation for eMMC Card Device      15-77

                     The controller generates a Command Done interrupt after deasserting the CMD pin of the card
                     interface.†
                     If internal DMA controller mode is used for the boot process, the controller performs the following
                     steps after the Boot ACK Received timeout:†
                    • The DMA descriptor is closed†
                    • The ces bit in the idsts register is set, indicating Boot Data Start timeout†
                    • The ri bit of the idsts register is not set†
                 c. If the Boot Data Start interrupt is received, it indicates that the boot data is being received from the
                    card device. When the DMA engine is not in internal DMA controller mode, the software driver
                    can then initiate a data read from the controller based on the rxdr interrupt bit in the rintsts
                    register.†
                     In internal DMA controller mode, the DMA engine starts transferring the data from the FIFO
                     buffer to the system memory as soon as the level set in the rx_wmark field of the fifoth register is
                     reached.†
                     At the end of a successful boot data transfer from the card, the following interrupts are generated:†
                    • The cmd bit and dto bit in the rintsts register†
                    • The ri bit in the idsts register, in internal DMA controller mode only†
                 d. If an error occurs in the boot ACK pattern (0b010) or an EBE occurs: †
                    • The controller automatically aborts the boot process by pulling the CMD line high†
                    • The controller generates a Command Done interrupt†
                    • The controller does not generate a Boot ACK Received interrupt†
                    • The application aborts the boot transfer†
                 e. In internal DMA controller mode:†
                    • If the software driver creates more descriptors than required by the received boot data, the extra
                        descriptors are not closed by the controller. Software cannot reuse the descriptors until they are
                        closed.†
                    • If the software driver creates fewer descriptors than required by the received boot data, the
                        controller generates a Descriptor Unavailable interrupt and does not transfer any further data to
                        system memory.†
                 f. If NAC is violated between data block transfers, the DRTO interrupt is asserted. In addition, if there
                    is an error associated with the start or end bit, the SBE or EBE interrupt is also generated.†
                 The boot operation for eMMC card devices is complete. Do not execute the remaining (step 12).†
              12.This step handles the case where no start-acknowledge pattern is expected (expect_boot_ack was set
                 to 0 in step 9).†
                 a. If the Boot Data Start interrupt is not received from the controller within 1 second of initiating the
                    command (step 9), the software driver must write the cmd register with the following fields:†
                     •   start_cmd = 1†
                     •   disable_boot = 1†
                     •   card_number = 0†
                     •   All other fields = 0†
                    The controller generates a Command Done interrupt after deasserting the CMD line of the card. In
                    internal DMA controller mode, the descriptor is closed and the ces bit in the idsts register is set to
                    1, indicating a Boot Data Start timeout.†
                 b. If a Boot Data Start interrupt is received, it indicates that the boot data is being received from the
                    card device. When the DMA engine is not in internal DMA controller mode, the software driver


 SD/MMC Controller                                                                                          Altera Corporation

         Send Feedback
<!-- p.15-78 (pdf 1052) -->
                                                                                                                           cv_5v4
    15-78       Boot Operation for Removable MMC4.3, MMC4.4 and MMC4.41 Cards                                           2020.02.28

                        can then initiate a data read from the controller based on the rxdr interrupt bit in the rintsts
                        register.†
                        In internal DMA controller mode, the DMA engine starts transferring the data from the FIFO
                        buffer to the system memory as soon as the level specified in the rx_wmark field of the fifoth
                        register is reached.†
                        At the end of a successful boot data transfer from the card, the following interrupts are generated:†
                        • The cmd bit and dto bit in the rintsts register†
                        • The ri bit in the idsts register, in internal DMA controller mode only†
                     c. In internal DMA controller mode:†
                        • If the software driver creates more descriptors than required by the received boot data, the extra
                          descriptors are not closed by the controller.†
                        • If the software driver creates fewer descriptors than required by the received boot data, the
                          controller generates a Descriptor Unavailable interrupt and does not transfer any further data to
                          system memory.†
                     The boot operation for eMMC card devices is complete.†
               Related Information
               • Clock Setup on page 15-46
                 Refer to this section for information on how to set the card device frequency.
               • Internal DMA Controller Transmission Sequences on page 15-59
                 Refer to this section for information about the Internal DMA Controller Transmission Sequences.
               • Internal DMA Controller Reception Sequences on page 15-59
                 Refer to this section for information about the Internal DMA Controller Reception Sequences.

      Boot Operation for Removable MMC4.3, MMC4.4 and MMC4.41 Cards

            Removable MMC4.3, MMC4.4, and MMC4.41 Differences
               Removable MMC4.3, MMC4.4, and MMC4.41 cards differ with respect to eMMC in that the controller is
               not aware whether these cards support the boot mode of operation when plugged in. Thus, the controller
               must: †
               1. Discover these cards as it would discover MMC4.0/4.1/4.2 cards for the first time†
               2. Know the card characteristics †
               3. Decide whether to perform a boot operation or not†

            Booting Removable MMC4.3, MMC4.4 and MMC4.41 Cards
               For removable MMC4.3, MMC4.4 and MMC4.41 cards, the software driver must perform the following
               steps:†
               1. Discover the card as described in Enumerated Card Stack.†
               2. Read the EXT_CSD register of the card and examine the following fields: †
                  • BOOT_PARTITION_ENABLE †
                  • BOOT_SIZE_MULT†
                  • BOOT_INFO †
               3. If necessary, the software can manipulate the boot information in the card. †
                     Note: For more information, refer to “Access to Boot Partition” in the following specifications available
                           on the JEDEC website:



Altera Corporation                                                                                           SD/MMC Controller

                                                                                                               Send Feedback
<!-- p.15-79 (pdf 1053) -->
cv_5v4
2020.02.28                                                                            Alternative Boot Operation     15-79

                 • JEDEC Standard No. 84-A441
                 • JEDEC Standard No. 84-A44
                 • JEDEC Standard No. JESD84-A43
              4. If the host processor needs to perform a boot operation at the next power-up cycle, it can manipulate
                 the EXT_CSD register contents by using a SWITCH_FUNC command. †
              5. After this step, the software driver must power down the card by writing to the pwren register. †
              6. From here on, use the same steps as in Alternative Boot Operation for eMMC Card Devices.†
              Related Information
              • Enumerated Card Stack on page 15-43
                Refer to this section for more information on discovering removable MMC cards.
              • http://www.jedec.org
              • Alternative Boot Operation for eMMC Card Devices on page 15-79
                Refer to this section for information about alternative boot operation steps.

      Alternative Boot Operation
              The alternative boot operation differs from the previous boot operation in that software uses the SD/SDIO
              GO_IDLE_STATE command to boot the card, rather than holding down the CMD line of the card. The
              alternative boot operation can be performed only if bit 0 in the BOOT_INFO register is set to 1.
              BOOT_INFO is located at offset 228 in the EXT_CSD registers. †
              For detailed information about alternative boot operation, refer to the following specifications available on
              the JEDEC website:
              • JEDEC Standard No. 84-A441
              • JEDEC Standard No. 84-A44
              • JEDEC Standard No. JESD84-A43

              Related Information
              JEDEC Global Standards of the Microelectronics Industry
              For more information about alternative boot operation, refer to the following JEDEC Standards available
              on the JEDEC website: No. 84-A441, No. 84-A44, and No. JESD84-A43.

      Alternative Boot Operation for eMMC Card Devices
              The following figure illustrates the sequence of steps required to perform the alternative boot operation for
              eMMC card devices. The detailed steps are described following the flow chart.




 SD/MMC Controller                                                                                          Altera Corporation

         Send Feedback
<!-- p.15-80 (pdf 1054) -->
                                                                                                                                       cv_5v4
    15-80      Alternative Boot Operation for eMMC Card Devices                                                                     2020.02.28

      Figure 15-18: Flow for eMMC Alternative Boot Operation†

                                                                     Start


                                                                    Step 1


                                                               Step 2 to Step 12

                            expect_boot_ack = 1                                                expect_boot_ack = 0

                                            Step 13                                       Step 15

                      No Start                    Start Pattern & No Start Pattern &           No Boot Data        Boot Data
                      Pattern                     Boot Data Received Boot Data Received        Received            Received

                          Step 14.a        Step 14.b            Step 14.e                 Step 16.a           Step 16.b
                                                     Successfully           NAC Timeout
                                                   Received Boot                                                   Successfully
                                                      Data (14.d)   Step 14.h                                      Received Boot
                                                                                                                   Data (16.d)



                                                                     Stop


               1. The software driver checks:†
                  • If the eMMC card device supports alternative boot operation (the BOOT_INFO bit is set to 1 in the
                     eMMC card).†
                  • The BOOT_SIZE_MULT and BOOT_BUS_WIDTH values in the card device to use during the
                     boot process.†
               2. The software sets the following bits: †
                     • Sets masks for interrupts by resetting the appropriate bits to 0 in the intmask register.†
                     • Sets the int_enable bit of the ctrl register to 1. Other bits in the ctrl register must be set to 0. †
                      Note: Intel recommends writing 0xFFFFFFFF to the rintsts register and idsts register to clear
                             any pending interrupts before setting the int_enable bit. For internal DMA controller
                             mode, the software driver needs to unmask all the relevant fields in the idinten register.†
               3. If the software driver needs to use the internal DMA controller to transfer the boot data received, it
                  must perform the following actions: †
                  • Set up the descriptors as described in Internal DMA Controller Transmission Sequences and Internal
                     DMA Controller Reception Sequences. †
                  • Set the use internal DMAC bit (use_internal_dmac) of the ctrl register to 1. †
               4. Set the card device frequency to 400 kHz using the clkdiv registers. For more information, refer to
                  Clock Setup. Ensure that the card clock is running.†


Altera Corporation                                                                                                        SD/MMC Controller

                                                                                                                           Send Feedback
<!-- p.15-81 (pdf 1055) -->
cv_5v4
2020.02.28                                                       Alternative Boot Operation for eMMC Card Devices     15-81

              5. Wait for a time that ensures that at least 74 card clock cycles have occurred on the card interface.†
              6. Set the data_timeout field of the tmout register equal to the card device total access time, NAC. †
              7. Set the blksiz register to 0x200 (512 bytes).†
              8. Set the bytcnt register to multiples of 128K bytes, as indicated by the BOOT_SIZE_MULT value in the
                 card device.†
              9. Set the rx_wmark field in the fifoth register. Typically, the threshold value can be set to 512, which is
                 half the FIFO buffer depth.†
              10.Set the cmdarg register to 0xFFFFFFFA. †
              11.Initiate the command, by setting the cmd register with the following fields: †
                 • start_cmd = 1†
                 • enable_boot = 1†
                 • expect_boot_ack:†
                     • If a start-acknowledge pattern is expected from the card device, set expect_boot_ack to 1.†
                     • If a start-acknowledge pattern is not expected from the card device, set expect_boot_ack to 0. †
                 • card_number = 0 †
                 • data_expected = 1†
                 • cmd_index = 0†
                 • Set the remainder of cmd register bits to 0.†
              12.If no start-acknowledge pattern is expected from the card device (expect_boot_ack set to 0) jump to
                 step 15. †
              13.Wait for the Command Done interrupt.†
              14.This step handles the case where a start-acknowledge pattern is expected (expect_boot_ack was set to
                 1 in step 11).†
                 a. If the Boot ACK Received interrupt is not received from the controller within 50 ms of initiating the
                    command (step 11), the start pattern was not received. The software driver must discontinue the
                    boot process and start with normal discovery. †
                     If internal DMA controller mode is used for the boot process, the controller performs the following
                     steps after the Boot ACK Received timeout:†
                    • The DMA descriptor is closed.†
                    • The ces bit in the idsts register is set to 1, indicating the Boot ACK Received timeout.†
                    • The ri bit of the idsts register is not set.†
                 b. If the Boot ACK Received interrupt is received, the software driver must clear this interrupt by
                    writing 1 to it. †
                     Within 0.95 seconds of the Boot ACK Received interrupt, the Boot Data Start interrupt must be
                     received from the controller. If this does not occur, the software driver must discontinue the boot
                     process and start with normal discovery.†
                     If internal DMA controller mode is used for the boot process, the controller performs the following
                     steps after the Boot ACK Received timeout: †
                    • The DMA descriptor is closed.†
                    • The ces bit in the idsts register is set to 1, indicating Boot Data Start timeout.†
                    • The ri bit of the idsts register is not set.†
                 c. If the Boot Data Start interrupt is received, it indicates that the boot data is being received from the
                    card device. When the DMA engine is not in internal DMA controller mode, the software driver
                    can then initiate a data read from the controller based on the rxdr interrupt bit in the rintsts
                    register.†



 SD/MMC Controller                                                                                           Altera Corporation

         Send Feedback
<!-- p.15-82 (pdf 1056) -->
                                                                                                                            cv_5v4
    15-82      Alternative Boot Operation for eMMC Card Devices                                                          2020.02.28

                        In internal DMA controller mode, the DMA engine starts transferring the data from the FIFO
                        buffer to the system memory as soon as the level specified in the rx_wmark field of the fifoth
                        register is reached. †
                     d. The software driver must terminate the boot process by instructing the controller to send the SD/
                        SDIO GO_IDLE_STATE command:†
                        • Reset the cmdarg register to 0.†
                        • Set the start_cmd bit of the cmd register to 1, and all other bits to 0.†
                     e. At the end of a successful boot data transfer from the card, the following interrupts are generated: †
                        • The cmd bit and dto bit in the rintsts register†
                        • The ri bit in the idsts register, in internal DMA controller mode only†
                     f. If an error occurs in the boot ACK pattern (0b010) or an EBE occurs: †
                        • The controller does not generate a Boot ACK Received interrupt. †
                        • The controller detects Boot Data Start and generates a Boot Data Start interrupt. †
                        • The controller continues to receive boot data. †
                        • The application must abort the boot process after receiving a Boot Data Start interrupt.†
                     g. In internal DMA controller mode: †
                        • If the software driver creates more descriptors than required by the received boot data, the extra
                            descriptors are not closed by the controller. †
                        • If the software driver creates fewer descriptors than required by the received boot data, the
                            controller generates a Descriptor Unavailable interrupt and does not transfer any further data to
                            system memory.†
                     h. If NAC is violated between data block transfers, a DRTO interrupt is asserted. Apart from this, if
                        there is an error associated with the start or end bit, the SBE or EBE interrupt is also generated.†
                  The alternative boot operation for eMMC card devices is complete. Do not execute the remaining steps
                  (15 and 16). †
               15.Wait for the Command Done interrupt.†
               16.This step handles the case where a start-acknowledge pattern is not expected (expect_boot_ack was
                  set to 0 in step 11). †
                     a. If the Boot Data Start interrupt is not received from the controller within 1 second of initiating the
                        command (step 11), the software driver must discontinue the boot process and start with normal
                        discovery. † In internal DMA controller mode:†
                        • The DMA descriptor is closed.†
                        • The ces bit in the idsts register is set to 1, indicating Boot Data Start timeout.†
                        • The ri bit of the idsts register is not set.†
                     b. If a Boot Data Start interrupt is received, the boot data is being received from the card device. When
                        the DMA engine is not in internal DMA controller mode, the software driver can then initiate a
                        data read from the controller based on the rxdr interrupt bit in the rintsts register.†
                        In internal DMA controller mode, the DMA engine starts transferring the data from the FIFO
                        buffer to the system memory as soon as the level specified in the rx_wmark field of the fifoth
                        register is reached.†
                     c. The software driver must terminate the boot process by instructing the controller to send the SD/
                        SDIO GO_IDLE_STATE (CMD0) command: †
                        • Reset the cmdarg register to 0.†
                        • Set the start_cmd bit in the cmd register to 1, and all other bits to 0.†
                     d. At the end of a successful boot data transfer from the card, the following interrupts are generated: †



Altera Corporation                                                                                            SD/MMC Controller

                                                                                                                Send Feedback
<!-- p.15-83 (pdf 1057) -->
cv_5v4
2020.02.28                                                             Alternative Boot Operation for MMC4.3 Cards     15-83

                       • The cmd bit and dto bit in the rintsts register†
                       • The ri bit in the idsts register, in internal DMA controller mode only †
                    e. In internal DMA controller mode: †
                       • If the software driver creates more descriptors than required by the received boot data, the extra
                         descriptors are not closed by the controller. †
                       • If the software driver creates fewer descriptors than required by the received boot data, the
                         controller generates a Descriptor Unavailable interrupt and does not transfer any further data to
                         system memory.†
                The alternative boot operation for eMMC card devices is complete.†
                Related Information
                • Clock Setup on page 15-46
                  Refer to this section for information on how to set the card device frequency.
                • Internal DMA Controller Transmission Sequences on page 15-59
                  Refer to this section for information about the Internal DMA Controller Transmission Sequences.
                • Internal DMA Controller Reception Sequences on page 15-59
                  Refer to this section for information about the Internal DMA Controller Reception Sequences.

      Alternative Boot Operation for MMC4.3 Cards

             Removable MMC4.3 Boot Mode Support
                Removable MMC4.3 cards differ with respect to eMMC in that the controller is not aware whether these
                cards support the boot mode of operation. Thus, the controller must: †
                1. Discover these cards as it would discover MMC4.0/4.1/4.2 cards for the first time †
                2. Know the card characteristics †
                3. Decide whether to perform a boot operation or not†

             Discovering Removable MMC4.3 Boot Mode Support
                 For removable MMC4.3 cards, the software driver must perform the following steps: †
                1. Discover the card as described in Enumerated Card Stack.†
                2. Read the MMC card device’s EXT_CSD registers and examine the following fields: †
                    • BOOT_PARTITION_ENABLE †
                    • BOOT_SIZE_MULT †
                    • BOOT_INFO †
                   Note: For more information, refer to "Access to Boot Partition” in JEDEC Standard No. JESD84-A43,
                           available on the JEDEC website.†
                3. If the host processor needs to perform a boot operation at the next power-up cycle, it can manipulate
                   the contents of the EXT_CSD registers in the MMC card device, by using a SWITCH_FUNC
                   command. †
                4. After this step, the software driver must power down the card by writing to the pwren register. †
                5. From here on, use the same steps as in Alternative Boot Operation for eMMC Card Devices. †
                    Note: Ignore the EBE if it is generated during an abort scenario.
                          If a boot acknowledge error occurs, the boot acknowledge received interrupt times out. †




 SD/MMC Controller                                                                                            Altera Corporation

         Send Feedback
<!-- p.15-84 (pdf 1058) -->
                                                                                                                          cv_5v4
    15-84      SD/MMC Controller Address Map and Register Definitions                                                  2020.02.28

                           In internal DMA controller mode, the application needs to depend on the descriptor close
                           interrupt instead of the data done interrupt. †
               Related Information
               • Enumerated Card Stack on page 15-43
                 Refer to this section for more information on discovering removable MMC cards.
               • JEDEC Global Standards of the Microelectronics Industry
                 For more information, refer to "Access to Boot Partition” in JEDEC Standard No. JESD84-A43,
                 available on the JEDEC website.
               • Alternative Boot Operation for eMMC Card Devices on page 15-79
                 Refer to this section for information about alternative boot operation steps.


      SD/MMC Controller Address Map and Register Definitions

               The address map and register definitions for the SD/MMC Controller consists of the following region:
               • SD/MMC Module

      SDMMC Module Address Map
               Registers in the SD/MMC module
               Base Address: 0xFF704000

            SDMMC Module

                     Register              Offset    Width Acces        Reset Value                Description
                                                             s
            ctrl on page 15-86              0x0        32      RW          0x0        Control Register
            pwren on page 15-89             0x4        32      RW          0x0        Power Enable Register
            clkdiv on page 15-90            0x8        32      RW          0x0        Clock Divider Register
            clksrc on page 15-91            0xC        32      RW          0x0        SD Clock Source Register
            clkena on page 15-92           0x10        32      RW          0x0        Clock Enable Register
            tmout on page 15-93            0x14        32      RW       0xFFFFFF40    Timeout Register
            ctype on page 15-94            0x18        32      RW          0x0        Card Type Register
            blksiz on page 15-95           0x1C        32      RW         0x200       Block Size Register
            bytcnt on page 15-96           0x20        32      RW         0x200       Byte Count Register
            intmask on page 15-            0x24        32      RW          0x0        Interrupt Mask Register
            96

            cmdarg on page 15-100          0x28        32      RW          0x0        Command Argument Register
            cmd on page 15-101             0x2C        32      RW       0x20000000    Command Register
            resp0 on page 15-107           0x30        32      RO          0x0        Response Register 0



Altera Corporation                                                                                          SD/MMC Controller

                                                                                                               Send Feedback
<!-- p.15-85 (pdf 1059) -->
cv_5v4
2020.02.28                                                                SDMMC Module Address Map          15-85

                   Register          Offset   Width Acces   Reset Value                Description
                                                      s
             resp1 on page 15-108    0x34      32    RO        0x0        Response Register 1
             resp2 on page 15-109    0x38      32    RO        0x0        Response Register 2
             resp3 on page 15-109    0x3C      32    RO        0x0        Response Register 3
             mintsts on page 15-     0x40      32    RO        0x0        Masked Interrupt Status Register
             110

             rintsts on page 15-     0x44      32    RW        0x0        Raw Interrupt Status Register
             114

             status on page 15-117   0x48      32    RO       0x106       Status Register
             fifoth on page 15-120   0x4C      32    RW     0x3FF0000     FIFO Threshold Watermark
                                                                          Register
             cdetect on page 15-     0x50      32    RO        0x1        Card Detect Register
             122

             wrtprt on page 15-123   0x54      32    RO        0x1        Write Protect Register
             tcbcnt on page 15-124   0x5C      32    RO        0x0        Transferred CIU Card Byte Count
                                                                          Register
             tbbcnt on page 15-125   0x60      32    RO        0x0        Transferred Host to BIU-FIFO
                                                                          Byte Count Register
             debnce on page 15-125   0x64      32    RW      0xFFFFFF     Debounce Count Register
             usrid on page 15-126    0x68      32    RW     0x7967797     User ID Register
             verid on page 15-126    0x6C      32    RO     0x5342240A    Version ID Register
             hcon on page 15-127     0x70      32    RO     0xC43081      Hardware Configuration Register
             uhs_reg on page 15-     0x74      32    RW        0x0        UHS-1 Register
             129

             rst_n on page 15-130    0x78      32    RW        0x1        Hardware Reset Register
             bmod on page 15-131     0x80      32    RW        0x0        Bus Mode Register
             pldmnd on page 15-133   0x84      32    WO        0x0        Poll Demand Register
             dbaddr on page 15-134   0x88      32    RW        0x0        Descriptor List Base Address
                                                                          Register
             idsts on page 15-134    0x8C      32    RW        0x0        Internal DMAC Status Register
             idinten on page 15-     0x90      32    RW        0x0        Internal DMAC Interrupt Enable
             137                                                          Register
             dscaddr on page 15-     0x94      32    RO        0x0        Current Host Descriptor Address
             139                                                          Register
             bufaddr on page 15-     0x98      32    RO        0x0        Current Buffer Descriptor Address
             140                                                          Register
             cardthrctl on page      0x100     32    RW        0x0        Card Threshold Control Register
             15-140



 SD/MMC Controller                                                                                 Altera Corporation

         Send Feedback
<!-- p.15-86 (pdf 1060) -->
                                                                                                                                               cv_5v4
    15-86        ctrl                                                                                                                       2020.02.28

                        Register                   Offset    Width Acces            Reset Value                         Description
                                                                     s
             back_end_power_r on               0x104           32       RW             0x0             Back End Power Register
             page 15-141

             data on page 15-142               0x200           32       RW             0x0             Data FIFO Access


      ctrl
                 Sets various operating condiitions.


                         Module Instance                             Base Address                              Register Address
             sdmmc                                           0xFF704000                       0xFF704000


                 Offset: 0x0
                 Access: RW
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.

                                                                       Bit Fields

            31          30      29      28    27        26     25      24      23       22        21      20     19         18     17        16

                             Reserved                         use_                                       Reserved
                                                             inter
                                                              nal_
                                                              dmac
                                                               RW
                                                              0x0

            15          14      13      12    11        10     9       8        7        6        5        4        3       2         1      0

                     Reserved                ceata send_ send_ abort send_ read_ Reser int_ Reser dma_ fifo_                              controll
                                                _  auto_ ccsd      _  irq_ wait   ved enabl ved reset reset                               er_reset
                                             devic stop_       read_ respo                e
                                                           RW                RW                     RW   RW                                RW 0x0
                                               e_   ccsd        data   nse
                                                          0x0               0x0          RW        0x0  0x0
                                             inter
                                                      RW          RW    RW              0x0
                                             rupt_
                                                     0x0         0x0   0x0
                                             statu
                                                s
                                              RW
                                             0x0




Altera Corporation                                                                                                               SD/MMC Controller

                                                                                                                                  Send Feedback
<!-- p.15-87 (pdf 1061) -->
cv_5v4
2020.02.28                                                                                           ctrl    15-87

             ctrl Fields

             Bit            Name                                Description                       Access    Reset
             25     use_internal_dmac     Enable and Disable Internal DMA transfers.               RW        0x0

                                          Value                     Description
                                          0x0      The host performs data transfers thru slave
                                                   interface
                                          0x1      Internal DMAC used for data transfer

             11     ceata_device_         Software should appropriately write to this bit after    RW        0x0
                    interrupt_status      power-on reset or any other reset to CE-ATA device.
                                          After reset, usually CE-ATA device interrupt is
                                          disabled (nIEN = 1). If the host enables CE-ATA
                                          device interrupt, then software should set this bit.

                                           Value                    Description
                                          0x0      Interrupts not enabled in CE-ATA device
                                          0x1      Interrupts are enabled in CE-ATA device

             10     send_auto_stop_ccsd   Always set send_auto_stop_ccsd and send_ccsd bits        RW        0x0
                                          together; send_auto_stop_ccsd should not be set
                                          independent of send_ccsd. When set, SD/MMC
                                          automatically sends internally generated STOP
                                          command (CMD12) to CE-ATA device. After sending
                                          internally-generated STOP command, Auto
                                          Command Done (ACD) bit in RINTSTS is set and
                                          generates interrupt to host if Auto CommandDone
                                          interrupt is not masked. After sending the CCSD, SD/
                                          MMC automatically clears send_auto_stop_ccsd bit.

                                          Value                     Description
                                          0x0      Clear bit if SD/MMC does not reset the bit
                                          0x1      Send internally generated STOP.




 SD/MMC Controller                                                                                  Altera Corporation

         Send Feedback
<!-- p.15-88 (pdf 1062) -->
                                                                                                                    cv_5v4
    15-88         ctrl                                                                                           2020.02.28

            Bit              Name                                Description                          Access    Reset
            9        send_ccsd           When set, SD/MMC sends CCSD to CE-ATA device.                 RW        0x0
                                         Software sets this bit only if current command is
                                         expecting CCS (that is, RW_BLK) and interrupts are
                                         enabled in CE-ATA device. Once the CCSD pattern is
                                         sent to device, SD/MMC automatically clears send_
                                         ccsd bit. It also sets Command Done (CD) bit in
                                         RINTSTS register and generates interrupt to host if
                                         Command Done interrupt is not masked. NOTE:
                                         Once send_ccsd bit is set, it takes two card clock
                                         cycles to drive the CCSD on the CMD line. Due to
                                         this, during the boundary conditions it may happen
                                         that CCSD is sent to the CE-ATA device, even if the
                                         device signalled CCS.

                                         Value                       Description
                                         0x0     Clear bit if SD/MMC does not reset the bit
                                         0x1     Send Command Completion Signal Disable
                                                 (CCSD) to CE-ATA device

            8        abort_read_data     After suspend command is issued during read-                  RW        0x0
                                         transfer, software polls card to find when suspend
                                         happened. Once suspend occurs software sets bit to
                                         reset data state-machine, which is waiting for next
                                         block of data. Bit automatically clears once data
                                         statemachine resets to idle. Used in SDIO card
                                         suspend sequence.

                                                 Value                     Description
                                         0x0                   No change
                                         0x1                   Abort Read

            7        send_irq_response   Bit automatically clears once response is sent. To wait       RW        0x0
                                         for MMC card interrupts, host issues CMD40, and
                                         SD/MMC waits for interrupt response from MMC
                                         card(s). In meantime, if host wants SD/MMC to exit
                                         waiting for interrupt state, it can set this bit, at which
                                         time SD/MMC command state-machine sends
                                         CMD40 response on bus and returns to idle state.

                                            Value                      Description
                                         0x0             No change
                                         0x1             Send auto IRQ response




Altera Corporation                                                                                     SD/MMC Controller

                                                                                                         Send Feedback
<!-- p.15-89 (pdf 1063) -->
cv_5v4
2020.02.28                                                                                                  pwren      15-89

             Bit                Name                                    Description                         Access    Reset
             6       read_wait                   For sending read-wait to SDIO cards.                        RW        0x0

                                                       Value                   Description
                                                 0x0              Read Wait
                                                 0x1              Assert Read Wait

             4       int_enable                  This bit enables and disable interrupts if one or more      RW        0x0
                                                 unmasked interrupts are set.

                                                       Value                   Description
                                                 0x0              Disable Interrupts
                                                 0x1              Enable interrupts

             2       dma_reset                   This bit resets the DMA interface control logic             RW        0x0

                                                  Value                     Description
                                                 0x0      No change
                                                 0x1      Reset internal DMA interface control logic

             1       fifo_reset                  This bit resets the FIFO. This bit is auto-cleared after    RW        0x0
                                                 completion of reset operation.

                                                  Value                     Description
                                                 0x0      No change
                                                 0x1      Reset to data FIFO To reset FIFO pointers

             0       controller_reset            This bit resets the controller. This bit is auto-cleared    RW        0x0
                                                 after two l4_mp_clk and two sdmmc_clk clock cycles.
                                                 This resets: - BIU/CIU interface - CIU and state
                                                 machines - abort_read_data, send_irq_response, and
                                                 read_wait bits of control register -start_cmd bit of
                                                 command register Does not affect any registers, DMA
                                                 interface, FIFO or host interrupts.

                                                   Value                      Description
                                                 0x0           No change -default
                                                 0x1           Reset SD/MMC controller



      pwren
                   Power on/off switch for card; once power is turned on, firmware should wait for regulator/switch ramp-up
                   time before trying to initialize card.


 SD/MMC Controller                                                                                            Altera Corporation

         Send Feedback
<!-- p.15-90 (pdf 1064) -->
                                                                                                                                   cv_5v4
    15-90         clkdiv                                                                                                        2020.02.28

                       Module Instance                          Base Address                           Register Address
            sdmmc                                       0xFF704000                        0xFF704004


                  Offset: 0x4
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                   Bit Fields

            31        30        29      28   27   26      25       24      23     22      21    20      19     18         17     16

                                                                   Reserved

            15        14        13      12   11   10      9        8        7     6        5     4       3     2          1      0

                                                              Reserved                                                         power_
                                                                                                                               enable
                                                                                                                               RW 0x0



            pwren Fields

            Bit                      Name                                   Description                             Access     Reset
            0        power_enable                 Power on/off switch for one card; for example, bit[0]              RW         0x0
                                                  controls the card. Once power is turned on, firmware
                                                  should wait for regulator/switch ramp-up time before
                                                  trying to initialize card.

                                                         Value                         Description
                                                  0x0                    Power Off
                                                  0x1                    Power On



      clkdiv
                  Divides Clock sdmmc_clk.


                       Module Instance                          Base Address                           Register Address
            sdmmc                                       0xFF704000                        0xFF704008


                  Offset: 0x8
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.


Altera Corporation                                                                                                   SD/MMC Controller

                                                                                                                       Send Feedback
<!-- p.15-91 (pdf 1065) -->
cv_5v4
2020.02.28                                                                                                               clksrc        15-91

                                                                       Bit Fields

             31        30        29      28       27   26     25       24      23     22      21    20      19     18         17        16

                                                                       Reserved

             15        14        13      12       11   10      9       8        7     6        5    4        3     2          1         0

                                       Reserved                                                     clk_divider0
                                                                                                         RW 0x0



             clkdiv Fields

             Bit                      Name                                      Description                             Access        Reset
             7:0      clk_divider0                     Clock divider-0 value. Clock division is 2*n. For                 RW            0x0
                                                       example, value of 0 means divide by 2*0 = 0 (no
                                                       division, bypass), value of 1 means divide by 2*1 = 2,
                                                       value of ff means divide by 2*255 = 510, and so on.


      clksrc
                   Selects among available clock dividers. The sdmmc_cclk_out is always from clock divider 0.


                        Module Instance                            Base Address                            Register Address
             sdmmc                                          0xFF704000                        0xFF70400C


                   Offset: 0xC
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                       Bit Fields

             31        30        29      28       27   26     25       24      23     22      21    20      19     18         17        16

                                                                       Reserved

             15        14        13      12       11   10      9       8        7     6        5    4        3     2          1         0

                                                            Reserved                                                           clk_source
                                                                                                                                   RW 0x0




 SD/MMC Controller                                                                                                        Altera Corporation

         Send Feedback
<!-- p.15-92 (pdf 1066) -->
                                                                                                                                     cv_5v4
    15-92         clkena                                                                                                          2020.02.28

            clksrc Fields

            Bit                     Name                                   Description                                Access     Reset
            1:0      clk_source                  Selects among available clock dividers. The SD/MMC                    RW         0x0
                                                 module is configured with just one clock divider so
                                                 this register should always be set to choose clkdiv0.

                                                       Value                          Description
                                                 0x0                   Clock divider 0



      clkena
                  Controls external SD/MMC Clock Enable.


                       Module Instance                         Base Address                              Register Address
            sdmmc                                      0xFF704000                         0xFF704010


                  Offset: 0x10
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                  Bit Fields

            31        30       29      28   27   26      25       24       23    22       21        20    19     18         17     16

                                                             Reserved                                                            cclk_
                                                                                                                                  low_
                                                                                                                                 power
                                                                                                                                 RW 0x0

            15        14       13      12   11   10      9        8        7      6        5        4      3     2          1      0

                                                             Reserved                                                             cclk_
                                                                                                                                 enable
                                                                                                                                 RW 0x0




Altera Corporation                                                                                                     SD/MMC Controller

                                                                                                                         Send Feedback
<!-- p.15-93 (pdf 1067) -->
cv_5v4
2020.02.28                                                                                                             tmout     15-93

             clkena Fields

             Bit                     Name                                    Description                              Access     Reset
             16      cclk_low_power                 In low-power mode, stop sdmmc_cclk_out when card                   RW         0x0
                                                    in IDLE (should be normally set to only MMC and
                                                    SD memory cards; for SDIO cards, if interrupts must
                                                    be detected, clock should not be stopped).

                                                         Value                    Description
                                                    0x0           Non-low-power mode
                                                    0x1           Low-power mode

             0       cclk_enable                    Enables sdmmc_cclk_out.                                            RW         0x0

                                                          Value                    Description
                                                    0x0             SD/MMC Disable
                                                    0x1             SD/MMC Enable



      tmout
                   Sets timeout values


                        Module Instance                           Base Address                           Register Address
             sdmmc                                        0xFF704000                       0xFF704014


                   Offset: 0x14
                   Access: RW

                                                                    Bit Fields

             31        30       29      28     27   26      25      24      23     22      21     20      19     18         17     16

                                                                  data_timeout
                                                                  RW 0xFFFFFF

             15        14       13      12     11   10       9      8        7     6        5     4        3     2          1      0

                                     data_timeout                                               response_timeout
                                     RW 0xFFFFFF                                                       RW 0x40




 SD/MMC Controller                                                                                                      Altera Corporation

         Send Feedback
<!-- p.15-94 (pdf 1068) -->
                                                                                                                                  cv_5v4
    15-94         ctype                                                                                                        2020.02.28

            tmout Fields

            Bit                     Name                                  Description                             Access      Reset
         31:8        data_timeout                Value for card Data Read Timeout; same value also                 RW        0xFFFFF
                                                 used for Data Starvation by Host timeout. Value is in                          F
                                                 number of card output clocks sdmmc_cclk_out of
                                                 selected card.

            7:0      response_timeout            Response timeout value. Value is in number of card                RW         0x40
                                                 output clocks sdmmc_cclk_out.


      ctype
                  Describes card formats.


                       Module Instance                        Base Address                           Register Address
            sdmmc                                     0xFF704000                        0xFF704018


                  Offset: 0x18
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                 Bit Fields

            31        30       29      28   27   26     25       24      23     22      21    20      19     18         17      16

                                                            Reserved                                                           card_
                                                                                                                              width1
                                                                                                                              RW 0x0

            15        14       13      12   11   10     9        8        7     6        5    4        3     2          1       0

                                                            Reserved                                                           card_
                                                                                                                              width2
                                                                                                                              RW 0x0




Altera Corporation                                                                                                 SD/MMC Controller

                                                                                                                     Send Feedback
<!-- p.15-95 (pdf 1069) -->
cv_5v4
2020.02.28                                                                                                               blksiz    15-95

             ctype Fields

             Bit                     Name                                  Description                                  Access     Reset
             16      card_width1                  Indicates if card is 8 bit or othersize. If not 8-bit,                 RW         0x0
                                                  card_width2 specifies the width.

                                                        Value                           Description
                                                  0x0                  Non 8-bit mode
                                                  0x1                  8-bit mode

             0       card_width2                  Ignored if card_width1 is MODE8BIT.                                    RW         0x0

                                                         Value                           Description
                                                  0x0                     1-bit mode
                                                  0x1                     4-bit mode



      blksiz
                   The Block Size.


                        Module Instance                         Base Address                               Register Address
             sdmmc                                      0xFF704000                          0xFF70401C


                   Offset: 0x1C
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30       29      28   27   26      25      24       23       22       21       20    19     18         17     16

                                                                  Reserved

             15        14       13      12   11   10      9       8        7        6        5        4      3     2          1      0

                                                                 block_size
                                                                  RW 0x200




 SD/MMC Controller                                                                                                        Altera Corporation

         Send Feedback
<!-- p.15-96 (pdf 1070) -->
                                                                                                                                     cv_5v4
    15-96         bytcnt                                                                                                          2020.02.28

            blksiz Fields

            Bit                     Name                                  Description                                 Access     Reset
         15:0        block_size                  The size of a block in bytes.                                         RW        0x200



      bytcnt
                  The number of bytes to be transferred.


                       Module Instance                         Base Address                          Register Address
            sdmmc                                     0xFF704000                        0xFF704020


                  Offset: 0x20
                  Access: RW

                                                                 Bit Fields

            31        30       29      28   27   26      25      24      23      22     21     20      19        18         17     16

                                                                byte_count
                                                                 RW 0x200

            15        14       13      12   11   10        9     8        7      6       5     4       3         2          1      0

                                                                byte_count
                                                                 RW 0x200



            bytcnt Fields

            Bit                     Name                                  Description                                 Access     Reset
         31:0        byte_count                  This value should be an integer multiple of the Block                 RW        0x200
                                                 Size for block transfers. For undefined number of byte
                                                 transfers, byte count should be set to 0. When byte
                                                 count is set to 0, it is responsibility of host to explicitly
                                                 send stop/abort command to terminate data transfer.
                                                 Note: In SDIO mode, if a single transfer is greater
                                                 than 4 bytes and non-DWORD-aligned, the transfer
                                                 should be broken where only the last transfer is non-
                                                 DWORD-aligned and less than 4 bytes. For example,
                                                 if a transfer of 129 bytes must occur, then the driver
                                                 should start at least two transfers; one with 128 bytes
                                                 and the other with 1 byte.


      intmask
                  Allows Masking of Various Interrupts



Altera Corporation                                                                                                     SD/MMC Controller

                                                                                                                         Send Feedback
<!-- p.15-97 (pdf 1071) -->
cv_5v4
2020.02.28                                                                                                               intmask      15-97

                        Module Instance                             Base Address                            Register Address
             sdmmc                                         0xFF704000                         0xFF704024


                   Offset: 0x24
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                       Bit Fields

             31        30       29      28    27    26       25        24      23     22       21     20     19     18          17      16

                                                                  Reserved                                                             sdio_
                                                                                                                                     int_mask
                                                                                                                                      RW 0x0

             15        14       13      12    11    10        9        8        7     6        5      4       3     2           1       0

             ebe      acd       sbe    hle   frun   hto      drt      rto    dcrc   rcrc      rxdr   txdr    dto   cmd       re        cd
        RW 0x0         RW        RW     RW    RW     RW       RW       RW      RW     RW       RW     RW      RW    RW        RW     RW 0x0
                      0x0       0x0    0x0   0x0    0x0      0x0      0x0     0x0    0x0      0x0    0x0     0x0   0x0       0x0



             intmask Fields

             Bit                     Name                                       Description                              Access      Reset
             16      sdio_int_mask                  In current application, MMC-Ver3.3 only Bit 16 of                      RW          0x0
                                                    this field is used. Bits 17 to 31 are unused and return 0

                                                      Value                         Description
                                                    0x0            SDIO Mask Interrupt Disabled
                                                    0x1            SDIO Interrupt Enabled

             15      ebe                            Bits used to mask unwanted interrupts. Value of 0                      RW          0x0
                                                    masks interrupts, value of 1 enables interrupt.

                                                          Value                      Description
                                                    0x0              End-bit error Mask
                                                    0x1              End-bit error No Mask




 SD/MMC Controller                                                                                                          Altera Corporation

         Send Feedback
<!-- p.15-98 (pdf 1072) -->
                                                                                                     cv_5v4
    15-98         intmask                                                                         2020.02.28

            Bit             Name                          Description                  Access    Reset
            14       acd           Bits used to mask unwanted interrupts. Value of 0    RW        0x0
                                   masks interrupts, value of 1 enables interrupt.

                                    Value                     Description
                                   0x0         Auto command done Mask
                                   0x1         Auto command done No Mask

            13       sbe           Bits used to mask unwanted interrupts. Value of 0    RW        0x0
                                   masks interrupts, value of 1 enables interrupt.

                                      Value                    Description
                                   0x0           Start-bit error Mask
                                   0x1           Start-bit error No Mask

            12       hle           Bits used to mask unwanted interrupts. Value of 0    RW        0x0
                                   masks interrupts, value of 1 enables interrupt.

                                    Value                     Description
                                   0x0        Hardware locked write error Mask
                                   0x1        Hardware locked write error No Mask

            11       frun          Bits used to mask unwanted interrupts. Value of 0    RW        0x0
                                   masks interrupts, value of 1 enables interrupt.

                                    Value                    Description
                                   0x0       FIFO underrun/overrun error Mask
                                   0x1       FIFO underrun/overrun error No Mask

            10       hto           Bits used to mask unwanted interrupts. Value of 0    RW        0x0
                                   masks interrupts, value of 1 enables interrupt.

                                   Value                     Description
                                   0x0       Data starvation by host timeout Mask
                                   0x1       Data starvation by host timeout No Mask

            9        drt           Bits used to mask unwanted interrupts. Value of 0    RW        0x0
                                   masks interrupts, value of 1 enables interrupt.

                                     Value                     Description
                                   0x0          Data read timeout Mask
                                   0x1          Data read timeout No Mask




Altera Corporation                                                                      SD/MMC Controller

                                                                                          Send Feedback
<!-- p.15-99 (pdf 1073) -->
cv_5v4
2020.02.28                                                                           intmask     15-99

             Bit          Name                        Description                    Access     Reset
             8     rto           Bits used to mask unwanted interrupts. Value of 0     RW        0x0
                                 masks interrupts, value of 1 enables interrupt.

                                   Value                   Description
                                 0x0         Response timeout Mask
                                 0x1         Response timeout No Mask

             7     dcrc          Bits used to mask unwanted interrupts. Value of 0     RW        0x0
                                 masks interrupts, value of 1 enables interrupt.

                                   Value                    Description
                                 0x0         Data CRC error Mask
                                 0x1         Data CRC error No Mask

             6     rcrc          Bits used to mask unwanted interrupts. Value of 0     RW        0x0
                                 masks interrupts, value of 1 enables interrupt.

                                   Value                   Description
                                 0x0        Response CRC error Mask
                                 0x1        Response CRC error No Mask

             5     rxdr          Bits used to mask unwanted interrupts. Value of 0     RW        0x0
                                 masks interrupts, value of 1 enables interrupt.

                                  Value                   Description
                                 0x0       Receive FIFO data request Mask
                                 0x1       Receive FIFO data request No Mask

             4     txdr          Bits used to mask unwanted interrupts. Value of 0     RW        0x0
                                 masks interrupts, value of 1 enables interrupt.

                                  Value                   Description
                                 0x0       Transmit FIFO data request Mask
                                 0x1       Transmit FIFO data request No Mask

             3     dto           Bits used to mask unwanted interrupts. Value of 0     RW        0x0
                                 masks interrupts, value of 1 enables interrupt.

                                   Value                   Description
                                 0x0         Data transfer over Mask
                                 0x1         Data transfer over No Mask



 SD/MMC Controller                                                                      Altera Corporation

         Send Feedback
<!-- p.15-100 (pdf 1074) -->
                                                                                                                                 cv_5v4
   15-100         cmdarg                                                                                                      2020.02.28

            Bit                     Name                                  Description                             Access     Reset
            2        cmd                         Bits used to mask unwanted interrupts. Value of 0                 RW         0x0
                                                 masks interrupts, value of 1 enables interrupt.

                                                      Value                    Description
                                                 0x0           Command Done Mask
                                                 0x1           Command Done No Mask

            1        re                          Bits used to mask unwanted interrupts. Value of 0                 RW         0x0
                                                 masks interrupts, value of 1 enables interrupt.

                                                      Value                    Description
                                                 0x0           Response error Mask
                                                 0x1           Response error No Mask

            0        cd                          Bits used to mask unwanted interrupts. Value of 0                 RW         0x0
                                                 masks interrupts, value of 1 enables interrupt.

                                                      Value                    Description
                                                 0x0            Card Detected Mask
                                                 0x1            Card Detect No Mask



      cmdarg
                  See Field Description.


                       Module Instance                         Base Address                          Register Address
            sdmmc                                      0xFF704000                       0xFF704028


                  Offset: 0x28
                  Access: RW

                                                                 Bit Fields

            31        30       29      28   27   26       25     24      23     22      21    20      19     18         17     16

                                                                 cmd_arg
                                                                  RW 0x0

            15        14       13      12   11   10       9      8        7     6        5    4        3     2          1      0

                                                                 cmd_arg
                                                                  RW 0x0




Altera Corporation                                                                                                 SD/MMC Controller

                                                                                                                     Send Feedback
<!-- p.15-101 (pdf 1075) -->
cv_5v4
2020.02.28                                                                                                            cmd      15-101

             cmdarg Fields

             Bit                     Name                                Description                               Access     Reset
         31:0        cmd_arg                      Values indicates command argument to be passed to                 RW         0x0
                                                  card.


      cmd
                   This register issues various commands.


                        Module Instance                       Base Address                          Register Address
             sdmmc                                     0xFF704000                      0xFF70402C


                   Offset: 0x2C
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                Bit Fields

             31        30       29      28   27   26     25     24      23     22      21    20      19       18         17      16

        start_       Reser use_ volt_ boot_ disab expec enabl ccs_ read_ updat                              card_number
          cmd         ved hold_ switc mode    le_   t_    e_  expec ceata    e_
                                                                                                              RW 0x0
                            reg    h         boot boot_ boot   ted    _   clock
        RW 0x0                          RW
                                                   ack              devic     _
                             RW   RW   0x0     RW         RW    RW
                                                                      e   regis
                            0x1  0x0          0x0   RW   0x0   0x0
                                                                          ters_
                                                   0x0                RW
                                                                           only
                                                                     0x0
                                                                             RW
                                                                            0x0

             15        14       13      12   11   10     9      8        7     6        5    4        3        2         1       0

         send_       stop_ wait_ send_ trans read_ data_ check respo respo                                cmd_index
       initial-      abort prvda auto_ fer_ write expec      _  nse_ nse_
                                                                                                           RW 0x0
        ization       _cmd  ta_   stop mode         ted respo lengt expec
                                               RW
                           compl                          nse_     h    t
        RW 0x0          RW          RW   RW   0x0    RW
                            ete                            crc
                       0x0         0x0  0x0         0x0           RW   RW
                             RW                             RW   0x0  0x0
                            0x0                            0x0




 SD/MMC Controller                                                                                                    Altera Corporation

         Send Feedback
<!-- p.15-102 (pdf 1076) -->
                                                                                                           cv_5v4
   15-102         cmd                                                                                   2020.02.28

            cmd Fields

            Bit              Name                           Description                      Access    Reset
          31         start_cmd      Once command is taken by CIU, bit is cleared. If Start    RW        0x0
                                    Cmd issued host should not attempt to write to any
                                    command registers. If write is attempted, hardware
                                    lock error is set in raw interrupt register. Once
                                    command is sent and response is received from SD_
                                    MMC_CEATA cards, Command Done bit is set in
                                    raw interrupt register.

                                          Value                     Description
                                    0x0               No Start Cmd
                                    0x1               Start Cmd Issued

          29         use_hold_reg   Set to one for SDR12 and SDR25 (with non-zero             RW        0x1
                                    phase-shifted cclk_in_drv); zero phase shift is not
                                    allowed in these modes. -Set to 1'b0 for SDR50,
                                    SDR104, and DDR50 (with zero phase-shifted cclk_
                                    in_drv). -Set to 1'b1 for SDR50, SDR104, and DDR50
                                    (with non-zero phase-shifted cclk_in_drv).

                                    Value                       Description
                                    0x0     CMD and DATA sent to card bypassing
                                            HOLD Register
                                    0x1     CMD and DATA sent to card through the
                                            HOLD Register

          28         volt_switch    Voltage switch bit. When set must be set for CMD11        RW        0x0
                                    only.

                                      Value                      Description
                                    0x0           No voltage switching - default
                                    0x1           Voltage switching enabled

          27         boot_mode      Type of Boot Mode.                                        RW        0x0

                                      Value                       Description
                                    0x0           Mandatory Boot Operation
                                    0x1           Alternate Boot Operation




Altera Corporation                                                                            SD/MMC Controller

                                                                                                Send Feedback
<!-- p.15-103 (pdf 1077) -->
cv_5v4
2020.02.28                                                                                    cmd      15-103

             Bit           Name                            Description                      Access    Reset
             26    disable_boot      When software sets this bit along with start_cmd,       RW        0x0
                                     CIU terminates the boot operation. Do NOT set
                                     disable_boot and enable_boot together.

                                        Value                    Description
                                     0x0            Boot not Terminated
                                     0x1            Terminate Boot

             25    expect_boot_ack   When Software sets this bit along with enable_boot,     RW        0x0
                                     CIU expects a boot acknowledge start pattern of 0-1-
                                     0 from the selected card.

                                           Value                 Description
                                     0x0             No Boot ACK
                                     0x1             Expect Boot ACK

             24    enable_boot       This bit should be set only for mandatory boot mode.    RW        0x0
                                     When Software sets this bit along with start_cmd,
                                     CIU starts the boot sequence for the corresponding
                                     card by asserting the CMD line low. Do NOT set
                                     disable_boot and enable_boot together

                                            Value                    Description
                                     0x0                Disable Boot
                                     0x1                Enable Boot

             23    ccs_expected      If the command expects Command Completion               RW        0x0
                                     Signal (CCS) from the CE-ATA device, the software
                                     should set this control bit. SD/MMC sets Data
                                     Transfer Over (DTO) bit in RINTSTS register and
                                     generates interrupt to host if Data Transfer Over
                                     interrupt is not masked.

                                     Value                    Description
                                     0x0     Interrupts are not enabled in CE-ATA device
                                             (nIEN = 1 in ATA control register), or
                                             command does not expect CCS from device
                                     0x1     Interrupts are enabled in CE-ATA device
                                             (nIEN = 0), and RW_BLK command expects
                                             command completion signal from CE-ATA
                                             device




 SD/MMC Controller                                                                            Altera Corporation

         Send Feedback
<!-- p.15-104 (pdf 1078) -->
                                                                                                                 cv_5v4
   15-104         cmd                                                                                         2020.02.28

            Bit              Name                              Description                         Access    Reset
          22         read_ceata_device   Software should set this bit to indicate that CE-ATA       RW        0x0
                                         device is being accessed for read transfer. This bit is
                                         used to disable read data timeout indication while
                                         performing CE-ATA read transfers. Maximum value
                                         of I/O transmission delay can be no less than 10
                                         seconds. SD/MMC should not indicate read data
                                         timeout while waiting for data from CE-ATA device.

                                         Value                     Description
                                         0x0     Host is not performing read access (RW_REG
                                                 or RW_BLK) towards CE-ATA device
                                         0x1     Host is performing read access (RW_REG or
                                                 RW_BLK) towards CE-ATA device

          21         update_clock_       Following register values transferred into card clock      RW        0x0
                     registers_only      domain: CLKDIV, CLRSRC, CLKENA. Changes card
                                         clocks (change frequency, truncate off or on, and set
                                         low-frequency mode); provided in order to change
                                         clock frequency or stop clock without having to send
                                         command to cards. During normal command
                                         sequence, when update_clock_registers_only = 0,
                                         following control registers are transferred from BIU
                                         to CIU: CMD, CMDARG, TMOUT, CTYPE, BLKSIZ,
                                         BYTCNT. CIU uses new register values for new
                                         command sequence to card(s). When bit is set, there
                                         are no Command Done interrupts because no
                                         command is sent to SD_MMC_CEATA cards.

                                         Value                     Description
                                         0x0     Normal command sequence
                                         0x1     Do not send commands, just update clock
                                                 register value into card clock domain

        20:16        card_number         Card number in use must always be 0.                       RW        0x0




Altera Corporation                                                                                  SD/MMC Controller

                                                                                                      Send Feedback
<!-- p.15-105 (pdf 1079) -->
cv_5v4
2020.02.28                                                                                              cmd      15-105

             Bit           Name                                  Description                          Access    Reset
             15    send_initialization     After power on, 80 clocks must be sent to the card for      RW        0x0
                                           initialization before sending any commands to card.
                                           Bit should be set while sending first command to card
                                           so that controller will initialize clocks before sending
                                           command to card. This bit should not be set for either
                                           of the boot modes (alternate or mandatory).

                                           Value                    Description
                                           0x0     Do not send initialization sequence (80
                                                   clocks of 1) before sending this command
                                           0x1     Send initialization sequence before sending
                                                   this command

             14    stop_abort_cmd          When open-ended or predefined data transfer is in           RW        0x0
                                           progress, and host issues stop or abort command to
                                           stop data transfer, bit should be set so that command/
                                           data state-machines of CIU can return correctly to
                                           idle state. This is also applicable for Boot mode
                                           transfers. To Abort boot mode, this bit should be set
                                           along with CMD[26] = disable_boot. Note: If abort is
                                           sent to function-number currently selected or not in
                                           data-transfer mode, then bit should be set to 0.

                                           Value                    Description
                                           0x0     Don't stop or abort command to stop current
                                                   data transfer in progress
                                           0x1     Stop or Abort command, intended to stop
                                                   current data transfer in progress

             13    wait_prvdata_complete   Determines when command is sent. The send                   RW        0x0
                                           command at once option is typically used to query
                                           status of card during data transfer or to stop current
                                           data transfer.

                                           Value                     Description
                                           0x0     Send command at once
                                           0x1     Wait for previous data transfer completion




 SD/MMC Controller                                                                                      Altera Corporation

         Send Feedback
<!-- p.15-106 (pdf 1080) -->
                                                                                                             cv_5v4
   15-106         cmd                                                                                     2020.02.28

            Bit              Name                            Description                       Access    Reset
          12         send_auto_stop   When set, SD/MMC sends stop command to SD_                RW        0x0
                                      MMC_CEATA cards at end of data transfer.
                                      Determine the following: *-when send_auto_stop bit
                                      should be set, since some data transfers do not need
                                      explicit stop commands. *-open-ended transfers that
                                      software should explicitly send to stop command.
                                      Additionally, when resume is sent to resume-
                                      suspended memory access of SD-Combo card, bit
                                      should be set correctly if suspended data transfer
                                      needs send_auto_stop. Don't care if no data expected
                                      from card.

                                      Value                      Description
                                      0x0       No stop command sent at end of data transfer
                                      0x1       Send stop command at end of data transfer

          11         transfer_mode    Block transfer command. Don't care if no data             RW        0x0
                                      expected

                                        Value                     Description
                                      0x0         Block data transfer command
                                      0x1         Stream data transfer command

          10         read_write       Read/Write from card. Don't care if no data transfer      RW        0x0
                                      expected.

                                            Value                    Description
                                      0x0               Read from card
                                      0x1               Write to card

            9        data_expected    Set decision on data transfer expecetd or not.            RW        0x0

                                       Value                     Description
                                      0x0        No data transfer expected (read/write)
                                      0x1        Data transfer expected (read/write)




Altera Corporation                                                                              SD/MMC Controller

                                                                                                  Send Feedback
<!-- p.15-107 (pdf 1081) -->
cv_5v4
2020.02.28                                                                                                   resp0     15-107

             Bit                  Name                                Description                          Access     Reset
             8       check_response_crc          Some of command responses do not return valid CRC           RW        0x0
                                                 bits. Software should disable CRC checks for those
                                                 commands in order to disable CRC checking by
                                                 controller.

                                                   Value                    Description
                                                 0x0        Do not check response CRC
                                                 0x1        Check Response CRC

             7       response_length             Provides long and short response                            RW        0x0

                                                  Value                     Description
                                                 0x0       Short response expected from card
                                                 0x1       Long response expected from card

             6       response_expect             Response expected from card.                                RW        0x0

                                                  Value                     Description
                                                 0x0       No response expected from card
                                                 0x1       Response expected from card

             5:0     cmd_index                   Tracks the command index number. Values from 0-             RW        0x0
                                                 31.


      resp0
                   Preserves previous command.


                        Module Instance                      Base Address                        Register Address
             sdmmc                                     0xFF704000                   0xFF704030


                   Offset: 0x30
                   Access: RO




 SD/MMC Controller                                                                                            Altera Corporation

         Send Feedback
<!-- p.15-108 (pdf 1082) -->
                                                                                                                                 cv_5v4
   15-108         resp1                                                                                                       2020.02.28

                                                                Bit Fields

            31        30       29      28   27   26     25     24       23      22      21    20      19     18         17     16

                                                               response0
                                                                RO 0x0

            15        14       13      12   11   10      9      8         7     6        5    4        3     2          1      0

                                                               response0
                                                                RO 0x0



            resp0 Fields

            Bit                     Name                                  Description                             Access     Reset
         31:0        response0                   Bit[31:0] of response.                                            RO         0x0



      resp1


                          Module Instance                    Base Address                            Register Address
            sdmmc                                     0xFF704000                        0xFF704034


                  Offset: 0x34
                  Access: RO

                                                                Bit Fields

            31        30       29      28   27   26     25     24       23      22      21    20      19     18         17     16

                                                               response1
                                                                RO 0x0

            15        14       13      12   11   10      9      8         7     6        5    4        3     2          1      0

                                                               response1
                                                                RO 0x0




Altera Corporation                                                                                                 SD/MMC Controller

                                                                                                                     Send Feedback
<!-- p.15-109 (pdf 1083) -->
cv_5v4
2020.02.28                                                                                                         resp2     15-109

             resp1 Fields

             Bit                     Name                                 Description                             Access     Reset
         31:0        response1                    Register represents bit[63:32] of long response. When            RO         0x0
                                                  CIU sends auto-stop command, then response is
                                                  saved in register. Response for previous command
                                                  sent by host is still preserved in Response 0 register.
                                                  Additional auto-stop issued only for data transfer
                                                  commands, and response type is always short for
                                                  them.


      resp2


                        Module Instance                       Base Address                           Register Address
             sdmmc                                     0xFF704000                       0xFF704038


                   Offset: 0x38
                   Access: RO

                                                                 Bit Fields

             31        30       29      28   27   26     25     24       23     22      21    20      19     18         17     16

                                                                response2
                                                                 RO 0x0

             15        14       13      12   11   10      9      8        7     6        5    4        3     2          1      0

                                                                response2
                                                                 RO 0x0



             resp2 Fields

             Bit                     Name                                 Description                             Access     Reset
         31:0        response2                    Bit[95:64] of long response                                      RO         0x0



      resp3


                        Module Instance                       Base Address                           Register Address
             sdmmc                                     0xFF704000                       0xFF70403C




 SD/MMC Controller                                                                                                  Altera Corporation

         Send Feedback
<!-- p.15-110 (pdf 1084) -->
                                                                                                                                   cv_5v4
   15-110         mintsts                                                                                                       2020.02.28

                  Offset: 0x3C
                  Access: RO

                                                                  Bit Fields

            31        30       29      28   27   26     25        24      23     22      21    20      19     18         17      16

                                                                response3
                                                                   RO 0x0

            15        14       13      12   11   10     9         8        7     6        5    4        3     2          1       0

                                                                response3
                                                                   RO 0x0



            resp3 Fields

            Bit                     Name                                   Description                             Access     Reset
         31:0        response3                   Bit[127:96] of long response                                       RO          0x0



      mintsts
                  Describes state of Masked Interrupt Register.


                       Module Instance                        Base Address                            Register Address
            sdmmc                                     0xFF704000                         0xFF704040


                  Offset: 0x40
                  Access: RO
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                  Bit Fields

            31        30       29      28   27   26     25        24      23     22      21    20      19     18         17      16

                                                            Reserved                                                            sdio_
                                                                                                                              interrup
                                                                                                                                  t
                                                                                                                               RO 0x0

            15        14       13      12   11   10     9         8        7     6        5    4        3     2          1       0

         ebe         acd    strer hlwer fifoo dshto datar respt datac respc rxfif dttxf                dt    cmd_     resp       cd
                               r     r  vuner        dto     o  rcerr rcerr odr ifodr                        done
        RO 0x0        RO                        RO                                                      RO             RO      RO 0x0
                                           r
                     0x0      RO    RO         0x0    RO    RO    RO    RO    RO    RO                 0x0    RO      0x0
                             0x0   0x0    RO         0x0   0x0   0x0   0x0   0x0   0x0                       0x0
                                         0x0




Altera Corporation                                                                                                  SD/MMC Controller

                                                                                                                      Send Feedback
<!-- p.15-111 (pdf 1085) -->
cv_5v4
2020.02.28                                                                                    mintsts     15-111

             mintsts Fields

             Bit              Name                          Description                       Access     Reset
             16    sdio_interrupt    Interrupt from SDIO card: one bit for each card.          RO         0x0
                                     Bit[16] is for Card[0]. SDIO interrupt for card
                                     enabled only if corresponding sdio_int_mask bit is set
                                     in Interrupt mask register (mask bit 1 enables
                                     interrupt; 0 masks interrupt). In MMC-Ver3.3-only
                                     mode, bits always 0.

                                       Value                    Description
                                     0x1         SDIO interrupt from card
                                     0x0         No SDIO interrupt from card

             15    ebe               Interrupt enabled only if corresponding bit in            RO         0x0
                                     interrupt mask register is set.

                                        Value                     Description
                                     0x0           End-bit error Mask
                                     0x1           End-bit error No Mask

             14    acd               Interrupt enabled only if corresponding bit in            RO         0x0
                                     interrupt mask register is set.

                                       Value                    Description
                                     0x0         Auto command done Mask
                                     0x1         Auto command done No Mask

             13    strerr            Interrupt enabled only if corresponding bit in            RO         0x0
                                     interrupt mask register is set.

                                        Value                    Description
                                     0x0           Start-bit error Mask
                                     0x1           Start-bit error No Mask

             12    hlwerr            Interrupt enabled only if corresponding bit in            RO         0x0
                                     interrupt mask register is set.

                                      Value                     Description
                                     0x0        Hardware locked write error Mask
                                     0x1        Hardware locked write error No Mask




 SD/MMC Controller                                                                               Altera Corporation

         Send Feedback
<!-- p.15-112 (pdf 1086) -->
                                                                                                         cv_5v4
   15-112         mintsts                                                                             2020.02.28

            Bit                 Name                         Description                   Access    Reset
          11         fifoovunerr       Interrupt enabled only if corresponding bit in       RO        0x0
                                       interrupt mask register is set.

                                        Value                    Description
                                       0x0       FIFO underrun/overrun error Mask
                                       0x1       FIFO underrun/overrun error No Mask

          10         dshto             Interrupt enabled only if corresponding bit in       RO        0x0
                                       interrupt mask register is set.

                                        Value                    Description
                                       0x0       Data starvation by host timeout Mask
                                       0x1       Data starvation by host timeout No Mask

            9        datardto          Interrupt enabled only if corresponding bit in       RO        0x0
                                       interrupt mask register is set.

                                         Value                    Description
                                       0x0         Data read timeout Mask
                                       0x1         Data read timeout No Mask

            8        respto            Interrupt enabled only if corresponding bit in       RO        0x0
                                       interrupt mask register is set.

                                         Value                    Description
                                       0x0         Response timeout Mask
                                       0x1         Response timeout No Mask

            7        datacrcerr        Interrupt enabled only if corresponding bit in       RO        0x0
                                       interrupt mask register is set.

                                         Value                    Description
                                       0x0          Data CRC error Mask
                                       0x1          Data CRC error No Mask

            6        respcrcerr        Interrupt enabled only if corresponding bit in       RO        0x0
                                       interrupt mask register is set.

                                         Value                    Description
                                       0x0         Response CRC error Mask
                                       0x1         Response CRC error No Mask




Altera Corporation                                                                          SD/MMC Controller

                                                                                              Send Feedback
<!-- p.15-113 (pdf 1087) -->
cv_5v4
2020.02.28                                                                            mintsts     15-113

             Bit              Name                         Description                Access     Reset
             5     rxfifodr          Interrupt enabled only if corresponding bit in    RO         0x0
                                     interrupt mask register is set.

                                      Value                    Description
                                     0x0        Receive FIFO data request Mask
                                     0x1        Receive FIFO data request No Mask

             4     dttxfifodr        Interrupt enabled only if corresponding bit in    RO         0x0
                                     interrupt mask register is set.

                                      Value                    Description
                                     0x0        Transmit FIFO data request Mask
                                     0x1        Transmit FIFO data request No Mask

             3     dt                Interrupt enabled only if corresponding bit in    RO         0x0
                                     interrupt mask register is set.

                                       Value                    Description
                                     0x0          Data transfer over Mask
                                     0x1          Data transfer over No Mask

             2     cmd_done          Interrupt enabled only if corresponding bit in    RO         0x0
                                     interrupt mask register is set.

                                       Value                    Description
                                     0x0          Command Done Mask
                                     0x1          Command Done No Mask

             1     resp              Interrupt enabled only if corresponding bit in    RO         0x0
                                     interrupt mask register is set.

                                       Value                     Description
                                     0x0          Response error Mask
                                     0x1          Response error No Mask

             0     cd                Interrupt enabled only if corresponding bit in    RO         0x0
                                     interrupt mask register is set.

                                        Value                    Description
                                     0x0           Card Detected Mask
                                     0x1           Card Detected No Mask



 SD/MMC Controller                                                                       Altera Corporation

         Send Feedback
<!-- p.15-114 (pdf 1088) -->
                                                                                                                                        cv_5v4
   15-114         rintsts                                                                                                            2020.02.28

      rintsts
                  Interrupt Status Before Masking.


                        Module Instance                            Base Address                            Register Address
            sdmmc                                        0xFF704000                          0xFF704044


                  Offset: 0x44
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                      Bit Fields

            31         30      29      28    27    26        25       24      23     22       21     20     19     18         17      16

                                                                 Reserved                                                            sdio_
                                                                                                                                   interrup
                                                                                                                                       t
                                                                                                                                    RW 0x0

            15         14      13      12    11    10        9        8        7      6       5      4       3     2          1       0

         ebe          acd      sbe    hle   frun   hto     bds       bar    dcrc    rcrc     rxdr   txdr    dto   cmd       re        cd
        RW 0x0         RW       RW     RW    RW     RW      RW        RW      RW      RW      RW     RW      RW    RW       RW     RW 0x0
                      0x0      0x0    0x0   0x0    0x0     0x0       0x0     0x0     0x0     0x0    0x0     0x0   0x0      0x0



            rintsts Fields

            Bit                     Name                                       Description                              Access     Reset
          16         sdio_interrupt                Interrupt from SDIO card.                                             RW          0x0

                                                     Value                          Description
                                                   0x1            SDIO interrupt from card bit
                                                   0x0            No SDIO interrupt from card bi

          15         ebe                           Writes to bits clear status bit. Value of 1 clears status             RW          0x0
                                                   bit, and value of 0 leaves bit intact. Bits are logged
                                                   regardless of interrupt mask status.

                                                   Value                           Description
                                                   0x0       End-bit error (read)/write no CRC (EBE)
                                                   0x1       Clears End-bit error (read)/write no CRC
                                                             (EBE)




Altera Corporation                                                                                                       SD/MMC Controller

                                                                                                                           Send Feedback
<!-- p.15-115 (pdf 1089) -->
cv_5v4
2020.02.28                                                                                    rintsts    15-115

             Bit          Name                          Description                          Access     Reset
             14    acd           Writes to bits clear status bit. Value of 1 clears status     RW        0x0
                                 bit, and value of 0 leaves bit intact. Bits are logged
                                 regardless of interrupt mask status.

                                  Value                      Description
                                 0x0        Auto command done (ACD)
                                 0x1        Clear Auto command done (ACD

             13    sbe           Writes to bits clear status bit. Value of 1 clears status     RW        0x0
                                 bit, and value of 0 leaves bit intact. Bits are logged
                                 regardless of interrupt mask status.

                                   Value                      Description
                                 0x0         Start-bit error (SBE)
                                 0x1         Clears Start-bit error (SBE)

             12    hle           Writes to bits clear status bit. Value of 1 clears status     RW        0x0
                                 bit, and value of 0 leaves bit intact. Bits are logged
                                 regardless of interrupt mask status.

                                  Value                     Description
                                 0x0       Hardware locked write error (HLE)
                                 0x1       Clears Hardware locked write error (HLE)

             11    frun          Writes to bits clear status bit. Value of 1 clears status     RW        0x0
                                 bit, and value of 0 leaves bit intact. Bits are logged
                                 regardless of interrupt mask status.

                                 Value                      Description
                                 0x0      FIFO underrun/overrun error (FRUN)
                                 0x1      Clear FIFO underrun/overrun error (FRUN)

             10    hto           Writes to bits clear status bit. Value of 1 clears status     RW        0x0
                                 bit, and value of 0 leaves bit intact. Bits are logged
                                 regardless of interrupt mask status.

                                 Value                      Description
                                 0x0      Data starvation-by-host timeout (HTO) /
                                          Volt_switch_int
                                 0x1      Clears Data starvation-by-host timeout
                                          (HTO) /Volt_switch_int




 SD/MMC Controller                                                                              Altera Corporation

         Send Feedback
<!-- p.15-116 (pdf 1090) -->
                                                                                                             cv_5v4
   15-116         rintsts                                                                                 2020.02.28

            Bit             Name                          Description                          Access    Reset
            9        bds           Writes to bits clear status bit. Value of 1 clears status    RW        0x0
                                   bit, and value of 0 leaves bit intact. Bits are logged
                                   regardless of interrupt mask status.

                                   Value                      Description
                                   0x0       Data read timeout (DRTO)/Boot Data Start
                                             (BDS)
                                   0x1       Clears Data read timeout (DRTO)/Boot Data
                                             Start (BDS)

            8        bar           Writes to bits clear status bit. Value of 1 clears status    RW        0x0
                                   bit, and value of 0 leaves bit intact. Bits are logged
                                   regardless of interrupt mask status.

                                   Value                      Description
                                   0x0       Response timeout (RTO)/Boot Ack Received
                                             (BAR)
                                   0x1       Clears Response timeout (RTO)/Boot Ack
                                             Received (BAR)

            7        dcrc          Writes to bits clear status bit. Value of 1 clears status    RW        0x0
                                   bit, and value of 0 leaves bit intact. Bits are logged
                                   regardless of interrupt mask status.

                                     Value                     Description
                                   0x0         Data CRC error (DCRC)
                                   0x1         Clears Data CRC error (DCRC)

            6        rcrc          Writes to bits clear status bit. Value of 1 clears status    RW        0x0
                                   bit, and value of 0 leaves bit intact. Bits are logged
                                   regardless of interrupt mask status.

                                    Value                      Description
                                   0x0        Response CRC error (RCRC)
                                   0x1        Clears Response CRC error (RCRC)

            5        rxdr          Writes to bits clear status bit. Value of 1 clears status    RW        0x0
                                   bit, and value of 0 leaves bit intact. Bits are logged
                                   regardless of interrupt mask status.

                                    Value                     Description
                                   0x0       Receive FIFO data request (RXDR)
                                   0x1       Clears Receive FIFO data request (RXDR)



Altera Corporation                                                                              SD/MMC Controller

                                                                                                  Send Feedback
<!-- p.15-117 (pdf 1091) -->
cv_5v4
2020.02.28                                                                                                    status    15-117

             Bit                Name                                    Description                          Access    Reset
             4       txdr                        Writes to bits clear status bit. Value of 1 clears status    RW        0x0
                                                 bit, and value of 0 leaves bit intact. Bits are logged
                                                 regardless of interrupt mask status.

                                                  Value                     Description
                                                  0x0       Transmit FIFO data request (TXDR)
                                                  0x1       Clears Transmit FIFO data request (TXDR)

             3       dto                         Writes to bits clear status bit. Value of 1 clears status    RW        0x0
                                                 bit, and value of 0 leaves bit intact. Bits are logged
                                                 regardless of interrupt mask status.

                                                   Value                     Description
                                                  0x0        Data transfer over (DTO)
                                                  0x1        Clears Data transfer over (DTO)

             2       cmd                         Writes to bits clear status bit. Value of 1 clears status    RW        0x0
                                                 bit, and value of 0 leaves bit intact. Bits are logged
                                                 regardless of interrupt mask status.

                                                    Value                    Description
                                                  0x0         Command done (CD)
                                                  0x1         Clears Command done (CD)

             1       re                          Writes to bits clear status bit. Value of 1 clears status    RW        0x0
                                                 bit, and value of 0 leaves bit intact. Bits are logged
                                                 regardless of interrupt mask status.

                                                    Value                     Description
                                                  0x0          Response error (RE)
                                                  0x1          Clears Response error (RE)

             0       cd                          Writes to bits clear status bit. Value of 1 clears status    RW        0x0
                                                 bit, and value of 0 leaves bit intact. Bits are logged
                                                 regardless of interrupt mask status.

                                                    Value                     Description
                                                  0x0          Card detect (CD)
                                                  0x1          Clears Card detect (CD)



      status
                   Reports various operting status conditions.

 SD/MMC Controller                                                                                             Altera Corporation

         Send Feedback
<!-- p.15-118 (pdf 1092) -->
                                                                                                                                      cv_5v4
   15-118         status                                                                                                           2020.02.28

                       Module Instance                           Base Address                            Register Address
            sdmmc                                        0xFF704000                        0xFF704048


                  Offset: 0x48
                  Access: RO
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                   Bit Fields

            31         30       29      28   27    26      25      24       23       22    21       20    19     18         17      16

            Reserved                                                    fifo_count                                               response
                                                                                                                                  _index
                                                                          RO 0x0
                                                                                                                                 RO 0x0

            15         14       13      12   11    10       9      8        7        6      5        4     3     2          1       0

                     response_index               data_ data_ data_             command_fsm_states       fifo_ fifo_ fifo_       fifo_rx_
                                                  state busy    3_                                        full empty tx_         watermar
                            RO 0x0                                                    RO 0x0
                                                   _mc_       statu                                                  water          k
                                                          RO                                                RO   RO
                                                   busy          s                                                    mark
                                                         0x0                                               0x0  0x1               RO 0x0
                                                     RO         RO                                                      RO
                                                    0x0        0x1                                                     0x1



            status Fields

            Bit                      Name                                   Description                               Access     Reset
        29:17        fifo_count                    FIFO count - Number of filled locations in FIFO                     RO          0x0

        16:11        response_index                Index of previous response, including any auto-stop                 RO          0x0
                                                   sent by core

          10         data_state_mc_busy            Data transmit or receive state-machine is busy.                     RO          0x0

                                                        Value                        Description
                                                   0x1           Data State MC busy
                                                   0x0           Data State MC not busy

            9        data_busy                     Inverted version of raw selected card_data[0]. The                  RO          0x0
                                                   default can be cardpresent or not present depend on
                                                   cdata_in.

                                                         Value                        Description
                                                   0x1             card data busy
                                                   0x0             card data not busy



Altera Corporation                                                                                                     SD/MMC Controller

                                                                                                                         Send Feedback
<!-- p.15-119 (pdf 1093) -->
cv_5v4
2020.02.28                                                                                        status    15-119

             Bit           Name                                  Description                     Access    Reset
             8     data_3_status        Raw selected card_data[3]; checks whether card is         RO        0x1
                                        present. The default can be cardpresent or not present
                                        depend on cdata_in.

                                              Value                     Description
                                        0x1             Card Present
                                        0x0             Card Not Present

             7:4   command_fsm_states   The command FSM state.                                    RO        0x0

                                        Value                       Description
                                        0x0     Idle, Wait for CCS, Send CCSD, or Boot
                                                Mode
                                        0x1     Send init sequence
                                        0x2     Tx cmd start bit
                                        0x3     Tx cmd tx bit
                                        0x4     Tx cmd index + arg
                                        0x5     Tx cmd crc7
                                        0x6     Tx cmd end bit
                                        0x7     Rx resp start bit
                                        0x8     Rx resp IRQ response
                                        0x9     Rx resp tx bit
                                        0xa     Rx resp cmd idx
                                        0xb     Rx resp data
                                        0xc     Rx resp crc7
                                        0xd     Rx resp end bit
                                        0xe     Cmd path wait NCC
                                        0xf     Wait: CMD-to-reponse turnaround

             3     fifo_full            FIFO is full status.                                      RO        0x0

                                              Value                     Description
                                        0x0              FIFO is full
                                        0x1              FIFO is not full




 SD/MMC Controller                                                                                 Altera Corporation

         Send Feedback
<!-- p.15-120 (pdf 1094) -->
                                                                                                                            cv_5v4
   15-120         fifoth                                                                                                 2020.02.28

            Bit                   Name                                  Description                          Access     Reset
            2        fifo_empty                 FIFO is empty status.                                          RO        0x1

                                                      Value                    Description
                                                0x1              FIFO is empty
                                                0x0              FIFO not empty

            1        fifo_tx_watermark          FIFO reached Transmit watermark level; not qualified           RO        0x1
                                                with data transfer.

                                                Value                      Description
                                                0x1     FIFO reached transmit watermark level: not
                                                        qualified with data transfer.
                                                0x0     FIFO not at transmit watermark Level

            0        fifo_rx_watermark          FIFO reached Receive watermark level; not qualified            RO        0x0
                                                with data transfer

                                                Value                      Description
                                                0x0     FIFO reached watermark level; not qualified
                                                        with data transfer.
                                                0x1     FIFO not at watermark Level



      fifoth
                  DMA and FIFO Control Fields.


                           Module Instance                    Base Address                         Register Address
            sdmmc                                     0xFF704000                      0xFF70404C


                  Offset: 0x4C
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.




Altera Corporation                                                                                             SD/MMC Controller

                                                                                                                 Send Feedback
<!-- p.15-121 (pdf 1095) -->
cv_5v4
2020.02.28                                                                                                        fifoth    15-121

                                                                   Bit Fields

             31      30        29      28   27   26       25      24       23     22       21     20   19   18         17     16

       Reserved     dw_dma_multiple_                                                   rx_wmark
                    transaction_size
                                                                                       RW 0x3FF
                             RW 0x0

             15      14        13      12   11   10       9        8        7     6        5      4    3    2          1      0

                   Reserved                                                            tx_wmark
                                                                                        RW 0x0



             fifoth Fields

             Bit                    Name                                    Description                          Access     Reset
         30:28      dw_dma_multiple_             Burst size of multiple transaction; should be                    RW         0x0
                    transaction_size             programmed same as DMA controller multiple-
                                                 transaction-size SRC/DEST_MSIZE. The units for
                                                 transfers is 32 bits. A single transfer would be
                                                 signalled based on this value. Value should be sub-
                                                 multiple of 512. Allowed combinations for MSize and
                                                 TX_WMark.

                                                  Value                         Description
                                                 0x0           Msize 1 and TX_WMARK 1-1023
                                                 0x1           Msize 4 and TX_WMARK 256
                                                 0x2           Msize 8 and TX_WMARK 128
                                                 0x3           Msize 16 and TX_WMARK 64
                                                 0x5           Msize 1 and RX_WMARK 512
                                                 0x6           Msize 4 and RX_WMARK 128
                                                 0x7           Msize 8 and RX_WMARK 64




 SD/MMC Controller                                                                                                 Altera Corporation

         Send Feedback
<!-- p.15-122 (pdf 1096) -->
                                                                                                                             cv_5v4
   15-122         cdetect                                                                                                 2020.02.28

            Bit                 Name                                     Description                           Access    Reset
        27:16        rx_wmark                      FIFO threshold watermark level when receiving data           RW       0x3FF
                                                   to card. When FIFO data count reaches greater than
                                                   this number, DMA/FIFO request is raised. During
                                                   end of packet, request is generated regardless of
                                                   threshold programming in order to complete any
                                                   remaining data. In non-DMA mode, when receiver
                                                   FIFO threshold (RXDR) interrupt is enabled, then
                                                   interrupt is generated instead of DMA request.
                                                   During end of packet, interrupt is not generated if
                                                   threshold programming is larger than any remaining
                                                   data. It is responsibility of host to read remaining
                                                   bytes on seeing Data Transfer Done interrupt. In
                                                   DMA mode, at end of packet, even if remaining bytes
                                                   are less than threshold, DMA request does single
                                                   transfers to flush out any remaining bytes before Data
                                                   Transfer Done interrupt is set. 12 bits - 1 bit less than
                                                   FIFO-count of status register, which is 13 bits.
                                                   Limitation: RX_WMark <= 1022 Recommended: 511;
                                                   means greater than (FIFO_DEPTH/2) - 1) NOTE: In
                                                   DMA mode during CCS time-out, the DMA does not
                                                   generate the request at the end of packet, even if
                                                   remaining bytes are less than threshold. In this case,
                                                   there will be some data left in the FIFO. It is the
                                                   responsibility of the application to reset the FIFO
                                                   after the CCS timeout.

         11:0        tx_wmark                      FIFO threshold watermark level when transmitting             RW        0x0
                                                   data to card. When FIFO data count is less than or
                                                   equal to this number, DMA/FIFO request is raised. If
                                                   Interrupt is enabled, then interrupt occurs. During
                                                   end of packet, request or interrupt is generated,
                                                   regardless of threshold programming. In non-DMA
                                                   mode, when transmit FIFO threshold (TXDR)
                                                   interrupt is enabled, then interrupt is generated
                                                   instead of DMA request. During end of packet, on last
                                                   interrupt, host is responsible for filling FIFO with
                                                   only required remaining bytes (not before FIFO is full
                                                   or after CIU completes data transfers, because FIFO
                                                   may not be empty). In DMA mode, at end of packet,
                                                   if last transfer is less than burst size, DMA controller
                                                   does single cycles until required bytes are transferred.
                                                   12 bits - 1 bit less than FIFO-count of status register,
                                                   which is 13 bits. Limitation: TX_WMark >= 1;
                                                   Recommended: FIFO_DEPTH/2 = 512; (means less
                                                   than or equal to 512)


      cdetect
                  Determines if card is present.




Altera Corporation                                                                                              SD/MMC Controller

                                                                                                                  Send Feedback
<!-- p.15-123 (pdf 1097) -->
cv_5v4
2020.02.28                                                                                                          wrtprt      15-123

                        Module Instance                         Base Address                           Register Address
             sdmmc                                      0xFF704000                        0xFF704050


                   Offset: 0x50
                   Access: RO
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                   Bit Fields

             31        30       29      28   27   26      25       24      23     22      21    20      19     18         17      16

                                                                   Reserved

             15        14       13      12   11   10      9        8        7     6        5    4        3     2          1       0

                                                              Reserved                                                          card_
                                                                                                                               detect_n
                                                                                                                               RO 0x1



             cdetect Fields

             Bit                     Name                                   Description                             Access     Reset
             0       card_detect_n                Value on sdmmc_cd_i input port.                                    RO          0x1

                                                       Value                      Description
                                                  0x1              Card not Detected
                                                  0x0              Card Detected



      wrtprt
                   See Field Description.


                        Module Instance                         Base Address                           Register Address
             sdmmc                                      0xFF704000                        0xFF704054


                   Offset: 0x54
                   Access: RO
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.




 SD/MMC Controller                                                                                                    Altera Corporation

         Send Feedback
<!-- p.15-124 (pdf 1098) -->
                                                                                                                                   cv_5v4
   15-124         tcbcnt                                                                                                        2020.02.28

                                                                   Bit Fields

            31        30       29      28   27   26      25        24      23     22      21    20      19     18         17     16

                                                                   Reserved

            15        14       13      12   11   10       9        8        7     6        5    4        3     2          1       0

                                                              Reserved                                                         write_
                                                                                                                               protect
                                                                                                                               RO 0x1



            wrtprt Fields

            Bit                     Name                                    Description                             Access     Reset
            0        write_protect               Value on sdmmc_wp_i input port.                                     RO         0x1

                                                      Value                      Description
                                                 0x1             Write Protect Enabled
                                                 0x0             Write Protect Disabled



      tcbcnt


                       Module Instance                          Base Address                           Register Address
            sdmmc                                      0xFF704000                         0xFF70405C


                  Offset: 0x5C
                  Access: RO

                                                                   Bit Fields

            31        30       29      28   27   26      25        24      23     22      21    20      19     18         17     16

                                                         trans_card_byte_count
                                                                    RO 0x0

            15        14       13      12   11   10       9        8        7     6        5    4        3     2          1       0

                                                         trans_card_byte_count
                                                                    RO 0x0



            tcbcnt Fields

            Bit                     Name                                    Description                             Access     Reset
         31:0        trans_card_byte_count       Number of bytes transferred by CIU unit to card.                    RO         0x0




Altera Corporation                                                                                                   SD/MMC Controller

                                                                                                                       Send Feedback
<!-- p.15-125 (pdf 1099) -->
cv_5v4
2020.02.28                                                                                                       tbbcnt     15-125

      tbbcnt
                   Tracks number of bytes transferred between Host and FIFO.


                        Module Instance                       Base Address                          Register Address
             sdmmc                                     0xFF704000                      0xFF704060


                   Offset: 0x60
                   Access: RO

                                                                Bit Fields

             31        30       29      28   27   26     25     24      23     22      21    20      19     18         17     16

                                                         trans_fifo_byte_count
                                                                 RO 0x0

             15        14       13      12   11   10     9      8        7     6        5    4        3     2          1      0

                                                         trans_fifo_byte_count
                                                                 RO 0x0



             tbbcnt Fields

             Bit                     Name                                Description                             Access     Reset
         31:0        trans_fifo_byte_count        Number of bytes transferred between Host/DMA                    RO         0x0
                                                  memory and BIU FIFO. In 32-bit AMBA data-bus-
                                                  width modes, register should be accessed in full to
                                                  avoid read-coherency problems. Both TCBCNT and
                                                  TBBCNT share same coherency register.


      debnce


                        Module Instance                       Base Address                          Register Address
             sdmmc                                     0xFF704000                      0xFF704064


                   Offset: 0x64
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.




 SD/MMC Controller                                                                                                 Altera Corporation

         Send Feedback
<!-- p.15-126 (pdf 1100) -->
                                                                                                                                     cv_5v4
   15-126         usrid                                                                                                           2020.02.28

                                                                    Bit Fields

            31        30       29      28       27   26     25     24       23     22      21    20      19     18         17      16

                                     Reserved                                                   debounce_count
                                                                                                 RW 0xFFFFFF

            15        14       13      12       11   10      9      8        7     6        5    4        3      2         1       0

                                                                 debounce_count
                                                                  RW 0xFFFFFF



            debnce Fields

            Bit                     Name                                     Description                             Access      Reset
         23:0        debounce_count                  Number of host clocks l4_mp_clk used by debounce                 RW        0xFFFFF
                                                     filter logic; typical debounce time is 5-25 ms.                               F



      usrid


                          Module Instance                        Base Address                           Register Address
            sdmmc                                         0xFF704000                       0xFF704068


                  Offset: 0x68
                  Access: RW

                                                                    Bit Fields

            31        30       29      28       27   26     25     24       23     22      21    20      19     18         17      16

                                                                    usr_id
                                                                 RW 0x7967797

            15        14       13      12       11   10      9      8        7     6        5    4        3      2         1       0

                                                                    usr_id
                                                                 RW 0x7967797



            usrid Fields

            Bit                     Name                                     Description                             Access      Reset
         31:0        usr_id                          User identification field; Value is 0x7967797.                   RW        0x79677
                                                                                                                                   97


      verid



Altera Corporation                                                                                                    SD/MMC Controller

                                                                                                                        Send Feedback
<!-- p.15-127 (pdf 1101) -->
cv_5v4
2020.02.28                                                                                                          hcon      15-127

                        Module Instance                       Base Address                           Register Address
             sdmmc                                     0xFF704000                       0xFF70406C


                   Offset: 0x6C
                   Access: RO

                                                                 Bit Fields

             31        30       29      28   27   26     25     24       23     22      21    20      19     18         17      16

                                                                 ver_id
                                                              RO 0x5342240A

             15        14       13      12   11   10     9      8         7     6        5    4        3     2          1       0

                                                                 ver_id
                                                              RO 0x5342240A



             verid Fields

             Bit                     Name                                 Description                             Access      Reset
         31:0        ver_id                       Synopsys version id. Current value is 32'h5342240a               RO        0x53422
                                                                                                                               40A


      hcon
                   Hardware configurations registers. Register can be used to develop configuration-independent software
                   drivers.


                        Module Instance                       Base Address                           Register Address
             sdmmc                                     0xFF704000                       0xFF704070


                   Offset: 0x70
                   Access: RO
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.




 SD/MMC Controller                                                                                                  Altera Corporation

         Send Feedback
<!-- p.15-128 (pdf 1102) -->
                                                                                                                                             cv_5v4
   15-128         hcon                                                                                                                    2020.02.28

                                                                      Bit Fields

            31        30      29      28   27   26       25         24        23     22       21    20       19     18           17        16

                         Reserved               aro           ncd           scfp    ihr      rios       dmadatawidth                  dmaintf
                                                 RO          RO 0x0           RO     RO       RO           RO 0x1                     RO 0x0
                                                0x0                          0x1    0x1      0x0

            15        14      13      12   11   10        9         8          7     6        5     4        3         2         1          0

                            haddrwidth                        hdatawidth           hbus                     nc                             ct
                             RO 0xC                             RO 0x1               RO                   RO 0x0                         RO 0x1
                                                                                    0x0



            hcon Fields

            Bit                    Name                                        Description                                 Access        Reset
          26         aro                        Area optimized                                                              RO            0x0

                                                     Value                          Description
                                                0x0             Not Optimized For Area

        25:24        ncd                        Number of clock dividers less one                                           RO            0x0

                                                      Value                          Description
                                                0x0                 One Clock Divider

          23         scfp                       Clock False Path                                                            RO            0x1

                                                      Value                          Description
                                                0x1                 Clock False Path Set

          22         ihr                        Implement hold register                                                     RO            0x1

                                                     Value                          Description
                                                0x1            Implements Hold Register

          21         rios                       FIFO RAM location                                                           RO            0x0

                                                  Value                            Description
                                                0x0            FIFO RAM Outside IP Core




Altera Corporation                                                                                                          SD/MMC Controller

                                                                                                                              Send Feedback
<!-- p.15-129 (pdf 1103) -->
cv_5v4
2020.02.28                                                                                 uhs_reg     15-129

             Bit               Name                          Description                   Access     Reset
         20:18       dmadatawidth     Encodes bit width of external DMA controller           RO        0x1
                                      interface. Doesn't apply to the SD/MMC because it
                                      has no external DMA controller interface.

                                              Value                  Description
                                      0x1                 32-bits wide

         17:16       dmaintf          DMA interface type                                     RO        0x0

                                      Value                     Description
                                      0x0      No External DMA Controller Interface (SD/
                                               MMC has its own internal DMA Controller

         15:10       haddrwidth       Slave bus address width less one                       RO        0xC

                                            Value                    Description
                                      0xc                Width 13 Bits

             9:7     hdatawidth       Slave bus data width                                   RO        0x1

                                            Value                    Description
                                      0x1                Width 32 Bits

             6       hbus             Slave bus type.                                        RO        0x0

                                              Value                   Description
                                      0x0                 APB Bus

             5:1     nc               Maximum number of cards less one                       RO        0x0

                                              Value                   Description
                                      0x0                 1 Card

             0       ct               Supported card types                                   RO        0x1

                                         Value                     Description
                                      0x1             Card Type SD/MMC



      uhs_reg
                   UHS-1 Register




 SD/MMC Controller                                                                            Altera Corporation

         Send Feedback
<!-- p.15-130 (pdf 1104) -->
                                                                                                                                     cv_5v4
   15-130         rst_n                                                                                                           2020.02.28

                          Module Instance                        Base Address                           Register Address
            sdmmc                                      0xFF704000                          0xFF704074


                  Offset: 0x74
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                    Bit Fields

            31        30       29      28   27   26      25         24      23     22      21     20     19     18         17      16

                                                               Reserved                                                         ddr_reg
                                                                                                                                 RW 0x0

            15        14       13      12   11   10        9        8        7     6        5     4       3     2          1       0

                                                               Reserved                                                         volt_reg
                                                                                                                                 RW 0x0



            uhs_reg Fields

            Bit                     Name                                     Description                             Access     Reset
          16         ddr_reg                     Determines the voltage fed to the buffers by an                      RW          0x0
                                                 external voltage regulator.

                                                       Value                        Description
                                                 0x0                    Non-DDR mode
                                                 0x1                    DDR mode

            0        volt_reg                    Determines the voltage fed to the buffers by an                      RW          0x0
                                                 external voltage regulator. These bits function as the
                                                 output of the host controller and are fed to an external
                                                 voltage regulator. The voltage regulator must switch
                                                 the voltage of the buffers of a particular card to either
                                                 3.3V or 1.8V, depending on the value programmed in
                                                 the register.

                                                   Value                         Description
                                                 0x0            Buffers supplied with 3.3V Vdd
                                                 0x1            Buffers supplied with 1.8V Vdd



      rst_n



Altera Corporation                                                                                                    SD/MMC Controller

                                                                                                                        Send Feedback
<!-- p.15-131 (pdf 1105) -->
cv_5v4
2020.02.28                                                                                                             bmod      15-131

                        Module Instance                           Base Address                           Register Address
             sdmmc                                      0xFF704000                          0xFF704078


                   Offset: 0x78
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                     Bit Fields

             31        30       29      28   27   26        25       24      23     22      21     20     19     18         17     16

                                                                     Reserved

             15        14       13      12   11   10        9        8        7     6        5     4       3     2          1      0

                                                                Reserved                                                         card_
                                                                                                                                 reset
                                                                                                                                 RW 0x1



             rst_n Fields

             Bit                     Name                                     Description                             Access     Reset
             0       card_reset                   This bit causes the cards to enter pre-idle state, which             RW         0x1
                                                  requires it to be re-initialized.

                                                        Value                        Description
                                                  0x1                 Active Mode
                                                  0x0                 Not Active Mode



      bmod
                   Details different bus operating modes.


                        Module Instance                           Base Address                           Register Address
             sdmmc                                      0xFF704000                          0xFF704080


                   Offset: 0x80
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.



 SD/MMC Controller                                                                                                      Altera Corporation

         Send Feedback
<!-- p.15-132 (pdf 1106) -->
                                                                                                                                cv_5v4
   15-132         bmod                                                                                                       2020.02.28

                                                                Bit Fields

            31        30       29      28   27   26      25     24      23     22       21       20    19   18         17     16

                                                                Reserved

            15        14       13      12   11   10      9      8        7     6        5         4    3    2          1      0

                          Reserved                      pbl             de                       dsl                 fb      swr
                                                       RO 0x0           RW                   RW 0x0                  RW     RW 0x0
                                                                       0x0                                          0x0



            bmod Fields

            Bit                     Name                                 Description                             Access     Reset
         10:8        pbl                         These bits indicate the maximum number of beats to               RO         0x0
                                                 be performed in one IDMAC transaction. The
                                                 IDMAC will always attempt to burst as specified in
                                                 PBL each time it starts a Burst transfer on the host
                                                 bus. This value is the mirror of MSIZE of FIFOTH
                                                 register. In order to change this value, write the
                                                 required value to FIFOTH register. This is an encode
                                                 value as follows.

                                                        Value                       Description
                                                 0x0                  Transfer 1
                                                 0x1                  Transfer 4
                                                 0x2                  Transfer 8
                                                 0x3                  Transfer 16
                                                 0x4                  Transfer 32
                                                 0x5                  Transfer 64
                                                 0x6                  Transfer 128
                                                 0x7                  Transfer 256

            7        de                          Enables and Disables Internal DMA.                               RW         0x0

                                                       Value                       Description
                                                 0x1                IDMAC Enable
                                                 0x0                IDMAC Disable

          6:2        dsl                         Specifies the number of HWord/Word/Dword                         RW         0x0
                                                 (depending on 16/32/64-bit bus) to skip between two
                                                 unchained descriptors.




Altera Corporation                                                                                                SD/MMC Controller

                                                                                                                    Send Feedback
<!-- p.15-133 (pdf 1107) -->
cv_5v4
2020.02.28                                                                                                            pldmnd     15-133

             Bit                     Name                                     Description                             Access     Reset
             1       fb                           Controls whether the AHB Master interface performs                   RW         0x0
                                                  fixed burst transfers or not. Will use only SINGLE,
                                                  INCR4, INCR8 or INCR16 during start of normal
                                                  burst transfers.

                                                       Value                       Description
                                                  0x1            AHB Master Fixed Burst
                                                  0x0            Non Fixed Burst - default

             0       swr                          This bit resets all internal registers of the DMA                    RW         0x0
                                                  Controller. It is automatically cleared after 1 clock
                                                  cycle.

                                                    Value                          Description
                                                  0x1           Resets DMA Internal Registers
                                                  0x0           No reset - default



      pldmnd
                   See Field Description.


                        Module Instance                          Base Address                            Register Address
             sdmmc                                      0xFF704000                          0xFF704084


                   Offset: 0x84
                   Access: WO

                                                                    Bit Fields

             31        30       29      28   27   26       25       24        23     22     21    20      19     18         17     16

                                                                         pd
                                                                     WO 0x0

             15        14       13      12   11   10        9       8         7      6       5    4        3     2          1      0

                                                                         pd
                                                                     WO 0x0




 SD/MMC Controller                                                                                                      Altera Corporation

         Send Feedback
<!-- p.15-134 (pdf 1108) -->
                                                                                                                                       cv_5v4
   15-134         dbaddr                                                                                                            2020.02.28

            pldmnd Fields

            Bit                     Name                                    Description                             Access         Reset
         31:0        pd                          If the OWN bit of a descriptor is not set, the FSM                  WO             0x0
                                                 goes to the Suspend state. The host needs to write any
                                                 value into this register for the IDMAC FSM to resume
                                                 normal descriptor fetch operation.


      dbaddr
                  See Field Descriptor


                       Module Instance                         Base Address                            Register Address
            sdmmc                                     0xFF704000                          0xFF704088


                  Offset: 0x88
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                 Bit Fields

            31        30       29      28   27   26     25       24         23    22      21    20      19     18         17         16

                                                                      sdl
                                                                  RW 0x0

            15        14       13      12   11   10      9       8          7     6        5    4        3     2          1          0

                                                         sdl                                                                   Reserved
                                                       RW 0x0



            dbaddr Fields

            Bit                     Name                                    Description                             Access         Reset
         31:2        sdl                         Contains the base address of the First Descriptor. This             RW             0x0
                                                 is the byte address divided by 4.


      idsts
                  Sets Internal DMAC Status Fields


                       Module Instance                         Base Address                            Register Address
            sdmmc                                     0xFF704000                          0xFF70408C



Altera Corporation                                                                                                   SD/MMC Controller

                                                                                                                       Send Feedback
<!-- p.15-135 (pdf 1109) -->
cv_5v4
2020.02.28                                                                                                                idsts    15-135

                   Offset: 0x8C
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                        Bit Fields

             31        30       29      28     27     26      25        24      23     22      21    20     19     18         17     16

                                                                   Reserved                                                         fsm
                                                                                                                                   RO 0x0

             15        14       13      12     11     10       9        8        7      6       5     4      3      2         1      0

                    fsm                        eb             ais      nis      Reserved       ces   du    Reser   fbe      ri       ti
                                                                                                            ved
                   RO 0x0                    RO 0x0            RW       RW                      RW    RW            RW      RW     RW 0x0
                                                              0x0      0x0                     0x0   0x0           0x0     0x0



             idsts Fields

             Bit                     Name                                        Description                            Access     Reset
         16:13       fsm                              DMAC FSM present state.                                            RO         0x0

                                                           Value                       Description
                                                      0x0             DMA IDLE
                                                      0x1             DMA SUSPEND
                                                      0x2             DESC_RD
                                                      0x3             DESC_CHK
                                                      0x4             DMA RD REQ WAIT
                                                      0x5             DMA WR REQ WAIT
                                                      0x6             DMA RD
                                                      0x7             DMA WR
                                                      0x8             DESC CLOSE

         12:10       eb                               Indicates the type of error that caused a Bus Error.               RO         0x0
                                                      Valid only with Fatal Bus Error bit (IDSTS[2]) set.
                                                      This field does not generate an interrupt.

                                                      Value                          Description
                                                      0x1     Host Abort during transmission Status Bit
                                                      0x2     Host Abort received during reception Status
                                                              Bit




 SD/MMC Controller                                                                                                        Altera Corporation

         Send Feedback
<!-- p.15-136 (pdf 1110) -->
                                                                                                            cv_5v4
   15-136         idsts                                                                                  2020.02.28

            Bit            Name                          Description                          Access    Reset
            9        ais          Logical OR of the following: IDSTS[2] - Fatal Bus            RW        0x0
                                  Interrupt IDSTS[4] - DU bit Interrupt IDSTS[5] -
                                  Card Error Summary Interrupt Only unmasked bits
                                  affect this bit. This is a sticky bit and must be cleared
                                  each time a corresponding bit that causes AIS to be
                                  set is cleared.

                                  Value                      Description
                                  0x1     Clears Abnormal Summary Interrupt Status
                                          Bit
                                  0x0     No Clear Abnormal Summary Interrupt
                                          Status Bit

            8        nis          Logical OR of the following: IDSTS[0] - Transmit             RW        0x0
                                  Interrupt IDSTS[1] - Receive Interrupt Only
                                  unmasked bits affect this bit. This is a sticky bit and
                                  must be cleared each time a corresponding bit that
                                  causes NIS to be set is cleared.

                                  Value                      Description
                                  0x1     Clears Normal Interrupt Summary Status Bit
                                  0x0     No Clear Normal Interrupt Summary Status
                                          Bit

            5        ces          Indicates the status of the transaction to/from the          RW        0x0
                                  card; also present in RINTSTS. Indicates the logical
                                  OR of the following bits: EBE - End Bit Error RTO -
                                  Response Timeout/Boot Ack Timeout RCRC -
                                  Response CRC SBE - Start Bit Error DRTO - Data
                                  Read Timeout/BDS timeout DCRC - Data CRC for
                                  Receive RE - Response Error

                                  Value                      Description
                                  0x1     Clears Card Error Summary Interrupt Status
                                          Bit
                                  0x0     No Clear Card Error Summary Interrupt
                                          Status Bit




Altera Corporation                                                                             SD/MMC Controller

                                                                                                 Send Feedback
<!-- p.15-137 (pdf 1111) -->
cv_5v4
2020.02.28                                                                                                  idinten     15-137

             Bit                  Name                                 Description                          Access     Reset
             4       du                        This status bit is set when the descriptor is unavailable      RW        0x0
                                               due to OWN bit = 0 (DES0[31] =0).

                                                Value                     Description
                                                0x1      Clears Descriptor Unavailable Interrupt
                                                         Status Bit
                                                0x0      No Clear of Descriptor Unavailable Interrupt
                                                         Status Bit

             2       fbe                       Indicates that a Bus Error occurred (IDSTS[12:10]).            RW        0x0
                                               When setthe DMA disables all its bus accesses.

                                                Value                     Description
                                                0x1      Clears Fatal Bus Error Interrupt Status Bit
                                                0x0      No Clear of Fatal Bus Error Interrupt Status
                                                         Bit

             1       ri                        Indicates the completion of data reception for a               RW        0x0
                                               descriptor

                                                Value                       Description
                                                0x1      Clears Receive Interrupt Status Bit
                                                0x0      No Clear of Receive Interrupt Status Bit

             0       ti                        Indicates that data transmission is finished for a             RW        0x0
                                               descriptor.

                                                Value                       Description
                                                0x1      Clears Transmit Interrupt Status Bit
                                                0x0      No Clear of Transmit Interrupt Status Bit



      idinten
                   Various DMA Interrupt Enable Status


                        Module Instance                      Base Address                         Register Address
             sdmmc                                    0xFF704000                     0xFF704090


                   Offset: 0x90
                   Access: RW



 SD/MMC Controller                                                                                             Altera Corporation

         Send Feedback
<!-- p.15-138 (pdf 1112) -->
                                                                                                                                cv_5v4
   15-138         idinten                                                                                                    2020.02.28

                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                 Bit Fields

            31        30     29        28   27   26       25    24       23     22      21    20     19     18         17     16

                                                                Reserved

            15        14     13        12   11   10       9     8         7      6       5     4      3      2         1      0

                            Reserved                      ai    ni       Reserved       ces   du    Reser   fbe      ri       ti
                                                                                                     ved
                                                          RW    RW                       RW    RW            RW      RW     RW 0x0
                                                         0x0   0x0                      0x0   0x0           0x0     0x0



            idinten Fields

            Bit                   Name                                    Description                            Access     Reset
            9        ai                          This bit enables the following bits: IDINTEN[2] -                RW         0x0
                                                 Fatal Bus Error Interrupt IDINTEN[4] - DU Interrupt
                                                 IDINTEN[5] - Card Error Summary Interrupt

                                                 Value                        Description
                                                 0x1      Abnormal Interrupt Summary is enabled
                                                 0x0      Abnormal Interrupt Summary is disabled

            8        ni                          Enable and Disable Normal Interrupt Summary                      RW         0x0

                                                  Value                       Description
                                                 0x1       Normal Interrupt Summary is enabled
                                                 0x0       Normal Interrupt Summary is disabled

            5        ces                         Enable and disable Card Error Interrupt Summary                  RW         0x0

                                                 Value                        Description
                                                 0x1      Card Error Summary Interrupt is enabled
                                                 0x0      Card Error Summary Interrupt is disabled

            4        du                          When set along with Abnormal Interrupt Summary                   RW         0x0
                                                 Enable, the DU interrupt is enabled.

                                                 Value                        Description
                                                 0x1      Descriptor Unavailable Interrupt is enabled
                                                 0x0      Descriptor Unavailable Interrupt is disabled




Altera Corporation                                                                                                SD/MMC Controller

                                                                                                                    Send Feedback
<!-- p.15-139 (pdf 1113) -->
cv_5v4
2020.02.28                                                                                                              dscaddr     15-139

             Bit                     Name                                       Description                             Access      Reset
             2       fbe                          When set with Abnormal Interrupt Summary Enable,                        RW         0x0
                                                  the Fatal Bus Error Interrupt is enabled.

                                                   Value                             Description
                                                  0x1           Fatal Bus Error Interrupt is enabled
                                                  0x0           Fatal Bus Error Interrupt is disabled

             1       ri                           Enables and Disables Receive Interrupt when Normal                      RW         0x0
                                                  Interrupt Summary Enable is set.

                                                    Value                            Description
                                                  0x1            Receive Interrupt is enabled
                                                  0x0            Receive Interrupt is disabled

             0       ti                           Enables and Disables Transmit Interrupt when                            RW         0x0
                                                  Normal Interrupt Summary Enable is set.

                                                    Value                            Description
                                                  0x1            Transmit Interrupt is enabled
                                                  0x0            Transmit Interrupt is disabled



      dscaddr
                   See Field Description.


                        Module Instance                           Base Address                             Register Address
             sdmmc                                      0xFF704000                            0xFF704094


                   Offset: 0x94
                   Access: RO

                                                                     Bit Fields

             31        30       29      28   27   26       25        24         23     22     21    20      19     18          17     16

                                                                          hda
                                                                      RO 0x0

             15        14       13      12   11   10        9        8          7      6       5    4        3     2           1      0

                                                                          hda
                                                                      RO 0x0




 SD/MMC Controller                                                                                                         Altera Corporation

         Send Feedback
<!-- p.15-140 (pdf 1114) -->
                                                                                                                                 cv_5v4
   15-140         bufaddr                                                                                                     2020.02.28

            dscaddr Fields

            Bit                     Name                                  Description                             Access     Reset
         31:0        hda                         Cleared on reset. Pointer updated by IDMAC during                 RO         0x0
                                                 operation. This register points to the start address of
                                                 the current descriptor read by the IDMAC.


      bufaddr
                  See Field Description.


                       Module Instance                       Base Address                            Register Address
            sdmmc                                     0xFF704000                        0xFF704098


                  Offset: 0x98
                  Access: RO

                                                                Bit Fields

            31        30       29      28   27   26     25     24         23    22      21    20      19     18         17     16

                                                                    hba
                                                                RO 0x0

            15        14       13      12   11   10      9      8         7     6        5    4        3     2          1      0

                                                                    hba
                                                                RO 0x0



            bufaddr Fields

            Bit                     Name                                  Description                             Access     Reset
         31:0        hba                         Cleared on Reset. Pointer updated by IDMAC during                 RO         0x0
                                                 operation. This register points to the current Data
                                                 Buffer Address being accessed by the IDMAC.


      cardthrctl
                  See Field descriptions


                       Module Instance                       Base Address                            Register Address
            sdmmc                                     0xFF704000                        0xFF704100


                  Offset: 0x100



Altera Corporation                                                                                                 SD/MMC Controller

                                                                                                                     Send Feedback
<!-- p.15-141 (pdf 1115) -->
cv_5v4
2020.02.28                                                                                              back_end_power_r         15-141

                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                    Bit Fields

             31        30       29      28   27   26       25       24      23     22      21    20      19     18         17      16

                     Reserved                                                    cardrdthreshold
                                                                                        RW 0x0

             15        14       13      12   11   10       9        8        7     6        5    4        3     2          1       0

                                                               Reserved                                                         cardrdth
                                                                                                                                   ren
                                                                                                                                RW 0x0



             cardthrctl Fields

             Bit                     Name                                    Description                             Access     Reset
         27:16       cardrdthreshold              Card Read Threshold size                                            RW          0x0

             0       cardrdthren                  Host Controller initiates Read Transfer only if                     RW          0x0
                                                  CardRdThreshold amount of space is available in
                                                  receive FIFO.

                                                   Value                         Description
                                                  0x1           Card Read Threshold is enabled
                                                  0x0           Card Read Threshold is disabled



      back_end_power_r
                   See Field Description


                        Module Instance                          Base Address                           Register Address
             sdmmc                                      0xFF704000                         0xFF704104


                   Offset: 0x104
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.




 SD/MMC Controller                                                                                                     Altera Corporation

         Send Feedback
<!-- p.15-142 (pdf 1116) -->
                                                                                                                                    cv_5v4
   15-142         data                                                                                                           2020.02.28

                                                                 Bit Fields

            31           30    29      28   27   26      25     24       23        22      21    20      19     18         17     16

                                                                Reserved

            15           14    13      12   11   10      9       8           7      6       5    4        3     2          1      0

                                                              back_end_power
                                                                  RW 0x0



            back_end_power_r Fields

            Bit                     Name                                     Description                             Access     Reset
         15:0        back_end_power              Back end power operation.                                            RW         0x0

                                                 Value                           Description
                                                 0x1     Back-end Power supplied to card only 1 card
                                                 0x0     Off Reset



      data
                  Provides read/write access to data FIFO. Addresses 0x200 and above are mapped to the data FIFO. More
                  than one address is mapped to data FIFO so that FIFO can be accessed using bursts.


                         Module Instance                      Base Address                              Register Address
            sdmmc                                      0xFF704000                          0xFF704200


                  Offset: 0x200
                  Access: RW

                                                                 Bit Fields

            31           30    29      28   27   26      25     24       23        22      21    20      19     18         17     16

                                                                     value
                                                                  RW 0x0

            15           14    13      12   11   10      9       8           7      6       5    4        3     2          1      0

                                                                     value
                                                                  RW 0x0




Altera Corporation                                                                                                    SD/MMC Controller

                                                                                                                        Send Feedback
<!-- p.15-143 (pdf 1117) -->
cv_5v4
2020.02.28                                                                     data     15-143

             data Fields

             Bit           Name                        Description           Access    Reset
         31:0      value          Provides read/write access to data FIFO.    RW        0x0




 SD/MMC Controller                                                             Altera Corporation

         Send Feedback
