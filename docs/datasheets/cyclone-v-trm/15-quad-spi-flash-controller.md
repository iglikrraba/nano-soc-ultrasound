<!-- source: cv_5v4.pdf | pdf pages 1118-1178 | printed pages 16-1 to 16-61 | revision 5v4 (2020.02.28, Quartus Prime 20.1) -->
<!-- cite as: chapter file + printed page, never the PDF page -->

# 16. Quad SPI Flash Controller

<!-- no printed page (pdf 1118) -->
        2020.02.28
                                                                                               Quad SPI Flash Controller
                                                                                                                                                                         16
       cv_5v4                       Subscribe                 Send Feedback


                The hard processor system (HPS) provides a quad serial peripheral interface (SPI) flash controller for
                access to serial NOR flash devices. The quad SPI flash controller supports standard SPI flash devices as
                well as high-performance dual and quad SPI flash devices. The quad SPI flash controller is based on
                Cadence Quad SPI Flash Controller (QSPI_FLASH_CTRL).


    Features of the Quad SPI Flash Controller
                The quad SPI flash controller supports the following features:
                • Single, dual, and quad I/O commands
                • Device frequencies up to 108 MHz()
                • Direct access and indirect access modes
                • External direct memory access (DMA) controller support for indirect transfers
                • Configurable clock polarity and phase
                • Supports 108 MHz (MAX) clock frequency for all protocols in single transfer rate (STR) mode.(53)
                • Programmable write-protected regions
                • Programmable delays between transactions
                • Programmable device sizes
                • Read data capture tuning
                • Local buffering with error correction code (ECC) logic for indirect transfers
                • Up to four devices
                • Supports the Micron N25Q512A (512 Mb, 108 MHz) and Micron N25Q00AA (1024 Mb, 108 MHz)
                  Quad SPI flash memories that are verified working with the HPS
                • eXecute-In-Place (XIP) mode
                Related Information
                Supported Flash Devices for Cyclone V and Arria V SoC
                For more information, refer to the supported QSPI flash devices section on this page.




        ()
           The quad SPI controller supports any device frequencies, but this speed is limited by the supported flash
           devices.
      (53)
           This QSPI controller does not support Double Transfer Rate (DTR) mode.

     Intel Corporation. All rights reserved. Intel, the Intel logo, Altera, Arria, Cyclone, Enpirion, MAX, Nios, Quartus and Stratix words and logos are trademarks of
     Intel Corporation or its subsidiaries in the U.S. and/or other countries. Intel warrants performance of its FPGA and semiconductor products to current                 ISO
     specifications in accordance with Intel's standard warranty, but reserves the right to make changes to any products and services at any time without notice.        9001:2015
     Intel assumes no responsibility or liability arising out of the application or use of any information, product, or service described herein except as expressly     Registered
     agreed to in writing by Intel. Intel customers are advised to obtain the latest version of device specifications before relying on any published information
     and before placing orders for products or services.
     *Other names and brands may be claimed as the property of others.

www.altera.com
101 Innovation Drive, San Jose, CA 95134
<!-- p.16-2 (pdf 1119) -->
                                                                                                                                 cv_5v4
    16-2        Quad SPI Flash Controller Block Diagram and System Integration                                                2020.02.28



      Quad SPI Flash Controller Block Diagram and System Integration
      Figure 16-1: Quad SPI Flash Controller Block Diagram and System Integration


                              Quad SPI Flash Controller
                               DMA
                DMA         Peripheral           DMA Peripheral
              Controller     Request            Request Controller
                             Interface
                                                                                                    SPI PHY
                                ECC
                              Signals                             Indirect
              System                                                                                   TX
                                           SRAM                   Access
              Manager                                                                                 FIFO
                                                                 Controller


                                                                   Direct                 Flash
                                                                                                       RX
                                                                  Access                Command
                                                                                                      FIFO
                                                                 Controller             Generator                           SPI Flash
                            Data Slave   Data Slave                                                                         Device
                             Interface   Controller                                                                         Interface
                   L3                                                STIG
             Interconnect




                                                                        CSRs                           SPI
                                                                                                     Control
                                                                                                      Logic



                                                             Register Slave Interface




                                                                L4 Peripheral Bus



                The quad SPI controller consists of the following blocks and interfaces:
                • Register slave interface—Slave interface that provides access to the control and status registers (CSRs)
                • Data slave controller—Slave interface and controller that provides the following functionality:
                  • Performs data transfers to and from the level 3 (L3) interconnect
                  • Validates incoming accesses
                  • Performs byte or half-word reordering
                  • Performs write protection
                  • Forwards transfer requests to direct and indirect controller
                • Direct access controller—provides memory-mapped slaves direct access to the flash memory
                • Indirect access controller—provides higher-performance access to the flash memory through local
                  buffering and software transfer requests



Altera Corporation                                                                                           Quad SPI Flash Controller

                                                                                                                    Send Feedback
<!-- p.16-3 (pdf 1120) -->
cv_5v4
2020.02.28                                                                                           Interface Signals     16-3

                • Software triggered instruction generator (STIG)—generates flash commands through the flash
                  command register (flashcmd) and provides low-level access to flash memory
                • Flash command generator—generates flash command and address instructions based on instructions
                  from the direct and indirect access controllers or the STIG
                • DMA peripheral request controller—issues requests to the DMA peripheral request interface to
                  communicate with the external DMA controller
                • SPI PHY—serially transfers data and commands to the external SPI flash devices


      Interface Signals
                The quad SPI controller provides four chip select outputs to allow control of up to four external quad SPI
                flash devices. The outputs serve different purposes depending on whether the device is used in single, dual,
                or quad operation mode. The following table lists the I/O pin use of the quad SPI controller interface
                signals for each operation mode.

      Table 16-1: Interface Signals
             Signal                 Mode                        Direction                             Function
                         Single                       Output                         Data output 0
             data[0]
                         Dual or quad                 Bidirectional                  Data I/O 0
                         Single                       Input                          Data input 0
             data[1]
                         Dual or quad                 Bidirectional                  Data I/O 1
                         Single or dual               Output                         Active low write protect
             data[2]
                         Quad                         Bidirectional                  Data I/O 2
             data[3]     Single, dual, or quad        Bidirectional                  Data I/O 3
             ss_n[0]                                                                 Active low slave select 0
             ss_n[1]                                                                 Active low slave select 1
                         Single, dual, or quad        Output
             ss_n[2]                                                                 Active low slave select 2
             ss_n[3]                                                                 Active low slave select 3
             sclk        Single, dual, or quad        Output                         Serial Clock



      Functional Description of the Quad SPI Flash Controller

      Overview
                The quad SPI flash controller uses the register slave interface to select the operation modes and configure
                the data slave interface for data transfers. The quad SPI flash controller uses the data slave interface for
                direct and indirect accesses, and the register slave interface for software triggered instruction generator
                (STIG) operation and SPI legacy mode accesses.
                Accesses to the data slave are forwarded to the direct or indirect access controller. If the access address is
                within the configured indirect address range, the access is sent to the indirect access controller.


 Quad SPI Flash Controller                                                                                       Altera Corporation

         Send Feedback
<!-- p.16-4 (pdf 1121) -->
                                                                                                                                 cv_5v4
    16-4       Data Slave Interface                                                                                           2020.02.28

      Data Slave Interface
               The quad SPI flash controller uses the data slave interface for direct, indirect, and SPI legacy mode
               accesses.
               The data slave interface is 32 bits wide and permits byte, half-word, and word accesses. For write accesses,
               incrementing burst lengths of 1, 4, 8 and 16 are supported. For read accesses, all burst types and sizes are
               supported.

      Direct Access Mode
               Direct access mode is memory mapped and can be used to both access and directly execute code from
               external FLASH memory. Any incoming AMBA data slave interface access that is not recognized as being
               within the programmable indirect trigger region is assumed to be a direct access and is serviced by the
               direct access controller.
               Note: Accesses that use the direct access controller do not use the embedded SRAM.

           Data Slave Remapping Example
      Figure 16-2: Data Slave Remapping Example

                                                                                                 Offsets
                                                                                               0x01000000




                                                                                               0x00300000
                                                        Map to Offset
                                                         0x00200000                            0x00200000


                                       Data                                                    0x00100000
                                                   1 MB
                                      Slave    Address Range      Map to Offset 0
                                      Access                                                    0x00000000
                                                Data Slave                     16-MB Flash Memory


               To remap the data slave to access other 1 MB regions of the flash device, enable address remapping in the
               enable Arm AMBA advanced high speed bus (AHB) address remapping field (enahbremap) of the cfg
               register. All incoming data slave accesses remap to the offset specified in the remap address register
               (remapaddr).
               The 20 LSBs of incoming addresses are used for accessing the 1 MB region and the higher bits are ignored.
               Note: The quad SPI controller does not issue any error status for accesses that lie outside the connected
                     flash memory space.




Altera Corporation                                                                                           Quad SPI Flash Controller

                                                                                                                    Send Feedback
<!-- p.16-5 (pdf 1122) -->
cv_5v4
2020.02.28                                                                                                      AHB       16-5

             AHB
                The data slave interface is throttled as the read or write burst is carried out. The latency is designed to be as
                small as possible and is kept to a minimum when the use of XIP read instructions are enabled.
                 FLASH erase operations, which may be required before a page write, are triggered by software using the
                 documented programming interface. They are not issued automatically.
                 Once a page program cycle has been started, the QSPI Flash Controller will automatically poll for the
                 write cycle to complete before allowing any further data slave interface accesses to complete. This is
                 achieved by holding any subsequent AHB direct accesses in wait state.

      Indirect Access Mode
                 In indirect access mode, flash data is temporarily buffered in the quad SPI controller’s static RAM
                 (SRAM). Software controls and triggers indirect accesses through the register slave interface. The
                 controller transfers data through the data slave interface.

             Indirect Read Operation
                 An indirect read operation reads data from the flash memory, places the data into the SRAM, and
                 transfers the data to an external master through the data slave interface. The indirect read operations are
                 controlled by the following registers:
                 •   Indirect read transfer register (indrd)
                 •   Indirect read transfer watermark register (indrdwater)
                 •   Indirect read transfer start address register (indrdstaddr)
                 •   Indirect read transfer number bytes register (indrdcnt)
                 •   Indirect address trigger register (indaddrtrig)
                 These registers need to be configured prior to issuing indirect read operations. The start address needs to
                 be defined in the indrdstaddr register and the total number of bytes to be fetched is specified in the
                 indircnt register. Writing 1 to the start indirect read bit (start) of the indrd register triggers the indirect
                 read operation from the flash memory to populate the SRAM with the returned data.
                 To read data from the flash device into the SRAM, an external master issues 32-bit read transactions to the
                 data slave interface. The address of the read access must be in the indirect address range. You can
                 configure the indirect address through the indaddrtrig register. The external master can issue 32-bit
                 reads until the last word of an indirect transfer. On the final read, the external master may issue a 32-bit,
                 16-bit or 8-bit read to complete the transfer. If there are less than four bytes of data to read on the last
                 transfer, the external master can still issue a 32-bit read and the quad SPI controller will pad the upper bits
                 of the response data with zeros.
                 Assuming the requested data is present in the SRAM at the time the data slave read is received by the quad
                 SPI controller, the data is fetched from SRAM and the response to the read burst is achieved with
                 minimum latency. If the requested data is not immediately present in the SRAM, the data slave interface
                 enters a wait state until the data has been read from flash memory into SRAM. Once the data has been
                 read from SRAM by the external master, the quad SPI controller frees up the associated resource in the
                 SRAM. If the SRAM is full, reads on the SPI interface are backpressured until space is available in the
                 SRAM. The quad SPI controller completes any current read burst, waits for SRAM to free up, and issues a
                 new read burst at the address where the previous burst was terminated.
                 The processor can also use the SRAM fill level in the SRAM fill register (sramfill) to control when data
                 should be fetched from the SRAM.




 Quad SPI Flash Controller                                                                                      Altera Corporation

         Send Feedback
<!-- p.16-6 (pdf 1123) -->
                                                                                                                           cv_5v4
    16-6       Indirect Write Operation                                                                                 2020.02.28

               Alternatively, you can configure the fill level watermark of the SRAM in the indrdwater register. When
               the SRAM fill level passes the watermark level, the indirect transfer watermark interrupt is generated. You
               can disable this watermark feature by writing a value of all zeroes to the indrdwater register.
               For the final bytes of data read by the quad SPI controller and placed in the SRAM, if the watermark level
               is greater than zero, the indirect transfer watermark interrupt is generated even when the actual SRAM fill
               level has not risen above the watermark.
               If the address of the read access is outside the range of the indirect trigger address, one of the following
               actions occurs:
               • When direct access mode is enabled, the read uses direct access mode.
               • When direct access mode is disabled, the slave returns an error back to the requesting master.
               You can cancel an indirect operation by setting the cancel indirect read bit (cancel) of the indrd register
               to 1. For more information, refer to the “Indirect Read Operation with DMA Disabled” section.
               Related Information
               Indirect Read Operation with DMA Disabled on page 16-16

           Indirect Write Operation
               An indirect write operation programs data from the SRAM to the flash memory. The indirect write
               operations are controlled by the following registers:
               •     Indirect write transfer register (indwr)
               •     Indirect write transfer watermark register (indwrwater)
               •     Indirect write transfer start address register (indwrstaddr)
               •     Indirect write transfer number bytes register (indwrcnt)
               •     indaddrtrig register

               These registers need to be configured prior to issuing indirect write operations. The start address needs to
               be defined in the indwrstaddr register and the total number of bytes to be written is specified in the
               indwrcnt register. The start indirect write bit (start) of the indwr register triggers the indirect write
               operation from the SRAM to the flash memory.
               To write data from the SRAM to the flash device, an external master issues 32-bit write transactions to the
               data slave. The address of the write access must be in the indirect address range. You can configure the
               indirect address through the indaddrtrig register. The external master can issue 32-bit writes until the
               last word of an indirect transfer. On the final write, the external master may issue a 32-bit, 16-bit or 8-bit
               write to complete the transfer. If there are less than four bytes of data to write on the last transfer, the
               external master can still issue a 32-bit write and the quad SPI controller discards the extra bytes.
               The SRAM size can limit the amount of data that the quad SPI controller can accept from the external
               master. If the SRAM is not full at the point of the write access, the data is pushed to the SRAM with
               minimum latency. If the external master attempts to push more data to the SRAM than the SRAM can
               accept, the quad SPI controller backpressures the external master with wait states. When the SRAM
               resource is freed up by pushing the data from SRAM to the flash memory, the SRAM is ready to receive
               more data from the external master. When the SRAM holds an equal or greater number of bytes than the
               size of a flash page, or when the SRAM holds all the remaining bytes of the current indirect transfer, the
               quad SPI controller initiates a write operation to the flash memory.
               The processor can also use the SRAM fill level, in the sramfill register, to control when to write more
               data into the SRAM.
               Alternatively, you can configure the fill level watermark of the SRAM in the indwrwater register. When
               the SRAM fill level falls below the watermark level, an indirect transfer watermark interrupt is generated
               to tell the software to write the next page of data to the SRAM. Because the quad SPI controller initiates


