<!-- source: cv_5v4.pdf | pdf pages 462-477 | printed pages 7-1 to 7-16 | revision 5v4 (2020.02.28, Quartus Prime 20.1) -->
<!-- cite as: chapter file + printed page, never the PDF page -->

# 7. Scan Manager

<!-- no printed page (pdf 462) -->
        2020.02.28
                                                                                                                             Scan Manager
                                                                                                                                                                             7
       cv_5v4                       Subscribe                 Send Feedback


                The scan manager is used to configure and manage the HPS I/O pins, and communicate with the FPGA
                JTAG test access port (TAP) controller. The scan manager drives the HPS I/O scan chains to configure the
                I/O bank properties before the pins are used by the peripherals in HPS. The scan manager can also
                optionally communicate with the FPGA JTAG TAP controller to send commands for purposes such as
                managing cyclic redundancy check (CRC) errors detected by the FPGA control block. When the scan
                manager communicates with the FPGA JTAG TAP controller, input on the FPGA JTAG pins is ignored.
                The scan manager contains an Arm JTAG Access Port (JTAG-AP). The JTAG-AP implements a multiple
                scan-chain JTAG master interface. One scan chain connects to the FPGA JTAG and uses the standard
                JTAG signals. Four other scan chains connect to the HPS I/O banks, using the JTAG clock and data
                outputs as a parallel-to-serial converter.


    Features of the Scan Manager
                • Drives all the I/O scan chains for HPS I/O banks
                • Allows the HPS to access the FPGA JTAG TAP controller




     Intel Corporation. All rights reserved. Intel, the Intel logo, Altera, Arria, Cyclone, Enpirion, MAX, Nios, Quartus and Stratix words and logos are trademarks of
     Intel Corporation or its subsidiaries in the U.S. and/or other countries. Intel warrants performance of its FPGA and semiconductor products to current                 ISO
     specifications in accordance with Intel's standard warranty, but reserves the right to make changes to any products and services at any time without notice.        9001:2015
     Intel assumes no responsibility or liability arising out of the application or use of any information, product, or service described herein except as expressly     Registered
     agreed to in writing by Intel. Intel customers are advised to obtain the latest version of device specifications before relying on any published information
     and before placing orders for products or services.
     *Other names and brands may be claimed as the property of others.

www.altera.com
101 Innovation Drive, San Jose, CA 95134
<!-- p.7-2 (pdf 463) -->
                                                                                                                                       cv_5v4
     7-2           Scan Manager Block Diagram and System Integration                                                                2020.02.28



      Scan Manager Block Diagram and System Integration
      Figure 7-1: Scan Manager Block Diagram
                  (1) Not all devices contain all the banks depicted.



               System          fpgajtagen                             FPGA Portion
               Manager           (select)
                                                                            JTAG TAP             Control
                                                        JTAG                                      Block
                                                       Switch               Controller
           FPGA JTAG Pins


                                                                     Scan Manager                    (CONFIG_IO Mode)    HPS I/O Pins (1)
                                            Scan Chain 7                                                     IOCSR
                                                                                                           Multiplexer
                                                                                                                             I/O Bank 6
                                                           Scan Chain 3                                     IOCSR 3


                                                           Scan Chain 2                                                     I/O Bank 7A
                                                                                                            IOCSR 2
                                        JTAG-AP

                                                                                                                            I/O Bank 7C
                                                           Scan Chain 1                                     IOCSR 1
                                                                                                                            I/O Bank 7B

                                                                                                                            I/O Bank 7E
                                                           Scan Chain 0                                     IOCSR 0
                                                                                                                            I/O Bank 7D



                                        Register Slave Interface


                                                                  L4 Peripheral Bus (osc1_clk)



                  The processor accesses the scan manager through the register slave interface connected to the level 4 (L4)
                  peripheral bus.

      Arm JTAG-AP Signal Use in the Scan Manager
                  The following table describes how the Arm JTAG-AP signals are connected in the scan manager. These
                  signals are internal to the scan manager, are provided here for reference only, and are not shown in the
                  preceding figure. The signal, register, and field names listed in the table match the names used in the Arm
                  Debug Interface v5 Architecture Specification.




Altera Corporation                                                                                                          Scan Manager

                                                                                                                         Send Feedback
