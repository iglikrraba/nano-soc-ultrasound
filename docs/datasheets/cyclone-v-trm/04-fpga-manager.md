<!-- source: cv_5v4.pdf | pdf pages 169-218 | printed pages 5-1 to 5-50 | revision 5v4 (2020.02.28, Quartus Prime 20.1) -->
<!-- cite as: chapter file + printed page, never the PDF page -->

# 5. FPGA Manager

<!-- no printed page (pdf 169) -->
        2020.02.28
                                                                                                                           FPGA Manager
                                                                                                                                                                             5
       cv_5v4                       Subscribe                 Send Feedback


                The FPGA manager in the hard processor system (HPS) manages and monitors the FPGA portion of the
                system on a chip (SoC) device. The FPGA manager can configure the FPGA fabric from the HPS, monitor
                the state of the FPGA, and drive or sample signals to or from the FPGA fabric.


    Features of the FPGA Manager
                The FPGA manager provides the following functionality and features:
                • Full configuration and partial reconfiguration of the FPGA portion of the SoC device
                • Drives 32 general-purpose output signals to the FPGA fabric
                • Receives 32 general-purpose input signals from the FPGA fabric
                • Receives two boot handshaking input signals from the FPGA fabric (used when the HPS boots from
                  the FPGA)
                • Monitors the FPGA configuration and power status
                • Generates interrupts based on the FPGA status changes
                • Can reset the FPGA




     Intel Corporation. All rights reserved. Intel, the Intel logo, Altera, Arria, Cyclone, Enpirion, MAX, Nios, Quartus and Stratix words and logos are trademarks of
     Intel Corporation or its subsidiaries in the U.S. and/or other countries. Intel warrants performance of its FPGA and semiconductor products to current                 ISO
     specifications in accordance with Intel's standard warranty, but reserves the right to make changes to any products and services at any time without notice.        9001:2015
     Intel assumes no responsibility or liability arising out of the application or use of any information, product, or service described herein except as expressly     Registered
     agreed to in writing by Intel. Intel customers are advised to obtain the latest version of device specifications before relying on any published information
     and before placing orders for products or services.
     *Other names and brands may be claimed as the property of others.

www.altera.com
101 Innovation Drive, San Jose, CA 95134
<!-- p.5-2 (pdf 170) -->
                                                                                                                               cv_5v4
     5-2       FPGA Manager Block Diagram and System Integration                                                            2020.02.28



      FPGA Manager Block Diagram and System Integration
      Figure 5-1: FPGA Manager Block Diagram


                                                                  FPGA Manager                   FPGA Portion
                    L3                            Configuration                                  Control Block
                                                                             Data        DCLK
               Interconnect                           Slave                  Block       DATA[31:0]
                                                    Interface
                     MPU                                                                 nCONFIG
                                IRQ                                                      nSTATUS
                                                                                         CONF_DONE
                                                                                         INIT_DONE
                                                                                         CONFIG_IO Mode
                                                                                         MSEL
                                                                            Control      nCE
                                                                             Block       nCONFIG
                                                                                         nSTATUS
                                                                                         CONF_DONE
                       L4 Master Peripheral Bus




                                                                                         PR_REQUEST
                                                                                         nCONFIG
                                                                                         nSTATUS
                                                   Register                              CONF_DONE
                                                                                         INIT_DONE
                                                     Slave                  Monitor      CRC_ERROR
                                                   Interface                 Block
                                                                                         CVP_CONF_DONE
                                                                                         PR_READY
                                                                                         PR_ERROR
                                                                                         PR_DONE
                                                                                                      FPGA Fabric
                                                                                         h2f_gp[31:0]
                                                                             Fabric      f2h_gp[31:0]
                                                                              I/O
                                                                             Block       f2h_boot_from_fpga_on_failure
                                                                                         f2h_boot_from_fpga_ready




               The register slave interface connects to the level 4 (L4) master peripheral bus for control and status register
               (CSR) access. The configuration slave interface connects to the level 3 (L3) interconnect for the microproc‐
               essor unit (MPU) subsystem or other masters to write the FPGA configuration image to the FPGA control
               block (CB) when configuring the FPGA portion of the SoC device.
               The general-purpose I/O and boot handshake input interfaces connect to the FPGA fabric. The FPGA
               manager also connects to the FPGA CB signals to monitor and control the FPGA portion of the device.




Altera Corporation                                                                                                    FPGA Manager

                                                                                                                    Send Feedback
<!-- p.5-3 (pdf 171) -->
cv_5v4
2020.02.28                                                          Functional Description of the FPGA Manager       5-3

              The FPGA manager consists of the following blocks:
              • Configuration slave interface—accepts and transfers the configuration image to the data interface.
              • Register slave interface—accesses the CSRs in the FPGA manager.
              • Data—accepts the FPGA configuration image from the configuration slave interface and sends it to the
                FPGA CB.
              • Control—controls the FPGA CB.
              • Monitor—monitors the configuration signals in the FPGA CB and sends interrupts to the MPU
                subsystem.
              • Fabric I/O—reads and writes signals from or to the FPGA fabric.


      Functional Description of the FPGA Manager
      FPGA Manager Building Blocks
              The FPGA manager has the two blocks - fabric I/O and monitor.

              Related Information
              FPGA Manager Address Map and Register Definitions on page 5-9

      Fabric I/O
              The fabric I/O block contains the following registers to allow simple low-latency communication between
              the HPS and the FPGA fabric:
              • General-purpose input register (gpi)
              • General-purpose output register (gpo)
              • Boot handshaking input register (misci)
              These registers are only valid when the FPGA is in user mode. Reading from these registers while the
              FPGA is not in user mode provides undefined data.
              The 32 general-purpose input signals from the FPGA fabric are read by reading the gpi register using the
              register slave interface. The 32 general-purpose output signals to the FPGA fabric are generated from
              writes to the gpo register. For more information about FPGA manager registers, refer to FPGA Manager
              Address Map and Register Definitions on page 5-9.
              The boot handshake input signals from the FPGA fabric are read by reading the misci register. The
              f2h_boot_from_fpga_ready signal indicates that the FPGA fabric is ready to send preloader information
              to the boot ROM. The f2h_boot_from_fpga_on_failure signal serves as a fallback in the event that the
              boot ROM code fails to boot from the primary boot flash device. In this case, the boot ROM code checks
              these two handshaking signals to determine if it should use the boot code hosted in the FPGA memory as
              the next stage in the boot process.
              There is no interrupt support for this block.

              Related Information
              FPGA Manager Address Map and Register Definitions on page 5-9




 FPGA Manager                                                                                             Altera Corporation

         Send Feedback
<!-- p.5-4 (pdf 172) -->
                                                                                                                      cv_5v4
     5-4       Monitor                                                                                             2020.02.28

      Monitor
               The monitor block is an instance of the SynopsysGPIO IP (DW_apb_gpio), which is a separate instance of
               the IP that comprises the three HPS GPIO interfaces. The monitor block connects to the configuration
               signals in the FPGA. This block monitors key signals related to FPGA configuration such as INIT_DONE,
               CRC_ERROR, and PR_DONE. Software configures the monitor block through the register slave interface, and
               can either poll FPGA signals or be interrupted. The mon address map within the FPGA manager register
               address map contains the monitor registers. For more information about FPGA manager registers, refer to
               FPGA Manager Address Map and Register Definitions on page 5-9
               You can program the FPGA manager to treat any of the monitor signals as interrupt sources. Independent
               of the interrupt source type, the monitor block always drives an active-high level interrupt to the MPU.
               Each interrupt source can be of the following types:
               •     Active-high level
               •     Active-low level
               •     Rising edge
               •     Falling edge

      FPGA Configuration
               You can configure the FPGA using an external device or through the HPS. This section highlights
               configuring the FPGA through the HPS.
               The FPGA CB uses the FPGA mode select (MSEL) pins to determine which configuration scheme to use.
               The MSEL pins must be tied to the appropriate values for the configuration scheme. The table below lists
               supported MSEL values when the FPGA is configured by the HPS.




Altera Corporation                                                                                          FPGA Manager

                                                                                                          Send Feedback
<!-- p.5-5 (pdf 173) -->
cv_5v4
2020.02.28                                                                                      FPGA Configuration       5-5

      Table 5-1: Configuration Schemes for FPGA Configuration by the HPS

             Configuration      Compres‐       Design         POR        MSEL[4..0] (11)   cfgwdth   cdratio      Supports
               Scheme             sion         Security      Delay(10)                                             Partial
                                 Feature       Feature                                                         Reconfiguration

                                                            Fast         00000             0         1         Yes
                                             AES
                               Disabled
                                             Disabled
                                                            Standard     00100             0         1         Yes

                                                            Fast         00001             0         2         Yes
                                             AES
               FPP ×16         Disabled
                                             Enabled
                                                            Standard     00101             0         2         Yes

                                                            Fast         00010             0         4         Yes
                               Enabled       Optional
                                                            Standard     00110             0         4         Yes

                                                            Fast         01000             1         1         No
                                             AES
                               Disabled
                                             Disabled
                                                            Standard     01100             1         1         No

                                                            Fast         01001             1         4         No
                                             AES
               FPP ×32(13)     Disabled
                                             Enabled
                                                            Standard     01101             1         4         No

                                                            Fast         01010             1         8         No
                               Enabled       Optional(12)
                                                            Standard     01110             1         8         No


                   HPS software sets the clock-to-data ratio field (cdratio) and configuration data width bit (cfgwdth) in
                   the control register (ctrl) to match the MSEL pins. The cdratio field and cfgwdth bit must be set before
                   the start of configuration.
                   The FPGA manager connects to the configuration logic in the FPGA portion of the device using a mode
                   similar to how external logic (for example, MAX II or an intelligent host) configures the FPGA in fast




        (10)
             For information about POR delay, refer to the Configuration, Design Security, and Remote System Upgrades
             in Cyclone V Devices.
        (11)
             Other MSEL values are allowed when the FPGA is configured from a non-HPS source. For information, refer
             to the Configuration, Design Security, and Remote System Upgrades in Cyclone V Devices.
        (12)
             You can select to enable or disable this feature.
        (13)
             When the FPGA is configured through the HPS, then FPPx32 is supported. Otherwise, if the FPGA is
             configured from a non-HPS (external) source, then FPPx32 is not supported. For more information refer to
             the Configuration, Design Security, and Remote System Upgrades in Cyclone V Devices.

 FPGA Manager                                                                                                  Altera Corporation

          Send Feedback
