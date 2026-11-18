<!-- source: cv_5v4.pdf | pdf pages 851-974 | printed pages 14-1 to 14-124 | revision 5v4 (2020.02.28, Quartus Prime 20.1) -->
<!-- cite as: chapter file + printed page, never the PDF page -->

# 14. NAND Flash Controller

<!-- no printed page (pdf 851) -->
        2020.02.28
                                                                                                       NAND Flash Controller
                                                                                                                                                                         14
       cv_5v4                       Subscribe                 Send Feedback


                The hard processor system (HPS) provides a NAND flash controller to interface with external NAND flash
                memory in Intel system-on-a-chip (SoC) systems. You can use external flash memory to store software, or
                as extra storage capacity for large applications or user data. The HPS NAND flash controller is based on
                the CadenceDesign IP* NAND Flash Memory Controller.


    NAND Flash Controller Features
                The NAND flash controller provides the following functionality and features:
                • Supports one x8 NAND flash device
                • Supports Open NAND Flash Interface (ONFI) 1.0
                • Supports NAND flash memories from Hynix, Samsung, Toshiba, Micron, STMicroelectronics, and
                  Spansion
                  Note: The Spansion S34ML08G2 NAND flash memory is verified to work properly with the HPS.
                • Supports error correction codes (ECCs) providing single-bit error correction and double-bit error
                  detection, with:
                     • Sector size programmable 512 byte (4-, 8-, or 16-bit correction) or 1024 byte (24-bit correction)
                     • Three NAND FIFOs - ECC Buffer, write FIFO and read FIFO
                •    Supports pipeline read-ahead and write commands for enhanced read and write throughput
                •    Supports devices with 32, 64, 128, 256, 384, or 512 pages per block
                •    Supports multiplane devices
                •    Supports page sizes of 512 bytes, 2 kilobytes (KB), 4 KB, or 8 KB
                •    Supports single layer cell (SLC) and multiple layer cell (MLC) devices with programmable correction
                     capabilities
                •    Provides internal direct memory access (DMA)
                •    Provides programmable access timing
                Related Information
                Supported Flash Devices for Cyclone V and Arria V SoC
                For more information, refer to the supported NAND flash devices section on this page.




     Intel Corporation. All rights reserved. Intel, the Intel logo, Altera, Arria, Cyclone, Enpirion, MAX, Nios, Quartus and Stratix words and logos are trademarks of
     Intel Corporation or its subsidiaries in the U.S. and/or other countries. Intel warrants performance of its FPGA and semiconductor products to current                 ISO
     specifications in accordance with Intel's standard warranty, but reserves the right to make changes to any products and services at any time without notice.        9001:2015
     Intel assumes no responsibility or liability arising out of the application or use of any information, product, or service described herein except as expressly     Registered
     agreed to in writing by Intel. Intel customers are advised to obtain the latest version of device specifications before relying on any published information
     and before placing orders for products or services.
     *Other names and brands may be claimed as the property of others.

www.altera.com
101 Innovation Drive, San Jose, CA 95134
<!-- p.14-2 (pdf 852) -->
                                                                                                                                                                                      cv_5v4
    14-2       NAND Flash Controller Block Diagram and System Integration                                                                                                          2020.02.28



      NAND Flash Controller Block Diagram and System Integration
      Figure 14-1: NAND Flash Controller Block Diagram
               The following figure shows integration of the NAND flash controller in the HPS.

                                   NAND Flash Controller
                                                                          Controller Core
                                                                                                                             Map 00
                          DMA Master




                                                                                               Command Request
                           Interface



                                                                                                                             Map 01



                                                                              DMA Data
                                                                                                                                              Sequencer/Status              NAND Device
                                                                                                                             Map 10
                                                                                                                                                  Module                    Interface to
                                             Asynchronous FIFO Buffers




                                                                                                                             Map 11                                         Pin Multiplexer
                          Command & Data
                           Slave Interface




                L3
           Interconnect                                                                                                  Map Block
                                                                                   ECC Logic
                                                                                  and Buffer                                                                          MPU
                                                                                                                                                                             Generic
                                                                                                                                                      Interrupt
                                                                                                                 Registers                                                  Interrupt
                          Register Slave




                                                                                                                                                       Module
                                                                                                                                                                            Controller
                            Interface




                                                                                                                 Bootstrap            Write       Read
                                                                                                                 Interface            FIFO        FIFO
                                                                  ECC Status and
                                                                  Control Signals
                                                                                          System
                                                                                          Manager



               Features of the flash controller:
               • Receives commands and data from the host through memory-mapped control and data registers
                 connected to the command and data slave interface
               • The host accesses the flash controller’s control and status registers (CSRs) through the register slave
                 interface.
               • Handles all command sequencing and flash device interactions
               • Generates interrupts to the HPS Cortex-A9 MPCore
               • The DMA master interface provides accesses to and from the flash controller through the controller's
                 built-in DMA.


      NAND Flash Controller Signal Descriptions
               The HPS I/O pins support a single x8 device. The following table lists the signals:




Altera Corporation                                                                                                                                                NAND Flash Controller

                                                                                                                                                                      Send Feedback
<!-- p.14-3 (pdf 853) -->
cv_5v4
2020.02.28                                                       Functional Description of the NAND Flash Controller       14-3

      Table 14-1: NAND Flash Interface Signals

                    Signal                     Width                 I/O                           Description

                         ad                       8                in/out        Command, address and data for the
                                                                                 flash device

                     ale                          1                  out         Address latch enable

                    ce_n                          1                  out         Output Active-low chip enable

                     cle                          1                  out         Command latch enable

                    re_n                          1                  out         Active-low read enable signal

                         rb                       1                  in          Ready/busy signal

                    we_n                          1                  out         Active-low write enable signal

                    wp_n                          1                  out         Active-low write protect signal



      Functional Description of the NAND Flash Controller
              This section describes the functionality of the NAND flash controller.

      Discovery and Initialization
              The NAND flash controller performs a specific initialization sequence after the HPS receives power and
              the flash device is stable. During initialization, the flash controller queries the flash device and configures
              itself according to one of the following flash device types:
              • ONFI 1.0-compliant devices
              • Legacy (non-ONFI) NAND devices
              The NAND flash controller identifies ONFI-compliant connected devices using ONFI discovery protocol,
              by sending the Read ID command. For devices that do not recognize this command (especially for
              512-byte page size devices), software must write to the system manager to assert the
              bootstrap_512B_device signal to identify the device type before releasing the NAND controller from
              reset.
              To support booting and initialization, the rdy_busy_in pin must be connected.
              The NAND flash controller performs the following initialization steps:
              1. If the system manager is asserting bootstrap_inhibit_init, the flash controller goes directly to step
                 7.
              2. When the device is ready, the flash controller sends the "Read ID" command to read the ONFI
                 signature from the memory device, to determine whether an ONFI or a legacy device is connected.
              3. If the data returned by the memory device has an ONFI signature, the flash controller then reads the
                 device parameter page. The flash controller stores the relevant device feature information in internal


 NAND Flash Controller                                                                                           Altera Corporation

         Send Feedback
<!-- p.14-4 (pdf 854) -->
                                                                                                                          cv_5v4
    14-4         Bootstrap Interface                                                                                   2020.02.28

                    memory control registers, enabling it to correctly program other registers in the flash device, and goes
                    to step 5.
                 4. If the data does not have a valid ONFI signature, the flash controller assumes that it is a legacy
                    (non-ONFI) device. The flash controller then performs the following steps:
                    a. Sends the reset command to the device
                    b. Reads the device signature information
                    c. Stores the relevant values into internal memory controller registers
                 5. The flash controller resets the memory device. At the same time, it verifies the width of the memory
                    interface. The HPS supports one 8-bit NAND flash device. As a result, the flash controller always
                    detects an 8-bit memory interface.
                 6. The flash controller sends the Page Load command to block 0, page 0 of the device, configuring direct
                    read access, so the processor can boot from that page. The processor can start reading from the first
                    page of the flash memory, which is the expected location of the pre-loader software.
                    Note: The system manager can bypass this step by asserting bootstrap_inhibit_b0p0_load before
                           reset is de-asserted.
                 7. The flash controller sends the reset command to the flash.
                 8. The flash controller clears the rst_comp bit in the intr_status0 register in the status group to
                    indicate to software that the flash reset is complete.

      Bootstrap Interface
                 The NAND flash controller provides a bootstrap interface that allows software to override the default
                 behavior of the flash controller. The bootstrap interface contains four bits, which when set appropriately,
                 allows the flash controller to skip the initialization phase and begin loading from flash memory
                 immediately after reset. These bits are driven by software through the system manager. They are sampled
                 by the NAND flash controller when the controller is released from reset.

                 Related Information
                 System Manager on page 6-1
                 For more information about the bootstrap interface control bits.

      Bootstrap Setting Bits
                 The following table lists the relevant bootstrap setting bits, found in the system manager’s bootstrap
                 register, in the NAND flash controller register group. As an example, this table also lists recommended
                 bootstrap settings for a 512-byte page device.

      Table 14-2: Bootstrap Setting Bits
                             Bit                                        Example Value for 512-Byte Page
              noinit                                                                   1(31)
              page512                                                                   1
              noloadb0p0                                                                1



       (31)
              When this register is set, the NAND flash controller expects the host to program the related device parameter
              registers. For more information, refer to "Configuration by Host".


Altera Corporation                                                                                        NAND Flash Controller

                                                                                                              Send Feedback
<!-- p.14-5 (pdf 855) -->
cv_5v4
2020.02.28                                                                                       Configuration by Host       14-5

                              Bit                                          Example Value for 512-Byte Page
               tworowaddr                               • 1—flash device supports two-cycle addressing
                                                        • 0—flash device support three-cycle addressing


                  Related Information
                  Configuration by Host on page 14-5

      Configuration by Host
                  If the system manager sets bootstrap_inhibit_init to 1, the NAND flash controller does not perform
                  the process described in "Discovery and Initialization". In this case, the host processor must configure the
                  flash controller.
                  When performance is not a concern in the design, the timing registers can be left unprogrammed.

                  Related Information
                  • Bootstrap Setting Bits on page 14-4
                    For recommended configuration-by-host settings to enable the basic read, write, and erase operations
                    for a single-plane, 512 bytes/page device.
                  • Discovery and Initialization on page 14-3

      Recommended Bootstrap Settings for 512-Byte Page Device

      Table 14-3: Recommended Bootstrap Settings for an 8-bit, 512-Byte Page Device
                              Register(32)                                                    Value
               devices_connected                                1

               device_width                                     0 indicating an 8-bit NAND flash device

               number_of_planes                                 1 indicating a single-plane device

               device_main_area_size                            The value of this register must reflect the flash device’s
                                                                page main area size.

               device_spare_area_size                           The value of this register must reflect the flash device’s
                                                                page spare area size.

               pages_per_block                                  The value of this register must reflect number of pages per
                                                                block in the flash device.


      NAND Page Main and Spare Areas
                  Each NAND page has a main area and a spare area. The main area is intended for data storage. The spare
                  area is intended for ECC and maintenance data, such as wear leveling information. Each block consists of
                  a group of pages.

        (32)
               All registers are in the config group.

 NAND Flash Controller                                                                                            Altera Corporation

          Send Feedback
<!-- p.14-6 (pdf 856) -->
                                                                                                                        cv_5v4
    14-6       Local Memory Buffer                                                                                   2020.02.28

               The sizes of the main and spare areas, and the number of blocks in a page, depend on the specific NAND
               device connected to the NAND flash controller. Therefore, the device-dependent registers,
               device_main_area_size, device_spare_area_size, and pages_per_block, must be programmed to
               match the characteristics of the device.
               If your software does not perform the discovery and initialization sequence, the software must include an
               alternative method to determine the correct value of the device-dependent registers. The HPS boot ROM
               code enables discovery and initialization by default (that is, bootstrap_inhibit_init = 0).

      Local Memory Buffer
               The NAND flash controller has three local SRAM memory buffers. Of the three, only the read and write
               clocks are asynchronous.
               • ECC buffer—Operates at the core clock, it enables the simultaneous process between sending out the
                 data to the host and receiving data from the device to achieve a line rate operation.
               • Write FIFO—The write port operates at aclk and the read port operates at clk. The buffer must be
                 large enough to pre-allocate all the read data associated with the number of the outstanding read
                 requests that it could issue to the hosts. Up to 8 outstanding read requests are supported, with a
                 maximum burst size of 64 bytes. Therefore, the write FIFO buffer is a 128 × 32-bit memory (512 total
                 bytes).
               • Read FIFO—The read port operates at aclk and the write port operates at clk. Regardless of the
                 number of outstanding read requests that it could receive from the host, it only requires a buffer size
                 that is just enough to sustain the streaming from the device memory to the system bus. Therefore, the
                 read FIFO buffer is a 32 × 32-bit memory (128 total bytes). Since the size of the read FIFO is relatively
                 small for SRAM implementation, it can be implemented using flops.

      Clocks
               To minimize the number of clocks, Clock Manager outputs software managed enables to the USB, SPI
               Masters, QSPI and NAND peripherals. The software enable for NAND is nand_clk_en and is set to
               ENABLE by default. Also, in Boot Mode, nand_clk_en is active to ensure that all clocks are active if RAM
               is cleared for security.

      Table 14-4: Clock Inputs to NAND Flash Controller
                          Clock Signal                                               Description
           nand_x_clk                                     Clock for master and slave interfaces and the ECC sector
                                                          buffer.

           nand_clk                                       Clock for the NAND flash controller.


               The frequency of nand_x_clk is four times the frequency of nand_clk.

      Clock Generation
               The clock manager sends the top level clock from the HPS.
               The clock manager sends the 200 MHz clock, l4_mp_clk, to the NAND Flash Controller. This clock
               becomes the NAND reference clock called nand_mp_clk. The nand_mp_clk is divided by four and is used
               for input and output. Since the NAND places a 200 MHz limit on the clock, each of these four generated
               clocks are 50 MHz and called nand_clk.


Altera Corporation                                                                                     NAND Flash Controller

                                                                                                            Send Feedback
<!-- p.14-7 (pdf 857) -->
cv_5v4
2020.02.28                                                                                       Clock Enable      14-7

      Clock Enable
              The nand_mp_clk and nand_clk clocks have enables.

      Clock Switching
              When you use clock switching, you must follow the following requirements:
              • Ensure that there is no activity.
              • Software must disable this module during the frequency switch and re-enable it after the frequency has
                changed.
              • When clock switching is complete, the software must reconfigure the NAND initialization registers
                according to the new frequency before triggering any new transactions onto the flash interface.

      Resets
              The NAND flash controller has one reset signal, nand_flash_rst_n. The reset manager drives this signal
              to the NAND flash controller on a cold or warm reset.
              Related Information
              Reset Manager on page 4-1

      Taking the NAND Flash Controller Out of Reset
              When a cold or warm reset is issued in the HPS, the reset manager resets this module and holds it in reset
              until software releases it.
              After the Cortex-A9 MPCore CPU boots, it can deassert the reset signal by clearing the appropriate bits in
              the reset manager's corresponding reset register. For details about reset registers, refer to "Module Reset
              Signals".
              Related Information
              • Module Reset Signals on page 4-5
              • Modules Requiring Software Deassert on page 4-9

      Indexed Addressing
              The NAND flash controller uses indexed addressing to reduce the address span consumed by the flash
              controller.
              Indirect addressing is implemented by two registers, accessed through the nanddata region, as described
              in the "Register Map for Indexed Addressing" section.

      Register Map for Indexed Addressing
              Indexed addressing uses registers in the nanddata region of the HPS memory map. The nanddata region
              consists of a control register and a variable-size register that allows direct access to flash memory, as
              detailed in the following table.




 NAND Flash Controller                                                                                   Altera Corporation

         Send Feedback
<!-- p.14-8 (pdf 858) -->
                                                                                                                            cv_5v4
    14-8       Indexed Addressing Host Usage                                                                             2020.02.28

      Table 14-5: Register Map for Indexed Addressing
              Register Name           Offset Address                                     Usage
           Control                   0x0                 Identifies the page of flash memory to be read or written.
                                                         Software writes the 32-bit control information consisting of
                                                         map command type, block, and page address. The upper four
                                                         bits must be set to 0. For specific usage of the Control register,
                                                         refer to "Command Mapping".

           Data                      0x10                The Data register is a page-size window into the NAND flash.
                                                         By reading from or writing to locations starting at this offset,
                                                         the software reads directly from or writes directly to the page
                                                         and block of NAND flash memory specified by the Control
                                                         register. The Data register is always addressed on 32-bit word
                                                         boundaries, although the physical flash device has an 8-bit-
                                                         wide data path.


               Related Information
               • Command Mapping on page 14-8
               • HPS Peripheral Region Address Map on page 2-17

      Indexed Addressing Host Usage
               The host uses indexed addressing as follows:
               1. Program the 32-bit index-address field into the Control register in the nanddata region. This action
                  provides the flash address parameters to the NAND flash controller.
               2. Perform a 32-bit read or write in the Data register.
               3. Perform additional 32-bit reads and writes if they are in the same page and block in flash memory.
               It is unnecessary to write to the control register for every data transfer if a group of data transfers targets
               the same page and block address. For example, you can write the control register at the beginning of a
               page with the block and page address, and then read or write the entire page by directing consecutive
               transactions to the Data register.

      Command Mapping
               The NAND flash controller supports several flash controller-specific MAP commands, providing an
               abstraction level for programming a NAND flash device. By using the MAP commands, you can avoid
               directly programming device-specific commands. Using this abstraction layer provides enhanced
               performance. Commands take multiple cycles to send off-chip. The MAP commands let you initiate
               commands and let the flash controller sequence them off-chip to the NAND device.
               The NAND flash controller supports the following flash controller-specific MAP commands:
               •     MAP00 commands—boot-read or buffer read/write during read-modify-write operations
               •     MAP01 commands—memory arrays read/write
               •     MAP10 commands—NAND flash controller commands
               •     MAP11 commands—low-level direct access



Altera Corporation                                                                                         NAND Flash Controller

                                                                                                                Send Feedback
<!-- p.14-9 (pdf 859) -->
cv_5v4
2020.02.28                                                                                    MAP00 Commands         14-9

      MAP00 Commands
                   MAP00 commands access a page buffer in the NAND flash device. Addressing always begins at 0x0 and
                   extends to the page size specified by the device_main_area_size and device_spare_area_size
                   registers in the config group. You can use this command to perform a boot read. Use MAP00 commands
                   in read-modify-write (RMW) operations to read or write any word in the buffer. MAP00 commands allow
                   a direct data path to the page buffer in the device.
                   The host can access the page buffer directly using the MAP00 commands only if there are no other MAP01
                   or MAP10 commands active on the NAND flash controller.

             MAP00 Command Format

      Table 14-6: MAP00 Command Format with Address Mapping
                   The following table shows the format of a MAP00 command. This command is written to the Command
                   register in the nanddata region.
                   Address Bits                     Name                                  Description

             31:28                     (reserved)                    Set to 0

             27:26                     CMD_MAP                       Set to 0

             25:13                     (reserved)                    Set to 0

             12:2                      BUFF_ADDR                     Data width-aligned buffer address on the memory
                                                                     device. Maximum page access is 8 KB.

             1:0                       (reserved)                    Set to 0


             MAP00 Usage Limitations
               The usage of these commands under normal operations is limited to the following situations:
                   • They can be used to perform an Execute-in-Place (XIP) boot from the device; reading directly from the
                     page buffer while booting directly from the device.
                   • MAP00 commands can be used to perform RMW operations where MAP00 writes are used to modify
                     a read page in the device page buffer. Because the NAND flash controller does not perform ECC
                     correction during such an operation, Intel does not recommend this method in an MLC device.
                   • In association with MAP11 commands, MAP00 commands provide a way for the host to directly
                     access the device bypassing the hardware abstractions provided by NAND flash controller with MAP01
                     and MAP10 commands. This method is also used for debugging, or for issuing an operation that the
                     flash controller might not support with MAP01 or MAP10 commands.
                   Restrictions:
                   • MAP00 commands cannot be used with MAP01 commands to read part of a page. Accesses using
                     MAP01 commands must perform a complete page transfer.
                   • No ECC is performed during a MAP00 data access.
                   • DMA must be disabled (the flag bit of the dma_enable register in the dma group must be set to 0)
                     while performing MAP00 operations.



 NAND Flash Controller                                                                                     Altera Corporation

         Send Feedback
<!-- p.14-10 (pdf 860) -->
                                                                                                                       cv_5v4
    14-10       MAP01 Commands                                                                                      2020.02.28

      MAP01 Commands
               MAP01 commands transfer complete pages between the host memory and a specific page of the NAND
               flash device. Because the MAP01 commands support only page addresses, the entire page must be read or
               written at once. The actual number of commands required depends on the size of the data transfer. The
               Command register points to the first page and block in the transfer. You do not change the Command
               register when you initiate subsequent transactions in the transfer, but only when the entire page is
               transferred.
               When the NAND flash controller receives a read command, it issues a load operation on the device, waits
               for the load to complete, and then returns read data. Read data must be read from the start of the page to
               the end of the page.
               Write data must be written from the start of the page to the end of the page. When the NAND flash
               controller receives confirmation of the transfer, it issues commands to program the data into the device.
               The flash controller ignores the byte enables for read and write commands and transfers the entire data
               width.

            MAP01 Command Format

      Table 14-7: MAP01 Command Format with Address Mapping
               The following table shows the format of a MAP01 command. This command is written to the Command
               register in the nanddata region.
                Address Bits                         Name                                Description

            31:28                       (reserved)                 Set to 0

            27:26                       CMD_MAP                    Set to 1

            25:24                       (reserved)                 Set to 0

            23:<M>                      BLK_ADDR                   Block address in the device

            (<M>-1):0                   PAGE_ADDR                  Page address in the device

            Note: <M> depends on the number of pages per block in the device. <M> = ceil(log2(<device pages
                  per block>)). Therefore, use the following values:
                     •   32 pages per block: <M>=5
                     •   64 pages per block: <M>=6
                     •   128 pages per block: <M>=7
                     •   256 pages per block: <M>=8
                     •   384 pages per block: <M>=9
                     •   512 pages per block: <M>=9


            MAP01 Usage Limitations
              Use the MAP01 command as follows:




Altera Corporation                                                                                     NAND Flash Controller

                                                                                                           Send Feedback
<!-- p.14-11 (pdf 861) -->
cv_5v4
2020.02.28                                                                                    MAP10 Commands        14-11

                • A complete page must be read or written using a MAP01 command. During such transfers, every
                  transaction from the host must have the same block and page address. The NAND flash controller
                  internally keeps track of how much data it reads or writes.
                • MAP00 commands cannot be used in between using MAP01 commands for reading or writing a page.
                • DMA must be disabled (the flag bit of the dma_enable register in the dma group must be set to 0)
                  while the host is performing MAP01 operations directly. If the host issues MAP01 commands to the
                  NAND flash controller while DMA is enabled, the flash controller discards the request and generates
                  an unsup_cmd interrupt.

      MAP10 Commands
                MAP10 commands provide an interface to the control plane of the NAND flash controller. MAP10
                commands control special functions of the flash device, such as erase, lock, unlock, copy back, and page
                spare area access. Data passed in this command pathway targets the NAND flash controller rather than
                the flash device. Unlike other command types, the data (input or output) related to these transactions does
                not affect the contents of the flash device. Rather, this data specifies and performs the exact commands of
                the flash controller. Only the lower 16 bits of the Data register contain the relevant information.

             MAP10 Command Format

      Table 14-8: MAP10 Command Format with Address Mapping
                The following table shows the format of a MAP10 command. This command is written to the Command
                register in the nanddata region.
                 Address Bits                        Name                                Description

             31:28                      (reserved)                  Set to 0

             27:26                      CMD_MAP                     Set to 2

             25:24                      (reserved)                  Set to 0

             23:<M>                     BLK_ADDR                    Block address in the device

             (<M>-1):0                  PAGE_ADDR                   Page address in the device

             Note: <M> depends on the number of pages per block in the device, as follows:
                     •   32 pages per block: <M>=5
                     •   64 pages per block: <M>=6
                     •   128 pages per block: <M>=7
                     •   256 pages per block: <M>=8
                     •   384 pages per block: <M>=9
                     •   512 pages per block: <M>=9




 NAND Flash Controller                                                                                     Altera Corporation

         Send Feedback
<!-- p.14-12 (pdf 862) -->
                                                                                                                  cv_5v4
    14-12      MAP10 Operations                                                                                2020.02.28

            MAP10 Operations

      Table 14-9: MAP10 Operations

                     Command                                                  Function

                       0x01                Sets block address for erase and initiates operation

                       0x10                Sets unlock start address

                       0x11                Sets unlock end address and initiates unlock

                       0x21                Initiates a lock of all blocks

                       0x31                Initiates a lock-tight of all blocks

                       0x41                Sets up for spare area access

                       0x42                Sets up for default area access

                       0x43                Sets up for main+spare area access

                       0x60                Loads page to the buffer for a RMW operation

                       0x61                Sets the destination address for the page buffer in RMW operation

                       0x62                Writes the page buffer for a RMW operation

                      0x1000               Sets copy source address

                     0x11<PP>              Sets copy destination address and initiates a copy of <PP> pages

                     0x20<PP>              Sets up a pipeline read-ahead of <PP> pages

                     0x21<PP>              Sets up a pipeline write of <PP> pages


            MAP10 Usage Limitations
              Use the MAP10 commands as follows:




Altera Corporation                                                                                NAND Flash Controller

                                                                                                      Send Feedback
<!-- p.14-13 (pdf 863) -->
cv_5v4
2020.02.28                                                                                    MAP11 Commands        14-13

                • MAP10 commands should be used to issue commands to the controller, such as erase, copy-back, lock,
                  or unlock.
                • MAP10 pipeline commands should also be used to read or write consecutive multiple pages from the
                  flash device within a device block boundary. The host must first issue a MAP10 pipeline read or write
                  command and then issue MAP01 commands to do the actual data transfers. The MAP10 pipeline read
                  or write command instructs the NAND flash controller to use high-performance commands such as
                  cache or multiplane because the flash controller has knowledge of multiple consecutive pages to be
                  read. The pages must not cross a block boundary. If a block boundary is crossed, the flash controller
                  generates an unsupported command (unsup_cmd) interrupt and drops the command.
                • Up to four pipeline read or write commands, at the same time, can be issued to the NAND flash
                  controller.
                • While the NAND flash controller is performing MAP10 pipeline read or write commands, DMA must
                  be disabled (the flag bit of the dma_enable register in the dma group must be set to 0). DMA must be
                  disabled because the host is directly transferring data from and to the flash device through the flash
                  controller.

      MAP11 Commands
                MAP11 commands provide direct access to the NAND flash controller’s address and control cycles,
                allowing software to issue the commands directly to the flash device using the Command and Data
                registers. The MAP11 command is useful if the flash device supports a device-specific command not
                included with standard flash commands. It can also be useful for low-level debugging.
                MAP11 commands provide a direct control path to the flash device. These commands execute command,
                address, and data read and write cycles directly on the NAND device interface. The host can issue only
                single-beat accesses to the nanddata region while using MAP11 commands. The following are the usage
                requirements:
                • Command, address, and write data values are placed in the Data register.
                • Command and address cycles to the device must be a write transaction on the host bus.
                • For data cycles, the type of transaction on the host bus (read/write) determines the data cycle type on
                  the device interface.
                • On a read, the returned data also appears in the Data register.
                • The Control register encodes the control operation type.

             MAP11 Control Format

      Table 14-10: MAP11 Control Format with Address Mapping
                The following table shows the format of a MAP11 command. This command is written to the Command
                register in the nanddata region.
                     Address Bits                    Name                                  Description

             31:28                      (reserved)                     Set to 0

             27:26                      CMD_MAP                        Set to 3

             25:2                       (reserved)                     Set to 0




 NAND Flash Controller                                                                                     Altera Corporation

         Send Feedback