Altera Corporation                                                                                     Quad SPI Flash Controller

                                                                                                               Send Feedback
<!-- p.16-7 (pdf 1124) -->
cv_5v4
2020.02.28                                                                             Consecutive Reads and Writes      16-7

                non-end-of-data writes to the flash memory only when the SRAM contains a full flash page of data, you
                must set the watermark level to a value greater than one flash page to avoid the system stalling. You can
                disable this watermark feature by writing a value of all ones to the indwrwater register.
                If the address of the write access is outside the range of the indirect trigger address, one of the following
                actions occurs:
                • When direct access mode is enabled, the write uses direct access mode.
                • When direct access mode is disabled, the slave returns an error back to the requesting master.
                You can cancel an indirect operation by setting the cancel indirect write bit (cancel) of the indwr register
                to 1. For more information, refer to the “Indirect Write Operation with DMA Disabled” section.
                Related Information
                Indirect Write Operation with DMA Disabled on page 16-17

             Consecutive Reads and Writes
                It is possible to trigger two indirect operations at a time by triggering the start bit of the indrd or indwr
                register twice in short succession. The second operation can be triggered while the first operation is in
                progress. For example, software may trigger an indirect read or write operation while an indirect write
                operation is in progress. The corresponding start and count registers must be configured properly before
                software triggers each transfer operation.
                This approach allows for a short turnaround time between the completion of one indirect operation and
                the start of a second operation. Any attempt to queue more than two operations causes the indirect read
                reject interrupt to be generated.

      SPI Legacy Mode
                SPI legacy mode allows software to access the internal TX FIFO and RX FIFO buffers directly, thus
                bypassing the direct, indirect and STIG controllers. Software accesses the TX FIFO and RX FIFO buffers
                by writing any value to any address through the data slave while legacy mode is enabled. You can enable
                legacy mode with the legacy IP mode enable bit (enlegacyip) of the cfg register.
                Legacy mode allows the user to issue any flash instruction to the flash device, but imposes a heavy software
                overhead in order to manage the fill levels of the FIFO buffers effectively. The legacy SPI mode is bidirec‐
                tional in nature, with data continuously being transferred both directions while the chip select is enabled.
                If the driver only needs to read data from the flash device, dummy data must be written to ensure the chip
                select stays active, and vice versa for write transactions.
                For example, to perform a basic read of four bytes to a flash device that has three address bytes, software
                must write a total of eight bytes to the TX FIFO buffer. The first byte would be the instruction opcode, the
                next three bytes are the address, and the final four bytes would be dummy data to ensure the chip select
                stays active while the read data is returned. Similarly, because eight bytes were written to the TX FIFO
                buffer, software should expect eight bytes to be returned in the RX FIFO buffer. The first four bytes of this
                would be discarded, leaving the final four bytes holding the data read from the device.
                Because the TX FIFO and RX FIFO buffers are four bytes deep each, software must maintain the FIFO
                buffer levels to ensure the TX FIFO buffer does not underflow and the RX FIFO buffer does not overflow.
                Interrupts are provided to indicate when the fill levels pass the watermark levels, which are configurable
                through the TX threshold register (txtresh) and RX threshold register (rxtresh).




 Quad SPI Flash Controller                                                                                     Altera Corporation

         Send Feedback
<!-- p.16-8 (pdf 1125) -->
                                                                                                                         cv_5v4
    16-8       Register Slave Interface                                                                               2020.02.28

      Register Slave Interface
               The quad SPI flash controller uses the register slave interface to configure the quad SPI controller through
               the quad SPI configuration registers, and to access flash memory under software control, through the
               flashcmd register in the STIG.

      STIG Operation
               The Software Triggered Instruction Generator (STIG) is used to access the volatile and non-volatile
               configuration registers, the legacy SPI status register, and other status and protection registers. The STIG
               also is used to perform ERASE functions. The direct and indirect access controllers are used only to
               transfer data. The flashcmd register uses the following parameters to define the command to be issued to
               the flash device:
               •     Instruction opcode
               •     Number of address bytes
               •     Number of dummy bytes
               •     Number of write data bytes
               •     Write data
               •     Number of read data bytes
               The address is specified through the flash command address register (flashcmdaddr). Once these settings
               have been specified, software can trigger the command with the execute command field (execcmd) of the
               flashcmd register and wait for its completion by polling the command execution status bit (cmdexecstat)
               of the flashcmd register. A maximum of eight data bytes may be read from the flash command read data
               lower (flashcmdrddatalo) and flash command read data upper (flashcmdrddataup) registers or written
               to the flash command write data lower (flashcmdwrdatalo) and flash command write data upper
               (flashcmdwrdataup) registers per command.
               Commands issued through the STIG have a higher priority than all other read accesses and therefore
               interrupt any read commands being requested by the direct or indirect controllers. However, the STIG
               does not interrupt a write sequence that may have been issued through the direct or indirect access
               controller. In these cases, it might take a long time for the cmdexecstat bit of the flashcmd register
               indicates the operation is complete.
               Note: Intel recommends using the STIG instead of the SPI legacy mode to access the flash device registers
                     and perform erase operations.

      Local Memory Buffer
               The SRAM local memory buffer is a 128 by 32-bit (512 total bytes) memory and includes support for error
               correction code (ECC). The ECC logic provides outputs to notify the system manager when single-bit
               correctable errors are detected (and corrected) and when double-bit uncorrectable errors are detected. The
               ECC logic also allows the injection of single- and double-bit errors for test purposes.
               You must initialize memory data before enabling ECC to prevent spurious ECC interrupts when you
               enable ECC for the first time.
               Follow these steps to enable ECC:
               1. Turn on the ECC hardware, but disable the interrupts.
               2. Initialize the SRAM in the NAND.
               3. Clear the ECC event bits, because these bits may have become asserted after Step 1.
               4. Enable the ECC interrupts now that the ECC bits have been set.




Altera Corporation                                                                                   Quad SPI Flash Controller

                                                                                                            Send Feedback
<!-- p.16-9 (pdf 1126) -->
cv_5v4
2020.02.28                                                                          DMA Peripheral Request Controller      16-9

                  The SRAM has two partitions, with the lower partition reserved for indirect read operations and the upper
                  partition reserved for indirect write operations, as shown in Figure 16-1. The size of each partition is
                  specified in the SRAM partition register (srampart), based on 32-bit word sizes. The number of locations
                  allocated to indirect read is (srampart +1); and the number of locations allocated to indirect write is (128
                  – srampart)(54). For example, to specify four bytes of storage, write the value 1. The value written to the
                  indirect read partition size field (addr) defines the number of entries reserved for indirect read operations.
                  For example, write the value 32 (0x20) to partition the 128-entry SRAM to 32 entries (25%) for read usage
                  and 96 entries (75%) for write usage.
                  Related Information
                  System Manager on page 6-1

      DMA Peripheral Request Controller
                  The DMA peripheral request controller is only used for the indirect mode of operation where data is
                  temporarily stored in the SRAM. The quad SPI flash controller uses the DMA peripheral request interface
                  to trigger the external DMA into performing data transfers between memory and the quad SPI controller.
                  There are two DMA peripheral request interfaces, one for indirect reads and one for indirect writes. The
                  DMA peripheral request controller can issue two types of DMA requests, single or burst, to the external
                  DMA. The number of bytes for each single or burst request is specified in the number of single bytes
                  (numsglreqbytes) and number of burst bytes (numburstreqbytes) fields of the DMA peripheral register
                  (dmaper). The DMA peripheral request controller splits the total amount of data to be transferred into a
                  number of DMA burst and single requests by dividing the total number of bytes by the number of bytes
                  specified in the burst request, and then dividing the remainder by the number of bytes in a single request.
                  Note: When programming the DMA controller, the burst request size must match the burst request size
                        set in the quad SPI controller to avoid quickly reaching an overflow or underflow condition.
                  For indirect reads, the DMA peripheral request controller only issues DMA requests after the data has
                  been retrieved from flash memory and written to SRAM. The rate at which DMA requests are issued
                  depends on the watermark level. The indrdwater register defines the minimum fill level in bytes at which
                  the DMA peripheral request controller can issue the DMA request. The higher this number is, the more
                  data that must be buffered in SRAM before the external DMA moves the data. When the SRAM fill level
                  passes the watermark level, the transfer watermark reached interrupt is generated.
                  For example, consider the following conditions:
                  • The total amount of data to be read using indirect mode is 256 bytes
                  • The SRAM watermark level is set at 128 bytes
                  • Software configures the burst type transfer size to 64 bytes
                  Under these conditions, the DMA peripheral request controller issues the first DMA burst request when
                  the SRAM fill level passes 128 bytes (the watermark level). The DMA peripheral request controller triggers
                  consecutive DMA burst requests as long as there is sufficient data in the SRAM to perform burst type
                  requests. In this example, DMA peripheral request controller can issue at least two consecutive DMA burst
                  requests to transfer a total of 128 bytes. If there is sufficient data in the SRAM, the DMA peripheral request
                  controller requests the third DMA burst immediately. Otherwise the DMA peripheral request controller
                  waits for the SRAM fill level to pass the watermark level again to trigger the next burst request. When the
                  watermark level is triggered, there is sufficient data in the SRAM to perform the third and fourth burst
                  requests to complete the entire transaction.
                  For the indirect writes, the DMA peripheral request controller issues DMA requests immediately after the
                  transfer is triggered and continues to do so until the entire indirect write transfer has been transferred. The

        (54)
               You cannot allocate all of the SRAM for writes.

 Quad SPI Flash Controller                                                                                       Altera Corporation

          Send Feedback
<!-- p.16-10 (pdf 1127) -->
                                                                                                                           cv_5v4
    16-10      Arbitration between Direct/Indirect Access Controller and STIG                                           2020.02.28

               rate at which DMA requests are issued depends on the watermark level. The indwrwater register defines
               the maximum fill level in bytes at which the controller can issue the first DMA burst or single request.
               When the SRAM fill level falls below the watermark level, the transfer watermark reached interrupt is
               generated. When there is one flash page of data in the SRAM, the quad SPI controller initiates the write
               operation from SRAM to the flash memory.
               Software can disable the DMA peripheral request interface with the endma field of the cfg register. If a
               master other than the DMA performs the data transfer for indirect operations, the DMA peripheral
               request interface must be disabled. By default, the indirect watermark registers are set to zero, which
               means the DMA peripheral request controller can issue DMA request as soon as possible.
               For more information about the HPS DMA controller, refer to the DMA Controller chapter in volume 3 of
               the Cyclone V Device Handbook.
                          ®



               Related Information
               DMA Controller on page 17-1

      Arbitration between Direct/Indirect Access Controller and STIG
               When multiple controllers are active simultaneously, a fixed-priority arbitration scheme is used to
               arbitrate between each interface and access the external FLASH. The fixed priority is defined as follows,
               highest priority first.
               1. The Indirect Access Write
               2. The Direct Access Write
               3. The STIG
               4. The Direct Access Read
               5. The Indirect Access Read
               Each controller is back pressured while waiting to be serviced.

      Configuring the Flash Device
               For read and write accesses, software must initialize the device read instruction register (devrd) and the
               device write instruction register (devwr). These registers include fields to initialize the instruction opcodes
               that should be used as well as the instruction type, and whether the instruction uses single, dual or quad
               pins for address and data transfer. To ensure the quad SPI controller can operate from a reset state, the
               opcode registers reset to opcodes compatible with single I/O flash devices.
               The quad SPI flash controller uses the instruction transfer width field (instwidth) of the devrd register to
               set the instruction transfer width for both reads and writes. There is no instwidth field in the devwr
               register. If instruction type is set to dual or quad mode, the address transfer width (addrwidth) and data
               transfer width (datawidth) fields of both registers are redundant because the address and data type is
               based on the instruction type. Thus, software can support the less common flash instructions where the
               opcode, address, and data are sent on two or four lanes. For most instructions, the opcodes are sent
               serially to the flash device, even for dual and quad instructions. One of the flash devices that supports
               instructions that can send the opcode over two or four lanes is the Micron N25Q128. For reference, Table
               16-2 and Table 16-3 show how software should configure the quad SPI controller for each specific read
               and write instruction, respectively, supported by the Micron N25Q128 device.




Altera Corporation                                                                                     Quad SPI Flash Controller

                                                                                                              Send Feedback
<!-- p.16-11 (pdf 1128) -->
cv_5v4
2020.02.28                                                                                    Configuring the Flash Device       16-11

      Table 16-2: Quad SPI Configuration for Micron N25Q128 Device (Read Instructions)
         Instruction         Lanes Used By   Lanes Used to    Lanes Used to        instwidth             addrwidth          datawidth
                                Opcode       Send Address       Send Data            Value                 Value              Value
             Read           1                1                1               0                      0                  0
             Fast read      1                1                1               0                      0                  0
             Dual        1                   1                2               0                      0                  1
             output fast
             read
             (DOFR)
             Dual I/O       1                2                2               0                      1                  1
             fast read
             (DIOFR)
             Quad        1                   1                4               0                      0                  2
             output fast
             read
             (QOFR)
             Quad I/O       1                4                4               0                      2                  2
             fast read
             (QIOFR)
             Dual           2                2                2               1                      Don’t care         Don’t care
             command
             fast read
             (DCFR)
             Quad           4                4                4               2                      Don’t care         Don’t care
             command
             fast read
             (QCFR)


      Table 16-3: Quad SPI Configuration for Micron N25Q128 Device (Write Instructions)
              Instruction         Lanes Used     Lanes Used    Lanes Used         instwidth         addrwidth         datawidth Value
                                  By Opcode        to Send    to Send Data          Value             Value
                                                  Address
             Page program        1               1            1               0                 0                 0
             Dual input fast 1                   1            2               0                 0                 1
             program (DIFP)
             Dual input          1               2            2               0                 1                 1
             extended fast
             program
             (DIEFP)
             Quad input fast 1                   1            4               0                 0                 2
             program (QIFP)




 Quad SPI Flash Controller                                                                                              Altera Corporation

         Send Feedback