<!-- p.5-6 (pdf 174) -->
                                                                                                                    cv_5v4
     5-6       Power Up Phase                                                                                    2020.02.28

               passive parallel (FPP) mode. FPGA configuration through the HPS supports all the capabilities of FPP
               mode, including the following items:
               •     FPGA configuration
               •     Partial FPGA reconfiguration
               •     FPGA I/O configuration, followed by PCI Express® (PCIe®) configuration of the remainder of FPGA
               •     External single event upset (SEU) scrubbing
               •     Decompression
               •     Advanced Encryption Standard (AES) encryption
               •     FPGA DCLK clock used for initialization phase clock
               Configuring the FPGA portion of the SoC device comprises the following phases:
               1. Power up phase
               2. Reset phase
               3. Configuration phase
               4. Initialization phase
               5. User mode
               The FPGA Manager can be configured to accept configuration data directly from the MPU or the DMA
               engine. Either the processor or the DMA engine moves data from memory to the FPGA Manager data
               image register space img_data_w. The L4 interconnect allocates a 4 KB region for image data. It is not
               necessary to increment the address when writing the image data because all accesses within the 4 KB
               image data region will be transferred to the configuration logic.

               Related Information
               • Configuration, Design Security, and Remote System Upgrades in Cyclone V Devices
                 For more information about configuring the FPGA through the HPS, refer to the "Configuration,
                 Design Security, and Remote System Upgrade in Cyclone V Devices" appendix in the Cyclone V Device
                 Handbook Volume 1: Device Interfaces and Integration.
               • Booting and Configuration on page 31-1

      Power Up Phase
               In this phase, the VCC is ramping up and has yet to reach normal levels. This phase completes when the
               on-chip voltage detector determines that the VCC has reached normal levels.

      Reset Phase
               The FPGA manager resets the FPGA portion of the SoC device when the FPGA configuration signal
               (nCONFIG) is driven low. The HPS configures the FPGA by writing a 1 to the nconfigpull bit of the ctrl
               register. This action causes the FPGA portion of the device to reset and perform the following actions:
               1. Clear the FPGA configuration RAM bits
               2. Tri-state all FPGA user I/O pins
               3. Pull the nSTATUS and CONF_DONE pins low
               4. Use the FPGA CB to read the values of the MSEL pins to determine the configuration scheme
               The nconfigpull bit of the ctrl register needs to be set to 0 when the FPGA has successfully entered the
               reset phase. Setting the bit releases the FPGA from the reset phase and transitions to the configuration
               phase.


Altera Corporation                                                                                         FPGA Manager

                                                                                                         Send Feedback
<!-- p.5-7 (pdf 175) -->
cv_5v4
2020.02.28                                                                                   Configuration Phase        5-7

              Note: You must set the cdratio and cfgwdth bits of the ctrl register appropriately before the FPGA
                    enters the reset phase.

      Configuration Phase
              To configure the FPGA using the HPS, software sets the axicfgen bit of the ctrl register to 1. Software
              then sends configuration data to the FPGA by writing data to the write data register (data) in the FPGA
              manager module configuration data address map. Software polls the CONF_DONE pin by reading the
              gpio_instatus register to determine if the FPGA configuration is successful. When configuration is
              successful, software sets the axicfgen bit of the ctrl register to 0. The FPGA user I/O pins are still tri-
              stated in this phase.
              After successfully completing the configuration phase, the FPGA transitions to the initialization phase. To
              delay configuring the FPGA, set the confdonepull bit of the ctrl register to 1.

              Related Information
              Booting and Configuration on page 31-1

      Initialization Phase
              In this phase, the FPGA prepares to enter user mode. The internal oscillator in the FPGA portion of the
              device is the default clock source for the initialization phase. Alternatively, the configuration image can
              specify the CLKUSR or the DCLK pins as the clock source. The alternate clock source controls when the
              FPGA enters user mode.
              If DCLK is selected as the clock source, software uses the DCLK count (dclkcnt) register to drive DCLK pulses
              to the FPGA. Writing to the cnt field of the dclkcnt register triggers the FPGA manager to generate the
              specified number of DCLK pulses. When all of the DCLK pulses have been sent, the dcntdone bit of the DCLK
              status (dclkstat) register is set to 1. Software polls the dcntdone bit to know when all of the DCLK pulses
              have been sent.
              Note: Before another write to the dclkcnt register, software needs to write a value of 1 to the dcntdone
                    bit to clear the done state.
              The FPGA user I/O pins are still tri-stated in this phase. When the initialization phase completes, the
              FPGA releases the optional INIT_DONE pin and an external resistor pulls the pin high.

      User Mode
              The FPGA enters the user mode after exiting the initialization phase. The FPGA user I/O pins are no
              longer tri-stated in this phase and the configured soft logic in the FPGA becomes active.
              The FPGA remains in user mode until the nCONFIG pin is driven low. If the nCONFIG pin is driven low, the
              FPGA reenters the reset phase. The internal oscillator is disabled in user mode, but is enabled as soon as
              the nCONFIG pin is driven low.

              Related Information
              • Configuration, Design Security, and Remote System Upgrades in Cyclone V Devices
                For more information about configuring the FPGA through the HPS, refer to the "Configuration,
                Design Security, and Remote System Upgrade in Cyclone V Devices" appendix in the Cyclone V Device
                Handbook Volume 1: Device Interfaces and Integration.
              • Booting and Configuration on page 31-1


 FPGA Manager                                                                                               Altera Corporation

         Send Feedback
<!-- p.5-8 (pdf 176) -->
                                                                                                                        cv_5v4
     5-8       FPGA Status                                                                                           2020.02.28

      FPGA Status
               Configuration signals from the FPGA CB such as INIT_DONE, CRC_ERROR and PR_DONE are monitored by
               the FPGA Manager. Software configures the monitor block through the register slave interface, and can
               either poll FPGA signals or be interrupted. Monitored signals can be read through the imgcfg_stat
               register as well as the intr_masked_status register. Each of the monitored signals can generate an
               interrupt to the MPU global interrupt controller. Each interrupt source can be enabled and the polarity of
               the signals generating the interrupt can also be selected through the intr_mask and intr_polarity
               registers in the FPGA Manager.

      Error Message Extraction
               Cyclic redundancy check (CRC) errors from the FPGA fabric are monitored by the FPGA Manager. Upon
               assertion of a CRC error signal from the FPGA, the FPGA Manager extracts information about the error
               including:
               • Error syndrome
               • Error location
               • Error type
               A CRC error interrupt from the FPGA manager can be enabled through software. Software can then
               extract the CRC error information from the error message register (EMR) data interface. The number of
               valid error information bits in the EMR data registers depends on the specific FPGA device.

      Boot Handshake
               There are two input signals from the FPGA to control HPS boot from the FPGA. Both are synchronized
               within the FPGA Manager. Boot software reads these signals before accessing a boot image in the FPGA.
               The following table describes the functionality of these signals.


                                Signal                                                  Description
           f2h_boot_from_fpga_on_failure                         Indicates whether a fallback preloader image is
                                                                 available in the FPGA on-chip RAM at memory
                                                                 location 0x0. The fallback preloader image is used
                                                                 only if the HPS boot ROM does not find a valid
                                                                 preloader image in the selected flash memory
                                                                 device. It is an active high signal which the bootrom
                                                                 polls when all the preloaders fail to load. This signal
                                                                 is driven low when the FPGA is not configured and
                                                                 it is up to you to drive it high in your user design.

           f2h_boot_from_fpga_ready                              Indicates a preloader image is available in an FPGA
                                                                 on-chip RAM at memory location 0x0 and it is
                                                                 ready to be accessed. It is an active high signal
                                                                 which the bootrom polls to determine when the
                                                                 FPGA is configured and the memory located at
                                                                 offset 0x0 from the F2H bridge is ready to be written
                                                                 to. When the FPGA is not configured the hardware
                                                                 will drive this signal low and it is up to you to drive
                                                                 it high when the memory in the FPGA is ready to
                                                                 accept memory mapped transactions.




Altera Corporation                                                                                             FPGA Manager

                                                                                                            Send Feedback
<!-- p.5-9 (pdf 177) -->
cv_5v4
2020.02.28                                                                                  General Purpose I/O      5-9

      General Purpose I/O
                Thirty-two general purpose inputs and thirty-two general purpose outputs are provided to the FPGA and
                are controlled through registers in the FPGA Manager.
                No interrupts are generated through the input pins. All inputs are synchronized within the FPGA
                Manager. Output signals should be synchronized in the FPGA.

      Clock
                The FPGA manager has two clock input signals which are asynchronous to each other. The clock manager
                generates these two clocks:
                • cfg_clk—the configuration slave interface clock input and also the DCLK output reference for FPGA
                  configuration. Enable this clock in the clock manager only when configuration is active or when the
                  configuration slave interface needs to respond to master requests.
                • l4_mp_clk—the register slave interface clock.

                Related Information
                Clock Manager on page 3-1

      Reset
                The FPGA manager has the fpga_manager_rst_n reset signal. The reset manager drives this signal to the
                FPGA manager on a cold or warm reset. All distributed reset signals in the FPGA manager are asserted
                asynchronously at the same time and deasserted synchronously to their associated clocks.

                Related Information
                Reset Manager on page 4-1


      FPGA Manager Address Map and Register Definitions
                The address map and register definitions for the FPGA Manager consist of the following regions:
                • FPGA Manager Module
                • FPGA Manager Module Configuration Data
                Related Information
                Introduction to the Hard Processor System on page 2-1

      FPGA Manager Module Configuration Data Address Map
                Registers in the FPGA Manager module accessible via its AXI slave
                Base Address: 0xFFB90000

             FPGA Manager Module Configuration Data

                   Register               Offset   Width Acces      Reset Value                 Description
                                                           s
             data on page 5-10             0x0       32      RW         0x0         Write Data Register


 FPGA Manager                                                                                              Altera Corporation

         Send Feedback
<!-- p.5-10 (pdf 178) -->
                                                                                                                                    cv_5v4
    5-10          data                                                                                                           2020.02.28

      data
                  Used to send configuration image to FPGA. The DATA register accepts 4 bytes of the configuration image
                  on each write. The configuration image byte-stream is converted into a 4-byte word with little-endian
                  ordering. If the configuration image is not an integer multiple of 4 bytes, software should pad the
                  configuration image with extra zero bytes to make it an integer multiple of 4 bytes. The FPGA Manager
                  converts the DATA to 16 bits wide when writing CB.DATA for partial reconfiguration. The FPGA
                  Manager waits to transmit the data to the CB until the FPGA is able to receive it. For a full configuration,
                  the FPGA Manager waits until the FPGA exits the Reset Phase and enters the Configuration Phase. For a
                  partial reconfiguration, the FPGA Manager waits until the CB.PR_READY signal indicates that the FPGA
                  is ready.


                         Module Instance                      Base Address                              Register Address
            fpgamgrdata                                0xFFB90000                          0xFFB90000


                  Offset: 0x0
                  Access: RW

                                                                 Bit Fields

            31           30     29      28   27   26     25      24      23        22      21    20      19     18         17     16

                                                                     value
                                                                  RW 0x0

            15           14     13      12   11   10      9      8           7     6        5    4        3     2          1       0

                                                                     value
                                                                  RW 0x0



            data Fields

            Bit                      Name                                    Description                             Access     Reset
           31:0      value                        Accepts configuration image to be sent to CB when                   RW         0x0
                                                  the HPS configures the FPGA. Software normally just
                                                  writes this register. If software reads this register, it
                                                  returns the value 0 and replies with an AXI SLVERR
                                                  error.


      FPGA Manager Module Address Map
                  Registers in the FPGA Manager module accessible via its APB slave
                  Base Address: 0xFF706000




Altera Corporation                                                                                                          FPGA Manager

                                                                                                                        Send Feedback