<!-- p.7-3 (pdf 464) -->
cv_5v4
2020.02.28                                                                            Arm JTAG-AP Scan Chains        7-3


                       Signal                     Direction                         Implementation

             SRSTCONNECTED[7:0]               Input             Tied to 0. The read-only SRSTCONNECTED field in the
                                                                CSW register always reads as 0.


             PORTCONNECTED[7:0]               Input             Tied to 0x8F, which connects only ports 0-3 and 7.
                                                                The read-only PORTCONNECTED field in the CSW
                                                                register reads as 1 when the PORTSEL register is
                                                                written with a value that enables one of the
                                                                connected ports, and reads as 0 otherwise.

             PORTENABLED[7:0]                 Input             Tied to 0x8F, so all connected ports are always
                                                                considered powered on. The Arm JTAG AP PSTA
                                                                register is not supported. Software does not need to
                                                                monitor the status of ports 0-3 because they are
                                                                always on. For port 7, software can read the mode
                                                                field of the stat register in the FPGA manager to
                                                                determine the FPGA power status.

             nSRSTOUT[7:0]                    Output            Not connected. Writing to the SRST_OUT field of the
                                                                CSW register has no effect.


             nTRST*[7:0]                      Output            nTRST*[7] is connected to the FPGA JTAG TAP
                                                                controller and nTRST*[6:0] are not connected.
                                                                Writing to the TRST_OUT field of the CSW register
                                                                (the trst bit of the stat register in the scan
                                                                manager) has an effect only when port 7 is enabled
                                                                by software. For details, refer to “Communicating
                                                                with the JTAG TAP Controller".


                Related Information
                • stat on page 7-9
                  Information about configuring the scan manager's stat register
                • Communicating with the JTAG TAP Controller on page 7-6

      Arm JTAG-AP Scan Chains
                The Arm JTAG-AP supports up to eight scan chains. The scan manager uses only scan chains 0, 1, 2, 3,
                and 7.
                Scan chain 7 of the JTAG-AP connects to FPGA JTAG TAP controller. When the system manager
                undergoes a cold reset, this connection is disabled and the FPGA JTAG pins are connected to the FPGA
                JTAG TAP controller. You can configure the system manager to enable the connection, which allows
                software running on the HPS to communicate with the FPGA JTAG TAP controller. In this case, software
                can send JTAG commands (such as the SHIFT_EDERROR_REG JTAG instruction) to the FPGA JTAG and get
                responses to determine details about CRC errors detected by the control block when the FPGA fabric is in
                user mode. Through the FPGA manager, software can determine that a CRC error was detected. For more


 Scan Manager                                                                                            Altera Corporation

         Send Feedback
<!-- p.7-4 (pdf 465) -->
                                                                                                                         cv_5v4
     7-4         Arm JTAG-AP Scan Chains                                                                              2020.02.28

                 information about the TAP controller, refer to the Communicating with the JTAG TAP Controller section of
                 this chapter.
                 Scan chains 0 to 3 of the JTAG-AP connect to the configuration information in the HPS I/O scan chain
                 banks through the I/O configuration shift register (IOCSR) multiplexer. For more information, refer to the
                 Configuring HPS I/O Scan Chains section of this chapter.
                 Note: The I/O scan chains do not use the JTAG protocol. The scan manager uses the JTAG-AP as a
                       parallel-to-serial converter for the I/O scan chains. The I/O scan chains are connected only to the
                       serial output data (TDI JTAG signal) and serial clock (TCK JTAG signal).
                 The HPS I/O pins are divided into six banks. Each I/O bank is either a vertical (VIO) or horizontal (HIO)
                 I/O, based on its location on the die.

      Table 7-1: Bank Usage of IOCSR Scan Chains
                 The following table shows the mapping of the IOCSR scan chains to the I/O banks.
               IOCSR Scan Chain                Bank Type                  HPS I/O Bank                     Usage

           0                           VIO                         I/O bank 7D and I/O bank EMAC
                                                                   7E

           1                           VIO                         I/O bank 7B and I/O bank SD/MMC, NAND, and
                                                                   7C                       quad SPI

           2                           VIO                         I/O bank 7A                  Trace, SPI, UART, I2C,
                                                                                                and CAN

           3                           HIO                         I/O bank 6                   SDRAM DDR


                 When the FPGA JTAG TAP controller is in CONFIG_IO mode, the controller can override the scan
                 manager JTAG-AP and configure the HPS I/O pins. For more information, refer to the Configuring HPS
                 I/O Scan Chains section of this chapter.
                 Note: CONFIG_IO mode is commonly used to configure the I/O pin properties prior to performing
                       boundary scan testing.
                 Note: The HPS JTAG pins and the following HPS I/O pins do not support boundary scan tests (BST):
                       • DDR SDRAM
                       • OSC1/2
                       • Warm/Cold reset
                       To perform boundary scan testing on HPS I/O pins, use the FPGA JTAG.

                 Related Information
                 • Configuring HPS I/O Scan Chains on page 7-5
                 • Communicating with the JTAG TAP Controller on page 7-6