<!-- p.16-12 (pdf 1129) -->
                                                                                                                                cv_5v4
    16-12       Write Request                                                                                                2020.02.28

             Instruction        Lanes Used    Lanes Used      Lanes Used        instwidth       addrwidth        datawidth Value
                                By Opcode       to Send      to Send Data         Value           Value
                                               Address
            Quad input          1            4              4               0               2                2
            extended fast
            program
            (QIEFP)
            Dual command 2                   2              2               1               Don’t care       Don’t care
            fast program
            (DCFP)
            Quad command 4                   4              4               2               Don’t care       Don’t care
            fast program
            (QCFP)


      Write Request
                The Write Enable Latch (WEL) bit within the flash device itself must be high before a write sequence
                can be issued. The command generator automatically issues the Write Enable (WREN) instruction to set
                the WEL bit before triggering a write command through the direct or indirect access controllers. When
                write requests are no longer received and all outstanding requests have been sent, then the flash device
                starts the page program write cycle. Any incoming request at this time is held in wait states until the cycle
                has completed. The controller automatically polls the flash device Read Status Register (RDSR) to
                identify when the write cycle has completed. This continues until the Write In Progress bit and WEL bit
                have cleared to zero. The op-code for the WREN instruction is typically 0x06h and 0x05h for the RDSR
                instruction.
                Note: These op-codes are common between devices.

      XIP Mode
                The quad SPI controller supports XIP mode, if the flash devices support XIP mode. Depending on the
                flash device, XIP mode puts the flash device in read-only mode, reducing command overhead.
                The quad SPI controller must instruct the flash device to enter XIP mode by sending the mode bits. When
                the enter XIP mode on next read bit (enterxipnextrd) of the cfg register is set to 1, the quad SPI
                controller and the flash device are ready to enter XIP mode on the next read instruction. When the enter
                XIP mode immediately bit (enterxipimm) of the cfg register is set to 1, the quad SPI controller and flash
                device enter XIP mode immediately.
                When the enterxipnextrd or enterxipimm bit of the cfg register is set to 0, the quad SPI controller and
                flash device exit XIP mode on the next read instruction. For more information, refer to the “XIP Mode
                Operations” section.
                Related Information
                XIP Mode Operations on page 16-18

      Write Protection
                You can program the controller to write protect a specific region of the flash device. The protected region
                is defined as a set of blocks, specified by a starting and ending block. Writing to an area of protected flash
                region memory generates an error and triggers an interrupt.




Altera Corporation                                                                                          Quad SPI Flash Controller

                                                                                                                    Send Feedback
<!-- p.16-13 (pdf 1130) -->
cv_5v4
2020.02.28                                                                   Data Slave Sequential Access Detection     16-13

               You define the block size by specifying the number of bytes per block through the number of bytes per
               block field (bytespersubsector) of the device size register (devsz). The lower write protection register
               (lowwrprot) specifies the first flash block in the protected region. The upper write protection register
               (uppwrprot) specifies the last flash block in the protected region.
               The write protection enable bit (en) of the write protection register (wrprot) enables and disables write
               protection. The write protection inversion bit (inv) of the wrprot register flips the definition of protection
               so that the region specified by lowwrprt and uppwrprt is unprotected and all flash memory outside that
               region is protected.

      Data Slave Sequential Access Detection
               The quad SPI flash controller detects sequential accesses to the data slave interface by comparing the
               current access with the previous access. An access is sequential when it meets the following conditions:
               • The address of the current access sequentially follows the address of the previous access.
               • The direction of the current access (read or write) is the same as previous access.
               • The size of the current access (byte, half-word, or word) is the same as previous access.
               When the access is detected as nonsequential, the sequential access to the flash device is terminated and a
               new sequential access begins. Intel recommends accessing the data slave sequentially. Sequential access has
               less command overhead, and therefore, increases data throughput.

      Clocks
               There are two clock inputs to the quad SPI controller: l4_mp_clk and qspi_ref_clk; and one clock
               output: qspi_clk. The quad SPI flash controller uses the l4_mp_clk clock to clock the data slave transfers
               and register slave accesses. The qspi_ref_clk clock is the reference clock for the quad SPI controller and
               is used to serialize the data and drive the external SPI interface. The qspi_clk clock is the clock source for
               the connected flash devices.
               The following is true for the following reference clocks:
               • qspi_ref_clk should be greater than l4_mp_clk
               • qspi_ref_clk must be greater than two times qspi_clk
               The qspi_clk clock is derived by dividing down the qspi_ref_clk clock by the baud rate divisor field
               (bauddiv) of the cfg register.
               Related Information
               Clock Manager on page 3-1

      Resets
               A single reset signal (qspi_flash_rst_n) is provided as an input to the quad SPI controller. The reset
               manager drives the signal on a cold or warm reset.
               Related Information
               Reset Manager on page 4-1

      Taking the Quad SPI Flash Controller Out of Reset
               When a cold or warm reset is issued in the HPS, the reset manager resets this module and holds it in reset
               until software releases it.



 Quad SPI Flash Controller                                                                                     Altera Corporation

         Send Feedback
<!-- p.16-14 (pdf 1131) -->
                                                                                                                             cv_5v4
    16-14       Interrupts                                                                                                2020.02.28

                After the Cortex-A9 MPCore CPU boots, it can deassert the reset signal by clearing the appropriate bits in
                the reset manager's corresponding reset register. For details about reset registers, refer to "Module Reset
                Signals".

      Interrupts
                All interrupt sources are combined to create a single level-sensitive, active-high interrupt (qspi_intr).
                Software can determine the source of the interrupt by reading the interrupt status register (irqstat). By
                default, the interrupt source is cleared when software writes a one (1) to the interrupt status register. The
                interrupts are individually maskable through the interrupt mask register (irqmask). Table 16-4 lists the
                interrupt sources in the irqstat register.

      Table 16-4: Interrupt Sources in the irqstat Register

                             Interrupt Source                                              Description

            Underflow detected                                      When 0, no underflow has been detected. When 1,
                                                                    the data slave write data is being supplied too slowly.
                                                                    This situation can occur when data slave write data
                                                                    is being supplied too slowly to keep up with the
                                                                    requested write operation This bit is reset only by a
                                                                    system reset and cleared only when a 1 is written to
                                                                    it.

            Indirect operation complete                             The controller has completed a triggered indirect
                                                                    operation.

            Indirect read reject                                    An indirect operation was requested but could not
                                                                    be accepted because two indirect operations are
                                                                    already in the queue.

            Protected area write attempt                            A write to a protected area was attempted and
                                                                    rejected.

            Illegal data slave access detected                      An illegal data slave access has been detected. Data
                                                                    slave wrapping bursts and the use of split and retry
                                                                    accesses can cause this interrupt. It is usually an
                                                                    indicator that soft masters in the FPGA fabric are
                                                                    attempting to access the HPS in an unsupported
                                                                    way.

            Transfer watermark reached                              The indirect transfer watermark level has been
                                                                    reached.

            Receive overflow                                        This condition occurs only in legacy SPI mode.
                                                                    When 0, no overflow has been detected. When 1, an
                                                                    over flow to the RX FIFO buffer has occurred. This
                                                                    bit is reset only by a system reset and cleared to zero
                                                                    only when this register is written to. If a new write
                                                                    to the RX FIFO buffer occurs at the same time as a
                                                                    register is read, this flag remains set to 1.



Altera Corporation                                                                                       Quad SPI Flash Controller

                                                                                                                Send Feedback
<!-- p.16-15 (pdf 1132) -->
cv_5v4
2020.02.28                                                               Quad SPI Flash Controller Programming Model      16-15


                              Interrupt Source                                               Description

             TX FIFO not full                                        This condition occurs only in legacy SPI mode.
                                                                     When 0, the TX FIFO buffer is full. When 1, the TX
                                                                     FIFO buffer is not full.

             TX FIFO full                                            This condition occurs only in legacy SPI mode.
                                                                     When 0, the TX FIFO buffer is not full. When 1, the
                                                                     TX FIFO buffer is full.

             RX FIFO not empty                                       This condition occurs only in legacy SPI mode.
                                                                     When 0, the RX FIFO buffer is empty. When 1, the
                                                                     RX FIFO buffer is not empty.

             RX FIFO full                                            This condition occurs only in legacy SPI mode.
                                                                     When 0, the RX FIFO buffer is not full. When 1, the
                                                                     RX FIFO buffer is full.

             Indirect read partition overflow                        Indirect Read Partition of SRAM is full and unable
                                                                     to immediately complete indirect operation



      Quad SPI Flash Controller Programming Model

      Setting Up the Quad SPI Flash Controller
                 The following steps describe how to set up the quad SPI controller:
                 1. Wait until any pending operation has completed.
                 2. Disable the quad SPI controller with the quad SPI enable field (en) of the cfg register.
                 3. Update the instwidth field of the devrd register with the instruction type you wish to use for indirect
                    and direct writes and reads.
                 4. If mode bit enable bit (enmodebits) of the devrd register is enabled, update the mode bit register
                    (modebit).
                 5. Update the devsz register as needed.
                    Parts or all of this register might have been updated after initialization. The number of address bytes is
                    a key configuration setting required for performing reads and writes. The number of bytes per page is
                    required for performing any write. The number of bytes per device block is only required if the write
                    protect feature is used.
                 6. Update the device delay register (delay).
                    This register allows the user to adjust how the chip select is driven after each flash access. Each device
                    may have different timing requirements. If the serial clock frequency is increased, these timing require‐
                    ments become more critical. The numbers specified in this register are based on the period of the
                    qspi_ref_clk clock. For example, some devices need 50 ns minimum time before the slave select can
                    be reasserted after it has been deasserted. When the device is operating at 100 MHz, the clock period is
                    10 ns, so 40 ns extra is required. If the qspi_ref_clk clock is running at 400 MHz (2.5 ns period),
                    specify a value of at least 16 to the clock delay for chip select deassert field (nss) of the delay register.
                 7. Update the remapaddr register as needed.

 Quad SPI Flash Controller                                                                                      Altera Corporation

         Send Feedback
<!-- p.16-16 (pdf 1133) -->
                                                                                                                          cv_5v4
    16-16      Indirect Read Operation with DMA Disabled                                                               2020.02.28

                  This register only affects direct access mode.
               8. Set up and enable the write protection registers (wrprot, lowwrprot, and uppwrprot) when write
                  protection is required.
               9. Enable required interrupts through the irqmask register.
               10.Set up the bauddiv field of the cfg register to define the required clock frequency of the target device.
               11.Update the read data capture register (rddatacap) if you need to change the auto-filled value.
                  The Cyclone V pre-loader fills in this register with a value when the calibration routine is run at boot-
                  up. To modify this value, you may refer to the "QSPI Timing" section in the Cyclone V Data Sheet. This
                  register delays when the read data is captured and can help when the read data path from the device to
                  the quad SPI controller is long (which is relative to the hardware layout and design) and the device
                  clock frequency is high.
               12.Enable the quad SPI controller with the en field of the cfg register.

               Related Information
               Intel Arria 10 Device Datasheet

      Indirect Read Operation with DMA Disabled
               The following steps describe the general software flow to set up the quad SPI controller for indirect read
               operation with the DMA disabled:
               1. Perform the steps described in the Setting Up the Quad SPI Flash Controller on page 16-15 section.
               2. Set the flash memory start address in the indrdstaddr register.
               3. Set the number of bytes to be transferred in the indrdcnt register.
               4. Set the indirect transfer trigger address in the indaddrtrig register.
               5. Set up the required interrupts through the irqmask register.
               6. If the watermark level is used, set the SRAM watermark level through the indrdwater register.
               7. Start the indirect read operation by setting the start field of the indrd register to 1.
               8. Either use the watermark level interrupt or poll the SRAM fill level in the sramfill register to
                  determine when there is sufficient data in the SRAM.
               9. Issue a read transaction to the indirect address to access the SRAM. Repeat step 8 if more read transac‐
                  tions are needed to complete the indirect read transfer.
               10.Either use the indirect complete interrupt to determine when the indirect read operation has
                  completed or poll the completion status of the indirect read operation through the indirect completion
                  status bit (ind_ops_done_status) of the indrd register.

               Related Information
               Setting Up the Quad SPI Flash Controller on page 16-15

      Indirect Read Operation with DMA Enabled
               The following steps describe the general software flow to set up the quad SPI controller for indirect read
               operation with the DMA enabled:
               1. Perform the steps described in the Setting Up the Quad SPI Flash Controller on page 16-15 section.
               2. Set the flash memory start address in the indrdstaddr register.
               3. Set the number of bytes to be transferred in the indrdcnt register.
               4. Set the indirect transfer trigger address in the indaddrtrig register.



Altera Corporation                                                                                    Quad SPI Flash Controller

                                                                                                             Send Feedback
<!-- p.16-17 (pdf 1134) -->
cv_5v4
2020.02.28                                                              Indirect Write Operation with DMA Disabled     16-17

               5. Set the number of bytes for single and burst type DMA transfers in the dmaper register.
               6. Optionally set the SRAM watermark level in the indrdwater register to control the rate DMA requests
                  are issued.
               7. Start an indirect read access by setting the start field of the indrd register to 1.
               8. Either use the indirect complete interrupt to determine when the indirect read operation has
                  completed or poll the completion status of the indirect read operation through the
                  ind_ops_done_status field of the indrd register.

               Related Information
               Setting Up the Quad SPI Flash Controller on page 16-15

      Indirect Write Operation with DMA Disabled
               The following steps describe the general software flow to set up the quad SPI controller for indirect write
               operation with the DMA disabled:
               1. Perform the steps described in the Setting Up the Quad SPI Flash Controller on page 16-15 section.
               2. Set the flash memory start address in the indwrstaddr register.
               3. Set up the number of bytes to be transferred in the indwrcnt register.
               4. Set the indirect transfer trigger address in the indaddrtrig register.
               5. Set up the required interrupts through the interrupt mask register (irqmask).
               6. Start the indirect write operation by setting the start field of the indwr register to 1.
               7. Either use the watermark level interrupt or poll the SRAM fill level in the sramfill register to
                  determine when there is sufficient space in the SRAM.
               8. Issue a write transaction to the indirect address to write one flash page of data to the SRAM. Repeat
                  step 8 if more write transactions are needed to complete the indirect write transfer. The final write may
                  be less than one page of data.

               Related Information
               • Indirect Write Operation on page 16-6
               • Setting Up the Quad SPI Flash Controller on page 16-15

      Indirect Write Operation with DMA Enabled
               The following steps describe the general software flow to set up the quad SPI controller for indirect write
               operation with the DMA enabled:
               1. Perform the steps described in the Setting Up the Quad SPI Flash Controller on page 16-15 section.
               2. Set the flash memory start address in the indwrstaddr register.
               3. Set the number of bytes to be transferred in the indcnt field of the indwr register.
               4. Set the indirect transfer trigger address in the indaddrtrig register.
               5. Set the number of bytes for single and burst type DMA transfers in the dmaper register.
               6. Optionally set the SRAM watermark level in the indwrwater register to control the rate DMA requests
                  are issued. The value set must be greater than one flash page. For more information, refer to the
                  Indirect Write Operation on page 16-6 section.
               7. Start the indirect write access by setting the start field of the indirwr register to 1.
               8. Either use the indirect complete interrupt to determine when the indirect write operation has
                  completed or poll the completion status of the indirect write operation through the
                  ind_ops_done_status field of the indwr register.

 Quad SPI Flash Controller                                                                                    Altera Corporation

         Send Feedback