<!-- p.5-11 (pdf 179) -->
cv_5v4
2020.02.28                                                              FPGA Manager Module Address Map        5-11

             FPGA Manager Module

                   Register            Offset   Width Acces   Reset Value                 Description
                                                        s
             stat on page 5-12          0x0      32    RW        0x45        Status Register
             ctrl on page 5-15          0x4      32    RW       0x200        Control Register
             dclkcnt on page 5-18       0x8      32    RW        0x0         DCLK Count Register
             dclkstat on page 5-        0xC      32    RW        0x0         DCLK Status Register
             19

             gpo on page 5-20           0x10     32    RW        0x0         General-Purpose Output Register
             gpi on page 5-21           0x14     32    RO        0x0         General-Purpose Input Register
             misci on page 5-21         0x18     32    RO        0x0         Miscellaneous Input Register


             Configuration Monitor (MON) Registers

                   Register            Offset   Width Acces   Reset Value                 Description
                                                        s
             gpio_inten on page 5-     0x830     32    RW        0x0         Interrupt Enable Register
             24

             gpio_intmask on page      0x834     32    RW        0x0         Interrupt Mask Register
             5-27

             gpio_inttype_level on     0x838     32    RW        0x0         Interrupt Level Register
             page 5-30

             gpio_int_polarity on      0x83C     32    RW        0x0         Interrupt Polarity Register
             page 5-33

             gpio_intstatus on         0x840     32    RO        0x0         Interrupt Status Register
             page 5-36

             gpio_raw_intstatus on     0x844     32    RO        0x0         Raw Interrupt Status Register
             page 5-39

             gpio_porta_eoi on         0x84C     32    WO        0x0         Clear Interrupt Register
             page 5-41

             gpio_ext_porta on         0x850     32    RO        0x0         External Port A Register
             page 5-44

             gpio_ls_sync on page      0x860     32    RW        0x0         Synchronization Level Register
             5-45

             gpio_ver_id_code on       0x86C     32    RO     0x3230382A     GPIO Version Register
             page 5-46

             gpio_config_reg2 on       0x870     32    RO      0x39CEB       Configuration Register 2
             page 5-47




 FPGA Manager                                                                                        Altera Corporation

         Send Feedback
<!-- p.5-12 (pdf 180) -->
                                                                                                                                                cv_5v4
    5-12         stat                                                                                                                        2020.02.28

                        Register               Offset     Width Acces                 Reset Value                     Description
                                                                  s
             gpio_config_reg1 on               0x874           32        RO           0x1F50F2        Configuration Register 1
             page 5-48


      stat
                 Provides status fields for software for the FPGA Manager. The Mode field tells software what configuration
                 phase the FPGA currently is in. For regular configuration through the PINs or through the HPS, these
                 states map directly to customer configuration documentation. For Configuration Via PCI Express (CVP),
                 the IOCSR configuration is done through the PINS or through HPS. Then the complete configuration is
                 done through the PCI Express Bus. When CVP is being done, InitPhase indicates only IOCSR
                 configuration has completed. CVP_CONF_DONE is available in the CB Monitor for observation by
                 software. The MSEL field provides a read only register for software to read the MSEL value driven from the
                 external pins.


                 Module Instance                        Base Address                                          Register Address
             fpgamgrregs                       0xFF706000                                 0xFF706000


                 Offset: 0x0
                 Access: RW
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.

                                                                         Bit Fields

        31        30        29      28    27      26      25        24         23        22     21       20      19      18         17        16

                                                                         Reserved

        15        14        13      12    11      10      9         8           7        6       5       4        3      2          1          0

                                    Reserved                                                   msel                                  mode
                                                                                              RO 0x8                              RW 0x5



             stat Fields

        Bit                      Name                                           Description                                   Access        Reset
        7:3     msel                             This read-only field allows software to observe the                           RO            0x8
                                                 MSEL inputs from the device pins. The MSEL pins
                                                 define the FPGA configuration mode.

                                                  Value                               Description
                                                  0x0     16-bit Passive Parallel with Fast Power on Reset
                                                          Delay; No AES Encryption; No Data Compres‐
                                                          sion. CDRATIO must be programmed to x1


Altera Corporation                                                                                                                      FPGA Manager

                                                                                                                                 Send Feedback
<!-- p.5-13 (pdf 181) -->
cv_5v4
2020.02.28                                                                                    stat      5-13

         Bit             Name                         Description                          Access     Reset

                                Value                     Description
                                0x1     16-bit Passive Parallel with Fast Power on Reset
                                        Delay; With AES Encryption; No Data
                                        Compression. CDRATIO must be programmed
                                        to x2
                                0x2     16-bit Passive Parallel with Fast Power on Reset
                                        Delay; AES Optional; With Data Compression.
                                        CDRATIO must be programmed to x4
                                0x3     Reserved
                                0x4     16-bit Passive Parallel with Slow Power on
                                        Reset Delay; No AES Encryption; No Data
                                        Compression. CDRATIO must be programmed
                                        to x1
                                0x5     16-bit Passive Parallel with Slow Power on
                                        Reset Delay; With AES Encryption; No Data
                                        Compression. CDRATIO must be programmed
                                        to x2
                                0x6     16-bit Passive Parallel with Slow Power on
                                        Reset Delay; AES Optional; With Data
                                        Compression. CDRATIO must be programmed
                                        to x4
                                0x7     Reserved
                                0x8     32-bit Passive Parallel with Fast Power on Reset
                                        Delay; No AES Encryption; No Data Compres‐
                                        sion. CDRATIO must be programmed to x1
                                0x9     32-bit Passive Parallel with Fast Power on Reset
                                        Delay; With AES Encryption; No Data
                                        Compression. CDRATIO must be programmed
                                        to x4
                                0xa     32-bit Passive Parallel with Fast Power on Reset
                                        Delay; AES Optional; With Data Compression.
                                        CDRATIO must be programmed to x8
                                0xb     Reserved
                                0xc     32-bit Passive Parallel with Slow Power on
                                        Reset Delay; No AES Encryption; No Data
                                        Compression. CDRATIO must be programmed
                                        to x1
                                0xd     32-bit Passive Parallel with Slow Power on
                                        Reset Delay; With AES Encryption; No Data
                                        Compression. CDRATIO must be programmed
                                        to x4
                                0xe     32-bit Passive Parallel with Slow Power on
                                        Reset Delay; AES Optional; With Data


 FPGA Manager                                                                                 Altera Corporation

         Send Feedback
<!-- p.5-14 (pdf 182) -->
                                                                                                       cv_5v4
    5-14       stat                                                                                 2020.02.28

        Bit           Name                          Description                          Access    Reset

                             Value                     Description
                                     Compression. CDRATIO must be programmed
                                     to x8
                             0xf     Reserved
                             0x10 Reserved
                             0x11 Reserved
                             0x12 Reserved
                             0x13 Reserved
                             0x14 Reserved
                             0x15 Reserved
                             0x16 Reserved
                             0x17 Reserved
                             0x18 Reserved
                             0x19 Reserved
                             0x1a Reserved
                             0x1b Reserved
                             0x1c Reserved
                             0x1d Reserved
                             0x1e Reserved
                             0x1f    Reserved

        2:0    mode          Reports FPGA state                                           RW        0x5

                             Value                     Description
                             0x0     FPGA Powered Off
                             0x1     FPGA in Reset Phase
                             0x2     FPGA in Configuration Phase
                             0x3     FPGA in Initialization Phase. In CVP configu‐
                                     ration, this state indicates IO configuration has
                                     completed.
                             0x4     FPGA in User Mode
                             0x5     FPGA state has not yet been determined. This
                                     only occurs briefly after reset.




Altera Corporation                                                                             FPGA Manager

                                                                                            Send Feedback
<!-- p.5-15 (pdf 183) -->
cv_5v4
2020.02.28                                                                                                      ctrl     5-15

      ctrl
                  Allows HPS to control FPGA configuration. The NCONFIGPULL, NSTATUSPULL, and
                  CONFDONEPULL fields drive signals to the FPGA Control Block that are logically ORed into their
                  respective pins. These signals are always driven independent of the value of EN. The polarity of the
                  NCONFIGPULL, NSTATUSPULL, and CONFDONEPULL fields is inverted relative to their associated
                  pins. The MSEL (external pins), CDRATIO and CFGWDTH signals determine the mode of operation for
                  Normal Configuration. For Partial Reconfiguration, CDRATIO is used to set the appropriate clock to data
                  ratio, and CFGWDTH should always be set to 16-bit Passive Parallel. AXICFGEN is used to enable
                  transfer of configuration data by enabling or disabling DCLK during data transfers.


                       Module Instance                      Base Address                          Register Address
             fpgamgrregs                             0xFF706000                      0xFF706004


                  Offset: 0x4
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                              Bit Fields

             31       30        29    28   27   26     25     24      23        22    21    20     19     18     17       16

                                                              Reserved

             15       14        13    12   11   10     9      8        7        6     5      4      3     2      1        0

                           Reserved                  cfgwd axicf       cdratio       prreq confd nstat nconf    nce      en
                                                       th   gen                            onepu uspul igpul
                                                                           RW 0x0      RW                        RW    RW 0x0
                                                                                             ll     l     l
                                                       RW     RW                      0x0                       0x0
                                                      0x1    0x0                             RW    RW    RW
                                                                                            0x0   0x0   0x0




 FPGA Manager                                                                                                  Altera Corporation

         Send Feedback
<!-- p.5-16 (pdf 184) -->
                                                                                                                cv_5v4
    5-16         ctrl                                                                                        2020.02.28

           ctrl Fields

           Bit                  Name                         Description                          Access    Reset
           9         cfgwdth           This field determines the Configuration Passive             RW        0x1
                                       Parallel data bus width when HPS configures the
                                       FPGA. Only 32-bit Passive Parallel or 16-bit Passive
                                       Parallel are supported. When HPS does Normal
                                       Configuration, configuration should use 32-bit
                                       Passive Parallel Mode. The external pins MSEL must
                                       be set appropriately for the configuration selected. For
                                       Partial Reconfiguration, 16-bit Passive Parallel must
                                       be used.

                                          Value                    Description
                                       0x0          16-bit Passive Parallel
                                       0x1          32-bit Passive Parallel

           8         axicfgen          There are strict SW initialization steps for configura‐     RW        0x0
                                       tion, partial configuration and error cases. When SW
                                       is sending configuration files, this bit must be set
                                       before the file is transferred on the AXI bus. This bit
                                       enables the DCLK during the AXI configuration data
                                       transfers. Note, the AXI and configuration datapaths
                                       remain active irregardless of the state of this bit.
                                       Simply, if the AXI slave is enabled, the DCLK to the
                                       CB will be active. If disabled, the DCLK to the CB will
                                       not be active. So AXI transfers destined to the FPGA
                                       Manager when AXIEN is 0, will complete normally
                                       from the HPS perspective. This field only affects the
                                       FPGA if CTRL.EN is 1.

                                       Value                    Description
                                       0x0     Incoming AXI data transfers will be ignored.
                                               DCLK will not toggle during data transfer.
                                       0x1     AXI data transfer to CB is active. DCLK will
                                               toggle during data transfer.




Altera Corporation                                                                                      FPGA Manager

                                                                                                     Send Feedback