Altera Corporation                                                                                              Scan Manager

                                                                                                             Send Feedback
<!-- p.7-5 (pdf 466) -->
cv_5v4
2020.02.28                                                               Functional Description of the Scan Manager      7-5

                • Cyclone V Device Handbook Volume 1: Device Interfaces and Integration
                  For more information about boundary scan tests, refer to the "JTAG Boundary-Scan Testing in Cyclone
                  V Devices" chapter.


      Functional Description of the Scan Manager
                The scan manager serves the following purposes:
                • Configuring HPS I/O scan chains
                • Communicating with the JTAG TAP controller

      Configuring HPS I/O Scan Chains
                The HPS I/O pins are configured through a series of scan chains.
                I/O pin configuration involves such steps as setting the I/O standard and drive strength for each I/O bank.
                After a cold reset, all the I/O scan chains in the HPS must be configured prior to being used to communi‐
                cate with external devices.
                Software uses the scan manager to write configuration data to the scan chains. Separate I/O configuration
                data files for FPGA and HPS are generated by the Quartus® Prime software when the configuration image
                for the FPGA portion of the system-on-a-chip (SoC) device is assembled. The HPS configuration data is
                written to the scan manager by software.
                Before configuring a specific I/O bank, the corresponding scan chain must be enabled by writing to the
                bits in the en register. The scan manager must not be active during this process. Software reads the active
                bit of the stat register to determine the scan manager state.
                Alternatively, when the FPGA JTAG TAP controller receives the CONFIG_IO JTAG instruction, the control
                block enters CONFIG_IO mode. When the control block is in CONFIG_IO mode, the controller can override
                the scan manager JTAG-AP and configure the HPS I/O pins. The CONFIG_IO instruction configures all
                configurable I/O pins in the SoC device including the FPGA I/O pins and the HPS I/O pins. The FPGA
                and HPS portions of the device must both be powered on to execute the CONFIG_IO instruction. External
                logic connected to the FPGA JTAG pins sends the CONFIG_IO instruction, which provides I/O configura‐
                tion data for all FPGA and HPS I/O pins. While CONFIG_IO mode is active, the HPS is held in cold reset to
                prevent software from potentially interfering with the I/O configuration.

                Related Information
                • stat on page 7-9
                  Information about configuring the scan manager's stat register
                • en on page 7-11
                  Information about configuring the scan manager's en register
                • Scan Manager Address Map and Register Definitions on page 7-8
                • Cyclone V Device Handbook Volume 1: Device Interfaces and Integration
                  For more information about boundary scan tests, refer to the "JTAG Boundary-Scan Testing in Cyclone
                  V Devices" chapter.
                • System Manager on page 6-1
                  The HPS I/O pins need to be frozen before configuring them. For more information, refer to the System
                  Manager chapter.


 Scan Manager                                                                                                  Altera Corporation

         Send Feedback