<!-- p.16-18 (pdf 1135) -->
                                                                                                                        cv_5v4
    16-18      XIP Mode Operations                                                                                   2020.02.28

               Related Information
               • Indirect Write Operation on page 16-6
               • Setting Up the Quad SPI Flash Controller on page 16-15

      XIP Mode Operations
               XIP mode is supported in most SPI flash devices. However, flash device manufacturers do not use a
               consistent standard approach. Most use signature bits that are sent to the device immediately following the
               address bytes. Some devices use signature bits and also require a flash device configuration register write
               to enable XIP mode.

      Entering XIP Mode

            Micron Quad SPI Flash Devices with Support for Basic-XIP
               To enter XIP mode in a Micron quad SPI flash device with support for Basic-XIP, perform the following
               steps:
               1. Save the values in the mode bits, if you intend to restore them upon exit.
               2. Disable the direct access controller and indirect access controller to ensure no new read or write
                  accesses are sent to the flash device.
               3. Set the XIP mode bits in the modebit register to 0x80.
               4. Enable the quad SPI controller's XIP mode by setting the enterxipnextrd bit of the cfg register to 1.
               5. Re-enable the direct access controller and, if required, the indirect access controller.

            Micron Quad SPI Flash Devices without Support for Basic-XIP
               To enter XIP mode in a Micron quad SPI flash device without support for Basic-XIP, perform the
               following steps:
               1. Save the values in the mode bits, if you intend to restore them upon exit.
               2. Disable the direct access controller and indirect access controller to ensure no new read or write
                  accesses gets sent to the flash device.
               3. Ensure XIP mode is enabled in the flash device by setting the volatile configuration register (VCR) bit 3
                  to 1. Use the flashcmd register to issue the VCR write command.
               4. Set the XIP mode bits in the modebit register to 0x00.
               5. Enable the quad SPI controller’s XIP mode by setting the enterxipnextrd bit of the cfg register to 1.
               6. Re-enable the direct access controller and, if required, the indirect access controller.

            Winbond Quad SPI Flash Devices
               To enter XIP mode in a Winbond quad SPI flash device, perform the following steps:
               1. Save the values in the mode bits, if you intend to restore them upon exit.
               2. Disable the direct access controller and indirect access controller to ensure no new read or write
                  accesses are sent to the flash device.
               3. Set the XIP mode bits in the modebit register to 0x20.
               4. Enable the quad SPI controller’s XIP mode by setting the enterxipnextrd bit of the cfg register to 1.
               5. Re-enable the direct access controller and, if required, the indirect access controller.




Altera Corporation                                                                                  Quad SPI Flash Controller

                                                                                                           Send Feedback
<!-- p.16-19 (pdf 1136) -->
cv_5v4
2020.02.28                                                                        Spansion Quad SPI Flash Devices     16-19

             Spansion Quad SPI Flash Devices
                To enter XIP mode a Spansion quad SPI flash device, perform the following steps:
                1. Save the values in the mode bits, if you intend to restore them upon exit.
                2. Disable the direct access controller and indirect access controller to ensure no new read or write
                   accesses are sent to the flash device.
                3. Set the XIP mode bits in the modebit register to 0xA0.
                4. Enable the quad SPI controller’s XIP mode by setting the enterxipnextrd bit of the cfg register to 1.
                5. Re-enable the direct access controller and, if required, the indirect access controller.

      Exiting XIP Mode
                To exit XIP mode, perform the following steps:
                1. Disable the direct access controller and indirect access controller to ensure no new read or write
                   accesses are sent to the flash device.
                2. Restore the mode bits to the values before entering XIP mode, depending on the flash device and
                   manufacturer.
                3. Set the enterxipnextrd bit of the cfg register to 0.

                The flash device must receive a read instruction before it can disable its internal XIP mode state.
                Thus, XIP mode internally stays active until the next read instruction is serviced. Ensure that XIP
                mode is disabled before the end of any read sequence.


      XIP Mode at Power on Reset
                Some flash devices can be XIP-enabled as a nonvolatile configuration setting, allowing the flash device to
                enter XIP mode at power-on reset (POR) without software intervention. Software cannot discover the XIP
                state at POR through flash status register reads because an XIP-enabled flash device can only be accessed
                through the XIP read operation. If you know the device may enter XIP mode at POR, have your initial
                boot software configure the modebit register and set the enterxipimm bit of the cfg register to 1.
                If you do not know in advance whether or not the device may enter XIP mode at POR, have your initial
                boot software issue an XIP mode exit command through the flashcmd register, then follow the steps in
                the “Entering XIP Mode” section. Software must be aware of the mode bit requirements of the device,
                because XIP mode entry and exit varies by device.
                Related Information
                Entering XIP Mode on page 16-18


      Quad SPI Flash Controller Address Map and Register Definitions
                The address map and register definitions for the Quad SPI Flash Controller consist of the following
                regions:
                • QSPI Flash Controller Module Registers
                • QSPI Flash Module Data

                QSPI Flash Controller Module Registers Address Map on page 16-20
                Registers in the QSPI Flash Controller module accessible via its APB slave


 Quad SPI Flash Controller                                                                                   Altera Corporation

         Send Feedback
<!-- p.16-20 (pdf 1137) -->
                                                                                                                       cv_5v4
    16-20      QSPI Flash Controller Module Registers Address Map                                                   2020.02.28

               QSPI Flash Module Data (AHB Slave) Address Map on page 16-61
               This address space is allocated for QSPI direct, indirect, and SPI legacy mode accesses. For more
               information, please refer to the Quad SPI Flash Controller chapter in the Hard Processor System Technical
               Reference Manual.

               Related Information
               • QSPI Flash Controller Module Registers Summary
               • QSPI Flash Module Data (AHB Slave) Summary
               • Introduction to the Hard Processor System on page 2-1

      QSPI Flash Controller Module Registers Address Map
               Registers in the QSPI Flash Controller module accessible via its APB slave
               Base Address: 0xFF705000

            QSPI Flash Controller Module Registers

                     Register              Offset     Width Acces    Reset Value                Description
                                                              s
            cfg on page 16-21               0x0        32       RW   0x780000      QSPI Configuration Register
            devrd on page 16-26             0x4        32       RW      0x3        Device Read Instruction Register
            devwr on page 16-29             0x8        32       RW      0x2        Device Write Instruction Register
            delay on page 16-30             0xC        32       RW      0x0        QSPI Device Delay Register
            rddatacap on page 16-          0x10        32       RW      0x1        Read Data Capture Register
            31

            devsz on page 16-32            0x14        32       RW   0x101002      Device Size Register
            srampart on page 16-           0x18        32       RW      0x40       SRAM Partition Register
            33

            indaddrtrig on page            0x1C        32       RW      0x0        Indirect AHB Address Trigger
            16-34                                                                  Register
            dmaper on page 16-34           0x20        32       RW      0x0        DMA Peripheral Register
            remapaddr on page 16-          0x24        32       RW      0x0        Remap Address Register
            35

            modebit on page 16-            0x28        32       RW      0x0        Mode Bit Register
            36

            sramfill on page 16-           0x2C        32       RO      0x0        SRAM Fill Register
            36

            txthresh on page 16-           0x30        32       RW      0x1        TX Threshold Register
            37

            rxthresh on page 16-           0x34        32       RW      0x1        RX Threshold Register
            38

            irqstat on page 16-            0x40        32       RW     0x100       Interrupt Status Register
            38



Altera Corporation                                                                                 Quad SPI Flash Controller

                                                                                                           Send Feedback
<!-- p.16-21 (pdf 1138) -->
cv_5v4
2020.02.28                                                                                          cfg      16-21

                   Register          Offset   Width Acces   Reset Value                Description
                                                      s
             irqmask on page 16-     0x44      32    RW        0x0        Interrupt Mask
             41

             lowwrprot on page 16-   0x50      32    RW        0x0        Lower Write Protection Register
             43

             uppwrprot on page 16-   0x54      32    RW        0x0        Upper Write Protection Register
             44

             wrprot on page 16-45    0x58      32    RW        0x0        Write Protection Register
             indrd on page 16-46     0x60      32    RW        0x0        Indirect Read Transfer Register
             indrdwater on page      0x64      32    RW        0x0        Indirect Read Transfer Watermark
             16-48                                                        Register
             indrdstaddr on page     0x68      32    RW        0x0        Indirect Read Transfer Start
             16-49                                                        Address Register
             indrdcnt on page 16-    0x6C      32    RW        0x0        Indirect Read Transfer Number
             49                                                           Bytes Register
             indwr on page 16-50     0x70      32    RW        0x0        Indirect Write Transfer Register
             indwrwater on page      0x74      32    RW     0xFFFFFFFF    Indirect Write Transfer
             16-52                                                        Watermark Register
             indwrstaddr on page     0x78      32    RW        0x0        Indirect Write Transfer Start
             16-52                                                        Address Register
             indwrcnt on page 16-    0x7C      32    RW        0x0        Indirect Write Transfer Count
             53                                                           Register
             flashcmd on page 16-    0x90      32    RW        0x0        Flash Command Register
             54

             flashcmdaddr on page    0x94      32    RW        0x0        Flash Command Address
             16-57                                                        Registers
             flashcmdrddatalo on     0xA0      32    RW        0x0        Flash Command Read Data
             page 16-58                                                   Register (Lower)
             flashcmdrddataup on     0xA4      32    RW        0x0        Flash Command Read Data
             page 16-58                                                   Register (Upper)
             flashcmdwrdatalo on     0xA8      32    RW        0x0        Flash Command Write Data
             page 16-59                                                   Register (Lower)
             flashcmdwrdataup on     0xAC      32    RW        0x0        Flash Command Write Data
             page 16-60                                                   Register (Upper)
             moduleid on page 16-    0xFC      32    RO       0x1001      Module ID Register
             60


      cfg




 Quad SPI Flash Controller                                                                       Altera Corporation

         Send Feedback
<!-- p.16-22 (pdf 1139) -->
                                                                                                                                     cv_5v4
    16-22         cfg                                                                                                             2020.02.28

                         Module Instance                                 Base Address                          Register Address
            qspiregs                                      0xFF705000                                      0xFF705000


                  Offset: 0x0
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                   Bit Fields

            31           30     29      28    27    26      25    24       23      22       21       20   19    18         17      16

         idle                                 Reserved                                      bauddiv            enter enter      enahbrem
                                                                                                               xipim xipne         ap
        RO 0x0                                                                               RW 0xF
                                                                                                                 m    xtrd
                                                                                                                                 RW 0x0
                                                                                                                RW       RW
                                                                                                               0x0      0x0

            15           14     13      12    11    10      9      8        7      6        5        4    3      2         1       0

        endma            wp            percslines         perse enleg endir                 Reserved           selcl selcl         en
                                                           ldec acyip acc                                      kphas kpol
        RW 0x0           RW              RW 0x0                                                                                  RW 0x0
                                                                                                                  e
                        0x0                                 RW     RW      RW                                          RW
                                                           0x0    0x0     0x0                                    RW   0x0
                                                                                                                0x0



            cfg Fields

            Bit                      Name                                   Description                              Access     Reset
            31          idle                        This is a STATUS read-only bit. Note this is a retimed            RO          0x0
                                                    signal, so there will be some inherent delay on the
                                                    generation of this status signal.

                                                          Value                        Description
                                                    0x1                Idle Mode
                                                    0x0                Non-Idle Mode




Altera Corporation                                                                                             Quad SPI Flash Controller

                                                                                                                        Send Feedback
<!-- p.16-23 (pdf 1140) -->
cv_5v4
2020.02.28                                                                                         cfg     16-23

             Bit             Name                         Description                           Access    Reset
         22:19     bauddiv          SPI baud rate = ref_clk / (baud_rate_divisor)                RW        0xF

                                          Value                   Description
                                    0x0            Baud Rate Div/2
                                    0x1            Baud Rate Div/4
                                    0x2            Baud Rate Div/6
                                    0x3            Baud Rate Div/8
                                    0x4            Baud Rate Div/10
                                    0x5            Baud Rate Div/12
                                    0x6            Baud Rate Div/14
                                    0x7            Baud Rate Div/16
                                    0x8            Baud Rate Div/18
                                    0x9            Baud Rate Div/20
                                    0xa            Baud Rate Div/22
                                    0xb            Baud Rate Div/24
                                    0xc            Baud Rate Div/26
                                    0xd            Baud Rate Div/28
                                    0xe            Baud Rate Div/30
                                    0xf            Baud Rate Div/32

             18    enterxipimm      If XIP is enabled, then setting to disabled will cause       RW        0x0
                                    the controller to exit XIP mode on the next READ
                                    instruction. If XIP is disabled, then setting enable will
                                    operate the device in XIP mode immediately. Use this
                                    register when the external device wakes up in XIP
                                    mode (as per the contents of its non- volatile configu‐
                                    ration register). The controller will assume the next
                                    READ instruction will be passed to the device as an
                                    XIP instruction, and therefore will not require the
                                    READ opcode to be transferred. Note: To exit XIP
                                    mode, this bit should be set to 0. This will take effect
                                    in the attached device only after the next READ
                                    instruction is executed. Software therefore should
                                    ensure that at least one READ instruction is requested
                                    after resetting this bit in order to be sure that XIP
                                    mode is exited.

                                     Value                    Description
                                    0x1      Enter XIP Mode immediately
                                    0x0      Exit XIP Mode on next READ instruction



 Quad SPI Flash Controller                                                                        Altera Corporation

         Send Feedback