<!-- p.5-17 (pdf 185) -->
cv_5v4
2020.02.28                                                                                       ctrl     5-17

             Bit             Name                         Description                         Access    Reset
             7:6   cdratio          This field controls the Clock to Data Ratio                RW        0x0
                                    (CDRATIO) for Normal Configuration and Partial
                                    Reconfiguration data transfer from the AXI Slave to
                                    the FPGA. For Normal Configuration, the value in
                                    this field must be set to be consistent to the implied
                                    CD ratio of the MSEL setting. For Partial Reconfigu‐
                                    ration, the value in this field must be set to the same
                                    clock to data ratio in the options bits in the Normal
                                    Configuration file.

                                          Value                   Description
                                    0x0              CDRATIO of 1
                                    0x1              CDRATIO of 2
                                    0x2              CDRATIO of 4
                                    0x3              CDRATIO of 8

             5     prreq            This field is used to assert PR_REQUEST to request         RW        0x0
                                    partial reconfiguration while the FPGA is in User
                                    Mode. This field only affects the FPGA if CTRL.EN is
                                    1.

                                     Value                    Description
                                    0x0      De-assert PR_REQUEST (driven to 0).
                                    0x1      Assert PR_REQUEST (driven to 1).

             4     confdonepull     Pulls down CONF_DONE input to the CB                       RW        0x0

                                    Value                    Description
                                    0x0      Don't pull-down CONF_DONE input to the
                                             CB.
                                    0x1      Pull-down CONF_DONE input to the CB.

             3     nstatuspull      Pulls down nSTATUS input to the CB                         RW        0x0

                                    Value                     Description
                                    0x0      Don't pull-down nSTATUS input to the CB.
                                    0x1      Pull-down nSTATUS input to the CB.




 FPGA Manager                                                                                   Altera Corporation

         Send Feedback
<!-- p.5-18 (pdf 186) -->
                                                                                                                       cv_5v4
    5-18         dclkcnt                                                                                            2020.02.28

           Bit                Name                                   Description                         Access    Reset
           2         nconfigpull               The nCONFIG input is used to put the FPGA into its         RW        0x0
                                               reset phase. If the FPGA was configured, its operation
                                               stops and it will have to be configured again to start
                                               operation.

                                                Value                   Description
                                                0x0     Don't pull-down nCONFIG input to the CB.
                                                0x1     Pull-down nCONFIG input to the CB. This
                                                        puts the FPGA in reset phase and restarts
                                                        configuration.

           1         nce                       This field drives the active-low Chip Enable (nCE)         RW        0x0
                                               signal to the CB. It should be set to 0 (configuration
                                               enabled) before CTRL.EN is set. This field only effects
                                               the FPGA if CTRL.EN is 1.

                                                Value                   Description
                                                0x0     Configuration is enabled. The nCE to the CB
                                                        is driven to 0.
                                                0x1     Configuration is disabled. The nCE to the CB
                                                        is driven to 1.

           0         en                        Controls whether the FPGA configuration pins or            RW        0x0
                                               HPS FPGA Manager drive configuration inputs to the
                                               CB.

                                                Value                   Description
                                                0x0     FPGA configuration pins drive configuration
                                                        inputs to the CB. Used when FPGA is
                                                        configured by means other than the HPS.
                                                0x1     FPGA Manager drives configuration inputs
                                                        to the CB. Used when HPS configures the
                                                        FPGA.



      dclkcnt
                 Used to give software control in enabling DCLK at any time. SW will need control of the DCLK in specific
                 configuration and partial reconfiguration initialization steps to send spurious DCLKs required by the CB.
                 SW takes ownership for DCLK during normal configuration, partial reconfiguration, error scenerio
                 handshakes including SEU CRC error during partial reconfiguration, SW early abort of partial
                 reconfiguration, and initializatin phase DCLK driving. During initialization phase, a configuration image
                 loaded into the FPGA can request that DCLK be used as the initialization phase clock instead of the
                 default internal oscillator or optionally the CLKUSR pin. In the case that DCLK is requested, the
                 DCLKCNT register is used by software to control DCLK during the initialization phase. Software should
                 poll the DCLKSTAT.DCNTDONE write one to clear register to be set when the correct number of DCLKs



Altera Corporation                                                                                             FPGA Manager

                                                                                                            Send Feedback
<!-- p.5-19 (pdf 187) -->
cv_5v4
2020.02.28                                                                                                          dclkstat     5-19

                   have completed. Software should clear DCLKSTAT.DCNTDONE before writing to the DCLKCNT register
                   again. This field only affects the FPGA if CTRL.EN is 1.


                        Module Instance                        Base Address                            Register Address
             fpgamgrregs                                0xFF706000                        0xFF706008


                   Offset: 0x8
                   Access: RW

                                                                 Bit Fields

             31        30        29      28   27   26     25     24         23    22      21    20      19     18          17     16

                                                                      cnt
                                                                  RW 0x0

             15        14        13      12   11   10     9      8          7     6        5    4        3     2           1      0

                                                                      cnt
                                                                  RW 0x0



             dclkcnt Fields

             Bit                      Name                                  Description                             Access      Reset
         31:0         cnt                          Controls DCLK counter. Software writes a non-zero                  RW         0x0
                                                   value into CNT and the FPGA Manager generates the
                                                   specified number of DCLK pulses and decrements
                                                   COUNT. This register will read back the original
                                                   value written by software. Software can write CNT at
                                                   any time.


      dclkstat
                   This write one to clear register indicates that the DCLKCNT has counted down to zero. The DCLKCNT is
                   used by software to drive spurious DCLKs to the FPGA. Software will poll this bit after writing DCLKCNT
                   to know when all of the DCLKs have been sent.


                        Module Instance                        Base Address                            Register Address
             fpgamgrregs                                0xFF706000                        0xFF70600C


                   Offset: 0xC
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.


 FPGA Manager                                                                                                          Altera Corporation

         Send Feedback
<!-- p.5-20 (pdf 188) -->
                                                                                                                                      cv_5v4
    5-20         gpo                                                                                                               2020.02.28

                                                                   Bit Fields

           31          30     29      28   27   26       25       24       23       22      21    20      19     18         17      16

                                                                  Reserved

           15          14     13      12   11   10       9        8           7     6        5    4        3     2          1       0

                                                             Reserved                                                            dcntdone
                                                                                                                                  RW 0x0



           dclkstat Fields

           Bit                     Name                                       Description                             Access     Reset
           0         dcntdone                   This bit is write one to clear. This bit gets set after the            RW          0x0
                                                DCLKCNT has counted down to zero (transition
                                                from 1 to 0).

                                                 Value                            Description
                                                0x0           DCLKCNT is still counting down.
                                                0x1           DCLKCNT is done counting down.



      gpo
                 Provides a low-latency, low-performance, and simple way to drive general-purpose signals to the FPGA
                 fabric.


                       Module Instance                          Base Address                             Register Address
           fpgamgrregs                                0xFF706000                            0xFF706010


                 Offset: 0x10
                 Access: RW

                                                                   Bit Fields

           31          30     29      28   27   26       25       24       23       22      21    20      19     18         17      16

                                                                      value
                                                                   RW 0x0

           15          14     13      12   11   10       9        8           7     6        5    4        3     2          1       0

                                                                      value
                                                                   RW 0x0




Altera Corporation                                                                                                           FPGA Manager

                                                                                                                         Send Feedback
<!-- p.5-21 (pdf 189) -->
cv_5v4
2020.02.28                                                                                                             gpi      5-21

             gpo Fields

             Bit                     Name                                   Description                             Access     Reset
         31:0        value                        Drives h2f_gp[31:0] with specified value. When read,               RW         0x0
                                                  returns the current value being driven to the FPGA
                                                  fabric.


      gpi
                   Provides a low-latency, low-performance, and simple way to read general-purpose signals driven from the
                   FPGA fabric.


                        Module Instance                       Base Address                             Register Address
             fpgamgrregs                               0xFF706000                         0xFF706014


                   Offset: 0x14
                   Access: RO

                                                                Bit Fields

             31        30       29      28   27   26     25     24      23        22      21    20      19     18         17     16

                                                                    value
                                                                 RO 0x0

             15        14       13      12   11   10     9      8           7     6        5    4        3     2          1      0

                                                                    value
                                                                 RO 0x0



             gpi Fields

             Bit                     Name                                   Description                             Access     Reset
         31:0        value                        The value being driven from the FPGA fabric on f2h_                RO         0x0
                                                  gp[31:0]. If the FPGA is not in User Mode, the value
                                                  of this field is undefined.


      misci
                   Provides a low-latency, low-performance, and simple way to read specific handshaking signals driven from
                   the FPGA fabric.


                        Module Instance                       Base Address                             Register Address
             fpgamgrregs                               0xFF706000                         0xFF706018




 FPGA Manager                                                                                                         Altera Corporation

         Send Feedback
<!-- p.5-22 (pdf 190) -->
                                                                                                                                cv_5v4
    5-22         Configuration Monitor (MON) Registers Register Descriptions                                                 2020.02.28

                 Offset: 0x18
                 Access: RO
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.

                                                                   Bit Fields

           31         30      29      28   27      26     25       24      23     22      21   20   19     18         17      16

                                                                   Reserved

           15         14      13      12   11      10      9       8        7     6       5    4    3      2          1       0

                                                        Reserved                                                  bootF    bootFPGA
                                                                                                                  PGArd      fail
                                                                                                                    y
                                                                                                                           RO 0x0
                                                                                                                    RO
                                                                                                                   0x0



           misci Fields

           Bit                     Name                                     Description                         Access     Reset
           1         bootFPGArdy                  The value of the f2h_boot_from_fpga_ready signal               RO          0x0
                                                  from the FPGA fabric. If the FPGA is not in User
                                                  Mode, the value of this field is undefined. 1 = FPGA
                                                  fabric is ready to accept AXI master requests from the
                                                  HPS2FPGA bridge. 0 = FPGA fabric is not ready
                                                  (probably still processing a reset).

           0         bootFPGAfail                 The value of the f2h_boot_from_fpga_on_failure                 RO          0x0
                                                  signal from the FPGA fabric. If the FPGA is not in
                                                  User Mode, the value of this field is undefined. 1 =
                                                  Boot ROM will boot from FPGA if boot from normal
                                                  boot device fails. 0 = Boot ROM will not boot from
                                                  FPGA if boot from normal boot device fails.


      Configuration Monitor (MON) Registers Register Descriptions
                 The Configuration Monitor allows software to poll or be interrupted by changes in the FPGA state. The
                 Configuration Monitor is an instantiation of a Synopsys GPIO.
                 Only registers relevant to the MON operation are shown. The GPIO inputs are connected to the following
                 signals:




Altera Corporation                                                                                                     FPGA Manager

                                                                                                                   Send Feedback