<!-- p.7-6 (pdf 467) -->
                                                                                                                      cv_5v4
     7-6       Communicating with the JTAG TAP Controller                                                          2020.02.28

      Communicating with the JTAG TAP Controller
               After the system manager undergoes a cold reset, access to the JTAG TAP controller in the FPGA control
               block is through the dedicated FPGA JTAG I/O pins. If necessary, you can configure your system to use
               the scan manager to provide the HPS processor access to the JTAG TAP controller, instead. This feature
               allows the processor to send JTAG instructions to the FPGA portion of the device.
               To connect scan chain 7 between the scan manager and the FPGA JTAG TAP controller, the following
               features must be enabled:
               • The scan chain for the FPGA JTAG TAP controller—To enable scan chain 7, set the fpgajtag field of
                 the en register in the scan manager. For more information, refer to "Scan Manager Address Map and
                 Register Definitions".
               • The FPGA JTAG logic source select—This source select determines whether the scan manager or the
                 dedicated FPGA JTAG pins are connected to the FPGA JTAG TAP controller in the FPGA portion of
                 the device. On system manager cold reset, the dedicated FPGA JTAG pins are selected. The source
                 select is configured through the fpgajtagen bit of the ctrl register in the scanmgrgrp group of the
                 system manager. The FPGA JTAG pins and scan manager connection to the TAP controller must both
                 be inactive when switching between them. The mechanism to ensure both are inactive is user-defined.
               Note: Before connecting or disconnecting the scan chain between the scan manager and the FPGA JTAG
                     TAP controller, ensure that both the FPGA JTAG TCK and scan manager TCK signals are de-asserted.
                     Altera recommends resetting the FPGA JTAG TAP controller using the scan manager's nTRST
                     signal after the scan manager is connected to the controller.

               Related Information
               • en on page 7-11
                 Information about configuring the scan manager's en register
               • Scan Manager Address Map and Register Definitions on page 7-8
               • System Manager on page 6-1
                 For information about the system manager, including details about configuring the ctrl register, refer
                 to the System Manager chapter.

      JTAG-AP FIFO Buffer Access and Byte Command Protocol
               The JTAG-AP contains FIFO buffers for byte commands and responses. The buffers are accessed through
               the fifosinglebyte, fifodoublebyte, fifotriplebyte, and fifoquadbyte registers. The JTAG-AP
               stalls processor access to the registers when the buffer does not contain enough data for read access, or
               when the buffer does not contain enough free space to accept data for write access.
               Note: Software should read the rfifocnt and wfifocnt fields of the stat register to determine the buffer
                     status before performing the access to avoid being stalled by the JTAG-AP.
               JTAG-AP scan chains 0, 1, 2 and 3 are write-only ports connected to the HPS IOCSRs and JTAG-AP scan
               chain 7 is a read-write port connected to the FPGA JTAG TAP controller. The processor can send data to
               scan chains 0-3, and send and receive data from scan chain 7 by accessing the command and response
               FIFO buffers in the JTAG-AP.
               Note: Attempting to access data at invalid or non-aligned offsets can produce unpredictable results that
                     require a reset to recover.




Altera Corporation                                                                                           Scan Manager

                                                                                                          Send Feedback
<!-- p.7-7 (pdf 468) -->
cv_5v4
2020.02.28                                                                                              Clocks        7-7

                 The JTAG commands and TDI data must be sent to the JTAG-AP using an encoded byte protocol.
                 Similarly, the TDO data received from JTAG-AP is encoded. All commands are 8 bits wide in the byte
                 command protocol.

      Table 7-2: JTAG-AP Byte Command Protocol
                                               Bits of the Command Byte
                                                                                                               Opcode
                 7            6            5           4          3           2        1          0
             0            Opcode                                                                         TMS
                          Payload
             1            0            0           Opcode                                                TDI_TDO
                                                   Payload
             1            0            1           X          X           X       X           X          Reserved
             1            1            0           X          X           X       X           X          Reserved
             1            1            1           X          X           X       X           X          Reserved


                 Related Information
                 • fifosinglebyte on page 7-13
                   Information about configuring the scan manager's fifosinglebyte register
                 • fifodoublebyte on page 7-13
                   Information about configuring the scan manager's fifodoublebyte register
                 • fifotriplebyte on page 7-14
                   Information about configuring the scan manager's fifotriplebyte register
                 • fifoquadbyte on page 7-15
                   Information about configuring the scan manager's fifoquadbyte register
                 • stat on page 7-9
                   Information about configuring the scan manager's stat register
                 • Scan Manager Address Map and Register Definitions on page 7-8

      Clocks
                 The scan manager is connected to the spi_m_clk clock generated by the clock manager.
                 The scan manager generates two clocks. One clock routes to the control block of the FPGA portion of the
                 SoC device with a frequency of spi_m_clk / 6 and runs at a maximum of 33 MHz. The other clock routes
                 to the HPS I/O scan chains with a frequency of sp i_m_clk / 2 and runs at a maximum frequency of
                 100 MHz.
                 Note: The spi_m_clk can potentially run faster than the scan manager supports so that SPI masters can
                       support 60 Mbps rates. When the SPI master is running faster than what is supported by the scan
                       manager, the scan manager cannot be used and must be held in reset.
                 Related Information
                 Clock Manager on page 3-1
                 For more information, including minimum and maximum clock frequencies, refer to the Clock Manager
                 chapter.


 Scan Manager                                                                                             Altera Corporation

         Send Feedback