<!-- p.16-24 (pdf 1141) -->
                                                                                                                    cv_5v4
    16-24         cfg                                                                                            2020.02.28

            Bit                 Name                           Description                          Access      Reset
            17          enterxipnextrd   If XIP is enabled, then setting to disabled will cause       RW         0x0
                                         the controller to exit XIP mode on the next READ
                                         instruction. If XIP is disabled, then setting to enabled
                                         will inform the controller that the device is ready to
                                         enter XIP on the next READ instruction. The
                                         controller will therefore send the appropriate
                                         command sequence, including mode bits to cause the
                                         device to enter XIP mode. Use this register after the
                                         controller has ensured the FLASH device has been
                                         configured to be ready to enter XIP mode. Note : To
                                         exit XIP mode, this bit should be set to 0. This will
                                         take effect in the attached device only AFTER the
                                         next READ instruction is executed. Software should
                                         therefore ensure that at least one READ instruction is
                                         requested after resetting this bit before it can be sure
                                         XIP mode in the device is exited.

                                         Value                     Description
                                         0x1     Enter XIP Mode on next READ instruction
                                         0x0     Exit XIP Mode on next READ instruction

            16          enahbremap       (Direct Access Mode Only) When enabled, the                  RW         0x0
                                         incoming AHB address will be adapted and sent to
                                         the FLASH device as (address + N), where N is the
                                         value stored in the remap address register.

                                           Value                     Description
                                         0x1         Enable AHB Re-mapping
                                         0x0         Disable AHB Re-mapping

            15          endma            Allows DMA handshaking mode. When enabled the                RW         0x0
                                         QSPI will trigger DMA transfer requests via the DMA
                                         peripheral interface.

                                            Value                     Description
                                         0x1           Enable DMA Mode
                                         0x0           Disable DMA Mode




Altera Corporation                                                                              Quad SPI Flash Controller

                                                                                                       Send Feedback
<!-- p.16-25 (pdf 1142) -->
cv_5v4
2020.02.28                                                                                        cfg     16-25

             Bit             Name                         Description                          Access    Reset
             14    wp               This bit controls the write protect pin of the flash        RW        0x0
                                    devices. The signal qspi_mo2_wpn needs to be
                                    resynchronized to the generated memory clock as
                                    necessary.

                                       Value                     Description
                                    0x1           Enable Write Protect
                                    0x0           Disable Write Protect

         13:10     percslines       Peripheral chip select line output decode type. As per      RW        0x0
                                    perseldec, if perseldec = 0, the decode is select 1 of 4
                                    decoding on signals, qspi_n_ss_out[3:0], The asserted
                                    decode line goes to 0. If perseldec = 1, the signals
                                    qspi_n_ss_out[3:0] require an external 4 to 16
                                    decoder.

             9     perseldec        Select between '1 of 4 selects' or 'external 4-to-16        RW        0x0
                                    decode'. The qspi_n_ss_out[3:0] output signals are
                                    controlled.

                                     Value                     Description
                                    0x1        Select external 4-to-16 decode
                                    0x0        Selects 1 of 4 qspi_n_ss_out[3:0]

             8     enlegacyip       This bit can select the Direct Access Controller/           RW        0x0
                                    Indirect Access Controller or legacy mode.If legacy
                                    mode is selected, any write to the controller via the
                                    AHB interface is serialized and sent to the FLASH
                                    device. Any valid AHB read will pop the internal RX-
                                    FIFO, retrieving data that was forwarded by the
                                    external FLASH device on the SPI lines, byte transfers
                                    of 4, 2 or 1 are permitted and controlled via the
                                    HSIZE input.

                                     Value                    Description
                                    0x1      Legacy Mode
                                    0x0      Use Direct/Indirect Access Controller




 Quad SPI Flash Controller                                                                       Altera Corporation

         Send Feedback
<!-- p.16-26 (pdf 1143) -->
                                                                                                                      cv_5v4
    16-26         devrd                                                                                            2020.02.28

            Bit                 Name                            Description                          Access       Reset
            7        endiracc           If disabled, the Direct Access Controller becomes               RW         0x0
                                        inactive once the current transfer of the data word
                                        (FF_W) is complete. When the Direct Access
                                        Controller and Indirect Access Controller are both
                                        disabled, all AHB requests are completed with an
                                        error response.

                                          Value                        Description
                                        0x0           Disable Direct Access Ctrl
                                        0x1           Enable Direct Access Ctrl

            2        selclkphase        Selects whether the clock is in an active or inactive           RW         0x0
                                        phase outside the SPI word.

                                          Value                        Description
                                        0x0           SPI clock is quiescent low
                                        0x1           Clock Inactive

            1        selclkpol          Controls spiclk modes of operation.                             RW         0x0

                                          Value                        Description
                                        0x1           SPI clock is quiescent high
                                        0x0           SPI clock is quiescent low

            0        en                 If this bit is clear, the QSPI finishes the current             RW         0x0
                                        transfer of the data word (FF_W) and stops sending.
                                        When this bit is set to 1, the QSPI is enabled. If the
                                        QSPI is enabled and qspi_n_mo_en=1, then the QSPI
                                        is able to initiate transfers on the bus. If the QSPI is
                                        enabled and qspi_n_mo_en = 0, all output enables are
                                        inactive and all pins are set to input mode.

                                              Value                     Description
                                        0x0               Disable the QSPI
                                        0x1               Enable the QSPI



      devrd


                      Module Instance                 Base Address                         Register Address
            qspiregs                          0xFF705000                      0xFF705004




Altera Corporation                                                                                Quad SPI Flash Controller

                                                                                                         Send Feedback
<!-- p.16-27 (pdf 1144) -->
cv_5v4
2020.02.28                                                                                                                     devrd         16-27

                   Offset: 0x4
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                           Bit Fields

             31         30       29      28   27       26        25      24        23      22      21    20       19     18         17        16

                   Reserved                        dummyrdclks                          Reserved        enmod     Reserved              datawidth
                                                                                                        ebits
                                                     RW 0x0                                                                              RW 0x0
                                                                                                          RW
                                                                                                         0x0

             15         14       13      12   11       10        9        8         7      6       5      4       3      2          1          0

             Reserved           addrwidth     Reserved        instwidth                                       rdopcode
                                  RW 0x0                          RW 0x0                                       RW 0x3



             devrd Fields

             Bit                      Name                                          Description                               Access        Reset
         28:24        dummyrdclks                      Number of dummy clock cycles required by device for                     RW            0x0
                                                       read instruction.

             20       enmodebits                       If this bit is set, the mode bits as defined in the Mode                RW            0x0
                                                       Bit Configuration register are sent following the
                                                       address bytes.

                                                         Value                           Description
                                                       0x0            No Order
                                                       0x1            Mode Bits follow address bytes




 Quad SPI Flash Controller                                                                                                      Altera Corporation

         Send Feedback
<!-- p.16-28 (pdf 1145) -->
                                                                                                               cv_5v4
    16-28         devrd                                                                                     2020.02.28

            Bit              Name                          Description                        Access       Reset
        17:16        datawidth      Sets read data transfer width (1, 2, or 4 bits).             RW         0x0

                                    Value                     Description
                                    0x0     Read data transferred on DQ0. Supported by
                                            all SPI flash devices
                                    0x1     Read data transferred on DQ0 and DQ1.
                                            Supported by some SPI flash devices that
                                            support the Extended SPI Protocol and by all
                                            SPI flash devices that support the Dual SP
                                            (DIO-SPI) Protocol.
                                    0x2     Read data transferred on DQ0, DQ1, DQ2,
                                            and DQ3. Supported by some SPI flash
                                            devices that support the Extended SPI
                                            Protocol and by all SPI flash devices that
                                            support the Quad SP (QIO-SPI) Protocol.

        13:12        addrwidth      Sets read address transfer width (1, 2, or 4 bits).          RW         0x0

                                    Value                     Description
                                    0x0     Read address transferred on DQ0. Supported
                                            by all SPI flash devices
                                    0x1     Read address transferred on DQ0 and DQ1.
                                            Supported by some SPI flash devices that
                                            support the Extended SPI Protocol and by all
                                            SPI flash devices that support the Dual SP
                                            (DIO-SPI) Protocol.
                                    0x2     Read address transferred on DQ0, DQ1,
                                            DQ2, and DQ3. Supported by some SPI flash
                                            devices that support the Extended SPI
                                            Protocol and by all SPI flash devices that
                                            support the Quad SP (QIO-SPI) Protocol.




Altera Corporation                                                                         Quad SPI Flash Controller

                                                                                                  Send Feedback
<!-- p.16-29 (pdf 1146) -->
cv_5v4
2020.02.28                                                                                                                   devwr         16-29

             Bit                      Name                                         Description                              Access        Reset
             9:8      instwidth                        Sets instruction transfer width (1, 2, or 4 bits). Applies            RW            0x0
                                                       to all instructions sent to SPI flash device (not just
                                                       read instructions).

                                                       Value                           Description
                                                       0x0       Instruction transferred on DQ0. Supported
                                                                 by all SPI flash devices.
                                                       0x1       Instruction transferred on DQ0 and DQ1.
                                                                 Supported by all SPI flash devices that
                                                                 support the Dual SP (DIO-SPI) Protocol.
                                                       0x2       Instruction transferred on DQ0, DQ1, DQ2,
                                                                 and DQ3. Supported by all SPI flash devices
                                                                 that support the Quad SP (QIO-SPI)
                                                                 Protocol.

             7:0      rdopcode                         Read Opcode to use when not in XIP mode                               RW            0x3

                                                        Value                           Description
                                                       0x3            Read Opcode in Non-XIP mode
                                                       0xb            Fast Read in Non-XIP mode



      devwr


                        Module Instance                                Base Address                           Register Address
             qspiregs                                         0xFF705000                         0xFF705008


                   Offset: 0x8
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                          Bit Fields

             31         30       29      28   27       26        25      24       23     22      21    20       19     18         17        16

                   Reserved                        dummywrclks                                   Reserved                             datawidth
                                                     RW 0x0                                                                            RW 0x0

             15         14       13      12   11       10        9        8        7      6       5    4        3      2          1          0

             Reserved           addrwidth              Reserved                                             wropcode
                                  RW 0x0                                                                     RW 0x2



 Quad SPI Flash Controller                                                                                                    Altera Corporation

         Send Feedback
<!-- p.16-30 (pdf 1147) -->
                                                                                                                                cv_5v4
    16-30         delay                                                                                                      2020.02.28

            devwr Fields

            Bit                 Name                                     Description                         Access       Reset
        28:24        dummywrclks                  Number of dummy clock cycles required by device for           RW           0x0
                                                  write instruction.

        17:16        datawidth                    Sets write data transfer width (1, 2, or 4 bits).             RW           0x0

                                                   Value                     Description
                                                   0x0     Write data transferred on DQ0. Supported by
                                                           all SPI flash devices
                                                   0x1     Read data transferred on DQ0 and DQ1.
                                                           Supported by some SPI flash devices that
                                                           support the Extended SPI Protocol and by all
                                                           SPI flash devices that support the Dual SP
                                                           (DIO-SPI) Protocol.
                                                   0x2     Read data transferred on DQ0, DQ1, DQ2,
                                                           and DQ3. Supported by some SPI flash
                                                           devices that support the Extended SPI
                                                           Protocol and by all SPI flash devices that
                                                           support the Quad SP (QIO-SPI) Protocol.

        13:12        addrwidth                    Sets write address transfer width (1, 2, or 4 bits).          RW           0x0

                                                   Value                     Description
                                                   0x0     Write address transferred on DQ0. Supported
                                                           by all SPI flash devices
                                                   0x1     Read address transferred on DQ0 and DQ1.
                                                           Supported by some SPI flash devices that
                                                           support the Extended SPI Protocol and by all
                                                           SPI flash devices that support the Dual SP
                                                           (DIO-SPI) Protocol.
                                                   0x2     Read address transferred on DQ0, DQ1,
                                                           DQ2, and DQ3. Supported by some SPI flash
                                                           devices that support the Extended SPI
                                                           Protocol and by all SPI flash devices that
                                                           support the Quad SP (QIO-SPI) Protocol.

            7:0      wropcode                     Write Opcode                                                  RW           0x2



      delay
                  This register is used to introduce relative delays into the generation of the master output signals. All
                  timings are defined in cycles of the qspi_clk.




Altera Corporation                                                                                        Quad SPI Flash Controller

                                                                                                                 Send Feedback
<!-- p.16-31 (pdf 1148) -->
cv_5v4
2020.02.28                                                                                                       rddatacap       16-31

                        Module Instance                           Base Address                           Register Address
             qspiregs                                      0xFF705000                       0xFF70500C


                   Offset: 0xC
                   Access: RW

                                                                     Bit Fields

             31        30        29      28      27   26     25     24       23     22      21    20      19     18         17     16

                                         nss                                                            btwn
                                        RW 0x0                                                         RW 0x0

             15        14        13      12      11   10      9      8        7     6        5    4        3     2          1      0

                                        after                                                           init
                                        RW 0x0                                                         RW 0x0



             delay Fields

             Bit                      Name                                    Description                             Access     Reset
         31:24        nss                             Delay in master reference clocks for the length that             RW         0x0
                                                      the master mode chip select outputs are de-asserted
                                                      between transactions. The minimum delay is always
                                                      qspi_sck_out period to ensure the chip select is never
                                                      re-asserted within an qspi_sck_out period.

         23:16        btwn                            Delay in master reference clocks between one chip                RW         0x0
                                                      select being de-activated and the activation of
                                                      another. This is used to ensure a quiet period between
                                                      the selection of two different slaves and requires the
                                                      transmit FIFO to be empty.

         15:8         after                           Delay in master reference clocks between last bit of             RW         0x0
                                                      current transaction and deasserting the device chip
                                                      select (qspi_n_ss_out). By default, the chip select will
                                                      be deasserted on the cycle following the completion of
                                                      the current transaction.

             7:0      init                            Delay in master reference clocks between setting                 RW         0x0
                                                      qspi_n_ss_out low and first bit transfer.


      rddatacap


                        Module Instance                                    Base Address                         Register Address
             qspiregs                                      0xFF705000                                     0xFF705010


 Quad SPI Flash Controller                                                                                              Altera Corporation

         Send Feedback
<!-- p.16-32 (pdf 1149) -->
                                                                                                                                         cv_5v4
    16-32         devsz                                                                                                               2020.02.28

                  Offset: 0x10
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                   Bit Fields

            31        30       29      28   27    26        25     24      23     22      21    20      19       18            17      16

                                                                   Reserved

            15        14       13      12   11    10        9      8        7     6        5    4        3           2         1       0

                                             Reserved                                                        delay                  Reserved
                                                                                                         RW 0x0



            rddatacap Fields

            Bit                     Name                                    Description                                  Access     Reset
            4:1      delay                        Delay the read data capturing logic by the                              RW          0x0
                                                  programmed number of qspi_clk cycles


      devsz


                       Module Instance                           Base Address                          Register Address
            qspiregs                                    0xFF705000                        0xFF705014


                  Offset: 0x14
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                   Bit Fields

            31        30       29      28   27    26        25     24      23     22      21    20      19       18            17      16

                                             Reserved                                                    bytespersubsector
                                                                                                                 RW 0x10

            15        14       13      12   11    10        9      8        7     6        5    4        3           2         1       0

                                            bytesperdevicepage                                                   numaddrbytes
                                                 RW 0x100                                                                RW 0x2