<!-- p.5-23 (pdf 191) -->
cv_5v4
2020.02.28                                              Configuration Monitor (MON) Registers Register Descriptions      5-23

              • nSTATUS - Driven to 0 by the FPGA in this device if the FPGA is in Reset Phase or if the FPGA
                detected an error during the Configuration Phase.
              • CONF_DONE - Driven to 0 by the FPGA in this device during the Reset Phase and driven to 1 when
                the FPGA Configuration Phase is done.
              • INIT_DONE - Driven to 0 by the FPGA in this device during the Configuration Phase and driven to 1
                when the FPGA Initialization Phase is done.
              • CRC_ERROR - CRC error indicator. A CRC_ERROR value of 1 indicates that the FPGA detected a
                CRC error while in User Mode.
              • CVP_CONF_DONE - Configuration via PCIe done indicator. A CVP_CONF_DONE value of 1
                indicates that CVP is done.
              • PR_READY - Partial reconfiguration ready indicator. A PR_READY value of 1 indicates that the FPGA
                is ready to receive partial reconfiguration or external scrubbing data.
              • PR_ERROR - Partial reconfiguration error indicator. A PR_ERROR value of 1 indicates that the FPGA
                detected an error during partial reconfiguration or external scrubbing.
              • PR_DONE - Partial reconfiguration done indicator. A PR_DONE value of 1 indicates partial reconfi‐
                guration or external scrubbing is done.
              • nCONFIG Pin - Value of the nCONFIG pin. This can be pulled-down by the FPGA in this device or
                logic external to this device connected to the nCONFIG pin. See the description of the nCONFIG field
                in this register to understand when the FPGA in this device pulls-down the nCONFIG pin. Logic
                external to this device pulls-down the nCONFIG pin to put the FPGA into the Reset Phase.
              • nSTATUS Pin - Value of the nSTATUS pin. This can be pulled-down by the FPGA in this device or
                logic external to this device connected to the nSTATUS pin. See the description of the nSTATUS field
                in this register to understand when the FPGA in this device pulls-down the nSTATUS pin. Logic
                external to this device pulls-down the nSTATUS pin during Configuration Phase or Initialization Phase
                if it detected an error.
              • CONF_DONE Pin - Value of the CONF_DONE pin. This can be pulled-down by the FPGA in this
                device or logic external to this device connected to the CONF_DONE pin. See the description of the
                CONF_DONE field in this register to understand when the FPGA in this device pulls-down the
                CONF_DONE pin. See FPGA documentation to determine how logic external to this device drives
                CONF_DONE.
              • FPGA_POWER_ON - FPGA powered on indicator
                 • 0 = FPGA portion of device is powered off.
                 • 1 = FPGA portion of device is powered on.
              Offset: 0x800

              gpio_inten on page 5-24
              Allows each bit of Port A to be configured to generate an interrupt or not.
              gpio_intmask on page 5-27
              This register has 12 individual interrupt masks for the MON. Controls whether an interrupt on Port A can
              create an interrupt for the interrupt controller by not masking it. By default, all interrupts bits are
              unmasked. Whenever a 1 is written to a bit in this register, it masks the interrupt generation capability for
              this signal; otherwise interrupts are allowed through. The unmasked status can be read as well as the
              resultant status after masking.
              gpio_inttype_level on page 5-30
              The interrupt level register defines the type of interrupt (edge or level) for each GPIO input.


 FPGA Manager                                                                                                  Altera Corporation

         Send Feedback
<!-- p.5-24 (pdf 192) -->
                                                                                                                          cv_5v4
    5-24       gpio_inten                                                                                              2020.02.28

               gpio_int_polarity on page 5-33
               Controls the polarity of interrupts that can occur on each GPIO input.
               gpio_intstatus on page 5-36
               Reports on interrupt status for each GPIO input. The interrupt status includes the effects of masking.
               gpio_raw_intstatus on page 5-39
               Reports on raw interrupt status for each GPIO input. The raw interrupt status excludes the effects of
               masking.
               gpio_porta_eoi on page 5-41
               This register is written by software to clear edge interrupts generated by each individual GPIO input. This
               register always reads back as zero.
               gpio_ext_porta on page 5-44
               Reading this register reads the values of the GPIO inputs.
               gpio_ls_sync on page 5-45
               The Synchronization level register is used to synchronize inputs to the l4_mp_clk. All MON interrupts are
               already synchronized before the GPIO instance so it is not necessary to setup this register to enable
               synchronization.
               gpio_ver_id_code on page 5-46
               GPIO Component Version
               gpio_config_reg2 on page 5-47
               Specifies the bit width of port A.
               gpio_config_reg1 on page 5-48
               Reports settings of various GPIO configuration parameters

           gpio_inten
              Allows each bit of Port A to be configured to generate an interrupt or not.


                     Module Instance                      Base Address                       Register Address
           fpgamgrregs                              0xFF706000                  0xFF706830


               Offset: 0x830
               Access: RW
               Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                          software or hardware. Any area of the memory map that is not explicitly defined as a register
                          space or accessible memory is considered reserved.




Altera Corporation                                                                                              FPGA Manager

                                                                                                            Send Feedback
<!-- p.5-25 (pdf 193) -->
cv_5v4
2020.02.28                                                                                                gpio_inten       5-25

                                                                Bit Fields

             31     30        29      28   27    26      25    24       23     22      21     20    19    18         17     16

                                                               Reserved

             15     14        13      12   11    10       9     8        7     6        5      4     3     2         1      0

                   Reserved                fpo   cdp    nsp    ncp     prd    pre      prr    ccd   crc   id       cd       ns
                                            RW    RW     RW     RW      RW     RW       RW     RW    RW    RW      RW     RW 0x0
                                           0x0   0x0    0x0    0x0     0x0    0x0      0x0    0x0   0x0   0x0     0x0



             gpio_inten Fields

             Bit                   Name                                  Description                           Access     Reset
             11    fpo                           Enables interrupt generation for FPGA_POWER_ON                 RW         0x0

                                                       Value                    Description
                                                 0x0            Disable Interrupt
                                                 0x1            Enable Interrupt

             10    cdp                           Enables interrupt generation for CONF_DONE Pin                 RW         0x0

                                                       Value                    Description
                                                 0x0            Disable Interrupt
                                                 0x1            Enable Interrupt

             9     nsp                           Enables interrupt generation for nSTATUS Pin                   RW         0x0

                                                       Value                    Description
                                                 0x0            Disable Interrupt
                                                 0x1            Enable Interrupt

             8     ncp                           Enables interrupt generation for nCONFIG Pin                   RW         0x0

                                                       Value                    Description
                                                 0x0            Disable Interrupt
                                                 0x1            Enable Interrupt

             7     prd                           Enables interrupt generation for PR_DONE                       RW         0x0

                                                       Value                    Description
                                                 0x0            Disable Interrupt
                                                 0x1            Enable Interrupt



 FPGA Manager                                                                                                    Altera Corporation

         Send Feedback
<!-- p.5-26 (pdf 194) -->
                                                                                                    cv_5v4
    5-26         gpio_inten                                                                      2020.02.28

           Bit                Name                       Description                  Access    Reset
           6         pre             Enables interrupt generation for PR_ERROR         RW        0x0

                                           Value                Description
                                     0x0           Disable Interrupt
                                     0x1           Enable Interrupt

           5         prr             Enables interrupt generation for PR_READY         RW        0x0

                                           Value                Description
                                     0x0           Disable Interrupt
                                     0x1           Enable Interrupt

           4         ccd             Enables interrupt generation for CVP_CONF_DONE    RW        0x0

                                           Value                Description
                                     0x0           Disable Interrupt
                                     0x1           Enable Interrupt

           3         crc             Enables interrupt generation for CRC_ERROR        RW        0x0

                                           Value                Description
                                     0x0           Disable Interrupt
                                     0x1           Enable Interrupt

           2         id              Enables interrupt generation for INIT_DONE        RW        0x0

                                           Value                Description
                                     0x0           Disable Interrupt
                                     0x1           Enable Interrupt

           1         cd              Enables interrupt generation for CONF_DONE        RW        0x0

                                           Value                Description
                                     0x0           Disable Interrupt
                                     0x1           Enable Interrupt




Altera Corporation                                                                          FPGA Manager

                                                                                         Send Feedback
<!-- p.5-27 (pdf 195) -->
cv_5v4
2020.02.28                                                                                                    gpio_intmask        5-27

             Bit                     Name                                   Description                               Access     Reset
             0       ns                            Enables interrupt generation for nSTATUS                            RW         0x0

                                                         Value                     Description
                                                   0x0              Disable Interrupt
                                                   0x1              Enable Interrupt



             gpio_intmask
                This register has 12 individual interrupt masks for the MON. Controls whether an interrupt on Port A can
                create an interrupt for the interrupt controller by not masking it. By default, all interrupts bits are
                unmasked. Whenever a 1 is written to a bit in this register, it masks the interrupt generation capability for
                this signal; otherwise interrupts are allowed through. The unmasked status can be read as well as the
                resultant status after masking.


                       Module Instance                           Base Address                          Register Address
             fpgamgrregs                                 0xFF706000                       0xFF706834


                   Offset: 0x834
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                   Bit Fields

             31        30       29      28   27    26      25      24      23     22      21     20     19       18         17     16

                                                                   Reserved

             15        14       13      12   11    10      9       8        7     6        5      4      3       2          1      0

                     Reserved                fpo   cdp    nsp     ncp     prd    pre      prr    ccd    crc     id        cd       ns
                                              RW    RW     RW      RW      RW     RW       RW     RW     RW      RW       RW     RW 0x0
                                             0x0   0x0    0x0     0x0     0x0    0x0      0x0    0x0    0x0     0x0      0x0




 FPGA Manager                                                                                                           Altera Corporation

         Send Feedback
<!-- p.5-28 (pdf 196) -->
                                                                                                              cv_5v4
    5-28         gpio_intmask                                                                              2020.02.28

           gpio_intmask Fields

           Bit                  Name                        Description                         Access    Reset
           11        fpo               Controls whether an interrupt for FPGA_POWER_             RW        0x0
                                       ON can generate an interrupt to the interrupt
                                       controller by not masking it. The unmasked status can
                                       be read as well as the resultant status after masking.

                                             Value                 Description
                                       0x0           Unmask Interrupt
                                       0x1           Mask Interrupt

           10        cdp               Controls whether an interrupt for CONF_DONE Pin           RW        0x0
                                       can generate an interrupt to the interrupt controller
                                       by not masking it. The unmasked status can be read as
                                       well as the resultant status after masking.

                                             Value                 Description
                                       0x0           Unmask Interrupt
                                       0x1           Mask Interrupt

           9         nsp               Controls whether an interrupt for nSTATUS Pin can         RW        0x0
                                       generate an interrupt to the interrupt controller by
                                       not masking it. The unmasked status can be read as
                                       well as the resultant status after masking.

                                             Value                 Description
                                       0x0           Unmask Interrupt
                                       0x1           Mask Interrupt

           8         ncp               Controls whether an interrupt for nCONFIG Pin can         RW        0x0
                                       generate an interrupt to the interrupt controller by
                                       not masking it. The unmasked status can be read as
                                       well as the resultant status after masking.

                                             Value                 Description
                                       0x0           Unmask Interrupt
                                       0x1           Mask Interrupt




Altera Corporation                                                                                    FPGA Manager

                                                                                                   Send Feedback