<!-- p.7-8 (pdf 469) -->
                                                                                                                            cv_5v4
     7-8        Resets                                                                                                   2020.02.28

      Resets
                The reset manager provides the scan_manager_rst_n reset signal to the scan manager for both cold and
                warm resets.
                Because glitches can happen on the output clocks during a warm reset, the scan manager temporarily
                stops generation of the JTAG-AP and I/O configuration clocks. This action ensures that a warm reset does
                not cause output clock glitches.
                Before asserting warm reset, the reset manager sends a request to the scan manager. The scan manager
                stops the output clock generation and acknowledges the reset manager. The reset manager then issues the
                warm reset. To enable this warm reset handshake, configure the scanmgrhsen bit of the reset manager
                ctrl register.

                Related Information
                • Reset Manager on page 4-1
                  For more information about reset handshaking, refer to the Reset Manager chapter.
                • System Manager on page 6-1
                  For information about the system manager, including details about configuring the ctrl register, refer
                  to the System Manager chapter.


      Scan Manager Address Map and Register Definitions
                This section lists the scan manager register address map and describes the registers.
                Related Information
                • Introduction to the Hard Processor System on page 2-1
                  The base addresses of all modules are also listed in the Introduction to the Hard Processor chapter.
                • Cyclone V Address Map and Register Definitions
                  Web-based address map and register definitions

      JTAG-AP Register Name Cross Reference Table
                To clarify how Altera uses the JTAG-AP, the Arm registers are renamed in the SoC device. The following
                table cross references the Arm and Altera register names.

      Table 7-3: JTAG-AP Register Names

                          Altera Register Name                                       Arm Register Name

           stat                                                    CSW (control/status word)

           en                                                      PSEL

           fifosinglebyte                                          BWFIFO1 for writes, BRFIFO1 for reads

           fifodoublebyte                                          BWFIFO2 for writes, BRFIFO2 for reads

           fifotriplebyte                                          BWFIFO3 for writes, BRFIFO3 for reads

           fifoquadbyte                                            BWFIFO4 for writes, BRFIFO4 for reads




Altera Corporation                                                                                              Scan Manager

                                                                                                             Send Feedback
<!-- p.7-9 (pdf 470) -->
cv_5v4
2020.02.28                                                            Scan Manager Module Registers Address Map      7-9

      Scan Manager Module Registers Address Map
                Registers in the Scan Manager module. These registers are implemented by an Arm JTAG-AP module
                from the Arm DAP. Some register and field names have been changed to match the usage in the Scan
                Manager. If modified, the corresponding names from the Arm documentation are provided. Only registers
                and fields that are relevant to the JTAG-AP use in the Scan Manager are listed.
                Base Address: 0xFFF02000

             Scan Manager Module Registers

                   Register               Offset     Width Acces      Reset Value                Description
                                                             s
             stat on page 7-9               0x0       32         RW       0x0       Control/Status Word Register
             en on page 7-11                0x4       32         RW       0x0       Scan-Chain Enable Register
             fifosinglebyte on             0x10       32         RW       0x0       FIFO Single Byte Register
             page 7-13

             fifodoublebyte on             0x14       32         RW       0x0       FIFO Double Byte Register
             page 7-13

             fifotriplebyte on             0x18       32         RW       0x0       FIFO Triple Byte Register
             page 7-14

             fifoquadbyte on page          0x1C       32         RW       0x0       FIFO Quad Byte Register
             7-15


      stat
                Consist of control bit and status information.


                       Module Instance                     Base Address                      Register Address
             scanmgr                                0xFFF02000                  0xFFF02000


                Offset: 0x0
                Access: RW
                Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                           software or hardware. Any area of the memory map that is not explicitly defined as a register
                           space or accessible memory is considered reserved.




 Scan Manager                                                                                              Altera Corporation

         Send Feedback