<!-- p.14-14 (pdf 864) -->
                                                                                                                           cv_5v4
    14-14         MAP11 Usage Limitations                                                                               2020.02.28

                   Address Bits                      Name                                   Description

            1:0                             TYPE                       Sets the control type as follows:
                                                                       • 0 = Command cycle
                                                                       • 1 = Address cycle
                                                                       • 2 = Data Read/Write Cycle


            MAP11 Usage Limitations
              Use the MAP11 commands as follows:
                  • Use MAP11 commands only in special cases, for debugging or sending device-specific commands that
                    are not supported by the NAND flash controller.
                  • DMA must be disabled before you use MAP11 operations.
                  • The host can use only single beat access transfers when using MAP11 commands.
                  Note: MAP11 commands provide direct, unstructured access to the NAND flash device. Incorrect use can
                        lead to unpredictable behavior.

      Data DMA
                  The DMA transfers data with minimal host involvement. Software initiates data DMA with the MAP10
                  command.
                  The flag bit of the dma_enable register in the dma group enables data DMA functionality. Only enable or
                  disable this functionality when there are no active transactions pending in the NAND flash controller.
                  When the DMA is enabled, the flash controller initiates one DMA transfer per MAP10 command over the
                  DMA master interface. When the DMA is disabled, all operations with the flash controller occur through
                  the memory-mapped nanddata region.
                  The NAND flash controller supports up to four outstanding DMA commands, and ignores additional
                  DMA commands. If software issues more than four outstanding DMA commands, the flash controller
                  issues the unsup_cmd interrupt. On receipt of a DMA command, the flash controller performs command
                  sequencing to transfer the number of pages requested in the DMA command. The DMA master reads or
                  writes page data from the system memory in programmed burst-length chunks. After the DMA command
                  completes, the flash controller issues an interrupt, and starts working on the next queued DMA command.
                  Pipelining allows the NAND flash controller to optimize its performance while executing back-to-back
                  commands of the same type.
                  With certain restrictions, non-DMA MAP10 commands can be issued to the NAND flash controller while
                  the flash controller is servicing DMA transactions. MAP00, MAP01, and MAP11 commands cannot be
                  issued while DMA mode is enabled because the flash controller is operating in an extremely
                  tightly-coupled, high-performance data transfer mode. On receipt of erroneous commands (MAP00,
                  MAP01 or MAP11), the flash controller issues an unsup_cmd interrupt to inform the host about the
                  violating command.




Altera Corporation                                                                                         NAND Flash Controller

                                                                                                               Send Feedback
<!-- p.14-15 (pdf 865) -->
cv_5v4
2020.02.28                                                                   Multi-Transaction DMA Command       14-15

              Consider the following points when using the DMA:
              • A data DMA command is a type of MAP10 command. This command is interpreted by the data DMA
                engine and not by the flash controller core.
              • No MAP01, MAP00, or MAP11 commands are allowed when DMA is enabled.
              • Before the flash controller can accept data DMA commands, DMA must be enabled by setting the flag
                bit of the dma_enable register in the dma group.
              • When DMA is enabled and the DMA engine initiates data transfers, ECC can be enabled for as-needed
                data correction concurrent with the data transfer.
              • MAP10 commands are used along with data movements similar to MAP01 commands.
              • With the exception of data DMA commands and MAP10 pipeline read and write commands, all other
                MAP10 commands such as erase, lock, unlock, and copy-back are forwarded to the flash controller.
              • At any time, up to four outstanding data DMA commands can be handled by flash controller. During
                multi-page operations, the DMA transfer must not cross a flash block boundary. If it does, the flash
                controller generates an unsupported command (unsup_cmd) interrupt and drops the command.
              • Data DMA commands are typically multi-page read and write commands with an associated pointer in
                host memory. The multi-page data is transferred to or from the host memory starting from the host
                memory pointer.
              • Data DMA uses the flash_burst_length register in the dma group to determine the burst length value
                to drive on the interconnect. The data DMA hardware does not account for the interconnect’s
                boundary crossing restrictions. The host must initialize the starting host address so that the DMA
                master burst transaction does not cross a 4 KB boundary.
              There are two methods for initiating a DMA transaction: the multitransaction DMA command, and the
              burst DMA command.

      Multi-Transaction DMA Command
              The NAND flash controller processes multitransaction DMA commands only if it receives all four
              command-data pairs in order. The flash controller responds to out-of-order commands with an
              unsup_cmd interrupt. The flash controller also responds with an unsup_cmd interrupt if sequenced
              commands are interleaved with other flash controller MAP commands.
              To initiate DMA with a multitransaction DMA command, you send four command-data pairs to the
              NAND flash controller through the Control and Data registers in the nanddata region, as shown in
              "Command-Data Pair Formats".

              Related Information
              Command-Data Pair Formats on page 14-16




 NAND Flash Controller                                                                                 Altera Corporation

         Send Feedback
<!-- p.14-16 (pdf 866) -->
                                                                                                                                    cv_5v4
    14-16         Command-Data Pair Formats                                                                                      2020.02.28

              Command-Data Pair Formats

      Table 14-11: Command-Data Pair 1
                             31:28    27:26    25:24                       23:<M>                                   (<M> – 1):0
       Command           0x0         0x2       0x0       Block address                                       Page address
              Note: <M> = ceil(log2(<device pages per block>)). Therefore, use the following values:
              •   32 pages per block: <M>=5
              •   64 pages per block: <M>=6
              •   128 pages per block: <M>=7
              •   256 pages per block: <M>=8
              •   384 pages per block: <M>=9
              •   512 pages per block: <M>=9

                                              31:16                        15:12            11:8                     7:0
              Data       0x0                                             0x2              0x0 =         <PP>= Number of pages
                                                                                          Read
                                                                                          0x1 =
                                                                                          Write


      Table 14-12: Command-Data Pair 2
                             31:28    27:26    25:24                           23:8                                        7:0
       Command           0x0         0x2       0x0       Memory address high                                 0x0
                                                 31:16                                15:12          11:8                  7:0
              Data       0x0                                                        0x2           0x2        0x0


      Table 14-13: Command-Data Pair 3
                             31:28    27:26    25:24                           23:8                                        7:0
       Command           0x0         0x2       0x0       Memory address low(34)                              0x0
                                               31:16                                15:12          11:8                 7:0
              Data     0x0                                                     0x2            0x3           0x0


      Table 14-14: Command-Data Pair 4
                             31:28   27:26     25:24          23:17            16             15:8                         7:0
       Command           0x0         0x2      0x0      0x0                 IN Burst length(36)                0x0
                                                                           T(35)

       (33)
            <M> depends on the number of pages per block in the device. For more information about <M>, see the
            Note at the bottom of this table.
       (34)
            The buffer address in host memory, which must be aligned to 32 bits.


Altera Corporation                                                                                                NAND Flash Controller

                                                                                                                      Send Feedback