<!-- p.5-29 (pdf 197) -->
cv_5v4
2020.02.28                                                                             gpio_intmask      5-29

             Bit         Name                        Description                            Access     Reset
             7     prd          Controls whether an interrupt for PR_DONE can                 RW        0x0
                                generate an interrupt to the interrupt controller by
                                not masking it. The unmasked status can be read as
                                well as the resultant status after masking.

                                      Value                 Description
                                0x0            Unmask Interrupt
                                0x1            Mask Interrupt

             6     pre          Controls whether an interrupt for PR_ERROR can                RW        0x0
                                generate an interrupt to the interrupt controller by
                                not masking it. The unmasked status can be read as
                                well as the resultant status after masking.

                                      Value                 Description
                                0x0            Unmask Interrupt
                                0x1            Mask Interrupt

             5     prr          Controls whether an interrupt for PR_READY can                RW        0x0
                                generate an interrupt to the interrupt controller by
                                not masking it. The unmasked status can be read as
                                well as the resultant status after masking.

                                      Value                 Description
                                0x0            Unmask Interrupt
                                0x1            Mask Interrupt

             4     ccd          Controls whether an interrupt for CVP_CONF_                   RW        0x0
                                DONE can generate an interrupt to the interrupt
                                controller by not masking it. The unmasked status can
                                be read as well as the resultant status after masking.

                                      Value                 Description
                                0x0            Unmask Interrupt
                                0x1            Mask Interrupt




 FPGA Manager                                                                                  Altera Corporation

         Send Feedback
<!-- p.5-30 (pdf 198) -->
                                                                                                                           cv_5v4
    5-30         gpio_inttype_level                                                                                     2020.02.28

           Bit                 Name                                  Description                          Access       Reset
           3         crc                      Controls whether an interrupt for CRC_ERROR can               RW          0x0
                                              generate an interrupt to the interrupt controller by
                                              not masking it. The unmasked status can be read as
                                              well as the resultant status after masking.

                                                     Value                  Description
                                               0x0             Unmask Interrupt
                                               0x1             Mask Interrupt

           2         id                       Controls whether an interrupt for INIT_DONE can               RW          0x0
                                              generate an interrupt to the interrupt controller by
                                              not masking it. The unmasked status can be read as
                                              well as the resultant status after masking.

                                                     Value                  Description
                                               0x0             Unmask Interrupt
                                               0x1             Mask Interrupt

           1         cd                       Controls whether an interrupt for CONF_DONE can               RW          0x0
                                              generate an interrupt to the interrupt controller by
                                              not masking it. The unmasked status can be read as
                                              well as the resultant status after masking.

                                                     Value                  Description
                                               0x0             Unmask Interrupt
                                               0x1             Mask Interrupt

           0         ns                       Controls whether an interrupt for nSTATUS can                 RW          0x0
                                              generate an interrupt to the interrupt controller by
                                              not masking it. The unmasked status can be read as
                                              well as the resultant status after masking.

                                                     Value                  Description
                                               0x0             Unmask Interrupt
                                               0x1             Mask Interrupt



           gpio_inttype_level
              The interrupt level register defines the type of interrupt (edge or level) for each GPIO input.


                      Module Instance                        Base Address                       Register Address
           fpgamgrregs                               0xFF706000                    0xFF706838




Altera Corporation                                                                                                 FPGA Manager

                                                                                                                Send Feedback
<!-- p.5-31 (pdf 199) -->
cv_5v4
2020.02.28                                                                                                gpio_inttype_level       5-31

                   Offset: 0x838
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30       29      28   27    26     25     24        23     22       21        20    19     18         17     16

                                                                 Reserved

             15        14       13      12   11    10      9      8        7      6         5        4     3      2          1      0

                     Reserved                fpo   cdp    nsp    ncp      prd    pre       prr   ccd      crc     id       cd       ns
                                              RW    RW     RW     RW       RW     RW        RW    RW       RW     RW       RW     RW 0x0
                                             0x0   0x0    0x0    0x0      0x0    0x0       0x0   0x0      0x0    0x0      0x0



             gpio_inttype_level Fields

             Bit                     Name                                  Description                                 Access     Reset
             11      fpo                           Controls whether the level of FPGA_POWER_ON or                       RW         0x0
                                                   an edge on FPGA_POWER_ON generates an
                                                   interrupt.

                                                         Value                         Description
                                                   0x0                 Level-sensitive
                                                   0x1                 Edge-sensitive

             10      cdp                           Controls whether the level of CONF_DONE Pin or                       RW         0x0
                                                   an edge on CONF_DONE Pin generates an interrupt.

                                                         Value                         Description
                                                   0x0                 Level-sensitive
                                                   0x1                 Edge-sensitive

             9       nsp                           Controls whether the level of nSTATUS Pin or an                      RW         0x0
                                                   edge on nSTATUS Pin generates an interrupt.

                                                         Value                         Description
                                                   0x0                 Level-sensitive
                                                   0x1                 Edge-sensitive




 FPGA Manager                                                                                                            Altera Corporation

         Send Feedback
<!-- p.5-32 (pdf 200) -->
                                                                                                        cv_5v4
    5-32         gpio_inttype_level                                                                  2020.02.28

           Bit                 Name                       Description                     Access    Reset
           8         ncp              Controls whether the level of nCONFIG Pin or an      RW        0x0
                                      edge on nCONFIG Pin generates an interrupt.

                                            Value                Description
                                      0x0            Level-sensitive
                                      0x1            Edge-sensitive

           7         prd              Controls whether the level of PR_DONE or an edge     RW        0x0
                                      on PR_DONE generates an interrupt.

                                            Value                Description
                                      0x0            Level-sensitive
                                      0x1            Edge-sensitive

           6         pre              Controls whether the level of PR_ERROR or an edge    RW        0x0
                                      on PR_ERROR generates an interrupt.

                                            Value                Description
                                      0x0            Level-sensitive
                                      0x1            Edge-sensitive

           5         prr              Controls whether the level of PR_READY or an edge    RW        0x0
                                      on PR_READY generates an interrupt.

                                            Value                Description
                                      0x0            Level-sensitive
                                      0x1            Edge-sensitive

           4         ccd              Controls whether the level of CVP_CONF_DONE or       RW        0x0
                                      an edge on CVP_CONF_DONE generates an
                                      interrupt.

                                            Value                Description
                                      0x0            Level-sensitive
                                      0x1            Edge-sensitive




Altera Corporation                                                                              FPGA Manager

                                                                                             Send Feedback
<!-- p.5-33 (pdf 201) -->
cv_5v4
2020.02.28                                                                                          gpio_int_polarity      5-33

             Bit                Name                                   Description                           Access      Reset
             3       crc                         Controls whether the level of CRC_ERROR or an                 RW         0x0
                                                 edge on CRC_ERROR generates an interrupt.

                                                       Value                   Description
                                                 0x0               Level-sensitive
                                                 0x1               Edge-sensitive

             2       id                          Controls whether the level of INIT_DONE or an edge            RW         0x0
                                                 on INIT_DONE generates an interrupt.

                                                       Value                   Description
                                                 0x0               Level-sensitive
                                                 0x1               Edge-sensitive

             1       cd                          Controls whether the level of CONF_DONE or an                 RW         0x0
                                                 edge on CONF_DONE generates an interrupt.

                                                       Value                   Description
                                                 0x0               Level-sensitive
                                                 0x1               Edge-sensitive

             0       ns                          Controls whether the level of nSTATUS or an edge on           RW         0x0
                                                 nSTATUS generates an interrupt.

                                                       Value                   Description
                                                 0x0               Level-sensitive
                                                 0x1               Edge-sensitive



             gpio_int_polarity
                Controls the polarity of interrupts that can occur on each GPIO input.


                       Module Instance                         Base Address                       Register Address
             fpgamgrregs                               0xFF706000                    0xFF70683C


                   Offset: 0x83C
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.



 FPGA Manager                                                                                                    Altera Corporation

         Send Feedback
<!-- p.5-34 (pdf 202) -->
                                                                                                                              cv_5v4
    5-34         gpio_int_polarity                                                                                         2020.02.28

                                                                 Bit Fields

           31         30      29      28   27    26     25      24       23     22      21     20   19    18         17     16

                                                                Reserved

           15         14      13      12   11    10      9       8        7     6        5     4     3     2         1       0

                   Reserved                fpo   cdp    nsp     ncp     prd    pre      prr   ccd   crc   id       cd       ns
                                            RW    RW     RW      RW      RW     RW       RW    RW    RW    RW      RW     RW 0x0
                                           0x0   0x0    0x0     0x0     0x0    0x0      0x0   0x0   0x0   0x0     0x0



           gpio_int_polarity Fields

           Bit                     Name                                   Description                          Access     Reset
           11        fpo                         Controls the polarity of edge or level sensitivity for         RW         0x0
                                                 FPGA_POWER_ON

                                                        Value                        Description
                                                 0x0                   Active low
                                                 0x1                   Active high

           10        cdp                         Controls the polarity of edge or level sensitivity for         RW         0x0
                                                 CONF_DONE Pin

                                                        Value                        Description
                                                 0x0                   Active low
                                                 0x1                   Active high

           9         nsp                         Controls the polarity of edge or level sensitivity for         RW         0x0
                                                 nSTATUS Pin

                                                        Value                        Description
                                                 0x0                   Active low
                                                 0x1                   Active high

           8         ncp                         Controls the polarity of edge or level sensitivity for         RW         0x0
                                                 nCONFIG Pin

                                                        Value                        Description
                                                 0x0                   Active low
                                                 0x1                   Active high




Altera Corporation                                                                                                    FPGA Manager

                                                                                                                  Send Feedback
<!-- p.5-35 (pdf 203) -->
cv_5v4
2020.02.28                                                                         gpio_int_polarity      5-35

             Bit         Name                         Description                           Access      Reset
             7     prd          Controls the polarity of edge or level sensitivity for        RW         0x0
                                PR_DONE

                                       Value                     Description
                                0x0                 Active low
                                0x1                 Active high

             6     pre          Controls the polarity of edge or level sensitivity for        RW         0x0
                                PR_ERROR

                                       Value                     Description
                                0x0                 Active low
                                0x1                 Active high

             5     prr          Controls the polarity of edge or level sensitivity for        RW         0x0
                                PR_READY

                                       Value                     Description
                                0x0                 Active low
                                0x1                 Active high

             4     ccd          Controls the polarity of edge or level sensitivity for        RW         0x0
                                CVP_CONF_DONE

                                       Value                     Description
                                0x0                 Active low
                                0x1                 Active high

             3     crc          Controls the polarity of edge or level sensitivity for        RW         0x0
                                CRC_ERROR

                                       Value                     Description
                                0x0                 Active low
                                0x1                 Active high

             2     id           Controls the polarity of edge or level sensitivity for        RW         0x0
                                INIT_DONE

                                       Value                     Description
                                0x0                 Active low
                                0x1                 Active high



 FPGA Manager                                                                                   Altera Corporation

         Send Feedback
<!-- p.5-36 (pdf 204) -->
                                                                                                                                 cv_5v4
    5-36         gpio_intstatus                                                                                               2020.02.28

           Bit                     Name                                   Description                             Access     Reset
           1         cd                          Controls the polarity of edge or level sensitivity for            RW         0x0
                                                 CONF_DONE

                                                        Value                        Description
                                                 0x0                   Active low
                                                 0x1                   Active high

           0         ns                          Controls the polarity of edge or level sensitivity for            RW         0x0
                                                 nSTATUS

                                                        Value                        Description
                                                 0x0                   Active low
                                                 0x1                   Active high



           gpio_intstatus
              Reports on interrupt status for each GPIO input. The interrupt status includes the effects of masking.


                      Module Instance                         Base Address                           Register Address
           fpgamgrregs                                 0xFF706000                       0xFF706840


                 Offset: 0x840
                 Access: RO
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.

                                                                 Bit Fields

           31         30      29      28   27    26      25     24       23     22      21     20     19     18         17     16

                                                                Reserved

           15         14      13      12   11    10      9       8        7     6        5     4       3     2          1       0

                   Reserved                fpo   cdp    nsp     ncp     prd    pre      prr   ccd     crc    id       cd       ns
                                            RO    RO     RO      RO      RO     RO       RO    RO      RO    RO       RO     RO 0x0
                                           0x0   0x0    0x0     0x0     0x0    0x0      0x0   0x0     0x0   0x0      0x0