<!-- p.7-10 (pdf 471) -->
                                                                                                                                          cv_5v4
    7-10         stat                                                                                                                  2020.02.28

                                                                      Bit Fields

           31           30      29      28    27      26        25    24      23     22      21   20       19     18         17         16

        active               wfifocnt        Reser         rfifocnt                                    Reserved
                                              ved
        RO 0x0               RO 0x0                         RO 0x0

           15           14      13      12    11      10        9     8        7      6      5    4        3      2          1           0

                                                     Reserved                                            ignor Reser      trst       Reserved
                                                                                                           e    ved
                                                                                                                           RW
                                                                                                           RO             0x0
                                                                                                          0x0



           stat Fields

           Bit                       Name                                      Description                             Access         Reset
           31        active                           Indicates if the Scan-Chain Engine is processing                  RO             0x0
                                                      commands from the Command FIFO or not. The
                                                      Scan-Chain Engine is only guaranteed to be inactive
                                                      if both the ACTIVE and WFIFOCNT fields are zero.
                                                      The name of this field in Arm documentation is
                                                      SERACTV.

                                                      Value                        Description
                                                      0x0       The Scan-Chain Engine may or may not be
                                                                processing commands from the Command
                                                                FIFO. The Scan-Chain Engine is only
                                                                guaranteed to be inactive if both this
                                                                ACTIVE field and the WFIFOCNT fields are
                                                                both zero.
                                                      0x1       The Scan-Chain Engine is processing
                                                                commands from the Command FIFO.

        30:28        wfifocnt                         Command FIFO outstanding byte count. Returns the                  RO             0x0
                                                      number of command bytes held in the Command
                                                      FIFO that have yet to be processed by the Scan-Chain
                                                      Engine.

        26:24        rfifocnt                         Response FIFO outstanding byte count. Returns the                 RO             0x0
                                                      number of bytes of response data available in the
                                                      Response FIFO.

           3         ignore                           Ignore this field. Its value is undefined (may be 0 or 1)         RO             0x0
                                                      . The name of this field in Arm documentation is
                                                      PORTCONNECTED.




Altera Corporation                                                                                                                Scan Manager

                                                                                                                          Send Feedback
<!-- p.7-11 (pdf 472) -->
cv_5v4
2020.02.28                                                                                                                    en     7-11

             Bit                      Name                                     Description                              Access     Reset
             1        trst                             Specifies the value of the nTRST signal driven to the             RW          0x0
                                                       FPGA JTAG only. The FPGA JTAG scan-chain must
                                                       be enabled via the EN register to drive the value
                                                       specified in this field. The nTRST signal is driven with
                                                       the inverted value of this field.The nTRST signal is
                                                       active low so, when this bit is set to 1, FPGA JTAG is
                                                       reset. The name of this field in Arm documentation is
                                                       TRST_OUT.

                                                       Value                        Description
                                                       0x0     Don't reset FPGA JTAG.
                                                       0x1     Reset FPGA JTAG. Must have the FPGA
                                                               JTAG scan-chain enabled in the EN register
                                                               to take effect.



      en
                   This register is used to enable one of the 5 scan-chains (0-3 and 7). Only one scan-chain must be enabled
                   at a time. A scan-chain is enabled by writing its corresponding enable field. Software must use the System
                   Manager to put the corresponding I/O scan-chain into the frozen state before attempting to send I/O
                   configuration data to the I/O scan-chain. Software must only write to this register when the Scan-Chain
                   Engine is inactive.Writing this field at any other time has unpredictable results. This means that before
                   writing to this field, software must read the STAT register and check that the ACTIVE and WFIFOCNT
                   fields are both zero. The name of this register in Arm documentation is PSEL.


                        Module Instance                             Base Address                           Register Address
             scanmgr                                         0xFFF02000                      0xFFF02004


                   Offset: 0x4
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                      Bit Fields

             31        30        29      28       27   26      25     24      23      22      21      20    19     18         17      16

                                                                      Reserved

             15        14        13      12       11   10      9      8        7       6      5       4      3     2          1       0

                                       Reserved                             fpgaj          Reserved        iosca iosca iosca       ioscanch
                                                                             tag                           nchai nchai nchai         ain0
                                                                                                             n3    n2    n1
                                                                              RW                                                    RW 0x0
                                                                             0x0                             RW    RW       RW
                                                                                                            0x0   0x0      0x0




 Scan Manager                                                                                                             Altera Corporation

         Send Feedback