Altera Corporation                                                                                              Quad SPI Flash Controller

                                                                                                                            Send Feedback
<!-- p.16-33 (pdf 1150) -->
cv_5v4
2020.02.28                                                                                                            srampart       16-33

             devsz Fields

             Bit                     Name                                      Description                                Access     Reset
         20:16       bytespersubsector                 Number of bytes per Block. This is required by the                  RW        0x10
                                                       controller for performing the write protection logic.
                                                       The number of bytes per block must be a power of 2
                                                       number.

         15:4        bytesperdevicepage                Number of bytes per device page. This is required by                RW        0x100
                                                       the controller for performing FLASH writes up to and
                                                       across page boundaries.

             3:0     numaddrbytes                      Number of address bytes. A value of 0 indicates 1                   RW         0x2
                                                       byte.


      srampart


                        Module Instance                            Base Address                           Register Address
             qspiregs                                       0xFF705000                       0xFF705018


                   Offset: 0x18
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                      Bit Fields

             31        30       29      28       27    26     25     24       23     22      21    20      19        18         17     16

                                                                     Reserved

             15        14       13      12       11    10      9     8         7     6        5    4        3        2          1      0

                                            Reserved                                                        addr
                                                                                                           RW 0x40



             srampart Fields

             Bit                     Name                                      Description                                Access     Reset
             6:0     addr                              Defines the size of the indirect read partition in the              RW        0x40
                                                       SRAM, in units of SRAM locations. By default, half of
                                                       the SRAM is reserved for indirect read operations and
                                                       half for indirect write operations.


 Quad SPI Flash Controller                                                                                                  Altera Corporation

         Send Feedback
<!-- p.16-34 (pdf 1151) -->
                                                                                                                                   cv_5v4
    16-34         indaddrtrig                                                                                                   2020.02.28

      indaddrtrig


                       Module Instance                        Base Address                             Register Address
            qspiregs                                   0xFF705000                         0xFF70501C


                  Offset: 0x1C
                  Access: RW

                                                                Bit Fields

            31        30        29      28   27   26     25     24          23    22      21    20      19     18         17     16

                                                                     addr
                                                                 RW 0x0

            15        14        13      12   11   10     9      8           7     6        5    4        3     2          1      0

                                                                     addr
                                                                 RW 0x0



            indaddrtrig Fields

            Bit                      Name                                   Description                             Access     Reset
         31:0        addr                         This is the base address that will be used by the AHB              RW         0x0
                                                  controller. When the incoming AHB read access
                                                  address matches a range of addresses from this trigger
                                                  address to the trigger address + 15, then the AHB
                                                  request will be completed by fetching data from the
                                                  Indirect Controllers SRAM.


      dmaper


                       Module Instance                        Base Address                             Register Address
            qspiregs                                   0xFF705000                         0xFF705020


                  Offset: 0x20
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.




Altera Corporation                                                                                            Quad SPI Flash Controller

                                                                                                                       Send Feedback
<!-- p.16-35 (pdf 1152) -->
cv_5v4
2020.02.28                                                                                                         remapaddr        16-35

                                                                     Bit Fields

             31        30       29      28   27      26     25       24      23        22      21    20      19     18         17     16

                                                                     Reserved

             15        14       13      12   11      10     9        8           7     6        5    4        3     2          1      0

                     Reserved                     numburstreqbytes                     Reserved                    numsglreqbytes
                                                      RW 0x0                                                             RW 0x0



             dmaper Fields

             Bit                     Name                                        Description                             Access     Reset
         11:8        numburstreqbytes                Number of bytes in a burst type request on the DMA                   RW         0x0
                                                     peripheral request. A programmed value of 0
                                                     represents a single byte. This should be setup before
                                                     starting the indirect read or write operation. The
                                                     actual number of bytes used is 2**(value in this
                                                     register) which will simplify implementation.

             3:0     numsglreqbytes                  Number of bytes in a single type request on the DMA                  RW         0x0
                                                     peripheral request. A programmed value of 0
                                                     represents a single byte. This should be setup before
                                                     starting the indirect read or write operation. The
                                                     actual number of bytes used is 2**(value in this
                                                     register) which will simplify implementation.


      remapaddr
                   This register is used to remap an incoming AHB address to a different address used by the FLASH device.


                        Module Instance                          Base Address                               Register Address
             qspiregs                                     0xFF705000                           0xFF705024


                   Offset: 0x24
                   Access: RW

                                                                     Bit Fields

             31        30       29      28   27      26     25       24      23        22      21    20      19     18         17     16

                                                                         value
                                                                      RW 0x0

             15        14       13      12   11      10     9        8           7     6        5    4        3     2          1      0

                                                                         value
                                                                      RW 0x0




 Quad SPI Flash Controller                                                                                                 Altera Corporation

         Send Feedback
<!-- p.16-36 (pdf 1153) -->
                                                                                                                                    cv_5v4
    16-36         modebit                                                                                                        2020.02.28

            remapaddr Fields

            Bit                     Name                                     Description                             Access     Reset
         31:0        value                           This offset is added to the incoming AHB address to              RW         0x0
                                                     determine the address used by the FLASH device.


      modebit


                       Module Instance                           Base Address                           Register Address
            qspiregs                                      0xFF705000                       0xFF705028


                  Offset: 0x28
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                    Bit Fields

            31        30       29      28       27   26     25     24       23     22      21    20      19     18         17     16

                                                                   Reserved

            15        14       13      12       11   10      9     8         7     6        5    4        3     2          1      0

                                     Reserved                                                         mode
                                                                                                      RW 0x0



            modebit Fields

            Bit                     Name                                     Description                             Access     Reset
            7:0      mode                            These are the 8 mode bits that are sent to the device            RW         0x0
                                                     following the address bytes if mode bit transmission
                                                     has been enabled.


      sramfill


                       Module Instance                           Base Address                           Register Address
            qspiregs                                      0xFF705000                       0xFF70502C




Altera Corporation                                                                                             Quad SPI Flash Controller

                                                                                                                        Send Feedback
<!-- p.16-37 (pdf 1154) -->
cv_5v4
2020.02.28                                                                                                          txthresh     16-37

                   Offset: 0x2C
                   Access: RO

                                                                    Bit Fields

             31        30       29      28   27    26        25     24      23     22      21    20      19     18         17      16

                                                                   indwrpart
                                                                     RO 0x0

             15        14       13      12   11    10        9      8        7     6        5    4        3     2          1       0

                                                                   indrdpart
                                                                     RO 0x0



             sramfill Fields

             Bit                     Name                                    Description                             Access     Reset
         31:16       indwrpart                     SRAM fill level (Indirect Write Partition) in units of             RO         0x0
                                                   SRAM words (4 bytes)

         15:0        indrdpart                     SRAM fill level (Indirect Read Parition) in units of               RO         0x0
                                                   SRAM words (4 bytes)


      txthresh


                        Module Instance                           Base Address                          Register Address
             qspiregs                                   0xFF705000                         0xFF705030


                   Offset: 0x30
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                    Bit Fields

             31        30       29      28   27    26        25     24      23     22      21    20      19     18         17      16

                                                                    Reserved

             15        14       13      12   11    10        9      8        7     6        5    4        3     2          1       0

                                                  Reserved                                                            level
                                                                                                                     RW 0x1




 Quad SPI Flash Controller                                                                                              Altera Corporation

         Send Feedback
<!-- p.16-38 (pdf 1155) -->
                                                                                                                                   cv_5v4
    16-38         rxthresh                                                                                                      2020.02.28

            txthresh Fields

            Bit                     Name                                    Description                             Access     Reset
            3:0      level                        Defines the level at which the transmit FIFO not full              RW         0x1
                                                  interrupt is generated


      rxthresh
                  Device Instruction Register


                       Module Instance                           Base Address                          Register Address
            qspiregs                                    0xFF705000                        0xFF705034


                  Offset: 0x34
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                   Bit Fields

            31        30       29      28   27     26       25     24      23     22      21    20      19     18         17     16

                                                                   Reserved

            15        14       13      12   11     10       9      8        7     6        5    4        3     2          1      0

                                                 Reserved                                                            level
                                                                                                                    RW 0x1



            rxthresh Fields

            Bit                     Name                                    Description                             Access     Reset
            3:0      level                        Defines the level at which the receive FIFO not empty              RW         0x1
                                                  interrupt is generated


      irqstat
                  The status fields in this register are set when the described event occurs and the interrupt is enabled in the
                  mask register. When any of these bit fields are set, the interrupt output is asserted high. The fields are each
                  cleared by writing a 1 to the field. Note that bit fields 7 thru 11 are only valid when legacy SPI mode is
                  active.


                       Module Instance                           Base Address                          Register Address
            qspiregs                                    0xFF705000                        0xFF705040



Altera Corporation                                                                                            Quad SPI Flash Controller

                                                                                                                       Send Feedback
<!-- p.16-39 (pdf 1156) -->
cv_5v4
2020.02.28                                                                                                            irqstat     16-39

                   Offset: 0x40
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                      Bit Fields

             31         30      29      28    27    26       25      24        23    22       21       20   19   18         17      16

                                                                     Reserved

             15         14      13      12    11    10       9        8        7      6       5        4    3    2          1       0

                   Reserved            indsr rxful rxthr txful txthr rxove indxf illeg protw indrd indop under                   Reserved
                                       amful    l  eshcm    l  eshcm    r   rlvl alacc ratte rejec done flowd
                                          l           p           p                     mpt     t          et
                                               RW          RW          RW     RW   RW                RW
                                         RW   0x0    RW   0x0    RW   0x0    0x0  0x0    RW    RW   0x0    RW
                                        0x0         0x0         0x1                     0x0   0x0         0x0



             irqstat Fields

             Bit                     Name                                      Description                            Access     Reset
             12       indsramfull                   Indirect Read Partition of SRAM is full and unable to              RW          0x0
                                                    immediately complete indirect operation

                                                          Value                          Description
                                                    0x1                   SRAM is full
                                                    0x0                   SRAM is not full

             11       rxfull                        Indicates that the receive FIFO is full or not. Only               RW          0x0
                                                    relevant in SPI legacy mode.

                                                         Value                       Description
                                                    0x0             Receive FIFO Not Full
                                                    0x1             Receive FIFO Full

             10       rxthreshcmp                   Indicates the number of entries in the receive FIFO                RW          0x0
                                                    with respect to the threshold specified in the
                                                    RXTHRESH register. Only relevant in SPI legacy
                                                    mode.

                                                     Value                          Description
                                                    0x0           FIFO has <= RXTHRESH entries
                                                    0x1           FIFO has > RXTHRESH entries




 Quad SPI Flash Controller                                                                                              Altera Corporation

         Send Feedback
<!-- p.16-40 (pdf 1157) -->
                                                                                                                 cv_5v4
    16-40         irqstat                                                                                     2020.02.28

            Bit               Name                         Description                          Access       Reset
            9        txfull          Indicates that the transmit FIFO is full or not. Only         RW         0x0
                                     relevant in SPI legacy mode.

                                        Value                    Description
                                     0x0          Transmit FIFO Not Full
                                     0x1          Transmit FIFO Full

            8        txthreshcmp     Indicates the number of entries in the transmit FIFO          RW         0x1
                                     with respect to the threshold specified in the
                                     TXTHRESH register. Only relevant in SPI legacy
                                     mode.

                                      Value                    Description
                                     0x0        FIFO has > TXTHRESH entries
                                     0x1        FIFO has <= TXTHRESH entries

            7        rxover          This should only occur in Legacy SPI mode. Set if an          RW         0x0
                                     attempt is made to push the RX FIFO when it is full.
                                     This bit is reset only by a system reset and cleared
                                     only when this register is read. If a new push to the
                                     RX FIFO occurs coincident with a register read this
                                     flag will remain set. 0 : no overflow has been detected.
                                     1 : an overflow has occurred.

                                        Value                    Description
                                     0x1           Receive Overflow
                                     0x0           No Receive Overflow

            6        indxfrlvl       Indirect Transfer Watermark Level Reached                     RW         0x0

                                        Value                    Description
                                     0x1          Water level reached
                                     0x0          No water level reached

            5        illegalacc      Illegal AHB access has been detected. AHB wrapping            RW         0x0
                                     bursts and the use of SPLIT/RETRY accesses will
                                     cause this error interrupt to trigger.

                                        Value                    Description
                                     0x1          Illegal AHB attempt
                                     0x0          No Illegal AHB attempt




Altera Corporation                                                                           Quad SPI Flash Controller

                                                                                                    Send Feedback
<!-- p.16-41 (pdf 1158) -->
cv_5v4
2020.02.28                                                                                                      irqmask      16-41

             Bit                  Name                                    Description                           Access      Reset
             4        protwrattempt                Write to protected area was attempted and rejected.            RW         0x0

                                                     Value                       Description
                                                    0x1       Write Attempt to protected area
                                                    0x0       No Write Attempt

             3        indrdreject                  Indirect operation was requested but could not be              RW         0x0
                                                   accepted. Two indirect operations already in storage.

                                                      Value                      Description
                                                    0x1       Indirect Operation Requested
                                                    0x0       No Indirect Operation

             2        indopdone                    Controller has completed last triggered indirect               RW         0x0
                                                   operation

                                                      Value                      Description
                                                    0x1       Completed Indirect Operation
                                                    0x0       No Indirect Operation

             1        underflowdet                 An underflow is detected when an attempt to transfer           RW         0x0
                                                   data is made when the transmit FIFO is empty. This
                                                   may occur when the AHB write data is being supplied
                                                   too slowly to keep up with the requested write
                                                   operation. This bit is reset only by a system reset and
                                                   cleared only when the register is read.

                                                          Value                     Description
                                                    0x1                Underflow
                                                    0x0                No Underflow



      irqmask
                   If disabled, the interrupt for the corresponding interrupt status register bit is disabled. If enabled, the
                   interrupt for the corresponding interrupt status register bit is enabled.


                        Module Instance                           Base Address                       Register Address
             qspiregs                                     0xFF705000                    0xFF705044


                   Offset: 0x44
                   Access: RW


 Quad SPI Flash Controller                                                                                         Altera Corporation

         Send Feedback