Altera Corporation                                                                                                       FPGA Manager

                                                                                                                     Send Feedback
<!-- p.5-37 (pdf 205) -->
cv_5v4
2020.02.28                                                                           gpio_intstatus      5-37

             gpio_intstatus Fields

             Bit             Name                        Description                       Access      Reset
             11    fpo               Indicates whether FPGA_POWER_ON has an active           RO         0x0
                                     interrupt or not (after masking).

                                           Value                  Description
                                     0x0               Inactive
                                     0x1               Active

             10    cdp               Indicates whether CONF_DONE Pin has an active           RO         0x0
                                     interrupt or not (after masking).

                                           Value                  Description
                                     0x0               Inactive
                                     0x1               Active

             9     nsp               Indicates whether nSTATUS Pin has an active             RO         0x0
                                     interrupt or not (after masking).

                                           Value                  Description
                                     0x0               Inactive
                                     0x1               Active

             8     ncp               Indicates whether nCONFIG Pin has an active             RO         0x0
                                     interrupt or not (after masking).

                                           Value                  Description
                                     0x0               Inactive
                                     0x1               Active

             7     prd               Indicates whether PR_DONE has an active interrupt       RO         0x0
                                     or not (after masking).

                                           Value                  Description
                                     0x0               Inactive
                                     0x1               Active




 FPGA Manager                                                                                  Altera Corporation

         Send Feedback
<!-- p.5-38 (pdf 206) -->
                                                                                                            cv_5v4
    5-38         gpio_intstatus                                                                          2020.02.28

           Bit                    Name                      Description                       Access    Reset
           6         pre                 Indicates whether PR_ERROR has an active interrupt    RO        0x0
                                         or not (after masking).

                                               Value                  Description
                                         0x0               Inactive
                                         0x1               Active

           5         prr                 Indicates whether PR_READY has an active interrupt    RO        0x0
                                         or not (after masking).

                                               Value                  Description
                                         0x0               Inactive
                                         0x1               Active

           4         ccd                 Indicates whether CVP_CONF_DONE has an active         RO        0x0
                                         interrupt or not (after masking).

                                               Value                  Description
                                         0x0               Inactive
                                         0x1               Active

           3         crc                 Indicates whether CRC_ERROR has an active             RO        0x0
                                         interrupt or not (after masking).

                                               Value                  Description
                                         0x0               Inactive
                                         0x1               Active

           2         id                  Indicates whether INIT_DONE has an active             RO        0x0
                                         interrupt or not (after masking).

                                               Value                  Description
                                         0x0               Inactive
                                         0x1               Active

           1         cd                  Indicates whether CONF_DONE has an active             RO        0x0
                                         interrupt or not (after masking).

                                               Value                  Description
                                         0x0               Inactive
                                         0x1               Active




Altera Corporation                                                                                  FPGA Manager

                                                                                                 Send Feedback
<!-- p.5-39 (pdf 207) -->
cv_5v4
2020.02.28                                                                                              gpio_raw_intstatus       5-39

             Bit                     Name                                   Description                              Access     Reset
             0       ns                            Indicates whether nSTATUS has an active interrupt                  RO         0x0
                                                   or not (after masking).

                                                          Value                          Description
                                                   0x0                   Inactive
                                                   0x1                   Active



             gpio_raw_intstatus
                Reports on raw interrupt status for each GPIO input. The raw interrupt status excludes the effects of
                masking.


                       Module Instance                          Base Address                            Register Address
             fpgamgrregs                                 0xFF706000                        0xFF706844


                   Offset: 0x844
                   Access: RO
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                   Bit Fields

             31        30       29      28   27    26      25     24       23       22      21    20     19     18         17     16

                                                                  Reserved

             15        14       13      12   11    10      9       8        7       6       5      4      3      2         1      0

                     Reserved                fpo   cdp    nsp     ncp     prd     pre      prr    ccd    crc    id       cd       ns
                                              RO    RO     RO      RO      RO      RO       RO     RO     RO    RO       RO     RO 0x0
                                             0x0   0x0    0x0     0x0     0x0     0x0      0x0    0x0    0x0   0x0      0x0



             gpio_raw_intstatus Fields

             Bit                     Name                                   Description                              Access     Reset
             11      fpo                           Indicates whether FPGA_POWER_ON has an active                      RO         0x0
                                                   interrupt or not (before masking).

                                                          Value                          Description
                                                   0x0                   Inactive
                                                   0x1                   Active




 FPGA Manager                                                                                                          Altera Corporation

         Send Feedback
<!-- p.5-40 (pdf 208) -->
                                                                                                         cv_5v4
    5-40         gpio_raw_intstatus                                                                   2020.02.28

           Bit                Name                        Description                      Access    Reset
           10        cdp              Indicates whether CONF_DONE Pin has an active         RO        0x0
                                      interrupt or not (before masking).

                                            Value                  Description
                                      0x0               Inactive
                                      0x1               Active

           9         nsp              Indicates whether nSTATUS Pin has an active           RO        0x0
                                      interrupt or not (before masking).

                                            Value                  Description
                                      0x0               Inactive
                                      0x1               Active

           8         ncp              Indicates whether nCONFIG Pin has an active           RO        0x0
                                      interrupt or not (before masking).

                                            Value                  Description
                                      0x0               Inactive
                                      0x1               Active

           7         prd              Indicates whether PR_DONE has an active interrupt     RO        0x0
                                      or not (before masking).

                                            Value                  Description
                                      0x0               Inactive
                                      0x1               Active

           6         pre              Indicates whether PR_ERROR has an active interrupt    RO        0x0
                                      or not (before masking).

                                            Value                  Description
                                      0x0               Inactive
                                      0x1               Active

           5         prr              Indicates whether PR_READY has an active interrupt    RO        0x0
                                      or not (before masking).

                                            Value                  Description
                                      0x0               Inactive
                                      0x1               Active




Altera Corporation                                                                               FPGA Manager

                                                                                              Send Feedback
<!-- p.5-41 (pdf 209) -->
cv_5v4
2020.02.28                                                                                        gpio_porta_eoi      5-41

             Bit              Name                                   Description                         Access     Reset
             4      ccd                         Indicates whether CVP_CONF_DONE has an active              RO        0x0
                                                interrupt or not (before masking).

                                                       Value                   Description
                                                0x0                 Inactive
                                                0x1                 Active

             3      crc                         Indicates whether CRC_ERROR has an active                  RO        0x0
                                                interrupt or not (before masking).

                                                       Value                   Description
                                                0x0                 Inactive
                                                0x1                 Active

             2      id                          Indicates whether INIT_DONE has an active                  RO        0x0
                                                interrupt or not (before masking).

                                                       Value                   Description
                                                0x0                 Inactive
                                                0x1                 Active

             1      cd                          Indicates whether CONF_DONE has an active                  RO        0x0
                                                interrupt or not (before masking).

                                                       Value                   Description
                                                0x0                 Inactive
                                                0x1                 Active

             0      ns                          Indicates whether nSTATUS has an active interrupt          RO        0x0
                                                or not (before masking).

                                                       Value                   Description
                                                0x0                 Inactive
                                                0x1                 Active



             gpio_porta_eoi
                This register is written by software to clear edge interrupts generated by each individual GPIO input. This
                register always reads back as zero.




 FPGA Manager                                                                                               Altera Corporation

         Send Feedback
<!-- p.5-42 (pdf 210) -->
                                                                                                                                 cv_5v4
    5-42         gpio_porta_eoi                                                                                               2020.02.28

                      Module Instance                          Base Address                          Register Address
           fpgamgrregs                                 0xFF706000                       0xFF70684C


                 Offset: 0x84C
                 Access: WO
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.

                                                                 Bit Fields

           31         30      29      28   27    26      25      24      23     22      21    20      19     18         17     16

                                                                 Reserved

           15         14      13      12   11    10       9      8        7     6        5     4       3     2          1       0

                   Reserved                fpo   cdp     nsp    ncp     prd    pre      prr   ccd     crc    id       cd       ns
                                            WO    WO      WO     WO      WO     WO       WO    WO      WO    WO       WO     WO 0x0
                                           0x0   0x0     0x0    0x0     0x0    0x0      0x0   0x0     0x0   0x0      0x0



           gpio_porta_eoi Fields

           Bit                     Name                                   Description                             Access     Reset
           11        fpo                         Used by software to clear an FPGA_POWER_ON                        WO         0x0
                                                 edge interrupt.

                                                       Value                    Description
                                                 0x0             No interrupt clear
                                                 0x1             Clear interrupt

           10        cdp                         Used by software to clear an CONF_DONE Pin edge                   WO         0x0
                                                 interrupt.

                                                       Value                    Description
                                                 0x0             No interrupt clear
                                                 0x1             Clear interrupt

           9         nsp                         Used by software to clear an nSTATUS Pin edge                     WO         0x0
                                                 interrupt.

                                                       Value                    Description
                                                 0x0             No interrupt clear
                                                 0x1             Clear interrupt




Altera Corporation                                                                                                       FPGA Manager

                                                                                                                     Send Feedback
<!-- p.5-43 (pdf 211) -->
cv_5v4
2020.02.28                                                                      gpio_porta_eoi      5-43

             Bit         Name                       Description                        Access     Reset
             8     ncp          Used by software to clear an nCONFIG Pin edge            WO        0x0
                                interrupt.

                                      Value                Description
                                0x0           No interrupt clear
                                0x1           Clear interrupt

             7     prd          Used by software to clear an PR_DONE edge                WO        0x0
                                interrupt.

                                      Value                Description
                                0x0           No interrupt clear
                                0x1           Clear interrupt

             6     pre          Used by software to clear an PR_ERROR edge               WO        0x0
                                interrupt.

                                      Value                Description
                                0x0           No interrupt clear
                                0x1           Clear interrupt

             5     prr          Used by software to clear an PR_READY edge               WO        0x0
                                interrupt.

                                      Value                Description
                                0x0           No interrupt clear
                                0x1           Clear interrupt

             4     ccd          Used by software to clear an CVP_CONF_DONE               WO        0x0
                                edge interrupt.

                                      Value                Description
                                0x0           No interrupt clear
                                0x1           Clear interrupt

             3     crc          Used by software to clear an CRC_ERROR edge              WO        0x0
                                interrupt.

                                      Value                Description
                                0x0           No interrupt clear
                                0x1           Clear interrupt



 FPGA Manager                                                                             Altera Corporation

         Send Feedback