<!-- p.7-12 (pdf 473) -->
                                                                                                             cv_5v4
    7-12         en                                                                                       2020.02.28

           en Fields

           Bit                   Name                        Description                       Access    Reset
           7          fpgajtag          Used to enable or disable FPGA JTAG scan-               RW        0x0
                                        chain.Software must use the System Manager to
                                        enable the Scan Manager to drive the FPGA JTAG
                                        before attempting to communicate with the FPGA
                                        JTAG via the Scan Manager. The name of this field in
                                        Arm documentation is PSEL7.

                                            Value                  Description
                                        0x0           Disable scan-chain
                                        0x1           Enable scan-chain

           3          ioscanchain3      Used to enable or disable I/O Scan-Chain 3 The name     RW        0x0
                                        of this field in Arm documentation is PSEL3.

                                            Value                  Description
                                        0x0           Disable scan-chain
                                        0x1           Enable scan-chain

           2          ioscanchain2      Used to enable or disable I/O Scan-Chain 2 The name     RW        0x0
                                        of this field in Arm documentation is PSEL2.

                                            Value                  Description
                                        0x0           Disable scan-chain
                                        0x1           Enable scan-chain

           1          ioscanchain1      Used to enable or disable I/O Scan-Chain 1 The name     RW        0x0
                                        of this field in Arm documentation is PSEL1.

                                            Value                  Description
                                        0x0           Disable scan-chain
                                        0x1           Enable scan-chain

           0          ioscanchain0      Used to enable or disable I/O Scan-Chain 0 The name     RW        0x0
                                        of this field in Arm documentation is PSEL0.

                                            Value                  Description
                                        0x0           Disable scan-chain
                                        0x1           Enable scan-chain




Altera Corporation                                                                                   Scan Manager

                                                                                                  Send Feedback
<!-- p.7-13 (pdf 474) -->
cv_5v4
2020.02.28                                                                                                     fifosinglebyte      7-13

      fifosinglebyte
                   Writes to the FIFO Single Byte Register write a single byte value to the command FIFO. If the command
                   FIFO is full, the APB write operation is stalled until the command FIFO is not full. Reads from the Single
                   Byte FIFO Register read a single byte value from the command FIFO. If the command FIFO is empty, the
                   APB read operation is stalled until the command FIFO is not empty. See the Arm documentation for a
                   description of the read and write values. The name of this register in Arm documentation is BWFIFO1 for
                   writes and BRFIFO1 for reads.


                        Module Instance                           Base Address                          Register Address
             scanmgr                                       0xFFF02000                      0xFFF02010


                   Offset: 0x10
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                    Bit Fields

             31        30       29      28       27   26     25     24      23     22      21    20      19       18         17     16

                                                                    Reserved

             15        14       13      12       11   10     9      8        7     6        5    4        3        2         1      0

                                      Reserved                                                        value
                                                                                                      RW 0x0



             fifosinglebyte Fields

             Bit                     Name                                    Description                               Access     Reset
             7:0     value                            Transfers single byte value to/from command FIFO                  RW         0x0



      fifodoublebyte
                   Writes to the FIFO Double Byte Register write a double byte value to the command FIFO. If the command
                   FIFO is full, the APB write operation is stalled until the command FIFO is not full. Reads from the Double
                   Byte FIFO Register read a double byte value from the command FIFO. If the command FIFO is empty, the
                   APB read operation is stalled until the command FIFO is not empty. See the Arm documentation for a
                   description of the read and write values. The name of this register in Arm documentation is BWFIFO2 for
                   writes and BRFIFO2 for reads.


                        Module Instance                           Base Address                          Register Address
             scanmgr                                       0xFFF02000                      0xFFF02014




 Scan Manager                                                                                                            Altera Corporation

         Send Feedback