<!-- p.16-42 (pdf 1159) -->
                                                                                                                                cv_5v4
    16-42          irqmask                                                                                                   2020.02.28

                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                    Bit Fields

            31         30     29      28    27    26    25         24       23     22      21   20   19    18         17      16

                                                                   Reserved

            15         14     13      12    11    10        9      8         7     6       5    4    3     2          1       0

                  Reserved           indsr rxful rxthr txful txthr rxove indxf illeg protw indrd indop under               Reserved
                                     amful    l  eshcm    l  eshcm    r   rlvl alacc ratte rejec done flowd
                                        l           p           p                     mpt     t          et
                                             RW          RW          RW     RW   RW                RW
                                       RW   0x0    RW   0x0    RW   0x0    0x0  0x0    RW    RW   0x0    RW
                                      0x0         0x0         0x0                     0x0   0x0         0x0



            irqmask Fields

            Bit                    Name                                      Description                        Access     Reset
            12       indsramfull                                                                                 RW          0x0
                                                    Value                        Description
                                                  0x0           Disable Interrupt by Masking
                                                  0x1           Enable Interrupt

            11       rxfull                                                                                      RW          0x0
                                                    Value                        Description
                                                  0x0           Disable Interrupt by Masking
                                                  0x1           Enable Interrupt

            10       rxthreshcmp                                                                                 RW          0x0
                                                    Value                        Description
                                                  0x0           Disable Interrupt by Masking
                                                  0x1           Enable Interrupt

            9        txfull                                                                                      RW          0x0
                                                    Value                        Description
                                                  0x0           Disable Interrupt by Masking
                                                  0x1           Enable Interrupt

            8        txthreshcmp                                                                                 RW          0x0
                                                    Value                        Description
                                                  0x0           Disable Interrupt by Masking
                                                  0x1           Enable Interrupt



Altera Corporation                                                                                        Quad SPI Flash Controller

                                                                                                                   Send Feedback
<!-- p.16-43 (pdf 1160) -->
cv_5v4
2020.02.28                                                                  lowwrprot     16-43

             Bit             Name                      Description            Access     Reset
             7     rxover                                                       RW        0x0
                                     Value                  Description
                                    0x0      Disable Interrupt by Masking
                                    0x1      Enable Interrupt

             6     indxfrlvl                                                    RW        0x0
                                     Value                  Description
                                    0x0      Disable Interrupt by Masking
                                    0x1      Enable Interrupt

             5     illegalacc                                                   RW        0x0
                                     Value                  Description
                                    0x0      Disable Interrupt by Masking
                                    0x1      Enable Interrupt

             4     protwrattempt                                                RW        0x0
                                     Value                  Description
                                    0x0      Disable Interrupt by Masking
                                    0x1      Enable Interrupt

             3     indrdreject                                                  RW        0x0
                                     Value                  Description
                                    0x0      Disable Interrupt by Masking
                                    0x1      Enable Interrupt

             2     indopdone                                                    RW        0x0
                                     Value                  Description
                                    0x0      Disable Interrupt by Masking
                                    0x1      Enable Interrupt

             1     underflowdet                                                 RW        0x0
                                     Value                  Description
                                    0x0      Disable Interrupt by Masking
                                    0x1      Enable Interrupt



      lowwrprot




 Quad SPI Flash Controller                                                       Altera Corporation

         Send Feedback
<!-- p.16-44 (pdf 1161) -->
                                                                                                                                cv_5v4
    16-44         uppwrprot                                                                                                  2020.02.28

                       Module Instance                       Base Address                           Register Address
            qspiregs                                  0xFF705000                       0xFF705050


                  Offset: 0x50
                  Access: RW

                                                                Bit Fields

            31        30       29      28   27   26     25     24       23     22      21    20      19     18         17     16

                                                              subsector
                                                                RW 0x0

            15        14       13      12   11   10      9     8         7     6        5    4        3     2          1      0

                                                              subsector
                                                                RW 0x0



            lowwrprot Fields

            Bit                     Name                                 Description                             Access     Reset
         31:0        subsector                   The block number that defines the lower block in the             RW         0x0
                                                 range of blocks that is to be locked from writing. The
                                                 definition of a block in terms of number of bytes is
                                                 programmable via the Device Size Configuration
                                                 register.


      uppwrprot


                       Module Instance                       Base Address                           Register Address
            qspiregs                                  0xFF705000                       0xFF705054


                  Offset: 0x54
                  Access: RW

                                                                Bit Fields

            31        30       29      28   27   26     25     24       23     22      21    20      19     18         17     16

                                                              subsector
                                                                RW 0x0

            15        14       13      12   11   10      9     8         7     6        5    4        3     2          1      0

                                                              subsector
                                                                RW 0x0




Altera Corporation                                                                                         Quad SPI Flash Controller

                                                                                                                    Send Feedback
<!-- p.16-45 (pdf 1162) -->
cv_5v4
2020.02.28                                                                                                         wrprot     16-45

             uppwrprot Fields

             Bit                     Name                                  Description                             Access     Reset
         31:0        subsector                    The block number that defines the upper block in the              RW         0x0
                                                  range of blocks that is to be locked from writing. The
                                                  definition of a block in terms of number of bytes is
                                                  programmable via the Device Size Configuration
                                                  register.


      wrprot


                        Module Instance                       Base Address                            Register Address
             qspiregs                                  0xFF705000                        0xFF705058


                   Offset: 0x58
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                  Reserved

             15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                       Reserved                                                        en      inv
                                                                                                                       RW     RW 0x0
                                                                                                                      0x0




 Quad SPI Flash Controller                                                                                           Altera Corporation

         Send Feedback
<!-- p.16-46 (pdf 1163) -->
                                                                                                                            cv_5v4
    16-46         indrd                                                                                                  2020.02.28

            wrprot Fields

            Bit                  Name                                 Description                          Access       Reset
            1        en                         When enabled, any AHB write access with an address            RW         0x0
                                                within the protection region defined in the lower and
                                                upper write protection registers is rejected. An AHB
                                                error response is generated and an interrupt source
                                                triggered. When disabled, the protection region is
                                                disabled.

                                                  Value                    Description
                                                0x1        AHB Write Access rejected
                                                0x0        Protection Region Disabled

            0        inv                        When enabled, the protection region defined in the            RW         0x0
                                                lower and upper write protection registers is inverted
                                                meaning it is the region that the system is permitted
                                                to write to. When disabled, the protection region
                                                defined in the lower and upper write protection
                                                registers is the region that the system is not permitted
                                                to write to.

                                                  Value                     Description
                                                0x1         Write Region allowed
                                                0x0         Write Region not allowed



      indrd


                          Module Instance                   Base Address                         Register Address
            qspiregs                                  0xFF705000                    0xFF705060


                  Offset: 0x60
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.




Altera Corporation                                                                                      Quad SPI Flash Controller

                                                                                                               Send Feedback
<!-- p.16-47 (pdf 1164) -->
cv_5v4
2020.02.28                                                                                                            indrd     16-47

                                                                      Bit Fields

             31      30      29      28       27   26        25       24      23        22    21      20   19   18         17     16

                                                                      Reserved

             15      14      13      12       11   10        9        8        7        6      5      4    3    2          1      0

                                   Reserved                                   num_ind_        ind_  rd_ sram_ rd_ cance         start
                                                                              ops_done        ops_ queue full statu   l
                                                                                                                                RW 0x0
                                                                                             done_    d          s
                                                                                   RO 0x0                  RW        RW
                                                                                             statu
                                                                                                     RO   0x0   RO  0x0
                                                                                                 s
                                                                                                    0x0        0x0
                                                                                                RW
                                                                                               0x0



             indrd Fields

             Bit                  Name                                         Description                           Access     Reset
             7:6   num_ind_ops_done                This field contains the number of indirect operations              RO         0x0
                                                   which have been completed. This is used in conjunc‐
                                                   tion with the indirect completion status field (bit 5).

             5     ind_ops_done_status             This field is set to 1 when an indirect operation has              RW         0x0
                                                   completed. Write a 1 to this field to clear it.

                                                     Value                            Description
                                                   0x1            Indirect Op Complete operation
                                                   0x0            Indirect Op Not Complete

             4     rd_queued                       Two indirect read operations have been queued                      RO         0x0

                                                        Value                           Description
                                                   0x1              Queued Indirect Read
                                                   0x0              No Queued Read

             3     sram_full                       SRAM full and unable to immediately complete an                    RW         0x0
                                                   indirect operation. Write a 1 to this field to clear it. ;
                                                   indirect operation (status)

                                                    Value                             Description
                                                   0x1           Sram Full- Cant complete operation
                                                   0x0           SRram Not Full




 Quad SPI Flash Controller                                                                                             Altera Corporation

         Send Feedback
<!-- p.16-48 (pdf 1165) -->
                                                                                                                                      cv_5v4
    16-48         indrdwater                                                                                                       2020.02.28

            Bit                     Name                                       Description                             Access     Reset
            2        rd_status                   Indirect read operation in progress (status)                           RO         0x0

                                                   Value                           Description
                                                 0x1           Read Operation in progress
                                                 0x0           No read operation in progress

            1        cancel                      This bit will cancel all ongoing indirect read                         RW         0x0
                                                 operations.

                                                   Value                           Description
                                                 0x1           Cancel Indirect Read
                                                 0x0           Do Not Cancel Indirect Read

            0        start                       When this bit is enabled, it will trigger an indirect                  RW         0x0
                                                 read operation. The assumption is that the indirect
                                                 start address and the indirect number of bytes register
                                                 is setup before triggering the indirect read operation.

                                                      Value                          Description
                                                 0x1             Trigger Indirect Read
                                                 0x0             No Indirect Read



      indrdwater


                       Module Instance                          Base Address                              Register Address
            qspiregs                                   0xFF705000                            0xFF705064


                  Offset: 0x64
                  Access: RW

                                                                   Bit Fields

            31        30       29      28   27   26      25       24       23        22      21    20      19     18         17     16

                                                                       level
                                                                   RW 0x0

            15        14       13      12   11   10        9       8           7     6        5    4        3     2          1      0

                                                                       level
                                                                   RW 0x0




Altera Corporation                                                                                               Quad SPI Flash Controller

                                                                                                                          Send Feedback
<!-- p.16-49 (pdf 1166) -->
cv_5v4
2020.02.28                                                                                                   indrdstaddr       16-49

             indrdwater Fields

             Bit                     Name                                   Description                             Access     Reset
         31:0        level                        This represents the minimum fill level of the SRAM                 RW         0x0
                                                  before a DMA peripheral access is permitted. When
                                                  the SRAM fill level passes the watermark, an interrupt
                                                  is also generated. This field can be disabled by writing
                                                  a value of all zeroes. The units of this register are
                                                  BYTES


      indrdstaddr


                        Module Instance                       Base Address                             Register Address
             qspiregs                                  0xFF705000                         0xFF705068


                   Offset: 0x68
                   Access: RW

                                                                 Bit Fields

             31        30       29      28   27   26     25     24          23    22      21    20      19     18         17     16

                                                                     addr
                                                                 RW 0x0

             15        14       13      12   11   10      9      8          7     6        5    4        3     2          1      0

                                                                     addr
                                                                 RW 0x0



             indrdstaddr Fields

             Bit                     Name                                   Description                             Access     Reset
         31:0        addr                         This is the start address from which the indirect                  RW         0x0
                                                  access will commence its READ operation.


      indrdcnt


                        Module Instance                       Base Address                             Register Address
             qspiregs                                  0xFF705000                         0xFF70506C




 Quad SPI Flash Controller                                                                                            Altera Corporation

         Send Feedback
<!-- p.16-50 (pdf 1167) -->
                                                                                                                                      cv_5v4
    16-50         indwr                                                                                                            2020.02.28

                  Offset: 0x6C
                  Access: RW

                                                                   Bit Fields

            31        30       29      28       27   26     25     24      23        22      21    20      19     18         17     16

                                                                       value
                                                                    RW 0x0

            15        14       13      12       11   10     9      8           7     6        5     4       3     2          1      0

                                                                       value
                                                                    RW 0x0



            indrdcnt Fields

            Bit                     Name                                       Description                             Access     Reset
         31:0        value                           This is the number of bytes that the indirect access               RW         0x0
                                                     will consume. This can be bigger than the configured
                                                     size of SRAM.


      indwr


                       Module Instance                           Base Address                             Register Address
            qspiregs                                      0xFF705000                         0xFF705070


                  Offset: 0x70
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                   Bit Fields

            31        30       29      28       27   26     25     24      23        22      21    20      19     18         17     16

                                                                   Reserved

            15        14       13      12       11   10     9      8           7     6        5     4       3     2          1      0

                                     Reserved                                   indcnt    inddo rdque sramf rdsta cance           start
                                                                                            ne   ued   ull    t     l
                                                                                RO 0x0                                            RW 0x0
                                                                                              RW    RO      RO    RO       RW
                                                                                             0x0   0x0     0x0   0x0      0x0




Altera Corporation                                                                                               Quad SPI Flash Controller

                                                                                                                          Send Feedback
<!-- p.16-51 (pdf 1168) -->
cv_5v4
2020.02.28                                                                                       indwr     16-51

             indwr Fields

             Bit              Name                          Description                         Access    Reset
             7:6   indcnt            This field contains the count of indirect operations        RO        0x0
                                     which have been completed. This is used in conjunc‐
                                     tion with the indirect completion status field (bit 5).

             5     inddone           This field is set to 1 when an indirect operation has       RW        0x0
                                     completed. Write a 1 to this field to clear it.

                                       Value                     Description
                                     0x1        Indirect operation completed
                                     0x0        No Action

             4     rdqueued          Two indirect write operations have been queued              RO        0x0

                                       Value                     Description
                                     0x1        Two Indirect write operation
                                     0x0        No Action

             3     sramfull                                                                      RO        0x0

             2     rdstat            Indirect write operation in progress (status)               RO        0x0

                                        Value                    Description
                                     0x1          Indirect write operation
                                     0x0          No Action

             1     cancel            Writing a 1 to this bit will cancel all ongoing indirect    RW        0x0
                                     write operations.

                                       Value                    Description
                                     0x1        Cancel Indirect write operation
                                     0x0        No Action

             0     start             Writing a 1 to this bit will trigger an indirect write      RW        0x0
                                     operation. The assumption is that the indirect start
                                     address and the indirect number of bytes register is
                                     setup before triggering the indirect write operation.

                                       Value                    Description
                                     0x1        Trigger indirect write operation
                                     0x0        No Action



 Quad SPI Flash Controller                                                                        Altera Corporation

         Send Feedback