<!-- p.5-44 (pdf 212) -->
                                                                                                                                 cv_5v4
    5-44         gpio_ext_porta                                                                                               2020.02.28

           Bit                     Name                                   Description                             Access     Reset
           2         id                          Used by software to clear an INIT_DONE edge                       WO         0x0
                                                 interrupt.

                                                       Value                    Description
                                                 0x0             No interrupt clear
                                                 0x1             Clear interrupt

           1         cd                          Used by software to clear an CONF_DONE edge                       WO         0x0
                                                 interrupt.

                                                       Value                    Description
                                                 0x0             No interrupt clear
                                                 0x1             Clear interrupt

           0         ns                          Used by software to clear an nSTATUS edge interrupt.              WO         0x0

                                                       Value                    Description
                                                 0x0             No interrupt clear
                                                 0x1             Clear interrupt



           gpio_ext_porta
              Reading this register reads the values of the GPIO inputs.


                      Module Instance                          Base Address                          Register Address
           fpgamgrregs                                 0xFF706000                       0xFF706850


                 Offset: 0x850
                 Access: RO
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.

                                                                 Bit Fields

           31         30      29      28   27    26      25      24      23     22      21    20      19     18         17     16

                                                                 Reserved

           15         14      13      12   11    10       9      8        7     6        5     4       3     2          1       0

                   Reserved                fpo   cdp     nsp    ncp     prd    pre      prr   ccd     crc    id       cd       ns
                                            RO    RO      RO     RO      RO     RO       RO    RO      RO    RO       RO     RO 0x0
                                           0x0   0x0     0x0    0x0     0x0    0x0      0x0   0x0     0x0   0x0      0x0




Altera Corporation                                                                                                       FPGA Manager

                                                                                                                     Send Feedback
<!-- p.5-45 (pdf 213) -->
cv_5v4
2020.02.28                                                                                            gpio_ls_sync      5-45

             gpio_ext_porta Fields

             Bit                Name                                  Description                          Access     Reset
             11      fpo                         Reading this provides the value of FPGA_POWER_              RO        0x0
                                                 ON

             10      cdp                         Reading this provides the value of CONF_DONE Pin            RO        0x0

             9       nsp                         Reading this provides the value of nSTATUS Pin              RO        0x0

             8       ncp                         Reading this provides the value of nCONFIG Pin              RO        0x0

             7       prd                         Reading this provides the value of PR_DONE                  RO        0x0

             6       pre                         Reading this provides the value of PR_ERROR                 RO        0x0

             5       prr                         Reading this provides the value of PR_READY                 RO        0x0

             4       ccd                         Reading this provides the value of CVP_CONF_                RO        0x0
                                                 DONE

             3       crc                         Reading this provides the value of CRC_ERROR                RO        0x0

             2       id                          Reading this provides the value of INIT_DONE                RO        0x0

             1       cd                          Reading this provides the value of CONF_DONE                RO        0x0

             0       ns                          Reading this provides the value of nSTATUS                  RO        0x0



             gpio_ls_sync
                The Synchronization level register is used to synchronize inputs to the l4_mp_clk. All MON interrupts are
                already synchronized before the GPIO instance so it is not necessary to setup this register to enable
                synchronization.


                       Module Instance                      Base Address                         Register Address
             fpgamgrregs                             0xFF706000                     0xFF706860


                   Offset: 0x860
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.




 FPGA Manager                                                                                                 Altera Corporation

         Send Feedback
<!-- p.5-46 (pdf 214) -->
                                                                                                                                   cv_5v4
    5-46         gpio_ver_id_code                                                                                               2020.02.28

                                                                  Bit Fields

           31         30      29      28   27   26       25       24      23     22      21    20      19     18         17      16

                                                                  Reserved

           15         14      13      12   11   10       9        8        7     6        5    4        3     2          1       0

                                                             Reserved                                                         gpio_ls_
                                                                                                                                sync
                                                                                                                               RW 0x0



           gpio_ls_sync Fields

           Bit                     Name                                    Description                             Access     Reset
           0         gpio_ls_sync               The level-sensitive interrupts is synchronized to l4_               RW          0x0
                                                mp_clk.

                                                 Value                         Description
                                                0x0           No synchronization to l4_mp_clk
                                                0x1           Synchronize to l4_mp_clk



           gpio_ver_id_code
              GPIO Component Version


                      Module Instance                           Base Address                          Register Address
           fpgamgrregs                                0xFF706000                         0xFF70686C


                 Offset: 0x86C
                 Access: RO

                                                                  Bit Fields

           31         30      29      28   27   26       25       24      23     22      21    20      19     18         17      16

                                                              gpio_ver_id_code
                                                               RO 0x3230382A

           15         14      13      12   11   10       9        8        7     6        5    4        3     2          1       0

                                                              gpio_ver_id_code
                                                               RO 0x3230382A




Altera Corporation                                                                                                        FPGA Manager

                                                                                                                      Send Feedback
<!-- p.5-47 (pdf 215) -->
cv_5v4
2020.02.28                                                                                                 gpio_config_reg2          5-47

             gpio_ver_id_code Fields

             Bit                     Name                                      Description                              Access      Reset
         31:0        gpio_ver_id_code                ASCII value for each number in the version, followed                RO        0x32303
                                                     by *. For example. 32_30_31_2A represents the                                   82A
                                                     version 2.01


             gpio_config_reg2
                Specifies the bit width of port A.


                       Module Instance                              Base Address                          Register Address
             fpgamgrregs                                   0xFF706000                        0xFF706870


                   Offset: 0x870
                   Access: RO
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                      Bit Fields

             31        30       29      28     27    26        25     24      23     22      21    20      19      18         17      16

                                                    Reserved                                                    encoded_id_pwidth_d
                                                                                                                        RO 0x7

             15        14       13      12     11    10        9      8        7     6         5   4        3      2          1       0

       encoded_             encoded_id_pwidth_c                     encoded_id_pwidth_b                    encoded_id_pwidth_a
          id_
                                      RO 0x7                               RO 0x7                                  RO 0xB
       pwidth_d
        RO 0x7



             gpio_config_reg2 Fields

             Bit                     Name                                      Description                              Access      Reset
         19:15       encoded_id_pwidth_d             Specifies the width of GPIO Port D. Ignored because                 RO          0x7
                                                     there is no Port D in the GPIO.

                                                          Value                     Description
                                                     0x7            Width (less 1) of 8 bits
                                                     0xb            Width (less 1) of 12 bits




 FPGA Manager                                                                                                             Altera Corporation

         Send Feedback
<!-- p.5-48 (pdf 216) -->
                                                                                                                          cv_5v4
    5-48         gpio_config_reg1                                                                                      2020.02.28

           Bit                Name                                  Description                          Access       Reset
        14:10        encoded_id_pwidth_c       Specifies the width of GPIO Port C. Ignored because         RO          0x7
                                               there is no Port C in the GPIO.

                                                  Value                   Description
                                               0x7         Width (less 1) of 8 bits
                                               0xb         Width (less 1) of 12 bits

           9:5       encoded_id_pwidth_b       Specifies the width of GPIO Port B. Ignored because         RO          0x7
                                               there is no Port B in the GPIO.

                                                  Value                   Description
                                               0x7         Width (less 1) of 8 bits
                                               0xb         Width (less 1) of 12 bits

           4:0       encoded_id_pwidth_a       Specifies the width of GPIO Port A. The value 11            RO          0xB
                                               represents the 12-bit width less one.

                                                  Value                   Description
                                               0x7         Width (less 1) of 8 bits
                                               0xb         Width (less 1) of 12 bits



           gpio_config_reg1
              Reports settings of various GPIO configuration parameters


                      Module Instance                     Base Address                         Register Address
           fpgamgrregs                               0xFF706000                   0xFF706874


                 Offset: 0x874
                 Access: RO
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.




Altera Corporation                                                                                                FPGA Manager

                                                                                                             Send Feedback
<!-- p.5-49 (pdf 217) -->
cv_5v4
2020.02.28                                                                                           gpio_config_reg1          5-49

                                                                  Bit Fields

             31     30    29      28   27      26       25       24       23     22      21     20   19    18         17        16

                                        Reserved                                                      encoded_id_width
                                                                                                           RO 0x1F

             15     14    13      12   11      10       9        8         7     6       5      4    3      2         1         0

       gpio_id      add_ debou porta        Reserved            hw_ portd portc portb porta          num_ports     apb_data_width
                   encod nce _intr                             porta    _    _     _      _
        RO 0x0                                                                                        RO 0x0               RO 0x2
                     ed_                                             singl singl singl singl
                           RO    RO                              RO
                   param                                             e_ctl e_ctl e_ctl e_ctl
                          0x0   0x1                             0x0
                      s
                                                                       RO    RO    RO    RO
                    RO                                                0x1   0x1   0x1   0x1
                   0x1



             gpio_config_reg1 Fields

             Bit               Name                                        Description                          Access        Reset
         20:16     encoded_id_width           This value is fixed at 32 bits.                                    RO           0x1F

                                                     Value                        Description
                                               0x1f               Width of ID Field

             15    gpio_id                    Provides an ID code value                                          RO            0x0

                                                Value                          Description
                                               0x0           GPIO ID Code Register Excluded

             14    add_encoded_params         Fixed to allow the indentification of the Designware               RO            0x1
                                              IP component.

                                                    Value                       Description
                                               0x1             Enable IP indentification

             13    debounce                   The value of this field is fixed to not allow debouncing           RO            0x0
                                              of the Port A signals.

                                                    Value                       Description
                                               0x0              Debounce is Disabled

             12    porta_intr                 The value of this field is fixed to allow interrupts on            RO            0x1
                                              Port A.

                                                    Value                       Description
                                               0x1            Port A Interrupts Enabled




 FPGA Manager                                                                                                     Altera Corporation

         Send Feedback
<!-- p.5-50 (pdf 218) -->
                                                                                                                  cv_5v4
    5-50         gpio_config_reg1                                                                              2020.02.28

           Bit                  Name                          Description                           Access    Reset
           8         hw_porta           The value is fixed to enable Port A configuration to be      RO        0x0
                                        controlled by software only.

                                         Value                     Description
                                        0x0       Software Configuration Control Enabled

           7         portd_single_ctl   Indicates the mode of operation of Port D to be              RO        0x1
                                        software controlled only. Ignored because there is no
                                        Port D in the GPIO.

                                         Value                    Description
                                        0x1       Software Enabled Individual Port Control

           6         portc_single_ctl   Indicates the mode of operation of Port C to be              RO        0x1
                                        software controlled only. Ignored because there is no
                                        Port C in the GPIO.

                                         Value                    Description
                                        0x1       Software Enabled Individual Port Control

           5         portb_single_ctl   Indicates the mode of operation of Port B to be              RO        0x1
                                        software controlled only. Ignored because there is no
                                        Port B in the GPIO.

                                         Value                    Description
                                        0x1       Software Enabled Individual Port Control

           4         porta_single_ctl   Indicates the mode of operation of Port A to be              RO        0x1
                                        software controlled only.

                                         Value                    Description
                                        0x1       Software Enabled Individual Port Control

           3:2       num_ports          The value of this register is fixed at one port (Port A).    RO        0x0

                                          Value                     Description
                                        0x0         Number of GPIO Ports = 1

           1:0       apb_data_width     Fixed to support an APB data bus width of 32-bits.           RO        0x2

                                          Value                     Description
                                        0x2          APB Data Width = 32-bits




Altera Corporation                                                                                        FPGA Manager

                                                                                                       Send Feedback