<!-- p.7-14 (pdf 475) -->
                                                                                                                                      cv_5v4
    7-14          fifotriplebyte                                                                                                   2020.02.28

                  Offset: 0x14
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                               Bit Fields

            31         30      29      28   27   26     25     24      23        22      21    20      19     18         17         16

                                                               Reserved

            15         14      13      12   11   10     9      8           7     6        5    4        3     2          1           0

                                                                   value
                                                                RW 0x0



            fifodoublebyte Fields

            Bit                     Name                                   Description                             Access         Reset
           15:0      value                       Transfers double byte value to/from command FIFO                   RW             0x0



      fifotriplebyte
                  Writes to the FIFO Triple Byte Register write a triple byte value to the command FIFO. If the command
                  FIFO is full, the APB write operation is stalled until the command FIFO is not full. Reads from the Triple
                  Byte FIFO Register read a triple byte value from the command FIFO. If the command FIFO is empty, the
                  APB read operation is stalled until the command FIFO is not empty. See the Arm documentation for a
                  description of the read and write values. The name of this register in Arm documentation is BWFIFO3 for
                  writes and BRFIFO3 for reads.


                       Module Instance                       Base Address                             Register Address
            scanmgr                                   0xFFF02000                         0xFFF02018


                  Offset: 0x18
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.




Altera Corporation                                                                                                            Scan Manager

                                                                                                                      Send Feedback
<!-- p.7-15 (pdf 476) -->
cv_5v4
2020.02.28                                                                                                        fifoquadbyte       7-15

                                                                    Bit Fields

             31        30       29      28       27   26     25     24      23        22      21    20      19      18         17     16

                                      Reserved                                                           value
                                                                                                         RW 0x0

             15        14       13      12       11   10     9      8           7     6        5    4        3       2         1      0

                                                                        value
                                                                     RW 0x0



             fifotriplebyte Fields

             Bit                     Name                                       Description                              Access     Reset
         23:0        value                            Transfers triple byte value to/from command FIFO                    RW         0x0



      fifoquadbyte
                   Writes to the FIFO Quad Byte Register write a quad byte value to the command FIFO. If the command
                   FIFO is full, the APB write operation is stalled until the command FIFO is not full. Reads from the Quad
                   Byte FIFO Register read a quad byte value from the command FIFO. If the command FIFO is empty, the
                   APB read operation is stalled until the command FIFO is not empty. See the Arm documentation for a
                   description of the read and write values. The name of this register in Arm documentation is BWFIFO4 for
                   writes and BRFIFO4 for reads.


                        Module Instance                           Base Address                             Register Address
             scanmgr                                       0xFFF02000                         0xFFF0201C


                   Offset: 0x1C
                   Access: RW

                                                                    Bit Fields

             31        30       29      28       27   26     25     24      23        22      21    20      19      18         17     16

                                                                        value
                                                                     RW 0x0

             15        14       13      12       11   10     9      8           7     6        5    4        3       2         1      0

                                                                        value
                                                                     RW 0x0




 Scan Manager                                                                                                              Altera Corporation

         Send Feedback
<!-- p.7-16 (pdf 477) -->
                                                                                                                         cv_5v4
    7-16          Scan Manager Revision History                                                                       2020.02.28

            fifoquadbyte Fields

            Bit                Name                                  Description                       Access     Reset
           31:0      value                        Transfers quad byte value to/from command FIFO         RW           0x0




      Scan Manager Revision History

      Table 7-4: Scan Manager Revision History

           Document                                                   Changes
            Version

        2016.05.03        Added a list of the HPS I/O pins that do not support boundary scan tests in the Arm JTAG-
                          AP Scan Chains section.
        2015.11.02        Maintenance release
        2015.05.04        Maintenance release
        2014.12.15        Maintenance release
        2014.06.30        Add address map and register definitions

        2014.02.28        Update to "Scan Manager Block Diagram and System Integration" section

        2013.12.30        Minor formatting issues

              1.2         Added JTAG-AP descriptions.

              1.1         Added block diagram and system integration, functional description, and address map and
                          register definitions sections.

              1.0         Initial release.




Altera Corporation                                                                                            Scan Manager

                                                                                                          Send Feedback