<!-- p.14-17 (pdf 867) -->
cv_5v4
2020.02.28                                                                 Using Multi-Transaction DMA Commands       14-17

                           31:28     27:26    25:24         23:17         16             15:8                   7:0
               Note: INT controls the value of the dma_cmd_comp bit of the intr_status0 register in the status group at
               the end of the DMA transfer. INT can take on one of the following values:
               • 0—Do not interrupt host. The dma_cmd_comp bit is set to 0.
               • 1—Interrupt host. The dma_cmd_comp bit is set to 1.

                                                31:16                            15:12          11:8           7:0
               Data       0x0                                                  0x2        0x4          0x0


                   Related Information
                   • Indexed Addressing on page 14-7
                   • Burst DMA Command on page 14-17

               Using Multi-Transaction DMA Commands
                   If you want the NAND flash controller DMA to perform cacheable accesses then you must configure the
                   cache bits by writing the l3master register in the nandgrp group in the system manager. The NAND flash
                   controller DMA must be idle before you use the system manager to change its cache capabilities.
                   You can issue non-DMA MAP10 commands while the NAND flash controller is in DMA mode. For
                   example, you might trigger a host-initiated page move between DMA commands, to achieve wear leveling.
                   However, do not interleave non-DMA MAP10 commands between the command-data pairs in a set of
                   multitransaction DMA commands. You must issue all four command-data pairs shown in the above tables
                   before sending a different command.
                   Note: Do not issue MAP00, MAP01 or MAP11 commands while DMA is enabled.
                   MAP10 commands in multitransaction format are written to the Data register at offset 0x10 in nanddata,
                   the same as MAP10 commands in increment four (INCR4) format (described in "Burst DMA
                   Command").
                   Related Information
                   • Indexed Addressing on page 14-7
                   • Burst DMA Command on page 14-17
                   • System Manager on page 6-1

      Burst DMA Command
                   You can initiate a DMA transfer by sending a command to the NAND flash controller as a burst transac‐
                   tion of four 16-bit accesses. This form of DMA command might be useful for initiating DMA transfers
                   from custom IP in the FPGA fabric. Most processor cores cannot use this form of DMA command,
                   because they cannot control the width of the burst.
                   When DMA is enabled, the NAND flash controller recognizes the MAP10 pipeline DMA command as an
                   INCR4 command, in the format shown in the following table. The address decoding for MAP10 pipeline
                   DMA command remains the same, as shown in "MAP10 Command Format".


        (35)
             INT specifies the host interrupt to be generated at the end of the complete DMA transfer. For more
             information about INT, see the Note at the bottom of this table.
        (36)
             Can be only 4, 16, 32, or 64 bytes. No other values are valid.

 NAND Flash Controller                                                                                       Altera Corporation

          Send Feedback
<!-- p.14-18 (pdf 868) -->
                                                                                                                           cv_5v4
    14-18         ECC                                                                                                   2020.02.28

                  MAP10 commands in INCR4 format are written to the Data register at offset 0x10 in nanddata, the same
                  as MAP10 commands in multitransaction format (described in the "Multi-Transaction DMA Command").

      Table 14-15: MAP10 Burst DMA (INCR4) Command Structure
                  The following table lists the MAP10 burst DMA command structure. The burst DMA command carries
                  the same information as the multi-transaction DMA command-data pairs, but in a very different format.
         Data Beat          15   14     13    12     11    10     9         8     7     6      5     4     3    2   1        0
              Beat 0       0x2                     0x0: read. 0x1: write.       <PP>=number of pages
              Beat 1(37)   Memory address high
              Beat 2(37)   Memory address low
              Beat 3       0x0                                         INT(38) Burst length
              Note: INT controls the value of the dma_cmd_comp bit of the intr_status0 register in the status group at
              the end of the DMA transfer. INT can take on one of the following values:
              0—Do not interrupt host. The dma_cmd_comp bit is set to 0.
              1—Interrupt host. The dma_cmd_compp bit is set to 1.


                  You can optionally send the 16-bit fields in the above table to the NAND flash controller as four separate
                  bursts of length 1 in sequential order. Intel recommends this method.
                  If you want the NAND flash controller DMA to perform cacheable accesses, you must configure the cache
                  bits by writing the l3master register in the nandgrp group in the system manager. The NAND flash
                  controller DMA must be idle before you use the system manager to modify its cache capabilities.
                  Related Information
                  • Multi-Transaction DMA Command on page 14-15
                  • MAP10 Command Format on page 14-11
                  • System Manager on page 6-1

      ECC
                  The NAND flash controller incorporates ECC logic to calculate and correct bit errors. The flash controller
                  uses a Bose-Chaudhuri-Hocquenghem (BCH) algorithm for detection of multiple errors in a page.
                  The NAND flash controller supports 512- and 1024-byte ECC sectors. The flash controller inserts ECC
                  check bits for every 512 or 1024 bytes of data, depending on the selected sector size. After 512 or 1024
                  bytes, the flash controller writes the ECC check bit information to the device page.
                  ECC information is striped in between 512 or 1024 bytes of data across the page. The NAND flash
                  controller reads ECC information in the same pattern and performs a calculation to check for the presence
                  of errors.



       (37)
               The buffer address in host memory, which must be aligned to 32 bits.
       (38)
               INT specifies the host interrupt to be generated at the end of the complete DMA transfer. For more
               information about INT, see the Note at the bottom of this table.


Altera Corporation                                                                                        NAND Flash Controller

                                                                                                               Send Feedback
<!-- p.14-19 (pdf 869) -->
cv_5v4
2020.02.28                                                              Correction Capability, Sector Size, and Check Bit Size         14-19

      Correction Capability, Sector Size, and Check Bit Size

      Table 14-16: Correction Capability, Sector Size, and Check Bit Size
                      Correction                          Sector Size in Bytes                               Check Bit Size in Bytes

                          4                                        512                                                  8

                          8                                        512                                                 14

                          16                                       512                                                 26

                          24                                       1024                                                42


      ECC Programming Modes
                The NAND flash controller provides the following ECC programming modes that software uses to format
                a page:
                • Main Area Transfer Mode
                • Spare Area Transfer Mode
                • Main+Spare Area Transfer Mode
                Related Information
                • Main Area Transfer Mode on page 14-19
                • Spare Area Transfer Mode on page 14-19
                • Main+Spare Area Transfer Mode on page 14-20

             Main Area Transfer Mode
                In main area transfer mode, when ECC is enabled, the NAND flash controller inserts ECC check bits in
                the data stream on writes and strips ECC check bits on reads. Software does not need to manage the ECC
                sectors when writing a page. ECC checking is performed by the flash controller, so software simply
                transfers the data.
                If ECC is turned off, the NAND flash controller does not read or write ECC check bits.
      Figure 14-2: Main Area Transfer Mode for ECC

                                               Sector 0      Sector 1          Sector 2           Sector 3



             Spare Area Transfer Mode
                The NAND flash controller does not introduce or interpret ECC check bits in spare area transfer mode,
                and acts as a pass-through for data transfer.
      Figure 14-3: Spare Area Transfer Mode for ECC


                                                      Sector 3          ECC3              Flags



 NAND Flash Controller                                                                                                      Altera Corporation

         Send Feedback
<!-- p.14-20 (pdf 870) -->
                                                                                                                                  cv_5v4
    14-20       Main+Spare Area Transfer Mode                                                                                  2020.02.28

            Main+Spare Area Transfer Mode
               In main+spare area transfer mode, the NAND flash controller expects software to format a page as shown
               in following figure. When ECC is enabled during a write operation, the flash controller-generated ECC
               check bits replace the ECC check bit data provided by software. During read operations, the flash
               controller forwards the ECC check bits from the device to the host. If ECC is disabled, page data received
               from the software is written to the device, and read data received from the device is forwarded to the host.
      Figure 14-4: Main+Spare Area Transfer Mode for ECC

                     Sector 0   ECC0        Sector 1     ECC1       Sector 2      ECC2       Sector 3      ECC3        Flags


      Preserving Bad Block Markers
                When flash device manufacturers test their devices at the time of manufacture, they mark any bad device
                blocks that are found. Each bad block is marked at specific, known offsets, typically at the base of the spare
                area. A bad block marker is any byte value other than 0xFF (the normal state of erased flash).
                Bad block markers can be overwritten by the last sector data in a page when ECC is enabled. This happens
                because the NAND flash controller also uses the main area of a page to store ECC information, which
                causes the last sector to spill over into the spare area. It is necessary for the system to preserve the bad
                block information prior to writing data, to ensure the correct identification of bad blocks in the flash
                device.
                You can configure the NAND flash controller to skip over a specified number of bytes when it writes the
                last sector in a page to the spare area. This option allows the flash controller to preserve bad block markers.
                To use this option, write the desired offset to the spare_area_skip_bytes register in the config group.
                For example, if the device page size is 2 KB, and the device manufacturer stores the bad block markers in
                the first two bytes in the spare area, set the spare_area_skip_bytes register to 2. When the flash
                controller writes the last sector of the page that overlaps with the spare area, it starts at offset 2 in the spare
                area, skipping the bad block marker at offset 0. A value of 0 (default) specifies that no bytes are skipped.
                The value of spare_area_skip_bytes must be an even number. For example, if the bad block marker is a
                single byte, set spare_area_skip_bytes to 2.
                In main area transfer mode, the NAND flash controller does not skip the bad block marker. Instead, it
                overrides the bad block marker with the value programmed in the spare_area_marker register in the
                config group. This 8-bit register is used in conjunction with the spare_area_skip_bytes register in the
                config group to determine which bytes in the spare area of a page should be written with a the new
                marker value. For example, to mark a block as good set the spare_area_marker register to 0xFF and set
                the spare_area_skip_bytes register to the number of bytes that the marker should be written to, starting
                from the base of the spare area.
                In the spare area transfer mode, the NAND flash controller ignores the spare_area_skip_bytes and
                spare_area_marker registers. The flash controller transfers the data exactly as received from the host or
                device.
                In the main+spare area transfer mode, the NAND flash controller starts writing the last sector in a page
                into the spare area, starting at the offset specified in the spare_area_skip_bytes register. However, the
                area containing the bad block identifier information is overwritten by the data the host writes into the
                page. The host writes both the data sectors and the bad block markers. The flash controller depends on the
                host software to set up the bad block markers properly before writing the data.




Altera Corporation                                                                                           NAND Flash Controller

                                                                                                                  Send Feedback
<!-- p.14-21 (pdf 871) -->
cv_5v4
2020.02.28                                                                                                       Error Correction Status               14-21

      Figure 14-5: Bad Block Marker
               The following figure shows an example of how the NAND flash controller can skip over a bad block
               marker. In this example, the flash device has a 2-KB page with a 64-byte spare area. A 14-byte sector ECC
               is shown, with 8 byte per sector correction.

                                                                                                                        Bad Block Marker
                                                2-KByte Main Area                                                              64-Byte Spare Area




             Sector 0     ECC 0      Sector 1         ECC 1         Sector 2     ECC 2     Sector 3                 Sector 3           ECC 3        Other Flags

             512 Bytes   14 Bytes   512 Bytes       14 Bytes        512 Bytes   14 Bytes   470 Bytes   2 Bytes      42 Bytes         14 Bytes         6 Bytes
                                                                                                        (Skip)



               Related Information
               Transfer Mode Operations on page 14-27
               For detailed information about configuring the NAND flash controller for default, spare, or main+spare
               area transfer mode.

      Error Correction Status
               The ECC error correction information (ECCCorInfo_b01) register, in the ecc group, contains error
               correction information for each read or write that the NAND flash controller performs. The
               ECCCorInfo_b01 register contains ECC error correction information in the max_errors_b0 and
               uncor_err_b0 fields.

               At the end of data correction for the transaction in progress, ECCCorInfo_b01 holds the maximum
               number of corrections applied to any ECC sector in the transaction. In addition, this register indicates
               whether the transaction as a whole has correctable errors, uncorrectable errors, or no errors at all. A
               transaction has no errors when none of the ECC sectors in the transaction has any errors. The transaction
               is marked as uncorrectable if any one of the sectors is uncorrectable. The transaction is marked as correct‐
               able if any one sector has correctable errors and none is uncorrectable.
               At the end of each transaction, the host must read this register. The value of this register provides error
               data to the host about the block. The host can take corrective action after the number of correctable errors
               encountered reaches a particular threshold value.


      NAND Flash Controller Programming Model
               This section describes how the NAND flash controller is to be programmed by software running on the
               microprocessor unit (MPU).
               Note: If you write a configuration register and follow it up with a data operation that is dependent on the
                     value of this configuration register, Intel recommends that you read the value of the register before
                     performing the data operation. This read operation ensures that the posted write of the register is
                     completed and takes effect before the data operation is issued to the NAND flash controller.




 NAND Flash Controller                                                                                                                    Altera Corporation

         Send Feedback
<!-- p.14-22 (pdf 872) -->
                                                                                                                           cv_5v4
    14-22      Basic Flash Programming                                                                                  2020.02.28

      Basic Flash Programming
               This section describes the steps that must be taken by the software to access and control the NAND flash
               controller.

      NAND Flash Controller Optimization Sequence
               The software must configure the flash device for interrupt or polling mode, using the bank0 bit of the
               rb_pin_enabled register in the config group. If the device is in polling mode, the software must also
               program the additional registers, to select the times and frequencies of the polling. Program the following
               registers in the config group:
               • Set the rb_pin_enabled register to the desired mode of operation for each flash device.
               • For polling mode, set the load_wait_cnt register to the appropriate value depending on the speed of
                 operation of the NAND flash controller, and the desired wait value.
               • For polling mode, set the program_wait_cnt register to the appropriate value by software depending
                 on the speed of operation of the NAND flash controller, and the desired wait value.
               • For polling mode, set the erase_wait_cnt register to the appropriate value by software depending on
                 the speed of operation of the NAND flash controller, and the desired wait value.
               • For polling mode, set the int_mon_cyccnt register to the appropriate value by software depending on
                 the speed of operation of the NAND flash controller, and the desired wait value.
               At any time, the software can change any flash device from interrupt mode to polling mode or vice-versa,
               using the bank0 bit of the rb_pin_enabled register.
               The software must ensure that the particular flash device does not have any outstanding transactions
               before changing the mode of operation for that particular flash device.

      Device Initialization Sequence
               At initialization, the host software must program the following registers in the config group:
               •     Set the devices_connected register to 1.
               •     Set the device_width register to 8.
               •     Set the device_main_area_size register to the appropriate value.
               •     Set the device_spare_area_size register to the appropriate value.
               •     Set the pages_per_block register according to the parameters of the flash device.
               •     Set the number_of_planes register according to the parameters of the flash device.
               •     If the device allows two ROW address cycles, the flag bit of the two_row_addr_cycles register must
                     be set to 1. The host program can ensure this condition either of the following ways:
                 • Set the flag bit of the bootstrap_two_row_addr_cycles register to 1 prior to the NAND flash
                    controller’s reset initialization sequence, causing the flash controller to initialize the bit automati‐
                    cally.
                 • Set the flag bit of the two_row_addr_cycles register directly to 1.
               • Clear the chip_enable_dont_care register in the config group to 0.
               The NAND flash controller can identify the flash device features, allowing you to initialize the flash
               controller registers to interface correctly with the device, as described in Discovery and Initialization.
               However, a few NAND devices do not follow any universally accepted identification protocol. If connected
               to such a device, the NAND flash controller cannot identify it correctly. If you are using such a device,
               your software must use other means to ensure that the initialization registers are set up correctly.




Altera Corporation                                                                                        NAND Flash Controller

                                                                                                               Send Feedback
<!-- p.14-23 (pdf 873) -->
cv_5v4
2020.02.28                                                                            Device Operation Control      14-23

              Related Information
              Discovery and Initialization on page 14-3

      Device Operation Control
              This section provides a list of registers that you need to program while choosing to use multi-plane or
              cache operations on the device. If the device does not support multi-plane operations or cache operations,
              then these registers can be left at their power-on reset values with no impact on the functionality of the
              NAND flash controller. Even if the device supports these sequences, the software does not need to use
              them. Software can leave these registers at their power-on reset values.
              Program the following registers in the config group to achieve the best performance from a given device:
              • Set flag bit in the multiplane_operation register in the config group to 1 if the device supports
                multi-plane operations to access the data on the flash device connected to the NAND flash controller. If
                the flash controller is set up for multi-plane operations, the number of pages to be accessed is always a
                multiple of the number of planes in the device.
              • If the NAND flash controller is configured for multi-plane operation, and if the device has support for
                multi-plane read command sequence, set the multiplane_read_enable register in the config group.
              • If the device implements multiplane address restrictions, set the flag bit in the
                multiplane_addr_restrict register to 1.
              • Initialize the die_mask and first_block_of_next_plane registers as per device requirements.
              • If the device supports cache command sequences, enable the cache_write_enable and
                cache_read_enable registers in the config group.
              • Clear the flag bit of the copyback_disable register in the config group to 0 if the device does not
                support the copyback command sequences. The register defaults to enabled state.
              • The read_mode, write_mode and copyback_mode registers, in the config group, currently need not be
                written by software, because the NAND flash controller is capable of using the correct sequences based
                on a combination of some multi-plane or cache-related settings of the NAND flash controller and the
                manufacturer ID. If at some future time these settings change, program the registers to accommodate
                the change.

      ECC Enabling
              Before you start any data operation on the flash device, you must decide whether you want the ECC
              enabled or disabled.
              Initialize the memory data before you enable ECC the first time, to prevent spurious ECC.
              Follow these steps to enable ECC:
              1. Turn on the ECC hardware, but disable the interrupts.
              2. Initialize the SRAM in the NAND.
              3. Clear the ECC event bits, because these bits may have become asserted after Step 1.
              4. Enable the ECC interrupts now that the ECC bits have been set.
              If the ECC needs enabling, set up the appropriate correction level depending on the page size and the
              spare area available on the device.
              Set the flag bit in the ecc_enable register in the config group to 1 to enable ECC. If enabled, the
              following registers in the config group must be programmed accordingly, else they can be ignored:
              • Initialize the ecc_correction register to the appropriate correction level.
              • Program the spare_area_skip_bytes and spare_area_marker registers in the config group if the
                software needs to preserve the bad block marker.

 NAND Flash Controller                                                                                    Altera Corporation

         Send Feedback
<!-- p.14-24 (pdf 874) -->
                                                                                                                               cv_5v4
    14-24         NAND Flash Controller Performance Registers                                                               2020.02.28

                  Related Information
                  ECC on page 14-18

      NAND Flash Controller Performance Registers
                  These registers specify the size of the bursts on the device interface, which maximizes the overall
                  performance on the NAND flash controller.
                  Initialize the flash_burst_length register in the dma group to a value which maximizes the performance
                  of the device interface by minimizing the number of bursts required to transfer a page.

      Interrupt and DMA Enabling
                  Prior to initiating any data operation on the NAND flash controller, the software must set appropriate
                  interrupt status register bits. If the software uses the DMA logic in the flash controller, then the
                  appropriate DMA enable and interrupts bits in the register space must be set.
                  1. Set the flag bit in the global_int_enable register in the config group to 1, to enable global
                     interrupt.
                  2. Set the relevant bits of the intr_en0 register in the status group to 1 before initiating any operations
                     if the flash controller is in interrupt mode. Intel recommends that the software reads back this register
                     to ensure clearing an interrupt status. This recommendation applies also to an interrupt service routine.
                  3. Enable DMA if your application needs DMA mode. Enable DMA by setting the flag bit of the
                     dma_enable register in the dma group. Intel recommends that the software reads back this register to
                     ensure that the mode change is accepted before sending a DMA command to the flash controller.
                  4. If the DMA is enabled, then set up the appropriate bits of the dma_intr_en register in the dma group.

              Order of Interrupt Status Bits Assertion
                 The following interrupt status bits, in the intr_status0 register in the status group, are listed in the
                 order of interrupt bit setting:
                  1. time_out—All other interrupt bits are set to 0 when the watchdog time_out bit is asserted.
                  2. dma_cmd_comp—This bit signifies the completion of data transfer sequence.(39)
                  3. pipe_cpybck_cmd_comp—This bit is asserted when a copyback command or the last page of a pipeline
                     command completes.
                  4. locked_blk—This bit is asserted when a program (or erase) is performed on a locked block.
                  5. INT_act—No relationship with other interrupt status bits. Indicates a transition from 0 to 1 on the
                     ready_busy pin value for that flash device.
                  6. rst_comp—No relationship with other interrupt status bits. Occurs after a reset command has
                     completed.
                  7. For an erase command:
                     a. erase_fail (if failure)
                     b. erase_comp
                  8. For a program command:
                     a. locked_blk (if performed on a locked block)
                     b. pipe_cmd_err (if the pipeline sequence is broken by a MAP01 command)
                     c. page_xfer_inc (at the end of each page data transfer)
                     d. program_fail (if failure)


       (39)
               This interrupt status bit is the last to be asserted during a DMA operation to transfer data.


Altera Corporation                                                                                             NAND Flash Controller

                                                                                                                   Send Feedback
<!-- p.14-25 (pdf 875) -->
cv_5v4
2020.02.28                                                                                    Timing Registers       14-25

                 e. pipe_cpybck_cmd_comp
                 f. program_comp
                 g. dma_cmd_comp (If DMA enabled)
              9. For a read command:
                  a. pipe_cmd_err (if the pipeline sequence is broken by a MAP01 command)
                  b. page_xfer_inc (at the end of each page data transfer)
                  c. pipe_cpybck_cmd_comp
                  d. load_comp
                  e. ecc_uncor_error (if failure)
                  f. dma_cmd_comp (If DMA enabled)

      Timing Registers
              You must optimize the following registers for your flash device’s speed grade and clock frequency. The
              NAND flash controller operates correctly with the power-on reset values. However, functioning with
              power-on reset values is a non-optimal mode that provides loose timing (large margins to the signals).
              Set the following registers in the config group to optimize the NAND flash controller for the speed grade
              of the connected device and frequency of operation of the flash controller:
              •   twhr2_and_we_2_re
              •   tcwaw_and_addr_2_data
              •   re_2_we
              •   acc_clks
              •   rdwr_en_lo_cnt
              •   rdwr_en_hi_cnt
              •   max_rd_delay
              •   cs_setup_cnt
              •   re_2_re

      Registers to Ignore
              You do not need to initialize the following registers in the config group:
              • The transfer_spare_reg register—Data transfer mode can be initialized using MAP10 commands.
              • The write_protect register—Does not need initializing unless you are testing the write protection
                feature.

      Flash-Related Special Function Operations
              This section describes all the special functions that can be performed on the flash memory.
              The functions are defined by MAP10 commands as described in Command Mapping.

              Related Information
              Command Mapping on page 14-8

      Erase Operations
              Before data can be written to flash, an erase cycle must occur. The NAND flash memory controller
              supports single block and multi-plane erases.
              The controller decodes the block address from the indirect addressing shown in "MAP10 Command
              Format".


 NAND Flash Controller                                                                                      Altera Corporation

         Send Feedback
<!-- p.14-26 (pdf 876) -->
                                                                                                                        cv_5v4
    14-26       Single Block Erase                                                                                   2020.02.28

                Related Information
                MAP10 Command Format on page 14-11

            Single Block Erase
                A single command is needed to complete a single-block erase, as follows:
                1. Write to the command register, setting the CMD_MAP field to 2 and the BLK_ADDR field to the desired
                   erase block.
                2. Write 0x01 to the Data register.
                For a single block erase, the register multiplane_operation in the config group must be reset.
                After the device completes the erase operation, the controller generates an erase_comp interrupt. If the
                erase operation fails, the erase_fail interrupt is issued. The failing block's address is updated in the
                err_block_addr0 register in the status group.

            Multi-Plane Erase
               For multi-plane erases, the number_of_planes register in the config group holds the number of planes in
               the flash device, and the block address specified must be aligned to the number of planes in the device. The
               NAND flash controller consecutively erases each block of the memory, up to the number of planes
               available. Issue this command as follows:
                1. Write to the command register, setting the CMD_MAP field to 2 and the BLK_ADDR field to the desired
                   erase block.
                2. Write 0x01 to the Data register.
                For multi-plane erase, the register multiplane_operation in the config group must be set.
                After the device completes erase operation on all planes, the NAND flash controller generates an
                erase_comp interrupt. If the erase operation fails on any of the blocks in a multi-plane erase command, an
                erase_fail interrupt is issued. The failing block's address is updated in the err_block_addr0 register in
                the status group.

      Lock Operations
                The NAND flash controller supports the following features:
                • Flash locking—The NAND flash controller supports all flash locking operations.
                  The flash device itself might have limited support for these functions. If the device does not support
                  locking functions, the flash controller ignores these commands.
                • Lock-tight—With the lock-tight feature, the NAND flash controller can prevent lock status from being
                  changed. After the memory is locked tight, the flash controller must be reset before any flash area can
                  be locked or unlocked.

            Unlocking a Span of Memory Blocks
               To unlock several blocks of memory, perform the following steps:
                1. Write to the command register, setting the CMD_MAP field to 2 and the BLK_ADDR field to the starting
                   address of the area to unlock.
                2. Write 0x10 to the Data register.
                3. Write to the command register, setting the CMD_MAP field to 2 and the BLK_ADDR field to the ending
                   address of the area to unlock.
                4. Write 0x11 to the Data register.



Altera Corporation                                                                                     NAND Flash Controller

                                                                                                            Send Feedback
<!-- p.14-27 (pdf 877) -->
cv_5v4
2020.02.28                                                                               Locking All Memory Blocks      14-27

                   When unlocking a range of blocks, the start block address must be less than the end block address.
                   Otherwise, the NAND flash controller exhibits undetermined behavior.

               Locking All Memory Blocks
                  To lock the entire memory:
                   1. Write to the command register, setting the CMD_MAP field to 2 and the BLK_ADDR field to any memory
                      address.
                   2. Write 0x21 to the Data register.

               Setting Lock-Tight on All Memory Blocks
                   After the lock-tight is applied, unlocked areas cannot be locked, and locked areas cannot be unlocked. To
                   lock-tight the entire memory:
                   1. Write to the command register, setting the CMD_MAP field to 2 and the BLK_ADDR field to any memory
                      address.
                   2. Write 0x31 to the Data register.
                   To disable the lock-tight, reset the memory controller.

      Transfer Mode Operations
                   You can configure the NAND flash controller in one of the following modes of data transfer:
                   • Default area transfer mode
                   • Spare area transfer mode
                   • Main+spare area transfer mode
                   The NAND flash controller determines the default transfer mode from the setting of
                   transfer_spare_reg register in the config group. Use MAP10 commands to dynamically change the
                   transfer mode from the existing mode to the new mode. All subsequent commands are in the new mode of
                   transfer. You must consider that transfer modes can be changed at logical data transfer boundaries. For
                   example:
                   • At the beginning or end of a page in case of single page read or write.
                   • At the beginning or end of a complete multi-page pipeline read or write command.

               transfer_spare_reg and MAP10 Transfer Mode Commands
                   The following table lists the functionality of the MAP10 transfer mode commands, and their mappings to
                   the transfer_spare_reg register in the config group.

      Table 14-17: transfer_spare_reg and MAP10 Transfer Mode Commands
                    transfer_spare_reg              MAP10 Transfer Mode Commands          Resulting NAND Flash Controller
                                                                                                      Mode

                             0                                    0x42                  Main(40)

                             0                                    0x41                  Spare



        (40)
                Default access mode (0x42) maps to either main (only) or main+spare mode, depending on the value of
                transfer_spare_reg.

 NAND Flash Controller                                                                                        Altera Corporation

          Send Feedback
<!-- p.14-28 (pdf 878) -->
                                                                                                                         cv_5v4
    14-28       Configure for Default Area Access                                                                     2020.02.28

                 transfer_spare_reg                 MAP10 Transfer Mode Commands         Resulting NAND Flash Controller
                                                                                                     Mode

                          0                                     0x43                   Main+spare

                          1                                     0x42                   Main+spare(40)

                          1                                     0x41                   Spare

                          1                                     0x43                   Main+spare


                Related Information
                MAP10 Commands on page 14-11

            Configure for Default Area Access
               You only need to configure for default area access if the transfer mode was previously changed to spare
               area or main+spare area. To configure default area access:
                1. Write to the command register, setting the CMD_MAP field to 2 and the BLK_ADDR field to any block.
                2. Write 0x42 to the Data register.
                The NAND flash controller determines the default area transfer mode from the setting of the
                transfer_spare_reg register in the config group. If it is set to 1, then the transfer mode becomes main
                +spare area, otherwise it is main area.

            Configure for Spare Area Access
               To access only the spare area of the flash device, use the MAP10 command to set up the NAND flash
               controller to read or write only the spare area on the device. After the flash controller is set up, use MAP01
               read and write commands to access the spare area of the appropriate block and page addresses. To
               configure the NAND flash controller to access the spare area only, perform the following steps:
                1. Write to the command register, setting the CMD_MAP field to 2 and the BLK_ADDR field to the target block.
                2. Write 0x41 to the Data register.

            Configure for Main+Spare Area Access
               To configure the NAND flash controller to access the main+spare area:
                1. Write to the command register, setting the CMD_MAP field to 2 and the BLK_ADDR field to the target block.
                2. Write 0x43 to the Data register.

      Read-Modify-Write Operations
                To read a specific page or modify a few words, bytes, or bits in a page, use the RMW operations. A read
                command copies the desired data from flash memory to a page buffer. You can then modify the
                information in the buffer using MAP00 buffer read and write commands and issue another command to
                write that information back to the memory.
                The read-modify-write command operates on an entire page. This command is also useful for a copy type
                operation, where most of a page is saved to a new location. In this type of operation, the NAND flash
                controller reads the data, modifies a specified number of words in the page, and then writes the modified
                page to a new location.




Altera Corporation                                                                                       NAND Flash Controller

                                                                                                             Send Feedback
<!-- p.14-29 (pdf 879) -->
cv_5v4
2020.02.28                                                                       Read-Modify-Write Operation Flow     14-29

                Note: Because the data is modified within the page buffer of the flash device, the NAND flash controller
                      ECC hardware is not used in RMW operations. Software must update the ECC during RMW
                      operations.
                Note: For a read-modify-write command to work with hardware ECC, the entire page must be read into
                      system memory, modified, then written back to flash without relying on the RMW feature.

             Read-Modify-Write Operation Flow
                1. Start the flow by reading a page from the memory:
                   • Write to the command register, setting the CMD_MAP field to 2 and the BLK_ADDR field to the starting
                     address of the desired block.
                   • Write 0x60 to the Data register.
                   This step makes the page available to you in the page buffer in the flash device.
                2. Provide the destination page address:
                   • Write to the command register, setting the CMD_MAP field to 2 and the BLK_ADDR field to the destina‐
                     tion address of the desired block.
                   • Write 0x61 to the Data register.
                   This step initiates the page program and provides the destination address to the device.
                3. Use the MAP00 page buffer read and write commands to modify the data in the page buffer.
                4. Write the page buffer data back to memory:
                   • Write to the command register, setting the CMD_MAP field to 2 and the BLK_ADDR field to the same
                     destination address.
                   • Write 0x62 to the Data register.
                   This step performs the write.
                After the device completes the load operation, the NAND flash controller issues a load_comp interrupt. A
                program_comp interrupt is issued when the host issues the write command and the device completes the
                program operation.
                If the page program operation (as a part of an RMW operation) results in a program failure in the device,
                program_fail interrupt is issued. The failing page's block and page address is updated in the
                err_block_addr0 and err_page_addr0 registers in the status group.

      Copy-Back Operations
                The NAND flash controller supports copy back operations. However, the flash device might have limited
                support for this function. If you attempt to perform a copy-back operation on a device that does not
                support copy-back, the NAND flash controller triggers an interrupt. An interrupt is also triggered if the
                source block is not specified before the destination block is specified, or if the destination block is not
                specified in the next command following a source block specification.
                The NAND flash controller cannot do ECC validation in case of copy-back commands. The flash
                controller copies the ECC data, but does not check it during the copy operation.
                Note: Intel recommends that you use copy-back only if the ECC implemented in the flash controller is
                      strong enough so that the next access can correct accumulated errors.
                The 8-bit value <PP> specifies the number of pages for copy-back. With this feature, the NAND flash
                controller can copy multiple consecutive pages with a single command. When you issue a copy-back


 NAND Flash Controller                                                                                       Altera Corporation

         Send Feedback
<!-- p.14-30 (pdf 880) -->
                                                                                                                       cv_5v4
    14-30      Copying a Memory Area (Single Plane)                                                                 2020.02.28

               command, the flash controller performs the operation in the background. The flash controller puts other
               commands on hold until the current copy-back completes.
               For a multi-plane device, if the flag bit in the multiplane_operation register in the config group is set
               to 1, multi-plane copy-back is available as an option. In this case, the block address specified must be
               plane-aligned and the value <PP> must specify the total number of pages to copy as a multiple of the
               number of planes. The block address continues incrementing, keeping the page address fixed, for the total
               number of planes in the device before incrementing the page address.
               A pipe_cpyback_cmd_comp interrupt is generated when the flash controller has completed copy-back
               operation of all <PP> pages. If any page program operation (as a part of copy back operation) results in a
               program failure in the device, the program_fail interrupt is issued. The failing page's block and page
               address is updated in the err_block_addr0 and err_page_addr0 registers in the status group.

            Copying a Memory Area (Single Plane)
               To copy <PP> pages from one memory location to another:
               1. Write to the command register, setting the CMD_MAP field to 2 and the BLK_ADDR field to the starting
                  address of the area to be copied.
               2. Write 0x1000 to the Data register.
               3. Write to the command register, setting the CMD_MAP field to 2 and the BLK_ADDR field to the starting
                  address of the new area to be written.
               4. Write 0x11<PP> to the Data register, where <PP> is the number of pages to copy.

            Copying a Memory Area (Multi-Plane)
               To copy <PP> pages from one memory location to another:
               1. Set the flag bit of the multiplane_operation register in the config group to 1.
               2. Write to the command register, setting the CMD_MAP field to 2 and the BLK_ADDR field to the starting
                  address of the area to be copied. The address must be plane-aligned.
               3. Write 0x1000 to the Data register.
               4. Write to the command register, setting the CMD_MAP field to 2 and the BLK_ADDR field to the starting
                  address of the new area to be written. This address must also be plane-aligned.
               5. Write 0x11<PP> to the Data register, where <PP> is the number of pages to copy.
               The parameter <PP> must be a multiple of the number of planes in the device.

      Pipeline Read-Ahead and Write-Ahead Operations
               The NAND flash controller supports pipeline read-ahead and write-ahead operations. However, the flash
               device might have limited support for this function. If the device does not support pipeline read-ahead or
               write-ahead, the flash controller processes these commands as standard reads or writes.
               The NAND flash controller can handle at the most four outstanding pipeline commands, queued up in the
               order in which the flash controller received the commands. The flash controller operates on the pipeline
               command at the head of the queue until all the pages corresponding to the pipeline command are
               executed. The flash controller then pops the pipeline command at the head of the queue and proceeds to
               work on the next pipeline command in the queue.

            Pipeline Read-Ahead Function
               The pipeline read-ahead function allows for a continuous reading of the flash memory. On receiving a
               pipeline read command, the flash controller immediately issues a load command to the device. While data


Altera Corporation                                                                                     NAND Flash Controller

                                                                                                           Send Feedback
<!-- p.14-31 (pdf 881) -->
cv_5v4
2020.02.28                                                               Set Up a Single Area for Pipeline Read-Ahead     14-31

                 is read out with MAP01 commands in a consecutive or multi-plane address pattern, the flash controller
                 maintains additional cache or multi-plane read command sequencing for continuous streaming of data
                 from the flash device.
                 Pipeline read-ahead commands can read data from the queue in this interleaved fashion. The parameter
                 <PP> denotes the total number of pages in multiples of the number of planes available, and the block
                 address must be plane-aligned, which keeps the page address constant while incrementing the block
                 address for each page-size chunk of data. After reading from every plane, the NAND flash controller
                 increments the page address and resets the block address to the initial address. You can also use pipeline
                 write-ahead commands in multi-plane mode. The write operation works similarly to the read operation,
                 holding the page address constant while incrementing the block address until all planes are written.
                 Note: The same four-entry queue is used to queue the address and page count for pipeline read-ahead and
                       write-ahead commands. This commonality requires that you use MAP01 commands to read out all
                       pages for a pipeline read-ahead command before the next pipeline command can be processed.
                       Similarly, you must write to all pages pertaining to pipeline write-ahead command before the next
                       pipeline command can be processed.
                 Because the value of the flag bit of the multiplane_operation register in the config group determines
                 pipeline read-ahead or write-ahead behavior, it can only be changed when the pipeline registers are empty.
                 When the host issues a pipeline read-ahead command, and the flash controller is idle, the load operation
                 occurs immediately.
                 Note: The read-ahead command does not return the data to the host, and the write-ahead command does
                       not write data to the flash address. The NAND flash controller loads the read data. The read data is
                       returned to the host only when the host issues MAP01 commands to read the data. Similarly, the
                       flash controller loads the write data, and writes it to the flash only when the host issues MAP01
                       commands to write the data.

             Set Up a Single Area for Pipeline Read-Ahead
                 To set up an area for pipeline read-ahead, perform the following steps:
                 1. Write to the command register, setting the CMD_MAP field to 2 and the BLK_ADDR field to the starting
                    address of the block to pre-read.
                 2. Write 0x20<PP> to the Data register, where the 0 sets this command as a read-ahead and <PP> is the
                    number of pages to pre-read. The pages must not cross a block boundary. If a block boundary is
                    crossed, the NAND flash controller generates an unsupported command (unsup_cmd) interrupt and
                    drops the command.
                 The read-ahead command is a hint to the flash device to start loading the next page in the page buffer as
                 soon as the previous page buffer operation has completed. After you set up the read-ahead, use a MAP01
                 command to actually read the data. In the MAP01 command, specify the same starting address as in the
                 read-ahead.
                 If the read command received following a pipeline read-ahead request is not to a pre-read page, then an
                 interrupt bit is set to 1 and the pipeline read-ahead or write-ahead registers are cleared. You must issue a
                 new pipeline read-ahead request to re-load the same data. You must use MAP01 commands to read all of
                 the data that is pre-read before the NAND flash controller returns to the idle state.

             Pipeline Write-Ahead Function
                 The pipeline write-ahead function allows for a continuous writing of the flash memory. While data is
                 written with MAP01 commands in a consecutive or multi-plane address pattern, the NAND flash

 NAND Flash Controller                                                                                           Altera Corporation

         Send Feedback
<!-- p.14-32 (pdf 882) -->
                                                                                                                         cv_5v4
    14-32       Set Up a Single Area for Pipeline Write-Ahead                                                         2020.02.28

               controller maintains cache or multi-plane command sequences for continuous streaming of data into the
               flash device.
               For pipeline write commands, if any page program results in a failure in the device, a program_fail
               interrupt is issued. The failing page's block and page addresses are updated in the err_block_addr0 and
               err_page_addr0 registers in the status group.

            Set Up a Single Area for Pipeline Write-Ahead
                To set up an area for pipeline write-ahead:
               1. Write to the command register, setting the CMD_MAP field to 2 and the BLK_ADDR field to the starting
                  address of the block to pre-write.
               2. Write 0x21<PP> to the Data register, where the value 1 sets this command as a write-ahead and <PP>
                  is the number of pages to pre-write. The pages must not cross a block boundary. If a block boundary is
                  crossed, the NAND flash controller generates an unsupported command (unsup_cmd) interrupt and
                  drops the command.
               After you set up the write-ahead, use a MAP01 command to write the data. In the MAP01 command,
               specify the same starting address as in the write-ahead.
               If the write command received following a pipeline write-ahead request is not to a pre-written page, then
               an interrupt bit is set to 1 and the pipeline read-ahead or write-ahead registers are cleared. You must issue
               a new pipeline write-ahead request to configure the write logic.
               You must use MAP01 commands to write all of the data that is pre-written before the NAND flash
               controller returns to the idle state.

            Other Supported Commands
               MAP01 commands must read or write pages in the same sequence that the pipelined commands were
               issued to the NAND flash controller. If the host issues multiple pipeline commands, pages must be read or
               written in the order the pipeline commands were issued. It is not possible to read or write pages for a
               second pipeline command before completing the first pipeline command. If the pipeline sequence is
               broken by a MAP01 command, the pipe_cmd_err interrupt is issued, and the flash controller clears the
               pipeline command queue. The flash controller services the violating incoming MAP01 read or write
               request with a normal page read or write sequence.
               For a multi-plane device that supports multi-plane programming, you must set the flag bit of the
               multiplane_operation register in the config group to 1. In this case, the data is interleaved into
               page-size chunks to consecutive blocks.
               A pipe_cpyback_cmd_comp interrupt is generated when the NAND flash controller has finished
               processing a pipeline command and has discarded that command from its queue. At this point of time, the
               host can send another pipeline command. A pipeline command is popped from the queue, and an
               interrupt is issued when the flash controller has started processing the last page of pipeline command.
               Hence, the pipe_cpyback_cmd_comp interrupt is issued prior to the last page load in the case of a pipeline
               read command and start of data transfer of the last page to be programmed, in the case of a pipeline write
               command.
               An additional program_comp interrupt is generated when the last page program operation completes in
               the case of a pipeline write command.




Altera Corporation                                                                                      NAND Flash Controller

                                                                                                             Send Feedback
<!-- p.14-33 (pdf 883) -->
cv_5v4
2020.02.28                                               NAND Flash Controller Address Map and Register Definitions     14-33

                If the device command set requires the NAND flash controller to issue a load command for the last page in
                the pipeline read command, a load_comp interrupt is generated after the last page load operation
                completes.
                The pipeline commands sequence advanced commands in the device, such as cache and multi-plane.
                When the NAND flash controller receives a multi-page read or write pipeline command, it sequences
                commands sent to the device depending on settings in the following registers in the config group:
                • cache_read_enable
                • cache_write_enable
                • multiplane_operation
                For a device that supports cache read sequences, the flag bit of the cache_read_enable register must be
                set to 1. The NAND flash controller sequences each multi-page pipeline read command as a cache read
                sequence. For a device that supports cache program command sequences, cache_write_enable must be
                set. The flash controller sequences each multi-page write pipeline command as a cache write sequence.
                For a device that has multi-planes and supports multi-plane program commands, the NAND flash
                controller register multiplane_operation, in the config group, must be set. On receiving the multi-page
                pipeline write command, the flash controller sequences the device with multi-plane program commands
                and expects that the host transfers data to the flash controller in an even-odd block increment addressing
                mode.


      NAND Flash Controller Address Map and Register Definitions
                The address map and register definitions for the NAND Flash Controller consist of the following regions:

                NAND Controller Module Data (AXI Slave) Address Map on page 14-33
                This address space is allocated for indexed addressing by the NAND flash controller.
                NAND Flash Controller Module Registers (AXI Slave) Address Map on page 14-34
                Registers in the NAND Flash Controller module accessible via its register AXI slave

                Related Information
                • Introduction to the Hard Processor System on page 2-1
                  The base addresses of all modules are also listed in the Introduction to the Hard Processor System
                  chapter.
                • Cyclone V Address Map and Register Definitions
                  Web-based address map and register definitions

      NAND Controller Module Data (AXI Slave) Address Map
                This address space is allocated for indexed addressing by the NAND flash controller.

      Table 14-18: NAND Controller Module Data Space Address Range
                Module Instance                            Start Address                               End Address
             NAND_DATA                   0xFF900000                                          0xFF9FFFFF




 NAND Flash Controller                                                                                         Altera Corporation

         Send Feedback
<!-- p.14-34 (pdf 884) -->
                                                                                                                     cv_5v4
    14-34      NAND Flash Controller Module Registers (AXI Slave) Address Map                                     2020.02.28

      NAND Flash Controller Module Registers (AXI Slave) Address Map
               Registers in the NAND Flash Controller module accessible via its register AXI slave
               Base Address: 0xFFB80000

            Configuration registers

                     Register              Offset     Width Acces       Reset Value            Description
                                                              s
            device_reset on page            0x0        32       RW          0x0
            14-41

            transfer_spare_reg on          0x10        32       RW          0x0
            page 14-42

            load_wait_cnt on page          0x20        32       RW         0x1F4
            14-43

            program_wait_cnt on            0x30        32       RW         0x1F4
            page 14-44

            erase_wait_cnt on              0x40        32       RW         0x1F4
            page 14-45

            int_mon_cyccnt on              0x50        32       RW         0x1F4
            page 14-46

            rb_pin_enabled on              0x60        32       RW          0x1
            page 14-47

            multiplane_operation           0x70        32       RW          0x0
            on page 14-48

            multiplane_read_enabl          0x80        32       RW          0x0
            e on page 14-48

            copyback_disable on            0x90        32       RW          0x0
            page 14-49

            cache_write_enable on          0xA0        32       RW          0x0
            page 14-50

            cache_read_enable on           0xB0        32       RW          0x0
            page 14-50

            prefetch_mode on page          0xC0        32       RW          0x1
            14-51

            chip_enable_dont_care          0xD0        32       RW          0x0
            on page 14-52

            ecc_enable on page             0xE0        32       RW          0x1
            14-53

            global_int_enable on           0xF0        32       RW          0x0
            page 14-53

            twhr2_and_we_2_re on           0x100       32       RW        0x1432
            page 14-54



Altera Corporation                                                                                   NAND Flash Controller

                                                                                                         Send Feedback
<!-- p.14-35 (pdf 885) -->
cv_5v4
2020.02.28                                    NAND Flash Controller Module Registers (AXI Slave) Address Map     14-35

                   Register          Offset   Width Acces      Reset Value                   Description
                                                      s
             tcwaw_and_addr_2_data   0x110     32      RW        0x1432
             on page 14-55

             re_2_we on page 14-     0x120     32      RW          0x32
             56

             acc_clks on page 14-    0x130     32      RW          0x0
             57

             number_of_planes on     0x140     32      RW          0x0
             page 14-57

             pages_per_block on      0x150     32      RW          0x0
             page 14-58

             device_width on page    0x160     32      RW          0x3
             14-59

             device_main_area_size   0x170     32      RW          0x0
             on page 14-59

             device_spare_area_siz   0x180     32      RW          0x0
             e on page 14-60

             two_row_addr_cycles     0x190     32      RW          0x0
             on page 14-61

             multiplane_addr_restr   0x1A0     32      RW          0x0
             ict on page 14-62

             ecc_correction on       0x1B0     32      RW          0x8
             page 14-62

             read_mode on page 14-   0x1C0     32      RW          0x0
             63

             write_mode on page      0x1D0     32      RW          0x0
             14-66

             copyback_mode on page   0x1E0     32      RW          0x0
             14-67

             rdwr_en_lo_cnt on       0x1F0     32      RW          0x12
             page 14-68

             rdwr_en_hi_cnt on       0x200     32      RW          0xC
             page 14-69

             max_rd_delay on page    0x210     32      RW          0x0
             14-70

             cs_setup_cnt on page    0x220     32      RW          0x3
             14-71

             spare_area_skip_bytes   0x230     32      RW          0x0
             on page 14-71

             spare_area_marker on    0x240     32      RW        0xFFFF
             page 14-72


 NAND Flash Controller                                                                                  Altera Corporation

         Send Feedback
<!-- p.14-36 (pdf 886) -->
                                                                                                           cv_5v4
    14-36      NAND Flash Controller Module Registers (AXI Slave) Address Map                           2020.02.28

                     Register              Offset     Width Acces       Reset Value   Description
                                                              s
            devices_connected on           0x250       32       RW          0x0
            page 14-73

            die_mask on page 14-           0x260       32       RW          0x0
            74

            first_block_of_next_p          0x270       32       RW          0x1
            lane on page 14-75

            write_protect on page          0x280       32       RW          0x1
            14-75

            re_2_re on page 14-            0x290       32       RW          0x32
            76

            por_reset_count on             0x2A0       32       RW         0x13B
            page 14-77

            watchdog_reset_count           0x2B0       32       RW        0x5B9A
            on page 14-77


            Device parameters

                     Register              Offset     Width Acces       Reset Value   Description
                                                              s
            manufacturer_id on             0x300       32       RW          0x0
            page 14-79

            device_id on page 14-          0x310       32       RO          0x0
            80

            device_param_0 on              0x320       32       RO          0x0
            page 14-80

            device_param_1 on              0x330       32       RO          0x0
            page 14-81

            device_param_2 on              0x340       32       RO          0x0
            page 14-82

            logical_page_data_siz          0x350       32       RO          0x0
            e on page 14-82

            logical_page_spare_si          0x360       32       RO          0x0
            ze on page 14-83

            revision on page 14-           0x370       32       RO          0x5
            84

            onfi_device_features           0x380       32       RO          0x0
            on page 14-84

            onfi_optional_command          0x390       32       RO          0x0
            s on page 14-85




Altera Corporation                                                                         NAND Flash Controller

                                                                                               Send Feedback
<!-- p.14-37 (pdf 887) -->
cv_5v4
2020.02.28                                        NAND Flash Controller Module Registers (AXI Slave) Address Map     14-37

                    Register             Offset   Width Acces      Reset Value                   Description
                                                          s
             onfi_timing_mode on         0x3A0     32      RO          0x0
             page 14-86

             onfi_pgm_cache_timing       0x3B0     32      RO          0x0
             _mode on page 14-87

             onfi_device_no_of_lun       0x3C0     32      RW          0x0
             s on page 14-87

             onfi_device_no_of_blo       0x3D0     32      RO          0x0
             cks_per_lun_l on page
             14-88

             onfi_device_no_of_blo       0x3E0     32      RO          0x0
             cks_per_lun_u on page
             14-89

             features on page 14-        0x3F0     32      RO         0x841
             90


             Interrupt and Status Registers

                    Register             Offset   Width Acces      Reset Value                   Description
                                                          s
             transfer_mode on page       0x400     32      RO          0x0
             14-92

             intr_status0 on page        0x410     32      RW          0x0
             14-93

             intr_en0 on page 14-        0x420     32      RW        0x2000
             94

             page_cnt0 on page 14-       0x430     32      RO          0x0
             96

             err_page_addr0 on           0x440     32      RO          0x0
             page 14-97

             err_block_addr0 on          0x450     32      RO          0x0
             page 14-98

             intr_status1 on page        0x460     32      RW          0x0
             14-98

             intr_en1 on page 14-        0x470     32      RW        0x2000
             100

             page_cnt1 on page 14-       0x480     32      RO          0x0
             102

             err_page_addr1 on           0x490     32      RO          0x0
             page 14-102




 NAND Flash Controller                                                                                      Altera Corporation

         Send Feedback
<!-- p.14-38 (pdf 888) -->
                                                                                                           cv_5v4
    14-38      NAND Flash Controller Module Registers (AXI Slave) Address Map                           2020.02.28

                     Register              Offset     Width Acces       Reset Value   Description
                                                              s
            err_block_addr1 on             0x4A0       32       RO          0x0
            page 14-103

            intr_status2 on page           0x4B0       32       RW          0x0
            14-104

            intr_en2 on page 14-           0x4C0       32       RW        0x2000
            105

            page_cnt2 on page 14-          0x4D0       32       RO          0x0
            107

            err_page_addr2 on              0x4E0       32       RO          0x0
            page 14-108

            err_block_addr2 on             0x4F0       32       RO          0x0
            page 14-108

            intr_status3 on page           0x500       32       RW          0x0
            14-109

            intr_en3 on page 14-           0x510       32       RW        0x2000
            111

            page_cnt3 on page 14-          0x520       32       RO          0x0
            112

            err_page_addr3 on              0x530       32       RO          0x0
            page 14-113

            err_block_addr3 on             0x540       32       RO          0x0
            page 14-114


            ECC registers

                     Register              Offset     Width Acces       Reset Value   Description
                                                              s
            ECCCorInfo_b01 on              0x650       32       RO          0x0
            page 14-115

            ECCCorInfo_b23 on              0x660       32       RO          0x0
            page 14-116


            DMA registers

                     Register              Offset     Width Acces       Reset Value   Description
                                                              s
            dma_enable on page             0x700       32       RW          0x0
            14-117

            dma_intr on page 14-           0x720       32       RW          0x0
            118



Altera Corporation                                                                         NAND Flash Controller

                                                                                               Send Feedback
<!-- p.14-39 (pdf 889) -->
cv_5v4
2020.02.28                                                             Configuration registers Register Descriptions    14-39

                   Register               Offset      Width Acces    Reset Value                    Description
                                                              s
             dma_intr_en on page          0x730        32     RW         0x0
             14-119

             target_err_addr_lo on        0x740        32     RO         0x0
             page 14-119

             target_err_addr_hi on        0x750        32     RO         0x0
             page 14-120

             flash_burst_length on        0x770        32     RW         0x1
             page 14-120

             chip_interleave_enabl        0x780        32     RW         0x10
             e_and_allow_int_reads
             on page 14-121

             no_of_blocks_per_lun         0x790        32     RW         0xF
             on page 14-122

             lun_status_cmd on            0x7A0        32     RW       0x7878
             page 14-123


      Configuration registers Register Descriptions
                Common across all types of flash devices, configuration registers setup the basic operating modes of the
                controller
                Offset: 0x0

                device_reset on page 14-41
                Device reset. Controller sends a RESET command to device. Controller resets bit after sending command
                to device
                transfer_spare_reg on page 14-42
                Default data transfer mode. (Ignored during Spare only mode)
                load_wait_cnt on page 14-43
                Wait count value for Load operation
                program_wait_cnt on page 14-44
                Wait count value for Program operation
                erase_wait_cnt on page 14-45
                Wait count value for Erase operation
                int_mon_cyccnt on page 14-46
                Interrupt monitor cycle count value
                rb_pin_enabled on page 14-47
                Interrupt or polling mode. Ready/Busy pin is enabled from device.
                multiplane_operation on page 14-48
                Multiplane transfer mode. Pipelined read, copyback, erase and program commands are transfered in
                multiplane mode



 NAND Flash Controller                                                                                         Altera Corporation

         Send Feedback
<!-- p.14-40 (pdf 890) -->
                                                                                                                   cv_5v4
    14-40      Configuration registers Register Descriptions                                                    2020.02.28

               multiplane_read_enable on page 14-48
               Device supports multiplane read command sequence
               copyback_disable on page 14-49
               Device does not support copyback command sequence
               cache_write_enable on page 14-50
               Device supports cache write command sequence
               cache_read_enable on page 14-50
               Device supports cache read command sequence
               prefetch_mode on page 14-51
               Enables read data prefetching to faster performance
               chip_enable_dont_care on page 14-52
               Device can work in the chip enable dont care mode
               ecc_enable on page 14-53
               Enable controller ECC check bit generation and correction
               global_int_enable on page 14-53
               Global Interrupt enable and Error/Timeout disable.
               twhr2_and_we_2_re on page 14-54
               tcwaw_and_addr_2_data on page 14-55
               re_2_we on page 14-56
               Timing parameter between re high to we low (Trhw)
               acc_clks on page 14-57
               Timing parameter from read enable going low to capture read data
               number_of_planes on page 14-57
               Number of planes in the device
               pages_per_block on page 14-58
               Number of pages in a block
               device_width on page 14-59
               I/O width of attached devices
               device_main_area_size on page 14-59
               Page main area size of device in bytes
               device_spare_area_size on page 14-60
               Page spare area size of device in bytes
               two_row_addr_cycles on page 14-61
               Attached device has only 2 ROW address cycles
               multiplane_addr_restrict on page 14-62
               Address restriction for multiplane commands
               ecc_correction on page 14-62
               Correction capability required
               read_mode on page 14-63
               The type of read sequence that the controller will follow for pipe read commands.


Altera Corporation                                                                                 NAND Flash Controller

                                                                                                       Send Feedback
<!-- p.14-41 (pdf 891) -->
cv_5v4
2020.02.28                                                                                            device_reset     14-41

                write_mode on page 14-66
                The type of write sequence that the controller will follow for pipe write commands.
                copyback_mode on page 14-67
                The type of copyback sequence that the controller will follow.
                rdwr_en_lo_cnt on page 14-68
                Read/Write Enable low pulse width
                rdwr_en_hi_cnt on page 14-69
                Read/Write Enable high pulse width
                max_rd_delay on page 14-70
                Max round trip read data delay for data capture
                cs_setup_cnt on page 14-71
                Chip select setup time
                spare_area_skip_bytes on page 14-71
                Spare area skip bytes
                spare_area_marker on page 14-72
                Spare area marker value
                devices_connected on page 14-73
                Number of Devices connected on one bank
                die_mask on page 14-74
                Indicates the die differentiator in case of NAND devices with stacked dies.
                first_block_of_next_plane on page 14-75
                The starting block address of the next plane in a multi plane device.
                write_protect on page 14-75
                This register is used to control the assertion/de-assertion of the WP# pin to the device.
                re_2_re on page 14-76
                Timing parameter between re high to re low (Trhz) for the next bank
                por_reset_count on page 14-77
                The number of cycles the controller waits after reset to issue the first RESET command to the device.
                watchdog_reset_count on page 14-77
                The number of cycles the controller waits before flagging a watchdog timeout interrupt.

             device_reset
                Device reset. Controller sends a RESET command to device. Controller resets bit after sending command
                to device


                     Module Instance                        Base Address                       Register Address
             nandregs                               0xFFB80000                    0xFFB80000


                Offset: 0x0
                Access: RW


 NAND Flash Controller                                                                                        Altera Corporation

         Send Feedback
<!-- p.14-42 (pdf 892) -->
                                                                                                                                    cv_5v4
    14-42         transfer_spare_reg                                                                                             2020.02.28

                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                   Bit Fields

            31        30       29      28   27    26        25     24      23     22      21    20      19     18          17     16

                                                                   Reserved

            15        14       13      12   11    10        9      8        7     6        5    4        3     2           1      0

                                                 Reserved                                              bank3 bank2 bank1        bank0
                                                                                                         RW    RW       RW      RW 0x0
                                                                                                        0x0   0x0      0x0



            device_reset Fields

            Bit                     Name                                    Description                             Access      Reset
            3        bank3                        Issues reset to bank 3. Controller resets the bit after             RW         0x0
                                                  reset command is issued to device.

            2        bank2                        Issues reset to bank 2. Controller resets the bit after             RW         0x0
                                                  reset command is issued to device.

            1        bank1                        Issues reset to bank 1. Controller resets the bit after             RW         0x0
                                                  reset command is issued to device.

            0        bank0                        Issues reset to bank 0. Controller resets the bit after             RW         0x0
                                                  reset command is issued to device.


            transfer_spare_reg
                Default data transfer mode. (Ignored during Spare only mode)


                       Module Instance                           Base Address                          Register Address
            nandregs                                   0xFFB80000                         0xFFB80010


                  Offset: 0x10
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.




Altera Corporation                                                                                                 NAND Flash Controller

                                                                                                                       Send Feedback
<!-- p.14-43 (pdf 893) -->
cv_5v4
2020.02.28                                                                                                      load_wait_cnt      14-43

                                                                   Bit Fields

             31        30       29      28   27   26     25        24      23        22      21    20      19      18         17     16

                                                                   Reserved

             15        14       13      12   11   10      9        8           7     6        5    4        3       2         1      0

                                                              Reserved                                                              flag
                                                                                                                                   RW 0x0



             transfer_spare_reg Fields

             Bit                     Name                                      Description                              Access     Reset
             0       flag                         On all read or write commands through Map 01, if                       RW         0x0
                                                  this bit is set, data in spare area of memory will be
                                                  transfered to host along with main area of data. The
                                                  main area will be transfered followed by spare area.
                                                  [list][*]1 - MAIN+SPARE [*]0 - MAIN[/list]


             load_wait_cnt
                 Wait count value for Load operation


                        Module Instance                         Base Address                              Register Address
             nandregs                                  0xFFB80000                            0xFFB80020


                   Offset: 0x20
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                   Bit Fields

             31        30       29      28   27   26     25        24      23        22      21    20      19      18         17     16

                                                                   Reserved

             15        14       13      12   11   10      9        8           7     6        5    4        3       2         1      0

                                                                       value
                                                                   RW 0x1F4




 NAND Flash Controller                                                                                                    Altera Corporation

         Send Feedback
<!-- p.14-44 (pdf 894) -->
                                                                                                                                   cv_5v4
    14-44         program_wait_cnt                                                                                              2020.02.28

            load_wait_cnt Fields

            Bit                     Name                                   Description                             Access      Reset
         15:0        value                       Number of clock cycles after issue of load operation                RW        0x1F4
                                                 before NAND Flash Controller polls for status. This
                                                 values is of relevance for status polling mode of
                                                 operation and has been provided to minimize
                                                 redundant polling after issuing a command. After a
                                                 load command, the first polling will happen after this
                                                 many number of cycles have elapsed and then on
                                                 polling will happen every int_mon_cyccnt cycles. The
                                                 default values is equal to the default value of int_
                                                 mon_cyccnt


            program_wait_cnt
               Wait count value for Program operation


                       Module Instance                       Base Address                             Register Address
            nandregs                                  0xFFB80000                         0xFFB80030


                  Offset: 0x30
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                Bit Fields

            31        30       29      28   27   26     25     24       23       22      21    20      19     18          17     16

                                                               Reserved

            15        14       13      12   11   10     9      8           7     6        5    4        3     2           1      0

                                                                   value
                                                               RW 0x1F4




Altera Corporation                                                                                                NAND Flash Controller

                                                                                                                      Send Feedback
<!-- p.14-45 (pdf 895) -->
cv_5v4
2020.02.28                                                                                                    erase_wait_cnt      14-45

             program_wait_cnt Fields

             Bit                     Name                                    Description                               Access     Reset
         15:0        value                        Number of clock cycles after issue of program                         RW        0x1F4
                                                  operation before NAND Flash Controller polls for
                                                  status. This values is of relevance for status polling
                                                  mode of operation and has been provided to
                                                  minimize redundant polling after issuing a command.
                                                  After a program command, the first polling will
                                                  happen after this many number of cycles have elapsed
                                                  and then on polling will happen every int_mon_
                                                  cyccnt cycles. The default values is equal to the default
                                                  value of int_mon_cyccnt. The controller internally
                                                  multiplies the value programmed into this register by
                                                  16 to provide a wider range for polling.


             erase_wait_cnt
                 Wait count value for Erase operation


                        Module Instance                       Base Address                              Register Address
             nandregs                                  0xFFB80000                          0xFFB80040


                   Offset: 0x40
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                 Bit Fields

             31        30       29      28   27   26     25     24       23        22      21    20      19       18         17     16

                                                                Reserved

             15        14       13      12   11   10      9      8           7     6        5    4        3        2         1      0

                                                                     value
                                                                RW 0x1F4




 NAND Flash Controller                                                                                                   Altera Corporation

         Send Feedback
<!-- p.14-46 (pdf 896) -->
                                                                                                                                   cv_5v4
    14-46         int_mon_cyccnt                                                                                                2020.02.28

            erase_wait_cnt Fields

            Bit                     Name                                   Description                             Access      Reset
         15:0        value                       Number of clock cycles after issue of erase operation               RW        0x1F4
                                                 before NAND Flash Controller polls for status. This
                                                 values is of relevance for status polling mode of
                                                 operation and has been provided to minimize
                                                 redundant polling after issuing a command. After a
                                                 erase command, the first polling will happen after this
                                                 many number of cycles have elapsed and then on
                                                 polling will happen every int_mon_cyccnt cycles. The
                                                 default values is equal to the default value of int_
                                                 mon_cyccnt. The controller internally multiplies the
                                                 value programmed into this register by 16 to provide
                                                 a wider range for polling.


            int_mon_cyccnt
                Interrupt monitor cycle count value


                       Module Instance                       Base Address                             Register Address
            nandregs                                  0xFFB80000                         0xFFB80050


                  Offset: 0x50
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                Bit Fields

            31        30       29      28   27   26     25     24       23       22      21    20      19     18          17     16

                                                               Reserved

            15        14       13      12   11   10     9      8           7     6        5    4        3     2           1      0

                                                                   value
                                                               RW 0x1F4



            int_mon_cyccnt Fields

            Bit                     Name                                   Description                             Access      Reset
         15:0        value                       In polling mode, sets the number of cycles Denali                   RW        0x1F4
                                                 Flash Controller must wait before checking the status
                                                 register. This register is only used when R/B pins are
                                                 not available to NAND Flash Controller.


Altera Corporation                                                                                                NAND Flash Controller

                                                                                                                      Send Feedback
<!-- p.14-47 (pdf 897) -->
cv_5v4
2020.02.28                                                                                                    rb_pin_enabled       14-47

             rb_pin_enabled
                Interrupt or polling mode. Ready/Busy pin is enabled from device.


                        Module Instance                           Base Address                          Register Address
             nandregs                                   0xFFB80000                         0xFFB80060


                   Offset: 0x60
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                    Bit Fields

             31        30       29      28   27    26        25     24      23     22      21    20      19        18         17     16

                                                                    Reserved

             15        14       13      12   11    10        9      8        7     6        5    4        3        2          1      0

                                                  Reserved                                              bank3 bank2 bank1          bank0
                                                                                                          RW       RW       RW     RW 0x1
                                                                                                         0x0      0x0      0x0



             rb_pin_enabled Fields

             Bit                     Name                                    Description                                Access     Reset
             3       bank3                         Sets Denali Flash Controller in interrupt pin or                      RW         0x0
                                                   polling mode [list][*]1 - R/B pin enabled for bank 3.
                                                   Interrupt pin mode. [*]0 - R/B pin disabled for bank
                                                   3. Polling mode.[/list]

             2       bank2                         Sets Denali Flash Controller in interrupt pin or                      RW         0x0
                                                   polling mode [list][*]1 - R/B pin enabled for bank 2.
                                                   Interrupt pin mode. [*]0 - R/B pin disabled for bank
                                                   2. Polling mode.[/list]

             1       bank1                         Sets Denali Flash Controller in interrupt pin or                      RW         0x0
                                                   polling mode [list][*]1 - R/B pin enabled for bank 1.
                                                   Interrupt pin mode. [*]0 - R/B pin disabled for bank
                                                   1. Polling mode.[/list]

             0       bank0                         Sets Denali Flash Controller in interrupt pin or                      RW         0x1
                                                   polling mode [list][*]1 - R/B pin enabled for bank 0.
                                                   Interrupt pin mode. [*]0 - R/B pin disabled for bank
                                                   0. Polling mode.[/list]




 NAND Flash Controller                                                                                                    Altera Corporation

         Send Feedback
<!-- p.14-48 (pdf 898) -->
                                                                                                                                   cv_5v4
    14-48         multiplane_operation                                                                                          2020.02.28

            multiplane_operation
               Multiplane transfer mode. Pipelined read, copyback, erase and program commands are transfered in
               multiplane mode


                       Module Instance                         Base Address                           Register Address
            nandregs                                  0xFFB80000                         0xFFB80070


                  Offset: 0x70
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                  Bit Fields

            31        30       29      28   27   26     25        24      23     22      21    20      19     18          17     16

                                                                  Reserved

            15        14       13      12   11   10      9        8        7     6        5    4        3     2           1      0

                                                             Reserved                                                           flag
                                                                                                                               RW 0x0



            multiplane_operation Fields

            Bit                     Name                                   Description                             Access      Reset
            0        flag                        [list][*]1 - Multiplane operation enabled [*]0 -                    RW         0x0
                                                 Multiplane operation disabled[/list]


            multiplane_read_enable
               Device supports multiplane read command sequence


                       Module Instance                         Base Address                           Register Address
            nandregs                                  0xFFB80000                         0xFFB80080


                  Offset: 0x80
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.




Altera Corporation                                                                                                NAND Flash Controller

                                                                                                                      Send Feedback
<!-- p.14-49 (pdf 899) -->
cv_5v4
2020.02.28                                                                                             copyback_disable       14-49

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                  Reserved

             15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                             Reserved                                                          flag
                                                                                                                              RW 0x0



             multiplane_read_enable Fields

             Bit                     Name                                  Description                             Access     Reset
             0       flag                         Certain devices support dedicated multiplane read                 RW         0x0
                                                  command sequences to read data in the same fashion
                                                  as is written with multiplane program commands.
                                                  This bit set should be set for the above devices. When
                                                  not set, pipeline reads in multiplane mode will still
                                                  happen in the order of multiplane writes, though
                                                  normal read command sequences will be issued to the
                                                  device. [list][*]1 - Device supports multiplane read
                                                  sequence [*]0 - Device does not support multiplane
                                                  read sequence[/list]


             copyback_disable
                Device does not support copyback command sequence


                        Module Instance                        Base Address                           Register Address
             nandregs                                  0xFFB80000                        0xFFB80090


                   Offset: 0x90
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                  Reserved

             15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                             Reserved                                                          flag
                                                                                                                              RW 0x0




 NAND Flash Controller                                                                                               Altera Corporation

         Send Feedback
<!-- p.14-50 (pdf 900) -->
                                                                                                                                   cv_5v4
    14-50         cache_write_enable                                                                                            2020.02.28

            copyback_disable Fields

            Bit                     Name                                   Description                             Access      Reset
            0        flag                        [list][*]1 - Copyback disabled [*]0 - Copyback                      RW         0x0
                                                 enabled[/list]


            cache_write_enable
               Device supports cache write command sequence


                       Module Instance                         Base Address                           Register Address
            nandregs                                  0xFFB80000                         0xFFB800A0


                  Offset: 0xA0
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                  Bit Fields

            31        30       29      28   27   26     25        24      23     22      21    20      19     18          17     16

                                                                  Reserved

            15        14       13      12   11   10      9        8        7     6        5    4        3     2           1      0

                                                             Reserved                                                           flag
                                                                                                                               RW 0x0



            cache_write_enable Fields

            Bit                     Name                                   Description                             Access      Reset
            0        flag                        [list][*]1 - Cache write supported [*]0 - Cache write               RW         0x0
                                                 not supported[/list]


            cache_read_enable
               Device supports cache read command sequence


                       Module Instance                         Base Address                           Register Address
            nandregs                                  0xFFB80000                         0xFFB800B0


                  Offset: 0xB0



Altera Corporation                                                                                                NAND Flash Controller

                                                                                                                      Send Feedback
<!-- p.14-51 (pdf 901) -->
cv_5v4
2020.02.28                                                                                                      prefetch_mode        14-51

                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                      Bit Fields

             31        30       29      28     27    26      25       24      23     22      21    20      19       18         17      16

                                                                      Reserved

             15        14       13      12     11    10      9        8        7     6        5    4        3       2          1       0

                                                                 Reserved                                                            flag
                                                                                                                                    RW 0x0



             cache_read_enable Fields

             Bit                     Name                                      Description                               Access     Reset
             0       flag                           [list][*]1 - Cache read supported [*]0 - Cache read                   RW          0x0
                                                    not supported[/list]


             prefetch_mode
                 Enables read data prefetching to faster performance


                        Module Instance                            Base Address                           Register Address
             nandregs                                     0xFFB80000                         0xFFB800C0


                   Offset: 0xC0
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                      Bit Fields

             31        30       29      28     27    26      25       24      23     22      21    20      19       18         17      16

                                                                      Reserved

             15        14       13      12     11    10      9        8        7     6        5    4        3       2          1       0

                                             prefetch_burst_length                                               Reserved           prefetch
                                                                                                                                       _en
                                                    RW 0x0
                                                                                                                                    RW 0x1




 NAND Flash Controller                                                                                                      Altera Corporation

         Send Feedback
<!-- p.14-52 (pdf 902) -->
                                                                                                                                   cv_5v4
    14-52         chip_enable_dont_care                                                                                         2020.02.28

            prefetch_mode Fields

            Bit                     Name                                   Description                             Access      Reset
         15:4        prefetch_burst_length       If prefetch_en is set and prefetch_burst_length is set              RW         0x0
                                                 to ZERO, the controller will start prefetching data
                                                 only after the receiving the first Map01 read
                                                 command for the page. If prefetch_en is set and
                                                 prefetch_burst_length is set to a non-ZERO, valid
                                                 value, the controller will start prefetching data
                                                 corresponding to this value even before the first
                                                 Map01 for the current page has been received. The
                                                 value written here should be in bytes.

            0        prefetch_en                 Enable prefetch of Data                                             RW         0x1



            chip_enable_dont_care
                Device can work in the chip enable dont care mode


                       Module Instance                         Base Address                           Register Address
            nandregs                                  0xFFB80000                         0xFFB800D0


                  Offset: 0xD0
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                  Bit Fields

            31        30       29      28   27   26     25        24      23     22      21    20      19     18          17     16

                                                                  Reserved

            15        14       13      12   11   10      9        8        7     6        5    4        3     2           1      0

                                                             Reserved                                                           flag
                                                                                                                               RW 0x0



            chip_enable_dont_care Fields

            Bit                     Name                                   Description                             Access      Reset
            0        flag                        Controller can interleave commands between banks                    RW         0x0
                                                 when this feature is enabled. [list][*]1 - Device in
                                                 dont care mode [*]0 - Device cares for chip enable[/
                                                 list]



Altera Corporation                                                                                                NAND Flash Controller

                                                                                                                      Send Feedback
<!-- p.14-53 (pdf 903) -->
cv_5v4
2020.02.28                                                                                                   ecc_enable       14-53

             ecc_enable
                Enable controller ECC check bit generation and correction


                        Module Instance                        Base Address                           Register Address
             nandregs                                  0xFFB80000                        0xFFB800E0


                   Offset: 0xE0
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                  Reserved

             15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                             Reserved                                                          flag
                                                                                                                              RW 0x1



             ecc_enable Fields

             Bit                     Name                                  Description                             Access     Reset
             0       flag                         Enables or disables controller ECC capabilities. When             RW         0x1
                                                  enabled, controller calculates ECC check-bits and
                                                  writes them onto device on program operation. On
                                                  page reads, check-bits are recomputed and errors
                                                  reported, if any, after comparing with stored check-
                                                  bits. When disabled, controller does not compute
                                                  check-bits. [list][*]1 - ECC Enabled [*]0 - ECC
                                                  disabled[/list]


             global_int_enable
                Global Interrupt enable and Error/Timeout disable.


                        Module Instance                        Base Address                           Register Address
             nandregs                                  0xFFB80000                        0xFFB800F0


                   Offset: 0xF0
                   Access: RW



 NAND Flash Controller                                                                                               Altera Corporation

         Send Feedback
<!-- p.14-54 (pdf 904) -->
                                                                                                                                   cv_5v4
    14-54         twhr2_and_we_2_re                                                                                             2020.02.28

                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                Bit Fields

            31        30       29      28   27   26     25      24      23      22      21    20      19      18          17     16

                                                                Reserved

            15        14       13      12   11   10      9      8        7      6        5     4       3      2           1      0

                                Reserved                      error          Reserved        timeo         Reserved             flag
                                                              _rpt_                           ut_
                                                                                                                               RW 0x0
                                                              disab                          disab
                                                                le                             le
                                                                RW                             RW
                                                               0x0                            0x0



            global_int_enable Fields

            Bit                     Name                                 Description                               Access      Reset
            8        error_rpt_disable           Command and ECC uncorrectable failures will not be                  RW         0x0
                                                 reported when this bit is set

            4        timeout_disable             Watchdog timer logic will be de-activated when this                 RW         0x0
                                                 bit is set.

            0        flag                        Host will receive an interrupt only when this bit is set.           RW         0x0



            twhr2_and_we_2_re



                      Module Instance                        Base Address                            Register Address
            nandregs                                  0xFFB80000                        0xFFB80100


                  Offset: 0x100
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.




Altera Corporation                                                                                                NAND Flash Controller

                                                                                                                      Send Feedback
<!-- p.14-55 (pdf 905) -->
cv_5v4
2020.02.28                                                                                   tcwaw_and_addr_2_data            14-55

                                                                Bit Fields

             31         30      29      28   27   26     25     24      23     22      21    20      19      18          17     16

                                                                Reserved

             15         14      13      12   11   10     9      8        7     6        5    4        3       2          1      0

             Reserved                         twhr2                     Reserved                          we_2_re
                                             RW 0x14                                                      RW 0x32



             twhr2_and_we_2_re Fields

             Bit                     Name                                Description                              Access      Reset
         13:8        twhr2                        Signifies the number of controller clocks that should             RW        0x14
                                                  be introduced between the last command of a random
                                                  data output command to the start of the data transfer.

             5:0     we_2_re                      Signifies the number of bus interface nand_mp_clk                 RW        0x32
                                                  clocks that should be introduced between write
                                                  enable going high to read enable going low. The
                                                  number of clocks is the function of device parameter
                                                  Twhr and controller clock frequency.


             tcwaw_and_addr_2_data



                        Module Instance                       Base Address                          Register Address
             nandregs                                  0xFFB80000                      0xFFB80110


                   Offset: 0x110
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                Bit Fields

             31         30      29      28   27   26     25     24      23     22      21    20      19      18          17     16

                                                                Reserved

             15         14      13      12   11   10     9      8        7     6        5    4        3       2          1      0

             Reserved                         tcwaw                     Reserved                      addr_2_data
                                             RW 0x14                                                      RW 0x32




 NAND Flash Controller                                                                                              Altera Corporation

         Send Feedback
<!-- p.14-56 (pdf 906) -->
                                                                                                                                        cv_5v4
    14-56         re_2_we                                                                                                            2020.02.28

            tcwaw_and_addr_2_data Fields

            Bit                     Name                                      Description                               Access      Reset
         13:8        tcwaw                         Signifies the number of controller clocks that should                  RW        0x14
                                                   be introduced between the command cycle of a
                                                   random data input command to the address cycle of
                                                   the random data input command.

            5:0      addr_2_data                   Signifies the number of bus interface nand_mp_clk                      RW        0x32
                                                   clocks that should be introduced between address
                                                   latch enable going low to write enable going low. The
                                                   number of clocks is the function of device parameter
                                                   Tadl and controller clock frequency.


            re_2_we
                Timing parameter between re high to we low (Trhw)


                      Module Instance                              Base Address                          Register Address
            nandregs                                        0xFFB80000                      0xFFB80120


                  Offset: 0x120
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                     Bit Fields

            31        30       29      28    27        26     25     24      23     22      21    20      19      18           17     16

                                                                     Reserved

            15        14       13      12    11        10     9      8        7     6        5    4        3       2           1      0

                                            Reserved                                                            value
                                                                                                               RW 0x32



            re_2_we Fields

            Bit                     Name                                      Description                               Access      Reset
            5:0      value                         Signifies the number of bus interface nand_mp_clk                      RW        0x32
                                                   clocks that should be introduced between read enable
                                                   going high to write enable going low. The number of
                                                   clocks is the function of device parameter Trhw and
                                                   controller clock frequency.



Altera Corporation                                                                                                     NAND Flash Controller

                                                                                                                           Send Feedback
<!-- p.14-57 (pdf 907) -->
cv_5v4
2020.02.28                                                                                                           acc_clks     14-57

             acc_clks
                Timing parameter from read enable going low to capture read data


                       Module Instance                            Base Address                          Register Address
             nandregs                                   0xFFB80000                         0xFFB80130


                   Offset: 0x130
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                    Bit Fields

             31        30       29      28   27    26        25     24      23     22      21    20      19     18          17      16

                                                                    Reserved

             15        14       13      12   11    10        9      8        7     6        5    4        3     2           1       0

                                                  Reserved                                                             value
                                                                                                                      RW 0x0



             acc_clks Fields

             Bit                     Name                                    Description                             Access      Reset
             3:0     value                         Signifies the number of bus interface nand_mp_clk                   RW         0x0
                                                   clock cycles, controller should wait from read enable
                                                   going low to sending out a strobe of nand_mp_clk for
                                                   capturing of incoming data.


             number_of_planes
                Number of planes in the device


                       Module Instance                            Base Address                          Register Address
             nandregs                                   0xFFB80000                         0xFFB80140


                   Offset: 0x140
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.




 NAND Flash Controller                                                                                                   Altera Corporation

         Send Feedback
<!-- p.14-58 (pdf 908) -->
                                                                                                                                       cv_5v4
    14-58         pages_per_block                                                                                                   2020.02.28

                                                                Bit Fields

            31        30       29      28   27   26     25      24      23        22      21    20      19     18          17        16

                                                                Reserved

            15        14       13      12   11   10      9      8           7     6        5    4        3     2           1         0

                                                   Reserved                                                                value
                                                                                                                        RW 0x0



            number_of_planes Fields

            Bit                     Name                                    Description                             Access         Reset
            2:0      value                       Controller will read Electronic Signature of devices                 RW            0x0
                                                 and populate this field as the number of planes
                                                 information is present in the signature. For 512B
                                                 device, this information needs to be programmed by
                                                 software. Software could also choose to override the
                                                 populated value. The values in the fields should be as
                                                 follows[list] [*]3'h0 - Monoplane device [*]3'h1 - Two
                                                 plane device [*]3'h3 - 4 plane device [*]3'h7 - 8 plane
                                                 device [*]All other values - Reserved[/list]


            pages_per_block
               Number of pages in a block


                      Module Instance                         Base Address                             Register Address
            nandregs                                  0xFFB80000                          0xFFB80150


                  Offset: 0x150
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                Bit Fields

            31        30       29      28   27   26     25      24      23        22      21    20      19     18          17        16

                                                                Reserved

            15        14       13      12   11   10      9      8           7     6        5    4        3     2           1         0

                                                                    value
                                                                 RW 0x0




Altera Corporation                                                                                                 NAND Flash Controller

                                                                                                                       Send Feedback
<!-- p.14-59 (pdf 909) -->
cv_5v4
2020.02.28                                                                                                device_width            14-59

             pages_per_block Fields

             Bit                     Name                                  Description                             Access        Reset
         15:0        value                        Controller will read Electronic Signature of devices              RW            0x0
                                                  and populate this field. The PAGE512 field of the
                                                  System Manager NANDGRP_BOOTSTRAP register
                                                  will determine the value of this field to be of 32.
                                                  Software could also choose to override the populated
                                                  value.


             device_width
                I/O width of attached devices


                       Module Instance                                  Base Address                         Register Address
             nandregs                                  0xFFB80000                                    0xFFB80160


                   Offset: 0x160
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21   20     19       18         17        16

                                                                  Reserved

             15        14       13      12   11   10      9       8        7     6       5    4      3        2          1            0

                                                       Reserved                                                               value
                                                                                                                              RW 0x3



             device_width Fields

             Bit                     Name                                  Description                             Access        Reset
             1:0     value                        Controller will read Electronic Signature of devices              RW            0x3
                                                  and populate this field. After reset, this field must be
                                                  set to 0, indicating an 8-bit device.


             device_main_area_size
                Page main area size of device in bytes




 NAND Flash Controller                                                                                               Altera Corporation

         Send Feedback
<!-- p.14-60 (pdf 910) -->
                                                                                                                                    cv_5v4
    14-60         device_spare_area_size                                                                                         2020.02.28

                       Module Instance                        Base Address                             Register Address
            nandregs                                  0xFFB80000                          0xFFB80170


                  Offset: 0x170
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                Bit Fields

            31        30       29      28   27   26      25     24      23        22      21    20      19     18          17     16

                                                                Reserved

            15        14       13      12   11   10      9      8           7     6        5    4        3     2           1      0

                                                                    value
                                                                 RW 0x0



            device_main_area_size Fields

            Bit                     Name                                    Description                             Access      Reset
         15:0        value                       Controller will read Electronic Signature of devices                 RW         0x0
                                                 and populate this field. The PAGE512 field of the
                                                 System Manager NANDGRP_BOOTSTRAP register
                                                 will determine the value of this field to be 512.
                                                 Software could also choose to override the populated
                                                 value.


            device_spare_area_size
               Page spare area size of device in bytes


                       Module Instance                        Base Address                             Register Address
            nandregs                                  0xFFB80000                          0xFFB80180


                  Offset: 0x180
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.




Altera Corporation                                                                                                 NAND Flash Controller

                                                                                                                       Send Feedback
<!-- p.14-61 (pdf 911) -->
cv_5v4
2020.02.28                                                                                             two_row_addr_cycles       14-61

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23        22      21    20      19     18         17     16

                                                                  Reserved

             15        14       13      12   11   10     9        8           7     6        5    4        3     2          1      0

                                                                      value
                                                                   RW 0x0



             device_spare_area_size Fields

             Bit                     Name                                     Description                             Access     Reset
         15:0        value                        Controller will read Electronic Signature of devices                 RW         0x0
                                                  and populate this field. The PAGE512 field of the
                                                  System Manager NANDGRP_BOOTSTRAP register
                                                  will determine the value of this field to be 16.
                                                  Software could also choose to override the populated
                                                  value.


             two_row_addr_cycles
                Attached device has only 2 ROW address cycles


                       Module Instance                         Base Address                              Register Address
             nandregs                                  0xFFB80000                           0xFFB80190


                   Offset: 0x190
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23        22      21    20      19     18         17     16

                                                                  Reserved

             15        14       13      12   11   10     9        8           7     6        5    4        3     2          1      0

                                                             Reserved                                                             flag
                                                                                                                                 RW 0x0




 NAND Flash Controller                                                                                                  Altera Corporation

         Send Feedback
<!-- p.14-62 (pdf 912) -->
                                                                                                                                    cv_5v4
    14-62         multiplane_addr_restrict                                                                                       2020.02.28

            two_row_addr_cycles Fields

            Bit                     Name                                    Description                             Access      Reset
            0        flag                         This flag must be set for devices which allow for 2                 RW         0x0
                                                  ROW address cycles instead of the usual 3. Alterna‐
                                                  tively, the TWOROWADDR field of the System
                                                  Manager NANDGRP_BOOTSTRAP register when
                                                  asserted will set this flag.


            multiplane_addr_restrict
               Address restriction for multiplane commands


                       Module Instance                          Base Address                           Register Address
            nandregs                                   0xFFB80000                         0xFFB801A0


                  Offset: 0x1A0
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                   Bit Fields

            31        30       29      28    27   26     25        24      23     22      21    20      19     18          17     16

                                                                   Reserved

            15        14       13      12    11   10      9        8        7     6        5    4        3     2           1      0

                                                              Reserved                                                           flag
                                                                                                                                RW 0x0



            multiplane_addr_restrict Fields

            Bit                     Name                                    Description                             Access      Reset
            0        flag                         This flag must be set for devices which require that                RW         0x0
                                                  during multiplane operations all but the address for
                                                  the last plane should have their address cycles tied
                                                  low. The last plane address cycles has proper values.
                                                  This ensures multiplane address restrictions in the
                                                  device.


            ecc_correction
               Correction capability required



Altera Corporation                                                                                                 NAND Flash Controller

                                                                                                                       Send Feedback
<!-- p.14-63 (pdf 913) -->
cv_5v4
2020.02.28                                                                                                       read_mode         14-63

                       Module Instance                             Base Address                          Register Address
             nandregs                                       0xFFB80000                      0xFFB801B0


                   Offset: 0x1B0
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                     Bit Fields

             31        30       29      28       27   26      25     24      23     22      21    20       19     18         17      16

                                                                     Reserved

             15        14       13      12       11   10      9      8        7     6        5    4         3     2          1       0

                                      Reserved                                                          value
                                                                                                        RW 0x8



             ecc_correction Fields

             Bit                     Name                                     Description                              Access     Reset
             7:0     value                            The required correction capability can be a number                RW         0x8
                                                      less than the configured error correction capability. A
                                                      smaller correction capability will lead to lesser
                                                      number of ECC check-bits being written per ECC
                                                      sector.


             read_mode
                The type of read sequence that the controller will follow for pipe read commands.


                   Module Instance                         Base Address                                Register Address
             nandregs                            0xFFB80000                        0xFFB801C0


                   Offset: 0x1C0
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.




 NAND Flash Controller                                                                                                    Altera Corporation

         Send Feedback
<!-- p.14-64 (pdf 914) -->
                                                                                                           cv_5v4
    14-64      read_mode                                                                                2020.02.28

                                                     Bit Fields

        31      30    29   28   27   26    25   24         23     22   21   20   19   18        17       16

                                                     Reserved

        15      14    13   12   11   10     9   8           7     6    5    4    3    2         1         0

                                     Reserved                                               value
                                                                                            RW 0x0




Altera Corporation                                                                         NAND Flash Controller

                                                                                               Send Feedback
<!-- p.14-65 (pdf 915) -->
cv_5v4
2020.02.28                                                                                  read_mode     14-65

             read_mode Fields

         Bit             Name                          Description                            Access     Reset
        3:0     value           The values in the field should be as follows:                   RW        0x0

                                • 4'h0 - This value informs the controller that the pipe
                                  read sequence to follow is of a normal read. For 512
                                  byte page devices, Normal read sequence is, C00,
                                  Address, Data, ..... For devices with page size greater
                                  that 512 bytes, the sequence is, C00, Address, C30,
                                  Data.....
                                • 4'h1 - This value informs the controller that the pipe
                                  read sequence to follow is of a Cache Read with the
                                  following sequence, C00, Address, C30, C31, Data,
                                  C31, Data, ....., C3F, Data.
                                • 4'h2 - This value informs the controller that the pipe
                                  read sequence to follow is of a Cache Read with the
                                  following sequence, C00, Address, C31, Data,
                                  Data, ....., C34.
                                • 4'h3 - This value informs the controller that the pipe
                                  read sequence to follow is of a 'N' Plane Read with
                                  the following sequence, C00, Address, C00, Address,
                                  C30, Data, C06, Address, CE0, Data.....
                                • 4'h4 - This value informs the controller that the pipe
                                  read sequence to follow is of a 'N' Plane Read with
                                  the following sequence, C60, Address, C60, Address,
                                  C30, C00, Address, C05, Address, CE0, Data, C00,
                                  Address, C05, Address, CE0, Data.....
                                • 4'h5 - This value informs the controller that the pipe
                                  read sequence to follow is of a 'N' Plane Cache Read
                                  with the following sequence, C60, Address, C60,
                                  Address, C30, C31, C00, Address, C05, Address,
                                  CE0, Data, C00, Address, C05, Address, CE0,
                                  Data, ....., C3F, C00, Address, C05, Address, CE0,
                                  Data, C00, Address, C05, Address, CE0, Data
                                • 4'h6 - This value informs the controller that the pipe
                                  read sequence to follow is of a 'N' Plane Read with
                                  the following sequence, C00, Address, C32, .., C00,
                                  Address, C30, C06, Address, CE0, Data, C06,
                                  Address, CE0, Data,....
                                • 4'h7 - This value informs the controller that the pipe
                                  read sequence to follow is of a 'N' Plane Cache Read
                                  with the following sequence, C00, Address, C32,...,
                                  C00, Address, C30, C31,C06, Address, CE0, Data,
                                  C31, C06, Address, CE0, Data, C3F, C06, Address,
                                  CE0, Data....
                                • 4'h8 - This value informs the controller that the pipe
                                  read sequence to follow is of a 'N' Plane Cache Read
                                  with the following sequence, C60, Address, C60,
                                  Address, C33, C31, C00, Address, C05, Address,
                                  CE0, Data, C00, Address, C05, Address, CE0,
                                  Data, ....., C3F, C00, Address, C05, Address, CE0,
                                  Data, C00, Address, C05, Address, CE0, Data
 NAND Flash Controller          • [*]4'h9 - 4'h15 - Reserved.                                    Altera Corporation

         Send Feedback          indicates that the previous sequence is repeated till the
                                last page.
<!-- p.14-66 (pdf 916) -->
                                                                                                                                 cv_5v4
    14-66        write_mode                                                                                                   2020.02.28

             write_mode
                 The type of write sequence that the controller will follow for pipe write commands.


                 Module Instance                    Base Address                                  Register Address
             nandregs                       0xFFB80000                          0xFFB801D0


                 Offset: 0x1D0
                 Access: RW
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.

                                                                  Bit Fields

        31        30     29      28    27      26     25     24         23     22      21    20      19     18          17     16

                                                                  Reserved

        15        14     13      12    11      10     9      8           7     6       5      4       3      2          1       0

                                              Reserved                                                            value
                                                                                                                  RW 0x0



             write_mode Fields

        Bit                   Name                                       Description                             Access      Reset
        3:0     value                         The values in the field should be as follows:                        RW         0x0

                                              • 4'h0 - This value informs the controller that the pipe
                                                write sequence to follow is of a normal write with
                                                the following sequence, C80, Address, Data, C10.....
                                              • 4'h1 - This value informs the controller that the pipe
                                                write sequence to follow is of a Cache Program with
                                                the following sequence, C80, Address, Data,
                                                C15, ....., C80, Address, Data, C10.
                                              • 4'h2 - This value informs the controller that the pipe
                                                write sequence to follow is of a Two/Four Plane
                                                Program with the following sequence, C80, Address,
                                                Data, C11, C81, Address, Data, C10.....
                                              • 4'h3 - This value informs the controller that the pipe
                                                write sequence to follow is of a 'N' Plane Program
                                                with the following sequence, C80, Address, Data,
                                                C11, C80, Address, Data, C10.....




Altera Corporation                                                                                               NAND Flash Controller

                                                                                                                     Send Feedback
<!-- p.14-67 (pdf 917) -->
cv_5v4
2020.02.28                                                                                                  copyback_mode        14-67

         Bit                   Name                                        Description                               Access     Reset

                                               • 4'h4 - This value informs the controller that the pipe
                                                 write sequence to follow is of a 'N' Plane Cache
                                                 Program with the following sequence, C80, Address,
                                                 Data, C11, C80, Address, Data, C15.....C80, Address,
                                                 Data, C11, C80, Address, Data, C10.
                                               • 4'h5 - This value informs the controller that the pipe
                                                 write sequence to follow is of a 'N' Plane Cache
                                                 Program with the following sequence, C80, Address,
                                                 Data, C11, C81, Address, Data, C15.....C80, Address,
                                                 Data, C11, C81, Address, Data, C10.
                                               • 4'h6 - 4'h15 - Reserved.
                                               ..... indicates that the previous sequence is repeated till
                                               the last page.


              copyback_mode
                 The type of copyback sequence that the controller will follow.


                  Module Instance                    Base Address                                   Register Address
              nandregs                       0xFFB80000                           0xFFB801E0


                  Offset: 0x1E0
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                    Bit Fields

         31        30     29      28    27      26     25      24         23     22      21    20      19       18         17     16

                                                                    Reserved

         15        14     13      12    11      10     9       8           7     6       5     4        3       2          1       0

                                               Reserved                                                               value
                                                                                                                     RW 0x0



              copyback_mode Fields

         Bit                   Name                                        Description                               Access     Reset
        3:0      value                         The values in the field should be as follows                           RW         0x0




 NAND Flash Controller                                                                                                  Altera Corporation

         Send Feedback
<!-- p.14-68 (pdf 918) -->
                                                                                                                    cv_5v4
    14-68      rdwr_en_lo_cnt                                                                                    2020.02.28

        Bit                 Name                                Description                          Access     Reset

                                          • 4'h0 - This value informs the controller that the
                                            copyback sequence to follow is, C00, Address, C35,
                                            C85, Address, C10
                                          • 4'h1 - This value informs the controller that the
                                            copyback sequence to follow is, C00, Address, C30,
                                            C8C, Address, C10
                                          • 4'h2 - This value informs the controller that the
                                            copyback sequence to follow is, C00, Address, C8A,
                                            Address, C10
                                          • 4'h3 - This value informs the controller that the
                                            copyback sequence to follow is of a four plane
                                            copyback sequence, C00, Address, C03, Address,
                                            C03, Address, C03, Address, C8A, Address, C11,
                                            C8A, Address, C11, C8A, Address, C11, C8A,
                                            Address, C10.
                                          • 4'h4 - This value informs the controller that the
                                            copyback sequence to follow is of a two plane
                                            copyback sequence, C00, Address, C35, C00,
                                            Address, C35, C85, Address, C11, C81, Address,
                                            C10.
                                          • 4'h5 - This value informs the controller that the
                                            copyback sequence to follow is of a two plane
                                            copyback sequence, C60, Address, C60, Address,
                                            C35, C85, Address, C11, C81, Address, C10.
                                          • 4'h6 - This value informs the controller that the
                                            copyback sequence to follow is of a two plane
                                            copyback sequence, C00, Address, C00, Address,
                                            C35, C85, Address, C11, C80, Address, C10.
                                          • 4'h7 - This value informs the controller that the
                                            copyback sequence to follow is of a two plane
                                            copyback sequence, C60, Address, C60, Address,
                                            C30, C8C, Address, C11, C8C, Address, C10.
                                          • 4'h8 - 4'h15 - Reserved.


            rdwr_en_lo_cnt
               Read/Write Enable low pulse width


                     Module Instance                    Base Address                       Register Address
            nandregs                               0xFFB80000                 0xFFB801F0


               Offset: 0x1F0
               Access: RW
               Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                          software or hardware. Any area of the memory map that is not explicitly defined as a register
                          space or accessible memory is considered reserved.



Altera Corporation                                                                                  NAND Flash Controller

                                                                                                         Send Feedback
<!-- p.14-69 (pdf 919) -->
cv_5v4
2020.02.28                                                                                                  rdwr_en_hi_cnt       14-69

                                                                  Bit Fields

             31        30       29      28   27    26      25     24      23     22      21    20      19        18         17     16

                                                                  Reserved

             15        14       13      12   11    10      9      8        7     6        5    4        3        2          1      0

                                              Reserved                                                           value
                                                                                                                RW 0x12



             rdwr_en_lo_cnt Fields

             Bit                     Name                                  Description                                Access     Reset
             4:0     value                        Number of nand_mp_clk cycles that read or write                      RW        0x12
                                                  enable will kept low to meet the min Trp/Twp
                                                  parameter of the device. The value in this register plus
                                                  rdwr_en_hi_cnt register value should meet the min
                                                  cycle time of the device connected. The default value
                                                  is calculated assuming the max nand_mp_clk time
                                                  period of 4ns to work with ONFI Mode 0 mode of
                                                  100ns device cycle time. This assumes a 1x/4x
                                                  clocking scheme.


             rdwr_en_hi_cnt
                Read/Write Enable high pulse width


                       Module Instance                          Base Address                          Register Address
             nandregs                                    0xFFB80000                      0xFFB80200


                   Offset: 0x200
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30       29      28   27    26      25     24      23     22      21    20      19        18         17     16

                                                                  Reserved

             15        14       13      12   11    10      9      8        7     6        5    4        3        2          1      0

                                              Reserved                                                           value
                                                                                                                RW 0xC




 NAND Flash Controller                                                                                                  Altera Corporation

         Send Feedback
<!-- p.14-70 (pdf 920) -->
                                                                                                                                    cv_5v4
    14-70         max_rd_delay                                                                                                   2020.02.28

            rdwr_en_hi_cnt Fields

            Bit                     Name                                    Description                             Access      Reset
            4:0      value                        Number of nand_mp_clk cycles that read or write                     RW         0xC
                                                  enable will kept high to meet the min Treh/Tweh
                                                  parameter of the device. The value in this register plus
                                                  rdwr_en_lo_cnt register value should meet the min
                                                  cycle time of the device connected. The default value
                                                  is calculated assuming the max nand_mp_clk time
                                                  period of 4ns to work with ONFI Mode 0 mode of
                                                  100ns device cycle time. This assumes a 1x/4x
                                                  clocking scheme.


            max_rd_delay
               Max round trip read data delay for data capture


                      Module Instance                            Base Address                          Register Address
            nandregs                                   0xFFB80000                         0xFFB80210


                  Offset: 0x210
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                   Bit Fields

            31        30       29      28   27    26        25     24      23     22      21    20      19     18          17     16

                                                                   Reserved

            15        14       13      12   11    10        9      8        7     6        5    4        3     2           1      0

                                                 Reserved                                                            value
                                                                                                                    RW 0x0



            max_rd_delay Fields

            Bit                     Name                                    Description                             Access      Reset
            3:0      value                        Number of nand_mp_clk cycles after generation of                    RW         0x0
                                                  feedback nand_mp_clk pulse when it is safe to
                                                  synchronize received data to nand_mp_clk domain.
                                                  Data should have been registered with nand_mp_clk
                                                  and stable by the time max_rd_delay cycles has
                                                  elapsed. A default value of zero will mean a value of
                                                  nand_mp_clk multiple minus one.


Altera Corporation                                                                                                 NAND Flash Controller

                                                                                                                       Send Feedback
<!-- p.14-71 (pdf 921) -->
cv_5v4
2020.02.28                                                                                                  cs_setup_cnt      14-71

             cs_setup_cnt
                 Chip select setup time


                       Module Instance                                  Base Address                         Register Address
             nandregs                                    0xFFB80000                                    0xFFB80220


                   Offset: 0x220
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30       29      28   27    26      25     24      23     22      21    20      19     18         17     16

                                                                  Reserved

             15        14       13      12   11    10      9      8        7     6        5    4        3      2         1      0

                                              Reserved                                                         value
                                                                                                              RW 0x3



             cs_setup_cnt Fields

             Bit                     Name                                  Description                             Access     Reset
             4:0     value                        Number of nand_mp_clk cycles required for meeting                 RW         0x3
                                                  chip select setup time. This register refers to device
                                                  timing parameter Tcs. The value in this registers
                                                  reflects the extra setup cycles for chip select before
                                                  read/write enable signal is set low. The default value is
                                                  calculated for ONFI Timing mode 0 Tcs = 70ns and
                                                  maximum nand_mp_clk period of 4ns for 1x/4x clock
                                                  multiple for 16ns cycle time device.


             spare_area_skip_bytes
                Spare area skip bytes


                       Module Instance                          Base Address                          Register Address
             nandregs                                    0xFFB80000                      0xFFB80230


                   Offset: 0x230
                   Access: RW



 NAND Flash Controller                                                                                               Altera Corporation

         Send Feedback
<!-- p.14-72 (pdf 922) -->
                                                                                                                                       cv_5v4
    14-72         spare_area_marker                                                                                                 2020.02.28

                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                     Bit Fields

            31        30       29      28    27        26     25     24      23     22      21    20      19      18          17     16

                                                                     Reserved

            15        14       13      12    11        10     9      8        7     6        5    4        3      2           1      0

                                            Reserved                                                           value
                                                                                                               RW 0x0



            spare_area_skip_bytes Fields

            Bit                     Name                                      Description                              Access      Reset
            5:0      value                         Number of bytes to skip from start of spare area                      RW         0x0
                                                   before last ECC sector data starts. The bytes will be
                                                   written with the value programmed in the spare_
                                                   area_marker register. This register could be
                                                   potentially used to preserve the bad block marker in
                                                   the spare area by marking it good. The default value is
                                                   zero which means no bytes will be skipped and last
                                                   ECC sector will start from the beginning of spare
                                                   area.


            spare_area_marker
               Spare area marker value


                      Module Instance                              Base Address                          Register Address
            nandregs                                        0xFFB80000                      0xFFB80240


                  Offset: 0x240
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.




Altera Corporation                                                                                                    NAND Flash Controller

                                                                                                                          Send Feedback
<!-- p.14-73 (pdf 923) -->
cv_5v4
2020.02.28                                                                                              devices_connected           14-73

                                                                 Bit Fields

             31        30       29      28   27   26     25      24      23        22      21    20      19     18         17        16

                                                                 Reserved

             15        14       13      12   11   10      9      8           7     6        5    4        3     2          1         0

                                                                     value
                                                                RW 0xFFFF



             spare_area_marker Fields

             Bit                     Name                                    Description                             Access        Reset
         15:0        value                        The value that will be written in the spare area skip               RW           0xFFFF
                                                  bytes. This value will be used by controller while in
                                                  the MAIN mode of data transfer. Only the least-
                                                  significant 8 bits of the field value are used.


             devices_connected
                Number of Devices connected on one bank


                       Module Instance                         Base Address                             Register Address
             nandregs                                  0xFFB80000                          0xFFB80250


                   Offset: 0x250
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                 Bit Fields

             31        30       29      28   27   26     25      24      23        22      21    20      19     18         17        16

                                                                 Reserved

             15        14       13      12   11   10      9      8           7     6        5    4        3     2          1         0

                                                    Reserved                                                               value
                                                                                                                        RW 0x0




 NAND Flash Controller                                                                                                 Altera Corporation

         Send Feedback
<!-- p.14-74 (pdf 924) -->
                                                                                                                                     cv_5v4
    14-74         die_mask                                                                                                        2020.02.28

            devices_connected Fields

            Bit                     Name                                     Description                             Access      Reset
            2:0      value                           Indicates the number of devices connected to a bank.              RW         0x0
                                                     At reset, the value loaded is the maximum possible
                                                     devices that could be connected in this configuration.


            die_mask
                Indicates the die differentiator in case of NAND devices with stacked dies.


                      Module Instance                            Base Address                           Register Address
            nandregs                                      0xFFB80000                       0xFFB80260


                  Offset: 0x260
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                    Bit Fields

            31        30       29      28       27   26     25     24       23     22      21    20      19     18          17     16

                                                                   Reserved

            15        14       13      12       11   10      9      8        7     6        5    4        3     2           1      0

                                     Reserved                                                         value
                                                                                                      RW 0x0



            die_mask Fields

            Bit                     Name                                     Description                             Access      Reset
            7:0      value                           The die_mask register information will be used for                RW         0x0
                                                     devices having address restrictions. For example, in
                                                     certain Samsung devices, when the first address in a
                                                     two-plane command is being sent, it is expected that
                                                     the address is all zeros. But if the NAND device
                                                     internally has multiple dies stacked, the die informa‐
                                                     tion (MSB of final row address) has to be sent. The
                                                     value programmed in this register will be used to
                                                     mask the address while sending out the last row
                                                     address.




Altera Corporation                                                                                                  NAND Flash Controller

                                                                                                                        Send Feedback
<!-- p.14-75 (pdf 925) -->
cv_5v4
2020.02.28                                                                                     first_block_of_next_plane       14-75

             first_block_of_next_plane
                  The starting block address of the next plane in a multi plane device.


                       Module Instance                        Base Address                             Register Address
             nandregs                                  0xFFB80000                         0xFFB80270


                   Offset: 0x270
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                 Bit Fields

             31        30       29      28   27   26     25     24       23       22      21    20      19     18         17     16

                                                                Reserved

             15        14       13      12   11   10     9      8           7     6        5    4        3     2          1      0

                                                                    value
                                                                 RW 0x1



             first_block_of_next_plane Fields

             Bit                     Name                                   Description                             Access     Reset
         15:0        value                        This values informs the controller of the plane                    RW         0x1
                                                  structure of the device. In case the device is a multi
                                                  plane device and the value here is 1, the controller
                                                  understands that the next plane starts from Block
                                                  number 1 and in conjunction with the number of
                                                  planes parameter can decide upon the distribution of
                                                  blocks in a plane in the device.


             write_protect
                 This register is used to control the assertion/de-assertion of the WP# pin to the device.


                       Module Instance                        Base Address                             Register Address
             nandregs                                  0xFFB80000                         0xFFB80280


                   Offset: 0x280
                   Access: RW




 NAND Flash Controller                                                                                                Altera Corporation

         Send Feedback
<!-- p.14-76 (pdf 926) -->
                                                                                                                                          cv_5v4
    14-76         re_2_re                                                                                                              2020.02.28

                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                       Bit Fields

            31        30       29      28    27        26     25       24      23     22      21    20      19      18           17     16

                                                                       Reserved

            15        14       13      12    11        10     9        8        7     6        5    4        3       2           1      0

                                                                  Reserved                                                             flag
                                                                                                                                      RW 0x1



            write_protect Fields

            Bit                     Name                                        Description                               Access      Reset
            0        flag                          When the controller is in reset, the WP# pin is always                   RW         0x1
                                                   asserted to the device. Once the reset is removed, the
                                                   WP# is de-asserted. The software will then have to
                                                   come and program this bit to assert/de-assert the
                                                   same. [list][*]1 - Write protect de-assert [*]0 - Write
                                                   protect assert[/list]


            re_2_re
                Timing parameter between re high to re low (Trhz) for the next bank


                       Module Instance                              Base Address                           Register Address
            nandregs                                        0xFFB80000                        0xFFB80290


                  Offset: 0x290
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                       Bit Fields

            31        30       29      28    27        26     25       24      23     22      21    20      19      18           17     16

                                                                       Reserved

            15        14       13      12    11        10     9        8        7     6        5    4        3       2           1      0

                                            Reserved                                                              value
                                                                                                                 RW 0x32




Altera Corporation                                                                                                       NAND Flash Controller

                                                                                                                             Send Feedback
<!-- p.14-77 (pdf 927) -->
cv_5v4
2020.02.28                                                                                                por_reset_count       14-77

             re_2_re Fields

             Bit                     Name                                    Description                             Access     Reset
             5:0     value                        Signifies the number of bus interface nand_mp_clk                   RW        0x32
                                                  clocks that should be introduced between read enable
                                                  going high to a bank to the read enable going low to
                                                  the next bank. The number of clocks is the function of
                                                  device parameter Trhz and controller clock frequency.


             por_reset_count
                The number of cycles the controller waits after reset to issue the first RESET command to the device.


                       Module Instance                        Base Address                              Register Address
             nandregs                                  0xFFB80000                          0xFFB802A0


                   Offset: 0x2A0
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                 Bit Fields

             31        30       29      28   27   26     25     24       23        22      21    20      19     18         17     16

                                                                Reserved

             15        14       13      12   11   10      9      8           7     6        5    4        3     2          1      0

                                                                     value
                                                                RW 0x13B



             por_reset_count Fields

             Bit                     Name                                    Description                             Access     Reset
         15:0        value                        The controller waits for this number of cycles before               RW        0x13B
                                                  issuing the first RESET command to the device. The
                                                  number in this register is multiplied internally by 16
                                                  in the controller to form the final reset wait count.


             watchdog_reset_count
                The number of cycles the controller waits before flagging a watchdog timeout interrupt.




 NAND Flash Controller                                                                                                 Altera Corporation

         Send Feedback
<!-- p.14-78 (pdf 928) -->
                                                                                                                                       cv_5v4
    14-78         Device parameters Register Descriptions                                                                           2020.02.28

                       Module Instance                           Base Address                             Register Address
            nandregs                                     0xFFB80000                          0xFFB802B0


                  Offset: 0x2B0
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                   Bit Fields

            31        30       29      28   27      26      25     24      23        22      21    20      19     18          17     16

                                                                   Reserved

            15        14       13      12   11      10      9      8           7     6        5    4        3     2           1      0

                                                                       value
                                                                  RW 0x5B9A



            watchdog_reset_count Fields

            Bit                     Name                                       Description                             Access      Reset
         15:0        value                         The controller waits for this number of cycles before                 RW        0x5B9A
                                                   issuing a watchdog timeout interrupt. The value in
                                                   this register is multiplied internally by 32 in the
                                                   controller to form the final watchdog counter.


      Device parameters Register Descriptions
                  Controller reads device parameters after initialization and stores in the following registers for software
                  Offset: 0x300

                  manufacturer_id on page 14-79
                  device_id on page 14-80
                  device_param_0 on page 14-80
                  device_param_1 on page 14-81
                  device_param_2 on page 14-82
                  logical_page_data_size on page 14-82
                  Logical page data area size in bytes
                  logical_page_spare_size on page 14-83
                  Logical page data area size in bytes
                  revision on page 14-84
                  Controller revision number



Altera Corporation                                                                                                    NAND Flash Controller

                                                                                                                          Send Feedback
<!-- p.14-79 (pdf 929) -->
cv_5v4
2020.02.28                                                                                         manufacturer_id     14-79

                  onfi_device_features on page 14-84
                  Features supported by the connected ONFI device
                  onfi_optional_commands on page 14-85
                  Optional commands supported by the connected ONFI device
                  onfi_timing_mode on page 14-86
                  Asynchronous Timing modes supported by the connected ONFI device
                  onfi_pgm_cache_timing_mode on page 14-87
                  Asynchronous Program Cache Timing modes supported by the connected ONFI device
                  onfi_device_no_of_luns on page 14-87
                  Indicates if the device is an ONFI compliant device and the number of LUNS present in the device
                  onfi_device_no_of_blocks_per_lun_l on page 14-88
                  Lower bits of number of blocks per LUN present in the ONFI complaint device.
                  onfi_device_no_of_blocks_per_lun_u on page 14-89
                  Upper bits of number of blocks per LUN present in the ONFI complaint device.
                  features on page 14-90
                  Shows Available hardware features or attributes

             manufacturer_id



                       Module Instance                          Base Address                     Register Address
             nandregs                                    0xFFB80000                 0xFFB80300


                  Offset: 0x300
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                  Bit Fields

             31       30       29    28        27   26     25     24      23   22   21    20      19     18    17        16

                                                                  Reserved

             15       14       13    12        11   10     9      8        7   6     5    4        3     2      1        0

                                    Reserved                                                   value
                                                                                               RW 0x0




 NAND Flash Controller                                                                                        Altera Corporation

         Send Feedback
<!-- p.14-80 (pdf 930) -->
                                                                                                                                     cv_5v4
    14-80         device_id                                                                                                       2020.02.28

            manufacturer_id Fields

            Bit                     Name                                     Description                             Access      Reset
            7:0      value                           Manufacturer ID                                                   RW         0x0



            device_id



                       Module Instance                           Base Address                           Register Address
            nandregs                                      0xFFB80000                       0xFFB80310


                  Offset: 0x310
                  Access: RO
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                    Bit Fields

            31        30       29      28       27   26     25     24       23     22      21    20      19     18          17     16

                                                                   Reserved

            15        14       13      12       11   10     9      8         7     6        5    4        3     2           1      0

                                     Reserved                                                         value
                                                                                                      RO 0x0



            device_id Fields

            Bit                     Name                                     Description                             Access      Reset
            7:0      value                           Device ID. This register is updated only for Legacy               RO         0x0
                                                     NAND devices.


            device_param_0



                       Module Instance                           Base Address                           Register Address
            nandregs                                      0xFFB80000                       0xFFB80320


                  Offset: 0x320
                  Access: RO


Altera Corporation                                                                                                  NAND Flash Controller

                                                                                                                        Send Feedback
<!-- p.14-81 (pdf 931) -->
cv_5v4
2020.02.28                                                                                                 device_param_1        14-81

                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                     Bit Fields

             31        30       29      28       27   26     25     24       23     22      21    20      19     18         17     16

                                                                    Reserved

             15        14       13      12       11   10      9      8        7     6        5    4        3     2          1      0

                                      Reserved                                                         value
                                                                                                       RO 0x0



             device_param_0 Fields

             Bit                     Name                                     Description                             Access     Reset
             7:0     value                            3rd byte relating to Device Signature. This register is          RO         0x0
                                                      updated only for Legacy NAND devices.


             device_param_1



                       Module Instance                            Base Address                           Register Address
             nandregs                                      0xFFB80000                       0xFFB80330


                   Offset: 0x330
                   Access: RO
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                     Bit Fields

             31        30       29      28       27   26     25     24       23     22      21    20      19     18         17     16

                                                                    Reserved

             15        14       13      12       11   10      9      8        7     6        5    4        3     2          1      0

                                      Reserved                                                         value
                                                                                                       RO 0x0




 NAND Flash Controller                                                                                                  Altera Corporation

         Send Feedback
<!-- p.14-82 (pdf 932) -->
                                                                                                                                     cv_5v4
    14-82         device_param_2                                                                                                  2020.02.28

            device_param_1 Fields

            Bit                     Name                                     Description                             Access      Reset
            7:0      value                           4th byte relating to Device Signature. This register is           RO         0x0
                                                     updated only for Legacy NAND devices.


            device_param_2



                      Module Instance                            Base Address                           Register Address
            nandregs                                      0xFFB80000                       0xFFB80340


                  Offset: 0x340
                  Access: RO
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                    Bit Fields

            31        30       29      28       27   26     25     24       23     22      21    20      19     18          17     16

                                                                   Reserved

            15        14       13      12       11   10      9      8        7     6        5    4        3     2           1      0

                                     Reserved                                                         value
                                                                                                      RO 0x0



            device_param_2 Fields

            Bit                     Name                                     Description                             Access      Reset
            7:0      value                           Reserved.                                                         RO         0x0



            logical_page_data_size
                Logical page data area size in bytes


                      Module Instance                            Base Address                           Register Address
            nandregs                                      0xFFB80000                       0xFFB80350


                  Offset: 0x350
                  Access: RO


Altera Corporation                                                                                                  NAND Flash Controller

                                                                                                                        Send Feedback
<!-- p.14-83 (pdf 933) -->
cv_5v4
2020.02.28                                                                                       logical_page_spare_size        14-83

                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                 Bit Fields

             31        30       29      28   27   26      25     24      23        22      21    20      19     18         17     16

                                                                 Reserved

             15        14       13      12   11   10      9      8           7     6        5    4        3     2          1      0

                                                                     value
                                                                  RO 0x0



             logical_page_data_size Fields

             Bit                     Name                                    Description                             Access     Reset
         15:0        value                        Logical page spare area size in bytes. If multiple                  RO         0x0
                                                  devices are connected on a single chip select, physical
                                                  page data size will be multiplied by the number of
                                                  devices to arrive at logical page size.


             logical_page_spare_size
                 Logical page data area size in bytes


                       Module Instance                         Base Address                             Register Address
             nandregs                                   0xFFB80000                         0xFFB80360


                   Offset: 0x360
                   Access: RO
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                 Bit Fields

             31        30       29      28   27   26      25     24      23        22      21    20      19     18         17     16

                                                                 Reserved

             15        14       13      12   11   10      9      8           7     6        5    4        3     2          1      0

                                                                     value
                                                                  RO 0x0




 NAND Flash Controller                                                                                                 Altera Corporation

         Send Feedback
<!-- p.14-84 (pdf 934) -->
                                                                                                                                    cv_5v4
    14-84         revision                                                                                                       2020.02.28

            logical_page_spare_size Fields

            Bit                     Name                                    Description                             Access      Reset
         15:0        value                       Logical page spare area size in bytes. If multiple                   RO         0x0
                                                 devices are connected on a single chip select, physical
                                                 page spare size will be multiplied by the number of
                                                 devices to arrive at logical page size.


            revision
                Controller revision number


                       Module Instance                       Base Address                              Register Address
            nandregs                                  0xFFB80000                          0xFFB80370


                  Offset: 0x370
                  Access: RO
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                Bit Fields

            31        30       29      28   27   26     25     24       23        22      21    20      19     18          17     16

                                                               Reserved

            15        14       13      12   11   10      9      8           7     6        5    4        3     2           1      0

                                                                    value
                                                                RO 0x5



            revision Fields

            Bit                     Name                                    Description                             Access      Reset
         15:0        value                       Controller revision number                                           RO         0x5



            onfi_device_features
                Features supported by the connected ONFI device


                       Module Instance                       Base Address                              Register Address
            nandregs                                  0xFFB80000                          0xFFB80380


                  Offset: 0x380


Altera Corporation                                                                                                 NAND Flash Controller

                                                                                                                       Send Feedback
<!-- p.14-85 (pdf 935) -->
cv_5v4
2020.02.28                                                                                      onfi_optional_commands          14-85

                   Access: RO
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                 Bit Fields

             31        30       29      28   27   26     25     24       23        22      21    20      19     18         17     16

                                                                Reserved

             15        14       13      12   11   10      9      8           7     6        5    4        3     2          1      0

                                                                     value
                                                                 RO 0x0



             onfi_device_features Fields

             Bit                     Name                                    Description                             Access     Reset
         15:0        value                        The values in the field should be interpreted as                    RO         0x0
                                                  follows[list] [*]Bit 0 - Supports 16 bit data bus width.
                                                  [*]Bit 1 - Supports multiple LUN operations. [*]Bit 2 -
                                                  Supports non-sequential page programming. [*]Bit 3
                                                  - Supports interleaved program and erase operations.
                                                  [*]Bit 4 - Supports odd to even page copyback. [*]Bit
                                                  5 - Supports source synchronous. [*]Bit 6 - Supports
                                                  interleaved read operations. [*]Bit 7 - Supports
                                                  extended parameter page. [*]Bit 8 - Supports program
                                                  page register clear enhancement. [*]Bit 9-15 -
                                                  Reserved.[/list]


             onfi_optional_commands
                 Optional commands supported by the connected ONFI device


                       Module Instance                        Base Address                              Register Address
             nandregs                                  0xFFB80000                          0xFFB80390


                   Offset: 0x390
                   Access: RO
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.




 NAND Flash Controller                                                                                                 Altera Corporation

         Send Feedback
<!-- p.14-86 (pdf 936) -->
                                                                                                                                          cv_5v4
    14-86         onfi_timing_mode                                                                                                     2020.02.28

                                                                     Bit Fields

            31        30       29      28    27        26     25     24      23        22      21    20      19      18          17     16

                                                                     Reserved

            15        14       13      12    11        10     9      8           7     6        5    4        3      2           1      0

                                                                         value
                                                                      RO 0x0



            onfi_optional_commands Fields

            Bit                     Name                                         Description                              Access      Reset
         15:0        value                         The values in the field should be interpreted as                         RO         0x0
                                                   follows[list] [*]Bit 0 - Supports page cache program
                                                   command. [*]Bit 1 - Supports read cache commands.
                                                   [*]Bit 2 - Supports get and set features. [*]Bit 3 -
                                                   Supports read status enhanced commands. [*]Bit 4 -
                                                   Supports copyback. [*]Bit 5 - Supports Read Unique
                                                   Id. [*]Bit 6 - Supports Change Read Column
                                                   Enhanced. [*]Bit 7 - Supports change row address.
                                                   [*]Bit 8 - Supports Change small data move. [*]Bit 9 -
                                                   Supports RESET Lun. [*]Bit 10-15 - Reserved.[/list]


            onfi_timing_mode
                Asynchronous Timing modes supported by the connected ONFI device


                      Module Instance                              Base Address                             Register Address
            nandregs                                        0xFFB80000                         0xFFB803A0


                  Offset: 0x3A0
                  Access: RO
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                     Bit Fields

            31        30       29      28    27        26     25     24      23        22      21    20      19      18          17     16

                                                                     Reserved

            15        14       13      12    11        10     9      8           7     6        5    4        3      2           1      0

                                            Reserved                                                              value
                                                                                                                  RO 0x0




Altera Corporation                                                                                                       NAND Flash Controller

                                                                                                                             Send Feedback
<!-- p.14-87 (pdf 937) -->
cv_5v4
2020.02.28                                                                                        onfi_pgm_cache_timing_mode         14-87

             onfi_timing_mode Fields

             Bit                     Name                                      Description                                Access     Reset
             5:0     value                          The values in the field should be interpreted as                       RO         0x0
                                                    follows[list] [*]Bit 0 - Supports Timing mode 0. [*]Bit
                                                    1 - Supports Timing mode 1. [*]Bit 2 - Supports
                                                    Timing mode 2. [*]Bit 3 - Supports Timing mode 3.
                                                    [*]Bit 4 - Supports Timing mode 4. [*]Bit 5 - Supports
                                                    Timing mode 5.[/list]


             onfi_pgm_cache_timing_mode
                 Asynchronous Program Cache Timing modes supported by the connected ONFI device


                       Module Instance                              Base Address                            Register Address
             nandregs                                        0xFFB80000                      0xFFB803B0


                   Offset: 0x3B0
                   Access: RO
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                      Bit Fields

             31        30       29      28    27        26     25     24      23     22      21        20    19      18         17     16

                                                                      Reserved

             15        14       13      12    11        10     9      8        7     6        5        4      3      2          1      0

                                             Reserved                                                             value
                                                                                                                  RO 0x0



             onfi_pgm_cache_timing_mode Fields

             Bit                     Name                                      Description                                Access     Reset
             5:0     value                          The values in the field should be interpreted as                       RO         0x0
                                                    follows[list] [*]Bit 0 - Supports Timing mode 0. [*]Bit
                                                    1 - Supports Timing mode 1. [*]Bit 2 - Supports
                                                    Timing mode 2. [*]Bit 3 - Supports Timing mode 3.
                                                    [*]Bit 4 - Supports Timing mode 4. [*]Bit 5 - Supports
                                                    Timing mode 5.[/list]


             onfi_device_no_of_luns
                 Indicates if the device is an ONFI compliant device and the number of LUNS present in the device

 NAND Flash Controller                                                                                                      Altera Corporation

         Send Feedback
<!-- p.14-88 (pdf 938) -->
                                                                                                                                 cv_5v4
    14-88         onfi_device_no_of_blocks_per_lun_l                                                                          2020.02.28

                       Module Instance                        Base Address                          Register Address
            nandregs                                   0xFFB80000                      0xFFB803C0


                  Offset: 0x3C0
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                Bit Fields

            31        30       29      28   27    26     25     24      23     22      21    20      19     18          17     16

                                                                Reserved

            15        14       13      12   11    10     9      8        7     6        5    4        3     2           1      0

                                Reserved                      onfi_                           no_of_luns
                                                              devic
                                                                                                  RO 0x0
                                                                e
                                                                RW
                                                               0x0



            onfi_device_no_of_luns Fields

            Bit                     Name                                 Description                             Access      Reset
            8        onfi_device                 Indicates if the device is an ONFI compliant device.              RW         0x0
                                                 [list] [*]0 - Non-ONFI compliant device [*]1 - ONFI
                                                 compliant device[/list]

            7:0      no_of_luns                  Indicates the number of LUNS present in the device                RO         0x0



            onfi_device_no_of_blocks_per_lun_l
                Lower bits of number of blocks per LUN present in the ONFI complaint device.


                       Module Instance                        Base Address                          Register Address
            nandregs                                   0xFFB80000                      0xFFB803D0


                  Offset: 0x3D0
                  Access: RO
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.




Altera Corporation                                                                                              NAND Flash Controller

                                                                                                                    Send Feedback
<!-- p.14-89 (pdf 939) -->
cv_5v4
2020.02.28                                                                             onfi_device_no_of_blocks_per_lun_u      14-89

                                                                Bit Fields

             31        30       29      28   27   26     25     24      23        22       21     20    19     18         17     16

                                                                Reserved

             15        14       13      12   11   10     9      8           7     6        5      4      3      2         1      0

                                                                    value
                                                                 RO 0x0



             onfi_device_no_of_blocks_per_lun_l Fields

             Bit                     Name                                   Description                             Access     Reset
         15:0        value                        Indicates the lower bits of number of blocks per LUN               RO         0x0
                                                  present in the ONFI complaint device.


             onfi_device_no_of_blocks_per_lun_u
                 Upper bits of number of blocks per LUN present in the ONFI complaint device.


                       Module Instance                        Base Address                             Register Address
             nandregs                                  0xFFB80000                         0xFFB803E0


                   Offset: 0x3E0
                   Access: RO
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                Bit Fields

             31        30       29      28   27   26     25     24      23        22       21     20    19     18         17     16

                                                                Reserved

             15        14       13      12   11   10     9      8           7     6        5      4      3      2         1      0

                                                                    value
                                                                 RO 0x0



             onfi_device_no_of_blocks_per_lun_u Fields

             Bit                     Name                                   Description                             Access     Reset
         15:0        value                        Indicates the upper bits of number of blocks per LUN               RO         0x0
                                                  present in the ONFI complaint device.




 NAND Flash Controller                                                                                                Altera Corporation

         Send Feedback
<!-- p.14-90 (pdf 940) -->
                                                                                                                                        cv_5v4
    14-90         features                                                                                                           2020.02.28

            features
                Shows Available hardware features or attributes


                       Module Instance                           Base Address                           Register Address
            nandregs                                     0xFFB80000                        0xFFB803F0


                  Offset: 0x3F0
                  Access: RO
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                    Bit Fields

            31         30      29      28     27    26      25     24       23     22      21    20       19    18          17        16

                                                                   Reserved

            15         14      13      12     11    10      9      8         7     6        5    4        3     2           1          0

            Reserved           lba    dfi_   index gpreg xdma_ parti      cmd_    dma            Reserved                        n_banks
                                      intf   _addr       sideb tion        dma
                                RO                   RO                            RO                                            RO 0x1
                                                          and
                               0x0     RO      RO   0x0          RO         RO    0x1
                                      0x0     0x1          RO   0x0        0x0
                                                          0x0



            features Fields

            Bit                     Name                                     Description                             Access         Reset
            13       lba                            if set, hardware supports Toshiba LBA devices.                     RO            0x0

            12       dfi_intf                       if set, hardware supports ONFI2.x synchronous                      RO            0x0
                                                    interface.

            11       index_addr                     if set, hardware support only Indexed addressing.                  RO            0x1

            10       gpreg                          if set, General purpose registers are is present in                RO            0x0
                                                    hardware.

            9        xdma_sideband                  if set, Side band DMA signals are present in hardware.             RO            0x0

            8        partition                      if set, Partition logic is present in hardware.                    RO            0x0

            7        cmd_dma                        Not implemented.                                                   RO            0x0

            6        dma                            if set, DATA-DMA is present in hardware.                           RO            0x1




Altera Corporation                                                                                                  NAND Flash Controller

                                                                                                                        Send Feedback
<!-- p.14-91 (pdf 941) -->
cv_5v4
2020.02.28                                                           Interrupt and Status Registers Register Descriptions    14-91

             Bit                Name                                     Description                             Access     Reset
             1:0      n_banks                      Maximum number of banks supported by hardware.                  RO        0x1
                                                   This is an encoded value. [list][*]0 - Two banks [*]1 -
                                                   Four banks [*]2 - Eight banks [*]3 - Sixteen banks[/
                                                   list]


      Interrupt and Status Registers Register Descriptions
                   Contains interrupt and status registers of controller accessible by software.
                   Offset: 0x400

                   transfer_mode on page 14-92
                   Current data transfer mode is Main only, Spare only or Main+Spare. This information is per bank.
                   intr_status0 on page 14-93
                   Interrupt status register for bank 0
                   intr_en0 on page 14-94
                   Enables corresponding interrupt bit in interrupt register for bank 0
                   page_cnt0 on page 14-96
                   Decrementing page count bank 0
                   err_page_addr0 on page 14-97
                   Erred page address bank 0
                   err_block_addr0 on page 14-98
                   Erred block address bank 0
                   intr_status1 on page 14-98
                   Interrupt status register for bank 1
                   intr_en1 on page 14-100
                   Enables corresponding interrupt bit in interrupt register for bank 1
                   page_cnt1 on page 14-102
                   Decrementing page count bank 1
                   err_page_addr1 on page 14-102
                   Erred page address bank 1
                   err_block_addr1 on page 14-103
                   Erred block address bank 1
                   intr_status2 on page 14-104
                   Interrupt status register for bank 2
                   intr_en2 on page 14-105
                   Enables corresponding interrupt bit in interrupt register for bank 2
                   page_cnt2 on page 14-107
                   Decrementing page count bank 2
                   err_page_addr2 on page 14-108
                   Erred page address bank 2


 NAND Flash Controller                                                                                              Altera Corporation

         Send Feedback
<!-- p.14-92 (pdf 942) -->
                                                                                                                                        cv_5v4
    14-92         transfer_mode                                                                                                      2020.02.28

                  err_block_addr2 on page 14-108
                  Erred block address bank 2
                  intr_status3 on page 14-109
                  Interrupt status register for bank 3
                  intr_en3 on page 14-111
                  Enables corresponding interrupt bit in interrupt register for bank 3
                  page_cnt3 on page 14-112
                  Decrementing page count bank 3
                  err_page_addr3 on page 14-113
                  Erred page address bank 3
                  err_block_addr3 on page 14-114
                  Erred block address bank 3

            transfer_mode
                Current data transfer mode is Main only, Spare only or Main+Spare. This information is per bank.


                       Module Instance                           Base Address                           Register Address
            nandregs                                      0xFFB80000                       0xFFB80400


                  Offset: 0x400
                  Access: RO
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                    Bit Fields

            31        30       29      28       27   26     25     24       23        22   21    20      19     18          17        16

                                                                   Reserved

            15        14       13      12       11   10      9     8         7        6     5    4        3     2           1         0

                                     Reserved                                    value3     value2        value1                 value0
                                                                                 RO 0x0     RO 0x0        RO 0x0                 RO 0x0



            transfer_mode Fields

            Bit                     Name                                     Description                             Access         Reset
            7:6      value3                          [list][*]00 - Bank 3 is in Main mode [*]01 - Bank 3 is            RO            0x0
                                                     in Spare mode [*]10 - Bank 3 is in Main+Spare
                                                     mode[/list]




Altera Corporation                                                                                                  NAND Flash Controller

                                                                                                                        Send Feedback
<!-- p.14-93 (pdf 943) -->
cv_5v4
2020.02.28                                                                                                    intr_status0     14-93

             Bit                     Name                                    Description                            Access     Reset
             5:4     value2                          [list][*]00 - Bank 2 is in Main mode [*]01 - Bank 2 is          RO         0x0
                                                     in Spare mode [*]10 - Bank 2 is in Main+Spare
                                                     mode[/list]

             3:2     value1                          [list][*]00 - Bank 1 is in Main mode [*]01 - Bank 1 is          RO         0x0
                                                     in Spare mode [*]10 - Bank 1 is in Main+Spare
                                                     mode[/list]

             1:0     value0                          [list][*]00 - Bank 0 is in Main mode [*]01 - Bank 0 is          RO         0x0
                                                     in Spare mode [*]10 - Bank 0 is in Main+Spare
                                                     mode[/list]


             intr_status0
                 Interrupt status register for bank 0


                       Module Instance                                    Base Address                        Register Address
             nandregs                                     0xFFB80000                                  0xFFB80410


                   Offset: 0x410
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                    Bit Fields

             31        30       29      28     27    26     25     24       23     22      21   20    19       18         17     16

                                                                   Reserved

             15        14       13      12     11    10      9     8         7     6       5    4     3         2         1      0

         page_       pipe_   rst_      INT_   unsup locke pipe_ erase progr load_ erase progr time_           dma_    Reser     ecc_
       xfer_inc       cmd_   comp       act    _cmd d_blk cpybc _comp am_    comp _fail am_    out            cmd_     ved     uncor_
                       err                                  k_         comp              fail                 comp               err
        RW 0x0                   RW     RW       RW   RW          RW           RW   RW          RW
                                                           cmd_
                       RW       0x0    0x0      0x0  0x0         0x0     RW   0x0  0x0     RW  0x0              RW             RW 0x0
                                                           comp
                      0x0                                               0x0               0x0                  0x0
                                                            RW
                                                           0x0



             intr_status0 Fields

             Bit                     Name                                    Description                            Access     Reset
             15      page_xfer_inc                   For every page of data transfer to or from the device,          RW         0x0
                                                     this bit will be set.



 NAND Flash Controller                                                                                                Altera Corporation

         Send Feedback
<!-- p.14-94 (pdf 944) -->
                                                                                                                          cv_5v4
    14-94         intr_en0                                                                                             2020.02.28

            Bit                 Name                                 Description                          Access      Reset
            14       pipe_cmd_err              A pipeline command sequence has been violated. This           RW        0x0
                                               occurs when Map 01 page read/write address does not
                                               match the corresponding expected address from the
                                               pipeline commands issued earlier.

            13       rst_comp                  Controller has finished reset and initialization process      RW        0x0

            12       INT_act                   R/B pin of device transitioned from low to high               RW        0x0

            11       unsup_cmd                 An unsupported command was received. This                     RW        0x0
                                               interrupt is set when an invalid command is received,
                                               or when a command sequence is broken.

            10       locked_blk                The address to program or erase operation is to a             RW        0x0
                                               locked block and the operation failed due to this
                                               reason

            9        pipe_cpybck_cmd_comp      A pipeline command or a copyback bank command                 RW        0x0
                                               has completed on this particular bank

            8        erase_comp                Device erase operation complete                               RW        0x0

            7        program_comp              Device finished the last issued program command.              RW        0x0

            6        load_comp                 Device finished the last issued load command.                 RW        0x0

            5        erase_fail                Erase failure occurred in the device on issuance of a         RW        0x0
                                               erase command. err_block_addr and err_page_addr
                                               contain the block address and page address that failed
                                               erase operation.

            4        program_fail              Program failure occurred in the device on issuance of         RW        0x0
                                               a program command. err_block_addr and err_page_
                                               addr contain the block address and page address that
                                               failed program operation.

            3        time_out                  Watchdog timer has triggered in the controller due to         RW        0x0
                                               one of the reasons like device not responding or
                                               controller state machine did not get back to idle

            2        dma_cmd_comp              A data DMA command has completed on this bank.                RW        0x0

            1        RSVD                      RSVD                                                          R         0x0

            0        ecc_uncor_err             Ecc logic detected uncorrectable error while reading          RW        0x0
                                               data from flash device.


            intr_en0
                Enables corresponding interrupt bit in interrupt register for bank 0


Altera Corporation                                                                                        NAND Flash Controller

                                                                                                              Send Feedback
<!-- p.14-95 (pdf 945) -->
cv_5v4
2020.02.28                                                                                                         intr_en0     14-95

                       Module Instance                                    Base Address                        Register Address
             nandregs                                     0xFFB80000                                   0xFFB80420


                   Offset: 0x420
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                    Bit Fields

             31        30       29      28     27    26     25     24       23     22      21   20     19      18         17      16

                                                                   Reserved

             15        14       13      12     11    10      9     8         7     6       5    4      3       2          1       0

         page_       pipe_   rst_      INT_   unsup locke pipe_ erase progr load_ erase progr time_           dma_    Reser     ecc_
       xfer_inc       cmd_   comp       act    _cmd d_blk cpybc _comp am_    comp _fail am_    out            cmd_     ved     uncor_
                       err                                  k_         comp              fail                 comp               err
        RW 0x0                   RW     RW       RW   RW          RW           RW   RW          RW
                                                           cmd_
                       RW       0x1    0x0      0x0  0x0         0x0     RW   0x0  0x0     RW  0x0             RW              RW 0x0
                                                           comp
                      0x0                                               0x0               0x0                 0x0
                                                            RW
                                                           0x0



             intr_en0 Fields

             Bit                     Name                                    Description                            Access     Reset
             15      page_xfer_inc                   For every page of data transfer to or from the device,          RW         0x0
                                                     this bit will be set.

             14      pipe_cmd_err                    A pipeline command sequence has been violated. This             RW         0x0
                                                     occurs when Map 01 page read/write address does not
                                                     match the corresponding expected address from the
                                                     pipeline commands issued earlier.

             13      rst_comp                        A reset command has completed on this bank                      RW         0x1

             12      INT_act                         R/B pin of device transitioned from low to high                 RW         0x0

             11      unsup_cmd                       An unsupported command was received. This                       RW         0x0
                                                     interrupt is set when an invalid command is received,
                                                     or when a command sequence is broken.

             10      locked_blk                      The address to program or erase operation is to a               RW         0x0
                                                     locked block and the operation failed due to this
                                                     reason




 NAND Flash Controller                                                                                                 Altera Corporation

         Send Feedback
<!-- p.14-96 (pdf 946) -->
                                                                                                                         cv_5v4
    14-96         page_cnt0                                                                                           2020.02.28

            Bit                 Name                                 Description                          Access     Reset
            9        pipe_cpybck_cmd_comp       A pipeline command or a copyback bank command               RW        0x0
                                                has completed on this particular bank

            8        erase_comp                 Device erase operation complete                             RW        0x0

            7        program_comp               Device finished the last issued program command.            RW        0x0

            6        load_comp                  Device finished the last issued load command.               RW        0x0

            5        erase_fail                 Erase failure occurred in the device on issuance of a       RW        0x0
                                                erase command. err_block_addr and err_page_addr
                                                contain the block address and page address that failed
                                                erase operation.

            4        program_fail               Program failure occurred in the device on issuance of       RW        0x0
                                                a program command. err_block_addr and err_page_
                                                addr contain the block address and page address that
                                                failed program operation.

            3        time_out                   Watchdog timer has triggered in the controller due to       RW        0x0
                                                one of the reasons like device not responding or
                                                controller state machine did not get back to idle

            2        dma_cmd_comp               A data DMA command has completed on this bank.              RW        0x0

            1        RSVD                       RSVD                                                         R        0x0

            0        ecc_uncor_err              If set, Controller will interrupt processor when Ecc        RW        0x0
                                                logic detects uncorrectable error.


            page_cnt0
               Decrementing page count bank 0


                      Module Instance                       Base Address                        Register Address
            nandregs                                0xFFB80000                     0xFFB80430


                  Offset: 0x430
                  Access: RO
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.




Altera Corporation                                                                                       NAND Flash Controller

                                                                                                              Send Feedback
<!-- p.14-97 (pdf 947) -->
cv_5v4
2020.02.28                                                                                                        err_page_addr0       14-97

                                                                     Bit Fields

             31        30       29      28       27   26     25     24       23        22      21    20      19        18         17     16

                                                                    Reserved

             15        14       13      12       11   10      9      8           7     6        5    4        3        2          1      0

                                      Reserved                                                            value
                                                                                                          RO 0x0



             page_cnt0 Fields

             Bit                     Name                                        Description                                Access     Reset
             7:0     value                            Maintains a decrementing count of the number of                        RO         0x0
                                                      pages in the multi-page (pipeline and copyback)
                                                      command being executed.


             err_page_addr0
                 Erred page address bank 0


                       Module Instance                            Base Address                              Register Address
             nandregs                                      0xFFB80000                          0xFFB80440


                   Offset: 0x440
                   Access: RO
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                     Bit Fields

             31        30       29      28       27   26     25     24       23        22      21    20      19        18         17     16

                                                                    Reserved

             15        14       13      12       11   10      9      8           7     6        5    4        3        2          1      0

                                                                         value
                                                                     RO 0x0



             err_page_addr0 Fields

             Bit                     Name                                        Description                                Access     Reset
         15:0        value                            Holds the page address that resulted in a failure on                   RO         0x0
                                                      program or erase operation.



 NAND Flash Controller                                                                                                        Altera Corporation

         Send Feedback
<!-- p.14-98 (pdf 948) -->
                                                                                                                                    cv_5v4
    14-98         err_block_addr0                                                                                                2020.02.28

            err_block_addr0
                Erred block address bank 0


                       Module Instance                        Base Address                             Register Address
            nandregs                                   0xFFB80000                         0xFFB80450


                  Offset: 0x450
                  Access: RO
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                Bit Fields

            31        30       29      28   27   26      25     24      23        22      21    20      19     18          17     16

                                                                Reserved

            15        14       13      12   11   10      9      8           7     6        5    4        3     2           1      0

                                                                    value
                                                                 RO 0x0



            err_block_addr0 Fields

            Bit                     Name                                    Description                             Access      Reset
         15:0        value                       Holds the block address that resulted in a failure on                RO         0x0
                                                 program or erase operation.


            intr_status1
                Interrupt status register for bank 1


                       Module Instance                                 Base Address                          Register Address
            nandregs                                   0xFFB80000                                       0xFFB80460


                  Offset: 0x460
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.




Altera Corporation                                                                                                 NAND Flash Controller

                                                                                                                       Send Feedback
<!-- p.14-99 (pdf 949) -->
cv_5v4
2020.02.28                                                                                                intr_status1     14-99

                                                                Bit Fields

             31      30     29      28     27    26     25     24       23     22      21   20     19      18         17     16

                                                               Reserved

             15      14     13      12     11    10      9     8         7     6       5    4      3        2         1      0

         page_     pipe_   rst_    INT_   unsup locke pipe_ erase progr load_ erase progr time_           dma_    Reser     ecc_
       xfer_inc     cmd_   comp     act    _cmd d_blk cpybc _comp am_    comp _fail am_    out            cmd_     ved     uncor_
                     err                                k_         comp              fail                 comp               err
        RW 0x0              RW      RW       RW   RW          RW           RW   RW          RW
                                                       cmd_
                     RW    0x0     0x0      0x0  0x0         0x0     RW   0x0  0x0     RW  0x0              RW             RW 0x0
                                                       comp
                    0x0                                             0x0               0x0                  0x0
                                                        RW
                                                       0x0



             intr_status1 Fields

             Bit                 Name                                    Description                            Access     Reset
             15    page_xfer_inc                 For every page of data transfer to or from the device,          RW         0x0
                                                 this bit will be set.

             14    pipe_cmd_err                  A pipeline command sequence has been violated. This             RW         0x0
                                                 occurs when Map 01 page read/write address does not
                                                 match the corresponding expected address from the
                                                 pipeline commands issued earlier.

             13    rst_comp                      The NAND Flash Memory Controller has completed                  RW         0x0
                                                 its reset and initialization process

             12    INT_act                       R/B pin of device transitioned from low to high                 RW         0x0

             11    unsup_cmd                     An unsupported command was received. This                       RW         0x0
                                                 interrupt is set when an invalid command is received,
                                                 or when a command sequence is broken.

             10    locked_blk                    The address to program or erase operation is to a               RW         0x0
                                                 locked block and the operation failed due to this
                                                 reason

             9     pipe_cpybck_cmd_comp          A pipeline command or a copyback bank command                   RW         0x0
                                                 has completed on this particular bank

             8     erase_comp                    Device erase operation complete                                 RW         0x0

             7     program_comp                  Device finished the last issued program command.                RW         0x0

             6     load_comp                     Device finished the last issued load command.                   RW         0x0




 NAND Flash Controller                                                                                            Altera Corporation

         Send Feedback
<!-- p.14-100 (pdf 950) -->
                                                                                                                                   cv_5v4
   14-100         intr_en1                                                                                                      2020.02.28

            Bit                     Name                                   Description                            Access       Reset
            5        erase_fail                     Erase failure occurred in the device on issuance of a            RW         0x0
                                                    erase command. err_block_addr and err_page_addr
                                                    contain the block address and page address that failed
                                                    erase operation.

            4        program_fail                   Program failure occurred in the device on issuance of            RW         0x0
                                                    a program command. err_block_addr and err_page_
                                                    addr contain the block address and page address that
                                                    failed program operation.

            3        time_out                       Watchdog timer has triggered in the controller due to            RW         0x0
                                                    one of the reasons like device not responding or
                                                    controller state machine did not get back to idle

            2        dma_cmd_comp                   A data DMA command has completed on this bank.                   RW         0x0

            1        RSVD                           RSVD                                                             R          0x0

            0        ecc_uncor_err                  Ecc logic detected uncorrectable error while reading             RW         0x0
                                                    data from flash device.


            intr_en1
                Enables corresponding interrupt bit in interrupt register for bank 1


                       Module Instance                                  Base Address                       Register Address
            nandregs                                     0xFFB80000                                 0xFFB80470


                  Offset: 0x470
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                  Bit Fields

            31        30       29      28     27    26     25     24      23     22      21   20    19       18           17     16

                                                                  Reserved

            15        14       13      12     11    10     9      8        7     6       5    4     3         2           1      0

        page_        pipe_   rst_     INT_   unsup locke pipe_ erase progr load_ erase progr time_          dma_     Reser      ecc_
      xfer_inc        cmd_   comp      act    _cmd d_blk cpybc _comp am_    comp _fail am_    out           cmd_      ved      uncor_
                       err                                 k_         comp              fail                comp                 err
        RW 0x0                  RW     RW       RW   RW          RW           RW   RW          RW
                                                          cmd_
                      RW       0x1    0x0      0x0  0x0         0x0     RW   0x0  0x0     RW  0x0             RW               RW 0x0
                                                          comp
                     0x0                                               0x0               0x0                 0x0
                                                           RW
                                                          0x0




Altera Corporation                                                                                                NAND Flash Controller

                                                                                                                      Send Feedback
<!-- p.14-101 (pdf 951) -->
cv_5v4
2020.02.28                                                                                         intr_en1     14-101

             intr_en1 Fields

             Bit               Name                            Description                         Access      Reset
             15    page_xfer_inc          For every page of data transfer to or from the device,     RW         0x0
                                          this bit will be set.

             14    pipe_cmd_err           A pipeline command sequence has been violated. This        RW         0x0
                                          occurs when Map 01 page read/write address does not
                                          match the corresponding expected address from the
                                          pipeline commands issued earlier.

             13    rst_comp               A reset command has completed on this bank                 RW         0x1

             12    INT_act                R/B pin of device transitioned from low to high            RW         0x0

             11    unsup_cmd              An unsupported command was received. This                  RW         0x0
                                          interrupt is set when an invalid command is received,
                                          or when a command sequence is broken.

             10    locked_blk             The address to program or erase operation is to a          RW         0x0
                                          locked block and the operation failed due to this
                                          reason

             9     pipe_cpybck_cmd_comp   A pipeline command or a copyback bank command              RW         0x0
                                          has completed on this particular bank

             8     erase_comp             Device erase operation complete                            RW         0x0

             7     program_comp           Device finished the last issued program command.           RW         0x0

             6     load_comp              Device finished the last issued load command.              RW         0x0

             5     erase_fail             Erase failure occurred in the device on issuance of a      RW         0x0
                                          erase command. err_block_addr and err_page_addr
                                          contain the block address and page address that failed
                                          erase operation.

             4     program_fail           Program failure occurred in the device on issuance of      RW         0x0
                                          a program command. err_block_addr and err_page_
                                          addr contain the block address and page address that
                                          failed program operation.

             3     time_out               Watchdog timer has triggered in the controller due to      RW         0x0
                                          one of the reasons like device not responding or
                                          controller state machine did not get back to idle

             2     dma_cmd_comp           A data DMA command has completed on this bank.             RW         0x0

             1     RSVD                   RSVD                                                        R         0x0



 NAND Flash Controller                                                                                 Altera Corporation

         Send Feedback
<!-- p.14-102 (pdf 952) -->
                                                                                                                                     cv_5v4
   14-102         page_cnt1                                                                                                       2020.02.28

            Bit                     Name                                     Description                             Access      Reset
            0        ecc_uncor_err                   If set, Controller will interrupt processor when Ecc              RW         0x0
                                                     logic detects uncorrectable error.


            page_cnt1
               Decrementing page count bank 1


                      Module Instance                            Base Address                           Register Address
            nandregs                                      0xFFB80000                       0xFFB80480


                  Offset: 0x480
                  Access: RO
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                    Bit Fields

            31        30       29      28       27   26     25     24       23     22      21    20      19     18          17     16

                                                                   Reserved

            15        14       13      12       11   10      9     8         7     6        5    4        3     2           1      0

                                     Reserved                                                         value
                                                                                                      RO 0x0



            page_cnt1 Fields

            Bit                     Name                                     Description                             Access      Reset
          7:0        value                           Maintains a decrementing count of the number of                   RO         0x0
                                                     pages in the multi-page (pipeline and copyback)
                                                     command being executed.


            err_page_addr1
                Erred page address bank 1


                      Module Instance                            Base Address                           Register Address
            nandregs                                      0xFFB80000                       0xFFB80490


                  Offset: 0x490
                  Access: RO



Altera Corporation                                                                                                  NAND Flash Controller

                                                                                                                        Send Feedback
<!-- p.14-103 (pdf 953) -->
cv_5v4
2020.02.28                                                                                                err_block_addr1       14-103

                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                 Bit Fields

             31        30       29      28   27   26     25     24       23        22      21    20      19     18         17     16

                                                                Reserved

             15        14       13      12   11   10      9      8           7     6        5    4        3     2          1      0

                                                                     value
                                                                 RO 0x0



             err_page_addr1 Fields

             Bit                     Name                                    Description                             Access     Reset
         15:0        value                        Holds the page address that resulted in a failure on                RO         0x0
                                                  program or erase operation.


             err_block_addr1
                 Erred block address bank 1


                       Module Instance                        Base Address                              Register Address
             nandregs                                  0xFFB80000                          0xFFB804A0


                   Offset: 0x4A0
                   Access: RO
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                 Bit Fields

             31        30       29      28   27   26     25     24       23        22      21    20      19     18         17     16

                                                                Reserved

             15        14       13      12   11   10      9      8           7     6        5    4        3     2          1      0

                                                                     value
                                                                 RO 0x0




 NAND Flash Controller                                                                                                 Altera Corporation

         Send Feedback
<!-- p.14-104 (pdf 954) -->
                                                                                                                                     cv_5v4
   14-104         intr_status2                                                                                                    2020.02.28

            err_block_addr1 Fields

            Bit                       Name                                    Description                            Access      Reset
         15:0        value                            Holds the block address that resulted in a failure on            RO         0x0
                                                      program or erase operation.


            intr_status2
                Interrupt status register for bank 2


                       Module Instance                                     Base Address                        Register Address
            nandregs                                       0xFFB80000                                  0xFFB804B0


                  Offset: 0x4B0
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                     Bit Fields

            31        30         29      28     27    26     25     24       23     22      21   20    19       18          17     16

                                                                    Reserved

            15        14         13      12     11    10      9      8        7     6       5    4     3        2           1      0

        page_        pipe_   rst_       INT_   unsup locke pipe_ erase progr load_ erase progr time_           dma_    Reser      ecc_
      xfer_inc        cmd_   comp        act    _cmd d_blk cpybc _comp am_    comp _fail am_    out            cmd_     ved      uncor_
                       err                                   k_         comp              fail                 comp                err
        RW 0x0                  RW       RW       RW   RW          RW           RW   RW          RW
                                                            cmd_
                       RW      0x0      0x0      0x0  0x0         0x0     RW   0x0  0x0     RW  0x0             RW               RW 0x0
                                                            comp
                      0x0                                                0x0               0x0                 0x0
                                                             RW
                                                            0x0



            intr_status2 Fields

            Bit                       Name                                    Description                            Access      Reset
          15         page_xfer_inc                    For every page of data transfer to or from the device,           RW         0x0
                                                      this bit will be set.

          14         pipe_cmd_err                     A pipeline command sequence has been violated. This              RW         0x0
                                                      occurs when Map 01 page read/write address does not
                                                      match the corresponding expected address from the
                                                      pipeline commands issued earlier.

          13         rst_comp                         The NAND Flash Memory Controller has completed                   RW         0x0
                                                      its reset and initialization process


Altera Corporation                                                                                                  NAND Flash Controller

                                                                                                                        Send Feedback
<!-- p.14-105 (pdf 955) -->
cv_5v4
2020.02.28                                                                                               intr_en2     14-105

             Bit                Name                                  Description                         Access     Reset
             12      INT_act                    R/B pin of device transitioned from low to high             RW        0x0

             11      unsup_cmd                  An unsupported command was received. This                   RW        0x0
                                                interrupt is set when an invalid command is received,
                                                or when a command sequence is broken.

             10      locked_blk                 The address to program or erase operation is to a           RW        0x0
                                                locked block and the operation failed due to this
                                                reason

             9       pipe_cpybck_cmd_comp       A pipeline command or a copyback bank command               RW        0x0
                                                has completed on this particular bank

             8       erase_comp                 Device erase operation complete                             RW        0x0

             7       program_comp               Device finished the last issued program command.            RW        0x0

             6       load_comp                  Device finished the last issued load command.               RW        0x0

             5       erase_fail                 Erase failure occurred in the device on issuance of a       RW        0x0
                                                erase command. err_block_addr and err_page_addr
                                                contain the block address and page address that failed
                                                erase operation.

             4       program_fail               Program failure occurred in the device on issuance of       RW        0x0
                                                a program command. err_block_addr and err_page_
                                                addr contain the block address and page address that
                                                failed program operation.

             3       time_out                   Watchdog timer has triggered in the controller due to       RW        0x0
                                                one of the reasons like device not responding or
                                                controller state machine did not get back to idle

             2       dma_cmd_comp               A data DMA command has completed on this bank.              RW        0x0

             1       RSVD                       RSVD                                                         R        0x0

             0       ecc_uncor_err              Ecc logic detected uncorrectable error while reading        RW        0x0
                                                data from flash device.


             intr_en2
                 Enables corresponding interrupt bit in interrupt register for bank 2


                       Module Instance                             Base Address                        Register Address
             nandregs                                0xFFB80000                                   0xFFB804C0


                   Offset: 0x4C0

 NAND Flash Controller                                                                                       Altera Corporation

         Send Feedback
<!-- p.14-106 (pdf 956) -->
                                                                                                                                   cv_5v4
   14-106         intr_en2                                                                                                      2020.02.28

                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                   Bit Fields

            31        30       29      28     27    26     25     24       23     22      21   20     19      18          17     16

                                                                  Reserved

            15        14       13      12     11    10      9     8         7     6       5    4      3       2           1      0

        page_        pipe_   rst_     INT_   unsup locke pipe_ erase progr load_ erase progr time_           dma_    Reser      ecc_
      xfer_inc        cmd_   comp      act    _cmd d_blk cpybc _comp am_    comp _fail am_    out            cmd_     ved      uncor_
                       err                                 k_         comp              fail                 comp                err
        RW 0x0                  RW     RW       RW   RW          RW           RW   RW          RW
                                                          cmd_
                      RW       0x1    0x0      0x0  0x0         0x0     RW   0x0  0x0     RW  0x0             RW               RW 0x0
                                                          comp
                     0x0                                               0x0               0x0                 0x0
                                                           RW
                                                          0x0



            intr_en2 Fields

            Bit                     Name                                    Description                            Access      Reset
          15         page_xfer_inc                  For every page of data transfer to or from the device,           RW         0x0
                                                    this bit will be set.

          14         pipe_cmd_err                   A pipeline command sequence has been violated. This              RW         0x0
                                                    occurs when Map 01 page read/write address does not
                                                    match the corresponding expected address from the
                                                    pipeline commands issued earlier.

          13         rst_comp                       A reset command has completed on this bank                       RW         0x1

          12         INT_act                        R/B pin of device transitioned from low to high                  RW         0x0

          11         unsup_cmd                      An unsupported command was received. This                        RW         0x0
                                                    interrupt is set when an invalid command is received,
                                                    or when a command sequence is broken.

          10         locked_blk                     The address to program or erase operation is to a                RW         0x0
                                                    locked block and the operation failed due to this
                                                    reason

            9        pipe_cpybck_cmd_comp           A pipeline command or a copyback bank command                    RW         0x0
                                                    has completed on this particular bank

            8        erase_comp                     Device erase operation complete                                  RW         0x0

            7        program_comp                   Device finished the last issued program command.                 RW         0x0




Altera Corporation                                                                                                NAND Flash Controller

                                                                                                                      Send Feedback
<!-- p.14-107 (pdf 957) -->
cv_5v4
2020.02.28                                                                                                      page_cnt2        14-107

             Bit                     Name                                     Description                             Access     Reset
             6       load_comp                        Device finished the last issued load command.                    RW         0x0

             5       erase_fail                       Erase failure occurred in the device on issuance of a            RW         0x0
                                                      erase command. err_block_addr and err_page_addr
                                                      contain the block address and page address that failed
                                                      erase operation.

             4       program_fail                     Program failure occurred in the device on issuance of            RW         0x0
                                                      a program command. err_block_addr and err_page_
                                                      addr contain the block address and page address that
                                                      failed program operation.

             3       time_out                         Watchdog timer has triggered in the controller due to            RW         0x0
                                                      one of the reasons like device not responding or
                                                      controller state machine did not get back to idle

             2       dma_cmd_comp                     A data DMA command has completed on this bank.                   RW         0x0

             1       RSVD                             RSVD                                                              R         0x0

             0       ecc_uncor_err                    If set, Controller will interrupt processor when Ecc             RW         0x0
                                                      logic detects uncorrectable error.


             page_cnt2
                Decrementing page count bank 2


                       Module Instance                            Base Address                           Register Address
             nandregs                                      0xFFB80000                       0xFFB804D0


                   Offset: 0x4D0
                   Access: RO
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                     Bit Fields

             31        30       29      28       27   26     25     24       23     22      21    20      19     18         17     16

                                                                    Reserved

             15        14       13      12       11   10      9     8         7     6        5    4        3     2          1      0

                                      Reserved                                                         value
                                                                                                       RO 0x0




 NAND Flash Controller                                                                                                  Altera Corporation

         Send Feedback
<!-- p.14-108 (pdf 958) -->
                                                                                                                                    cv_5v4
   14-108         err_page_addr2                                                                                                 2020.02.28

            page_cnt2 Fields

            Bit                     Name                                    Description                             Access      Reset
          7:0        value                       Maintains a decrementing count of the number of                      RO         0x0
                                                 pages in the multi-page (pipeline and copyback)
                                                 command being executed.


            err_page_addr2
                Erred page address bank 2


                      Module Instance                        Base Address                              Register Address
            nandregs                                  0xFFB80000                          0xFFB804E0


                  Offset: 0x4E0
                  Access: RO
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                Bit Fields

            31        30       29      28   27   26     25     24       23        22      21    20      19     18          17     16

                                                               Reserved

            15        14       13      12   11   10      9      8           7     6        5    4        3     2           1      0

                                                                    value
                                                                RO 0x0



            err_page_addr2 Fields

            Bit                     Name                                    Description                             Access      Reset
         15:0        value                       Holds the page address that resulted in a failure on                 RO         0x0
                                                 program or erase operation.


            err_block_addr2
                Erred block address bank 2


                      Module Instance                        Base Address                              Register Address
            nandregs                                  0xFFB80000                          0xFFB804F0


                  Offset: 0x4F0


Altera Corporation                                                                                                 NAND Flash Controller

                                                                                                                       Send Feedback
<!-- p.14-109 (pdf 959) -->
cv_5v4
2020.02.28                                                                                                   intr_status3     14-109

                   Access: RO
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                    Bit Fields

             31        30       29      28     27    26     25     24       23        22      21   20   19    18         17     16

                                                                   Reserved

             15        14       13      12     11    10      9      8           7     6       5    4    3      2         1      0

                                                                        value
                                                                    RO 0x0



             err_block_addr2 Fields

             Bit                     Name                                       Description                        Access     Reset
         15:0        value                           Holds the block address that resulted in a failure on          RO         0x0
                                                     program or erase operation.


             intr_status3
                 Interrupt status register for bank 3


                       Module Instance                                     Base Address                      Register Address
             nandregs                                     0xFFB80000                                    0xFFB80500


                   Offset: 0x500
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                    Bit Fields

             31        30       29      28     27    26     25     24       23        22      21   20   19    18         17     16

                                                                   Reserved

             15        14       13      12     11    10      9      8           7     6       5    4    3      2         1      0

         page_       pipe_   rst_      INT_   unsup locke pipe_ erase progr load_ erase progr time_          dma_    Reser     ecc_
       xfer_inc       cmd_   comp       act    _cmd d_blk cpybc _comp am_    comp _fail am_    out           cmd_     ved     uncor_
                       err                                  k_         comp              fail                comp               err
        RW 0x0                   RW     RW       RW   RW          RW           RW   RW          RW
                                                           cmd_
                       RW       0x0    0x0      0x0  0x0         0x0     RW   0x0  0x0     RW  0x0             RW             RW 0x0
                                                           comp
                      0x0                                               0x0               0x0                 0x0
                                                            RW
                                                           0x0




 NAND Flash Controller                                                                                               Altera Corporation

         Send Feedback
<!-- p.14-110 (pdf 960) -->
                                                                                                                     cv_5v4
   14-110         intr_status3                                                                                    2020.02.28

            intr_status3 Fields

            Bit                  Name                            Description                         Access      Reset
          15         page_xfer_inc          For every page of data transfer to or from the device,      RW        0x0
                                            this bit will be set.

          14         pipe_cmd_err           A pipeline command sequence has been violated. This         RW        0x0
                                            occurs when Map 01 page read/write address does not
                                            match the corresponding expected address from the
                                            pipeline commands issued earlier.

          13         rst_comp               The NAND Flash Memory Controller has completed              RW        0x0
                                            its reset and initialization process

          12         INT_act                R/B pin of device transitioned from low to high             RW        0x0

          11         unsup_cmd              An unsupported command was received. This                   RW        0x0
                                            interrupt is set when an invalid command is received,
                                            or when a command sequence is broken.

          10         locked_blk             The address to program or erase operation is to a           RW        0x0
                                            locked block and the operation failed due to this
                                            reason

            9        pipe_cpybck_cmd_comp   A pipeline command or a copyback bank command               RW        0x0
                                            has completed on this particular bank

            8        erase_comp             Device erase operation complete                             RW        0x0

            7        program_comp           Device finished the last issued program command.            RW        0x0

            6        load_comp              Device finished the last issued load command.               RW        0x0

            5        erase_fail             Erase failure occurred in the device on issuance of a       RW        0x0
                                            erase command. err_block_addr and err_page_addr
                                            contain the block address and page address that failed
                                            erase operation.

            4        program_fail           Program failure occurred in the device on issuance of       RW        0x0
                                            a program command. err_block_addr and err_page_
                                            addr contain the block address and page address that
                                            failed program operation.

            3        time_out               Watchdog timer has triggered in the controller due to       RW        0x0
                                            one of the reasons like device not responding or
                                            controller state machine did not get back to idle

            2        dma_cmd_comp           A data DMA command has completed on this bank.              RW        0x0

            1        RSVD                   RSVD                                                        R         0x0



Altera Corporation                                                                                   NAND Flash Controller

                                                                                                         Send Feedback
<!-- p.14-111 (pdf 961) -->
cv_5v4
2020.02.28                                                                                                         intr_en3     14-111

             Bit                     Name                                    Description                            Access     Reset
             0       ecc_uncor_err                   Ecc logic detected uncorrectable error while reading            RW         0x0
                                                     data from flash device.


             intr_en3
                 Enables corresponding interrupt bit in interrupt register for bank 3


                       Module Instance                                    Base Address                        Register Address
             nandregs                                     0xFFB80000                                   0xFFB80510


                   Offset: 0x510
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                    Bit Fields

             31        30       29      28     27    26     25     24       23     22      21   20     19      18         17      16

                                                                   Reserved

             15        14       13      12     11    10      9     8         7     6       5    4      3       2          1       0

         page_       pipe_   rst_      INT_   unsup locke pipe_ erase progr load_ erase progr time_           dma_    Reser     ecc_
       xfer_inc       cmd_   comp       act    _cmd d_blk cpybc _comp am_    comp _fail am_    out            cmd_     ved     uncor_
                       err                                  k_         comp              fail                 comp               err
        RW 0x0                   RW     RW       RW   RW          RW           RW   RW          RW
                                                           cmd_
                       RW       0x1    0x0      0x0  0x0         0x0     RW   0x0  0x0     RW  0x0             RW              RW 0x0
                                                           comp
                      0x0                                               0x0               0x0                 0x0
                                                            RW
                                                           0x0



             intr_en3 Fields

             Bit                     Name                                    Description                            Access     Reset
             15      page_xfer_inc                   For every page of data transfer to or from the device,          RW         0x0
                                                     this bit will be set.

             14      pipe_cmd_err                    A pipeline command sequence has been violated. This             RW         0x0
                                                     occurs when Map 01 page read/write address does not
                                                     match the corresponding expected address from the
                                                     pipeline commands issued earlier.

             13      rst_comp                        A reset command has completed on this bank                      RW         0x1

             12      INT_act                         R/B pin of device transitioned from low to high                 RW         0x0




 NAND Flash Controller                                                                                                 Altera Corporation

         Send Feedback
<!-- p.14-112 (pdf 962) -->
                                                                                                                     cv_5v4
   14-112         page_cnt3                                                                                       2020.02.28

            Bit                 Name                             Description                          Access     Reset
          11         unsup_cmd              An unsupported command was received. This                   RW        0x0
                                            interrupt is set when an invalid command is received,
                                            or when a command sequence is broken.

          10         locked_blk             The address to program or erase operation is to a           RW        0x0
                                            locked block and the operation failed due to this
                                            reason

            9        pipe_cpybck_cmd_comp   A pipeline command or a copyback bank command               RW        0x0
                                            has completed on this particular bank

            8        erase_comp             Device erase operation complete                             RW        0x0

            7        program_comp           Device finished the last issued program command.            RW        0x0

            6        load_comp              Device finished the last issued load command.               RW        0x0

            5        erase_fail             Erase failure occurred in the device on issuance of a       RW        0x0
                                            erase command. err_block_addr and err_page_addr
                                            contain the block address and page address that failed
                                            erase operation.

            4        program_fail           Program failure occurred in the device on issuance of       RW        0x0
                                            a program command. err_block_addr and err_page_
                                            addr contain the block address and page address that
                                            failed program operation.

            3        time_out               Watchdog timer has triggered in the controller due to       RW        0x0
                                            one of the reasons like device not responding or
                                            controller state machine did not get back to idle

            2        dma_cmd_comp           A data DMA command has completed on this bank.              RW        0x0

            1        RSVD                   RSVD                                                         R        0x0

            0        ecc_uncor_err          If set, Controller will interrupt processor when Ecc        RW        0x0
                                            logic detects uncorrectable error.


            page_cnt3
               Decrementing page count bank 3


                      Module Instance                   Base Address                        Register Address
            nandregs                            0xFFB80000                     0xFFB80520


                  Offset: 0x520
                  Access: RO



Altera Corporation                                                                                   NAND Flash Controller

                                                                                                          Send Feedback
<!-- p.14-113 (pdf 963) -->
cv_5v4
2020.02.28                                                                                                       err_page_addr3       14-113

                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                    Bit Fields

             31        30       29      28       27   26     25     24      23        22      21    20      19        18         17     16

                                                                    Reserved

             15        14       13      12       11   10     9      8           7     6        5    4        3        2          1      0

                                      Reserved                                                           value
                                                                                                         RO 0x0



             page_cnt3 Fields

             Bit                     Name                                       Description                                Access     Reset
             7:0     value                            Maintains a decrementing count of the number of                       RO         0x0
                                                      pages in the multi-page (pipeline and copyback)
                                                      command being executed.


             err_page_addr3
                 Erred page address bank 3


                       Module Instance                            Base Address                             Register Address
             nandregs                                      0xFFB80000                         0xFFB80530


                   Offset: 0x530
                   Access: RO
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                    Bit Fields

             31        30       29      28       27   26     25     24      23        22      21    20      19        18         17     16

                                                                    Reserved

             15        14       13      12       11   10     9      8           7     6        5    4        3        2          1      0

                                                                        value
                                                                     RO 0x0




 NAND Flash Controller                                                                                                       Altera Corporation

         Send Feedback
<!-- p.14-114 (pdf 964) -->
                                                                                                                                    cv_5v4
   14-114         err_block_addr3                                                                                                2020.02.28

            err_page_addr3 Fields

            Bit                     Name                                    Description                             Access      Reset
         15:0        value                       Holds the page address that resulted in a failure on                 RO         0x0
                                                 program or erase operation.


            err_block_addr3
                Erred block address bank 3


                       Module Instance                       Base Address                              Register Address
            nandregs                                  0xFFB80000                          0xFFB80540


                  Offset: 0x540
                  Access: RO
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                Bit Fields

            31        30       29      28   27   26     25     24       23        22      21    20      19     18          17     16

                                                               Reserved

            15        14       13      12   11   10      9      8           7     6        5    4        3     2           1      0

                                                                    value
                                                                RO 0x0



            err_block_addr3 Fields

            Bit                     Name                                    Description                             Access      Reset
         15:0        value                       Holds the block address that resulted in a failure on                RO         0x0
                                                 program or erase operation.


      ECC registers Register Descriptions

                  Offset: 0x650

                  ECCCorInfo_b01 on page 14-115
                  ECC Error correction Information register. Controller updates this register when it completes a
                  transaction. The values are held in this register till a new transaction completes.




Altera Corporation                                                                                                 NAND Flash Controller

                                                                                                                       Send Feedback
<!-- p.14-115 (pdf 965) -->
cv_5v4
2020.02.28                                                                                                     ECCCorInfo_b01       14-115

                   ECCCorInfo_b23 on page 14-116
                   ECC Error correction Information register. Controller updates this register when it completes a
                   transaction. The values are held in this register till a new transaction completes.

             ECCCorInfo_b01
                ECC Error correction Information register. Controller updates this register when it completes a
                transaction. The values are held in this register till a new transaction completes.


                        Module Instance                           Base Address                           Register Address
             nandregs                                      0xFFB80000                       0xFFB80650


                   Offset: 0x650
                   Access: RO
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                     Bit Fields

             31        30       29      28     27     26     25     24       23     22      21    20      19        18         17     16

                                                                    Reserved

             15        14       13      12     11     10      9      8        7     6        5    4        3        2          1      0

        uncor_                          max_errors_b1                      uncor                       max_errors_b0
        err_b1                                                             _err_
                                             RO 0x0                                                       RO 0x0
                                                                             b0
        RO 0x0
                                                                             RO
                                                                            0x0



             ECCCorInfo_b01 Fields

             Bit                     Name                                     Description                                Access     Reset
             15      uncor_err_b1                     Uncorrectable error occurred while reading pages for                RO         0x0
                                                      last transaction in Bank1. Uncorrectable errors also
                                                      generate interrupts in intr_statusx register.

         14:8        max_errors_b1                    Maximum of number of errors corrected per sector in                 RO         0x0
                                                      Bank1. This field is not valid for uncorrectable errors.
                                                      A value of zero indicates that no ECC error occurred
                                                      in last completed transaction.

             7       uncor_err_b0                     Uncorrectable error occurred while reading pages for                RO         0x0
                                                      last transaction in Bank0. Uncorrectable errors also
                                                      generate interrupts in intr_statusx register.




 NAND Flash Controller                                                                                                     Altera Corporation

         Send Feedback
<!-- p.14-116 (pdf 966) -->
                                                                                                                                       cv_5v4
   14-116         ECCCorInfo_b23                                                                                                    2020.02.28

            Bit                     Name                                     Description                               Access      Reset
          6:0        max_errors_b0                   Maximum of number of errors corrected per sector in                 RO         0x0
                                                     Bank0. This field is not valid for uncorrectable errors.
                                                     A value of zero indicates that no ECC error occurred
                                                     in last completed transaction.


            ECCCorInfo_b23
               ECC Error correction Information register. Controller updates this register when it completes a
               transaction. The values are held in this register till a new transaction completes.


                      Module Instance                            Base Address                           Register Address
            nandregs                                      0xFFB80000                       0xFFB80660


                  Offset: 0x660
                  Access: RO
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                    Bit Fields

            31        30       29      28     27     26     25     24       23     22      21    20      19       18          17     16

                                                                   Reserved

            15        14       13      12     11     10      9      8        7     6        5    4        3       2           1      0

        uncor_                         max_errors_b3                      uncor                       max_errors_b2
        err_b3                                                            _err_
                                            RO 0x0                                                       RO 0x0
                                                                            b2
        RO 0x0
                                                                            RO
                                                                           0x0



            ECCCorInfo_b23 Fields

            Bit                     Name                                     Description                               Access      Reset
          15         uncor_err_b3                    Uncorrectable error occurred while reading pages for                RO         0x0
                                                     last transaction in Bank3. Uncorrectable errors also
                                                     generate interrupts in intr_statusx register.

         14:8        max_errors_b3                   Maximum of number of errors corrected per sector in                 RO         0x0
                                                     Bank3. This field is not valid for uncorrectable errors.
                                                     A value of zero indicates that no ECC error occurred
                                                     in last completed transaction.




Altera Corporation                                                                                                    NAND Flash Controller

                                                                                                                          Send Feedback
<!-- p.14-117 (pdf 967) -->
cv_5v4
2020.02.28                                                                         DMA registers Register Descriptions     14-117

             Bit                Name                                   Description                            Access      Reset
             7       uncor_err_b2                Uncorrectable error occurred while reading pages for           RO         0x0
                                                 last transaction in Bank2. Uncorrectable errors also
                                                 generate interrupts in intr_statusx register.

             6:0     max_errors_b2               Maximum of number of errors corrected per sector in            RO         0x0
                                                 Bank2. This field is not valid for uncorrectable errors.
                                                 A value of zero indicates that no ECC error occurred
                                                 in last completed transaction.


      DMA registers Register Descriptions

                   Offset: 0x700

                   dma_enable on page 14-117
                   dma_intr on page 14-118
                   DMA interrupt register
                   dma_intr_en on page 14-119
                   Enables corresponding interrupt bit in dma interrupt register
                   target_err_addr_lo on page 14-119
                   Transaction address for which controller initiator interface received an ERROR target response.
                   target_err_addr_hi on page 14-120
                   Transaction address for which controller initiator interface received an ERROR target response.
                   flash_burst_length on page 14-120
                   chip_interleave_enable_and_allow_int_reads on page 14-121
                   no_of_blocks_per_lun on page 14-122
                   lun_status_cmd on page 14-123
                   Indicates the command to be sent while checking status of the next LUN.

             dma_enable



                        Module Instance                      Base Address                         Register Address
             nandregs                                  0xFFB80000                    0xFFB80700


                   Offset: 0x700
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.



 NAND Flash Controller                                                                                            Altera Corporation

         Send Feedback
<!-- p.14-118 (pdf 968) -->
                                                                                                                                  cv_5v4
   14-118         dma_intr                                                                                                     2020.02.28

                                                                 Bit Fields

            31        30       29      28   27   26     25       24      23     22      21    20      19     18          17     16

                                                                 Reserved

            15        14       13      12   11   10     9        8        7     6        5    4        3     2           1       0

                                                            Reserved                                                           flag
                                                                                                                              RW 0x0



            dma_enable Fields

            Bit                     Name                                  Description                             Access      Reset
            0        flag                        Enables data DMA operation in the controller 1 -                   RW         0x0
                                                 Enable DMA 0 - Disable DMA


            dma_intr
              DMA interrupt register


                      Module Instance                         Base Address                           Register Address
            nandregs                                  0xFFB80000                        0xFFB80720


                  Offset: 0x720
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                 Bit Fields

            31        30       29      28   27   26     25       24      23     22      21    20      19     18          17     16

                                                                 Reserved

            15        14       13      12   11   10     9        8        7     6        5    4        3     2           1       0

                                                            Reserved                                                          target_
                                                                                                                               error
                                                                                                                              RW 0x0



            dma_intr Fields

            Bit                     Name                                  Description                             Access      Reset
            0        target_error                Controller initiator interface received an ERROR                   RW         0x0
                                                 target response for a transaction.




Altera Corporation                                                                                               NAND Flash Controller

                                                                                                                     Send Feedback
<!-- p.14-119 (pdf 969) -->
cv_5v4
2020.02.28                                                                                                  dma_intr_en       14-119

             dma_intr_en
               Enables corresponding interrupt bit in dma interrupt register


                       Module Instance                         Base Address                           Register Address
             nandregs                                  0xFFB80000                        0xFFB80730


                   Offset: 0x730
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                  Reserved

             15        14       13      12   11   10     9        8        7     6        5    4        3     2          1       0

                                                             Reserved                                                         target_
                                                                                                                               error
                                                                                                                              RW 0x0



             dma_intr_en Fields

             Bit                     Name                                  Description                             Access     Reset
             0       target_error                 Controller initiator interface received an ERROR                  RW         0x0
                                                  target response for a transaction.


             target_err_addr_lo
                 Transaction address for which controller initiator interface received an ERROR target response.


                       Module Instance                         Base Address                           Register Address
             nandregs                                  0xFFB80000                        0xFFB80740


                   Offset: 0x740
                   Access: RO
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.




 NAND Flash Controller                                                                                               Altera Corporation

         Send Feedback
<!-- p.14-120 (pdf 970) -->
                                                                                                                                    cv_5v4
   14-120         target_err_addr_hi                                                                                             2020.02.28

                                                                Bit Fields

            31        30       29      28   27   26     25      24      23        22      21    20      19     18          17     16

                                                                Reserved

            15        14       13      12   11   10      9      8           7     6        5    4        3     2           1      0

                                                                    value
                                                                 RO 0x0



            target_err_addr_lo Fields

            Bit                     Name                                    Description                             Access      Reset
         15:0        value                       Least significant 16 bits                                            RO         0x0



            target_err_addr_hi
                Transaction address for which controller initiator interface received an ERROR target response.


                       Module Instance                       Base Address                              Register Address
            nandregs                                  0xFFB80000                          0xFFB80750


                  Offset: 0x750
                  Access: RO
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                Bit Fields

            31        30       29      28   27   26     25      24      23        22      21    20      19     18          17     16

                                                                Reserved

            15        14       13      12   11   10      9      8           7     6        5    4        3     2           1      0

                                                                    value
                                                                 RO 0x0



            target_err_addr_hi Fields

            Bit                     Name                                    Description                             Access      Reset
         15:0        value                       Most significant 16 bits                                             RO         0x0



            flash_burst_length



Altera Corporation                                                                                                 NAND Flash Controller

                                                                                                                       Send Feedback
<!-- p.14-121 (pdf 971) -->
cv_5v4
2020.02.28                                                                        chip_interleave_enable_and_allow_int_reads          14-121

                       Module Instance                            Base Address                             Register Address
             nandregs                                      0xFFB80000                         0xFFB80770


                   Offset: 0x770
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                     Bit Fields

             31        30       29      28       27   26     25     24       23       22      21    20      19     18         17        16

                                                                    reserved
                                                                     RW 0x0

             15        14       13      12       11   10      9      8        7        6       5     4       3     2          1            0

                                      reserved                                     Reserved        conti    Reserved               value
                                                                                                   nous_
                                       RW 0x0                                                                                      RW 0x1
                                                                                                   burst
                                                                                                     RW
                                                                                                    0x0



             flash_burst_length Fields

             Bit                     Name                                     Description                               Access        Reset
         31:8        reserved                         Reserved                                                           RW            0x0

             4       continous_burst                  When this bit is set, the Data DMA will burst the                  RW            0x0
                                                      entire page from/to the flash device. Please make sure
                                                      that the host system can provide/sink data at a fast
                                                      pace to avoid unnecessary pausing of data on the
                                                      device interface.

             1:0     value                            Sets the burst used by data dma for transferring data              RW            0x1
                                                      to/from flash device. This burst length is different and
                                                      is larger than the burst length on the host bus so that
                                                      larger amount of data can be transferred to/from
                                                      device, descreasing controller data transfer overhead
                                                      in the process. 00 - 64 bytes, 01 - 128 bytes, 10 - 256
                                                      bytes, 11 - 512 bytes. The host burst size multiplied by
                                                      the number of outstanding requests on the host side
                                                      should be greater than equal to this value. If not, the
                                                      device side burst length will be equal to host side
                                                      burst length.


             chip_interleave_enable_and_allow_int_reads


 NAND Flash Controller                                                                                                    Altera Corporation

         Send Feedback
<!-- p.14-122 (pdf 972) -->
                                                                                                                                    cv_5v4
   14-122         no_of_blocks_per_lun                                                                                           2020.02.28

                      Module Instance                          Base Address                          Register Address
            nandregs                                    0xFFB80000                      0xFFB80780


                  Offset: 0x780
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                 Bit Fields

            31        30       29      28   27    26      25     24      23     22      21    20      19      18          17      16

                                                                 Reserved

            15        14       13      12   11    10      9      8        7     6        5     4       3      2           1       0

                                             Reserved                                        allow         Reserved              chip_
                                                                                             _int_                             interlea
                                                                                             reads                                ve_
                                                                                               _                                enable
                                                                                             withi
                                                                                                                                RW 0x0
                                                                                               n_
                                                                                              luns
                                                                                               RW
                                                                                              0x1



            chip_interleave_enable_and_allow_int_reads Fields

            Bit                     Name                                  Description                              Access      Reset
            4        allow_int_reads_            This bit informs the controller to enable or disable                RW          0x1
                     within_luns                 simultaneous read accesses to different LUNS in the
                                                 same bank. This bit is of importance only if the
                                                 controller supports interleaved operations among
                                                 LUNs and if the device has multiple LUNS. If the bit
                                                 is disabled, the controller will send read commands to
                                                 different LUNS of of the same bank only sequentially
                                                 and if enabled, the controller will issue simultaneous
                                                 read accesses to LUNS of same bank if required. [list]
                                                 [*]1 - Enable [*]0 - Disable[/list]

            0        chip_interleave_            This bit informs the controller to enable or disable                RW          0x0
                     enable                      interleaving among banks/LUNS to increase the net
                                                 performance of the controller. [list][*]1 - Enable
                                                 interleaving [*]0 - Disable Interleaving[/list]


            no_of_blocks_per_lun




Altera Corporation                                                                                                NAND Flash Controller

                                                                                                                      Send Feedback
<!-- p.14-123 (pdf 973) -->
cv_5v4
2020.02.28                                                                                                    lun_status_cmd       14-123

                       Module Instance                            Base Address                          Register Address
             nandregs                                   0xFFB80000                         0xFFB80790


                   Offset: 0x790
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                    Bit Fields

             31        30       29      28   27    26        25     24      23     22      21    20      19        18         17     16

                                                                    Reserved

             15        14       13      12   11    10        9      8        7     6        5    4        3        2          1      0

                                                  Reserved                                                               value
                                                                                                                        RW 0xF



             no_of_blocks_per_lun Fields

             Bit                     Name                                    Description                                Access     Reset
             3:0     value                         Indicates the first block of next LUN. This informa‐                  RW         0xF
                                                   tion is used for extracting the target LUN during LUN
                                                   interleaving. After Initialization, if the controller
                                                   detects an ONFi device, this field is automatically
                                                   updated by the controller. For other devices, software
                                                   will need to write to this register for proper
                                                   interleaving. The value in this register is interpreted as
                                                   follows- [list][*]0 - Next LUN starts from 1024. [*]1 -
                                                   Next LUN starts from 2048. [*]2 - Next LUN starts
                                                   from 4096 and so on... [/list]


             lun_status_cmd
                Indicates the command to be sent while checking status of the next LUN.


                       Module Instance                            Base Address                          Register Address
             nandregs                                   0xFFB80000                         0xFFB807A0


                   Offset: 0x7A0
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

 NAND Flash Controller                                                                                                    Altera Corporation

         Send Feedback
<!-- p.14-124 (pdf 974) -->
                                                                                                                           cv_5v4
   14-124         lun_status_cmd                                                                                        2020.02.28

                                                             Bit Fields

            31        30     29      28   27   26     25    24       23        22      21   20   19   18          17     16

                                                            Reserved

            15        14     13      12   11   10     9      8           7     6       5    4    3    2           1      0

                                                                 value
                                                            RW 0x7878



            lun_status_cmd Fields

            Bit                   Name                                   Description                       Access      Reset
         15:0        value                     [list][*]7:0 - Indicates the command to check the             RW        0x7878
                                               status of the first LUN/Die. [*]15:8 - Indicates the
                                               command to check the status of the other LUN/Die.[/
                                               list]




Altera Corporation                                                                                        NAND Flash Controller

                                                                                                              Send Feedback