<!-- p.16-52 (pdf 1169) -->
                                                                                                                                    cv_5v4
    16-52         indwrwater                                                                                                     2020.02.28

      indwrwater


                       Module Instance                        Base Address                             Register Address
            qspiregs                                  0xFF705000                          0xFF705074


                  Offset: 0x74
                  Access: RW

                                                                 Bit Fields

            31        30       29      28   27   26      25     24       23       22      21    20      19     18         17      16

                                                                    level
                                                              RW 0xFFFFFFFF

            15        14       13      12   11   10      9      8           7     6        5    4        3     2          1       0

                                                                    level
                                                              RW 0xFFFFFFFF



            indwrwater Fields

            Bit                     Name                                    Description                             Access      Reset
         31:0        level                       This represents the maximum fill level of the SRAM                  RW        0xFFFFF
                                                 before a DMA peripheral access is permitted. When                               FFF
                                                 the SRAM fill level falls below the watermark, an
                                                 interrupt is also generated. This field can be disabled
                                                 by writing a value of all ones. The units of this register
                                                 are bytes.


      indwrstaddr


                       Module Instance                        Base Address                             Register Address
            qspiregs                                  0xFF705000                          0xFF705078


                  Offset: 0x78
                  Access: RW




Altera Corporation                                                                                            Quad SPI Flash Controller

                                                                                                                       Send Feedback
<!-- p.16-53 (pdf 1170) -->
cv_5v4
2020.02.28                                                                                                      indwrcnt       16-53

                                                                 Bit Fields

             31        30       29      28   27   26     25     24          23    22      21    20      19     18         17     16

                                                                     addr
                                                                 RW 0x0

             15        14       13      12   11   10      9     8           7     6        5    4        3     2          1      0

                                                                     addr
                                                                 RW 0x0



             indwrstaddr Fields

             Bit                     Name                                   Description                             Access     Reset
         31:0        addr                         This is the start address from which the indirect                  RW         0x0
                                                  access will commence its write operation.


      indwrcnt


                        Module Instance                       Base Address                             Register Address
             qspiregs                                  0xFF705000                         0xFF70507C


                   Offset: 0x7C
                   Access: RW

                                                                 Bit Fields

             31        30       29      28   27   26     25     24          23    22      21    20      19     18         17     16

                                                                    value
                                                                 RW 0x0

             15        14       13      12   11   10      9     8           7     6        5    4        3     2          1      0

                                                                    value
                                                                 RW 0x0



             indwrcnt Fields

             Bit                     Name                                   Description                             Access     Reset
         31:0        value                        This is the number of bytes that the indirect access               RW         0x0
                                                  will consume. This can be bigger than the configured
                                                  size of SRAM.




 Quad SPI Flash Controller                                                                                            Altera Corporation

         Send Feedback
<!-- p.16-54 (pdf 1171) -->
                                                                                                                                          cv_5v4
    16-54         flashcmd                                                                                                             2020.02.28

      flashcmd


                       Module Instance                             Base Address                          Register Address
            qspiregs                                      0xFF705000                        0xFF705090


                  Offset: 0x90
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                     Bit Fields

            31        30       29       28      27   26      25      24      23     22      21      20      19     18         17        16

                                      cmdopcode                            enrdd    numrddatabytes       encmd enmod          numaddrbytes
                                                                            ata                           addr ebit
                                       RW 0x0                                            RW 0x0                                    RW 0x0
                                                                             RW                              RW    RW
                                                                            0x0                             0x0   0x0

            15        14       13       12      11   10      9       8        7     6        5      4        3     2          1         0

      enwrdata        numwrdatabytes                  numdummybytes                              Reserved                 cmdex      execcmd
                                                                                                                          ecsta
        RW 0x0               RW 0x0                       RW 0x0                                                                      RW 0x0
                                                                                                                            t
                                                                                                                            RO
                                                                                                                           0x0



            flashcmd Fields

            Bit                     Name                                      Description                               Access        Reset
        31:24        cmdopcode                       The command opcode field should be setup before                     RW            0x0
                                                     triggering the command. For example, 0x20 maps to
                                                     SubSector Erase. Writeing to the execute field (bit 0)
                                                     of this register launches the command. NOTE : Using
                                                     this approach to issue commands to the device will
                                                     make use of the instruction type of the device instruc‐
                                                     tion configuration register. If this field is set to 2'b00,
                                                     then the command opcode, command address,
                                                     command dummy bytes and command data will all
                                                     be transferred in a serial fashion. If this field is set to
                                                     2'b01, then the command opcode, command address,
                                                     command dummy bytes and command data will all
                                                     be transferred in parallel using DQ0 and DQ1 pins. If
                                                     this field is set to 2'b10, then the command opcode,
                                                     command address, command dummy bytes and
                                                     command data will all be transferred in parallel using
                                                     DQ0, DQ1, DQ2 and DQ3 pins.



Altera Corporation                                                                                                Quad SPI Flash Controller

                                                                                                                           Send Feedback
<!-- p.16-55 (pdf 1172) -->
cv_5v4
2020.02.28                                                                                      flashcmd     16-55

             Bit              Name                           Description                         Access     Reset
             23    enrddata          If enabled, the command specified in the command              RW        0x0
                                     opcode field (bits 31:24) requires read data bytes to be
                                     received from the device.

                                       Value                     Description
                                     0x1        Command Requires read data
                                     0x0        No Action

         22:20     numrddatabytes    Up to 8 data bytes may be read using this command.            RW        0x0
                                     Set to 0 for 1 byte and 7 for 8 bytes.

                                           Value                     Description
                                     0x0                   Read 1 Byte
                                     0x1                   Read 2 Byte
                                     0x2                   Read 3 Byte
                                     0x3                   Read 4 Byte
                                     0x4                   Read 5 Byte
                                     0x5                   Read 6 Byte
                                     0x6                   Read 7 Byte
                                     0x7                   Read 8 Byte

             19    encmdaddr         If enabled, the command specified in bits 31:24               RW        0x0
                                     requires an address. This should be setup before
                                     triggering the command via writing a 1 to the execute
                                     field.

                                      Value                     Description
                                     0x1       Command in bits 31:24 requires address
                                     0x0       No Action

             18    enmodebit         Set to 1 to ensure the mode bits as defined in the            RW        0x0
                                     Mode Bit Configuration register are sent following the
                                     address bytes.

                                       Value                     Description
                                     0x1        Mode Bit follows address bytes
                                     0x0        No Action




 Quad SPI Flash Controller                                                                          Altera Corporation

         Send Feedback
<!-- p.16-56 (pdf 1173) -->
                                                                                                                     cv_5v4
    16-56         flashcmd                                                                                        2020.02.28

            Bit                 Name                          Description                           Access       Reset
        17:16        numaddrbytes      Set to the number of address bytes required (the                RW         0x0
                                       address itself is programmed in the FLASH
                                       COMMAND ADDRESS REGISTERS). This should
                                       be setup before triggering the command via bit 0 of
                                       this register. 2'b00 : 1 address byte 2'b01 : 2 address
                                       bytes 2'b10 : 3 address bytes 2'b11 : 4 address bytes

                                          Value                     Description
                                       0x0           Write 1 Address Byte
                                       0x1           Write 2 Address Bytes
                                       0x2           Write 3 Address Bytes
                                       0x3           Write 4 Address Bytes

            15       enwrdata          Set to 1 if the command specified in the command                RW         0x0
                                       opcode field requires write data bytes to be sent to the
                                       device.

                                        Value                     Description
                                       0x1        Command requires write data bytes
                                       0x0        No Action

        14:12        numwrdatabytes    Up to 8 Data bytes may be written using this                    RW         0x0
                                       command.

                                             Value                     Description
                                       0x0                 Write 1 Byte
                                       0x1                 Write 2 Byte
                                       0x2                 Write 3 Byte
                                       0x3                 Write 4 Byte
                                       0x4                 Write 5 Byte
                                       0x5                 Write 6 Byte
                                       0x6                 Write 7 Byte
                                       0x7                 Write 8 Byte

         11:7        numdummybytes     Set to the number of dummy bytes required This                  RW         0x0
                                       should be setup before triggering the command via
                                       the execute field of this register.




Altera Corporation                                                                               Quad SPI Flash Controller

                                                                                                        Send Feedback
<!-- p.16-57 (pdf 1174) -->
cv_5v4
2020.02.28                                                                                                     flashcmdaddr       16-57

             Bit                     Name                                     Description                              Access     Reset
             1       cmdexecstat                  Command execution in progress.                                        RO         0x0

                                                       Value                       Description
                                                  0x1           Command Execution Status
                                                  0x0           No Action

             0       execcmd                      Execute the command.                                                  RW         0x0

                                                        Value                       Description
                                                  0x1             Execute Command
                                                  0x0             No Action



      flashcmdaddr


                        Module Instance                         Base Address                             Register Address
             qspiregs                                    0xFF705000                         0xFF705094


                   Offset: 0x94
                   Access: RW

                                                                   Bit Fields

             31        30       29      28   27   26       25     24          23    22      21    20      19      18         17     16

                                                                       addr
                                                                   RW 0x0

             15        14       13      12   11   10       9       8          7     6        5    4        3      2          1      0

                                                                       addr
                                                                   RW 0x0



             flashcmdaddr Fields

             Bit                     Name                                     Description                              Access     Reset
         31:0        addr                         This should be setup before triggering the command                    RW         0x0
                                                  with execute field (bit 0) of the Flash Command
                                                  Control register. It is the address used by the
                                                  command specified in the opcode field (bits 31:24) of
                                                  the Flash Command Control register.



 Quad SPI Flash Controller                                                                                               Altera Corporation

         Send Feedback
<!-- p.16-58 (pdf 1175) -->
                                                                                                                                   cv_5v4
    16-58         flashcmdrddatalo                                                                                              2020.02.28

      flashcmdrddatalo


                       Module Instance                       Base Address                              Register Address
            qspiregs                                  0xFF705000                          0xFF7050A0


                  Offset: 0xA0
                  Access: RW

                                                                Bit Fields

            31        30       29      28   27   26     25      24          23    22      21    20      19     18         17     16

                                                                     data
                                                                 RW 0x0

            15        14       13      12   11   10      9      8           7     6        5    4        3     2          1      0

                                                                     data
                                                                 RW 0x0



            flashcmdrddatalo Fields

            Bit                     Name                                    Description                             Access     Reset
         31:0        data                        This is the data that is returned by the flash device for           RW         0x0
                                                 any status or configuration read operation carried out
                                                 by triggering the event in the control register. The
                                                 register will be valid when the polling bit in the
                                                 control register is low.


      flashcmdrddataup
                  Device Instruction Register


                       Module Instance                       Base Address                              Register Address
            qspiregs                                  0xFF705000                          0xFF7050A4


                  Offset: 0xA4
                  Access: RW




Altera Corporation                                                                                            Quad SPI Flash Controller

                                                                                                                       Send Feedback
<!-- p.16-59 (pdf 1176) -->
cv_5v4
2020.02.28                                                                                              flashcmdwrdatalo       16-59

                                                                 Bit Fields

             31        30       29      28   27   26     25     24          23    22      21    20      19     18         17     16

                                                                     data
                                                                 RW 0x0

             15        14       13      12   11   10      9      8          7     6        5    4        3     2          1      0

                                                                     data
                                                                 RW 0x0



             flashcmdrddataup Fields

             Bit                     Name                                   Description                             Access     Reset
         31:0        data                         This is the data that is returned by the FLASH device              RW         0x0
                                                  for any status or configuration read operation carried
                                                  out by triggering the event in the control register. The
                                                  register will be valid when the polling bit in the
                                                  control register is low.


      flashcmdwrdatalo


                        Module Instance                       Base Address                             Register Address
             qspiregs                                  0xFF705000                         0xFF7050A8


                   Offset: 0xA8
                   Access: RW

                                                                 Bit Fields

             31        30       29      28   27   26     25     24          23    22      21    20      19     18         17     16

                                                                     data
                                                                 RW 0x0

             15        14       13      12   11   10      9      8          7     6        5    4        3     2          1      0

                                                                     data
                                                                 RW 0x0




 Quad SPI Flash Controller                                                                                            Altera Corporation

         Send Feedback
<!-- p.16-60 (pdf 1177) -->
                                                                                                                                   cv_5v4
    16-60         flashcmdwrdataup                                                                                              2020.02.28

            flashcmdwrdatalo Fields

            Bit                     Name                                    Description                             Access     Reset
         31:0        data                        This is the command write data lower byte. This                     RW         0x0
                                                 should be setup before triggering the command with
                                                 execute field (bit 0) of the Flash Command Control
                                                 register. It is the data that is to be written to the flash
                                                 for any status or configuration write operation carried
                                                 out by triggering the event in the Flash Command
                                                 Control register.


      flashcmdwrdataup


                       Module Instance                        Base Address                             Register Address
            qspiregs                                  0xFF705000                          0xFF7050AC


                  Offset: 0xAC
                  Access: RW

                                                                 Bit Fields

            31        30       29      28   27   26      25     24          23    22      21    20      19     18         17     16

                                                                     data
                                                                 RW 0x0

            15        14       13      12   11   10      9      8           7     6        5    4        3     2          1      0

                                                                     data
                                                                 RW 0x0



            flashcmdwrdataup Fields

            Bit                     Name                                    Description                             Access     Reset
         31:0        data                        This is the command write data upper byte. This                     RW         0x0
                                                 should be setup before triggering the command with
                                                 execute field (bit 0) of the Flash Command Control
                                                 register. It is the data that is to be written to the flash
                                                 for any status or configuration write operation carried
                                                 out by triggering the event in the Flash Command
                                                 Control register.


      moduleid



Altera Corporation                                                                                            Quad SPI Flash Controller

                                                                                                                       Send Feedback
<!-- p.16-61 (pdf 1178) -->
cv_5v4
2020.02.28                                                               QSPI Flash Module Data (AHB Slave) Address Map          16-61

                        Module Instance                        Base Address                             Register Address
             qspiregs                                  0xFF705000                          0xFF7050FC


                   Offset: 0xFC
                   Access: RO
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30       29      28   27   26      25     24       23       22      21    20      19     18         17     16

                                  Reserved                                                       value
                                                                                                RO 0x1001

             15        14       13      12   11   10      9      8           7     6        5     4       3     2          1      0

                                                                     value
                                                                RO 0x1001



             moduleid Fields

             Bit                     Name                                    Description                             Access     Reset
         24:0        value                                                                                            RO        0x1001



      QSPI Flash Module Data (AHB Slave) Address Map
                   This address space is allocated for QSPI direct, indirect, and SPI legacy mode accesses. For more
                   information, please refer to the Quad SPI Flash Controller chapter in the Hard Processor System Technical
                   Reference Manual.

      Table 16-5: QSPI Flash Module Data Space Address Range
                   Module Instance                             Start Address                                   End Address
             QSPI_DATA                       0xFFA00000                                               0xFFAFFFFF




 Quad SPI Flash Controller                                                                                             Altera Corporation

         Send Feedback
