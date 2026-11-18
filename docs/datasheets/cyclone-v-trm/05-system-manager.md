<!-- source: cv_5v4.pdf | pdf pages 219-461 | printed pages 6-1 to 6-243 | revision 5v4 (2020.02.28, Quartus Prime 20.1) -->
<!-- cite as: chapter file + printed page, never the PDF page -->

# 6. System Manager

<!-- no printed page (pdf 219) -->
        2020.02.28
                                                                                                                       System Manager
                                                                                                                                                                             6
       cv_5v4                       Subscribe                 Send Feedback


                The system manager in the hard processor system (HPS) contains memory-mapped control and status
                registers (CSRs) and logic to control system level functions as well as other modules in the HPS.
                The system manager connects to the following modules in the HPS:
                •    Direct memory access (DMA) controller
                •    Ethernet media access controllers (EMAC0 and EMAC1)
                •    Microprocessor unit (MPU) subsystem
                •    NAND flash controller
                •    Secure Digital/MultiMediaCard (SD/MMC) controller
                •    Quad serial peripheral interface (SPI) flash controller
                •    USB 2.0 On-The-Go (OTG) controllers (USB0 and USB1)
                •    Watchdog timers


    Features of the System Manager
                Software accesses the CSRs in the system manager to control and monitor various functions in other HPS
                modules that require external control signals. The system manager connects to these modules to perform
                the following functions:
                • Sends pause signals to pause the watchdog timers when the processors in the MPU subsystem are in
                  debug mode
                • Selects the EMAC level 3 (L3) master signal options.
                • Freezes the I/O pins after the HPS comes out of cold reset and during serial configuration.
                • Selects the SD/MMC controller clock options and L3 master signal options.
                • Selects the NAND flash controller bootstrap options and L3 master signal options.
                • Selects USB controller L3 master signal options.
                • Provides control over the DMA security settings when the HPS exits from reset.
                • Provides boot source and clock source information that can be read during the boot process.
                • Provides the capability to enable or disable an interface to the FPGA.
                • Routes parity failure interrupts from the L1 caches to the Global Interrupt Controller.
                • Sends error correction code (ECC) enable signals to all HPS modules with ECC-protected RAM.
                • Provides the capability to inject errors during testing in the MPU L2 ECC-protected RAM.



     Intel Corporation. All rights reserved. Intel, the Intel logo, Altera, Arria, Cyclone, Enpirion, MAX, Nios, Quartus and Stratix words and logos are trademarks of
     Intel Corporation or its subsidiaries in the U.S. and/or other countries. Intel warrants performance of its FPGA and semiconductor products to current                 ISO
     specifications in accordance with Intel's standard warranty, but reserves the right to make changes to any products and services at any time without notice.        9001:2015
     Intel assumes no responsibility or liability arising out of the application or use of any information, product, or service described herein except as expressly     Registered
     agreed to in writing by Intel. Intel customers are advised to obtain the latest version of device specifications before relying on any published information
     and before placing orders for products or services.
     *Other names and brands may be claimed as the property of others.

www.altera.com
101 Innovation Drive, San Jose, CA 95134
<!-- p.6-2 (pdf 220) -->
                                                                                                                                                        cv_5v4
     6-2       System Manager Block Diagram and System Integration                                                                                   2020.02.28



      System Manager Block Diagram and System Integration
               The system manager connects to the level 4 (L4) bus through a slave interface. The CSRs connect to signals
               in the FPGA and other HPS modules.
      Figure 6-1: System Manager Block Diagram


                                                                     System Manager
                                                                                                          Pause
                                                                                                                          L4 Watchdog Timers
                              L4 Peripheral Bus (osc1_clk)

                                                                                 Watchdog
                                                                                Debug Pause            Debug Status
                                                                                                                                 MPU
                                                                                                       Parity Injection         Logic with
                                                                                                                               Parity RAM
                                                                                                       ECC & Parity
                                                                                                         Interrupts          Generic Interrupt
                                                             Register                                                           Controller
                                                               Slave                               Memory-Mapped
                                                             Interface                CSRs         Control Signals
                                                                                                                            Other Modules
                                                                                                   ECC Control and
                                                                                                   Status Signals            Modules with
                                                                                                                              ECC RAM



                                                                                                                      FPGA JTAG Control
                         HPS BSEL pins
                                                                                                          FPGA
                                                                                              FPGA                Control
                                                                                              Fabric               Block




Altera Corporation                                                                                                                           System Manager

                                                                                                                                             Send Feedback
<!-- p.6-3 (pdf 221) -->
cv_5v4
2020.02.28                                                         Functional Description of the System Manager      6-3

              The system manager consists of the following:
              • CSRs—Provide memory-mapped access to control signals and status for the following HPS modules:
                  •   EMACs
                  •   Debug core
                  •   SD/MMC controller
                  •   NAND controller
                  •   USB controllers
                  •   DMA controller
                  •   System interconnect
                  •   ECC memory interfaces for the following peripherals:
                   • USB controllers
                   • SD/MMC controller
                   • Ethernet MACs
                   • DMA controller
                   • NAND flash controller
                   • On-chip RAM
              • Slave port interface—provides access to system manager CSRs for connected masters.
              • Watchdog debug pause—accepts the debug mode status from the MPU subsystem and pauses the L4
                watchdog timers.
              • Reset Manager— system manager receives the reset signals from reset manager.


      Functional Description of the System Manager
              The system manager serves the following purposes:
              •   Provides software access to boot configuration and system information
              •   Provides software access to control and status signals in other HPS modules
              •   Provides combined ECC status and interrupt from other HPS modules with ECC-protected RAM
              •   Enables and disables HPS peripheral interfaces to the FPGA
              •   Provides eight registers that software can use to pass information between boot stages

      Boot Configuration and System Information
              The system manager provides boot configuration information through the bootinfo register. Sampled
              value of the HPS boot select (BSEL) pins are available to the Boot ROM software.
              The boot source is determined by the BSEL pins.

              Related Information
              Booting and Configuration on page 31-1

      Additional Module Control
              Each module in the HPS has its own CSRs, providing access to the internal state of the module. The system
              manager provides registers for additional module control and monitoring. To fully control each module,


 System Manager                                                                                            Altera Corporation

         Send Feedback
<!-- p.6-4 (pdf 222) -->
                                                                                                                       cv_5v4
     6-4       DMA Controller                                                                                       2020.02.28

               you must program both the peripheral's CSR and its corresponding CSR in the System Manager. This
               section describes how to configure the system manager CS for each module.

      DMA Controller
               The security state of the DMA controller is controlled by the manager thread security (mgr_ns) and
               interrupt security (irq_ns) bits of the DMA register.
               The periph_ns register bits determine if a peripheral request interface is secure or non-secure.
               Note: The periph_ns register bits must be configured before the DMA is released from global reset.

               Related Information
               • DMA Controller on page 17-1
               • System Manager Address Map and Register Definitions on page 6-9

      NAND Flash Controller
               The bootstrap control register (nand_bootstrap) modifies the default behavior of the NAND flash
               controller after reset. The NAND flash controller samples the bootstrap control register bits when it comes
               out of reset.
               The following nand_bootstrap register bits control configuration of the NAND flash controller:
               • Bootstrap inhibit initialization bit (noinit)—inhibits the NAND flash controller from initializing
                 when coming out of reset, and allows software to program all registers pertaining to device parameters
                 such as page size and width.
               • Bootstrap 512-byte device bit (page512)—informs the NAND flash controller that a NAND flash
                 device with a 512-byte page size is connected to the system.
               • Bootstrap inhibit load block 0 page 0 bit (noloadb0p0)—inhibits the NAND flash controller from
                 loading page 0 of block 0 of the NAND flash device during the initialization procedure.
               • Bootstrap two row address cycles bit (tworowaddr)—informs the NAND flash controller that only two
                 row address cycles are required instead of the default three row address cycles.
               You can use the system manager's nanad_l3master register to control the following signals:
               •     ARPROT
               •     AWPROT
               •     ARDOMAIN
               •     AWDOMAIN
               •     ARCACHE
               •     AWCACHE
               These bits define the cache attributes for the master transactions of the DMA engine in the NAND
               controller.
               Note: Register bits must be accessed only when the master interface is guaranteed to be in an inactive
                     state.

               Related Information
               • NAND Flash Controller on page 14-1
               • System Manager Address Map and Register Definitions on page 6-9


Altera Corporation                                                                                          System Manager

                                                                                                           Send Feedback
<!-- p.6-5 (pdf 223) -->
cv_5v4
2020.02.28                                                                                         CAN Controller      6-5

      CAN Controller
                The switching between the CAN controller and FPGA interfaces is controlled by the system manager. The
                DMA channels can be dedicated to the FPGA or to one of the four CAN interfaces.

      Table 6-1: Peripheral Request Interface Mapping
                         DMA Channel                        Peripheral                        CAN Controller
             Channel 0                             FPGA 4                       CAN0 interface 1
             Channel 1                             FPGA 5                       CAN0 interface 2
             Channel 2                             FPGA 6                       CAN1 interface 1
             Channel 3                             FPGA 7                       CAN1 interface 2


                The ctrl register controls the MUX that selects whether FPGA or CAN connects to each of the DMA
                peripheral request interfaces.

      Table 6-2: Control Register (ctrl)
                                Interface                                                  Value
             FPGA                                                 0x0
             CAN                                                  0x1


                Related Information
                •   DMA Controller on page 17-1
                •   Peripheral Request Interface on page 17-4
                •   CAN Controller on page 26-1
                •   https://www.intel.com/content/www/us/en/programmable/hps/cyclone-v/hps.html
                    For more information on the System Manger's registers, refer to the Cyclone V SoC HPS Address Map
                    and Register Definitions page.

      EMAC
                You can program the emac_global register to select either emac_ptp_clk from the Clock Manager or
                f2s_ptp_ref_clk from the FPGA fabric as the source of the IEEE 1588 reference clock for each EMAC.

                You can use the system manager's l3master register to control the EMAC's ARCACHE and AWCACHE signals,
                by setting or clearing the (arcache, awcache) bits. These bits define the cache attributes for the master
                transactions of the DMA engine in the EMAC controllers.
                Note: Register bits must be accessed only when the master interface is guaranteed to be in an inactive
                      state.
                The phy_intf_sel bit is programmed to select between a GMII (MII), RGMII or RMII PHY interface
                when the peripheral is released from reset. The ptp_ref_sel bit selects if the timestamp reference is
                internally or externally generated. The ptp_ref_sel bit must be set to the correct value before the EMAC
                core is pulled out of reset.

 System Manager                                                                                              Altera Corporation

         Send Feedback
<!-- p.6-6 (pdf 224) -->
                                                                                                                         cv_5v4
     6-6       USB 2.0 OTG Controller                                                                                 2020.02.28

               Related Information
               • Clock Manager on page 3-1
               • Ethernet Media Access Controller on page 18-1

      USB 2.0 OTG Controller
               The usb*_l3master registers in the system manager control the HPROT and HAUSER fields of the USB
               master port of the USB 2.0 OTG Controller.
               Note: Register bits should be accessed only when the master interface is guaranteed to be in an inactive
                     state.

               Related Information
               USB 2.0 OTG Controller on page 19-1

      SD/MMC Controller
               The sdmmc_l3master register in the system manager controls the HPROT and HAUSER fields of the
               SD/MMC master port.
               Note: Register bits should be accessed only when the master interface is guaranteed to be in an inactive
                     state.
               You can program software to select the clock’s phase shift for cclk_in_drv and cclk_in_sample by
               setting the drive clock phase shift select (drvsel) and sample clock phase shift select (smplsel) bits of the
               sdmmc register in the system manager.

               Related Information
               SD/MMC Controller on page 15-1

      Watchdog Timer
               The system manager controls the watchdog timer behavior when the CPUs are in debug mode. The system
               manager sends a pause signal to the watchdog timers depending on the setting of the debug mode bits of
               the L4 watchdog debug register (wddbg). Each watchdog timer built into the MPU subsystem is paused
               when its associated CPU enters debug mode.

               Related Information
               Watchdog Timer on page 25-1

      Boot ROM Code
               Registers in the system manager control whether the boot ROM code configures the pin multiplexing for
               boot pins after a warm reset. Set the warm-reset-configure-pin-multiplex for boot pins bit (warmrstcfg-
               pinmux) of the boot ROM code register to enable or disable this control.

               Note: The boot ROM code always configures the pin multiplexing for boot pins after a cold reset.
               Registers in the system manager also control whether the boot ROM code configures the I/O pins used
               during the boot process after a warm reset. Set the warm reset configure I/Os for boot pins bit
               (warmrstcfgio) of the ctrl register to enable or disable this control.
               Note: By default, the boot ROM code always configures the I/O pins used by boot after a cold reset.



Altera Corporation                                                                                           System Manager

                                                                                                             Send Feedback
<!-- p.6-7 (pdf 225) -->
cv_5v4
2020.02.28                                                                                       L3 Interconnect      6-7

               When CPU1 is released from reset and the boot ROM code is located at the CPU1 reset exception address
               (for a typical case), the boot ROM reset handler code reads the address stored in the CPU1 start address
               register (cpu1startaddr) and passes control to software at that address.
               There can be up to four preloader images stored in flash memory. The (initswlastld) register contains
               the index of the preloader's last image that is loaded in the on-chip RAM.
               The boot ROM software state register (bootromswstate) is a 32-bit general-purpose register reserved for
               the boot ROM.
               The following warmram related registers are used to configure the warm reset from on-chip RAM feature
               and must be written by software prior to the warm reset occurring.

      Table 6-3: The warmram Registers

                   Register                   Name                                     Purpose

             enable                    Enable               Controls whether the boot ROM attempts to boot from
                                                            the contents of the on-chip RAM on a warm reset.

             datastart                 Data start           Contains the byte offset of the warm boot CRC validation
                                                            region in the on-chip RAM. The offset must be word-
                                                            aligned to an integer multiple of four.

             length                    Length               Contains the length in bytes of the region in the on-chip
                                                            RAM available for warm boot CRC validation.

             execution                 Execution offset     Contains a 16-bit offset into the on-chip RAM that the
                                                            boot code jumps to if the CRC validation succeeds. The
                                                            boot ROM appends 0xFFFF to the upper 16-bits of this
                                                            32-bit register value when it is read.

             crc                       Expected CRC         Contains the expected CRC of the region in the on-chip
                                                            RAM.


               The number of wait states applied to the boot ROM's read operation is determined by the wait state bit
               (waitstate) of the ctrl register. After the boot process, software might require reading the code in the
               boot ROM. If software has changed the clock frequency of the l3_main_clk after reset, an additional wait
               state is necessary to access the boot ROM. Set the waitstate bit to add an additional wait state to the read
               access of the boot ROM. The enable safe mode warm reset update bit controls whether the wait state bit is
               updated during a warm reset.

      L3 Interconnect
               The System Manager provides remap bits to the L3 interconnect. These bits can remap the Boot ROM and
               the On-chip RAM.

      FPGA Interface Enables
               The system manager can enable or disable interfaces between the FPGA and HPS.

 System Manager                                                                                             Altera Corporation

         Send Feedback
<!-- p.6-8 (pdf 226) -->
                                                                                                                        cv_5v4
     6-8       ECC and Parity Control                                                                                2020.02.28

               The global interface bit (intf) of the global disable register (gbl) disables all interfaces between the FPGA
               and HPS.
               Note: Ensure that the FPGA in configured before enabling the interfaces and that all interfaces between
                     the FPGA and HPS are inactive before disabling them.
               You can program the individual disable register (indiv) to disable the following interfaces between the
               FPGA and HPS:
               You can program the FPGA interface enable registers (fpgaintf_en_*) to disable the following interfaces
               between the FPGA and HPS:
               •     Reset request interface
               •     JTAG enable interface
               •     I/O configuration interface
               •     Boundary scan interface
               •     Debug interface
               •     Trace interface
               •     System Trace Macrocell (STM) interface
               •     Cross-trigger interface (CTI)
               •     QSPI interface
               •     SD/MMC interface
               •     SPI Master interface
               •     SPI Slave interface
               •     EMAC interface
               •     UART interface
               •     CAN interface

      ECC and Parity Control
               The system manager can enable or disable ECC for each of the following HPS modules with ECC-
               protected RAM:
               •     MPU L2 cache data RAM
               •     On-chip RAM
               •     USB 2.0 OTG controller (USB0 and USB1) RAM
               •     EMAC (EMAC0 and EMAC1) RAM
               •     DMA controller RAM
               •     CAN controller RAM
               •     NAND flash controller RAM
               •     Quad SPI flash controller RAM
               •     SD/MMC controller RAM
               •     DDR interfaces
               The system manager can inject single-bit or double-bit errors into the MPU L2 ECC memories for testing
               purposes. Set the bits in the appropriate memory enable register to inject errors. For example, to inject a
               single bit ECC error, set the injs bit of the mpu_ctrl_l2_eccregister.
               Note: The injection request is edge-sensitive, meaning that the request is latched on 0 to 1 transitions on
                     the injection bit. The next time a write operation occurs, the data will be corrupted, containing


Altera Corporation                                                                                           System Manager

                                                                                                             Send Feedback
<!-- p.6-9 (pdf 227) -->
cv_5v4
2020.02.28                                                                           Preloader Handoff Information       6-9

                     either a single or double bit error as selected. When the data is read back, the ECC logic detects the
                     single or double bit error appropriately. The injection request cannot be cancelled, and the number
                     of injections is limited to once every five MPU cycles.
              The system manager can also inject parity failures into the parity-protected RAM in the MPU L1 to test
              the parity failure interrupt handler. Set the bits of the parity fail injection register (parityinj) to inject
              parity failures.
              Note: Injecting parity failures into the parity-protected RAM in the MPU L1 causes the interrupt to be
                    raised immediately. There is no actual error injected and the data is not corrupted. Furthermore,
                    there is no need for a memory operation to actually be performed for the interrupt to be raised.

      Preloader Handoff Information
              The system manager provides eight 32-bit registers to store handoff information between the preloader
              and the operating system. The preloader can store any information in these registers. These register
              contents have no impact on the state of the HPS hardware. When the operating system kernel boots, it
              retrieves the information by reading the preloader to OS handoff information register array. These
              registers are reset only by a cold reset.

      Clocks
              The system manager is driven by a clock generated by the clock manager.
              Related Information
              Clock Manager on page 3-1

      Resets
              The system manager receives two reset signals from the reset manager. The sys_manager_rst_n signal is
              driven on a cold or warm reset and the sys_manager_cold_rst_n signal is driven only on a cold reset.
              This function allows the system manager to reset some CSR fields on either a cold or warm reset and
              others only on a cold reset.
              Related Information
              Reset Manager on page 4-1


      System Manager Address Map and Register Definitions
              The address map and register definitions for the HPS-FPGA bridges consist of the following regions:
              • System Manager Module
              Related Information
              • Introduction to the Hard Processor System on page 2-1
                The base addresses of all modules are also listed in the Introduction to the Hard Processor System
                chapter in the Cyclone V Device Handbook, Volume 3.
              • https://www.intel.com/content/www/us/en/programmable/hps/cyclone-v/hps.html

      System Manager Module Address Map
              Registers in the System Manager module

 System Manager                                                                                               Altera Corporation

         Send Feedback
<!-- p.6-10 (pdf 228) -->
                                                                                                                    cv_5v4
    6-10       System Manager Module Address Map                                                                 2020.02.28

               Base Address: 0xFFD08000

           System Manager Module

                     Register           Offset     Width Acces   Reset Value                 Description
                                                           s
           siliconid1 on page 6-          0x0       32    RO        0x1        Silicon ID1 Register
           22

           siliconid2 on page 6-          0x4       32    RO        0x0        Silicon ID2 Register
           23

           wddbg on page 6-24             0x10      32    RW        0xF        L4 Watchdog Debug Register
           bootinfo on page 6-            0x14      32    RO        0x0        Boot Info Register
           25

           hpsinfo on page 6-27           0x18      32    RO        0x0        HPS Info Register
           parityinj on page 6-           0x1C      32    RW        0x0        Parity Fail Injection Register
           28


           FPGA Interface Group

                     Register           Offset     Width Acces   Reset Value                 Description
                                                           s
           gbl on page 6-30               0x20      32    RW        0x1        Global Disable Register
           indiv on page 6-31             0x24      32    RW        0xFF       Individual Disable Register
           module on page 6-34            0x28      32    RW        0x0        Module Disable Register


           Scan Manager Group

                     Register           Offset     Width Acces   Reset Value                 Description
                                                           s
           ctrl on page 6-36              0x30      32    RW        0x0        Scan Manager Control Register


           Freeze Control Group

                     Register           Offset     Width Acces   Reset Value                 Description
                                                           s
           vioctrl on page 6-37           0x40      32    RW        0x0        VIO Control Register
           hioctrl on page 6-39           0x50      32    RW        0xE0       HIO Control Register
           src on page 6-41               0x54      32    RW        0x0        Source Register
           hwctrl on page 6-42            0x58      32    RW        0x5        Hardware Control Register



Altera Corporation                                                                                       System Manager

                                                                                                         Send Feedback
<!-- p.6-11 (pdf 229) -->
cv_5v4
2020.02.28                                                            System Manager Module Address Map            6-11

             EMAC Group

                    Register             Offset   Width Acces   Reset Value                 Description
                                                          s
             ctrl on page 6-44            0x60     32    RW        0xA        Control Register
             l3master on page 6-          0x64     32    RW        0x0        EMAC L3 Master AxCACHE
             46                                                               Register


             DMA Controller Group

                    Register             Offset   Width Acces   Reset Value                 Description
                                                          s
             ctrl on page 6-51            0x70     32    RW        0x0        Control Register
             persecurity on page          0x74     32    RW        0x0        Peripheral Security Register
             6-52


             Preloader (initial software) Group

                    Register             Offset   Width Acces   Reset Value                 Description
                                                          s
             handoff on page 6-53         0x80     32    RW        0x0        Preloader to OS Handoff Informa‐
                                                                              tion


             Boot ROM Code Register Group

                    Register             Offset   Width Acces   Reset Value                 Description
                                                          s
             ctrl on page 6-54            0xC0     32    RW        0x0        Control Register
             cpu1startaddr on page        0xC4     32    RW        0x0        CPU1 Start Address Register
             6-56

             initswstate on page          0xC8     32    RW        0x0        Preloader (initial software) State
             6-57                                                             Register
             initswlastld on page         0xCC     32    RW        0x0        Preloader (initial software) Last
             6-57                                                             Image Loaded Register
             bootromswstate on            0xD0     32    RW        0x0        Boot ROM Software State Register
             page 6-58




 System Manager                                                                                       Altera Corporation

         Send Feedback
<!-- p.6-12 (pdf 230) -->
                                                                                                                  cv_5v4
    6-12       System Manager Module Address Map                                                               2020.02.28

           Warm Boot from On-Chip RAM Group

                     Register           Offset     Width Acces   Reset Value                Description
                                                           s
           enable on page 6-59           0xE0       32    RW        0x0        Enable Register
           datastart on page 6-          0xE4       32    RW        0x0        Data Start Register
           60

           length on page 6-61           0xE8       32    RW        0x0        Length Register
           execution on page 6-          0xEC       32    RW        0x0        Execution Register
           62

           crc on page 6-62              0xF0       32    RW     0xE763552A    Expected CRC Register


           Boot ROM Hardware Register Group

                     Register           Offset     Width Acces   Reset Value                Description
                                                           s
           ctrl on page 6-63            0x100       32    RW        0x2        Boot ROM Hardware Control
                                                                               Register


           SDMMC Controller Group

                     Register           Offset     Width Acces   Reset Value                Description
                                                           s
           ctrl on page 6-65            0x108       32    RW        0x0        Control Register
           l3master on page 6-          0x10C       32    RW        0x3        SD/MMC L3 Master HPROT
           66                                                                  Register


           NAND Flash Controller Register Group

                     Register           Offset     Width Acces   Reset Value                Description
                                                           s
           bootstrap on page 6-         0x110       32    RW        0x0        Bootstrap Control Register
           68

           l3master on page 6-          0x114       32    RW        0x0        NAND L3 Master AxCACHE
           69                                                                  Register




Altera Corporation                                                                                     System Manager

                                                                                                       Send Feedback
<!-- p.6-13 (pdf 231) -->
cv_5v4
2020.02.28                                                        System Manager Module Address Map      6-13

             USB Controller Group

                   Register          Offset   Width Acces   Reset Value               Description
                                                      s
             l3master on page 6-     0x118     32    RW        0xF        USB L3 Master HPROT Register
             71


             ECC Management Register Group

                   Register          Offset   Width Acces   Reset Value               Description
                                                      s
             l2 on page 6-74         0x140     32    RW        0x0        L2 Data RAM ECC Enable
                                                                          Register
             ocram on page 6-75      0x144     32    RW        0x0        On-chip RAM ECC Enable
                                                                          Register
             usb0 on page 6-76       0x148     32    RW        0x0        USB0 RAM ECC Enable Register
             usb1 on page 6-77       0x14C     32    RW        0x0        USB1 RAM ECC Enable Register
             emac0 on page 6-78      0x150     32    RW        0x0        EMAC0 RAM ECC Enable
                                                                          Register
             emac1 on page 6-80      0x154     32    RW        0x0        EMAC1 RAM ECC Enable
                                                                          Register
             dma on page 6-82        0x158     32    RW        0x0        DMA RAM ECC Enable Register
             can0 on page 6-83       0x15C     32    RW        0x0        CAN0 RAM ECC Enable Register
             can1 on page 6-84       0x160     32    RW        0x0        CAN1 RAM ECC Enable Register
             nand on page 6-85       0x164     32    RW        0x0        NAND RAM ECC Enable
                                                                          Register
             qspi on page 6-87       0x168     32    RW        0x0        QSPI RAM ECC Enable Register
             sdmmc on page 6-88      0x16C     32    RW        0x0        SDMMC RAM ECC Enable
                                                                          Register


             Pin Mux Control Group

                   Register          Offset   Width Acces   Reset Value               Description
                                                      s
             EMACIO0 on page 6-108   0x400     32    RW        0x0        emac0_tx_clk Mux Selection
                                                                          Register
             EMACIO1 on page 6-108   0x404     32    RW        0x0        emac0_tx_d0 Mux Selection
                                                                          Register
             EMACIO2 on page 6-109   0x408     32    RW        0x0        emac0_tx_d1 Mux Selection
                                                                          Register


 System Manager                                                                                Altera Corporation

         Send Feedback
<!-- p.6-14 (pdf 232) -->
                                                                                                               cv_5v4
    6-14       System Manager Module Address Map                                                            2020.02.28

                     Register           Offset     Width Acces   Reset Value               Description
                                                           s
           EMACIO3 on page 6-110        0x40C       32    RW        0x0        emac0_tx_d2 Mux Selection
                                                                               Register
           EMACIO4 on page 6-111        0x410       32    RW        0x0        emac0_tx_d3 Mux Selection
                                                                               Register
           EMACIO5 on page 6-111        0x414       32    RW        0x0        emac0_rx_d0 Mux Selection
                                                                               Register
           EMACIO6 on page 6-112        0x418       32    RW        0x0        emac0_mdio Mux Selection
                                                                               Register
           EMACIO7 on page 6-113        0x41C       32    RW        0x0        emac0_mdc Mux Selection
                                                                               Register
           EMACIO8 on page 6-114        0x420       32    RW        0x0        emac0_rx_ctl Mux Selection
                                                                               Register
           EMACIO9 on page 6-114        0x424       32    RW        0x0        emac0_tx_ctl Mux Selection
                                                                               Register
           EMACIO10 on page 6-          0x428       32    RW        0x0        emac0_rx_clk Mux Selection
           115                                                                 Register
           EMACIO11 on page 6-          0x42C       32    RW        0x0        emac0_rx_d1 Mux Selection
           116                                                                 Register
           EMACIO12 on page 6-          0x430       32    RW        0x0        emac0_rx_d2 Mux Selection
           117                                                                 Register
           EMACIO13 on page 6-          0x434       32    RW        0x0        emac0_rx_d3 Mux Selection
           117                                                                 Register
           FLASHIO0 on page 6-          0x450       32    RW        0x0        sdmmc_cmd Mux Selection
           118                                                                 Register
           FLASHIO1 on page 6-          0x454       32    RW        0x0        sdmmc_pwren Mux Selection
           119                                                                 Register
           FLASHIO2 on page 6-          0x458       32    RW        0x0        sdmmc_d0 Mux Selection
           120                                                                 Register
           FLASHIO3 on page 6-          0x45C       32    RW        0x0        sdmmc_d1 Mux Selection
           120                                                                 Register
           FLASHIO4 on page 6-          0x460       32    RW        0x0        sdmmc_d4 Mux Selection
           121                                                                 Register
           FLASHIO5 on page 6-          0x464       32    RW        0x0        sdmmc_d5 Mux Selection
           122                                                                 Register
           FLASHIO6 on page 6-          0x468       32    RW        0x0        sdmmc_d6 Mux Selection
           123                                                                 Register
           FLASHIO7 on page 6-          0x46C       32    RW        0x0        sdmmc_d7 Mux Selection
           123                                                                 Register
           FLASHIO8 on page 6-          0x470       32    RW        0x0        sdmmc_clk_in Mux Selection
           124                                                                 Register



Altera Corporation                                                                                   System Manager

                                                                                                    Send Feedback
<!-- p.6-15 (pdf 233) -->
cv_5v4
2020.02.28                                                        System Manager Module Address Map         6-15

                   Register          Offset   Width Acces   Reset Value                Description
                                                      s
             FLASHIO9 on page 6-     0x474     32    RW        0x0        sdmmc_clk Mux Selection
             125                                                          Register
             FLASHIO10 on page 6-    0x478     32    RW        0x0        sdmmc_d2 Mux Selection
             126                                                          Register
             FLASHIO11 on page 6-    0x47C     32    RW        0x0        sdmmc_d3 Mux Selection
             126                                                          Register
             GENERALIO0 on page 6-   0x480     32    RW        0x0        trace_clk Mux Selection Register
             127

             GENERALIO1 on page 6-   0x484     32    RW        0x0        trace_d0 Mux Selection Register
             128

             GENERALIO2 on page 6-   0x488     32    RW        0x0        trace_d1 Mux Selection Register
             129

             GENERALIO3 on page 6-   0x48C     32    RW        0x0        trace_d2 Mux Selection Register
             129

             GENERALIO4 on page 6-   0x490     32    RW        0x0        trace_d3 Mux Selection Register
             130

             GENERALIO5 on page 6-   0x494     32    RW        0x0        trace_d4 Mux Selection Register
             131

             GENERALIO6 on page 6-   0x498     32    RW        0x0        trace_d5 Mux Selection Register
             132

             GENERALIO7 on page 6-   0x49C     32    RW        0x0        trace_d6 Mux Selection Register
             132

             GENERALIO8 on page 6-   0x4A0     32    RW        0x0        trace_d7 Mux Selection Register
             133

             GENERALIO9 on page 6-   0x4A4     32    RW        0x0        spim0_clk Mux Selection Register
             134

             GENERALIO10 on page     0x4A8     32    RW        0x0        spim0_mosi Mux Selection
             6-135                                                        Register
             GENERALIO11 on page     0x4AC     32    RW        0x0        spim0_miso Mux Selection
             6-135                                                        Register
             GENERALIO12 on page     0x4B0     32    RW        0x0        spim0_ss0 Mux Selection Register
             6-136

             GENERALIO13 on page     0x4B4     32    RW        0x0        uart0_rx Mux Selection Register
             6-137

             GENERALIO14 on page     0x4B8     32    RW        0x0        uart0_tx Mux Selection Register
             6-138

             GENERALIO15 on page     0x4BC     32    RW        0x0        i2c0_sda Mux Selection Register
             6-138

             GENERALIO16 on page     0x4C0     32    RW        0x0        i2c0_scl Mux Selection Register
             6-139


 System Manager                                                                                 Altera Corporation

         Send Feedback
<!-- p.6-16 (pdf 234) -->
                                                                                                                    cv_5v4
    6-16       System Manager Module Address Map                                                                 2020.02.28

                     Register           Offset     Width Acces   Reset Value               Description
                                                           s
           GENERALIO17 on page          0x4C4       32    RW        0x0        can0_rx Mux Selection Register
           6-140

           GENERALIO18 on page          0x4C8       32    RW        0x0        can0_tx Mux Selection Register
           6-141

           MIXED1IO0 on page 6-         0x500       32    RW        0x0        nand_ale Mux Selection Register
           141

           MIXED1IO1 on page 6-         0x504       32    RW        0x0        nand_ce Mux Selection Register
           142

           MIXED1IO2 on page 6-         0x508       32    RW        0x0        nand_cle Mux Selection Register
           143

           MIXED1IO3 on page 6-         0x50C       32    RW        0x0        nand_re Mux Selection Register
           144

           MIXED1IO4 on page 6-         0x510       32    RW        0x0        nand_rb Mux Selection Register
           144

           MIXED1IO5 on page 6-         0x514       32    RW        0x0        nand_dq0 Mux Selection Register
           145

           MIXED1IO6 on page 6-         0x518       32    RW        0x0        nand_dq1 Mux Selection Register
           146

           MIXED1IO7 on page 6-         0x51C       32    RW        0x0        nand_dq2 Mux Selection Register
           147

           MIXED1IO8 on page 6-         0x520       32    RW        0x0        nand_dq3 Mux Selection Register
           147

           MIXED1IO9 on page 6-         0x524       32    RW        0x0        nand_dq4 Mux Selection Register
           148

           MIXED1IO10 on page 6-        0x528       32    RW        0x0        nand_dq5 Mux Selection Register
           149

           MIXED1IO11 on page 6-        0x52C       32    RW        0x0        nand_dq6 Mux Selection Register
           150

           MIXED1IO12 on page 6-        0x530       32    RW        0x0        nand_dq7 Mux Selection Register
           150

           MIXED1IO13 on page 6-        0x534       32    RW        0x0        nand_wp Mux Selection Register
           151

           MIXED1IO14 on page 6-        0x538       32    RW        0x0        nand_we Mux Selection Register
           152

           MIXED1IO15 on page 6-        0x53C       32    RW        0x0        qspi_io0 Mux Selection Register
           153

           MIXED1IO16 on page 6-        0x540       32    RW        0x0        qspi_io1 Mux Selection Register
           153

           MIXED1IO17 on page 6-        0x544       32    RW        0x0        qspi_io2 Mux Selection Register
           154




Altera Corporation                                                                                    System Manager

                                                                                                     Send Feedback
<!-- p.6-17 (pdf 235) -->
cv_5v4
2020.02.28                                                        System Manager Module Address Map         6-17

                   Register          Offset   Width Acces   Reset Value                Description
                                                      s
             MIXED1IO18 on page 6-   0x548     32    RW        0x0        qspi_io3 Mux Selection Register
             155

             MIXED1IO19 on page 6-   0x54C     32    RW        0x0        qspi_ss0 Mux Selection Register
             156

             MIXED1IO20 on page 6-   0x550     32    RW        0x0        qpsi_clk Mux Selection Register
             156

             MIXED1IO21 on page 6-   0x554     32    RW        0x0        qspi_ss1 Mux Selection Register
             157

             GPLINMUX48 on page 6-   0x578     32    RW        0x0        GPIO/LoanIO 48 Input Mux
             158                                                          Selection Register
             GPLINMUX49 on page 6-   0x57C     32    RW        0x0        GPIO/LoanIO 49 Input Mux
             159                                                          Selection Register
             GPLINMUX50 on page 6-   0x580     32    RW        0x0        GPIO/LoanIO 50 Input Mux
             159                                                          Selection Register
             GPLINMUX51 on page 6-   0x584     32    RW        0x0        GPIO/LoanIO 51 Input Mux
             160                                                          Selection Register
             GPLINMUX52 on page 6-   0x588     32    RW        0x0        GPIO/LoanIO 52 Input Mux
             161                                                          Selection Register
             GPLINMUX53 on page 6-   0x58C     32    RW        0x0        GPIO/LoanIO 53 Input Mux
             161                                                          Selection Register
             GPLINMUX54 on page 6-   0x590     32    RW        0x0        GPIO/LoanIO 54 Input Mux
             162                                                          Selection Register
             GPLINMUX55 on page 6-   0x594     32    RW        0x0        GPIO/LoanIO 55 Input Mux
             163                                                          Selection Register
             GPLINMUX56 on page 6-   0x598     32    RW        0x0        GPIO/LoanIO 56 Input Mux
             164                                                          Selection Register
             GPLINMUX57 on page 6-   0x59C     32    RW        0x0        GPIO/LoanIO 57 Input Mux
             164                                                          Selection Register
             GPLINMUX58 on page 6-   0x5A0     32    RW        0x0        GPIO/LoanIO 58 Input Mux
             165                                                          Selection Register
             GPLINMUX59 on page 6-   0x5A4     32    RW        0x0        GPIO/LoanIO 59 Input Mux
             166                                                          Selection Register
             GPLINMUX60 on page 6-   0x5A8     32    RW        0x0        GPIO/LoanIO 60 Input Mux
             167                                                          Selection Register
             GPLINMUX61 on page 6-   0x5AC     32    RW        0x0        GPIO/LoanIO 61 Input Mux
             167                                                          Selection Register
             GPLINMUX62 on page 6-   0x5B0     32    RW        0x0        GPIO/LoanIO 62 Input Mux
             168                                                          Selection Register
             GPLINMUX63 on page 6-   0x5B4     32    RW        0x0        GPIO/LoanIO 63 Input Mux
             169                                                          Selection Register


 System Manager                                                                                 Altera Corporation

         Send Feedback
<!-- p.6-18 (pdf 236) -->
                                                                                                               cv_5v4
    6-18       System Manager Module Address Map                                                            2020.02.28

                     Register           Offset     Width Acces   Reset Value               Description
                                                           s
           GPLINMUX64 on page 6-        0x5B8       32    RW        0x0        GPIO/LoanIO 64 Input Mux
           170                                                                 Selection Register
           GPLINMUX65 on page 6-        0x5BC       32    RW        0x0        GPIO/LoanIO 65 Input Mux
           170                                                                 Selection Register
           GPLINMUX66 on page 6-        0x5C0       32    RW        0x0        GPIO/LoanIO 66 Input Mux
           171                                                                 Selection Register
           GPLINMUX67 on page 6-        0x5C4       32    RW        0x0        GPIO/LoanIO 67 Input Mux
           172                                                                 Selection Register
           GPLINMUX68 on page 6-        0x5C8       32    RW        0x0        GPIO/LoanIO 68 Input Mux
           173                                                                 Selection Register
           GPLINMUX69 on page 6-        0x5CC       32    RW        0x0        GPIO/LoanIO 69 Input Mux
           173                                                                 Selection Register
           GPLINMUX70 on page 6-        0x5D0       32    RW        0x0        GPIO/LoanIO 70 Input Mux
           174                                                                 Selection Register
           GPLMUX0 on page 6-175        0x5D4       32    RW        0x0        GPIO/LoanIO 0 Output/Output
                                                                               Enable Mux Selection Register
           GPLMUX1 on page 6-176        0x5D8       32    RW        0x0        GPIO/LoanIO 1 Output/Output
                                                                               Enable Mux Selection Register
           GPLMUX2 on page 6-177        0x5DC       32    RW        0x0        GPIO/LoanIO 2 Output/Output
                                                                               Enable Mux Selection Register
           GPLMUX3 on page 6-177        0x5E0       32    RW        0x0        GPIO/LoanIO 3 Output/Output
                                                                               Enable Mux Selection Register
           GPLMUX4 on page 6-178        0x5E4       32    RW        0x0        GPIO/LoanIO 4 Output/Output
                                                                               Enable Mux Selection Register
           GPLMUX5 on page 6-179        0x5E8       32    RW        0x0        GPIO/LoanIO 5 Output/Output
                                                                               Enable Mux Selection Register
           GPLMUX6 on page 6-180        0x5EC       32    RW        0x0        GPIO/LoanIO 6 Output/Output
                                                                               Enable Mux Selection Register
           GPLMUX7 on page 6-181        0x5F0       32    RW        0x0        GPIO/LoanIO 7 Output/Output
                                                                               Enable Mux Selection Register
           GPLMUX8 on page 6-181        0x5F4       32    RW        0x0        GPIO/LoanIO 8 Output/Output
                                                                               Enable Mux Selection Register
           GPLMUX9 on page 6-182        0x5F8       32    RW        0x0        GPIO/LoanIO 9 Output/Output
                                                                               Enable Mux Selection Register
           GPLMUX10 on page 6-          0x5FC       32    RW        0x0        GPIO/LoanIO 10 Output/Output
           183                                                                 Enable Mux Selection Register
           GPLMUX11 on page 6-          0x600       32    RW        0x0        GPIO/LoanIO 11 Output/Output
           184                                                                 Enable Mux Selection Register
           GPLMUX12 on page 6-          0x604       32    RW        0x0        GPIO/LoanIO 12 Output/Output
           185                                                                 Enable Mux Selection Register



Altera Corporation                                                                                   System Manager

                                                                                                    Send Feedback
<!-- p.6-19 (pdf 237) -->
cv_5v4
2020.02.28                                                      System Manager Module Address Map      6-19

                   Register        Offset   Width Acces   Reset Value               Description
                                                    s
             GPLMUX13 on page 6-   0x608     32    RW        0x0        GPIO/LoanIO 13 Output/Output
             185                                                        Enable Mux Selection Register
             GPLMUX14 on page 6-   0x60C     32    RW        0x0        GPIO/LoanIO 14 Output/Output
             186                                                        Enable Mux Selection Register
             GPLMUX15 on page 6-   0x610     32    RW        0x0        GPIO/LoanIO 15 Output/Output
             187                                                        Enable Mux Selection Register
             GPLMUX16 on page 6-   0x614     32    RW        0x0        GPIO/LoanIO 16 Output/Output
             188                                                        Enable Mux Selection Register
             GPLMUX17 on page 6-   0x618     32    RW        0x0        GPIO/LoanIO 17 Output/Output
             189                                                        Enable Mux Selection Register
             GPLMUX18 on page 6-   0x61C     32    RW        0x0        GPIO/LoanIO 18 Output/Output
             189                                                        Enable Mux Selection Register
             GPLMUX19 on page 6-   0x620     32    RW        0x0        GPIO/LoanIO 19 Output/Output
             190                                                        Enable Mux Selection Register
             GPLMUX20 on page 6-   0x624     32    RW        0x0        GPIO/LoanIO 20 Output/Output
             191                                                        Enable Mux Selection Register
             GPLMUX21 on page 6-   0x628     32    RW        0x0        GPIO/LoanIO 21 Output/Output
             192                                                        Enable Mux Selection Register
             GPLMUX22 on page 6-   0x62C     32    RW        0x0        GPIO/LoanIO 22 Output/Output
             193                                                        Enable Mux Selection Register
             GPLMUX23 on page 6-   0x630     32    RW        0x0        GPIO/LoanIO 23 Output/Output
             193                                                        Enable Mux Selection Register
             GPLMUX24 on page 6-   0x634     32    RW        0x0        GPIO/LoanIO 24 Output/Output
             194                                                        Enable Mux Selection Register
             GPLMUX25 on page 6-   0x638     32    RW        0x0        GPIO/LoanIO 25 Output/Output
             195                                                        Enable Mux Selection Register
             GPLMUX26 on page 6-   0x63C     32    RW        0x0        GPIO/LoanIO 26 Output/Output
             196                                                        Enable Mux Selection Register
             GPLMUX27 on page 6-   0x640     32    RW        0x0        GPIO/LoanIO 27 Output/Output
             197                                                        Enable Mux Selection Register
             GPLMUX28 on page 6-   0x644     32    RW        0x0        GPIO/LoanIO 28 Output/Output
             197                                                        Enable Mux Selection Register
             GPLMUX29 on page 6-   0x648     32    RW        0x0        GPIO/LoanIO 29 Output/Output
             198                                                        Enable Mux Selection Register
             GPLMUX30 on page 6-   0x64C     32    RW        0x0        GPIO/LoanIO 30 Output/Output
             199                                                        Enable Mux Selection Register
             GPLMUX31 on page 6-   0x650     32    RW        0x0        GPIO/LoanIO 31 Output/Output
             200                                                        Enable Mux Selection Register
             GPLMUX32 on page 6-   0x654     32    RW        0x0        GPIO/LoanIO 32 Output/Output
             201                                                        Enable Mux Selection Register


 System Manager                                                                              Altera Corporation

         Send Feedback
<!-- p.6-20 (pdf 238) -->
                                                                                                              cv_5v4
    6-20       System Manager Module Address Map                                                           2020.02.28

                     Register           Offset     Width Acces   Reset Value              Description
                                                           s
           GPLMUX33 on page 6-          0x658       32    RW        0x0        GPIO/LoanIO 33 Output/Output
           201                                                                 Enable Mux Selection Register
           GPLMUX34 on page 6-          0x65C       32    RW        0x0        GPIO/LoanIO 34 Output/Output
           202                                                                 Enable Mux Selection Register
           GPLMUX35 on page 6-          0x660       32    RW        0x0        GPIO/LoanIO 35 Output/Output
           203                                                                 Enable Mux Selection Register
           GPLMUX36 on page 6-          0x664       32    RW        0x0        GPIO/LoanIO 36 Output/Output
           204                                                                 Enable Mux Selection Register
           GPLMUX37 on page 6-          0x668       32    RW        0x0        GPIO/LoanIO 37 Output/Output
           205                                                                 Enable Mux Selection Register
           GPLMUX38 on page 6-          0x66C       32    RW        0x0        GPIO/LoanIO 38 Output/Output
           205                                                                 Enable Mux Selection Register
           GPLMUX39 on page 6-          0x670       32    RW        0x0        GPIO/LoanIO 39 Output/Output
           206                                                                 Enable Mux Selection Register
           GPLMUX40 on page 6-          0x674       32    RW        0x0        GPIO/LoanIO 40 Output/Output
           207                                                                 Enable Mux Selection Register
           GPLMUX41 on page 6-          0x678       32    RW        0x0        GPIO/LoanIO 41 Output/Output
           208                                                                 Enable Mux Selection Register
           GPLMUX42 on page 6-          0x67C       32    RW        0x0        GPIO/LoanIO 42 Output/Output
           209                                                                 Enable Mux Selection Register
           GPLMUX43 on page 6-          0x680       32    RW        0x0        GPIO/LoanIO 43 Output/Output
           209                                                                 Enable Mux Selection Register
           GPLMUX44 on page 6-          0x684       32    RW        0x0        GPIO/LoanIO 44 Output/Output
           210                                                                 Enable Mux Selection Register
           GPLMUX45 on page 6-          0x688       32    RW        0x0        GPIO/LoanIO 45 Output/Output
           211                                                                 Enable Mux Selection Register
           GPLMUX46 on page 6-          0x68C       32    RW        0x0        GPIO/LoanIO 46 Output/Output
           212                                                                 Enable Mux Selection Register
           GPLMUX47 on page 6-          0x690       32    RW        0x0        GPIO/LoanIO 47 Output/Output
           213                                                                 Enable Mux Selection Register
           GPLMUX48 on page 6-          0x694       32    RW        0x0        GPIO/LoanIO 48 Output/Output
           213                                                                 Enable Mux Selection Register
           GPLMUX49 on page 6-          0x698       32    RW        0x0        GPIO/LoanIO 49 Output/Output
           214                                                                 Enable Mux Selection Register
           GPLMUX50 on page 6-          0x69C       32    RW        0x0        GPIO/LoanIO 50 Output/Output
           215                                                                 Enable Mux Selection Register
           GPLMUX51 on page 6-          0x6A0       32    RW        0x0        GPIO/LoanIO 51 Output/Output
           216                                                                 Enable Mux Selection Register
           GPLMUX52 on page 6-          0x6A4       32    RW        0x0        GPIO/LoanIO 52 Output/Output
           217                                                                 Enable Mux Selection Register



Altera Corporation                                                                                  System Manager

                                                                                                   Send Feedback
<!-- p.6-21 (pdf 239) -->
cv_5v4
2020.02.28                                                        System Manager Module Address Map         6-21

                   Register          Offset   Width Acces   Reset Value                Description
                                                      s
             GPLMUX53 on page 6-     0x6A8     32    RW        0x0        GPIO/LoanIO 53 Output/Output
             217                                                          Enable Mux Selection Register
             GPLMUX54 on page 6-     0x6AC     32    RW        0x0        GPIO/LoanIO 54 Output/Output
             218                                                          Enable Mux Selection Register
             GPLMUX55 on page 6-     0x6B0     32    RW        0x0        GPIO/LoanIO 55 Output/Output
             219                                                          Enable Mux Selection Register
             GPLMUX56 on page 6-     0x6B4     32    RW        0x0        GPIO/LoanIO 56 Output/Output
             220                                                          Enable Mux Selection Register
             GPLMUX57 on page 6-     0x6B8     32    RW        0x0        GPIO/LoanIO 57 Output/Output
             221                                                          Enable Mux Selection Register
             GPLMUX58 on page 6-     0x6BC     32    RW        0x0        GPIO/LoanIO 58 Output/Output
             221                                                          Enable Mux Selection Register
             GPLMUX59 on page 6-     0x6C0     32    RW        0x0        GPIO/LoanIO 59 Output/Output
             222                                                          Enable Mux Selection Register
             GPLMUX60 on page 6-     0x6C4     32    RW        0x0        GPIO/LoanIO 60 Output/Output
             223                                                          Enable Mux Selection Register
             GPLMUX61 on page 6-     0x6C8     32    RW        0x0        GPIO/LoanIO 61 Output/Output
             224                                                          Enable Mux Selection Register
             GPLMUX62 on page 6-     0x6CC     32    RW        0x0        GPIO/LoanIO 62 Output/Output
             225                                                          Enable Mux Selection Register
             GPLMUX63 on page 6-     0x6D0     32    RW        0x0        GPIO/LoanIO 63 Output/Output
             225                                                          Enable Mux Selection Register
             GPLMUX64 on page 6-     0x6D4     32    RW        0x0        GPIO/LoanIO 64 Output/Output
             226                                                          Enable Mux Selection Register
             GPLMUX65 on page 6-     0x6D8     32    RW        0x0        GPIO/LoanIO 65 Output/Output
             227                                                          Enable Mux Selection Register
             GPLMUX66 on page 6-     0x6DC     32    RW        0x0        GPIO/LoanIO 66 Output/Output
             228                                                          Enable Mux Selection Register
             GPLMUX67 on page 6-     0x6E0     32    RW        0x0        GPIO/LoanIO 67 Output/Output
             229                                                          Enable Mux Selection Register
             GPLMUX68 on page 6-     0x6E4     32    RW        0x0        GPIO/LoanIO 68 Output/Output
             229                                                          Enable Mux Selection Register
             GPLMUX69 on page 6-     0x6E8     32    RW        0x0        GPIO/LoanIO 69 Output/Output
             230                                                          Enable Mux Selection Register
             GPLMUX70 on page 6-     0x6EC     32    RW        0x0        GPIO/LoanIO 70 Output/Output
             231                                                          Enable Mux Selection Register
             UART0USEFPGA on page    0x6F4     32    RW        0x0        Select source for UART0 signals
             6-232                                                        (HPS Pins or FPGA Interface)
             RGMII1USEFPGA on page   0x6F8     32    RW        0x0        Select source for RGMII1 signals
             6-232                                                        (HPS Pins or FPGA Interface)


 System Manager                                                                                 Altera Corporation

         Send Feedback
<!-- p.6-22 (pdf 240) -->
                                                                                                                      cv_5v4
    6-22       siliconid1                                                                                          2020.02.28

                     Register            Offset    Width Acces     Reset Value                Description
                                                           s
           SPIS0USEFPGA on page          0x6FC      32     RW         0x0        Select source for SPIS0 signals
           6-233                                                                 (HPS Pins or FPGA Interface)
           CAN0USEFPGA on page           0x700      32     RW         0x0        Select source for CAN0 signals
           6-234                                                                 (HPS Pins or FPGA Interface)
           I2C0USEFPGA on page           0x704      32     RW         0x0        Select source for I2C0 signals
           6-235                                                                 (HPS Pins or FPGA Interface)
           SDMMCUSEFPGA on page          0x708      32     RW         0x0        Select source for SDMMC signals
           6-235                                                                 (HPS Pins or FPGA Interface)
           QSPIUSEFPGA on page           0x70C      32     RW         0x0        Select source for QSPI signals
           6-236                                                                 (HPS Pins or FPGA Interface)
           SPIS1USEFPGA on page          0x710      32     RW         0x0        Select source for SPIS1 signals
           6-237                                                                 (HPS Pins or FPGA Interface)
           RGMII0USEFPGA on page         0x714      32     RW         0x0        Select source for RGMII0 signals
           6-237                                                                 (HPS Pins or FPGA Interface)
           UART1USEFPGA on page          0x718      32     RW         0x0        Select source for UART1 signals
           6-238                                                                 (HPS Pins or FPGA Interface)
           CAN1USEFPGA on page           0x71C      32     RW         0x0        Select source for CAN1 signals
           6-239                                                                 (HPS Pins or FPGA Interface)
           I2C3USEFPGA on page           0x724      32     RW         0x0        Select source for I2C3 signals
           6-240                                                                 (HPS Pins or FPGA Interface)
           I2C2USEFPGA on page           0x728      32     RW         0x0        Select source for I2C2 signals
           6-240                                                                 (HPS Pins or FPGA Interface)
           I2C1USEFPGA on page           0x72C      32     RW         0x0        Select source for I2C1 signals
           6-241                                                                 (HPS Pins or FPGA Interface)
           SPIM1USEFPGA on page          0x730      32     RW         0x0        Select source for SPIM1 signals
           6-242                                                                 (HPS Pins or FPGA Interface)
           SPIM0USEFPGA on page          0x738      32     RW         0x0        Select source for SPIM0 signals
           6-242                                                                 (HPS Pins or FPGA Interface)


      siliconid1
               Specifies Silicon ID and revision number.


                      Module Instance                           Base Address                     Register Address
           sysmgr                                 0xFFD08000                                0xFFD08000


               Offset: 0x0
               Access: RO




Altera Corporation                                                                                       System Manager

                                                                                                         Send Feedback
<!-- p.6-23 (pdf 241) -->
cv_5v4
2020.02.28                                                                                                          siliconid2       6-23

                                                                      Bit Fields

             31        30        29      28   27   26       25        24         23     22     21    20      19     18         17     16

                                                                           id
                                                                       RO 0x0

             15        14        13      12   11   10       9         8          7       6      5    4        3     2          1      0

                                                                           rev
                                                                       RO 0x1



             siliconid1 Fields

             Bit                      Name                                       Description                             Access     Reset
         31:16        id                           Silicon ID                                                             RO         0x0

                                                   Value                              Description
                                                   0x0      HPS in Cyclone V and Arria V SoC FPGA
                                                            devices

         15:0         rev                          Silicon revision number.                                               RO         0x1

                                                    Value                             Description
                                                   0x1          First silicon
                                                   0x2          Silicon with L2 ECC fix
                                                   0x3          Silicon with HPS PLL (warm reset) fix



      siliconid2
                   Reserved for future use.


                        Module Instance                            Base Address                             Register Address
             sysmgr                                      0xFFD08000                            0xFFD08004


                   Offset: 0x4
                   Access: RO




 System Manager                                                                                                            Altera Corporation

         Send Feedback
<!-- p.6-24 (pdf 242) -->
                                                                                                                                        cv_5v4
    6-24          wddbg                                                                                                              2020.02.28

                                                                   Bit Fields

            31        30       29      28   27    26        25     24         23    22      21    20      19     18         17        16

                                                                        rsv
                                                                    RO 0x0

            15        14       13      12   11    10        9      8          7     6        5    4        3     2          1         0

                                                                        rsv
                                                                    RO 0x0



            siliconid2 Fields

            Bit                     Name                                      Description                             Access        Reset
           31:0      rsv                          Reserved for future use.                                             RO            0x0



      wddbg
                  Controls the behavior of the L4 watchdogs when the CPUs are in debug mode. These control registers are
                  used to drive the pause input signal of the L4 watchdogs. Note that the watchdogs built into the MPU
                  automatically are paused when their associated CPU enters debug mode. Only reset by a cold reset.


                       Module Instance                           Base Address                            Register Address
            sysmgr                                     0xFFD08000                           0xFFD08010


                  Offset: 0x10
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                   Bit Fields

            31        30       29      28   27    26        25     24         23    22      21    20      19     18         17        16

                                                                   Reserved

            15        14       13      12   11    10        9      8          7     6        5    4        3     2          1         0

                                                 Reserved                                                  mode_1                mode_0
                                                                                                           RW 0x3                RW 0x3




Altera Corporation                                                                                                       System Manager

                                                                                                                         Send Feedback
<!-- p.6-25 (pdf 243) -->
cv_5v4
2020.02.28                                                                                                  bootinfo      6-25

             wddbg Fields

             Bit                  Name                                  Description                          Access     Reset
             3:2     mode_1                      Controls behavior of L4 watchdog when CPUs in                 RW        0x3
                                                 debug mode. Field array index matches L4 watchdog
                                                 index.

                                                  Value                    Description
                                                  0x0     Continue normal operation ignoring debug
                                                          mode of CPUs
                                                  0x1     Pause normal operation only if CPU0 is in
                                                          debug mode
                                                  0x2     Pause normal operation only if CPU1 is in
                                                          debug mode
                                                  0x3     Pause normal operation if CPU0 or CPU1 is
                                                          in debug mode

             1:0     mode_0                      Controls behavior of L4 watchdog when CPUs in                 RW        0x3
                                                 debug mode. Field array index matches L4 watchdog
                                                 index.

                                                  Value                    Description
                                                  0x0     Continue normal operation ignoring debug
                                                          mode of CPUs
                                                  0x1     Pause normal operation only if CPU0 is in
                                                          debug mode
                                                  0x2     Pause normal operation only if CPU1 is in
                                                          debug mode
                                                  0x3     Pause normal operation if CPU0 or CPU1 is
                                                          in debug mode



      bootinfo
                   Provides access to boot configuration information.


                        Module Instance                       Base Address                         Register Address
             sysmgr                                     0xFFD08000                    0xFFD08014


                   Offset: 0x14
                   Access: RO
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

 System Manager                                                                                                 Altera Corporation

         Send Feedback
<!-- p.6-26 (pdf 244) -->
                                                                                                                                      cv_5v4
    6-26         bootinfo                                                                                                          2020.02.28

                                                                   Bit Fields

           31         30     29        28   27   26      25    24          23     22      21   20          19   18         17       16

                                                               Reserved

           15         14     13        12   11   10      9      8           7      6      5    4           3    2          1        0

                            Reserved                     pincsel                pinbsel             csel                   bsel
                                                          RO 0x0                RO 0x0          RO 0x0                  RO 0x0



           bootinfo Fields

           Bit                    Name                                      Description                              Access       Reset
           9:8       pincsel                     Specifies the sampled value of the HPS CSEL pins.                    RO           0x0
                                                 The value of HPS CSEL pins are sampled upon
                                                 deassertion of cold reset.

           7:5       pinbsel                     Specifies the sampled value of the HPS BSEL pins. The                RO           0x0
                                                 value of HPS BSEL pins are sampled upon deassertion
                                                 of cold reset.

           4:3       csel                        The clock select field specifies clock information for               RO           0x0
                                                 booting. The clock select encoding is a function of the
                                                 CSEL value. The clock select field is read by the Boot
                                                 ROM code on a cold or warm reset when booting
                                                 from a flash device to get information about how to
                                                 setup the HPS clocking to boot from the specified
                                                 clock device. The encoding of the clock select field is
                                                 specified by the enum associated with this field. The
                                                 HPS CSEL pins value are sampled upon deassertion
                                                 of cold reset.

                                                 Value                          Description
                                                 0x0     QSPI device clock is osc1_clk divided by 4,
                                                         SD/MMC device clock is osc1_clk divided by
                                                         4, NAND device operation is osc1_clk
                                                         divided by 25
                                                 0x1     QSPI device clock is osc1_clk divided by 2,
                                                         SD/MMC device clock is osc1_clk divided by
                                                         1, NAND device operation is osc1_clk
                                                         multiplied by 20/25
                                                 0x2     QSPI device clock is osc1_clk divided by 1,
                                                         SD/MMC device clock is osc1_clk divided by
                                                         2, NAND device operation is osc1_clk
                                                         multiplied by 10/25
                                                 0x3     QSPI device clock is osc1_clk multiplied by 2,
                                                         SD/MMC device clock is osc1_clk divided by
                                                         4, NAND device operation is osc1_clk
                                                         multiplied by 5/25



Altera Corporation                                                                                                      System Manager

                                                                                                                        Send Feedback
<!-- p.6-27 (pdf 245) -->
cv_5v4
2020.02.28                                                                                                           hpsinfo       6-27

             Bit                     Name                                    Description                             Access      Reset
             2:0     bsel                         The boot select field specifies the boot source. It is               RO          0x0
                                                  read by the Boot ROM code on a cold or warm reset
                                                  to determine the boot source. The HPS BSEL pins
                                                  value are sampled upon deassertion of cold reset.

                                                   Value                         Description
                                                  0x0          Reserved
                                                  0x1          FPGA (HPS2FPGA Bridge)
                                                  0x2          NAND Flash (1.8v)
                                                  0x3          NAND Flash (3.0v)
                                                  0x4          SD/MMC External Transceiver (1.8v)
                                                  0x5          SD/MMC Internal Transceiver (3.0v)
                                                  0x6          QSPI Flash (1.8v)
                                                  0x7          QSPI Flash (3.0v)



      hpsinfo
                   Provides information about the HPS capabilities.


                        Module Instance                          Base Address                           Register Address
             sysmgr                                     0xFFD08000                         0xFFD08018


                   Offset: 0x18
                   Access: RO
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                    Bit Fields

             31        30       29      28   27   26       25       24      23     22      21    20      19     18          17      16

                                                                    Reserved

             15        14       13      12   11   10       9        8        7     6        5    4        3     2           1       0

                                                        Reserved                                                        can      dualcore
                                                                                                                         RO      RO 0x0
                                                                                                                        0x0




 System Manager                                                                                                         Altera Corporation

         Send Feedback
<!-- p.6-28 (pdf 246) -->
                                                                                                                                     cv_5v4
    6-28         parityinj                                                                                                        2020.02.28

           hpsinfo Fields

           Bit                     Name                                      Description                             Access     Reset
           1         can                        Indicates if CAN0 and CAN1 controllers are available                  RO          0x0
                                                or not.

                                                  Value                          Description
                                                 0x0           CAN0 and CAN1 are not available.
                                                 0x1           CAN0 and CAN1 are available.

           0         dualcore                   Indicates if CPU1 is available in MPU or not.                         RO          0x0

                                                 Value                           Description
                                                 0x0      Not dual-core (only CPU0 available).
                                                 0x1      Is dual-core (CPU0 and CPU1 both available)
                                                          .



      parityinj
                 Inject parity failures into the parity-protected RAMs in the MPU. Allows software to test the parity failure
                 interrupt handler. The field array index corresponds to the CPU index. All fields are reset by a cold or
                 warm reset.


                       Module Instance                           Base Address                           Register Address
           sysmgr                                      0xFFD08000                          0xFFD0801C


                 Offset: 0x1C
                 Access: RW
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.

                                                                    Bit Fields

           31         30      29      28   27    26       25       24       23     22      21    20      19     18         17      16

                                                                   Reserved

           15         14      13      12   11    10       9        8         7      6       5    4        3     2          1       0

        btac_1       btac_ ghb_1 ghb_0 ictag ictag icdat icdat maint maint dcout dcout dctag dctag dcdat                        dcdata_0
                        0                _1    _0   a_1   a_0   lb_1 lb_0 er_1 er_0      _1    _0   a_1
        RW 0x0               RW    RW                                                                                           RW 0x0
                       RW   0x0   0x0    RW    RW    RW    RW     RW   RW    RW    RW    RW    RW    RW
                      0x0               0x0   0x0   0x0   0x0    0x0  0x0   0x0   0x0   0x0   0x0   0x0




Altera Corporation                                                                                                      System Manager

                                                                                                                        Send Feedback
<!-- p.6-29 (pdf 247) -->
cv_5v4
2020.02.28                                                                                      parityinj     6-29

             parityinj Fields

             Bit                Name                         Description                        Access      Reset
             15     btac_1             If 1, injecting parity error to BTAC RAM.The field          RW        0x0
                                       array index corresponds to the CPU index.

             14     btac_0             If 1, injecting parity error to BTAC RAM.The field          RW        0x0
                                       array index corresponds to the CPU index.

             13     ghb_1              If 1, injecting parity error to GHB RAM.The field           RW        0x0
                                       array index corresponds to the CPU index.

             12     ghb_0              If 1, injecting parity error to GHB RAM.The field           RW        0x0
                                       array index corresponds to the CPU index.

             11     ictag_1            If 1, injecting parity error to Instruction Cache Tag       RW        0x0
                                       RAM.The field array index corresponds to the CPU
                                       index.

             10     ictag_0            If 1, injecting parity error to Instruction Cache Tag       RW        0x0
                                       RAM.The field array index corresponds to the CPU
                                       index.

             9      icdata_1           If 1, injecting parity error to Instruction Cache Data      RW        0x0
                                       RAM.The field array index corresponds to the CPU
                                       index.

             8      icdata_0           If 1, injecting parity error to Instruction Cache Data      RW        0x0
                                       RAM.The field array index corresponds to the CPU
                                       index.

             7      maintlb_1          If 1, injecting parity error to Main TLB RAM.The field      RW        0x0
                                       array index corresponds to the CPU index.

             6      maintlb_0          If 1, injecting parity error to Main TLB RAM.The field      RW        0x0
                                       array index corresponds to the CPU index.

             5      dcouter_1          If 1, injecting parity error to Data Cache Outer            RW        0x0
                                       RAM.The field array index corresponds to the CPU
                                       index.

             4      dcouter_0          If 1, injecting parity error to Data Cache Outer            RW        0x0
                                       RAM.The field array index corresponds to the CPU
                                       index.

             3      dctag_1            If 1, injecting parity error to Data Cache Tag              RW        0x0
                                       RAM.The field array index corresponds to the CPU
                                       index.




 System Manager                                                                                     Altera Corporation

         Send Feedback
<!-- p.6-30 (pdf 248) -->
                                                                                                                          cv_5v4
    6-30         FPGA Interface Group Register Descriptions                                                            2020.02.28

           Bit                  Name                                  Description                          Access     Reset
           2         dctag_0                      If 1, injecting parity error to Data Cache Tag             RW        0x0
                                                  RAM.The field array index corresponds to the CPU
                                                  index.

           1         dcdata_1                     If 1, injecting parity error to Data Cache Data            RW        0x0
                                                  RAM.The field array index corresponds to the CPU
                                                  index.

           0         dcdata_0                     If 1, injecting parity error to Data Cache Data            RW        0x0
                                                  RAM.The field array index corresponds to the CPU
                                                  index.


      FPGA Interface Group Register Descriptions
                 Registers used to enable/disable interfaces between the FPGA and HPS. Required for either of the
                 following situations: (1) Interfaces that cannot be disabled by putting an HPS module associated with the
                 interface into reset; or (2) HPS modules that accept signals from the FPGA fabric and those signals might
                 interfere with the normal operation of the module. All registers are only reset by a cold reset (ignore warm
                 reset).
                 Offset: 0x20

                 gbl on page 6-30
                 Used to disable all interfaces between the FPGA and HPS.
                 indiv on page 6-31
                 Used to disable individual interfaces between the FPGA and HPS.
                 module on page 6-34
                 Used to disable signals from the FPGA fabric to individual HPS modules.

           gbl
                 Used to disable all interfaces between the FPGA and HPS.


                      Module Instance                         Base Address                       Register Address
           sysmgr                                      0xFFD08000                   0xFFD08020


                 Offset: 0x20
                 Access: RW
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.




Altera Corporation                                                                                             System Manager

                                                                                                               Send Feedback
<!-- p.6-31 (pdf 249) -->
cv_5v4
2020.02.28                                                                                                            indiv      6-31

                                                                   Bit Fields

             31        30       29      28   27   26      25       24      23     22      21   20       19     18         17      16

                                                                   Reserved

             15        14       13      12   11   10      9        8        7      6      5    4         3     2          1       0

                                                              Reserved                                                          intf
                                                                                                                               RW 0x1



             gbl Fields

             Bit                     Name                                   Description                             Access     Reset
             0       intf                         Used to disable all interfaces between the FPGA and                RW         0x1
                                                  HPS. Software must ensure that all interfaces between
                                                  the FPGA and HPS are inactive before disabling
                                                  them.

                                                  Value                         Description
                                                  0x0     All interfaces between FPGA and HPS are
                                                          disabled.
                                                  0x1     Interfaces between FPGA and HPS are not all
                                                          disabled. Interfaces can be indivdually
                                                          disabled by putting the HPS module
                                                          associated with the interface in reset using
                                                          registers in the Reset Manager or by using
                                                          registers in this register group of the System
                                                          Manager for interfaces without an associated
                                                          module.



             indiv
                 Used to disable individual interfaces between the FPGA and HPS.


                   Module Instance                     Base Address                                 Register Address
             sysmgr                          0xFFD08000                           0xFFD08024


                   Offset: 0x24
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.




 System Manager                                                                                                        Altera Corporation

         Send Feedback
<!-- p.6-32 (pdf 250) -->
                                                                                                                                   cv_5v4
    6-32           indiv                                                                                                        2020.02.28

                                                                        Bit Fields

        31          30        29      28    27   26       25       24         23       22     21    20   19   18         17      16

                                                                        Reserved

        15          14        13      12    11   10       9         8          7        6     5     4    3    2          1       0

                                      Reserved                             cross stmev Reser trace bscan confi jtage rstreqint
                                                                           trigi entin  ved   intf  intf gioin nintf      f
                                                                            ntf    tf                      tf
                                                                                                RW    RW         RW    RW 0x1
                                                                             RW    RW          0x1   0x1   RW   0x1
                                                                            0x1   0x1                     0x1



               indiv Fields

        Bit                        Name                                        Description                         Access      Reset
           7      crosstrigintf                  Used to disable the FPGA Fabric from sending triggers              RW          0x1
                                                 to HPS debug logic. Note that this doesn't prevent the
                                                 HPS debug logic from sending triggers to the FPGA
                                                 Fabric.

                                                  Value                               Description
                                                 0x0           FPGA Fabric cannot send triggers.
                                                 0x1           FPGA Fabric can send triggers.

           6      stmeventintf                   Used to disable the STM event interface. This interface            RW          0x1
                                                 allows logic in the FPGA fabric to trigger events to the
                                                 STM debug module in the HPS.

                                                 Value                               Description
                                                 0x0      STM event interface is disabled. Logic in the
                                                          FPGA fabric cannot trigger STM events.
                                                 0x1      STM event interface is enabled. Logic in the
                                                          FPGA fabric can trigger STM events.

           4      traceintf                      Used to disable the trace interface. This interface allows         RW          0x1
                                                 the HPS debug logic to send trace data to logic in the
                                                 FPGA fabric.

                                                 Value                               Description
                                                 0x0      Trace interface is disabled. HPS debug logic
                                                          cannot send trace data to the FPGA fabric.
                                                 0x1      Trace interface is enabled. Other registers in
                                                          the HPS debug logic must be programmmed to
                                                          actually send trace data to the FPGA fabric.




Altera Corporation                                                                                                       System Manager

                                                                                                                      Send Feedback
<!-- p.6-33 (pdf 251) -->
cv_5v4
2020.02.28                                                                                      indiv      6-33

         Bit             Name                           Description                           Access     Reset
         3     bscanintf        Used to disable the boundary-scan interface. This              RW         0x1
                                interface allows the FPGA JTAG TAP controller to
                                execute boundary-scan instructions such as SAMPLE/
                                PRELOAD, EXTEST, and HIGHZ. The boundary-scan
                                interface must be enabled before attempting to send the
                                boundary-scan instructions to the FPGA JTAG TAP
                                controller.

                                Value                      Description
                                0x0     Boundary-scan interface is disabled. Execution
                                        of boundary-scan instructions in the FPGA
                                        JTAG TAP controller is unsupported and
                                        produces undefined results.
                                0x1     Boundary-scan interface is enabled. Execution
                                        of the boundary-scan instructions in the FPGA
                                        JTAG TAP controller is supported.

         2     configiointf     Used to disable the CONFIG_IO interface. This                  RW         0x1
                                interface allows the FPGA JTAG TAP controller to
                                execute the CONFIG_IO instruction and configure all
                                device I/Os (FPGA and HPS). This is typically done
                                before executing boundary-scan instructions. The
                                CONFIG_IO interface must be enabled before
                                attempting to send the CONFIG_IO instruction to the
                                FPGA JTAG TAP controller.

                                Value                      Description
                                0x0     CONFIG_IO interface is disabled. Execution of
                                        the CONFIG_IO instruction in the FPGA
                                        JTAG TAP controller is unsupported and
                                        produces undefined results.
                                0x1     CONFIG_IO interface is enabled. Execution of
                                        the CONFIG_IO instruction in the FPGA
                                        JTAG TAP controller is supported.

         1     jtagenintf       Used to disable the JTAG enable interface (the                 RW         0x1
                                fpgajtagen bit in the ctrl register). This interface allows
                                logic in the FPGA fabric to disable the HPS JTAG
                                operation.

                                Value                      Description
                                0x0     Disables the fpgajtagen bit found in the ctrl
                                        register.
                                0x1     Enables the fpgajtagen bit found in the ctrl
                                        register.




 System Manager                                                                                  Altera Corporation

         Send Feedback
<!-- p.6-34 (pdf 252) -->
                                                                                                                                      cv_5v4
    6-34           module                                                                                                          2020.02.28

        Bit                      Name                                       Description                               Access      Reset
           0      rstreqintf                    Used to disable the reset request interface. This                      RW          0x1
                                                interface allows logic in the FPGA fabric to request
                                                HPS resets. This field disables the following reset
                                                request signals from the FPGA fabric to HPS:[list]
                                                [*]f2h_cold_rst_req_n - Triggers a cold reset of the
                                                HPS[*]f2h_warm_rst_req_n - Triggers a warm reset of
                                                the HPS[*]f2h_dbg_rst_req_n - Triggers a debug reset
                                                of the HPS[/list]

                                                 Value                            Description
                                                 0x0     Reset request interface is disabled. Logic in the
                                                         FPGA fabric cannot reset the HPS.
                                                 0x1     Reset request interface is enabled. Logic in the
                                                         FPGA fabric can reset the HPS.



               module
                 Used to disable signals from the FPGA fabric to individual HPS modules.


                  Module Instance                      Base Address                                    Register Address
               sysmgr                         0xFFD08000                             0xFFD08028


                  Offset: 0x28
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                     Bit Fields

        31          30      29      28   27      26      25     24         23       22     21     20      19     18         17      16

                                                                     Reserved

        15          14      13      12   11      10      9      8           7        6     5      4        3      2         1       0

                                         Reserved                                         sdmmc Reser emac_ emac_ spim_           spim_0
                                                                                                 ved     1     0     1
                                                                                            RW                                    RW 0x0
                                                                                           0x0          RW    RW    RW
                                                                                                       0x0   0x0   0x0




Altera Corporation                                                                                                          System Manager

                                                                                                                          Send Feedback
<!-- p.6-35 (pdf 253) -->
cv_5v4
2020.02.28                                                                             module       6-35

             module Fields

         Bit             Name                         Description                      Access     Reset
         5      sdmmc           Used to disable signals from the FPGA fabric to the     RW         0x0
                                HPS SD/MMC controller module.

                                Value                    Description
                                0x0     Disable signals from FPGA fabric to HPS SD/
                                        MMC controller module interface.
                                0x1     Enable signals from FPGA fabric to HPS SD/
                                        MMC controller module interface.

         3      emac_1          Used to disable signals from the FPGA fabric to the     RW         0x0
                                HPS EMAC1 module.

                                Value                    Description
                                0x0     Disable signals from FPGA fabric to HPS
                                        EMAC1 module interface.
                                0x1     Enable signals from FPGA fabric to HPS
                                        EMAC1 module interface.

         2      emac_0          Used to disable signals from the FPGA fabric to the     RW         0x0
                                HPS EMAC0 module.

                                Value                    Description
                                0x0     Disable signals from FPGA fabric to HPS
                                        EMAC0 module interface.
                                0x1     Enable signals from FPGA fabric to HPS
                                        EMAC0 module interface.

         1      spim_1          Used to disable signals from the FPGA fabric to the     RW         0x0
                                HPS SPIM1 module.
                                The array index corresponds to the SPI master module
                                instance.

                                Value                    Description
                                0x0     Disable signals from FPGA fabric to HPS
                                        SPIM1 module interface.
                                0x1     Enable signals from FPGA fabric to HPS
                                        SPIM1 module interface.




 System Manager                                                                           Altera Corporation

         Send Feedback
<!-- p.6-36 (pdf 254) -->
                                                                                                                                           cv_5v4
    6-36              Scan Manager Group Register Descriptions                                                                          2020.02.28

        Bit                        Name                                          Description                               Access      Reset
           0          spim_0                        Used to disable signals from the FPGA fabric to the                     RW          0x0
                                                    HPS SPIM0 module.
                                                    The array index corresponds to the SPI master module
                                                    instance.

                                                    Value                              Description
                                                    0x0     Disable signals from FPGA fabric to HPS
                                                            SPIM0 module interface.
                                                    0x1     Enable signals from FPGA fabric to HPS
                                                            SPIM0 module interface.



      Scan Manager Group Register Descriptions
                      Registers related to the Scan Manager that aren't located inside the Scan Manager itself.
                      Offset: 0x30

                      ctrl on page 6-36
                      Controls behaviors of Scan Manager not controlled by registers in the Scan Manager itself.

               ctrl
                      Controls behaviors of Scan Manager not controlled by registers in the Scan Manager itself.


                           Module Instance                             Base Address                           Register Address
               sysmgr                                       0xFFD08000                          0xFFD08030


                      Offset: 0x30
                      Access: RW
                      Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                                 software or hardware. Any area of the memory map that is not explicitly defined as a register
                                 space or accessible memory is considered reserved.

                                                                          Bit Fields

               31         30       29     28   27      26        25       24      23       22    21      20    19     18         17      16

                                                                          Reserved

               15         14       13     12   11      10        9        8        7       6         5   4      3     2          1        0

                                                                     Reserved                                                         fpgajtag
                                                                                                                                         en
                                                                                                                                       RW 0x0




Altera Corporation                                                                                                               System Manager

                                                                                                                              Send Feedback
<!-- p.6-37 (pdf 255) -->
cv_5v4
2020.02.28                                                                  Freeze Control Group Register Descriptions      6-37

             ctrl Fields

             Bit                  Name                                  Description                           Access      Reset
             0        fpgajtagen                  Controls whether FPGA JTAG pins or Scan Manager               RW         0x0
                                                  drives JTAG signals to the FPGA. Only reset by a cold
                                                  reset (ignores warm reset).

                                                   Value                    Description
                                                   0x0     FPGA JTAG pins drive JTAG signals to FPGA
                                                   0x1     Scan Manager drives JTAG signals to FPGA



      Freeze Control Group Register Descriptions
                   Registers used to generate HPS IO freeze signals. All registers are only reset by a cold reset (ignore warm
                   reset).
                   Offset: 0x40

                   vioctrl on page 6-37
                   Used to drive freeze signals to HPS VIO banks. The register array index corresponds to the freeze channel.
                   Freeze channel 0 provides freeze signals to VIO bank 0 and 1. Freeze channel 1 provides freeze signals to
                   VIO bank 2 and 3. Only drives freeze signals when SRC.VIO1 is set to SW. Freeze channel 2 provides
                   freeze signals to VIO bank 4. All fields are only reset by a cold reset (ignore warm reset). The following
                   equation determines when the weak pullup resistor is enabled: enabled = ~wkpullup | (CFF & cfg &
                   tristate) where CFF is the value of weak pullup as set by IO configuration
                   hioctrl on page 6-39
                   Used to drive freeze signals to HPS HIO bank (DDR SDRAM). All fields are only reset by a cold reset
                   (ignore warm reset). The following equation determines when the weak pullup resistor is enabled: enabled
                   = ~wkpullup | (CFF & cfg & tristate) where CFF is the value of weak pullup as set by IO configuration
                   src on page 6-41
                   Contains register field to choose between software state machine (vioctrl array index [1] register) or
                   hardware state machine in the Freeze Controller as the freeze signal source for VIO channel 1. All fields
                   are only reset by a cold reset (ignore warm reset).
                   hwctrl on page 6-42
                   Activate freeze or thaw operations on VIO channel 1 (HPS IO bank 2 and bank 3) and monitor for
                   completeness and the current state. These fields interact with the hardware state machine in the Freeze
                   Controller. These fields can be accessed independent of the value of SRC1.VIO1 although they only have
                   an effect on the VIO channel 1 freeze signals when SRC1.VIO1 is setup to have the hardware state
                   machine be the freeze signal source. All fields are only reset by a cold reset (ignore warm reset).

             vioctrl
                 Used to drive freeze signals to HPS VIO banks. The register array index corresponds to the freeze channel.
                 Freeze channel 0 provides freeze signals to VIO bank 0 and 1. Freeze channel 1 provides freeze signals to
                 VIO bank 2 and 3. Only drives freeze signals when SRC.VIO1 is set to SW. Freeze channel 2 provides
                 freeze signals to VIO bank 4. All fields are only reset by a cold reset (ignore warm reset). The following



 System Manager                                                                                                   Altera Corporation

         Send Feedback
<!-- p.6-38 (pdf 256) -->
                                                                                                                                cv_5v4
    6-38         vioctrl                                                                                                     2020.02.28

                 equation determines when the weak pullup resistor is enabled: enabled = ~wkpullup | (CFF & cfg &
                 tristate) where CFF is the value of weak pullup as set by IO configuration


                       Module Instance                        Base Address                          Register Address
           sysmgr                                      0xFFD08000                      0xFFD08040


                 Offset: 0x40
                 Access: RW
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.

                                                                Bit Fields

           31         30      29      28   27    26      25     24      23     22      21    20      19     18         17     16

                                                                Reserved

           15         14      13      12   11    10      9      8        7      6       5    4        3     2          1      0

                                            Reserved                                        slew    wkpul trist busho        cfg
                                                                                                     lup   ate    ld
                                                                                             RW                             RW 0x0
                                                                                            0x0       RW    RW       RW
                                                                                                     0x0   0x0      0x0



           vioctrl Fields

           Bit                     Name                                  Description                             Access     Reset
           4         slew                       Controls IO slew rate                                             RW         0x0

                                                 Value                       Description
                                                 0x0      Slew rate forced to slow.
                                                 0x1      Slew rate controlled by IO configuration.

           3         wkpullup                   Controls weak pullup resistor                                     RW         0x0

                                                 Value                       Description
                                                 0x0     Weak pullup resistor enabled.
                                                 0x1     Weak pullup resistor enable controlled by IO
                                                         configuration.




Altera Corporation                                                                                                  System Manager

                                                                                                                    Send Feedback
<!-- p.6-39 (pdf 257) -->
cv_5v4
2020.02.28                                                                                                     hioctrl     6-39

             Bit                  Name                                   Description                          Access     Reset
             2       tristate                    Controls IO tri-state                                          RW        0x0

                                                 Value                       Description
                                                 0x0     IO tri-state enabled.
                                                 0x1     IO tri-state controlled by IO configuration.

             1       bushold                     Controls bus hold circuit                                      RW        0x0

                                                 Value                      Description
                                                 0x0     Disable bus hold circuit.
                                                 0x1     Bus hold circuit controlled by IO configura‐
                                                         tion.

             0       cfg                         Controls IO configuration                                      RW        0x0

                                                 Value                      Description
                                                 0x0     Disable IO configuration (forced to a safe
                                                         value).
                                                 0x1     Enables IO configuration as previously
                                                         configured by software using the Scan
                                                         Manager.



             hioctrl
                 Used to drive freeze signals to HPS HIO bank (DDR SDRAM). All fields are only reset by a cold reset
                 (ignore warm reset). The following equation determines when the weak pullup resistor is enabled: enabled
                 = ~wkpullup | (CFF & cfg & tristate) where CFF is the value of weak pullup as set by IO configuration


                        Module Instance                      Base Address                           Register Address
             sysmgr                                    0xFFD08000                      0xFFD08050


                   Offset: 0x50
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.




 System Manager                                                                                                  Altera Corporation

         Send Feedback
<!-- p.6-40 (pdf 258) -->
                                                                                                                                 cv_5v4
    6-40         hioctrl                                                                                                      2020.02.28

                                                                   Bit Fields

           31         30      29      28   27   26       25        24      23     22      21    20     19    18         17     16

                                                                   Reserved

           15         14      13      12   11   10       9         8        7      6      5     4       3     2         1      0

                               Reserved                           oct_ regrs octrs dllrs       slew   wkpul trist busho       cfg
                                                                 cfgen    t    t     t                 lup   ate    ld
                                                                                                RW                           RW 0x0
                                                                    _
                                                                         RW    RW    RW        0x0     RW     RW      RW
                                                                 calst
                                                                        0x1   0x1   0x1               0x0    0x0     0x0
                                                                   art
                                                                   RW
                                                                  0x0



           hioctrl Fields

           Bit                     Name                                     Description                           Access     Reset
           8         oct_cfgen_calstart         Controls OCT calibration and OCT IO configuration                  RW         0x0
                                                enable.

                                                Value                           Description
                                                0x0      Disables IO configuration (forced to a safe
                                                         value) in OCT calibration block.
                                                0x1      Starts OCT calibration state machine and
                                                         enables IO configuration in OCT calibration
                                                         block.

           7         regrst                     Controls IO and DQS reset.                                         RW         0x1

                                                Value                           Description
                                                0x0          No reset.
                                                0x1          Resets all IO registers and DQS registers.

           6         octrst                     Controls OCT reset.                                                RW         0x1

                                                     Value                       Description
                                                0x0            No reset.
                                                0x1            Resets registers in the OCT.

           5         dllrst                     Controls DLL (Delay-Locked Loop) reset.                            RW         0x1

                                                Value                           Description
                                                0x0      No reset or clock gating.
                                                0x1      Resets registers in the DLL and gates off DLL
                                                         clock.




Altera Corporation                                                                                                   System Manager

                                                                                                                     Send Feedback
<!-- p.6-41 (pdf 259) -->
cv_5v4
2020.02.28                                                                                                      src      6-41

             Bit                 Name                                     Description                       Access     Reset
             4        slew                        Controls IO slew rate                                       RW        0x0

                                                   Value                      Description
                                                   0x0     Slew rate forced to slow.
                                                   0x1     Slew rate controlled by IO configuration.

             3        wkpullup                    Controls weak pullup resistor                               RW        0x0

                                                   Value                     Description
                                                   0x0     Weak pullup resistor enabled.
                                                   0x1     Weak pullup resistor enable controlled by IO
                                                           configuration.

             2        tristate                    Controls IO tri-state                                       RW        0x0

                                                   Value                      Description
                                                   0x0     IO tri-state enabled.
                                                   0x1     IO tri-state controlled by IO configuration.

             1        bushold                     Controls bus hold circuit                                   RW        0x0

                                                   Value                     Description
                                                   0x0     Disable bus hold circuit.
                                                   0x1     Bus hold circuit controlled by IO configura‐
                                                           tion.

             0        cfg                         Controls IO configuration                                   RW        0x0

                                                   Value                     Description
                                                   0x0     Disable IO configuration (forced to a safe
                                                           value).
                                                   0x1     Enables IO configuration as previously
                                                           configured by software using the Scan
                                                           Manager.



             src
                   Contains register field to choose between software state machine (vioctrl array index [1] register) or
                   hardware state machine in the Freeze Controller as the freeze signal source for VIO channel 1. All fields
                   are only reset by a cold reset (ignore warm reset).




 System Manager                                                                                                Altera Corporation

         Send Feedback
<!-- p.6-42 (pdf 260) -->
                                                                                                                                 cv_5v4
    6-42         hwctrl                                                                                                       2020.02.28

                      Module Instance                         Base Address                           Register Address
           sysmgr                                     0xFFD08000                        0xFFD08054


                 Offset: 0x54
                 Access: RW
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.

                                                                 Bit Fields

           31         30      29      28   27   26      25       24      23     22      21    20      19     18         17     16

                                                                 Reserved

           15         14      13      12   11   10      9        8        7      6       5    4        3     2          1      0

                                                            Reserved                                                          vio1
                                                                                                                             RW 0x0



           src Fields

           Bit                     Name                                   Description                             Access     Reset
           0         vio1                       The freeze signal source for VIO channel 1 (VIO bank               RW         0x0
                                                2 and bank 3).

                                                Value                         Description
                                                0x0     VIO1 freeze signals are driven by software
                                                        writing to the VIOCTRL[1] register. The
                                                        VIO1-related fields in the hwctrl register are
                                                        active but don't effect the VIO1 freeze signals.
                                                0x1     VIO1 freeze signals are driven by the
                                                        hardware state machine in the Freeze
                                                        Controller. The VIO1-related fields in the
                                                        hwctrl register are active and effect the VIO1
                                                        freeze signals.



           hwctrl
              Activate freeze or thaw operations on VIO channel 1 (HPS IO bank 2 and bank 3) and monitor for
              completeness and the current state. These fields interact with the hardware state machine in the Freeze
              Controller. These fields can be accessed independent of the value of SRC1.VIO1 although they only have
              an effect on the VIO channel 1 freeze signals when SRC1.VIO1 is setup to have the hardware state
              machine be the freeze signal source. All fields are only reset by a cold reset (ignore warm reset).




Altera Corporation                                                                                                   System Manager

                                                                                                                     Send Feedback
<!-- p.6-43 (pdf 261) -->
cv_5v4
2020.02.28                                                                                                         hwctrl      6-43

                        Module Instance                        Base Address                          Register Address
             sysmgr                                     0xFFD08000                      0xFFD08058


                   Offset: 0x58
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                 Bit Fields

             31        30       29      28   27   26      25     24      23     22      21    20      19     18         17      16

                                                                 Reserved

             15        14       13      12   11   10      9      8        7      6       5    4        3     2          1       0

                                                    Reserved                                                vio1state        vio1req
                                                                                                              RO 0x2         RW 0x1



             hwctrl Fields

             Bit                     Name                                 Description                             Access     Reset
             2:1     vio1state                    Software reads this field to determine the current               RO         0x2
                                                  frozen/thawed state of the VIO channel 1 or to
                                                  determine when a freeze/thaw request is made by
                                                  writing the corresponding *REQ field in this register
                                                  has completed. Reset by a cold reset (ignores warm
                                                  reset).

                                                  Value                       Description
                                                  0x0     Transitioning from thawed state to frozen
                                                          state.
                                                  0x1     Thawed state. I/Os behave as configured. I/Os
                                                          must be configured by the Scan Manager
                                                          before entering this state.
                                                  0x2     Frozen state. I/O configuration is ignored.
                                                          Instead, I/Os are in tri-state mode with a
                                                          weak pull-up. Scan Manager can be used to
                                                          configure the I/Os while they are frozen.
                                                  0x3     Transitioning from frozen state to thawed
                                                          state.




 System Manager                                                                                                      Altera Corporation

         Send Feedback
<!-- p.6-44 (pdf 262) -->
                                                                                                                               cv_5v4
    6-44          EMAC Group Register Descriptions                                                                          2020.02.28

           Bit                   Name                                      Description                          Access     Reset
           0         vio1req                         Requests hardware state machine to generate freeze           RW        0x1
                                                     signal sequence to transition between frozen and
                                                     thawed states. If this field is read by software, it
                                                     contains the value previously written by software (i.e.
                                                     this field is not written by hardware).

                                                      Value                     Description
                                                     0x0      Requests a thaw (unfreeze) operation.
                                                     0x1      Requests a freeze operation.



      EMAC Group Register Descriptions
                  External control registers for the EMACs
                  Offset: 0x60

                  ctrl on page 6-44
                  Registers used by the EMACs. All fields are reset by a cold or warm reset.
                  l3master on page 6-46
                  Controls the L3 master ARCACHE and AWCACHE AXI signals. These register bits should be updated
                  only during system initialization prior to removing the peripheral from reset. They may not be changed
                  dynamically during peripheral operation All fields are reset by a cold or warm reset.

           ctrl
                  Registers used by the EMACs. All fields are reset by a cold or warm reset.


                       Module Instance                           Base Address                         Register Address
           sysmgr                                          0xFFD08000                    0xFFD08060


                  Offset: 0x60
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.




Altera Corporation                                                                                                  System Manager

                                                                                                                    Send Feedback
<!-- p.6-45 (pdf 263) -->
cv_5v4
2020.02.28                                                                                                            ctrl         6-45

                                                                     Bit Fields

             31       30   29      28    27        26       25      24       23     22      21    20    19    18         17         16

                                                                    Reserved

             15       14   13      12    11        10       9        8        7      6       5     4    3     2          1          0

                                        Reserved                                         ptpcl ptpcl    physel_1              physel_0
                                                                                         ksel_ ksel_
                                                                                                         RW 0x2                RW 0x2
                                                                                           1     0
                                                                                             RW    RW
                                                                                            0x0   0x0



             ctrl Fields

             Bit                Name                                          Description                          Access         Reset
             5      ptpclksel_1                Selects the source of the 1588 PTP reference clock.                  RW             0x0
                                               This is sampled by an EMAC module when it exits
                                               from reset. The field array index corresponds to the
                                               EMAC index.

                                                        Value                      Description
                                                   0x0            Selects osc1_clk
                                                   0x1            Selects fpga_ptp_ref_clk

             4      ptpclksel_0                Selects the source of the 1588 PTP reference clock.                  RW             0x0
                                               This is sampled by an EMAC module when it exits
                                               from reset. The field array index corresponds to the
                                               EMAC index.

                                                        Value                      Description
                                                   0x0            Selects osc1_clk
                                                   0x1            Selects fpga_ptp_ref_clk

             3:2    physel_1                   Controls the PHY interface selection of the EMACs.                   RW             0x2
                                               This is sampled by an EMAC module when it exits
                                               from reset. The associated enum defines the allowed
                                               values. The field array index corresponds to the
                                               EMAC index.

                                                    Value                         Description
                                                   0x0           Select GMII/MII PHY interface
                                                   0x1           Select RGMII PHY interface
                                                   0x2           Select RMII PHY interface




 System Manager                                                                                                      Altera Corporation

         Send Feedback
<!-- p.6-46 (pdf 264) -->
                                                                                                                                  cv_5v4
    6-46         l3master                                                                                                      2020.02.28

           Bit                     Name                                    Description                             Access     Reset
           1:0       physel_0                   Controls the PHY interface selection of the EMACs.                  RW         0x2
                                                This is sampled by an EMAC module when it exits
                                                from reset. The associated enum defines the allowed
                                                values. The field array index corresponds to the
                                                EMAC index.

                                                 Value                         Description
                                                0x0           Select GMII/MII PHY interface
                                                0x1           Select RGMII PHY interface
                                                0x2           Select RMII PHY interface



           l3master
              Controls the L3 master ARCACHE and AWCACHE AXI signals. These register bits should be updated
              only during system initialization prior to removing the peripheral from reset. They may not be changed
              dynamically during peripheral operation All fields are reset by a cold or warm reset.


                      Module Instance                          Base Address                           Register Address
           sysmgr                                     0xFFD08000                         0xFFD08064


                 Offset: 0x64
                 Access: RW
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.

                                                                  Bit Fields

           31         30      29      28   27   26       25      24       23     22      21    20      19     18         17     16

                                                                 Reserved

           15         14      13      12   11   10       9        8        7     6        5    4        3     2          1      0

                  awcache_1                     awcache_0                       arcache_1                         arcache_0
                     RW 0x0                      RW 0x0                           RW 0x0                           RW 0x0




Altera Corporation                                                                                                    System Manager

                                                                                                                      Send Feedback
<!-- p.6-47 (pdf 265) -->
cv_5v4
2020.02.28                                                                                     l3master      6-47

             l3master Fields

             Bit               Name                         Description                         Access     Reset
         15:12     awcache_1          Specifies the values of the 2 EMAC AWCACHE                  RW        0x0
                                      signals. The field array index corresponds to the
                                      EMAC index.

                                      Value                      Description
                                      0x0     Noncacheable and nonbufferable.
                                      0x1     Bufferable only.
                                      0x2     Cacheable, but do not allocate.
                                      0x3     Cacheable and bufferable, but do not allocate.
                                      0x4     Reserved.
                                      0x5     Reserved.
                                      0x6     Cacheable write-through, allocate on reads
                                              only.
                                      0x7     Cacheable write-back, allocate on reads only.
                                      0x8     Reserved.
                                      0x9     Reserved.
                                      0xa     Cacheable write-through, allocate on writes
                                              only.
                                      0xb     Cacheable write-back, allocate on writes only.
                                      0xc     Reserved.
                                      0xd     Reserved.
                                      0xe     Cacheable write-through, allocate on both
                                              reads and writes.
                                      0xf     Cacheable write-back, allocate on both reads
                                              and writes.




 System Manager                                                                                    Altera Corporation

         Send Feedback
<!-- p.6-48 (pdf 266) -->
                                                                                                           cv_5v4
    6-48          l3master                                                                              2020.02.28

            Bit              Name                         Description                        Access    Reset
           11:8      awcache_0      Specifies the values of the 2 EMAC AWCACHE                RW        0x0
                                    signals. The field array index corresponds to the
                                    EMAC index.

                                    Value                      Description
                                    0x0     Noncacheable and nonbufferable.
                                    0x1     Bufferable only.
                                    0x2     Cacheable, but do not allocate.
                                    0x3     Cacheable and bufferable, but do not allocate.
                                    0x4     Reserved.
                                    0x5     Reserved.
                                    0x6     Cacheable write-through, allocate on reads
                                            only.
                                    0x7     Cacheable write-back, allocate on reads only.
                                    0x8     Reserved.
                                    0x9     Reserved.
                                    0xa     Cacheable write-through, allocate on writes
                                            only.
                                    0xb     Cacheable write-back, allocate on writes only.
                                    0xc     Reserved.
                                    0xd     Reserved.
                                    0xe     Cacheable write-through, allocate on both
                                            reads and writes.
                                    0xf     Cacheable write-back, allocate on both reads
                                            and writes.




Altera Corporation                                                                              System Manager

                                                                                                Send Feedback
<!-- p.6-49 (pdf 267) -->
cv_5v4
2020.02.28                                                                                 l3master      6-49

             Bit           Name                         Description                         Access     Reset
             7:4   arcache_1      Specifies the values of the 2 EMAC ARCACHE                  RW        0x0
                                  signals. The field array index corresponds to the
                                  EMAC index.

                                  Value                      Description
                                  0x0     Noncacheable and nonbufferable.
                                  0x1     Bufferable only.
                                  0x2     Cacheable, but do not allocate.
                                  0x3     Cacheable and bufferable, but do not allocate.
                                  0x4     Reserved.
                                  0x5     Reserved.
                                  0x6     Cacheable write-through, allocate on reads
                                          only.
                                  0x7     Cacheable write-back, allocate on reads only.
                                  0x8     Reserved.
                                  0x9     Reserved.
                                  0xa     Cacheable write-through, allocate on writes
                                          only.
                                  0xb     Cacheable write-back, allocate on writes only.
                                  0xc     Reserved.
                                  0xd     Reserved.
                                  0xe     Cacheable write-through, allocate on both
                                          reads and writes.
                                  0xf     Cacheable write-back, allocate on both reads
                                          and writes.




 System Manager                                                                                Altera Corporation

         Send Feedback
<!-- p.6-50 (pdf 268) -->
                                                                                                                         cv_5v4
    6-50         DMA Controller Group Register Descriptions                                                           2020.02.28

           Bit                  Name                                    Description                        Access    Reset
           3:0       arcache_0                    Specifies the values of the 2 EMAC ARCACHE                RW        0x0
                                                  signals. The field array index corresponds to the
                                                  EMAC index.

                                                  Value                      Description
                                                  0x0     Noncacheable and nonbufferable.
                                                  0x1     Bufferable only.
                                                  0x2     Cacheable, but do not allocate.
                                                  0x3     Cacheable and bufferable, but do not allocate.
                                                  0x4     Reserved.
                                                  0x5     Reserved.
                                                  0x6     Cacheable write-through, allocate on reads
                                                          only.
                                                  0x7     Cacheable write-back, allocate on reads only.
                                                  0x8     Reserved.
                                                  0x9     Reserved.
                                                  0xa     Cacheable write-through, allocate on writes
                                                          only.
                                                  0xb     Cacheable write-back, allocate on writes only.
                                                  0xc     Reserved.
                                                  0xd     Reserved.
                                                  0xe     Cacheable write-through, allocate on both
                                                          reads and writes.
                                                  0xf     Cacheable write-back, allocate on both reads
                                                          and writes.



      DMA Controller Group Register Descriptions
                 Registers used by the DMA Controller to enable secured system support and select DMA channels.
                 Offset: 0x70

                 ctrl on page 6-51
                 Registers used by the DMA Controller. All fields are reset by a cold or warm reset. These register bits
                 should be updated during system initialization prior to removing the DMA controller from reset. They
                 may not be changed dynamically during DMA operation.
                 persecurity on page 6-52
                 Controls the security state of a peripheral request interface. Sampled by the DMA controller when it exits
                 from reset. These register bits should be updated during system initialization prior to removing the DMA
                 controller from reset. They may not be changed dynamically during DMA operation.




Altera Corporation                                                                                            System Manager

                                                                                                              Send Feedback
<!-- p.6-51 (pdf 269) -->
cv_5v4
2020.02.28                                                                                                               ctrl      6-51

             ctrl
                    Registers used by the DMA Controller. All fields are reset by a cold or warm reset. These register bits
                    should be updated during system initialization prior to removing the DMA controller from reset. They
                    may not be changed dynamically during DMA operation.


                         Module Instance                       Base Address                              Register Address
             sysmgr                                     0xFFD08000                          0xFFD08070


                    Offset: 0x70
                    Access: RW
                    Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                               software or hardware. Any area of the memory map that is not explicitly defined as a register
                               space or accessible memory is considered reserved.

                                                                     Bit Fields

             31         30       29      28   27   26     25      24         23     22      21    20      19     18         17      16

                                                                  Reserved

             15         14       13      12   11   10      9      8           7     6        5    4        3     2          1       0

                   Reserved                             irqnonsecure                             mgrno chans chans chans         chansel_
                                                                                                 nsecu el_3 el_2 el_1                0
                                                            RW 0x0
                                                                                                   re
                                                                                                         RW    RW    RW          RW 0x0
                                                                                                   RW   0x0   0x0   0x0
                                                                                                  0x0



             ctrl Fields

             Bit                      Name                                    Description                             Access     Reset
         12:5         irqnonsecure                 Specifies the security state of an event-interrupt                  RW          0x0
                                                   resource. If bit index [x] is 0, the DMAC assigns
                                                   event<x> or irq[x] to the Secure state. If bit index [x]
                                                   is 1, the DMAC assigns event<x> or irq[x] to the
                                                   Non-secure state.

             4        mgrnonsecure                 Specifies the security state of the DMA manager                     RW          0x0
                                                   thread. 0 = assigns DMA manager to the Secure state.
                                                   1 = assigns DMA manager to the Non-secure state.
                                                   Sampled by the DMA controller when it exits from
                                                   reset.




 System Manager                                                                                                         Altera Corporation

         Send Feedback
<!-- p.6-52 (pdf 270) -->
                                                                                                                      cv_5v4
    6-52         persecurity                                                                                       2020.02.28

           Bit                 Name                                Description                        Access     Reset
           3         chansel_3               Controls mux that selects whether FPGA or CAN              RW        0x0
                                             connects to one of the DMA peripheral request
                                             interfaces.The peripheral request interface index
                                             equals the array index + 4. For example, array index 0
                                             is for peripheral request index 4.

                                              Value                    Description
                                              0x0     FPGA drives peripheral request interface
                                              0x1     CAN drives peripheral request interface

           2         chansel_2               Controls mux that selects whether FPGA or CAN              RW        0x0
                                             connects to one of the DMA peripheral request
                                             interfaces.The peripheral request interface index
                                             equals the array index + 4. For example, array index 0
                                             is for peripheral request index 4.

                                              Value                    Description
                                              0x0     FPGA drives peripheral request interface
                                              0x1     CAN drives peripheral request interface

           1         chansel_1               Controls mux that selects whether FPGA or CAN              RW        0x0
                                             connects to one of the DMA peripheral request
                                             interfaces.The peripheral request interface index
                                             equals the array index + 4. For example, array index 0
                                             is for peripheral request index 4.

                                              Value                    Description
                                              0x0     FPGA drives peripheral request interface
                                              0x1     CAN drives peripheral request interface

           0         chansel_0               Controls mux that selects whether FPGA or CAN              RW        0x0
                                             connects to one of the DMA peripheral request
                                             interfaces.The peripheral request interface index
                                             equals the array index + 4. For example, array index 0
                                             is for peripheral request index 4.

                                              Value                    Description
                                              0x0     FPGA drives peripheral request interface
                                              0x1     CAN drives peripheral request interface



           persecurity
              Controls the security state of a peripheral request interface. Sampled by the DMA controller when it exits
              from reset. These register bits should be updated during system initialization prior to removing the DMA
              controller from reset. They may not be changed dynamically during DMA operation.


Altera Corporation                                                                                         System Manager

                                                                                                          Send Feedback
<!-- p.6-53 (pdf 271) -->
cv_5v4
2020.02.28                                                        Preloader (initial software) Group Register Descriptions      6-53

                        Module Instance                       Base Address                            Register Address
             sysmgr                                    0xFFD08000                        0xFFD08074


                   Offset: 0x74
                   Access: RW

                                                                  Bit Fields

             31        30       29      28   27   26     25      24       23     22      21     20     19      18         17     16

                                                                nonsecure
                                                                  RW 0x0

             15        14       13      12   11   10      9      8         7     6        5     4       3       2         1      0

                                                                nonsecure
                                                                  RW 0x0



             persecurity Fields

             Bit                     Name                                  Description                              Access     Reset
         31:0         nonsecure                   If bit index [x] is 0, the DMA controller assigns                  RW         0x0
                                                  peripheral request interface x to the Secure state. If bit
                                                  index [x] is 1, the DMA controller assigns peripheral
                                                  request interface x to the Non-secure state. Reset by a
                                                  cold or warm reset.


      Preloader (initial software) Group Register Descriptions
                   Registers used by preloader code and the OS. All registers are only reset by a cold reset (ignore warm
                   reset).
                   Offset: 0x80

                   handoff on page 6-53
                   These registers are used to store handoff infomation between the preloader and the OS. These 8 registers
                   can be used to store any information. The contents of these registers have no impact on the state of the
                   HPS hardware. For more information on the handoff registers click here.

             handoff
                These registers are used to store handoff infomation between the preloader and the OS. These 8 registers
                can be used to store any information. The contents of these registers have no impact on the state of the
                HPS hardware. For more information on the handoff registers click here.


                        Module Instance                       Base Address                            Register Address
             sysmgr                                    0xFFD08000                        0xFFD08080




 System Manager                                                                                                       Altera Corporation

         Send Feedback
<!-- p.6-54 (pdf 272) -->
                                                                                                                                cv_5v4
    6-54           Boot ROM Code Register Group Register Descriptions                                                        2020.02.28

                   Offset: 0x80 to 0x9C
                   Access: RW

                                                                   Bit Fields

            31         30       29      28   27     26     25     24       23        22      21   20   19   18         17     16

                                                                       value
                                                                   RW 0x0

            15         14       13      12   11     10      9      8           7     6       5    4    3    2          1      0

                                                                       value
                                                                   RW 0x0



            handoff Fields

            Bit                      Name                                      Description                       Access     Reset
           31:0       value                        Preloader Handoff Information.                                 RW         0x0



      Boot ROM Code Register Group Register Descriptions
                   Registers used by the Boot ROM code. All fields are only reset by a cold reset (ignore warm reset).
                   Offset: 0xc0

                   ctrl on page 6-54
                   Contains information used to control Boot ROM code.
                   cpu1startaddr on page 6-56
                   When CPU1 is released from reset and the Boot ROM is located at the CPU1 reset exception address (the
                   typical case), the Boot ROM reset handler code reads the address stored in this register and jumps it to
                   hand off execution to user software.
                   initswstate on page 6-57
                   The preloader software (loaded by the Boot ROM) writes the magic value 0x49535756 (ISWV in ASCII) to
                   this register when it has reached a valid state.
                   initswlastld on page 6-57
                   Contains the index of the last preloader software image loaded by the Boot ROM from the boot device.
                   bootromswstate on page 6-58
                   32-bits general purpose register used by the Boot ROM code. Actual usage is defined in the Boot ROM
                   source code.
                   Warm Boot from On-Chip RAM Group Register Descriptions on page 6-58
                   Registers used by the Boot ROM code to support booting from the On-chip RAM on a warm reset. All
                   these registers must be written by user software before a warm reset occurs to make use of this feature.

            ctrl
                   Contains information used to control Boot ROM code.




Altera Corporation                                                                                                  System Manager

                                                                                                                    Send Feedback
<!-- p.6-55 (pdf 273) -->
cv_5v4
2020.02.28                                                                                                              ctrl      6-55

                        Module Instance                        Base Address                            Register Address
             sysmgr                                     0xFFD08000                        0xFFD080C0


                   Offset: 0xC0
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                   Bit Fields

             31        30       29      28   27   26      25       24      23     22      21    20      19      18         17      16

                                                                   Reserved

             15        14       13      12   11   10      9        8        7      6       5    4        3      2          1       0

                                                        Reserved                                                       warmr    warmrstc
                                                                                                                       stcfg    fgpinmux
                                                                                                                         io
                                                                                                                                RW 0x0
                                                                                                                         RW
                                                                                                                        0x0



             ctrl Fields

             Bit                     Name                                   Description                              Access     Reset
             1       warmrstcfgio                 Specifies whether the Boot ROM code configures the                  RW          0x0
                                                  IOs used by boot after a warm reset. Note that the
                                                  Boot ROM code always configures the IOs used by
                                                  boot after a cold reset. After the Boot ROM code
                                                  configures the IOs used by boot, it always disables this
                                                  field. It is up to user software to enable this field if it
                                                  wants a different behavior.

                                                  Value                         Description
                                                  0x0     Boot ROM code will not configure IOs used
                                                          by boot after a warm reset
                                                  0x1     Boot ROM code will configure IOs used by
                                                          boot after a warm reset




 System Manager                                                                                                        Altera Corporation

         Send Feedback
<!-- p.6-56 (pdf 274) -->
                                                                                                                                   cv_5v4
    6-56          cpu1startaddr                                                                                                 2020.02.28

            Bit                     Name                                    Description                             Access     Reset
            0        warmrstcfgpinmux            Specifies whether the Boot ROM code configures the                  RW         0x0
                                                 pin mux for boot pins after a warm reset. Note that
                                                 the Boot ROM code always configures the pin mux
                                                 for boot pins after a cold reset. After the Boot ROM
                                                 code configures the pin mux for boot pins, it always
                                                 disables this field. It is up to user software to enable
                                                 this field if it wants a different behavior.

                                                 Value                          Description
                                                 0x0     Boot ROM code will not configure pin mux
                                                         for boot pins after a warm reset
                                                 0x1     Boot ROM code will configure pin mux for
                                                         boot pins after a warm reset



            cpu1startaddr
               When CPU1 is released from reset and the Boot ROM is located at the CPU1 reset exception address (the
               typical case), the Boot ROM reset handler code reads the address stored in this register and jumps it to
               hand off execution to user software.


                       Module Instance                        Base Address                             Register Address
            sysmgr                                     0xFFD08000                         0xFFD080C4


                  Offset: 0xC4
                  Access: RW

                                                                Bit Fields

            31        30       29      28   27   26      25     24      23        22      21    20      19     18         17     16

                                                                    value
                                                                 RW 0x0

            15        14       13      12   11   10      9      8           7      6       5    4        3     2          1      0

                                                                    value
                                                                 RW 0x0



            cpu1startaddr Fields

            Bit                     Name                                    Description                             Access     Reset
           31:0      value                       Address for CPU1 to start executing at after coming                 RW         0x0
                                                 out of reset.




Altera Corporation                                                                                                     System Manager

                                                                                                                       Send Feedback
<!-- p.6-57 (pdf 275) -->
cv_5v4
2020.02.28                                                                                                      initswstate       6-57

             initswstate
                 The preloader software (loaded by the Boot ROM) writes the magic value 0x49535756 (ISWV in ASCII) to
                 this register when it has reached a valid state.


                        Module Instance                        Base Address                              Register Address
             sysmgr                                     0xFFD08000                          0xFFD080C8


                   Offset: 0xC8
                   Access: RW

                                                                  Bit Fields

             31        30       29      28   27   26      25     24       23        22      21    20       19    18         17     16

                                                                      value
                                                                  RW 0x0

             15        14       13      12   11   10      9       8           7     6        5     4       3     2          1      0

                                                                      value
                                                                  RW 0x0



             initswstate Fields

             Bit                     Name                                     Description                             Access     Reset
         31:0        value                        Written with magic value.                                            RW         0x0

                                                               Value                         Description
                                                  0x0
                                                  0x49535756



             initswlastld
                 Contains the index of the last preloader software image loaded by the Boot ROM from the boot device.


                        Module Instance                        Base Address                              Register Address
             sysmgr                                     0xFFD08000                          0xFFD080CC


                   Offset: 0xCC
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.



 System Manager                                                                                                         Altera Corporation

         Send Feedback
<!-- p.6-58 (pdf 276) -->
                                                                                                                                       cv_5v4
    6-58          bootromswstate                                                                                                    2020.02.28

                                                                 Bit Fields

            31        30       29      28   27   26     25       24      23        22      21    20      19     18         17        16

                                                                 Reserved

            15        14       13      12   11   10     9        8           7     6        5    4        3     2          1            0

                                                      Reserved                                                                  index
                                                                                                                                RW 0x0



            initswlastld Fields

            Bit                     Name                                     Description                             Access        Reset
           1:0       index                       Index of last image loaded.                                          RW            0x0



            bootromswstate
               32-bits general purpose register used by the Boot ROM code. Actual usage is defined in the Boot ROM
               source code.


                       Module Instance                       Base Address                               Register Address
            sysmgr                                    0xFFD08000                           0xFFD080D0


                  Offset: 0xD0
                  Access: RW

                                                                 Bit Fields

            31        30       29      28   27   26     25       24      23        22      21    20      19     18         17        16

                                                                     value
                                                                  RW 0x0

            15        14       13      12   11   10     9        8           7     6        5    4        3     2          1            0

                                                                     value
                                                                  RW 0x0



            bootromswstate Fields

            Bit                     Name                                     Description                             Access        Reset
           31:0      value                       Reserved for Boot ROM use.                                           RW            0x0



            Warm Boot from On-Chip RAM Group Register Descriptions
               Registers used by the Boot ROM code to support booting from the On-chip RAM on a warm reset. All
               these registers must be written by user software before a warm reset occurs to make use of this feature.


Altera Corporation                                                                                                      System Manager

                                                                                                                        Send Feedback
<!-- p.6-59 (pdf 277) -->
cv_5v4
2020.02.28                                                                                                    enable      6-59

                  Offset: 0x20

                  enable on page 6-59
                  Enables or disables the warm reset from On-chip RAM feature.
                  datastart on page 6-60
                  Offset into On-chip RAM of the start of the region for CRC validation
                  length on page 6-61
                  Length of region in On-chip RAM for CRC validation.
                  execution on page 6-62
                  Offset into On-chip RAM to enter to on a warm boot.
                  crc on page 6-62
                  Length of region in On-chip RAM for CRC validation.

             enable
                Enables or disables the warm reset from On-chip RAM feature.


                       Module Instance                       Base Address                        Register Address
             sysmgr                                   0xFFD08000                    0xFFD080E0


                  Offset: 0xE0
                  Access: RW

                                                               Bit Fields

             31       30       29   28    27     26     25     24      23      22   21    20      19     18      17        16

                                                                   magic
                                                                RW 0x0

             15       14       13   12    11     10     9      8           7   6     5    4        3     2        1        0

                                                                   magic
                                                                RW 0x0




 System Manager                                                                                                 Altera Corporation

         Send Feedback
<!-- p.6-60 (pdf 278) -->
                                                                                                                                cv_5v4
    6-60          datastart                                                                                                  2020.02.28

            enable Fields

            Bit                     Name                                 Description                             Access     Reset
           31:0      magic                       Controls whether Boot ROM will attempt to boot                   RW         0x0
                                                 from the contents of the On-chip RAM on a warm
                                                 reset. When this feature is enabled, the Boot ROM
                                                 code will not configure boot IOs, the pin mux, or
                                                 clocks. Note that the enable value is a 32-bit magic
                                                 value (provided by the enum).

                                                      Value                   Description
                                                 0x0           Boot ROM code will not attempt to
                                                               boot from On-chip RAM on a warm
                                                               reset
                                                 0xae9efebc Boot ROM code will attempt to boot
                                                            from On-chip RAM on a warm reset



            datastart
               Offset into On-chip RAM of the start of the region for CRC validation


                       Module Instance                        Base Address                          Register Address
            sysmgr                                     0xFFD08000                      0xFFD080E4


                  Offset: 0xE4
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                Bit Fields

            31        30       29      28   27   26      25     24      23     22      21    20      19     18         17     16

                                                                Reserved

            15        14       13      12   11   10       9     8        7     6        5    4        3     2          1      0

                                                                 offset
                                                                 RW 0x0




Altera Corporation                                                                                                  System Manager

                                                                                                                    Send Feedback
<!-- p.6-61 (pdf 279) -->
cv_5v4
2020.02.28                                                                                                          length      6-61

             datastart Fields

             Bit                     Name                                   Description                             Access     Reset
         15:0        offset                       Contains the byte offset into the On-chip RAM of the               RW         0x0
                                                  start of the On-chip RAM region for the warm boot
                                                  CRC validation. The offset must be an integer
                                                  multiple of 4 (i.e. aligned to a word). The Boot ROM
                                                  code will set the top 16 bits to 0xFFFF and clear the
                                                  bottom 2 bits.


             length
                 Length of region in On-chip RAM for CRC validation.


                        Module Instance                       Base Address                             Register Address
             sysmgr                                    0xFFD08000                         0xFFD080E8


                   Offset: 0xE8
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                 Bit Fields

             31        30       29      28   27   26     25     24          23    22      21    20      19     18         17     16

                                                                Reserved

             15        14       13      12   11   10     9      8           7     6        5    4        3     2          1      0

                                                                     size
                                                                 RW 0x0



             length Fields

             Bit                     Name                                   Description                             Access     Reset
         15:0        size                         Contains the length (in bytes) of the region in the On-            RW         0x0
                                                  chip RAM for the warm boot CRC validation. If the
                                                  length is 0, the Boot ROM won't perform CRC
                                                  calculation and CRC check to avoid overhead caused
                                                  by CRC validation. If the START + LENGTH exceeds
                                                  the maximum offset into the On-chip RAM, the Boot
                                                  ROM won't boot from the On-chip RAM. The length
                                                  must be an integer multiple of 4. The Boot ROM code
                                                  will clear the top 16 bits and the bottom 2 bits.



 System Manager                                                                                                       Altera Corporation

         Send Feedback
<!-- p.6-62 (pdf 280) -->
                                                                                                                               cv_5v4
    6-62          execution                                                                                                 2020.02.28

            execution
               Offset into On-chip RAM to enter to on a warm boot.


                       Module Instance                               Base Address                        Register Address
            sysmgr                                    0xFFD08000                                    0xFFD080EC


                  Offset: 0xEC
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                               Bit Fields

            31        30       29      28   27   26     25     24      23     22      21    20      19     18         17     16

                                                               Reserved

            15        14       13      12   11   10     9      8        7     6        5    4        3     2          1      0

                                                                offset
                                                                RW 0x0



            execution Fields

            Bit                     Name                                Description                             Access     Reset
           15:0      offset                      Contains the byte offset into the On-chip RAM that              RW         0x0
                                                 the Boot ROM jumps to if the CRC validation
                                                 succeeds. The Boot ROM code sets the top 16 bits to
                                                 0xFFFF when it reads this register, but does not
                                                 change the contents of this register.


            crc
                  Length of region in On-chip RAM for CRC validation.


                       Module Instance                       Base Address                          Register Address
            sysmgr                                    0xFFD08000                      0xFFD080F0


                  Offset: 0xF0
                  Access: RW




Altera Corporation                                                                                                 System Manager

                                                                                                                   Send Feedback
<!-- p.6-63 (pdf 281) -->
cv_5v4
2020.02.28                                                      Boot ROM Hardware Register Group Register Descriptions          6-63

                                                                  Bit Fields

             31         30     29      28   27     26     25     24       23     22      21    20      19     18         17      16

                                                                 expected
                                                               RW 0xE763552A

             15         14     13      12   11     10     9       8        7     6        5    4        3     2          1       0

                                                                 expected
                                                               RW 0xE763552A



             crc Fields

             Bit                    Name                                   Description                             Access      Reset
         31:0         expected                    Contains the expected CRC of the region in the On-                RW        0xE7635
                                                  chip RAM.The Boot ROM code calculates the actual                              52A
                                                  CRC for all bytes in the region specified by the DATA
                                                  START an LENGTH registers. The contents of the
                                                  EXECUTION register (after it has been read and
                                                  modified by the Boot ROM code) is also included in
                                                  the CRC calculation. The contents of the
                                                  EXECUTION register is added to the CRC
                                                  accumulator a byte at a time starting with the least
                                                  significant byte. If the actual CRC doesn't match the
                                                  expected CRC value in this register, the Boot ROM
                                                  won't boot from the On-chip RAM. The CRC is a
                                                  standard CRC32 with the polynomial: x^32 + x^26 +
                                                  x^23 + x^22 + x^16 + x^12 + x^11 + x^10 + x^8 +
                                                  x^7 + x^5 + x^4 + x^2 + x + 1 There is no reflection
                                                  of the bits and the initial value of the remainder is
                                                  0xFFFFFFFF and the final value is exclusive ORed
                                                  with 0xFFFFFFFF.


      Boot ROM Hardware Register Group Register Descriptions
                    Registers used by the Boot ROM hardware, not the code within it.
                    Offset: 0x100

                    ctrl on page 6-63
                    Controls behavior of Boot ROM hardware. All fields are only reset by a cold reset (ignore warm reset).

             ctrl
                    Controls behavior of Boot ROM hardware. All fields are only reset by a cold reset (ignore warm reset).


                         Module Instance                       Base Address                           Register Address
             sysmgr                                     0xFFD08000                       0xFFD08100


                    Offset: 0x100


 System Manager                                                                                                      Altera Corporation

         Send Feedback
<!-- p.6-64 (pdf 282) -->
                                                                                                                                 cv_5v4
    6-64         SDMMC Controller Group Register Descriptions                                                                 2020.02.28

                 Access: RW
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.

                                                                   Bit Fields

           31         30      29      28   27     26      25       24      23     22      21   20      19   18         17      16

                                                                   Reserved

           15         14      13      12   11     10      9        8        7      6      5    4       3    2          1       0

                                                        Reserved                                                   ensfm    waitstat
                                                                                                                    dwru        e
                                                                                                                     RW     RW 0x0
                                                                                                                    0x1



           ctrl Fields

           Bit                     Name                                     Description                          Access     Reset
           1         ensfmdwru                   Controls whether the wait state bit is updated upon              RW          0x1
                                                 deassertion of warm reset. This field is set on a cold
                                                 reset.

                                                  Value                         Description
                                                  0x0     Wait state bit is not updated upon deassertion
                                                          of warm reset.
                                                  0x1     Wait state bit is updated upon deassertion of
                                                          warm reset. It's value is updated based on the
                                                          control bit from clock manager which
                                                          specifies whether clock manager will be in
                                                          safe mode or not after warm reset.

           0         waitstate                   Controls the number of wait states applied to the Boot           RW          0x0
                                                 ROM's read operation. This field is cleared on a cold
                                                 reset and optionally updated by hardware upon
                                                 deassertion of warm reset.

                                                  Value                         Description
                                                  0x0     No wait states are applied to the Boom
                                                          ROM's read operation.
                                                  0x1     A single wait state is applied to the Boot
                                                          ROM's read operation.



      SDMMC Controller Group Register Descriptions
                 Registers related to SDMMC Controller which aren't located inside the SDMMC itself.



Altera Corporation                                                                                                  System Manager

                                                                                                                    Send Feedback
<!-- p.6-65 (pdf 283) -->
cv_5v4
2020.02.28                                                                                                                   ctrl      6-65

                     Offset: 0x108

                     ctrl on page 6-65
                     Registers used by the SDMMC Controller. All fields are reset by a cold or warm reset.
                     l3master on page 6-66
                     Controls the L3 master HPROT AHB-Lite signal. These register bits should be updated only during system
                     initialization prior to removing the peripheral from reset. They may not be changed dynamically during
                     peripheral operation All fields are reset by a cold or warm reset.

              ctrl
                     Registers used by the SDMMC Controller. All fields are reset by a cold or warm reset.


                     Module Instance                       Base Address                                   Register Address
              sysmgr                              0xFFD08000                            0xFFD08108


                     Offset: 0x108
                     Access: RW
                     Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                                software or hardware. Any area of the memory map that is not explicitly defined as a register
                                space or accessible memory is considered reserved.

                                                                         Bit Fields

         31           30     29      28      27      26     25      24         23      22     21     20      19     18         17       16

                                                                         Reserved

         15           14     13      12      11      10      9      8           7       6     5       4       3      2         1        0

                                          Reserved                                    fbclk        smplsel                   drvsel
                                                                                       sel
                                                                                                   RW 0x0                    RW 0x0
                                                                                        RW
                                                                                       0x0



              ctrl Fields

         Bit                      Name                                          Description                              Access       Reset
         6           fbclksel                        Select which fb_clk to be used as cclk_in_sample. If 0,              RW           0x0
                                                     cclk_in_sample is driven by internal phase shifted cclk_
                                                     in. If 1, cclk_in_sample is driven by fb_clk_in. No
                                                     phase shifting is provided internally on cclk_in_sample.
                                                     Note: Using the feedback clock (setting this bit to 1) is
                                                     not a supported use model.




 System Manager                                                                                                              Altera Corporation

         Send Feedback
<!-- p.6-66 (pdf 284) -->
                                                                                                                        cv_5v4
    6-66       l3master                                                                                              2020.02.28

        Bit                 Name                                Description                             Access      Reset
        5:3    smplsel                   Select which phase shift of the clock for cclk_in_              RW          0x0
                                         sample. Note that the boot ROM programs this field to
                                         0x0.

                                          Value                     Description
                                          0x0     0 degrees phase shifted clock is selected
                                          0x1     45 degrees phase shifted clock is selected
                                          0x2     90 degrees phase shifted clock is selected
                                          0x3     135 degrees phase shifted clock is selected
                                          0x4     180 degrees phase shifted clock is selected
                                          0x5     225 degrees phase shifted clock is selected
                                          0x6     270 degrees phase shifted clock is selected
                                          0x7     315 degrees phase shifted clock is selected

        2:0    drvsel                    Select which phase shift of the clock for cclk_in_drv.          RW          0x0
                                         Note that the boot ROM programs this field to 0x3.

                                          Value                     Description
                                          0x0     Reserved
                                          0x1     45 degrees phase shifted clock is selected
                                          0x2     90 degrees phase shifted clock is selected
                                          0x3     135 degrees phase shifted clock is selected
                                          0x4     180 degrees phase shifted clock is selected
                                          0x5     225 degrees phase shifted clock is selected
                                          0x6     270 degrees phase shifted clock is selected
                                          0x7     315 degrees phase shifted clock is selected



           l3master
              Controls the L3 master HPROT AHB-Lite signal. These register bits should be updated only during system
              initialization prior to removing the peripheral from reset. They may not be changed dynamically during
              peripheral operation All fields are reset by a cold or warm reset.


                     Module Instance                    Base Address                          Register Address
           sysmgr                                 0xFFD08000                  0xFFD0810C


               Offset: 0x10C
               Access: RW



Altera Corporation                                                                                            System Manager

                                                                                                            Send Feedback
<!-- p.6-67 (pdf 285) -->
cv_5v4
2020.02.28                                                      NAND Flash Controller Register Group Register Descriptions         6-67

                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                    Bit Fields

             31        30     29      28   27     26       25      24       23     22       21    20       19    18         17      16

                                                                   Reserved

             15        14     13      12   11     10       9        8        7     6        5         4     3     2         1       0

                                                Reserved                                                  hprot hprot hprot      hprotdat
                                                                                                          cache buff_ priv_         a_0
                                                                                                            _0    0     0
                                                                                                                                  RW 0x1
                                                                                                           RW     RW      RW
                                                                                                          0x0    0x0     0x1



             l3master Fields

             Bit                   Name                                      Description                              Access     Reset
             3       hprotcache_0                If 1, L3 master accesses for the SD/MMC module are                    RW          0x0
                                                 cacheable.

             2       hprotbuff_0                 If 1, L3 master accesses for the SD/MMC module are                    RW          0x0
                                                 bufferable.

             1       hprotpriv_0                 If 1, L3 master accesses for the SD/MMC module are                    RW          0x1
                                                 privileged.

             0       hprotdata_0                 Specifies if the L3 master access is for data or opcode               RW          0x1
                                                 for the SD/MMC module.

                                                        Value                           Description
                                                  0x0                   Opcode fetch
                                                  0x1                   Data access



      NAND Flash Controller Register Group Register Descriptions
                   Registers related to NAND Flash Controller which aren't located in the NAND Flash Controller itself.
                   Offset: 0x110

                   bootstrap on page 6-68
                   Bootstrap fields sampled by NAND Flash Controller when released from reset. All fields are reset by a cold
                   or warm reset.
                   l3master on page 6-69
                   Controls the L3 master ARCACHE and AWCACHE AXI signals. These register bits should be updated
                   only during system initialization prior to removing the peripheral from reset. They may not be changed
                   dynamically during peripheral operation All fields are reset by a cold or warm reset.


 System Manager                                                                                                         Altera Corporation

         Send Feedback
<!-- p.6-68 (pdf 286) -->
                                                                                                                                  cv_5v4
    6-68         bootstrap                                                                                                     2020.02.28

           bootstrap
              Bootstrap fields sampled by NAND Flash Controller when released from reset. All fields are reset by a cold
              or warm reset.


                      Module Instance                           Base Address                          Register Address
           sysmgr                                     0xFFD08000                         0xFFD08110


                 Offset: 0x110
                 Access: RW
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.

                                                                  Bit Fields

           31         30      29      28   27    26        25     24      23     22      21    20      19     18         17     16

                                                                  Reserved

           15         14      13      12   11    10        9      8        7     6        5    4        3     2          1      0

                                                Reserved                                              tworo noloa page5       noinit
                                                                                                      waddr db0p0   12
                                                                                                                              RW 0x0
                                                                                                        RW    RW       RW
                                                                                                       0x0   0x0      0x0



           bootstrap Fields

           Bit                     Name                                    Description                             Access     Reset
           3         tworowaddr                  If 1, NAND device requires only 2 row address cycles               RW         0x0
                                                 instead of the normal 3 row address cycles.

           2         noloadb0p0                  If 1, inhibits NAND Flash Controller from loading                  RW         0x0
                                                 page 0 of block 0 of the NAND device as part of the
                                                 initialization procedure.

           1         page512                     If 1, NAND device has a 512 byte page size.                        RW         0x0

           0         noinit                      If 1, inhibits NAND Flash Controller from                          RW         0x0
                                                 performing initialization when coming out of reset.
                                                 Instead, software must program all registers
                                                 pertaining to device parameters like page size, width,
                                                 etc.




Altera Corporation                                                                                                    System Manager

                                                                                                                      Send Feedback
<!-- p.6-69 (pdf 287) -->
cv_5v4
2020.02.28                                                                                                 l3master        6-69

             l3master
                Controls the L3 master ARCACHE and AWCACHE AXI signals. These register bits should be updated
                only during system initialization prior to removing the peripheral from reset. They may not be changed
                dynamically during peripheral operation All fields are reset by a cold or warm reset.


                      Module Instance                           Base Address                      Register Address
             sysmgr                                      0xFFD08000                  0xFFD08114


                  Offset: 0x114
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                  Bit Fields

             31       30       29    28        27   26     25     24      23   22    21    20      19     18      17        16

                                                                  Reserved

             15       14       13    12        11   10     9      8        7   6      5    4        3     2        1        0

                                    Reserved                                   awcache_0                      arcache_0
                                                                                RW 0x0                         RW 0x0




 System Manager                                                                                                  Altera Corporation

         Send Feedback
<!-- p.6-70 (pdf 288) -->
                                                                                                           cv_5v4
    6-70         l3master                                                                               2020.02.28

           l3master Fields

           Bit               Name                         Description                        Access    Reset
           7:4       awcache_0      Specifies the value of the module AWCACHE signal.         RW        0x0

                                    Value                      Description
                                    0x0     Noncacheable and nonbufferable.
                                    0x1     Bufferable only.
                                    0x2     Cacheable, but do not allocate.
                                    0x3     Cacheable and bufferable, but do not allocate.
                                    0x4     Reserved.
                                    0x5     Reserved.
                                    0x6     Cacheable write-through, allocate on reads
                                            only.
                                    0x7     Cacheable write-back, allocate on reads only.
                                    0x8     Reserved.
                                    0x9     Reserved.
                                    0xa     Cacheable write-through, allocate on writes
                                            only.
                                    0xb     Cacheable write-back, allocate on writes only.
                                    0xc     Reserved.
                                    0xd     Reserved.
                                    0xe     Cacheable write-through, allocate on both
                                            reads and writes.
                                    0xf     Cacheable write-back, allocate on both reads
                                            and writes.




Altera Corporation                                                                              System Manager

                                                                                                Send Feedback
<!-- p.6-71 (pdf 289) -->
cv_5v4
2020.02.28                                                                   USB Controller Group Register Descriptions      6-71

             Bit                Name                                    Description                            Access      Reset
             3:0     arcache_0                   Specifies the value of the module ARCACHE signal.               RW         0x0

                                                  Value                      Description
                                                  0x0     Noncacheable and nonbufferable.
                                                  0x1     Bufferable only.
                                                  0x2     Cacheable, but do not allocate.
                                                  0x3     Cacheable and bufferable, but do not allocate.
                                                  0x4     Reserved.
                                                  0x5     Reserved.
                                                  0x6     Cacheable write-through, allocate on reads
                                                          only.
                                                  0x7     Cacheable write-back, allocate on reads only.
                                                  0x8     Reserved.
                                                  0x9     Reserved.
                                                  0xa     Cacheable write-through, allocate on writes
                                                          only.
                                                  0xb     Cacheable write-back, allocate on writes only.
                                                  0xc     Reserved.
                                                  0xd     Reserved.
                                                  0xe     Cacheable write-through, allocate on both
                                                          reads and writes.
                                                  0xf     Cacheable write-back, allocate on both reads
                                                          and writes.



      USB Controller Group Register Descriptions
                   Registers related to USB Controllers which aren't located inside the USB controllers themselves.
                   Offset: 0x118

                   l3master on page 6-71
                   Controls the L3 master HPROT AHB-Lite signal. These register bits should be updated only during system
                   initialization prior to removing the peripheral from reset. They may not be changed dynamically during
                   peripheral operation All fields are reset by a cold or warm reset.

             l3master
                Controls the L3 master HPROT AHB-Lite signal. These register bits should be updated only during system
                initialization prior to removing the peripheral from reset. They may not be changed dynamically during
                peripheral operation All fields are reset by a cold or warm reset.




 System Manager                                                                                                    Altera Corporation

         Send Feedback
<!-- p.6-72 (pdf 290) -->
                                                                                                                                    cv_5v4
    6-72         l3master                                                                                                        2020.02.28

                      Module Instance                           Base Address                           Register Address
           sysmgr                                        0xFFD08000                       0xFFD08118


                 Offset: 0x118
                 Access: RW
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.

                                                                   Bit Fields

           31         30      29      28       27   26     25     24       23     22      21    20      19     18         17      16

                                                                  Reserved

           15         14      13      12       11   10      9     8         7     6        5     4       3     2          1       0

                                    Reserved                             hprot hprot hprot hprot hprot hprot hprot             hprotdat
                                                                         cache cache buff_ buff_ priv_ priv_ data_                a_0
                                                                           _1    _0    1     0     1     0     1
                                                                                                                                RW 0x1
                                                                           RW     RW       RW    RW      RW    RW       RW
                                                                          0x0    0x0      0x0   0x0     0x1   0x1      0x1



           l3master Fields

           Bit                     Name                                     Description                             Access     Reset
           7         hprotcache_1                   If 1, L3 master accesses for the USB modules are                 RW          0x0
                                                    cacheable. The field array index corresponds to the
                                                    USB index.

           6         hprotcache_0                   If 1, L3 master accesses for the USB modules are                 RW          0x0
                                                    cacheable. The field array index corresponds to the
                                                    USB index.

           5         hprotbuff_1                    If 1, L3 master accesses for the USB modules are                 RW          0x0
                                                    bufferable. The field array index corresponds to the
                                                    USB index.

           4         hprotbuff_0                    If 1, L3 master accesses for the USB modules are                 RW          0x0
                                                    bufferable. The field array index corresponds to the
                                                    USB index.

           3         hprotpriv_1                    If 1, L3 master accesses for the USB modules are                 RW          0x1
                                                    privileged. The field array index corresponds to the
                                                    USB index.

           2         hprotpriv_0                    If 1, L3 master accesses for the USB modules are                 RW          0x1
                                                    privileged. The field array index corresponds to the
                                                    USB index.



Altera Corporation                                                                                                     System Manager

                                                                                                                       Send Feedback
<!-- p.6-73 (pdf 291) -->
cv_5v4
2020.02.28                                                          ECC Management Register Group Register Descriptions        6-73

             Bit                 Name                                      Description                           Access      Reset
             1        hprotdata_1                   Specifies if the L3 master access is for data or opcode        RW         0x1
                                                    for the USB modules. The field array index
                                                    corresponds to the USB index.

                                                          Value                      Description
                                                    0x0                Opcode fetch
                                                    0x1                Data access

             0        hprotdata_0                   Specifies if the L3 master access is for data or opcode        RW         0x1
                                                    for the USB modules. The field array index
                                                    corresponds to the USB index.

                                                          Value                      Description
                                                    0x0                Opcode fetch
                                                    0x1                Data access



      ECC Management Register Group Register Descriptions
                   ECC error status and control for all ECC-protected HPS RAM blocks.
                   Offset: 0x140

                   l2 on page 6-74
                   This register is used to enable ECC on the L2 Data RAM. ECC errors can be injected into the write path
                   using bits in this register. This register is reset by a cold reset (ignores warm reset). The interrupt status of
                   the L2 ECC single/double bit error is handled in the General Interrupt Controller (GIC).
                   ocram on page 6-75
                   This register is used to enable ECC on the On-chip RAM. ECC errors can be injected into the write path
                   using bits in this register. This register contains interrupt status of the ECC single/double bit error. Only
                   reset by a cold reset (ignores warm reset).
                   usb0 on page 6-76
                   This register is used to enable ECC on the USB0 RAM. ECC errors can be injected into the write path
                   using bits in this register. This register contains interrupt status of the ECC single/double bit error. Only
                   reset by a cold reset (ignores warm reset).
                   usb1 on page 6-77
                   This register is used to enable ECC on the USB1 RAM. ECC errors can be injected into the write path
                   using bits in this register. This register contains interrupt status of the ECC single/double bit error. Only
                   reset by a cold reset (ignores warm reset).
                   emac0 on page 6-78
                   This register is used to enable ECC on the EMAC0 RAM. ECC errors can be injected into the write path
                   using bits in this register. This register contains interrupt status of the ECC single/double bit error. Only
                   reset by a cold reset (ignores warm reset).




 System Manager                                                                                                      Altera Corporation

         Send Feedback
<!-- p.6-74 (pdf 292) -->
                                                                                                                              cv_5v4
    6-74        l2                                                                                                         2020.02.28

                emac1 on page 6-80
                This register is used to enable ECC on the EMAC1 RAM. ECC errors can be injected into the write path
                using bits in this register. This register contains interrupt status of the ECC single/double bit error. Only
                reset by a cold reset (ignores warm reset).
                dma on page 6-82
                This register is used to enable ECC on the DMA RAM. ECC errors can be injected into the write path
                using bits in this register. This register contains interrupt status of the ECC single/double bit error. Only
                reset by a cold reset (ignores warm reset).
                can0 on page 6-83
                This register is used to enable ECC on the CAN0 RAM. ECC errors can be injected into the write path
                using bits in this register. This register contains interrupt status of the ECC single/double bit error. Only
                reset by a cold reset (ignores warm reset).
                can1 on page 6-84
                This register is used to enable ECC on the CAN1 RAM. ECC errors can be injected into the write path
                using bits in this register. This register contains interrupt status of the ECC single/double bit error. Only
                reset by a cold reset (ignores warm reset).
                nand on page 6-85
                This register is used to enable ECC on the NAND RAM. ECC errors can be injected into the write path
                using bits in this register. This register contains interrupt status of the ECC single/double bit error. Only
                reset by a cold reset (ignores warm reset).
                qspi on page 6-87
                This register is used to enable ECC on the QSPI RAM. ECC errors can be injected into the write path
                using bits in this register. This register contains interrupt status of the ECC single/double bit error. Only
                reset by a cold reset (ignores warm reset).
                sdmmc on page 6-88
                This register is used to enable ECC on the SDMMC RAM.ECC errors can be injected into the write path
                using bits in this register. Only reset by a cold reset (ignores warm reset).

           l2
                This register is used to enable ECC on the L2 Data RAM. ECC errors can be injected into the write path
                using bits in this register. This register is reset by a cold reset (ignores warm reset). The interrupt status of
                the L2 ECC single/double bit error is handled in the General Interrupt Controller (GIC).


                     Module Instance                                 Base Address                         Register Address
           sysmgr                                     0xFFD08000                                    0xFFD08140


                Offset: 0x140
                Access: RW
                Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                           software or hardware. Any area of the memory map that is not explicitly defined as a register
                           space or accessible memory is considered reserved.




Altera Corporation                                                                                                 System Manager

                                                                                                                  Send Feedback
<!-- p.6-75 (pdf 293) -->
cv_5v4
2020.02.28                                                                                                         ocram      6-75

                                                                 Bit Fields

             31        30       29      28   27   26     25      24      23     22      21    20      19     18         17     16

                                                                 Reserved

             15        14       13      12   11   10      9      8        7     6        5    4        3     2          1      0

                                                    Reserved                                                injd     injs      en
                                                                                                             RW       RW     RW 0x0
                                                                                                            0x0      0x0



             l2 Fields

             Bit                     Name                                 Description                             Access     Reset
             2       injd                         Changing this bit from zero to one injects a double,             RW         0x0
                                                  non-correctable error into the L2 Data RAM. This
                                                  only injects one double bit error into the L2 Data
                                                  RAM.

             1       injs                         Changing this bit from zero to one injects a single,             RW         0x0
                                                  correctable error into the L2 Data RAM. This only
                                                  injects one error into the L2 Data RAM.

             0       en                           Enable ECC for L2 Data RAM                                       RW         0x0



             ocram
                 This register is used to enable ECC on the On-chip RAM. ECC errors can be injected into the write path
                 using bits in this register. This register contains interrupt status of the ECC single/double bit error. Only
                 reset by a cold reset (ignores warm reset).


                         Module Instance                       Base Address                          Register Address
             sysmgr                                    0xFFD08000                       0xFFD08144


                   Offset: 0x144
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.




 System Manager                                                                                                     Altera Corporation

         Send Feedback
<!-- p.6-76 (pdf 294) -->
                                                                                                                                cv_5v4
    6-76         usb0                                                                                                        2020.02.28

                                                                Bit Fields

           31         30      29      28   27    26      25     24      23     22      21    20      19     18         17     16

                                                                Reserved

           15         14      13      12   11    10      9      8        7     6        5    4        3     2          1      0

                                            Reserved                                        derr    serr   injd     injs      en
                                                                                             RW       RW    RW       RW     RW 0x0
                                                                                            0x0      0x0   0x0      0x0



           ocram Fields

           Bit                     Name                                  Description                             Access     Reset
           4         derr                       This bit is an interrupt status bit for On-chip RAM               RW         0x0
                                                ECC double bit, non-correctable error. It is set by
                                                hardware when double bit, non-correctable error
                                                occurs in On-chip RAM. Software needs to write 1
                                                into this bit to clear the interrupt status.

           3         serr                       This bit is an interrupt status bit for On-chip RAM               RW         0x0
                                                ECC single, correctable error. It is set by hardware
                                                when single, correctable error occurs in On-chip
                                                RAM. Software needs to write 1 into this bit to clear
                                                the interrupt status.

           2         injd                       Changing this bit from zero to one injects a double,              RW         0x0
                                                non-correctable error into the On-chip RAM. This
                                                only injects one double bit error into the On-chip
                                                RAM.

           1         injs                       Changing this bit from zero to one injects a single,              RW         0x0
                                                correctable error into the On-chip RAM. This only
                                                injects one error into the On-chip RAM.

           0         en                         Enable ECC for On-chip RAM                                        RW         0x0



           usb0
              This register is used to enable ECC on the USB0 RAM. ECC errors can be injected into the write path
              using bits in this register. This register contains interrupt status of the ECC single/double bit error. Only
              reset by a cold reset (ignores warm reset).


                        Module Instance                       Base Address                          Register Address
           sysmgr                                      0xFFD08000                      0xFFD08148


                 Offset: 0x148
                 Access: RW



Altera Corporation                                                                                                  System Manager

                                                                                                                    Send Feedback
<!-- p.6-77 (pdf 295) -->
cv_5v4
2020.02.28                                                                                                         usb1      6-77

                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                Bit Fields

             31        30    29      28    27     26     25     24      23     22      21    20      19     18         17     16

                                                                Reserved

             15        14    13      12    11     10     9      8        7     6        5    4        3      2         1      0

                                            Reserved                                        derr    serr   injd     injs      en
                                                                                             RW       RW     RW      RW     RW 0x0
                                                                                            0x0      0x0    0x0     0x0



             usb0 Fields

             Bit                  Name                                   Description                             Access     Reset
             4       derr                        This bit is an interrupt status bit for USB0 RAM ECC             RW         0x0
                                                 double bit, non-correctable error. It is set by hardware
                                                 when double bit, non-correctable error occurs in
                                                 USB0 RAM. Software needs to write 1 into this bit to
                                                 clear the interrupt status.

             3       serr                        This bit is an interrupt status bit for USB0 RAM ECC             RW         0x0
                                                 single, correctable error. It is set by hardware when
                                                 single, correctable error occurs in USB0 RAM.
                                                 Software needs to write 1 into this bit to clear the
                                                 interrupt status.

             2       injd                        Changing this bit from zero to one injects a double,             RW         0x0
                                                 non-correctable error into the USB0 RAM. This only
                                                 injects one double bit error into the USB0 RAM.

             1       injs                        Changing this bit from zero to one injects a single,             RW         0x0
                                                 correctable error into the USB0 RAM. This only
                                                 injects one error into the USB0 RAM.

             0       en                          Enable ECC for USB0 RAM                                          RW         0x0



             usb1
                This register is used to enable ECC on the USB1 RAM. ECC errors can be injected into the write path
                using bits in this register. This register contains interrupt status of the ECC single/double bit error. Only
                reset by a cold reset (ignores warm reset).


                       Module Instance                        Base Address                          Register Address
             sysmgr                                    0xFFD08000                      0xFFD0814C



 System Manager                                                                                                    Altera Corporation

         Send Feedback
<!-- p.6-78 (pdf 296) -->
                                                                                                                               cv_5v4
    6-78         emac0                                                                                                      2020.02.28

                 Offset: 0x14C
                 Access: RW
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.

                                                               Bit Fields

           31         30      29      28   27    26    25     24       23     22      21    20     19      18         17     16

                                                              Reserved

           15         14      13      12   11    10     9      8        7     6       5     4      3        2         1      0

                                            Reserved                                       derr   serr   injd      injs      en
                                                                                            RW     RW       RW      RW     RW 0x0
                                                                                           0x0    0x0      0x0     0x0



           usb1 Fields

           Bit                     Name                                 Description                             Access     Reset
           4         derr                       This bit is an interrupt status bit for USB1 RAM ECC             RW         0x0
                                                double bit, non-correctable error. It is set by hardware
                                                when double bit, non-correctable error occurs in
                                                USB1 RAM. Software needs to write 1 into this bit to
                                                clear the interrupt status.

           3         serr                       This bit is an interrupt status bit for USB1 RAM ECC             RW         0x0
                                                single, correctable error. It is set by hardware when
                                                single, correctable error occurs in USB1 RAM.
                                                Software needs to write 1 into this bit to clear the
                                                interrupt status.

           2         injd                       Changing this bit from zero to one injects a double,             RW         0x0
                                                non-correctable error into the USB1 RAM. This only
                                                injects one double bit error into the USB1 RAM.

           1         injs                       Changing this bit from zero to one injects a single,             RW         0x0
                                                correctable error into the USB1 RAM. This only
                                                injects one error into the USB1 RAM.

           0         en                         Enable ECC for USB1 RAM                                          RW         0x0



           emac0
              This register is used to enable ECC on the EMAC0 RAM. ECC errors can be injected into the write path
              using bits in this register. This register contains interrupt status of the ECC single/double bit error. Only
              reset by a cold reset (ignores warm reset).




Altera Corporation                                                                                                 System Manager

                                                                                                                   Send Feedback
<!-- p.6-79 (pdf 297) -->
cv_5v4
2020.02.28                                                                                                       emac0       6-79

                       Module Instance                        Base Address                          Register Address
             sysmgr                                    0xFFD08000                      0xFFD08150


                   Offset: 0x150
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                Bit Fields

             31        30       29      28   27   26     25     24      23     22      21    20      19     18         17     16

                                                                Reserved

             15        14       13      12   11   10     9      8        7     6        5     4       3     2          1      0

                                 Reserved                     rxfif rxfif txfif txfif rxfif rxfif txfif txfif                 en
                                                              oderr oserr oderr oserr oinjd oinjs oinjd oinjs
                                                                                                                            RW 0x0
                                                                RW      RW     RW       RW    RW      RW    RW       RW
                                                               0x0     0x0    0x0      0x0   0x0     0x0   0x0      0x0



             emac0 Fields

             Bit                     Name                                Description                             Access     Reset
             8       rxfifoderr                   This bit is an interrupt status bit for EMAC0 RXFIFO            RW         0x0
                                                  RAM ECC double bit, non-correctable error. It is set
                                                  by hardware when double bit, non-correctable error
                                                  occurs in EMAC0 RXFIFO RAM. Software needs to
                                                  write 1 into this bit to clear the interrupt status.

             7       rxfifoserr                   This bit is an interrupt status bit for EMAC0 RXFIFO            RW         0x0
                                                  RAM ECC single, correctable error. It is set by
                                                  hardware when single, correctable error occurs in
                                                  EMAC0 RXFIFO RAM. Software needs to write 1
                                                  into this bit to clear the interrupt status.

             6       txfifoderr                   This bit is an interrupt status bit for EMAC0 TXFIFO            RW         0x0
                                                  RAM ECC double bit, non-correctable error. It is set
                                                  by hardware when double bit, non-correctable error
                                                  occurs in EMAC0 TXFIFO RAM. Software needs to
                                                  write 1 into this bit to clear the interrupt status.

             5       txfifoserr                   This bit is an interrupt status bit for EMAC0 TXFIFO            RW         0x0
                                                  RAM ECC single, correctable error. It is set by
                                                  hardware when single, correctable error occurs in
                                                  EMAC0 TXFIFO RAM. Software needs to write 1
                                                  into this bit to clear the interrupt status.



 System Manager                                                                                                    Altera Corporation

         Send Feedback
<!-- p.6-80 (pdf 298) -->
                                                                                                                              cv_5v4
    6-80         emac1                                                                                                     2020.02.28

           Bit                     Name                                Description                             Access     Reset
           4         rxfifoinjd                 Changing this bit from zero to one injects a double,            RW         0x0
                                                non-correctable error into the EMAC0 RXFIFO
                                                RAM. This only injects one double bit error into the
                                                EMAC0 RXFIFO RAM.

           3         rxfifoinjs                 Changing this bit from zero to one injects a single,            RW         0x0
                                                correctable error into the EMAC0 RXFIFO RAM.
                                                This only injects one error into the EMAC0 RXFIFO
                                                RAM.

           2         txfifoinjd                 Changing this bit from zero to one injects a double,            RW         0x0
                                                non-correctable error into the EMAC0 TXFIFO
                                                RAM. This only injects one double bit error into the
                                                EMAC0 TXFIFO RAM.

           1         txfifoinjs                 Changing this bit from zero to one injects a single,            RW         0x0
                                                correctable error into the EMAC0 TXFIFO RAM.
                                                This only injects one error into the EMAC0 TXFIFO
                                                RAM.

           0         en                         Enable ECC for EMAC0 RAM                                        RW         0x0



           emac1
              This register is used to enable ECC on the EMAC1 RAM. ECC errors can be injected into the write path
              using bits in this register. This register contains interrupt status of the ECC single/double bit error. Only
              reset by a cold reset (ignores warm reset).


                      Module Instance                       Base Address                          Register Address
           sysmgr                                    0xFFD08000                      0xFFD08154


                 Offset: 0x154
                 Access: RW
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.

                                                              Bit Fields

           31         30      29      28   27   26     25     24      23     22      21    20      19     18         17     16

                                                              Reserved

           15         14      13      12   11   10     9      8        7     6        5     4       3     2          1      0

                               Reserved                     rxfif rxfif txfif txfif rxfif rxfif txfif txfif                 en
                                                            oderr oserr oderr oserr oinjd oinjs oinjd oinjs
                                                                                                                          RW 0x0
                                                              RW      RW     RW       RW    RW      RW    RW       RW
                                                             0x0     0x0    0x0      0x0   0x0     0x0   0x0      0x0




Altera Corporation                                                                                                System Manager

                                                                                                                  Send Feedback
<!-- p.6-81 (pdf 299) -->
cv_5v4
2020.02.28                                                                                emac1       6-81

             emac1 Fields

             Bit            Name                        Description                       Access    Reset
             8     rxfifoderr      This bit is an interrupt status bit for EMAC1 RXFIFO    RW        0x0
                                   RAM ECC double bit, non-correctable error. It is set
                                   by hardware when double bit, non-correctable error
                                   occurs in EMAC1 RXFIFO RAM. Software needs to
                                   write 1 into this bit to clear the interrupt status.

             7     rxfifoserr      This bit is an interrupt status bit for EMAC1 RXFIFO    RW        0x0
                                   RAM ECC single, correctable error. It is set by
                                   hardware when single, correctable error occurs in
                                   EMAC1 RXFIFO RAM. Software needs to write 1
                                   into this bit to clear the interrupt status.

             6     txfifoderr      This bit is an interrupt status bit for EMAC1 TXFIFO    RW        0x0
                                   RAM ECC double bit, non-correctable error. It is set
                                   by hardware when double bit, non-correctable error
                                   occurs in EMAC1 TXFIFO RAM. Software needs to
                                   write 1 into this bit to clear the interrupt status.

             5     txfifoserr      This bit is an interrupt status bit for EMAC1 TXFIFO    RW        0x0
                                   RAM ECC single, correctable error. It is set by
                                   hardware when single, correctable error occurs in
                                   EMAC1 TXFIFO RAM. Software needs to write 1
                                   into this bit to clear the interrupt status.

             4     rxfifoinjd      Changing this bit from zero to one injects a double,    RW        0x0
                                   non-correctable error into the EMAC1 RXFIFO
                                   RAM. This only injects one double bit error into the
                                   EMAC1 RXFIFO RAM.

             3     rxfifoinjs      Changing this bit from zero to one injects a single,    RW        0x0
                                   correctable error into the EMAC1 RXFIFO RAM.
                                   This only injects one error into the EMAC1 RXFIFO
                                   RAM.

             2     txfifoinjd      Changing this bit from zero to one injects a double,    RW        0x0
                                   non-correctable error into the EMAC1 TXFIFO
                                   RAM. This only injects one double bit error into the
                                   EMAC1 TXFIFO RAM.

             1     txfifoinjs      Changing this bit from zero to one injects a single,    RW        0x0
                                   correctable error into the EMAC1 TXFIFO RAM.
                                   This only injects one error into the EMAC1 TXFIFO
                                   RAM.

             0     en              Enable ECC for EMAC1 RAM                                RW        0x0




 System Manager                                                                             Altera Corporation

         Send Feedback
<!-- p.6-82 (pdf 300) -->
                                                                                                                                cv_5v4
    6-82         dma                                                                                                         2020.02.28

           dma
             This register is used to enable ECC on the DMA RAM. ECC errors can be injected into the write path
             using bits in this register. This register contains interrupt status of the ECC single/double bit error. Only
             reset by a cold reset (ignores warm reset).


                       Module Instance                        Base Address                          Register Address
           sysmgr                                      0xFFD08000                      0xFFD08158


                 Offset: 0x158
                 Access: RW
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.

                                                                Bit Fields

           31          30     29      28   27    26      25     24      23     22      21    20      19     18         17     16

                                                                Reserved

           15          14     13      12   11    10      9      8        7     6        5    4        3     2          1      0

                                            Reserved                                        derr    serr   injd     injs      en
                                                                                             RW       RW    RW       RW     RW 0x0
                                                                                            0x0      0x0   0x0      0x0



           dma Fields

           Bit                     Name                                  Description                             Access     Reset
           4         derr                       This bit is an interrupt status bit for DMA RAM ECC               RW         0x0
                                                double bit, non-correctable error. It is set by hardware
                                                when double bit, non-correctable error occurs in
                                                DMA RAM. Software needs to write 1 into this bit to
                                                clear the interrupt status.

           3         serr                       This bit is an interrupt status bit for DMA RAM ECC               RW         0x0
                                                single, correctable error. It is set by hardware when
                                                single, correctable error occurs in DMA RAM.
                                                Software needs to write 1 into this bit to clear the
                                                interrupt status.

           2         injd                       Changing this bit from zero to one injects a double,              RW         0x0
                                                non-correctable error into the DMA RAM. This only
                                                injects one double bit error into the DMA RAM.

           1         injs                       Changing this bit from zero to one injects a single,              RW         0x0
                                                correctable error into the DMA RAM. This only
                                                injects one error into the DMA RAM.



Altera Corporation                                                                                                  System Manager

                                                                                                                    Send Feedback
<!-- p.6-83 (pdf 301) -->
cv_5v4
2020.02.28                                                                                                           can0      6-83

             Bit                     Name                                  Description                             Access     Reset
             0       en                           Enable ECC for DMA RAM                                            RW         0x0



             can0
                This register is used to enable ECC on the CAN0 RAM. ECC errors can be injected into the write path
                using bits in this register. This register contains interrupt status of the ECC single/double bit error. Only
                reset by a cold reset (ignores warm reset).


                       Module Instance                          Base Address                          Register Address
             sysmgr                                      0xFFD08000                      0xFFD0815C


                   Offset: 0x15C
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30       29      28   27    26      25     24      23     22      21    20      19     18         17     16

                                                                  Reserved

             15        14       13      12   11    10      9      8        7     6        5    4        3     2          1      0

                                              Reserved                                        derr    serr   injd     injs      en
                                                                                               RW       RW    RW       RW     RW 0x0
                                                                                              0x0      0x0   0x0      0x0



             can0 Fields

             Bit                     Name                                  Description                             Access     Reset
             4       derr                         This bit is an interrupt status bit for CAN0 RAM ECC              RW         0x0
                                                  double bit, non-correctable error. It is set by hardware
                                                  when double bit, non-correctable error occurs in
                                                  CAN0 RAM. Software needs to write 1 into this bit to
                                                  clear the interrupt status.

             3       serr                         This bit is an interrupt status bit for CAN0 RAM ECC              RW         0x0
                                                  single, correctable error. It is set by hardware when
                                                  single, correctable error occurs in CAN0 RAM.
                                                  Software needs to write 1 into this bit to clear the
                                                  interrupt status.




 System Manager                                                                                                      Altera Corporation

         Send Feedback
<!-- p.6-84 (pdf 302) -->
                                                                                                                                cv_5v4
    6-84         can1                                                                                                        2020.02.28

           Bit                     Name                                  Description                             Access     Reset
           2         injd                       Changing this bit from zero to one injects a double,              RW         0x0
                                                non-correctable error into the CAN0 RAM. This only
                                                injects one double bit error into the CAN0 RAM.

           1         injs                       Changing this bit from zero to one injects a single,              RW         0x0
                                                correctable error into the CAN0 RAM. This only
                                                injects one error into the CAN0 RAM.

           0         en                         Enable ECC for CAN0 RAM                                           RW         0x0



           can1
              This register is used to enable ECC on the CAN1 RAM. ECC errors can be injected into the write path
              using bits in this register. This register contains interrupt status of the ECC single/double bit error. Only
              reset by a cold reset (ignores warm reset).


                        Module Instance                       Base Address                          Register Address
           sysmgr                                      0xFFD08000                      0xFFD08160


                 Offset: 0x160
                 Access: RW
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.

                                                                Bit Fields

           31           30    29      28   27    26      25     24      23     22      21    20      19     18         17     16

                                                                Reserved

           15           14    13      12   11    10      9      8        7     6        5    4        3     2          1      0

                                            Reserved                                        derr    serr   injd     injs      en
                                                                                             RW       RW    RW       RW     RW 0x0
                                                                                            0x0      0x0   0x0      0x0



           can1 Fields

           Bit                     Name                                  Description                             Access     Reset
           4         derr                       This bit is an interrupt status bit for CAN1 RAM ECC              RW         0x0
                                                double bit, non-correctable error. It is set by hardware
                                                when double bit, non-correctable error occurs in
                                                CAN1 RAM. Software needs to write 1 into this bit to
                                                clear the interrupt status.




Altera Corporation                                                                                                  System Manager

                                                                                                                    Send Feedback
<!-- p.6-85 (pdf 303) -->
cv_5v4
2020.02.28                                                                                                           nand       6-85

             Bit                     Name                                   Description                             Access     Reset
             3        serr                          This bit is an interrupt status bit for CAN1 RAM ECC             RW         0x0
                                                    single, correctable error. It is set by hardware when
                                                    single, correctable error occurs in CAN1 RAM.
                                                    Software needs to write 1 into this bit to clear the
                                                    interrupt status.

             2        injd                          Changing this bit from zero to one injects a double,             RW         0x0
                                                    non-correctable error into the CAN1 RAM. This only
                                                    injects one double bit error into the CAN1 RAM.

             1        injs                          Changing this bit from zero to one injects a single,             RW         0x0
                                                    correctable error into the CAN1 RAM. This only
                                                    injects one error into the CAN1 RAM.

             0        en                            Enable ECC for CAN1 RAM                                          RW         0x0



             nand
                This register is used to enable ECC on the NAND RAM. ECC errors can be injected into the write path
                using bits in this register. This register contains interrupt status of the ECC single/double bit error. Only
                reset by a cold reset (ignores warm reset).


                        Module Instance                         Base Address                           Register Address
             sysmgr                                      0xFFD08000                       0xFFD08164


                   Offset: 0x164
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                   Bit Fields

             31         30      29      28    27    26     25     24       23     22      21    20      19     18         17     16

                                                                  Reserved

             15         14      13      12    11    10      9      8        7     6        5     4       3     2          1      0

                   Reserved            rdfif rdfif wrfif wrfif eccbu eccbu rdfif rdfif wrfif wrfif eccbu eccbu                   en
                                       oderr oserr oderr oserr fderr fserr oinjd oinjs oinjd oinjs finjd finjs
                                                                                                                               RW 0x0
                                        RW    RW    RW     RW     RW       RW     RW       RW    RW      RW    RW       RW
                                       0x0   0x0   0x0    0x0    0x0      0x0    0x0      0x0   0x0     0x0   0x0      0x0




 System Manager                                                                                                       Altera Corporation

         Send Feedback
<!-- p.6-86 (pdf 304) -->
                                                                                                          cv_5v4
    6-86         nand                                                                                  2020.02.28

           nand Fields

           Bit               Name                        Description                        Access    Reset
           12        rdfifoderr     This bit is an interrupt status bit for NAND RDFIFO      RW        0x0
                                    RAM ECC double bit, non-correctable error. It is set
                                    by hardware when double bit, non-correctable error
                                    occurs in NAND RDFIFO RAM. Software needs to
                                    write 1 into this bit to clear the interrupt status.

           11        rdfifoserr     This bit is an interrupt status bit for NAND RDFIFO      RW        0x0
                                    RAM ECC single, correctable error. It is set by
                                    hardware when single, correctable error occurs in
                                    NAND RDFIFO RAM. Software needs to write 1 into
                                    this bit to clear the interrupt status.

           10        wrfifoderr     This bit is an interrupt status bit for NAND WRFIFO      RW        0x0
                                    RAM ECC double bit, non-correctable error. It is set
                                    by hardware when double bit, non-correctable error
                                    occurs in NAND WRFIFO RAM. Software needs to
                                    write 1 into this bit to clear the interrupt status.

           9         wrfifoserr     This bit is an interrupt status bit for NAND WRFIFO      RW        0x0
                                    RAM ECC single, correctable error. It is set by
                                    hardware when single, correctable error occurs in
                                    NAND WRFIFO RAM. Software needs to write 1 into
                                    this bit to clear the interrupt status.

           8         eccbufderr     This bit is an interrupt status bit for NAND             RW        0x0
                                    ECCBUFFER RAM ECC double bit, non-correctable
                                    error. It is set by hardware when double bit, non-
                                    correctable error occurs in NAND ECCBUFFER
                                    RAM. Software needs to write 1 into this bit to clear
                                    the interrupt status.

           7         eccbufserr     This bit is an interrupt status bit for NAND             RW        0x0
                                    ECCBUFFER RAM ECC single, correctable error. It is
                                    set by hardware when single, correctable error occurs
                                    in NAND ECCBUFFER RAM. Software needs to
                                    write 1 into this bit to clear the interrupt status.

           6         rdfifoinjd     Changing this bit from zero to one injects a double,     RW        0x0
                                    non-correctable error into the NAND RDFIFO RAM.
                                    This only injects one double bit error into the NAND
                                    RDFIFO RAM.

           5         rdfifoinjs     Changing this bit from zero to one injects a single,     RW        0x0
                                    correctable error into the NAND RDFIFO RAM. This
                                    only injects one error into the NAND RDFIFO RAM.




Altera Corporation                                                                             System Manager

                                                                                               Send Feedback
<!-- p.6-87 (pdf 305) -->
cv_5v4
2020.02.28                                                                                                           qspi      6-87

             Bit                     Name                                  Description                             Access     Reset
             4       wrfifoinjd                   Changing this bit from zero to one injects a double,              RW         0x0
                                                  non-correctable error into the NAND WRFIFO
                                                  RAM. This only injects one double bit error into the
                                                  NAND WRFIFO RAM.

             3       wrfifoinjs                   Changing this bit from zero to one injects a single,              RW         0x0
                                                  correctable error into the NAND WRFIFO RAM.
                                                  This only injects one error into the NAND WRFIFO
                                                  RAM.

             2       eccbufinjd                   Changing this bit from zero to one injects a double,              RW         0x0
                                                  non-correctable error into the NAND ECCBUFFER
                                                  RAM. This only injects one double bit error into the
                                                  NAND ECCBUFFER RAM.

             1       eccbufinjs                   Changing this bit from zero to one injects a single,              RW         0x0
                                                  correctable error into the NAND ECCBUFFER RAM.
                                                  This only injects one error into the NAND
                                                  ECCBUFFER RAM.

             0       en                           Enable ECC for NAND RAM                                           RW         0x0



             qspi
                This register is used to enable ECC on the QSPI RAM. ECC errors can be injected into the write path
                using bits in this register. This register contains interrupt status of the ECC single/double bit error. Only
                reset by a cold reset (ignores warm reset).


                       Module Instance                          Base Address                          Register Address
             sysmgr                                      0xFFD08000                      0xFFD08168


                   Offset: 0x168
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30       29      28   27    26      25     24      23     22      21    20      19     18         17     16

                                                                  Reserved

             15        14       13      12   11    10      9      8        7     6        5    4        3     2          1      0

                                              Reserved                                        derr    serr   injd     injs      en
                                                                                               RW       RW    RW       RW     RW 0x0
                                                                                              0x0      0x0   0x0      0x0



 System Manager                                                                                                      Altera Corporation

         Send Feedback
<!-- p.6-88 (pdf 306) -->
                                                                                                                         cv_5v4
    6-88         sdmmc                                                                                                2020.02.28

           qspi Fields

           Bit                Name                                   Description                          Access     Reset
           4         derr                      This bit is an interrupt status bit for QSPI RAM ECC         RW        0x0
                                               double bit, non-correctable error. It is set by hardware
                                               when double bit, non-correctable error occurs in
                                               QSPI RAM. Software needs to write 1 into this bit to
                                               clear the interrupt status.

           3         serr                      This bit is an interrupt status bit for QSPI RAM ECC         RW        0x0
                                               single, correctable error. It is set by hardware when
                                               single, correctable error occurs in QSPI RAM.
                                               Software needs to write 1 into this bit to clear the
                                               interrupt status.

           2         injd                      Changing this bit from zero to one injects a double,         RW        0x0
                                               non-correctable error into the QSPI RAM. This only
                                               injects one double bit error into the QSPI RAM.

           1         injs                      Changing this bit from zero to one injects a single,         RW        0x0
                                               correctable error into the QSPI RAM. This only
                                               injects one error into the QSPI RAM.

           0         en                        Enable ECC for QSPI RAM                                      RW        0x0



           sdmmc
              This register is used to enable ECC on the SDMMC RAM.ECC errors can be injected into the write path
              using bits in this register. Only reset by a cold reset (ignores warm reset).


                      Module Instance                      Base Address                         Register Address
           sysmgr                                  0xFFD08000                      0xFFD0816C


                 Offset: 0x16C
                 Access: RW
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.




Altera Corporation                                                                                            System Manager

                                                                                                              Send Feedback
<!-- p.6-89 (pdf 307) -->
cv_5v4
2020.02.28                                                                                                 sdmmc       6-89

                                                            Bit Fields

             31     30      29      28   27   26     25     24      23     22      21    20    19    18          17     16

                                                            Reserved

             15     14      13      12   11   10     9      8        7     6        5     4     3     2          1      0

                             Reserved                     derrp serrp derrp serrp injdp injsp injdp injsp               en
                                                           ortb ortb orta orta ortb ortb orta orta
                                                                                                                      RW 0x0
                                                            RW      RW     RW       RW    RW    RW    RW      RW
                                                           0x0     0x0    0x0      0x0   0x0   0x0   0x0     0x0



             sdmmc Fields

             Bit                 Name                                Description                          Access      Reset
             8     derrportb                  This bit is an interrupt status bit for SDMMC Port B          RW         0x0
                                              RAM ECC double bit, non-correctable error. It is set
                                              by hardware when double bit, non-correctable error
                                              occurs in SDMMC Port B RAM. Software needs to
                                              write 1 into this bit to clear the interrupt status.

             7     serrportb                  This bit is an interrupt status bit for SDMMC Port B          RW         0x0
                                              RAM ECC single, correctable error. It is set by
                                              hardware when single, correctable error occurs in
                                              SDMMC Port B RAM. Software needs to write 1 into
                                              this bit to clear the interrupt status.

             6     derrporta                  This bit is an interrupt status bit for SDMMC Port A          RW         0x0
                                              RAM ECC double bit, non-correctable error. It is set
                                              by hardware when double bit, non-correctable error
                                              occurs in SDMMC Port A RAM. Software needs to
                                              write 1 into this bit to clear the interrupt status.

             5     serrporta                  This bit is an interrupt status bit for SDMMC Port A          RW         0x0
                                              RAM ECC single, correctable error. It is set by
                                              hardware when single, correctable error occurs in
                                              SDMMC Port A RAM. Software needs to write 1 into
                                              this bit to clear the interrupt status.

             4     injdportb                  Changing this bit from zero to one injects a double,          RW         0x0
                                              non-correctable error into the SDMMC RAM at Port
                                              B. This only injects one double bit error into the
                                              SDMMC RAM at Port B.

             3     injsportb                  Changing this bit from zero to one injects a single,          RW         0x0
                                              correctable error into the SDMMC RAM at Port B.
                                              This only injects one error into the SDMMC RAM at
                                              Port B.




 System Manager                                                                                              Altera Corporation

         Send Feedback
<!-- p.6-90 (pdf 308) -->
                                                                                                                       cv_5v4
    6-90         Pin Mux Control Group Register Descriptions                                                        2020.02.28

           Bit                 Name                                    Description                       Access    Reset
           2         injdporta                    Changing this bit from zero to one injects a double,    RW        0x0
                                                  non-correctable error into the SDMMC RAM at Port
                                                  A. This only injects one double bit error into the
                                                  SDMMC RAM at Port A.

           1         injsporta                    Changing this bit from zero to one injects a single,    RW        0x0
                                                  correctable error into the SDMMC RAM at Port A.
                                                  This only injects one error into the SDMMC RAM at
                                                  Port A.

           0         en                           Enable ECC for SDMMC RAM                                RW        0x0



      Pin Mux Control Group Register Descriptions
                 Controls Pin Mux selections NOTE: These registers should not be modified after IO configuration.There is
                 no support for dynamically changing the Pin Mux selections.
                 Offset: 0x400

                 EMACIO0 on page 6-108
                 This register is used to control the peripherals connected to emac0_tx_clk Only reset by a cold reset
                 (ignores warm reset). NOTE: These registers should not be modified after IO configuration.There is no
                 support for dynamically changing the Pin Mux selections.
                 EMACIO1 on page 6-108
                 This register is used to control the peripherals connected to emac0_tx_d0 Only reset by a cold reset
                 (ignores warm reset). NOTE: These registers should not be modified after IO configuration.There is no
                 support for dynamically changing the Pin Mux selections.
                 EMACIO2 on page 6-109
                 This register is used to control the peripherals connected to emac0_tx_d1 Only reset by a cold reset
                 (ignores warm reset). NOTE: These registers should not be modified after IO configuration.There is no
                 support for dynamically changing the Pin Mux selections.
                 EMACIO3 on page 6-110
                 This register is used to control the peripherals connected to emac0_tx_d2 Only reset by a cold reset
                 (ignores warm reset). NOTE: These registers should not be modified after IO configuration.There is no
                 support for dynamically changing the Pin Mux selections.
                 EMACIO4 on page 6-111
                 This register is used to control the peripherals connected to emac0_tx_d3 Only reset by a cold reset
                 (ignores warm reset). NOTE: These registers should not be modified after IO configuration.There is no
                 support for dynamically changing the Pin Mux selections.
                 EMACIO5 on page 6-111
                 This register is used to control the peripherals connected to emac0_rx_d0 Only reset by a cold reset
                 (ignores warm reset). NOTE: These registers should not be modified after IO configuration.There is no
                 support for dynamically changing the Pin Mux selections.




Altera Corporation                                                                                          System Manager

                                                                                                            Send Feedback
<!-- p.6-91 (pdf 309) -->
cv_5v4
2020.02.28                                                           Pin Mux Control Group Register Descriptions      6-91

              EMACIO6 on page 6-112
              This register is used to control the peripherals connected to emac0_mdio Only reset by a cold reset
              (ignores warm reset). NOTE: These registers should not be modified after IO configuration.There is no
              support for dynamically changing the Pin Mux selections.
              EMACIO7 on page 6-113
              This register is used to control the peripherals connected to emac0_mdc Only reset by a cold reset (ignores
              warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
              dynamically changing the Pin Mux selections.
              EMACIO8 on page 6-114
              This register is used to control the peripherals connected to emac0_rx_ctl Only reset by a cold reset
              (ignores warm reset). NOTE: These registers should not be modified after IO configuration.There is no
              support for dynamically changing the Pin Mux selections.
              EMACIO9 on page 6-114
              This register is used to control the peripherals connected to emac0_tx_ctl Only reset by a cold reset
              (ignores warm reset). NOTE: These registers should not be modified after IO configuration.There is no
              support for dynamically changing the Pin Mux selections.
              EMACIO10 on page 6-115
              This register is used to control the peripherals connected to emac0_rx_clk Only reset by a cold reset
              (ignores warm reset). NOTE: These registers should not be modified after IO configuration.There is no
              support for dynamically changing the Pin Mux selections.
              EMACIO11 on page 6-116
              This register is used to control the peripherals connected to emac0_rx_d1 Only reset by a cold reset
              (ignores warm reset). NOTE: These registers should not be modified after IO configuration.There is no
              support for dynamically changing the Pin Mux selections.
              EMACIO12 on page 6-117
              This register is used to control the peripherals connected to emac0_rx_d2 Only reset by a cold reset
              (ignores warm reset). NOTE: These registers should not be modified after IO configuration.There is no
              support for dynamically changing the Pin Mux selections.
              EMACIO13 on page 6-117
              This register is used to control the peripherals connected to emac0_rx_d3 Only reset by a cold reset
              (ignores warm reset). NOTE: These registers should not be modified after IO configuration.There is no
              support for dynamically changing the Pin Mux selections.
              FLASHIO0 on page 6-118
              This register is used to control the peripherals connected to sdmmc_cmd Only reset by a cold reset
              (ignores warm reset). NOTE: These registers should not be modified after IO configuration.There is no
              support for dynamically changing the Pin Mux selections.
              FLASHIO1 on page 6-119
              This register is used to control the peripherals connected to sdmmc_pwren Only reset by a cold reset
              (ignores warm reset). NOTE: These registers should not be modified after IO configuration.There is no
              support for dynamically changing the Pin Mux selections.
              FLASHIO2 on page 6-120
              This register is used to control the peripherals connected to sdmmc_d0 Only reset by a cold reset (ignores
              warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
              dynamically changing the Pin Mux selections.

 System Manager                                                                                             Altera Corporation

         Send Feedback
<!-- p.6-92 (pdf 310) -->
                                                                                                                       cv_5v4
    6-92       Pin Mux Control Group Register Descriptions                                                          2020.02.28

               FLASHIO3 on page 6-120
               This register is used to control the peripherals connected to sdmmc_d1 Only reset by a cold reset (ignores
               warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
               dynamically changing the Pin Mux selections.
               FLASHIO4 on page 6-121
               This register is used to control the peripherals connected to sdmmc_d4 Only reset by a cold reset (ignores
               warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
               dynamically changing the Pin Mux selections.
               FLASHIO5 on page 6-122
               This register is used to control the peripherals connected to sdmmc_d5 Only reset by a cold reset (ignores
               warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
               dynamically changing the Pin Mux selections.
               FLASHIO6 on page 6-123
               This register is used to control the peripherals connected to sdmmc_d6 Only reset by a cold reset (ignores
               warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
               dynamically changing the Pin Mux selections.
               FLASHIO7 on page 6-123
               This register is used to control the peripherals connected to sdmmc_d7 Only reset by a cold reset (ignores
               warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
               dynamically changing the Pin Mux selections.
               FLASHIO8 on page 6-124
               This register is used to control the peripherals connected to sdmmc_clk_in Only reset by a cold reset
               (ignores warm reset). NOTE: These registers should not be modified after IO configuration.There is no
               support for dynamically changing the Pin Mux selections.
               FLASHIO9 on page 6-125
               This register is used to control the peripherals connected to sdmmc_clk Only reset by a cold reset (ignores
               warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
               dynamically changing the Pin Mux selections.
               FLASHIO10 on page 6-126
               This register is used to control the peripherals connected to sdmmc_d2 Only reset by a cold reset (ignores
               warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
               dynamically changing the Pin Mux selections.
               FLASHIO11 on page 6-126
               This register is used to control the peripherals connected to sdmmc_d3 Only reset by a cold reset (ignores
               warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
               dynamically changing the Pin Mux selections.
               GENERALIO0 on page 6-127
               This register is used to control the peripherals connected to trace_clk Only reset by a cold reset (ignores
               warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
               dynamically changing the Pin Mux selections.
               GENERALIO1 on page 6-128
               This register is used to control the peripherals connected to trace_d0 Only reset by a cold reset (ignores
               warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
               dynamically changing the Pin Mux selections.


Altera Corporation                                                                                          System Manager

                                                                                                           Send Feedback
<!-- p.6-93 (pdf 311) -->
cv_5v4
2020.02.28                                                           Pin Mux Control Group Register Descriptions      6-93

              GENERALIO2 on page 6-129
              This register is used to control the peripherals connected to trace_d1 Only reset by a cold reset (ignores
              warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
              dynamically changing the Pin Mux selections.
              GENERALIO3 on page 6-129
              This register is used to control the peripherals connected to trace_d2 Only reset by a cold reset (ignores
              warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
              dynamically changing the Pin Mux selections.
              GENERALIO4 on page 6-130
              This register is used to control the peripherals connected to trace_d3 Only reset by a cold reset (ignores
              warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
              dynamically changing the Pin Mux selections.
              GENERALIO5 on page 6-131
              This register is used to control the peripherals connected to trace_d4 Only reset by a cold reset (ignores
              warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
              dynamically changing the Pin Mux selections.
              GENERALIO6 on page 6-132
              This register is used to control the peripherals connected to trace_d5 Only reset by a cold reset (ignores
              warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
              dynamically changing the Pin Mux selections.
              GENERALIO7 on page 6-132
              This register is used to control the peripherals connected to trace_d6 Only reset by a cold reset (ignores
              warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
              dynamically changing the Pin Mux selections.
              GENERALIO8 on page 6-133
              This register is used to control the peripherals connected to trace_d7 Only reset by a cold reset (ignores
              warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
              dynamically changing the Pin Mux selections.
              GENERALIO9 on page 6-134
              This register is used to control the peripherals connected to spim0_clk Only reset by a cold reset (ignores
              warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
              dynamically changing the Pin Mux selections.
              GENERALIO10 on page 6-135
              This register is used to control the peripherals connected to spim0_mosi Only reset by a cold reset (ignores
              warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
              dynamically changing the Pin Mux selections.
              GENERALIO11 on page 6-135
              This register is used to control the peripherals connected to spim0_miso Only reset by a cold reset (ignores
              warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
              dynamically changing the Pin Mux selections.
              GENERALIO12 on page 6-136
              This register is used to control the peripherals connected to spim0_ss0 Only reset by a cold reset (ignores
              warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
              dynamically changing the Pin Mux selections.

 System Manager                                                                                             Altera Corporation

         Send Feedback
<!-- p.6-94 (pdf 312) -->
                                                                                                                      cv_5v4
    6-94       Pin Mux Control Group Register Descriptions                                                         2020.02.28

               GENERALIO13 on page 6-137
               This register is used to control the peripherals connected to uart0_rx Only reset by a cold reset (ignores
               warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
               dynamically changing the Pin Mux selections.
               GENERALIO14 on page 6-138
               This register is used to control the peripherals connected to uart0_tx Only reset by a cold reset (ignores
               warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
               dynamically changing the Pin Mux selections.
               GENERALIO15 on page 6-138
               This register is used to control the peripherals connected to i2c0_sda Only reset by a cold reset (ignores
               warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
               dynamically changing the Pin Mux selections.
               GENERALIO16 on page 6-139
               This register is used to control the peripherals connected to i2c0_scl Only reset by a cold reset (ignores
               warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
               dynamically changing the Pin Mux selections.
               GENERALIO17 on page 6-140
               This register is used to control the peripherals connected to can0_rx Only reset by a cold reset (ignores
               warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
               dynamically changing the Pin Mux selections.
               GENERALIO18 on page 6-141
               This register is used to control the peripherals connected to can0_tx Only reset by a cold reset (ignores
               warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
               dynamically changing the Pin Mux selections.
               MIXED1IO0 on page 6-141
               This register is used to control the peripherals connected to nand_ale Only reset by a cold reset (ignores
               warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
               dynamically changing the Pin Mux selections.
               MIXED1IO1 on page 6-142
               This register is used to control the peripherals connected to nand_ce Only reset by a cold reset (ignores
               warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
               dynamically changing the Pin Mux selections.
               MIXED1IO2 on page 6-143
               This register is used to control the peripherals connected to nand_cle Only reset by a cold reset (ignores
               warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
               dynamically changing the Pin Mux selections.
               MIXED1IO3 on page 6-144
               This register is used to control the peripherals connected to nand_re Only reset by a cold reset (ignores
               warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
               dynamically changing the Pin Mux selections.
               MIXED1IO4 on page 6-144
               This register is used to control the peripherals connected to nand_rb Only reset by a cold reset (ignores
               warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
               dynamically changing the Pin Mux selections.


Altera Corporation                                                                                         System Manager

                                                                                                          Send Feedback
<!-- p.6-95 (pdf 313) -->
cv_5v4
2020.02.28                                                           Pin Mux Control Group Register Descriptions      6-95

              MIXED1IO5 on page 6-145
              This register is used to control the peripherals connected to nand_dq0 Only reset by a cold reset (ignores
              warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
              dynamically changing the Pin Mux selections.
              MIXED1IO6 on page 6-146
              This register is used to control the peripherals connected to nand_dq1 Only reset by a cold reset (ignores
              warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
              dynamically changing the Pin Mux selections.
              MIXED1IO7 on page 6-147
              This register is used to control the peripherals connected to nand_dq2 Only reset by a cold reset (ignores
              warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
              dynamically changing the Pin Mux selections.
              MIXED1IO8 on page 6-147
              This register is used to control the peripherals connected to nand_dq3 Only reset by a cold reset (ignores
              warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
              dynamically changing the Pin Mux selections.
              MIXED1IO9 on page 6-148
              This register is used to control the peripherals connected to nand_dq4 Only reset by a cold reset (ignores
              warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
              dynamically changing the Pin Mux selections.
              MIXED1IO10 on page 6-149
              This register is used to control the peripherals connected to nand_dq5 Only reset by a cold reset (ignores
              warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
              dynamically changing the Pin Mux selections.
              MIXED1IO11 on page 6-150
              This register is used to control the peripherals connected to nand_dq6 Only reset by a cold reset (ignores
              warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
              dynamically changing the Pin Mux selections.
              MIXED1IO12 on page 6-150
              This register is used to control the peripherals connected to nand_dq7 Only reset by a cold reset (ignores
              warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
              dynamically changing the Pin Mux selections.
              MIXED1IO13 on page 6-151
              This register is used to control the peripherals connected to nand_wp Only reset by a cold reset (ignores
              warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
              dynamically changing the Pin Mux selections.
              MIXED1IO14 on page 6-152
              This register is used to control the peripherals connected to nand_we Only reset by a cold reset (ignores
              warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
              dynamically changing the Pin Mux selections.
              MIXED1IO15 on page 6-153
              This register is used to control the peripherals connected to qspi_io0 Only reset by a cold reset (ignores
              warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
              dynamically changing the Pin Mux selections.

 System Manager                                                                                             Altera Corporation

         Send Feedback
<!-- p.6-96 (pdf 314) -->
                                                                                                                      cv_5v4
    6-96       Pin Mux Control Group Register Descriptions                                                         2020.02.28

               MIXED1IO16 on page 6-153
               This register is used to control the peripherals connected to qspi_io1 Only reset by a cold reset (ignores
               warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
               dynamically changing the Pin Mux selections.
               MIXED1IO17 on page 6-154
               This register is used to control the peripherals connected to qspi_io2 Only reset by a cold reset (ignores
               warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
               dynamically changing the Pin Mux selections.
               MIXED1IO18 on page 6-155
               This register is used to control the peripherals connected to qspi_io3 Only reset by a cold reset (ignores
               warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
               dynamically changing the Pin Mux selections.
               MIXED1IO19 on page 6-156
               This register is used to control the peripherals connected to qspi_ss0 Only reset by a cold reset (ignores
               warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
               dynamically changing the Pin Mux selections.
               MIXED1IO20 on page 6-156
               This register is used to control the peripherals connected to qpsi_clk Only reset by a cold reset (ignores
               warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
               dynamically changing the Pin Mux selections.
               MIXED1IO21 on page 6-157
               This register is used to control the peripherals connected to qspi_ss1 Only reset by a cold reset (ignores
               warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
               dynamically changing the Pin Mux selections.
               GPLINMUX48 on page 6-158
               Some GPIO/LoanIO inputs can be driven by multiple pins. This register selects the input signal for GPIO/
               LoanIO 48. Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified
               after IO configuration.There is no support for dynamically changing the Pin Mux selections.
               GPLINMUX49 on page 6-159
               Some GPIO/LoanIO inputs can be driven by multiple pins. This register selects the input signal for GPIO/
               LoanIO 49. Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified
               after IO configuration.There is no support for dynamically changing the Pin Mux selections.
               GPLINMUX50 on page 6-159
               Some GPIO/LoanIO inputs can be driven by multiple pins. This register selects the input signal for GPIO/
               LoanIO 50. Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified
               after IO configuration.There is no support for dynamically changing the Pin Mux selections.
               GPLINMUX51 on page 6-160
               Some GPIO/LoanIO inputs can be driven by multiple pins. This register selects the input signal for GPIO/
               LoanIO 51. Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified
               after IO configuration.There is no support for dynamically changing the Pin Mux selections.
               GPLINMUX52 on page 6-161
               Some GPIO/LoanIO inputs can be driven by multiple pins. This register selects the input signal for GPIO/
               LoanIO 52. Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified
               after IO configuration.There is no support for dynamically changing the Pin Mux selections.


Altera Corporation                                                                                         System Manager

                                                                                                          Send Feedback
<!-- p.6-97 (pdf 315) -->
cv_5v4
2020.02.28                                                          Pin Mux Control Group Register Descriptions      6-97

              GPLINMUX53 on page 6-161
              Some GPIO/LoanIO inputs can be driven by multiple pins. This register selects the input signal for GPIO/
              LoanIO 53. Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified
              after IO configuration.There is no support for dynamically changing the Pin Mux selections.
              GPLINMUX54 on page 6-162
              Some GPIO/LoanIO inputs can be driven by multiple pins. This register selects the input signal for GPIO/
              LoanIO 54. Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified
              after IO configuration.There is no support for dynamically changing the Pin Mux selections.
              GPLINMUX55 on page 6-163
              Some GPIO/LoanIO inputs can be driven by multiple pins. This register selects the input signal for GPIO/
              LoanIO 55. Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified
              after IO configuration.There is no support for dynamically changing the Pin Mux selections.
              GPLINMUX56 on page 6-164
              Some GPIO/LoanIO inputs can be driven by multiple pins. This register selects the input signal for GPIO/
              LoanIO 56. Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified
              after IO configuration.There is no support for dynamically changing the Pin Mux selections.
              GPLINMUX57 on page 6-164
              Some GPIO/LoanIO inputs can be driven by multiple pins. This register selects the input signal for GPIO/
              LoanIO 57. Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified
              after IO configuration.There is no support for dynamically changing the Pin Mux selections.
              GPLINMUX58 on page 6-165
              Some GPIO/LoanIO inputs can be driven by multiple pins. This register selects the input signal for GPIO/
              LoanIO 58. Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified
              after IO configuration.There is no support for dynamically changing the Pin Mux selections.
              GPLINMUX59 on page 6-166
              Some GPIO/LoanIO inputs can be driven by multiple pins. This register selects the input signal for GPIO/
              LoanIO 59. Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified
              after IO configuration.There is no support for dynamically changing the Pin Mux selections.
              GPLINMUX60 on page 6-167
              Some GPIO/LoanIO inputs can be driven by multiple pins. This register selects the input signal for GPIO/
              LoanIO 60. Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified
              after IO configuration.There is no support for dynamically changing the Pin Mux selections.
              GPLINMUX61 on page 6-167
              Some GPIO/LoanIO inputs can be driven by multiple pins. This register selects the input signal for GPIO/
              LoanIO 61. Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified
              after IO configuration.There is no support for dynamically changing the Pin Mux selections.
              GPLINMUX62 on page 6-168
              Some GPIO/LoanIO inputs can be driven by multiple pins. This register selects the input signal for GPIO/
              LoanIO 62. Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified
              after IO configuration.There is no support for dynamically changing the Pin Mux selections.
              GPLINMUX63 on page 6-169
              Some GPIO/LoanIO inputs can be driven by multiple pins. This register selects the input signal for GPIO/
              LoanIO 63. Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified
              after IO configuration.There is no support for dynamically changing the Pin Mux selections.

 System Manager                                                                                            Altera Corporation

         Send Feedback
<!-- p.6-98 (pdf 316) -->
                                                                                                                     cv_5v4
    6-98       Pin Mux Control Group Register Descriptions                                                        2020.02.28

               GPLINMUX64 on page 6-170
               Some GPIO/LoanIO inputs can be driven by multiple pins. This register selects the input signal for GPIO/
               LoanIO 64. Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified
               after IO configuration.There is no support for dynamically changing the Pin Mux selections.
               GPLINMUX65 on page 6-170
               Some GPIO/LoanIO inputs can be driven by multiple pins. This register selects the input signal for GPIO/
               LoanIO 65. Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified
               after IO configuration.There is no support for dynamically changing the Pin Mux selections.
               GPLINMUX66 on page 6-171
               Some GPIO/LoanIO inputs can be driven by multiple pins. This register selects the input signal for GPIO/
               LoanIO 66. Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified
               after IO configuration.There is no support for dynamically changing the Pin Mux selections.
               GPLINMUX67 on page 6-172
               Some GPIO/LoanIO inputs can be driven by multiple pins. This register selects the input signal for GPIO/
               LoanIO 67. Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified
               after IO configuration.There is no support for dynamically changing the Pin Mux selections.
               GPLINMUX68 on page 6-173
               Some GPIO/LoanIO inputs can be driven by multiple pins. This register selects the input signal for GPIO/
               LoanIO 68. Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified
               after IO configuration.There is no support for dynamically changing the Pin Mux selections.
               GPLINMUX69 on page 6-173
               Some GPIO/LoanIO inputs can be driven by multiple pins. This register selects the input signal for GPIO/
               LoanIO 69. Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified
               after IO configuration.There is no support for dynamically changing the Pin Mux selections.
               GPLINMUX70 on page 6-174
               Some GPIO/LoanIO inputs can be driven by multiple pins. This register selects the input signal for GPIO/
               LoanIO 70. Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified
               after IO configuration.There is no support for dynamically changing the Pin Mux selections.
               GPLMUX0 on page 6-175
               Selection between GPIO and LoanIO output and output enable for GPIO0 and LoanIO0. These signals
               drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
               Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
               configuration.There is no support for dynamically changing the Pin Mux selections.
               GPLMUX1 on page 6-176
               Selection between GPIO and LoanIO output and output enable for GPIO1 and LoanIO1. These signals
               drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
               Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
               configuration.There is no support for dynamically changing the Pin Mux selections.
               GPLMUX2 on page 6-177
               Selection between GPIO and LoanIO output and output enable for GPIO2 and LoanIO2. These signals
               drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
               Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
               configuration.There is no support for dynamically changing the Pin Mux selections.




Altera Corporation                                                                                        System Manager

                                                                                                         Send Feedback
<!-- p.6-99 (pdf 317) -->
cv_5v4
2020.02.28                                                          Pin Mux Control Group Register Descriptions      6-99

              GPLMUX3 on page 6-177
              Selection between GPIO and LoanIO output and output enable for GPIO3 and LoanIO3. These signals
              drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
              Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
              configuration.There is no support for dynamically changing the Pin Mux selections.
              GPLMUX4 on page 6-178
              Selection between GPIO and LoanIO output and output enable for GPIO4 and LoanIO4. These signals
              drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
              Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
              configuration.There is no support for dynamically changing the Pin Mux selections.
              GPLMUX5 on page 6-179
              Selection between GPIO and LoanIO output and output enable for GPIO5 and LoanIO5. These signals
              drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
              Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
              configuration.There is no support for dynamically changing the Pin Mux selections.
              GPLMUX6 on page 6-180
              Selection between GPIO and LoanIO output and output enable for GPIO6 and LoanIO6. These signals
              drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
              Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
              configuration.There is no support for dynamically changing the Pin Mux selections.
              GPLMUX7 on page 6-181
              Selection between GPIO and LoanIO output and output enable for GPIO7 and LoanIO7. These signals
              drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
              Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
              configuration.There is no support for dynamically changing the Pin Mux selections.
              GPLMUX8 on page 6-181
              Selection between GPIO and LoanIO output and output enable for GPIO8 and LoanIO8. These signals
              drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
              Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
              configuration.There is no support for dynamically changing the Pin Mux selections.
              GPLMUX9 on page 6-182
              Selection between GPIO and LoanIO output and output enable for GPIO9 and LoanIO9. These signals
              drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
              Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
              configuration.There is no support for dynamically changing the Pin Mux selections.
              GPLMUX10 on page 6-183
              Selection between GPIO and LoanIO output and output enable for GPIO10 and LoanIO10. These signals
              drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
              Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
              configuration.There is no support for dynamically changing the Pin Mux selections.
              GPLMUX11 on page 6-184
              Selection between GPIO and LoanIO output and output enable for GPIO11 and LoanIO11. These signals
              drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
              Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
              configuration.There is no support for dynamically changing the Pin Mux selections.

 System Manager                                                                                            Altera Corporation

         Send Feedback
<!-- p.6-100 (pdf 318) -->
                                                                                                                   cv_5v4
    6-100      Pin Mux Control Group Register Descriptions                                                      2020.02.28

               GPLMUX12 on page 6-185
               Selection between GPIO and LoanIO output and output enable for GPIO12 and LoanIO12. These signals
               drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
               Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
               configuration.There is no support for dynamically changing the Pin Mux selections.
               GPLMUX13 on page 6-185
               Selection between GPIO and LoanIO output and output enable for GPIO13 and LoanIO13. These signals
               drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
               Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
               configuration.There is no support for dynamically changing the Pin Mux selections.
               GPLMUX14 on page 6-186
               Selection between GPIO and LoanIO output and output enable for GPIO14 and LoanIO14. These signals
               drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
               Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
               configuration.There is no support for dynamically changing the Pin Mux selections.
               GPLMUX15 on page 6-187
               Selection between GPIO and LoanIO output and output enable for GPIO15 and LoanIO15. These signals
               drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
               Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
               configuration.There is no support for dynamically changing the Pin Mux selections.
               GPLMUX16 on page 6-188
               Selection between GPIO and LoanIO output and output enable for GPIO16 and LoanIO16. These signals
               drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
               Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
               configuration.There is no support for dynamically changing the Pin Mux selections.
               GPLMUX17 on page 6-189
               Selection between GPIO and LoanIO output and output enable for GPIO17 and LoanIO17. These signals
               drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
               Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
               configuration.There is no support for dynamically changing the Pin Mux selections.
               GPLMUX18 on page 6-189
               Selection between GPIO and LoanIO output and output enable for GPIO18 and LoanIO18. These signals
               drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
               Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
               configuration.There is no support for dynamically changing the Pin Mux selections.
               GPLMUX19 on page 6-190
               Selection between GPIO and LoanIO output and output enable for GPIO19 and LoanIO19. These signals
               drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
               Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
               configuration.There is no support for dynamically changing the Pin Mux selections.
               GPLMUX20 on page 6-191
               Selection between GPIO and LoanIO output and output enable for GPIO20 and LoanIO20. These signals
               drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
               Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
               configuration.There is no support for dynamically changing the Pin Mux selections.


Altera Corporation                                                                                      System Manager

                                                                                                       Send Feedback
<!-- p.6-101 (pdf 319) -->
cv_5v4
2020.02.28                                                         Pin Mux Control Group Register Descriptions     6-101

              GPLMUX21 on page 6-192
              Selection between GPIO and LoanIO output and output enable for GPIO21 and LoanIO21. These signals
              drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
              Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
              configuration.There is no support for dynamically changing the Pin Mux selections.
              GPLMUX22 on page 6-193
              Selection between GPIO and LoanIO output and output enable for GPIO22 and LoanIO22. These signals
              drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
              Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
              configuration.There is no support for dynamically changing the Pin Mux selections.
              GPLMUX23 on page 6-193
              Selection between GPIO and LoanIO output and output enable for GPIO23 and LoanIO23. These signals
              drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
              Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
              configuration.There is no support for dynamically changing the Pin Mux selections.
              GPLMUX24 on page 6-194
              Selection between GPIO and LoanIO output and output enable for GPIO24 and LoanIO24. These signals
              drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
              Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
              configuration.There is no support for dynamically changing the Pin Mux selections.
              GPLMUX25 on page 6-195
              Selection between GPIO and LoanIO output and output enable for GPIO25 and LoanIO25. These signals
              drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
              Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
              configuration.There is no support for dynamically changing the Pin Mux selections.
              GPLMUX26 on page 6-196
              Selection between GPIO and LoanIO output and output enable for GPIO26 and LoanIO26. These signals
              drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
              Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
              configuration.There is no support for dynamically changing the Pin Mux selections.
              GPLMUX27 on page 6-197
              Selection between GPIO and LoanIO output and output enable for GPIO27 and LoanIO27. These signals
              drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
              Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
              configuration.There is no support for dynamically changing the Pin Mux selections.
              GPLMUX28 on page 6-197
              Selection between GPIO and LoanIO output and output enable for GPIO28 and LoanIO28. These signals
              drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
              Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
              configuration.There is no support for dynamically changing the Pin Mux selections.
              GPLMUX29 on page 6-198
              Selection between GPIO and LoanIO output and output enable for GPIO29 and LoanIO29. These signals
              drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
              Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
              configuration.There is no support for dynamically changing the Pin Mux selections.

 System Manager                                                                                           Altera Corporation

         Send Feedback
<!-- p.6-102 (pdf 320) -->
                                                                                                                   cv_5v4
    6-102      Pin Mux Control Group Register Descriptions                                                      2020.02.28

               GPLMUX30 on page 6-199
               Selection between GPIO and LoanIO output and output enable for GPIO30 and LoanIO30. These signals
               drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
               Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
               configuration.There is no support for dynamically changing the Pin Mux selections.
               GPLMUX31 on page 6-200
               Selection between GPIO and LoanIO output and output enable for GPIO31 and LoanIO31. These signals
               drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
               Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
               configuration.There is no support for dynamically changing the Pin Mux selections.
               GPLMUX32 on page 6-201
               Selection between GPIO and LoanIO output and output enable for GPIO32 and LoanIO32. These signals
               drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
               Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
               configuration.There is no support for dynamically changing the Pin Mux selections.
               GPLMUX33 on page 6-201
               Selection between GPIO and LoanIO output and output enable for GPIO33 and LoanIO33. These signals
               drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
               Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
               configuration.There is no support for dynamically changing the Pin Mux selections.
               GPLMUX34 on page 6-202
               Selection between GPIO and LoanIO output and output enable for GPIO34 and LoanIO34. These signals
               drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
               Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
               configuration.There is no support for dynamically changing the Pin Mux selections.
               GPLMUX35 on page 6-203
               Selection between GPIO and LoanIO output and output enable for GPIO35 and LoanIO35. These signals
               drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
               Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
               configuration.There is no support for dynamically changing the Pin Mux selections.
               GPLMUX36 on page 6-204
               Selection between GPIO and LoanIO output and output enable for GPIO36 and LoanIO36. These signals
               drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
               Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
               configuration.There is no support for dynamically changing the Pin Mux selections.
               GPLMUX37 on page 6-205
               Selection between GPIO and LoanIO output and output enable for GPIO37 and LoanIO37. These signals
               drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
               Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
               configuration.There is no support for dynamically changing the Pin Mux selections.
               GPLMUX38 on page 6-205
               Selection between GPIO and LoanIO output and output enable for GPIO38 and LoanIO38. These signals
               drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
               Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
               configuration.There is no support for dynamically changing the Pin Mux selections.


Altera Corporation                                                                                      System Manager

                                                                                                       Send Feedback
<!-- p.6-103 (pdf 321) -->
cv_5v4
2020.02.28                                                         Pin Mux Control Group Register Descriptions     6-103

              GPLMUX39 on page 6-206
              Selection between GPIO and LoanIO output and output enable for GPIO39 and LoanIO39. These signals
              drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
              Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
              configuration.There is no support for dynamically changing the Pin Mux selections.
              GPLMUX40 on page 6-207
              Selection between GPIO and LoanIO output and output enable for GPIO40 and LoanIO40. These signals
              drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
              Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
              configuration.There is no support for dynamically changing the Pin Mux selections.
              GPLMUX41 on page 6-208
              Selection between GPIO and LoanIO output and output enable for GPIO41 and LoanIO41. These signals
              drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
              Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
              configuration.There is no support for dynamically changing the Pin Mux selections.
              GPLMUX42 on page 6-209
              Selection between GPIO and LoanIO output and output enable for GPIO42 and LoanIO42. These signals
              drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
              Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
              configuration.There is no support for dynamically changing the Pin Mux selections.
              GPLMUX43 on page 6-209
              Selection between GPIO and LoanIO output and output enable for GPIO43 and LoanIO43. These signals
              drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
              Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
              configuration.There is no support for dynamically changing the Pin Mux selections.
              GPLMUX44 on page 6-210
              Selection between GPIO and LoanIO output and output enable for GPIO44 and LoanIO44. These signals
              drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
              Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
              configuration.There is no support for dynamically changing the Pin Mux selections.
              GPLMUX45 on page 6-211
              Selection between GPIO and LoanIO output and output enable for GPIO45 and LoanIO45. These signals
              drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
              Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
              configuration.There is no support for dynamically changing the Pin Mux selections.
              GPLMUX46 on page 6-212
              Selection between GPIO and LoanIO output and output enable for GPIO46 and LoanIO46. These signals
              drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
              Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
              configuration.There is no support for dynamically changing the Pin Mux selections.
              GPLMUX47 on page 6-213
              Selection between GPIO and LoanIO output and output enable for GPIO47 and LoanIO47. These signals
              drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
              Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
              configuration.There is no support for dynamically changing the Pin Mux selections.

 System Manager                                                                                           Altera Corporation

         Send Feedback
<!-- p.6-104 (pdf 322) -->
                                                                                                                   cv_5v4
    6-104      Pin Mux Control Group Register Descriptions                                                      2020.02.28

               GPLMUX48 on page 6-213
               Selection between GPIO and LoanIO output and output enable for GPIO48 and LoanIO48. These signals
               drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
               Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
               configuration.There is no support for dynamically changing the Pin Mux selections.
               GPLMUX49 on page 6-214
               Selection between GPIO and LoanIO output and output enable for GPIO49 and LoanIO49. These signals
               drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
               Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
               configuration.There is no support for dynamically changing the Pin Mux selections.
               GPLMUX50 on page 6-215
               Selection between GPIO and LoanIO output and output enable for GPIO50 and LoanIO50. These signals
               drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
               Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
               configuration.There is no support for dynamically changing the Pin Mux selections.
               GPLMUX51 on page 6-216
               Selection between GPIO and LoanIO output and output enable for GPIO51 and LoanIO51. These signals
               drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
               Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
               configuration.There is no support for dynamically changing the Pin Mux selections.
               GPLMUX52 on page 6-217
               Selection between GPIO and LoanIO output and output enable for GPIO52 and LoanIO52. These signals
               drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
               Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
               configuration.There is no support for dynamically changing the Pin Mux selections.
               GPLMUX53 on page 6-217
               Selection between GPIO and LoanIO output and output enable for GPIO53 and LoanIO53. These signals
               drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
               Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
               configuration.There is no support for dynamically changing the Pin Mux selections.
               GPLMUX54 on page 6-218
               Selection between GPIO and LoanIO output and output enable for GPIO54 and LoanIO54. These signals
               drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
               Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
               configuration.There is no support for dynamically changing the Pin Mux selections.
               GPLMUX55 on page 6-219
               Selection between GPIO and LoanIO output and output enable for GPIO55 and LoanIO55. These signals
               drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
               Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
               configuration.There is no support for dynamically changing the Pin Mux selections.
               GPLMUX56 on page 6-220
               Selection between GPIO and LoanIO output and output enable for GPIO56 and LoanIO56. These signals
               drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
               Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
               configuration.There is no support for dynamically changing the Pin Mux selections.


Altera Corporation                                                                                      System Manager

                                                                                                       Send Feedback
<!-- p.6-105 (pdf 323) -->
cv_5v4
2020.02.28                                                         Pin Mux Control Group Register Descriptions     6-105

              GPLMUX57 on page 6-221
              Selection between GPIO and LoanIO output and output enable for GPIO57 and LoanIO57. These signals
              drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
              Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
              configuration.There is no support for dynamically changing the Pin Mux selections.
              GPLMUX58 on page 6-221
              Selection between GPIO and LoanIO output and output enable for GPIO58 and LoanIO58. These signals
              drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
              Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
              configuration.There is no support for dynamically changing the Pin Mux selections.
              GPLMUX59 on page 6-222
              Selection between GPIO and LoanIO output and output enable for GPIO59 and LoanIO59. These signals
              drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
              Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
              configuration.There is no support for dynamically changing the Pin Mux selections.
              GPLMUX60 on page 6-223
              Selection between GPIO and LoanIO output and output enable for GPIO60 and LoanIO60. These signals
              drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
              Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
              configuration.There is no support for dynamically changing the Pin Mux selections.
              GPLMUX61 on page 6-224
              Selection between GPIO and LoanIO output and output enable for GPIO61 and LoanIO61. These signals
              drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
              Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
              configuration.There is no support for dynamically changing the Pin Mux selections.
              GPLMUX62 on page 6-225
              Selection between GPIO and LoanIO output and output enable for GPIO62 and LoanIO62. These signals
              drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
              Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
              configuration.There is no support for dynamically changing the Pin Mux selections.
              GPLMUX63 on page 6-225
              Selection between GPIO and LoanIO output and output enable for GPIO63 and LoanIO63. These signals
              drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
              Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
              configuration.There is no support for dynamically changing the Pin Mux selections.
              GPLMUX64 on page 6-226
              Selection between GPIO and LoanIO output and output enable for GPIO64 and LoanIO64. These signals
              drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
              Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
              configuration.There is no support for dynamically changing the Pin Mux selections.
              GPLMUX65 on page 6-227
              Selection between GPIO and LoanIO output and output enable for GPIO65 and LoanIO65. These signals
              drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
              Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
              configuration.There is no support for dynamically changing the Pin Mux selections.

 System Manager                                                                                           Altera Corporation

         Send Feedback
<!-- p.6-106 (pdf 324) -->
                                                                                                                    cv_5v4
    6-106      Pin Mux Control Group Register Descriptions                                                       2020.02.28

               GPLMUX66 on page 6-228
               Selection between GPIO and LoanIO output and output enable for GPIO66 and LoanIO66. These signals
               drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
               Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
               configuration.There is no support for dynamically changing the Pin Mux selections.
               GPLMUX67 on page 6-229
               Selection between GPIO and LoanIO output and output enable for GPIO67 and LoanIO67. These signals
               drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
               Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
               configuration.There is no support for dynamically changing the Pin Mux selections.
               GPLMUX68 on page 6-229
               Selection between GPIO and LoanIO output and output enable for GPIO68 and LoanIO68. These signals
               drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
               Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
               configuration.There is no support for dynamically changing the Pin Mux selections.
               GPLMUX69 on page 6-230
               Selection between GPIO and LoanIO output and output enable for GPIO69 and LoanIO69. These signals
               drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
               Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
               configuration.There is no support for dynamically changing the Pin Mux selections.
               GPLMUX70 on page 6-231
               Selection between GPIO and LoanIO output and output enable for GPIO70 and LoanIO70. These signals
               drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
               Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
               configuration.There is no support for dynamically changing the Pin Mux selections.
               UART0USEFPGA on page 6-232
               Selection between HPS Pins and FPGA Interface for UART0 signals. Only reset by a cold reset (ignores
               warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
               dynamically changing the Pin Mux selections.
               RGMII1USEFPGA on page 6-232
               Selection between HPS Pins and FPGA Interface for RGMII1 signals. Only reset by a cold reset (ignores
               warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
               dynamically changing the Pin Mux selections.
               SPIS0USEFPGA on page 6-233
               Selection between HPS Pins and FPGA Interface for SPIS0 signals. Only reset by a cold reset (ignores
               warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
               dynamically changing the Pin Mux selections.
               CAN0USEFPGA on page 6-234
               Selection between HPS Pins and FPGA Interface for CAN0 signals. Only reset by a cold reset (ignores
               warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
               dynamically changing the Pin Mux selections.
               I2C0USEFPGA on page 6-235
               Selection between HPS Pins and FPGA Interface for I2C0 signals. Only reset by a cold reset (ignores warm
               reset). NOTE: These registers should not be modified after IO configuration.There is no support for
               dynamically changing the Pin Mux selections.


Altera Corporation                                                                                       System Manager

                                                                                                         Send Feedback
<!-- p.6-107 (pdf 325) -->
cv_5v4
2020.02.28                                                          Pin Mux Control Group Register Descriptions     6-107

              SDMMCUSEFPGA on page 6-235
              Selection between HPS Pins and FPGA Interface for SDMMC signals. Only reset by a cold reset (ignores
              warm reset). NOTE: These registers should not be modified after IO configuration. There is no support for
              dynamically changing the Pin Mux selections
              QSPIUSEFPGA on page 6-236
              Selection between HPS Pins and FPGA Interface for QSPI signals. Only reset by a cold reset (ignores
              warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
              dynamically changing the Pin Mux selections.
              SPIS1USEFPGA on page 6-237
              Selection between HPS Pins and FPGA Interface for SPIS1 signals. Only reset by a cold reset (ignores
              warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
              dynamically changing the Pin Mux selections.
              RGMII0USEFPGA on page 6-237
              Selection between HPS Pins and FPGA Interface for RGMII0 signals. Only reset by a cold reset (ignores
              warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
              dynamically changing the Pin Mux selections.
              UART1USEFPGA on page 6-238
              Selection between HPS Pins and FPGA Interface for UART1 signals. Only reset by a cold reset (ignores
              warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
              dynamically changing the Pin Mux selections.
              CAN1USEFPGA on page 6-239
              Selection between HPS Pins and FPGA Interface for CAN1 signals. Only reset by a cold reset (ignores
              warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
              dynamically changing the Pin Mux selections.
              I2C3USEFPGA on page 6-240
              Selection between HPS Pins and FPGA Interface for I2C3 signals. Only reset by a cold reset (ignores warm
              reset). NOTE: These registers should not be modified after IO configuration.There is no support for
              dynamically changing the Pin Mux selections.
              I2C2USEFPGA on page 6-240
              Selection between HPS Pins and FPGA Interface for I2C2 signals. Only reset by a cold reset (ignores warm
              reset). NOTE: These registers should not be modified after IO configuration.There is no support for
              dynamically changing the Pin Mux selections.
              I2C1USEFPGA on page 6-241
              Selection between HPS Pins and FPGA Interface for I2C1 signals. Only reset by a cold reset (ignores warm
              reset). NOTE: These registers should not be modified after IO configuration.There is no support for
              dynamically changing the Pin Mux selections.
              SPIM1USEFPGA on page 6-242
              Selection between HPS Pins and FPGA Interface for SPIM1 signals. Only reset by a cold reset (ignores
              warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
              dynamically changing the Pin Mux selections.
              SPIM0USEFPGA on page 6-242
              Selection between HPS Pins and FPGA Interface for SPIM0 signals. Only reset by a cold reset (ignores
              warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
              dynamically changing the Pin Mux selections.

 System Manager                                                                                            Altera Corporation

         Send Feedback
<!-- p.6-108 (pdf 326) -->
                                                                                                                                    cv_5v4
    6-108         EMACIO0                                                                                                        2020.02.28

            EMACIO0
              This register is used to control the peripherals connected to emac0_tx_clk Only reset by a cold reset
              (ignores warm reset). NOTE: These registers should not be modified after IO configuration.There is no
              support for dynamically changing the Pin Mux selections.


                      Module Instance                        Base Address                            Register Address
            sysmgr                                    0xFFD08000                        0xFFD08400


                  Offset: 0x400
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                 Bit Fields

            31        30       29      28   27   26     25       24      23     22      21    20      19     18         17          16

                                                                 Reserved

            15        14       13      12   11   10     9        8        7     6        5    4        3     2          1           0

                                                      Reserved                                                                sel
                                                                                                                             RW 0x0



            EMACIO0 Fields

            Bit                     Name                                  Description                             Access        Reset
            1:0      sel                         Select peripheral signals connected emac0_tx_clk. 0 :             RW            0x0
                                                 Pin is connected to GPIO/LoanIO number 0. 1 : Pin is
                                                 connected to Peripheral signal not applicable. 2 : Pin
                                                 is connected to Peripheral signal not applicable. 3 :
                                                 Pin is connected to Peripheral signal RGMII0.TX_
                                                 CLK.


            EMACIO1
              This register is used to control the peripherals connected to emac0_tx_d0 Only reset by a cold reset
              (ignores warm reset). NOTE: These registers should not be modified after IO configuration.There is no
              support for dynamically changing the Pin Mux selections.


                      Module Instance                        Base Address                            Register Address
            sysmgr                                    0xFFD08000                        0xFFD08404


                  Offset: 0x404
                  Access: RW


Altera Corporation                                                                                                   System Manager

                                                                                                                     Send Feedback
<!-- p.6-109 (pdf 327) -->
cv_5v4
2020.02.28                                                                                                    EMACIO2             6-109

                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19     18         17          16

                                                                  Reserved

             15        14       13      12   11   10     9        8        7     6        5    4        3     2          1           0

                                                       Reserved                                                                sel
                                                                                                                              RW 0x0



             EMACIO1 Fields

             Bit                     Name                                  Description                             Access        Reset
             1:0     sel                          Select peripheral signals connected emac0_tx_d0. 0 :              RW            0x0
                                                  Pin is connected to GPIO/LoanIO number 1. 1 : Pin is
                                                  connected to Peripheral signal not applicable. 2 : Pin
                                                  is connected to Peripheral signal USB1.D0. 3 : Pin is
                                                  connected to Peripheral signal RGMII0.TXD0.


             EMACIO2
               This register is used to control the peripherals connected to emac0_tx_d1 Only reset by a cold reset
               (ignores warm reset). NOTE: These registers should not be modified after IO configuration.There is no
               support for dynamically changing the Pin Mux selections.


                       Module Instance                        Base Address                            Register Address
             sysmgr                                    0xFFD08000                        0xFFD08408


                   Offset: 0x408
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19     18         17          16

                                                                  Reserved

             15        14       13      12   11   10     9        8        7     6        5    4        3     2          1           0

                                                       Reserved                                                                sel
                                                                                                                              RW 0x0




 System Manager                                                                                                      Altera Corporation

         Send Feedback
<!-- p.6-110 (pdf 328) -->
                                                                                                                                    cv_5v4
    6-110         EMACIO3                                                                                                        2020.02.28

            EMACIO2 Fields

            Bit                     Name                                  Description                             Access        Reset
            1:0      sel                         Select peripheral signals connected emac0_tx_d1. 0 :              RW            0x0
                                                 Pin is connected to GPIO/LoanIO number 2. 1 : Pin is
                                                 connected to Peripheral signal not applicable. 2 : Pin
                                                 is connected to Peripheral signal USB1.D1. 3 : Pin is
                                                 connected to Peripheral signal RGMII0.TXD1.


            EMACIO3
              This register is used to control the peripherals connected to emac0_tx_d2 Only reset by a cold reset
              (ignores warm reset). NOTE: These registers should not be modified after IO configuration.There is no
              support for dynamically changing the Pin Mux selections.


                      Module Instance                        Base Address                            Register Address
            sysmgr                                    0xFFD08000                        0xFFD0840C


                  Offset: 0x40C
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                 Bit Fields

            31        30       29      28   27   26     25       24      23     22      21    20      19     18         17          16

                                                                 Reserved

            15        14       13      12   11   10     9        8        7     6        5    4        3     2          1           0

                                                      Reserved                                                                sel
                                                                                                                             RW 0x0



            EMACIO3 Fields

            Bit                     Name                                  Description                             Access        Reset
            1:0      sel                         Select peripheral signals connected emac0_tx_d2. 0 :              RW            0x0
                                                 Pin is connected to GPIO/LoanIO number 3. 1 : Pin is
                                                 connected to Peripheral signal not applicable. 2 : Pin
                                                 is connected to Peripheral signal USB1.D2. 3 : Pin is
                                                 connected to Peripheral signal RGMII0.TXD2.




Altera Corporation                                                                                                   System Manager

                                                                                                                     Send Feedback
<!-- p.6-111 (pdf 329) -->
cv_5v4
2020.02.28                                                                                                    EMACIO4             6-111

             EMACIO4
               This register is used to control the peripherals connected to emac0_tx_d3 Only reset by a cold reset
               (ignores warm reset). NOTE: These registers should not be modified after IO configuration.There is no
               support for dynamically changing the Pin Mux selections.


                       Module Instance                        Base Address                            Register Address
             sysmgr                                    0xFFD08000                        0xFFD08410


                   Offset: 0x410
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19     18         17          16

                                                                  Reserved

             15        14       13      12   11   10     9        8        7     6        5    4        3     2          1           0

                                                       Reserved                                                                sel
                                                                                                                              RW 0x0



             EMACIO4 Fields

             Bit                     Name                                  Description                             Access        Reset
             1:0     sel                          Select peripheral signals connected emac0_tx_d3. 0 :              RW            0x0
                                                  Pin is connected to GPIO/LoanIO number 4. 1 : Pin is
                                                  connected to Peripheral signal not applicable. 2 : Pin
                                                  is connected to Peripheral signal USB1.D3. 3 : Pin is
                                                  connected to Peripheral signal RGMII0.TXD3.


             EMACIO5
               This register is used to control the peripherals connected to emac0_rx_d0 Only reset by a cold reset
               (ignores warm reset). NOTE: These registers should not be modified after IO configuration.There is no
               support for dynamically changing the Pin Mux selections.


                       Module Instance                        Base Address                            Register Address
             sysmgr                                    0xFFD08000                        0xFFD08414


                   Offset: 0x414
                   Access: RW


 System Manager                                                                                                      Altera Corporation

         Send Feedback
<!-- p.6-112 (pdf 330) -->
                                                                                                                                    cv_5v4
    6-112         EMACIO6                                                                                                        2020.02.28

                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                 Bit Fields

            31        30       29      28   27   26     25       24      23     22      21    20      19     18         17          16

                                                                 Reserved

            15        14       13      12   11   10     9        8        7     6        5    4        3     2          1           0

                                                      Reserved                                                                sel
                                                                                                                             RW 0x0



            EMACIO5 Fields

            Bit                     Name                                  Description                             Access        Reset
            1:0      sel                         Select peripheral signals connected emac0_rx_d0. 0 :              RW            0x0
                                                 Pin is connected to GPIO/LoanIO number 5. 1 : Pin is
                                                 connected to Peripheral signal not applicable. 2 : Pin
                                                 is connected to Peripheral signal USB1.D4. 3 : Pin is
                                                 connected to Peripheral signal RGMII0.RXD0.


            EMACIO6
              This register is used to control the peripherals connected to emac0_mdio Only reset by a cold reset
              (ignores warm reset). NOTE: These registers should not be modified after IO configuration.There is no
              support for dynamically changing the Pin Mux selections.


                      Module Instance                        Base Address                            Register Address
            sysmgr                                    0xFFD08000                        0xFFD08418


                  Offset: 0x418
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                 Bit Fields

            31        30       29      28   27   26     25       24      23     22      21    20      19     18         17          16

                                                                 Reserved

            15        14       13      12   11   10     9        8        7     6        5    4        3     2          1           0

                                                      Reserved                                                                sel
                                                                                                                             RW 0x0




Altera Corporation                                                                                                   System Manager

                                                                                                                     Send Feedback
<!-- p.6-113 (pdf 331) -->
cv_5v4
2020.02.28                                                                                                    EMACIO7             6-113

             EMACIO6 Fields

             Bit                     Name                                  Description                             Access        Reset
             1:0     sel                          Select peripheral signals connected emac0_mdio. 0 :               RW            0x0
                                                  Pin is connected to GPIO/LoanIO number 6. 1 : Pin is
                                                  connected to Peripheral signal I2C2.SDA. 2 : Pin is
                                                  connected to Peripheral signal USB1.D5. 3 : Pin is
                                                  connected to Peripheral signal RGMII0.MDIO.


             EMACIO7
               This register is used to control the peripherals connected to emac0_mdc Only reset by a cold reset (ignores
               warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
               dynamically changing the Pin Mux selections.


                       Module Instance                        Base Address                            Register Address
             sysmgr                                    0xFFD08000                        0xFFD0841C


                   Offset: 0x41C
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19     18         17          16

                                                                  Reserved

             15        14       13      12   11   10     9        8        7     6        5    4        3     2          1           0

                                                       Reserved                                                                sel
                                                                                                                              RW 0x0



             EMACIO7 Fields

             Bit                     Name                                  Description                             Access        Reset
             1:0     sel                          Select peripheral signals connected emac0_mdc. 0 :                RW            0x0
                                                  Pin is connected to GPIO/LoanIO number 7. 1 : Pin is
                                                  connected to Peripheral signal I2C2.SCL. 2 : Pin is
                                                  connected to Peripheral signal USB1.D6. 3 : Pin is
                                                  connected to Peripheral signal RGMII0.MDC.




 System Manager                                                                                                      Altera Corporation

         Send Feedback
<!-- p.6-114 (pdf 332) -->
                                                                                                                                    cv_5v4
    6-114         EMACIO8                                                                                                        2020.02.28

            EMACIO8
              This register is used to control the peripherals connected to emac0_rx_ctl Only reset by a cold reset
              (ignores warm reset). NOTE: These registers should not be modified after IO configuration.There is no
              support for dynamically changing the Pin Mux selections.


                      Module Instance                        Base Address                            Register Address
            sysmgr                                    0xFFD08000                        0xFFD08420


                  Offset: 0x420
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                 Bit Fields

            31        30       29      28   27   26     25       24      23     22      21    20      19     18         17          16

                                                                 Reserved

            15        14       13      12   11   10     9        8        7     6        5    4        3     2          1           0

                                                      Reserved                                                                sel
                                                                                                                             RW 0x0



            EMACIO8 Fields

            Bit                     Name                                  Description                             Access        Reset
            1:0      sel                         Select peripheral signals connected emac0_rx_ctl. 0 :             RW            0x0
                                                 Pin is connected to GPIO/LoanIO number 8. 1 : Pin is
                                                 connected to Peripheral signal not applicable. 2 : Pin
                                                 is connected to Peripheral signal USB1.D7. 3 : Pin is
                                                 connected to Peripheral signal RGMII0.RX_CTL.


            EMACIO9
              This register is used to control the peripherals connected to emac0_tx_ctl Only reset by a cold reset
              (ignores warm reset). NOTE: These registers should not be modified after IO configuration.There is no
              support for dynamically changing the Pin Mux selections.


                      Module Instance                        Base Address                            Register Address
            sysmgr                                    0xFFD08000                        0xFFD08424


                  Offset: 0x424
                  Access: RW



Altera Corporation                                                                                                   System Manager

                                                                                                                     Send Feedback
<!-- p.6-115 (pdf 333) -->
cv_5v4
2020.02.28                                                                                                   EMACIO10             6-115

                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19     18         17          16

                                                                  Reserved

             15        14       13      12   11   10     9        8        7     6        5    4        3     2          1           0

                                                       Reserved                                                                sel
                                                                                                                              RW 0x0



             EMACIO9 Fields

             Bit                     Name                                  Description                             Access        Reset
             1:0     sel                          Select peripheral signals connected emac0_tx_ctl. 0 :             RW            0x0
                                                  Pin is connected to GPIO/LoanIO number 9. 1 : Pin is
                                                  connected to Peripheral signal not applicable. 2 : Pin
                                                  is connected to Peripheral signal not applicable. 3 :
                                                  Pin is connected to Peripheral signal RGMII0.TX_
                                                  CTL.


             EMACIO10
               This register is used to control the peripherals connected to emac0_rx_clk Only reset by a cold reset
               (ignores warm reset). NOTE: These registers should not be modified after IO configuration.There is no
               support for dynamically changing the Pin Mux selections.


                       Module Instance                        Base Address                            Register Address
             sysmgr                                    0xFFD08000                        0xFFD08428


                   Offset: 0x428
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19     18         17          16

                                                                  Reserved

             15        14       13      12   11   10     9        8        7     6        5    4        3     2          1           0

                                                       Reserved                                                                sel
                                                                                                                              RW 0x0



 System Manager                                                                                                      Altera Corporation

         Send Feedback
<!-- p.6-116 (pdf 334) -->
                                                                                                                                    cv_5v4
    6-116         EMACIO11                                                                                                       2020.02.28

            EMACIO10 Fields

            Bit                     Name                                  Description                             Access        Reset
            1:0      sel                         Select peripheral signals connected emac0_rx_clk. 0 :             RW            0x0
                                                 Pin is connected to GPIO/LoanIO number 10. 1 : Pin
                                                 is connected to Peripheral signal not applicable. 2 :
                                                 Pin is connected to Peripheral signal USB1.CLK. 3 :
                                                 Pin is connected to Peripheral signal RGMII0.RX_
                                                 CLK.


            EMACIO11
              This register is used to control the peripherals connected to emac0_rx_d1 Only reset by a cold reset
              (ignores warm reset). NOTE: These registers should not be modified after IO configuration.There is no
              support for dynamically changing the Pin Mux selections.


                      Module Instance                        Base Address                            Register Address
            sysmgr                                    0xFFD08000                        0xFFD0842C


                  Offset: 0x42C
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                 Bit Fields

            31        30       29      28   27   26     25       24      23     22      21    20      19     18         17          16

                                                                 Reserved

            15        14       13      12   11   10     9        8        7     6        5    4        3     2          1           0

                                                      Reserved                                                                sel
                                                                                                                             RW 0x0



            EMACIO11 Fields

            Bit                     Name                                  Description                             Access        Reset
            1:0      sel                         Select peripheral signals connected emac0_rx_d1. 0 :              RW            0x0
                                                 Pin is connected to GPIO/LoanIO number 11. 1 : Pin
                                                 is connected to Peripheral signal not applicable. 2 :
                                                 Pin is connected to Peripheral signal USB1.STP. 3 :
                                                 Pin is connected to Peripheral signal RGMII0.RXD1.




Altera Corporation                                                                                                   System Manager

                                                                                                                     Send Feedback
<!-- p.6-117 (pdf 335) -->
cv_5v4
2020.02.28                                                                                                   EMACIO12             6-117

             EMACIO12
               This register is used to control the peripherals connected to emac0_rx_d2 Only reset by a cold reset
               (ignores warm reset). NOTE: These registers should not be modified after IO configuration.There is no
               support for dynamically changing the Pin Mux selections.


                       Module Instance                        Base Address                            Register Address
             sysmgr                                    0xFFD08000                        0xFFD08430


                   Offset: 0x430
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19     18         17          16

                                                                  Reserved

             15        14       13      12   11   10     9        8        7     6        5    4        3     2          1           0

                                                       Reserved                                                                sel
                                                                                                                              RW 0x0



             EMACIO12 Fields

             Bit                     Name                                  Description                             Access        Reset
             1:0     sel                          Select peripheral signals connected emac0_rx_d2. 0 :              RW            0x0
                                                  Pin is connected to GPIO/LoanIO number 12. 1 : Pin
                                                  is connected to Peripheral signal not applicable. 2 :
                                                  Pin is connected to Peripheral signal USB1.DIR. 3 :
                                                  Pin is connected to Peripheral signal RGMII0.RXD2.


             EMACIO13
               This register is used to control the peripherals connected to emac0_rx_d3 Only reset by a cold reset
               (ignores warm reset). NOTE: These registers should not be modified after IO configuration.There is no
               support for dynamically changing the Pin Mux selections.


                       Module Instance                        Base Address                            Register Address
             sysmgr                                    0xFFD08000                        0xFFD08434


                   Offset: 0x434
                   Access: RW


 System Manager                                                                                                      Altera Corporation

         Send Feedback
<!-- p.6-118 (pdf 336) -->
                                                                                                                                    cv_5v4
    6-118         FLASHIO0                                                                                                       2020.02.28

                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                 Bit Fields

            31        30       29      28   27   26     25       24      23     22      21    20      19     18         17          16

                                                                 Reserved

            15        14       13      12   11   10     9        8        7     6        5    4        3     2          1           0

                                                      Reserved                                                                sel
                                                                                                                             RW 0x0



            EMACIO13 Fields

            Bit                     Name                                  Description                             Access        Reset
            1:0      sel                         Select peripheral signals connected emac0_rx_d3. 0 :              RW            0x0
                                                 Pin is connected to GPIO/LoanIO number 13. 1 : Pin
                                                 is connected to Peripheral signal not applicable. 2 :
                                                 Pin is connected to Peripheral signal USB1.NXT. 3 :
                                                 Pin is connected to Peripheral signal RGMII0.RXD3.


            FLASHIO0
               This register is used to control the peripherals connected to sdmmc_cmd Only reset by a cold reset
               (ignores warm reset). NOTE: These registers should not be modified after IO configuration.There is no
               support for dynamically changing the Pin Mux selections.


                      Module Instance                        Base Address                            Register Address
            sysmgr                                    0xFFD08000                        0xFFD08450


                  Offset: 0x450
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                 Bit Fields

            31        30       29      28   27   26     25       24      23     22      21    20      19     18         17          16

                                                                 Reserved

            15        14       13      12   11   10     9        8        7     6        5    4        3     2          1           0

                                                      Reserved                                                                sel
                                                                                                                             RW 0x0




Altera Corporation                                                                                                   System Manager

                                                                                                                     Send Feedback
<!-- p.6-119 (pdf 337) -->
cv_5v4
2020.02.28                                                                                                    FLASHIO1            6-119

             FLASHIO0 Fields

             Bit                     Name                                  Description                             Access        Reset
             1:0     sel                          Select peripheral signals connected sdmmc_cmd. 0 :                RW            0x0
                                                  Pin is connected to GPIO/LoanIO number 36. 1 : Pin
                                                  is connected to Peripheral signal not applicable. 2 :
                                                  Pin is connected to Peripheral signal USB0.D0. 3 : Pin
                                                  is connected to Peripheral signal SDMMC.CMD.


             FLASHIO1
                This register is used to control the peripherals connected to sdmmc_pwren Only reset by a cold reset
                (ignores warm reset). NOTE: These registers should not be modified after IO configuration.There is no
                support for dynamically changing the Pin Mux selections.


                       Module Instance                        Base Address                            Register Address
             sysmgr                                    0xFFD08000                        0xFFD08454


                   Offset: 0x454
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19     18         17          16

                                                                  Reserved

             15        14       13      12   11   10     9        8        7     6        5    4        3     2          1           0

                                                       Reserved                                                                sel
                                                                                                                              RW 0x0



             FLASHIO1 Fields

             Bit                     Name                                  Description                             Access        Reset
             1:0     sel                          Select peripheral signals connected sdmmc_pwren. 0 :              RW            0x0
                                                  Pin is connected to GPIO/LoanIO number 37. 1 : Pin
                                                  is connected to Peripheral signal not applicable. 2 :
                                                  Pin is connected to Peripheral signal USB0.D1. 3 : Pin
                                                  is connected to Peripheral signal SDMMC.PWREN.




 System Manager                                                                                                      Altera Corporation

         Send Feedback
<!-- p.6-120 (pdf 338) -->
                                                                                                                                    cv_5v4
    6-120         FLASHIO2                                                                                                       2020.02.28

            FLASHIO2
               This register is used to control the peripherals connected to sdmmc_d0 Only reset by a cold reset (ignores
               warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
               dynamically changing the Pin Mux selections.


                      Module Instance                        Base Address                            Register Address
            sysmgr                                    0xFFD08000                        0xFFD08458


                  Offset: 0x458
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                 Bit Fields

            31        30       29      28   27   26     25       24      23     22      21    20      19     18         17          16

                                                                 Reserved

            15        14       13      12   11   10     9        8        7     6        5    4        3     2          1           0

                                                      Reserved                                                                sel
                                                                                                                             RW 0x0



            FLASHIO2 Fields

            Bit                     Name                                  Description                             Access        Reset
            1:0      sel                         Select peripheral signals connected sdmmc_d0. 0 :                 RW            0x0
                                                 Pin is connected to GPIO/LoanIO number 38. 1 : Pin
                                                 is connected to Peripheral signal not applicable. 2 :
                                                 Pin is connected to Peripheral signal USB0.D2. 3 : Pin
                                                 is connected to Peripheral signal SDMMC.D0.


            FLASHIO3
               This register is used to control the peripherals connected to sdmmc_d1 Only reset by a cold reset (ignores
               warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
               dynamically changing the Pin Mux selections.


                      Module Instance                        Base Address                            Register Address
            sysmgr                                    0xFFD08000                        0xFFD0845C


                  Offset: 0x45C
                  Access: RW



Altera Corporation                                                                                                   System Manager

                                                                                                                     Send Feedback
<!-- p.6-121 (pdf 339) -->
cv_5v4
2020.02.28                                                                                                    FLASHIO4            6-121

                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19     18         17          16

                                                                  Reserved

             15        14       13      12   11   10     9        8        7     6        5    4        3     2          1           0

                                                       Reserved                                                                sel
                                                                                                                              RW 0x0



             FLASHIO3 Fields

             Bit                     Name                                  Description                             Access        Reset
             1:0     sel                          Select peripheral signals connected sdmmc_d1. 0 :                 RW            0x0
                                                  Pin is connected to GPIO/LoanIO number 39. 1 : Pin
                                                  is connected to Peripheral signal not applicable. 2 :
                                                  Pin is connected to Peripheral signal USB0.D3. 3 : Pin
                                                  is connected to Peripheral signal SDMMC.D1.


             FLASHIO4
                This register is used to control the peripherals connected to sdmmc_d4 Only reset by a cold reset (ignores
                warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
                dynamically changing the Pin Mux selections.


                       Module Instance                        Base Address                            Register Address
             sysmgr                                    0xFFD08000                        0xFFD08460


                   Offset: 0x460
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19     18         17          16

                                                                  Reserved

             15        14       13      12   11   10     9        8        7     6        5    4        3     2          1           0

                                                       Reserved                                                                sel
                                                                                                                              RW 0x0




 System Manager                                                                                                      Altera Corporation

         Send Feedback
<!-- p.6-122 (pdf 340) -->
                                                                                                                                    cv_5v4
    6-122         FLASHIO5                                                                                                       2020.02.28

            FLASHIO4 Fields

            Bit                     Name                                  Description                             Access        Reset
            1:0      sel                         Select peripheral signals connected sdmmc_d4. 0 :                 RW            0x0
                                                 Pin is connected to GPIO/LoanIO number 40. 1 : Pin
                                                 is connected to Peripheral signal not applicable. 2 :
                                                 Pin is connected to Peripheral signal USB0.D4. 3 : Pin
                                                 is connected to Peripheral signal SDMMC.D4.


            FLASHIO5
               This register is used to control the peripherals connected to sdmmc_d5 Only reset by a cold reset (ignores
               warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
               dynamically changing the Pin Mux selections.


                      Module Instance                        Base Address                            Register Address
            sysmgr                                    0xFFD08000                        0xFFD08464


                  Offset: 0x464
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                 Bit Fields

            31        30       29      28   27   26     25       24      23     22      21    20      19     18         17          16

                                                                 Reserved

            15        14       13      12   11   10     9        8        7     6        5    4        3     2          1           0

                                                      Reserved                                                                sel
                                                                                                                             RW 0x0



            FLASHIO5 Fields

            Bit                     Name                                  Description                             Access        Reset
            1:0      sel                         Select peripheral signals connected sdmmc_d5. 0 :                 RW            0x0
                                                 Pin is connected to GPIO/LoanIO number 41. 1 : Pin
                                                 is connected to Peripheral signal not applicable. 2 :
                                                 Pin is connected to Peripheral signal USB0.D5. 3 : Pin
                                                 is connected to Peripheral signal SDMMC.D5.




Altera Corporation                                                                                                   System Manager

                                                                                                                     Send Feedback
<!-- p.6-123 (pdf 341) -->
cv_5v4
2020.02.28                                                                                                    FLASHIO6            6-123

             FLASHIO6
                This register is used to control the peripherals connected to sdmmc_d6 Only reset by a cold reset (ignores
                warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
                dynamically changing the Pin Mux selections.


                       Module Instance                        Base Address                            Register Address
             sysmgr                                    0xFFD08000                        0xFFD08468


                   Offset: 0x468
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19     18         17          16

                                                                  Reserved

             15        14       13      12   11   10     9        8        7     6        5    4        3     2          1           0

                                                       Reserved                                                                sel
                                                                                                                              RW 0x0



             FLASHIO6 Fields

             Bit                     Name                                  Description                             Access        Reset
             1:0     sel                          Select peripheral signals connected sdmmc_d6. 0 :                 RW            0x0
                                                  Pin is connected to GPIO/LoanIO number 42. 1 : Pin
                                                  is connected to Peripheral signal not applicable. 2 :
                                                  Pin is connected to Peripheral signal USB0.D6. 3 : Pin
                                                  is connected to Peripheral signal SDMMC.D6.


             FLASHIO7
                This register is used to control the peripherals connected to sdmmc_d7 Only reset by a cold reset (ignores
                warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
                dynamically changing the Pin Mux selections.


                       Module Instance                        Base Address                            Register Address
             sysmgr                                    0xFFD08000                        0xFFD0846C


                   Offset: 0x46C
                   Access: RW


 System Manager                                                                                                      Altera Corporation

         Send Feedback
<!-- p.6-124 (pdf 342) -->
                                                                                                                                    cv_5v4
    6-124         FLASHIO8                                                                                                       2020.02.28

                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                 Bit Fields

            31        30       29      28   27   26     25       24      23     22      21    20      19     18         17          16

                                                                 Reserved

            15        14       13      12   11   10     9        8        7     6        5    4        3     2          1           0

                                                      Reserved                                                                sel
                                                                                                                             RW 0x0



            FLASHIO7 Fields

            Bit                     Name                                  Description                             Access        Reset
            1:0      sel                         Select peripheral signals connected sdmmc_d7. 0 :                 RW            0x0
                                                 Pin is connected to GPIO/LoanIO number 43. 1 : Pin
                                                 is connected to Peripheral signal not applicable. 2 :
                                                 Pin is connected to Peripheral signal USB0.D7. 3 : Pin
                                                 is connected to Peripheral signal SDMMC.D7.


            FLASHIO8
               This register is used to control the peripherals connected to sdmmc_clk_in Only reset by a cold reset
               (ignores warm reset). NOTE: These registers should not be modified after IO configuration.There is no
               support for dynamically changing the Pin Mux selections.


                      Module Instance                        Base Address                            Register Address
            sysmgr                                    0xFFD08000                        0xFFD08470


                  Offset: 0x470
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                 Bit Fields

            31        30       29      28   27   26     25       24      23     22      21    20      19     18         17          16

                                                                 Reserved

            15        14       13      12   11   10     9        8        7     6        5    4        3     2          1           0

                                                      Reserved                                                                sel
                                                                                                                             RW 0x0




Altera Corporation                                                                                                   System Manager

                                                                                                                     Send Feedback
<!-- p.6-125 (pdf 343) -->
cv_5v4
2020.02.28                                                                                                    FLASHIO9            6-125

             FLASHIO8 Fields

             Bit                     Name                                  Description                             Access        Reset
             1:0     sel                          Select peripheral signals connected sdmmc_clk_in. 0 :             RW            0x0
                                                  Pin is connected to GPIO/LoanIO number 44. 1 : Pin
                                                  is connected to Peripheral signal not applicable. 2 :
                                                  Pin is connected to Peripheral signal USB0.CLK. 3 :
                                                  Pin is connected to Peripheral signal SDMMC.CLK_
                                                  IN.


             FLASHIO9
                This register is used to control the peripherals connected to sdmmc_clk Only reset by a cold reset (ignores
                warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
                dynamically changing the Pin Mux selections.


                       Module Instance                        Base Address                            Register Address
             sysmgr                                    0xFFD08000                        0xFFD08474


                   Offset: 0x474
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19     18         17          16

                                                                  Reserved

             15        14       13      12   11   10     9        8        7     6        5    4        3     2          1           0

                                                       Reserved                                                                sel
                                                                                                                              RW 0x0



             FLASHIO9 Fields

             Bit                     Name                                  Description                             Access        Reset
             1:0     sel                          Select peripheral signals connected sdmmc_clk. 0 :                RW            0x0
                                                  Pin is connected to GPIO/LoanIO number 45. 1 : Pin
                                                  is connected to Peripheral signal not applicable. 2 :
                                                  Pin is connected to Peripheral signal USB0.STP. 3 :
                                                  Pin is connected to Peripheral signal SDMMC.CLK.




 System Manager                                                                                                      Altera Corporation

         Send Feedback
<!-- p.6-126 (pdf 344) -->
                                                                                                                                    cv_5v4
    6-126         FLASHIO10                                                                                                      2020.02.28

            FLASHIO10
               This register is used to control the peripherals connected to sdmmc_d2 Only reset by a cold reset (ignores
               warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
               dynamically changing the Pin Mux selections.


                      Module Instance                        Base Address                            Register Address
            sysmgr                                    0xFFD08000                        0xFFD08478


                  Offset: 0x478
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                 Bit Fields

            31        30       29      28   27   26     25       24      23     22      21    20      19     18         17          16

                                                                 Reserved

            15        14       13      12   11   10     9        8        7     6        5    4        3     2          1           0

                                                      Reserved                                                                sel
                                                                                                                             RW 0x0



            FLASHIO10 Fields

            Bit                     Name                                  Description                             Access        Reset
            1:0      sel                         Select peripheral signals connected sdmmc_d2. 0 :                 RW            0x0
                                                 Pin is connected to GPIO/LoanIO number 46. 1 : Pin
                                                 is connected to Peripheral signal not applicable. 2 :
                                                 Pin is connected to Peripheral signal USB0.DIR. 3 :
                                                 Pin is connected to Peripheral signal SDMMC.D2.


            FLASHIO11
               This register is used to control the peripherals connected to sdmmc_d3 Only reset by a cold reset (ignores
               warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
               dynamically changing the Pin Mux selections.


                      Module Instance                        Base Address                            Register Address
            sysmgr                                    0xFFD08000                        0xFFD0847C


                  Offset: 0x47C
                  Access: RW



Altera Corporation                                                                                                   System Manager

                                                                                                                     Send Feedback
<!-- p.6-127 (pdf 345) -->
cv_5v4
2020.02.28                                                                                                  GENERALIO0            6-127

                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19     18         17          16

                                                                  Reserved

             15        14       13      12   11   10     9        8        7     6        5    4        3     2          1           0

                                                       Reserved                                                                sel
                                                                                                                              RW 0x0



             FLASHIO11 Fields

             Bit                     Name                                  Description                             Access        Reset
             1:0     sel                          Select peripheral signals connected sdmmc_d3. 0 :                 RW            0x0
                                                  Pin is connected to GPIO/LoanIO number 47. 1 : Pin
                                                  is connected to Peripheral signal not applicable. 2 :
                                                  Pin is connected to Peripheral signal USB0.NXT. 3 :
                                                  Pin is connected to Peripheral signal SDMMC.D3.


             GENERALIO0
                This register is used to control the peripherals connected to trace_clk Only reset by a cold reset (ignores
                warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
                dynamically changing the Pin Mux selections.


                       Module Instance                        Base Address                            Register Address
             sysmgr                                    0xFFD08000                        0xFFD08480


                   Offset: 0x480
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19     18         17          16

                                                                  Reserved

             15        14       13      12   11   10     9        8        7     6        5    4        3     2          1           0

                                                       Reserved                                                                sel
                                                                                                                              RW 0x0




 System Manager                                                                                                      Altera Corporation

         Send Feedback
<!-- p.6-128 (pdf 346) -->
                                                                                                                                    cv_5v4
    6-128         GENERALIO1                                                                                                     2020.02.28

            GENERALIO0 Fields

            Bit                     Name                                  Description                             Access        Reset
            1:0      sel                         Select peripheral signals connected trace_clk. 0 : Pin            RW            0x0
                                                 is connected to GPIO/LoanIO number 48. 1 : Pin is
                                                 connected to Peripheral signal not applicable. 2 : Pin
                                                 is connected to Peripheral signal not applicable. 3 :
                                                 Pin is connected to Peripheral signal TRACE.CLK.


            GENERALIO1
               This register is used to control the peripherals connected to trace_d0 Only reset by a cold reset (ignores
               warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
               dynamically changing the Pin Mux selections.


                      Module Instance                        Base Address                            Register Address
            sysmgr                                    0xFFD08000                        0xFFD08484


                  Offset: 0x484
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                 Bit Fields

            31        30       29      28   27   26     25       24      23     22      21    20      19     18         17          16

                                                                 Reserved

            15        14       13      12   11   10      9       8        7     6        5    4        3     2          1           0

                                                      Reserved                                                                sel
                                                                                                                             RW 0x0



            GENERALIO1 Fields

            Bit                     Name                                  Description                             Access        Reset
            1:0      sel                         Select peripheral signals connected trace_d0. 0 : Pin is          RW            0x0
                                                 connected to GPIO/LoanIO number 49. 1 : Pin is
                                                 connected to Peripheral signal UART0.RX. 2 : Pin is
                                                 connected to Peripheral signal SPIS0.CLK. 3 : Pin is
                                                 connected to Peripheral signal TRACE.D0.




Altera Corporation                                                                                                   System Manager

                                                                                                                     Send Feedback
<!-- p.6-129 (pdf 347) -->
cv_5v4
2020.02.28                                                                                                  GENERALIO2            6-129

             GENERALIO2
                This register is used to control the peripherals connected to trace_d1 Only reset by a cold reset (ignores
                warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
                dynamically changing the Pin Mux selections.


                       Module Instance                        Base Address                            Register Address
             sysmgr                                    0xFFD08000                        0xFFD08488


                   Offset: 0x488
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19     18         17          16

                                                                  Reserved

             15        14       13      12   11   10      9       8        7     6        5    4        3     2          1           0

                                                       Reserved                                                                sel
                                                                                                                              RW 0x0



             GENERALIO2 Fields

             Bit                     Name                                  Description                             Access        Reset
             1:0     sel                          Select peripheral signals connected trace_d1. 0 : Pin is          RW            0x0
                                                  connected to GPIO/LoanIO number 50. 1 : Pin is
                                                  connected to Peripheral signal UART0.TX. 2 : Pin is
                                                  connected to Peripheral signal SPIS0.MOSI. 3 : Pin is
                                                  connected to Peripheral signal TRACE.D1.


             GENERALIO3
                This register is used to control the peripherals connected to trace_d2 Only reset by a cold reset (ignores
                warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
                dynamically changing the Pin Mux selections.


                       Module Instance                        Base Address                            Register Address
             sysmgr                                    0xFFD08000                        0xFFD0848C


                   Offset: 0x48C
                   Access: RW


 System Manager                                                                                                      Altera Corporation

         Send Feedback
<!-- p.6-130 (pdf 348) -->
                                                                                                                                    cv_5v4
    6-130         GENERALIO4                                                                                                     2020.02.28

                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                 Bit Fields

            31        30       29      28   27   26     25       24      23     22      21    20      19     18         17          16

                                                                 Reserved

            15        14       13      12   11   10      9       8        7     6        5    4        3     2          1           0

                                                      Reserved                                                                sel
                                                                                                                             RW 0x0



            GENERALIO3 Fields

            Bit                     Name                                  Description                             Access        Reset
            1:0      sel                         Select peripheral signals connected trace_d2. 0 : Pin is          RW            0x0
                                                 connected to GPIO/LoanIO number 51. 1 : Pin is
                                                 connected to Peripheral signal I2C1.SDA. 2 : Pin is
                                                 connected to Peripheral signal SPIS0.MISO. 3 : Pin is
                                                 connected to Peripheral signal TRACE.D2.


            GENERALIO4
               This register is used to control the peripherals connected to trace_d3 Only reset by a cold reset (ignores
               warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
               dynamically changing the Pin Mux selections.


                      Module Instance                        Base Address                            Register Address
            sysmgr                                    0xFFD08000                        0xFFD08490


                  Offset: 0x490
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                 Bit Fields

            31        30       29      28   27   26     25       24      23     22      21    20      19     18         17          16

                                                                 Reserved

            15        14       13      12   11   10      9       8        7     6        5    4        3     2          1           0

                                                      Reserved                                                                sel
                                                                                                                             RW 0x0




Altera Corporation                                                                                                   System Manager

                                                                                                                     Send Feedback
<!-- p.6-131 (pdf 349) -->
cv_5v4
2020.02.28                                                                                                  GENERALIO5            6-131

             GENERALIO4 Fields

             Bit                     Name                                  Description                             Access        Reset
             1:0     sel                          Select peripheral signals connected trace_d3. 0 : Pin is          RW            0x0
                                                  connected to GPIO/LoanIO number 52. 1 : Pin is
                                                  connected to Peripheral signal I2C1.SCL. 2 : Pin is
                                                  connected to Peripheral signal SPIS0.SS0. 3 : Pin is
                                                  connected to Peripheral signal TRACE.D3.


             GENERALIO5
                This register is used to control the peripherals connected to trace_d4 Only reset by a cold reset (ignores
                warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
                dynamically changing the Pin Mux selections.


                       Module Instance                        Base Address                            Register Address
             sysmgr                                    0xFFD08000                        0xFFD08494


                   Offset: 0x494
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19     18         17          16

                                                                  Reserved

             15        14       13      12   11   10      9       8        7     6        5    4        3     2          1           0

                                                       Reserved                                                                sel
                                                                                                                              RW 0x0



             GENERALIO5 Fields

             Bit                     Name                                  Description                             Access        Reset
             1:0     sel                          Select peripheral signals connected trace_d4. 0 : Pin is          RW            0x0
                                                  connected to GPIO/LoanIO number 53. 1 : Pin is
                                                  connected to Peripheral signal CAN1.RX. 2 : Pin is
                                                  connected to Peripheral signal SPIS1.CLK. 3 : Pin is
                                                  connected to Peripheral signal TRACE.D4.




 System Manager                                                                                                      Altera Corporation

         Send Feedback
<!-- p.6-132 (pdf 350) -->
                                                                                                                                    cv_5v4
    6-132         GENERALIO6                                                                                                     2020.02.28

            GENERALIO6
               This register is used to control the peripherals connected to trace_d5 Only reset by a cold reset (ignores
               warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
               dynamically changing the Pin Mux selections.


                      Module Instance                        Base Address                            Register Address
            sysmgr                                    0xFFD08000                        0xFFD08498


                  Offset: 0x498
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                 Bit Fields

            31        30       29      28   27   26     25       24      23     22      21    20      19     18         17          16

                                                                 Reserved

            15        14       13      12   11   10      9       8        7     6        5    4        3     2          1           0

                                                      Reserved                                                                sel
                                                                                                                             RW 0x0



            GENERALIO6 Fields

            Bit                     Name                                  Description                             Access        Reset
            1:0      sel                         Select peripheral signals connected trace_d5. 0 : Pin is          RW            0x0
                                                 connected to GPIO/LoanIO number 54. 1 : Pin is
                                                 connected to Peripheral signal CAN1.TX. 2 : Pin is
                                                 connected to Peripheral signal SPIS1.MOSI. 3 : Pin is
                                                 connected to Peripheral signal TRACE.D5.


            GENERALIO7
               This register is used to control the peripherals connected to trace_d6 Only reset by a cold reset (ignores
               warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
               dynamically changing the Pin Mux selections.


                      Module Instance                        Base Address                            Register Address
            sysmgr                                    0xFFD08000                        0xFFD0849C


                  Offset: 0x49C
                  Access: RW



Altera Corporation                                                                                                   System Manager

                                                                                                                     Send Feedback
<!-- p.6-133 (pdf 351) -->
cv_5v4
2020.02.28                                                                                                  GENERALIO8            6-133

                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19     18         17          16

                                                                  Reserved

             15        14       13      12   11   10      9       8        7     6        5    4        3     2          1           0

                                                       Reserved                                                                sel
                                                                                                                              RW 0x0



             GENERALIO7 Fields

             Bit                     Name                                  Description                             Access        Reset
             1:0     sel                          Select peripheral signals connected trace_d6. 0 : Pin is          RW            0x0
                                                  connected to GPIO/LoanIO number 55. 1 : Pin is
                                                  connected to Peripheral signal I2C0.SDA. 2 : Pin is
                                                  connected to Peripheral signal SPIS1.SS0. 3 : Pin is
                                                  connected to Peripheral signal TRACE.D6.


             GENERALIO8
                This register is used to control the peripherals connected to trace_d7 Only reset by a cold reset (ignores
                warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
                dynamically changing the Pin Mux selections.


                       Module Instance                        Base Address                            Register Address
             sysmgr                                    0xFFD08000                        0xFFD084A0


                   Offset: 0x4A0
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19     18         17          16

                                                                  Reserved

             15        14       13      12   11   10      9       8        7     6        5    4        3     2          1           0

                                                       Reserved                                                                sel
                                                                                                                              RW 0x0




 System Manager                                                                                                      Altera Corporation

         Send Feedback
<!-- p.6-134 (pdf 352) -->
                                                                                                                                    cv_5v4
    6-134         GENERALIO9                                                                                                     2020.02.28

            GENERALIO8 Fields

            Bit                     Name                                  Description                             Access        Reset
            1:0      sel                         Select peripheral signals connected trace_d7. 0 : Pin is          RW            0x0
                                                 connected to GPIO/LoanIO number 56. 1 : Pin is
                                                 connected to Peripheral signal I2C0.SCL. 2 : Pin is
                                                 connected to Peripheral signal SPIS1.MISO. 3 : Pin is
                                                 connected to Peripheral signal TRACE.D7.


            GENERALIO9
               This register is used to control the peripherals connected to spim0_clk Only reset by a cold reset (ignores
               warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
               dynamically changing the Pin Mux selections.


                      Module Instance                        Base Address                            Register Address
            sysmgr                                    0xFFD08000                        0xFFD084A4


                  Offset: 0x4A4
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                 Bit Fields

            31        30       29      28   27   26     25       24      23     22      21    20      19     18         17          16

                                                                 Reserved

            15        14       13      12   11   10      9       8        7     6        5    4        3     2          1           0

                                                      Reserved                                                                sel
                                                                                                                             RW 0x0



            GENERALIO9 Fields

            Bit                     Name                                  Description                             Access        Reset
            1:0      sel                         Select peripheral signals connected spim0_clk. 0 : Pin            RW            0x0
                                                 is connected to GPIO/LoanIO number 57. 1 : Pin is
                                                 connected to Peripheral signal UART0.CTS. 2 : Pin is
                                                 connected to Peripheral signal I2C1.SDA. 3 : Pin is
                                                 connected to Peripheral signal SPIM0.CLK.




Altera Corporation                                                                                                   System Manager

                                                                                                                     Send Feedback
<!-- p.6-135 (pdf 353) -->
cv_5v4
2020.02.28                                                                                                  GENERALIO10            6-135

             GENERALIO10
                This register is used to control the peripherals connected to spim0_mosi Only reset by a cold reset (ignores
                warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
                dynamically changing the Pin Mux selections.


                       Module Instance                        Base Address                            Register Address
             sysmgr                                    0xFFD08000                        0xFFD084A8


                   Offset: 0x4A8
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19      18         17          16

                                                                  Reserved

             15        14       13      12   11   10     9        8        7     6        5    4        3      2          1           0

                                                       Reserved                                                                 sel
                                                                                                                               RW 0x0



             GENERALIO10 Fields

             Bit                     Name                                  Description                              Access        Reset
             1:0     sel                          Select peripheral signals connected spim0_mosi. 0 :                RW            0x0
                                                  Pin is connected to GPIO/LoanIO number 58. 1 : Pin
                                                  is connected to Peripheral signal UART0.RTS. 2 : Pin
                                                  is connected to Peripheral signal I2C1.SCL. 3 : Pin is
                                                  connected to Peripheral signal SPIM0.MOSI.


             GENERALIO11
                This register is used to control the peripherals connected to spim0_miso Only reset by a cold reset (ignores
                warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
                dynamically changing the Pin Mux selections.


                       Module Instance                        Base Address                            Register Address
             sysmgr                                    0xFFD08000                        0xFFD084AC


                   Offset: 0x4AC
                   Access: RW


 System Manager                                                                                                       Altera Corporation

         Send Feedback
<!-- p.6-136 (pdf 354) -->
                                                                                                                                    cv_5v4
    6-136         GENERALIO12                                                                                                    2020.02.28

                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                 Bit Fields

            31        30       29      28   27   26     25       24      23     22      21    20      19     18         17          16

                                                                 Reserved

            15        14       13      12   11   10     9        8        7     6        5    4        3     2          1           0

                                                      Reserved                                                                sel
                                                                                                                             RW 0x0



            GENERALIO11 Fields

            Bit                     Name                                  Description                             Access        Reset
            1:0      sel                         Select peripheral signals connected spim0_miso. 0 :               RW            0x0
                                                 Pin is connected to GPIO/LoanIO number 59. 1 : Pin
                                                 is connected to Peripheral signal UART1.CTS. 2 : Pin
                                                 is connected to Peripheral signal CAN1.RX. 3 : Pin is
                                                 connected to Peripheral signal SPIM0.MISO.


            GENERALIO12
               This register is used to control the peripherals connected to spim0_ss0 Only reset by a cold reset (ignores
               warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
               dynamically changing the Pin Mux selections.


                      Module Instance                        Base Address                            Register Address
            sysmgr                                    0xFFD08000                        0xFFD084B0


                  Offset: 0x4B0
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                 Bit Fields

            31        30       29      28   27   26     25       24      23     22      21    20      19     18         17          16

                                                                 Reserved

            15        14       13      12   11   10     9        8        7     6        5    4        3     2          1           0

                                                      Reserved                                                                sel
                                                                                                                             RW 0x0




Altera Corporation                                                                                                   System Manager

                                                                                                                     Send Feedback
<!-- p.6-137 (pdf 355) -->
cv_5v4
2020.02.28                                                                                                  GENERALIO13            6-137

             GENERALIO12 Fields

             Bit                     Name                                  Description                              Access        Reset
             1:0     sel                          Select peripheral signals connected spim0_ss0. 0 : Pin             RW            0x0
                                                  is connected to GPIO/LoanIO number 60. 1 : Pin is
                                                  connected to Peripheral signal UART1.RTS. 2 : Pin is
                                                  connected to Peripheral signal CAN1.TX. 3 : Pin is
                                                  connected to Peripheral signal SPIM0.SS0.


             GENERALIO13
                This register is used to control the peripherals connected to uart0_rx Only reset by a cold reset (ignores
                warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
                dynamically changing the Pin Mux selections.


                       Module Instance                        Base Address                            Register Address
             sysmgr                                    0xFFD08000                        0xFFD084B4


                   Offset: 0x4B4
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19      18         17          16

                                                                  Reserved

             15        14       13      12   11   10      9       8        7     6        5    4        3      2          1           0

                                                       Reserved                                                                 sel
                                                                                                                               RW 0x0



             GENERALIO13 Fields

             Bit                     Name                                  Description                              Access        Reset
             1:0     sel                          Select peripheral signals connected uart0_rx. 0 : Pin is           RW            0x0
                                                  connected to GPIO/LoanIO number 61. 1 : Pin is
                                                  connected to Peripheral signal SPIM0.SS1. 2 : Pin is
                                                  connected to Peripheral signal CAN0.RX. 3 : Pin is
                                                  connected to Peripheral signal UART0.RX.




 System Manager                                                                                                       Altera Corporation

         Send Feedback
<!-- p.6-138 (pdf 356) -->
                                                                                                                                    cv_5v4
    6-138         GENERALIO14                                                                                                    2020.02.28

            GENERALIO14
               This register is used to control the peripherals connected to uart0_tx Only reset by a cold reset (ignores
               warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
               dynamically changing the Pin Mux selections.


                      Module Instance                        Base Address                            Register Address
            sysmgr                                    0xFFD08000                        0xFFD084B8


                  Offset: 0x4B8
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                 Bit Fields

            31        30       29      28   27   26     25       24      23     22      21    20      19     18         17          16

                                                                 Reserved

            15        14       13      12   11   10      9       8        7     6        5    4        3     2          1           0

                                                      Reserved                                                                sel
                                                                                                                             RW 0x0



            GENERALIO14 Fields

            Bit                     Name                                  Description                             Access        Reset
            1:0      sel                         Select peripheral signals connected uart0_tx. 0 : Pin is          RW            0x0
                                                 connected to GPIO/LoanIO number 62. 1 : Pin is
                                                 connected to Peripheral signal SPIM1.SS1. 2 : Pin is
                                                 connected to Peripheral signal CAN0.TX. 3 : Pin is
                                                 connected to Peripheral signal UART0.TX.


            GENERALIO15
               This register is used to control the peripherals connected to i2c0_sda Only reset by a cold reset (ignores
               warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
               dynamically changing the Pin Mux selections.


                      Module Instance                        Base Address                            Register Address
            sysmgr                                    0xFFD08000                        0xFFD084BC


                  Offset: 0x4BC
                  Access: RW



Altera Corporation                                                                                                   System Manager

                                                                                                                     Send Feedback
<!-- p.6-139 (pdf 357) -->
cv_5v4
2020.02.28                                                                                                  GENERALIO16            6-139

                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19      18         17          16

                                                                  Reserved

             15        14       13      12   11   10      9       8        7     6        5    4        3      2          1           0

                                                       Reserved                                                                 sel
                                                                                                                               RW 0x0



             GENERALIO15 Fields

             Bit                     Name                                  Description                              Access        Reset
             1:0     sel                          Select peripheral signals connected i2c0_sda. 0 : Pin is           RW            0x0
                                                  connected to GPIO/LoanIO number 63. 1 : Pin is
                                                  connected to Peripheral signal SPIM1.CLK. 2 : Pin is
                                                  connected to Peripheral signal UART1.RX. 3 : Pin is
                                                  connected to Peripheral signal I2C0.SDA.


             GENERALIO16
                This register is used to control the peripherals connected to i2c0_scl Only reset by a cold reset (ignores
                warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
                dynamically changing the Pin Mux selections.


                       Module Instance                        Base Address                            Register Address
             sysmgr                                    0xFFD08000                        0xFFD084C0


                   Offset: 0x4C0
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19      18         17          16

                                                                  Reserved

             15        14       13      12   11   10      9       8        7     6        5    4        3      2          1           0

                                                       Reserved                                                                 sel
                                                                                                                               RW 0x0




 System Manager                                                                                                       Altera Corporation

         Send Feedback
<!-- p.6-140 (pdf 358) -->
                                                                                                                                    cv_5v4
    6-140         GENERALIO17                                                                                                    2020.02.28

            GENERALIO16 Fields

            Bit                     Name                                  Description                             Access        Reset
            1:0      sel                         Select peripheral signals connected i2c0_scl. 0 : Pin is          RW            0x0
                                                 connected to GPIO/LoanIO number 64. 1 : Pin is
                                                 connected to Peripheral signal SPIM1.MOSI. 2 : Pin is
                                                 connected to Peripheral signal UART1.TX. 3 : Pin is
                                                 connected to Peripheral signal I2C0.SCL.


            GENERALIO17
               This register is used to control the peripherals connected to can0_rx Only reset by a cold reset (ignores
               warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
               dynamically changing the Pin Mux selections.


                      Module Instance                        Base Address                            Register Address
            sysmgr                                    0xFFD08000                        0xFFD084C4


                  Offset: 0x4C4
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                 Bit Fields

            31        30       29      28   27   26     25       24      23     22      21    20      19     18         17          16

                                                                 Reserved

            15        14       13      12   11   10      9       8        7     6        5    4        3     2          1           0

                                                      Reserved                                                                sel
                                                                                                                             RW 0x0



            GENERALIO17 Fields

            Bit                     Name                                  Description                             Access        Reset
            1:0      sel                         Select peripheral signals connected can0_rx. 0 : Pin is           RW            0x0
                                                 connected to GPIO/LoanIO number 65. 1 : Pin is
                                                 connected to Peripheral signal SPIM1.MISO. 2 : Pin is
                                                 connected to Peripheral signal UART0.RX. 3 : Pin is
                                                 connected to Peripheral signal CAN0.RX.




Altera Corporation                                                                                                   System Manager

                                                                                                                     Send Feedback
<!-- p.6-141 (pdf 359) -->
cv_5v4
2020.02.28                                                                                                  GENERALIO18            6-141

             GENERALIO18
                This register is used to control the peripherals connected to can0_tx Only reset by a cold reset (ignores
                warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
                dynamically changing the Pin Mux selections.


                       Module Instance                        Base Address                            Register Address
             sysmgr                                    0xFFD08000                        0xFFD084C8


                   Offset: 0x4C8
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19      18         17          16

                                                                  Reserved

             15        14       13      12   11   10      9       8        7     6        5    4        3      2          1           0

                                                       Reserved                                                                 sel
                                                                                                                               RW 0x0



             GENERALIO18 Fields

             Bit                     Name                                  Description                              Access        Reset
             1:0     sel                          Select peripheral signals connected can0_tx. 0 : Pin is            RW            0x0
                                                  connected to GPIO/LoanIO number 66. 1 : Pin is
                                                  connected to Peripheral signal SPIM1.SS0. 2 : Pin is
                                                  connected to Peripheral signal UART0.TX. 3 : Pin is
                                                  connected to Peripheral signal CAN0.TX.


             MIXED1IO0
                This register is used to control the peripherals connected to nand_ale Only reset by a cold reset (ignores
                warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
                dynamically changing the Pin Mux selections.


                       Module Instance                        Base Address                            Register Address
             sysmgr                                    0xFFD08000                        0xFFD08500


                   Offset: 0x500
                   Access: RW


 System Manager                                                                                                       Altera Corporation

         Send Feedback
<!-- p.6-142 (pdf 360) -->
                                                                                                                                    cv_5v4
    6-142         MIXED1IO1                                                                                                      2020.02.28

                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                 Bit Fields

            31        30       29      28   27   26     25       24      23     22      21    20      19     18         17          16

                                                                 Reserved

            15        14       13      12   11   10     9        8        7     6        5    4        3     2          1           0

                                                      Reserved                                                                sel
                                                                                                                             RW 0x0



            MIXED1IO0 Fields

            Bit                     Name                                  Description                             Access        Reset
            1:0      sel                         Select peripheral signals connected nand_ale. 0 : Pin             RW            0x0
                                                 is connected to GPIO/LoanIO number 14. 1 : Pin is
                                                 connected to Peripheral signal QSPI.SS3. 2 : Pin is
                                                 connected to Peripheral signal RGMII1.TX_CLK. 3 :
                                                 Pin is connected to Peripheral signal NAND.ale.


            MIXED1IO1
               This register is used to control the peripherals connected to nand_ce Only reset by a cold reset (ignores
               warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
               dynamically changing the Pin Mux selections.


                      Module Instance                        Base Address                            Register Address
            sysmgr                                    0xFFD08000                        0xFFD08504


                  Offset: 0x504
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                 Bit Fields

            31        30       29      28   27   26     25       24      23     22      21    20      19     18         17          16

                                                                 Reserved

            15        14       13      12   11   10     9        8        7     6        5    4        3     2          1           0

                                                      Reserved                                                                sel
                                                                                                                             RW 0x0




Altera Corporation                                                                                                   System Manager

                                                                                                                     Send Feedback
<!-- p.6-143 (pdf 361) -->
cv_5v4
2020.02.28                                                                                                   MIXED1IO2            6-143

             MIXED1IO1 Fields

             Bit                     Name                                  Description                             Access        Reset
             1:0     sel                          Select peripheral signals connected nand_ce. 0 : Pin is           RW            0x0
                                                  connected to GPIO/LoanIO number 15. 1 : Pin is
                                                  connected to Peripheral signal USB1.D0. 2 : Pin is
                                                  connected to Peripheral signal RGMII1.TXD0. 3 : Pin
                                                  is connected to Peripheral signal NAND.ce.


             MIXED1IO2
                This register is used to control the peripherals connected to nand_cle Only reset by a cold reset (ignores
                warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
                dynamically changing the Pin Mux selections.


                       Module Instance                        Base Address                            Register Address
             sysmgr                                    0xFFD08000                        0xFFD08508


                   Offset: 0x508
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19     18         17          16

                                                                  Reserved

             15        14       13      12   11   10      9       8        7     6        5    4        3     2          1           0

                                                       Reserved                                                                sel
                                                                                                                              RW 0x0



             MIXED1IO2 Fields

             Bit                     Name                                  Description                             Access        Reset
             1:0     sel                          Select peripheral signals connected nand_cle. 0 : Pin             RW            0x0
                                                  is connected to GPIO/LoanIO number 16. 1 : Pin is
                                                  connected to Peripheral signal USB1.D1. 2 : Pin is
                                                  connected to Peripheral signal RGMII1.TXD1. 3 : Pin
                                                  is connected to Peripheral signal NAND.cle.




 System Manager                                                                                                      Altera Corporation

         Send Feedback
<!-- p.6-144 (pdf 362) -->
                                                                                                                                    cv_5v4
    6-144         MIXED1IO3                                                                                                      2020.02.28

            MIXED1IO3
               This register is used to control the peripherals connected to nand_re Only reset by a cold reset (ignores
               warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
               dynamically changing the Pin Mux selections.


                      Module Instance                        Base Address                            Register Address
            sysmgr                                    0xFFD08000                        0xFFD0850C


                  Offset: 0x50C
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                 Bit Fields

            31        30       29      28   27   26     25       24      23     22      21    20      19     18         17          16

                                                                 Reserved

            15        14       13      12   11   10      9       8        7     6        5    4        3     2          1           0

                                                      Reserved                                                                sel
                                                                                                                             RW 0x0



            MIXED1IO3 Fields

            Bit                     Name                                  Description                             Access        Reset
            1:0      sel                         Select peripheral signals connected nand_re. 0 : Pin is           RW            0x0
                                                 connected to GPIO/LoanIO number 17. 1 : Pin is
                                                 connected to Peripheral signal USB1.D2. 2 : Pin is
                                                 connected to Peripheral signal RGMII1.TXD2. 3 : Pin
                                                 is connected to Peripheral signal NAND.re.


            MIXED1IO4
               This register is used to control the peripherals connected to nand_rb Only reset by a cold reset (ignores
               warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
               dynamically changing the Pin Mux selections.


                      Module Instance                        Base Address                            Register Address
            sysmgr                                    0xFFD08000                        0xFFD08510


                  Offset: 0x510
                  Access: RW



Altera Corporation                                                                                                   System Manager

                                                                                                                     Send Feedback
<!-- p.6-145 (pdf 363) -->
cv_5v4
2020.02.28                                                                                                   MIXED1IO5            6-145

                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19     18         17          16

                                                                  Reserved

             15        14       13      12   11   10      9       8        7     6        5    4        3     2          1           0

                                                       Reserved                                                                sel
                                                                                                                              RW 0x0



             MIXED1IO4 Fields

             Bit                     Name                                  Description                             Access        Reset
             1:0     sel                          Select peripheral signals connected nand_rb. 0 : Pin is           RW            0x0
                                                  connected to GPIO/LoanIO number 18. 1 : Pin is
                                                  connected to Peripheral signal USB1.D3. 2 : Pin is
                                                  connected to Peripheral signal RGMII1.TXD3. 3 : Pin
                                                  is connected to Peripheral signal NAND.rb.


             MIXED1IO5
                This register is used to control the peripherals connected to nand_dq0 Only reset by a cold reset (ignores
                warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
                dynamically changing the Pin Mux selections.


                       Module Instance                        Base Address                            Register Address
             sysmgr                                    0xFFD08000                        0xFFD08514


                   Offset: 0x514
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19     18         17          16

                                                                  Reserved

             15        14       13      12   11   10      9       8        7     6        5    4        3     2          1           0

                                                       Reserved                                                                sel
                                                                                                                              RW 0x0




 System Manager                                                                                                      Altera Corporation

         Send Feedback
<!-- p.6-146 (pdf 364) -->
                                                                                                                                    cv_5v4
    6-146         MIXED1IO6                                                                                                      2020.02.28

            MIXED1IO5 Fields

            Bit                     Name                                  Description                             Access        Reset
            1:0      sel                         Select peripheral signals connected nand_dq0. 0 : Pin             RW            0x0
                                                 is connected to GPIO/LoanIO number 19. 1 : Pin is
                                                 connected to Peripheral signal not applicable. 2 : Pin
                                                 is connected to Peripheral signal RGMII1.RXD0. 3 :
                                                 Pin is connected to Peripheral signal NAND.dq0.


            MIXED1IO6
               This register is used to control the peripherals connected to nand_dq1 Only reset by a cold reset (ignores
               warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
               dynamically changing the Pin Mux selections.


                      Module Instance                        Base Address                            Register Address
            sysmgr                                    0xFFD08000                        0xFFD08518


                  Offset: 0x518
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                 Bit Fields

            31        30       29      28   27   26     25       24      23     22      21    20      19     18         17          16

                                                                 Reserved

            15        14       13      12   11   10     9        8        7     6        5    4        3     2          1           0

                                                      Reserved                                                                sel
                                                                                                                             RW 0x0



            MIXED1IO6 Fields

            Bit                     Name                                  Description                             Access        Reset
            1:0      sel                         Select peripheral signals connected nand_dq1. 0 : Pin             RW            0x0
                                                 is connected to GPIO/LoanIO number 20. 1 : Pin is
                                                 connected to Peripheral signal I2C3.SDA. 2 : Pin is
                                                 connected to Peripheral signal RGMII1.MDIO. 3 : Pin
                                                 is connected to Peripheral signal NAND.dq1.




Altera Corporation                                                                                                   System Manager

                                                                                                                     Send Feedback
<!-- p.6-147 (pdf 365) -->
cv_5v4
2020.02.28                                                                                                   MIXED1IO7            6-147

             MIXED1IO7
                This register is used to control the peripherals connected to nand_dq2 Only reset by a cold reset (ignores
                warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
                dynamically changing the Pin Mux selections.


                       Module Instance                        Base Address                            Register Address
             sysmgr                                    0xFFD08000                        0xFFD0851C


                   Offset: 0x51C
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19     18         17          16

                                                                  Reserved

             15        14       13      12   11   10     9        8        7     6        5    4        3     2          1           0

                                                       Reserved                                                                sel
                                                                                                                              RW 0x0



             MIXED1IO7 Fields

             Bit                     Name                                  Description                             Access        Reset
             1:0     sel                          Select peripheral signals connected nand_dq2. 0 : Pin             RW            0x0
                                                  is connected to GPIO/LoanIO number 21. 1 : Pin is
                                                  connected to Peripheral signal I2C3.SCL. 2 : Pin is
                                                  connected to Peripheral signal RGMII1.MDC. 3 : Pin
                                                  is connected to Peripheral signal NAND.dq2.


             MIXED1IO8
                This register is used to control the peripherals connected to nand_dq3 Only reset by a cold reset (ignores
                warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
                dynamically changing the Pin Mux selections.


                       Module Instance                        Base Address                            Register Address
             sysmgr                                    0xFFD08000                        0xFFD08520


                   Offset: 0x520
                   Access: RW


 System Manager                                                                                                      Altera Corporation

         Send Feedback
<!-- p.6-148 (pdf 366) -->
                                                                                                                                    cv_5v4
    6-148         MIXED1IO9                                                                                                      2020.02.28

                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                 Bit Fields

            31        30       29      28   27   26     25       24      23     22      21    20      19     18         17          16

                                                                 Reserved

            15        14       13      12   11   10     9        8        7     6        5    4        3     2          1           0

                                                      Reserved                                                                sel
                                                                                                                             RW 0x0



            MIXED1IO8 Fields

            Bit                     Name                                  Description                             Access        Reset
            1:0      sel                         Select peripheral signals connected nand_dq3. 0 : Pin             RW            0x0
                                                 is connected to GPIO/LoanIO number 22. 1 : Pin is
                                                 connected to Peripheral signal USB1.D4. 2 : Pin is
                                                 connected to Peripheral signal RGMII1.RX_CTL. 3 :
                                                 Pin is connected to Peripheral signal NAND.dq3.


            MIXED1IO9
               This register is used to control the peripherals connected to nand_dq4 Only reset by a cold reset (ignores
               warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
               dynamically changing the Pin Mux selections.


                      Module Instance                        Base Address                            Register Address
            sysmgr                                    0xFFD08000                        0xFFD08524


                  Offset: 0x524
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                 Bit Fields

            31        30       29      28   27   26     25       24      23     22      21    20      19     18         17          16

                                                                 Reserved

            15        14       13      12   11   10     9        8        7     6        5    4        3     2          1           0

                                                      Reserved                                                                sel
                                                                                                                             RW 0x0




Altera Corporation                                                                                                   System Manager

                                                                                                                     Send Feedback
<!-- p.6-149 (pdf 367) -->
cv_5v4
2020.02.28                                                                                                  MIXED1IO10            6-149

             MIXED1IO9 Fields

             Bit                     Name                                  Description                             Access        Reset
             1:0     sel                          Select peripheral signals connected nand_dq4. 0 : Pin             RW            0x0
                                                  is connected to GPIO/LoanIO number 23. 1 : Pin is
                                                  connected to Peripheral signal USB1.D5. 2 : Pin is
                                                  connected to Peripheral signal RGMII1.TX_CTL. 3 :
                                                  Pin is connected to Peripheral signal NAND.dq4.


             MIXED1IO10
                This register is used to control the peripherals connected to nand_dq5 Only reset by a cold reset (ignores
                warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
                dynamically changing the Pin Mux selections.


                       Module Instance                        Base Address                            Register Address
             sysmgr                                    0xFFD08000                        0xFFD08528


                   Offset: 0x528
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19     18         17          16

                                                                  Reserved

             15        14       13      12   11   10     9        8        7     6        5    4        3     2          1           0

                                                       Reserved                                                                sel
                                                                                                                              RW 0x0



             MIXED1IO10 Fields

             Bit                     Name                                  Description                             Access        Reset
             1:0     sel                          Select peripheral signals connected nand_dq5. 0 : Pin             RW            0x0
                                                  is connected to GPIO/LoanIO number 24. 1 : Pin is
                                                  connected to Peripheral signal USB1.D6. 2 : Pin is
                                                  connected to Peripheral signal RGMII1.RX_CLK. 3 :
                                                  Pin is connected to Peripheral signal NAND.dq5.




 System Manager                                                                                                      Altera Corporation

         Send Feedback
<!-- p.6-150 (pdf 368) -->
                                                                                                                                    cv_5v4
    6-150         MIXED1IO11                                                                                                     2020.02.28

            MIXED1IO11
               This register is used to control the peripherals connected to nand_dq6 Only reset by a cold reset (ignores
               warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
               dynamically changing the Pin Mux selections.


                      Module Instance                        Base Address                            Register Address
            sysmgr                                    0xFFD08000                        0xFFD0852C


                  Offset: 0x52C
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                 Bit Fields

            31        30       29      28   27   26     25       24      23     22      21    20      19     18         17          16

                                                                 Reserved

            15        14       13      12   11   10     9        8        7     6        5    4        3     2          1           0

                                                      Reserved                                                                sel
                                                                                                                             RW 0x0



            MIXED1IO11 Fields

            Bit                     Name                                  Description                             Access        Reset
            1:0      sel                         Select peripheral signals connected nand_dq6. 0 : Pin             RW            0x0
                                                 is connected to GPIO/LoanIO number 25. 1 : Pin is
                                                 connected to Peripheral signal USB1.D7. 2 : Pin is
                                                 connected to Peripheral signal RGMII1.RXD1. 3 : Pin
                                                 is connected to Peripheral signal NAND.dq6.


            MIXED1IO12
               This register is used to control the peripherals connected to nand_dq7 Only reset by a cold reset (ignores
               warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
               dynamically changing the Pin Mux selections.


                      Module Instance                        Base Address                            Register Address
            sysmgr                                    0xFFD08000                        0xFFD08530


                  Offset: 0x530
                  Access: RW



Altera Corporation                                                                                                   System Manager

                                                                                                                     Send Feedback
<!-- p.6-151 (pdf 369) -->
cv_5v4
2020.02.28                                                                                                  MIXED1IO13            6-151

                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19     18         17          16

                                                                  Reserved

             15        14       13      12   11   10     9        8        7     6        5    4        3     2          1           0

                                                       Reserved                                                                sel
                                                                                                                              RW 0x0



             MIXED1IO12 Fields

             Bit                     Name                                  Description                             Access        Reset
             1:0     sel                          Select peripheral signals connected nand_dq7. 0 : Pin             RW            0x0
                                                  is connected to GPIO/LoanIO number 26. 1 : Pin is
                                                  connected to Peripheral signal not applicable. 2 : Pin
                                                  is connected to Peripheral signal RGMII1.RXD2. 3 :
                                                  Pin is connected to Peripheral signal NAND.dq7.


             MIXED1IO13
                This register is used to control the peripherals connected to nand_wp Only reset by a cold reset (ignores
                warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
                dynamically changing the Pin Mux selections.


                       Module Instance                        Base Address                            Register Address
             sysmgr                                    0xFFD08000                        0xFFD08534


                   Offset: 0x534
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19     18         17          16

                                                                  Reserved

             15        14       13      12   11   10     9        8        7     6        5    4        3     2          1           0

                                                       Reserved                                                                sel
                                                                                                                              RW 0x0




 System Manager                                                                                                      Altera Corporation

         Send Feedback
<!-- p.6-152 (pdf 370) -->
                                                                                                                                    cv_5v4
    6-152         MIXED1IO14                                                                                                     2020.02.28

            MIXED1IO13 Fields

            Bit                     Name                                  Description                             Access        Reset
            1:0      sel                         Select peripheral signals connected nand_wp. 0 : Pin              RW            0x0
                                                 is connected to GPIO/LoanIO number 27. 1 : Pin is
                                                 connected to Peripheral signal QSPI.SS2. 2 : Pin is
                                                 connected to Peripheral signal RGMII1.RXD3. 3 : Pin
                                                 is connected to Peripheral signal NAND.wp.


            MIXED1IO14
               This register is used to control the peripherals connected to nand_we Only reset by a cold reset (ignores
               warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
               dynamically changing the Pin Mux selections.


                      Module Instance                        Base Address                            Register Address
            sysmgr                                    0xFFD08000                        0xFFD08538


                  Offset: 0x538
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                 Bit Fields

            31        30       29      28   27   26     25       24      23     22      21    20      19     18         17          16

                                                                 Reserved

            15        14       13      12   11   10      9       8        7     6        5    4        3     2          1           0

                                                      Reserved                                                                sel
                                                                                                                             RW 0x0



            MIXED1IO14 Fields

            Bit                     Name                                  Description                             Access        Reset
            1:0      sel                         Select peripheral signals connected nand_we. 0 : Pin              RW            0x0
                                                 is connected to GPIO/LoanIO number 28. 1 : Pin is
                                                 connected to Peripheral signal not applicable. 2 : Pin
                                                 is connected to Peripheral signal QSPI.SS1. 3 : Pin is
                                                 connected to Peripheral signal NAND.we.




Altera Corporation                                                                                                   System Manager

                                                                                                                     Send Feedback
<!-- p.6-153 (pdf 371) -->
cv_5v4
2020.02.28                                                                                                  MIXED1IO15            6-153

             MIXED1IO15
                This register is used to control the peripherals connected to qspi_io0 Only reset by a cold reset (ignores
                warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
                dynamically changing the Pin Mux selections.


                       Module Instance                        Base Address                            Register Address
             sysmgr                                    0xFFD08000                        0xFFD0853C


                   Offset: 0x53C
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19     18         17          16

                                                                  Reserved

             15        14       13      12   11   10      9       8        7     6        5    4        3     2          1           0

                                                       Reserved                                                                sel
                                                                                                                              RW 0x0



             MIXED1IO15 Fields

             Bit                     Name                                  Description                             Access        Reset
             1:0     sel                          Select peripheral signals connected qspi_io0. 0 : Pin is          RW            0x0
                                                  connected to GPIO/LoanIO number 29. 1 : Pin is
                                                  connected to Peripheral signal USB1.CLK. 2 : Pin is
                                                  connected to Peripheral signal not applicable. 3 : Pin
                                                  is connected to Peripheral signal QSPI.IO0.


             MIXED1IO16
                This register is used to control the peripherals connected to qspi_io1 Only reset by a cold reset (ignores
                warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
                dynamically changing the Pin Mux selections.


                       Module Instance                        Base Address                            Register Address
             sysmgr                                    0xFFD08000                        0xFFD08540


                   Offset: 0x540
                   Access: RW


 System Manager                                                                                                      Altera Corporation

         Send Feedback
<!-- p.6-154 (pdf 372) -->
                                                                                                                                    cv_5v4
    6-154         MIXED1IO17                                                                                                     2020.02.28

                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                 Bit Fields

            31        30       29      28   27   26     25       24      23     22      21    20      19     18         17          16

                                                                 Reserved

            15        14       13      12   11   10      9       8        7     6        5    4        3     2          1           0

                                                      Reserved                                                                sel
                                                                                                                             RW 0x0



            MIXED1IO16 Fields

            Bit                     Name                                  Description                             Access        Reset
            1:0      sel                         Select peripheral signals connected qspi_io1. 0 : Pin is          RW            0x0
                                                 connected to GPIO/LoanIO number 30. 1 : Pin is
                                                 connected to Peripheral signal USB1.STP. 2 : Pin is
                                                 connected to Peripheral signal not applicable. 3 : Pin
                                                 is connected to Peripheral signal QSPI.IO1.


            MIXED1IO17
               This register is used to control the peripherals connected to qspi_io2 Only reset by a cold reset (ignores
               warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
               dynamically changing the Pin Mux selections.


                      Module Instance                        Base Address                            Register Address
            sysmgr                                    0xFFD08000                        0xFFD08544


                  Offset: 0x544
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                 Bit Fields

            31        30       29      28   27   26     25       24      23     22      21    20      19     18         17          16

                                                                 Reserved

            15        14       13      12   11   10      9       8        7     6        5    4        3     2          1           0

                                                      Reserved                                                                sel
                                                                                                                             RW 0x0




Altera Corporation                                                                                                   System Manager

                                                                                                                     Send Feedback
<!-- p.6-155 (pdf 373) -->
cv_5v4
2020.02.28                                                                                                  MIXED1IO18            6-155

             MIXED1IO17 Fields

             Bit                     Name                                  Description                             Access        Reset
             1:0     sel                          Select peripheral signals connected qspi_io2. 0 : Pin is          RW            0x0
                                                  connected to GPIO/LoanIO number 31. 1 : Pin is
                                                  connected to Peripheral signal USB1.DIR. 2 : Pin is
                                                  connected to Peripheral signal not applicable. 3 : Pin
                                                  is connected to Peripheral signal QSPI.IO2.


             MIXED1IO18
                This register is used to control the peripherals connected to qspi_io3 Only reset by a cold reset (ignores
                warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
                dynamically changing the Pin Mux selections.


                       Module Instance                        Base Address                            Register Address
             sysmgr                                    0xFFD08000                        0xFFD08548


                   Offset: 0x548
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19     18         17          16

                                                                  Reserved

             15        14       13      12   11   10      9       8        7     6        5    4        3     2          1           0

                                                       Reserved                                                                sel
                                                                                                                              RW 0x0



             MIXED1IO18 Fields

             Bit                     Name                                  Description                             Access        Reset
             1:0     sel                          Select peripheral signals connected qspi_io3. 0 : Pin is          RW            0x0
                                                  connected to GPIO/LoanIO number 32. 1 : Pin is
                                                  connected to Peripheral signal USB1.NXT. 2 : Pin is
                                                  connected to Peripheral signal not applicable. 3 : Pin
                                                  is connected to Peripheral signal QSPI.IO3.




 System Manager                                                                                                      Altera Corporation

         Send Feedback
<!-- p.6-156 (pdf 374) -->
                                                                                                                                    cv_5v4
    6-156         MIXED1IO19                                                                                                     2020.02.28

            MIXED1IO19
               This register is used to control the peripherals connected to qspi_ss0 Only reset by a cold reset (ignores
               warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
               dynamically changing the Pin Mux selections.


                      Module Instance                        Base Address                            Register Address
            sysmgr                                    0xFFD08000                        0xFFD0854C


                  Offset: 0x54C
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                 Bit Fields

            31        30       29      28   27   26     25       24      23     22      21    20      19     18         17          16

                                                                 Reserved

            15        14       13      12   11   10      9       8        7     6        5    4        3     2          1           0

                                                      Reserved                                                                sel
                                                                                                                             RW 0x0



            MIXED1IO19 Fields

            Bit                     Name                                  Description                             Access        Reset
            1:0      sel                         Select peripheral signals connected qspi_ss0. 0 : Pin is          RW            0x0
                                                 connected to GPIO/LoanIO number 33. 1 : Pin is
                                                 connected to Peripheral signal not applicable. 2 : Pin
                                                 is connected to Peripheral signal not applicable. 3 :
                                                 Pin is connected to Peripheral signal QSPI.SS0.


            MIXED1IO20
               This register is used to control the peripherals connected to qpsi_clk Only reset by a cold reset (ignores
               warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
               dynamically changing the Pin Mux selections.


                      Module Instance                        Base Address                            Register Address
            sysmgr                                    0xFFD08000                        0xFFD08550


                  Offset: 0x550
                  Access: RW



Altera Corporation                                                                                                   System Manager

                                                                                                                     Send Feedback
<!-- p.6-157 (pdf 375) -->
cv_5v4
2020.02.28                                                                                                  MIXED1IO21            6-157

                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19     18         17          16

                                                                  Reserved

             15        14       13      12   11   10      9       8        7     6        5    4        3     2          1           0

                                                       Reserved                                                                sel
                                                                                                                              RW 0x0



             MIXED1IO20 Fields

             Bit                     Name                                  Description                             Access        Reset
             1:0     sel                          Select peripheral signals connected qpsi_clk. 0 : Pin is          RW            0x0
                                                  connected to GPIO/LoanIO number 34. 1 : Pin is
                                                  connected to Peripheral signal not applicable. 2 : Pin
                                                  is connected to Peripheral signal not applicable. 3 :
                                                  Pin is connected to Peripheral signal QSPI.CLK.


             MIXED1IO21
                This register is used to control the peripherals connected to qspi_ss1 Only reset by a cold reset (ignores
                warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
                dynamically changing the Pin Mux selections.


                       Module Instance                        Base Address                            Register Address
             sysmgr                                    0xFFD08000                        0xFFD08554


                   Offset: 0x554
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19     18         17          16

                                                                  Reserved

             15        14       13      12   11   10      9       8        7     6        5    4        3     2          1           0

                                                       Reserved                                                                sel
                                                                                                                              RW 0x0




 System Manager                                                                                                      Altera Corporation

         Send Feedback
<!-- p.6-158 (pdf 376) -->
                                                                                                                                  cv_5v4
    6-158         GPLINMUX48                                                                                                   2020.02.28

            MIXED1IO21 Fields

            Bit                     Name                                   Description                             Access     Reset
            1:0      sel                         Select peripheral signals connected qspi_ss1. 0 : Pin is           RW         0x0
                                                 connected to GPIO/LoanIO number 35. 1 : Pin is
                                                 connected to Peripheral signal not applicable. 2 : Pin
                                                 is connected to Peripheral signal not applicable. 3 :
                                                 Pin is connected to Peripheral signal QSPI.SS1.


            GPLINMUX48
               Some GPIO/LoanIO inputs can be driven by multiple pins. This register selects the input signal for GPIO/
               LoanIO 48. Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified
               after IO configuration.There is no support for dynamically changing the Pin Mux selections.


                      Module Instance                          Base Address                           Register Address
            sysmgr                                    0xFFD08000                         0xFFD08578


                  Offset: 0x578
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                  Bit Fields

            31        30       29      28   27   26     25        24      23     22      21    20      19     18         17     16

                                                                  Reserved

            15        14       13      12   11   10      9        8        7     6        5    4        3     2          1      0

                                                             Reserved                                                          sel
                                                                                                                              RW 0x0



            GPLINMUX48 Fields

            Bit                     Name                                   Description                             Access     Reset
            0        sel                         Select source for GPIO/LoanIO 48. 0 : Source for                   RW         0x0
                                                 GPIO/LoanIO 48 is GENERALIO0. 1 : Source for
                                                 GPIO/LoanIO 48 is EMACIO14.




Altera Corporation                                                                                                    System Manager

                                                                                                                      Send Feedback
<!-- p.6-159 (pdf 377) -->
cv_5v4
2020.02.28                                                                                                  GPLINMUX49        6-159

             GPLINMUX49
                Some GPIO/LoanIO inputs can be driven by multiple pins. This register selects the input signal for GPIO/
                LoanIO 49. Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified
                after IO configuration.There is no support for dynamically changing the Pin Mux selections.


                       Module Instance                         Base Address                           Register Address
             sysmgr                                    0xFFD08000                        0xFFD0857C


                   Offset: 0x57C
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                  Reserved

             15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                             Reserved                                                          sel
                                                                                                                              RW 0x0



             GPLINMUX49 Fields

             Bit                     Name                                  Description                             Access     Reset
             0       sel                          Select source for GPIO/LoanIO 49. 0 : Source for                  RW         0x0
                                                  GPIO/LoanIO 49 is GENERALIO1. 1 : Source for
                                                  GPIO/LoanIO 49 is EMACIO15.


             GPLINMUX50
                Some GPIO/LoanIO inputs can be driven by multiple pins. This register selects the input signal for GPIO/
                LoanIO 50. Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified
                after IO configuration.There is no support for dynamically changing the Pin Mux selections.


                       Module Instance                         Base Address                           Register Address
             sysmgr                                    0xFFD08000                        0xFFD08580


                   Offset: 0x580
                   Access: RW




 System Manager                                                                                                      Altera Corporation

         Send Feedback
<!-- p.6-160 (pdf 378) -->
                                                                                                                                 cv_5v4
    6-160         GPLINMUX51                                                                                                  2020.02.28

                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                 Bit Fields

            31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                 Reserved

            15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                            Reserved                                                          sel
                                                                                                                             RW 0x0



            GPLINMUX50 Fields

            Bit                     Name                                  Description                             Access     Reset
            0        sel                         Select source for GPIO/LoanIO 50. 0 : Source for                  RW         0x0
                                                 GPIO/LoanIO 50 is GENERALIO2. 1 : Source for
                                                 GPIO/LoanIO 50 is EMACIO16.


            GPLINMUX51
               Some GPIO/LoanIO inputs can be driven by multiple pins. This register selects the input signal for GPIO/
               LoanIO 51. Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified
               after IO configuration.There is no support for dynamically changing the Pin Mux selections.


                      Module Instance                         Base Address                           Register Address
            sysmgr                                    0xFFD08000                        0xFFD08584


                  Offset: 0x584
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                 Bit Fields

            31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                 Reserved

            15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                            Reserved                                                          sel
                                                                                                                             RW 0x0




Altera Corporation                                                                                                   System Manager

                                                                                                                     Send Feedback
<!-- p.6-161 (pdf 379) -->
cv_5v4
2020.02.28                                                                                                  GPLINMUX52        6-161

             GPLINMUX51 Fields

             Bit                     Name                                  Description                             Access     Reset
             0       sel                          Select source for GPIO/LoanIO 51. 0 : Source for                  RW         0x0
                                                  GPIO/LoanIO 51 is GENERALIO3. 1 : Source for
                                                  GPIO/LoanIO 51 is EMACIO17.


             GPLINMUX52
                Some GPIO/LoanIO inputs can be driven by multiple pins. This register selects the input signal for GPIO/
                LoanIO 52. Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified
                after IO configuration.There is no support for dynamically changing the Pin Mux selections.


                       Module Instance                         Base Address                           Register Address
             sysmgr                                    0xFFD08000                        0xFFD08588


                   Offset: 0x588
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                  Reserved

             15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                             Reserved                                                          sel
                                                                                                                              RW 0x0



             GPLINMUX52 Fields

             Bit                     Name                                  Description                             Access     Reset
             0       sel                          Select source for GPIO/LoanIO 52. 0 : Source for                  RW         0x0
                                                  GPIO/LoanIO 52 is GENERALIO4. 1 : Source for
                                                  GPIO/LoanIO 52 is EMACIO18.


             GPLINMUX53
                Some GPIO/LoanIO inputs can be driven by multiple pins. This register selects the input signal for GPIO/
                LoanIO 53. Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified
                after IO configuration.There is no support for dynamically changing the Pin Mux selections.



 System Manager                                                                                                      Altera Corporation

         Send Feedback
<!-- p.6-162 (pdf 380) -->
                                                                                                                                 cv_5v4
    6-162         GPLINMUX54                                                                                                  2020.02.28

                      Module Instance                         Base Address                           Register Address
            sysmgr                                    0xFFD08000                        0xFFD0858C


                  Offset: 0x58C
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                 Bit Fields

            31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                 Reserved

            15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                            Reserved                                                          sel
                                                                                                                             RW 0x0



            GPLINMUX53 Fields

            Bit                     Name                                  Description                             Access     Reset
            0        sel                         Select source for GPIO/LoanIO 53. 0 : Source for                  RW         0x0
                                                 GPIO/LoanIO 53 is GENERALIO5. 1 : Source for
                                                 GPIO/LoanIO 53 is EMACIO19.


            GPLINMUX54
               Some GPIO/LoanIO inputs can be driven by multiple pins. This register selects the input signal for GPIO/
               LoanIO 54. Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified
               after IO configuration.There is no support for dynamically changing the Pin Mux selections.


                      Module Instance                         Base Address                           Register Address
            sysmgr                                    0xFFD08000                        0xFFD08590


                  Offset: 0x590
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.




Altera Corporation                                                                                                   System Manager

                                                                                                                     Send Feedback
<!-- p.6-163 (pdf 381) -->
cv_5v4
2020.02.28                                                                                                  GPLINMUX55        6-163

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                  Reserved

             15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                             Reserved                                                          sel
                                                                                                                              RW 0x0



             GPLINMUX54 Fields

             Bit                     Name                                  Description                             Access     Reset
             0       sel                          Select source for GPIO/LoanIO 54. 0 : Source for                  RW         0x0
                                                  GPIO/LoanIO 54 is GENERALIO6. 1 : Source for
                                                  GPIO/LoanIO 54 is MIXED2IO0.


             GPLINMUX55
                Some GPIO/LoanIO inputs can be driven by multiple pins. This register selects the input signal for GPIO/
                LoanIO 55. Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified
                after IO configuration.There is no support for dynamically changing the Pin Mux selections.


                       Module Instance                         Base Address                           Register Address
             sysmgr                                    0xFFD08000                        0xFFD08594


                   Offset: 0x594
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                  Reserved

             15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                             Reserved                                                          sel
                                                                                                                              RW 0x0




 System Manager                                                                                                      Altera Corporation

         Send Feedback
<!-- p.6-164 (pdf 382) -->
                                                                                                                                 cv_5v4
    6-164         GPLINMUX56                                                                                                  2020.02.28

            GPLINMUX55 Fields

            Bit                     Name                                  Description                             Access     Reset
            0        sel                         Select source for GPIO/LoanIO 55. 0 : Source for                  RW         0x0
                                                 GPIO/LoanIO 55 is GENERALIO7. 1 : Source for
                                                 GPIO/LoanIO 55 is MIXED2IO1.


            GPLINMUX56
               Some GPIO/LoanIO inputs can be driven by multiple pins. This register selects the input signal for GPIO/
               LoanIO 56. Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified
               after IO configuration.There is no support for dynamically changing the Pin Mux selections.


                      Module Instance                         Base Address                           Register Address
            sysmgr                                    0xFFD08000                        0xFFD08598


                  Offset: 0x598
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                 Bit Fields

            31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                 Reserved

            15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                            Reserved                                                          sel
                                                                                                                             RW 0x0



            GPLINMUX56 Fields

            Bit                     Name                                  Description                             Access     Reset
            0        sel                         Select source for GPIO/LoanIO 56. 0 : Source for                  RW         0x0
                                                 GPIO/LoanIO 56 is GENERALIO8. 1 : Source for
                                                 GPIO/LoanIO 56 is MIXED2IO2.


            GPLINMUX57
               Some GPIO/LoanIO inputs can be driven by multiple pins. This register selects the input signal for GPIO/
               LoanIO 57. Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified
               after IO configuration.There is no support for dynamically changing the Pin Mux selections.




Altera Corporation                                                                                                   System Manager

                                                                                                                     Send Feedback
<!-- p.6-165 (pdf 383) -->
cv_5v4
2020.02.28                                                                                                  GPLINMUX58        6-165

                       Module Instance                         Base Address                           Register Address
             sysmgr                                    0xFFD08000                        0xFFD0859C


                   Offset: 0x59C
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                  Reserved

             15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                             Reserved                                                          sel
                                                                                                                              RW 0x0



             GPLINMUX57 Fields

             Bit                     Name                                  Description                             Access     Reset
             0       sel                          Select source for GPIO/LoanIO 57. 0 : Source for                  RW         0x0
                                                  GPIO/LoanIO 57 is GENERALIO9. 1 : Source for
                                                  GPIO/LoanIO 57 is MIXED2IO3.


             GPLINMUX58
                Some GPIO/LoanIO inputs can be driven by multiple pins. This register selects the input signal for GPIO/
                LoanIO 58. Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified
                after IO configuration.There is no support for dynamically changing the Pin Mux selections.


                       Module Instance                         Base Address                           Register Address
             sysmgr                                    0xFFD08000                        0xFFD085A0


                   Offset: 0x5A0
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.




 System Manager                                                                                                      Altera Corporation

         Send Feedback
<!-- p.6-166 (pdf 384) -->
                                                                                                                                 cv_5v4
    6-166         GPLINMUX59                                                                                                  2020.02.28

                                                                 Bit Fields

            31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                 Reserved

            15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                            Reserved                                                          sel
                                                                                                                             RW 0x0



            GPLINMUX58 Fields

            Bit                     Name                                  Description                             Access     Reset
            0        sel                         Select source for GPIO/LoanIO 58. 0 : Source for                  RW         0x0
                                                 GPIO/LoanIO 58 is GENERALIO10. 1 : Source for
                                                 GPIO/LoanIO 58 is MIXED2IO4.


            GPLINMUX59
               Some GPIO/LoanIO inputs can be driven by multiple pins. This register selects the input signal for GPIO/
               LoanIO 59. Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified
               after IO configuration.There is no support for dynamically changing the Pin Mux selections.


                      Module Instance                         Base Address                           Register Address
            sysmgr                                    0xFFD08000                        0xFFD085A4


                  Offset: 0x5A4
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                 Bit Fields

            31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                 Reserved

            15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                            Reserved                                                          sel
                                                                                                                             RW 0x0




Altera Corporation                                                                                                   System Manager

                                                                                                                     Send Feedback
<!-- p.6-167 (pdf 385) -->
cv_5v4
2020.02.28                                                                                                  GPLINMUX60        6-167

             GPLINMUX59 Fields

             Bit                     Name                                  Description                             Access     Reset
             0       sel                          Select source for GPIO/LoanIO 59. 0 : Source for                  RW         0x0
                                                  GPIO/LoanIO 59 is GENERALIO11. 1 : Source for
                                                  GPIO/LoanIO 59 is MIXED2IO5.


             GPLINMUX60
                Some GPIO/LoanIO inputs can be driven by multiple pins. This register selects the input signal for GPIO/
                LoanIO 60. Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified
                after IO configuration.There is no support for dynamically changing the Pin Mux selections.


                       Module Instance                         Base Address                           Register Address
             sysmgr                                    0xFFD08000                        0xFFD085A8


                   Offset: 0x5A8
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                  Reserved

             15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                             Reserved                                                          sel
                                                                                                                              RW 0x0



             GPLINMUX60 Fields

             Bit                     Name                                  Description                             Access     Reset
             0       sel                          Select source for GPIO/LoanIO 60. 0 : Source for                  RW         0x0
                                                  GPIO/LoanIO 60 is GENERALIO12. 1 : Source for
                                                  GPIO/LoanIO 60 is MIXED2IO6.


             GPLINMUX61
                Some GPIO/LoanIO inputs can be driven by multiple pins. This register selects the input signal for GPIO/
                LoanIO 61. Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified
                after IO configuration.There is no support for dynamically changing the Pin Mux selections.



 System Manager                                                                                                      Altera Corporation

         Send Feedback
<!-- p.6-168 (pdf 386) -->
                                                                                                                                 cv_5v4
    6-168         GPLINMUX62                                                                                                  2020.02.28

                      Module Instance                         Base Address                           Register Address
            sysmgr                                    0xFFD08000                        0xFFD085AC


                  Offset: 0x5AC
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                 Bit Fields

            31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                 Reserved

            15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                            Reserved                                                          sel
                                                                                                                             RW 0x0



            GPLINMUX61 Fields

            Bit                     Name                                  Description                             Access     Reset
            0        sel                         Select source for GPIO/LoanIO 61. 0 : Source for                  RW         0x0
                                                 GPIO/LoanIO 61 is GENERALIO13. 1 : Source for
                                                 GPIO/LoanIO 61 is MIXED2IO7.


            GPLINMUX62
               Some GPIO/LoanIO inputs can be driven by multiple pins. This register selects the input signal for GPIO/
               LoanIO 62. Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified
               after IO configuration.There is no support for dynamically changing the Pin Mux selections.


                      Module Instance                         Base Address                           Register Address
            sysmgr                                    0xFFD08000                        0xFFD085B0


                  Offset: 0x5B0
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.




Altera Corporation                                                                                                   System Manager

                                                                                                                     Send Feedback
<!-- p.6-169 (pdf 387) -->
cv_5v4
2020.02.28                                                                                                  GPLINMUX63        6-169

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                  Reserved

             15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                             Reserved                                                          sel
                                                                                                                              RW 0x0



             GPLINMUX62 Fields

             Bit                     Name                                  Description                             Access     Reset
             0       sel                          Select source for GPIO/LoanIO 62. 0 : Source for                  RW         0x0
                                                  GPIO/LoanIO 62 is GENERALIO14. 1 : Source for
                                                  GPIO/LoanIO 62 is GENERALIO23.


             GPLINMUX63
                Some GPIO/LoanIO inputs can be driven by multiple pins. This register selects the input signal for GPIO/
                LoanIO 63. Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified
                after IO configuration.There is no support for dynamically changing the Pin Mux selections.


                       Module Instance                         Base Address                           Register Address
             sysmgr                                    0xFFD08000                        0xFFD085B4


                   Offset: 0x5B4
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                  Reserved

             15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                             Reserved                                                          sel
                                                                                                                              RW 0x0




 System Manager                                                                                                      Altera Corporation

         Send Feedback
<!-- p.6-170 (pdf 388) -->
                                                                                                                                 cv_5v4
    6-170         GPLINMUX64                                                                                                  2020.02.28

            GPLINMUX63 Fields

            Bit                     Name                                  Description                             Access     Reset
            0        sel                         Select source for GPIO/LoanIO 63. 0 : Source for                  RW         0x0
                                                 GPIO/LoanIO 63 is GENERALIO15. 1 : Source for
                                                 GPIO/LoanIO 63 is GENERALIO24.


            GPLINMUX64
               Some GPIO/LoanIO inputs can be driven by multiple pins. This register selects the input signal for GPIO/
               LoanIO 64. Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified
               after IO configuration.There is no support for dynamically changing the Pin Mux selections.


                      Module Instance                         Base Address                           Register Address
            sysmgr                                    0xFFD08000                        0xFFD085B8


                  Offset: 0x5B8
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                 Bit Fields

            31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                 Reserved

            15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                            Reserved                                                          sel
                                                                                                                             RW 0x0



            GPLINMUX64 Fields

            Bit                     Name                                  Description                             Access     Reset
            0        sel                         Select source for GPIO/LoanIO 64. 0 : Source for                  RW         0x0
                                                 GPIO/LoanIO 64 is GENERALIO16. 1 : Source for
                                                 GPIO/LoanIO 64 is GENERALIO25.


            GPLINMUX65
               Some GPIO/LoanIO inputs can be driven by multiple pins. This register selects the input signal for GPIO/
               LoanIO 65. Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified
               after IO configuration.There is no support for dynamically changing the Pin Mux selections.




Altera Corporation                                                                                                   System Manager

                                                                                                                     Send Feedback
<!-- p.6-171 (pdf 389) -->
cv_5v4
2020.02.28                                                                                                  GPLINMUX66        6-171

                       Module Instance                         Base Address                           Register Address
             sysmgr                                    0xFFD08000                        0xFFD085BC


                   Offset: 0x5BC
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                  Reserved

             15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                             Reserved                                                          sel
                                                                                                                              RW 0x0



             GPLINMUX65 Fields

             Bit                     Name                                  Description                             Access     Reset
             0       sel                          Select source for GPIO/LoanIO 65. 0 : Source for                  RW         0x0
                                                  GPIO/LoanIO 65 is GENERALIO17. 1 : Source for
                                                  GPIO/LoanIO 65 is GENERALIO26.


             GPLINMUX66
                Some GPIO/LoanIO inputs can be driven by multiple pins. This register selects the input signal for GPIO/
                LoanIO 66. Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified
                after IO configuration.There is no support for dynamically changing the Pin Mux selections.


                       Module Instance                         Base Address                           Register Address
             sysmgr                                    0xFFD08000                        0xFFD085C0


                   Offset: 0x5C0
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.




 System Manager                                                                                                      Altera Corporation

         Send Feedback
<!-- p.6-172 (pdf 390) -->
                                                                                                                                 cv_5v4
    6-172         GPLINMUX67                                                                                                  2020.02.28

                                                                 Bit Fields

            31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                 Reserved

            15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                            Reserved                                                          sel
                                                                                                                             RW 0x0



            GPLINMUX66 Fields

            Bit                     Name                                  Description                             Access     Reset
            0        sel                         Select source for GPIO/LoanIO 66. 0 : Source for                  RW         0x0
                                                 GPIO/LoanIO 66 is GENERALIO18. 1 : Source for
                                                 GPIO/LoanIO 66 is GENERALIO27.


            GPLINMUX67
               Some GPIO/LoanIO inputs can be driven by multiple pins. This register selects the input signal for GPIO/
               LoanIO 67. Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified
               after IO configuration.There is no support for dynamically changing the Pin Mux selections.


                      Module Instance                         Base Address                           Register Address
            sysmgr                                    0xFFD08000                        0xFFD085C4


                  Offset: 0x5C4
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                 Bit Fields

            31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                 Reserved

            15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                            Reserved                                                          sel
                                                                                                                             RW 0x0




Altera Corporation                                                                                                   System Manager

                                                                                                                     Send Feedback
<!-- p.6-173 (pdf 391) -->
cv_5v4
2020.02.28                                                                                                  GPLINMUX68        6-173

             GPLINMUX67 Fields

             Bit                     Name                                  Description                             Access     Reset
             0       sel                          Select source for GPIO/LoanIO 67. 0 : Source for                  RW         0x0
                                                  GPIO/LoanIO 67 is GENERALIO19. 1 : Source for
                                                  GPIO/LoanIO 67 is GENERALIO28.


             GPLINMUX68
                Some GPIO/LoanIO inputs can be driven by multiple pins. This register selects the input signal for GPIO/
                LoanIO 68. Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified
                after IO configuration.There is no support for dynamically changing the Pin Mux selections.


                       Module Instance                         Base Address                           Register Address
             sysmgr                                    0xFFD08000                        0xFFD085C8


                   Offset: 0x5C8
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                  Reserved

             15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                             Reserved                                                          sel
                                                                                                                              RW 0x0



             GPLINMUX68 Fields

             Bit                     Name                                  Description                             Access     Reset
             0       sel                          Select source for GPIO/LoanIO 68. 0 : Source for                  RW         0x0
                                                  GPIO/LoanIO 68 is GENERALIO20. 1 : Source for
                                                  GPIO/LoanIO 68 is GENERALIO29.


             GPLINMUX69
                Some GPIO/LoanIO inputs can be driven by multiple pins. This register selects the input signal for GPIO/
                LoanIO 69. Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified
                after IO configuration.There is no support for dynamically changing the Pin Mux selections.



 System Manager                                                                                                      Altera Corporation

         Send Feedback
<!-- p.6-174 (pdf 392) -->
                                                                                                                                 cv_5v4
    6-174         GPLINMUX70                                                                                                  2020.02.28

                      Module Instance                         Base Address                           Register Address
            sysmgr                                    0xFFD08000                        0xFFD085CC


                  Offset: 0x5CC
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                 Bit Fields

            31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                 Reserved

            15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                            Reserved                                                          sel
                                                                                                                             RW 0x0



            GPLINMUX69 Fields

            Bit                     Name                                  Description                             Access     Reset
            0        sel                         Select source for GPIO/LoanIO 69. 0 : Source for                  RW         0x0
                                                 GPIO/LoanIO 69 is GENERALIO21. 1 : Source for
                                                 GPIO/LoanIO 69 is GENERALIO30.


            GPLINMUX70
               Some GPIO/LoanIO inputs can be driven by multiple pins. This register selects the input signal for GPIO/
               LoanIO 70. Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified
               after IO configuration.There is no support for dynamically changing the Pin Mux selections.


                      Module Instance                         Base Address                           Register Address
            sysmgr                                    0xFFD08000                        0xFFD085D0


                  Offset: 0x5D0
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.




Altera Corporation                                                                                                   System Manager

                                                                                                                     Send Feedback
<!-- p.6-175 (pdf 393) -->
cv_5v4
2020.02.28                                                                                                    GPLMUX0         6-175

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                  Reserved

             15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                             Reserved                                                          sel
                                                                                                                              RW 0x0



             GPLINMUX70 Fields

             Bit                     Name                                  Description                             Access     Reset
             0       sel                          Select source for GPIO/LoanIO 70. 0 : Source for                  RW         0x0
                                                  GPIO/LoanIO 70 is GENERALIO22. 1 : Source for
                                                  GPIO/LoanIO 70 is GENERALIO31.


             GPLMUX0
                Selection between GPIO and LoanIO output and output enable for GPIO0 and LoanIO0. These signals
                drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
                Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
                configuration.There is no support for dynamically changing the Pin Mux selections.


                       Module Instance                         Base Address                           Register Address
             sysmgr                                    0xFFD08000                        0xFFD085D4


                   Offset: 0x5D4
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                  Reserved

             15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                             Reserved                                                          sel
                                                                                                                              RW 0x0




 System Manager                                                                                                      Altera Corporation

         Send Feedback
<!-- p.6-176 (pdf 394) -->
                                                                                                                                 cv_5v4
    6-176         GPLMUX1                                                                                                     2020.02.28

            GPLMUX0 Fields

            Bit                     Name                                  Description                             Access     Reset
            0        sel                         Select source for GPIO/LoanIO 0. 0 : LoanIO 0                     RW         0x0
                                                 controls GPIO/LOANIO[0] output and output enable
                                                 signals. 1 : GPIO 0 controls GPIO/LOANI[0] output
                                                 and output enable signals.


            GPLMUX1
               Selection between GPIO and LoanIO output and output enable for GPIO1 and LoanIO1. These signals
               drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
               Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
               configuration.There is no support for dynamically changing the Pin Mux selections.


                      Module Instance                         Base Address                           Register Address
            sysmgr                                    0xFFD08000                        0xFFD085D8


                  Offset: 0x5D8
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                 Bit Fields

            31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                 Reserved

            15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                            Reserved                                                          sel
                                                                                                                             RW 0x0



            GPLMUX1 Fields

            Bit                     Name                                  Description                             Access     Reset
            0        sel                         Select source for GPIO/LoanIO 1. 0 : LoanIO 1                     RW         0x0
                                                 controls GPIO/LOANIO[1] output and output enable
                                                 signals. 1 : GPIO 1 controls GPIO/LOANI[1] output
                                                 and output enable signals.




Altera Corporation                                                                                                   System Manager

                                                                                                                     Send Feedback
<!-- p.6-177 (pdf 395) -->
cv_5v4
2020.02.28                                                                                                    GPLMUX2         6-177

             GPLMUX2
                Selection between GPIO and LoanIO output and output enable for GPIO2 and LoanIO2. These signals
                drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
                Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
                configuration.There is no support for dynamically changing the Pin Mux selections.


                       Module Instance                         Base Address                           Register Address
             sysmgr                                    0xFFD08000                        0xFFD085DC


                   Offset: 0x5DC
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                  Reserved

             15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                             Reserved                                                          sel
                                                                                                                              RW 0x0



             GPLMUX2 Fields

             Bit                     Name                                  Description                             Access     Reset
             0       sel                          Select source for GPIO/LoanIO 2. 0 : LoanIO 2                     RW         0x0
                                                  controls GPIO/LOANIO[2] output and output enable
                                                  signals. 1 : GPIO 2 controls GPIO/LOANI[2] output
                                                  and output enable signals.


             GPLMUX3
                Selection between GPIO and LoanIO output and output enable for GPIO3 and LoanIO3. These signals
                drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
                Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
                configuration.There is no support for dynamically changing the Pin Mux selections.


                       Module Instance                         Base Address                           Register Address
             sysmgr                                    0xFFD08000                        0xFFD085E0


                   Offset: 0x5E0


 System Manager                                                                                                      Altera Corporation

         Send Feedback
<!-- p.6-178 (pdf 396) -->
                                                                                                                                 cv_5v4
    6-178         GPLMUX4                                                                                                     2020.02.28

                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                 Bit Fields

            31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                 Reserved

            15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                            Reserved                                                          sel
                                                                                                                             RW 0x0



            GPLMUX3 Fields

            Bit                     Name                                  Description                             Access     Reset
            0        sel                         Select source for GPIO/LoanIO 3. 0 : LoanIO 3                     RW         0x0
                                                 controls GPIO/LOANIO[3] output and output enable
                                                 signals. 1 : GPIO 3 controls GPIO/LOANI[3] output
                                                 and output enable signals.


            GPLMUX4
               Selection between GPIO and LoanIO output and output enable for GPIO4 and LoanIO4. These signals
               drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
               Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
               configuration.There is no support for dynamically changing the Pin Mux selections.


                      Module Instance                         Base Address                           Register Address
            sysmgr                                    0xFFD08000                        0xFFD085E4


                  Offset: 0x5E4
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.




Altera Corporation                                                                                                   System Manager

                                                                                                                     Send Feedback
<!-- p.6-179 (pdf 397) -->
cv_5v4
2020.02.28                                                                                                    GPLMUX5         6-179

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                  Reserved

             15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                             Reserved                                                          sel
                                                                                                                              RW 0x0



             GPLMUX4 Fields

             Bit                     Name                                  Description                             Access     Reset
             0       sel                          Select source for GPIO/LoanIO 4. 0 : LoanIO 4                     RW         0x0
                                                  controls GPIO/LOANIO[4] output and output enable
                                                  signals. 1 : GPIO 4 controls GPIO/LOANI[4] output
                                                  and output enable signals.


             GPLMUX5
                Selection between GPIO and LoanIO output and output enable for GPIO5 and LoanIO5. These signals
                drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
                Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
                configuration.There is no support for dynamically changing the Pin Mux selections.


                       Module Instance                         Base Address                           Register Address
             sysmgr                                    0xFFD08000                        0xFFD085E8


                   Offset: 0x5E8
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                  Reserved

             15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                             Reserved                                                          sel
                                                                                                                              RW 0x0




 System Manager                                                                                                      Altera Corporation

         Send Feedback
<!-- p.6-180 (pdf 398) -->
                                                                                                                                 cv_5v4
    6-180         GPLMUX6                                                                                                     2020.02.28

            GPLMUX5 Fields

            Bit                     Name                                  Description                             Access     Reset
            0        sel                         Select source for GPIO/LoanIO 5. 0 : LoanIO 5                     RW         0x0
                                                 controls GPIO/LOANIO[5] output and output enable
                                                 signals. 1 : GPIO 5 controls GPIO/LOANI[5] output
                                                 and output enable signals.


            GPLMUX6
               Selection between GPIO and LoanIO output and output enable for GPIO6 and LoanIO6. These signals
               drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
               Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
               configuration.There is no support for dynamically changing the Pin Mux selections.


                      Module Instance                         Base Address                           Register Address
            sysmgr                                    0xFFD08000                        0xFFD085EC


                  Offset: 0x5EC
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                 Bit Fields

            31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                 Reserved

            15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                            Reserved                                                          sel
                                                                                                                             RW 0x0



            GPLMUX6 Fields

            Bit                     Name                                  Description                             Access     Reset
            0        sel                         Select source for GPIO/LoanIO 6. 0 : LoanIO 6                     RW         0x0
                                                 controls GPIO/LOANIO[6] output and output enable
                                                 signals. 1 : GPIO 6 controls GPIO/LOANI[6] output
                                                 and output enable signals.




Altera Corporation                                                                                                   System Manager

                                                                                                                     Send Feedback
<!-- p.6-181 (pdf 399) -->
cv_5v4
2020.02.28                                                                                                    GPLMUX7         6-181

             GPLMUX7
                Selection between GPIO and LoanIO output and output enable for GPIO7 and LoanIO7. These signals
                drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
                Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
                configuration.There is no support for dynamically changing the Pin Mux selections.


                       Module Instance                         Base Address                           Register Address
             sysmgr                                    0xFFD08000                        0xFFD085F0


                   Offset: 0x5F0
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                  Reserved

             15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                             Reserved                                                          sel
                                                                                                                              RW 0x0



             GPLMUX7 Fields

             Bit                     Name                                  Description                             Access     Reset
             0       sel                          Select source for GPIO/LoanIO 7. 0 : LoanIO 7                     RW         0x0
                                                  controls GPIO/LOANIO[7] output and output enable
                                                  signals. 1 : GPIO 7 controls GPIO/LOANI[7] output
                                                  and output enable signals.


             GPLMUX8
                Selection between GPIO and LoanIO output and output enable for GPIO8 and LoanIO8. These signals
                drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
                Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
                configuration.There is no support for dynamically changing the Pin Mux selections.


                       Module Instance                         Base Address                           Register Address
             sysmgr                                    0xFFD08000                        0xFFD085F4


                   Offset: 0x5F4


 System Manager                                                                                                      Altera Corporation

         Send Feedback
<!-- p.6-182 (pdf 400) -->
                                                                                                                                 cv_5v4
    6-182         GPLMUX9                                                                                                     2020.02.28

                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                 Bit Fields

            31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                 Reserved

            15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                            Reserved                                                          sel
                                                                                                                             RW 0x0



            GPLMUX8 Fields

            Bit                     Name                                  Description                             Access     Reset
            0        sel                         Select source for GPIO/LoanIO 8. 0 : LoanIO 8                     RW         0x0
                                                 controls GPIO/LOANIO[8] output and output enable
                                                 signals. 1 : GPIO 8 controls GPIO/LOANI[8] output
                                                 and output enable signals.


            GPLMUX9
               Selection between GPIO and LoanIO output and output enable for GPIO9 and LoanIO9. These signals
               drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
               Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
               configuration.There is no support for dynamically changing the Pin Mux selections.


                      Module Instance                         Base Address                           Register Address
            sysmgr                                    0xFFD08000                        0xFFD085F8


                  Offset: 0x5F8
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.




Altera Corporation                                                                                                   System Manager

                                                                                                                     Send Feedback
<!-- p.6-183 (pdf 401) -->
cv_5v4
2020.02.28                                                                                                   GPLMUX10         6-183

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                  Reserved

             15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                             Reserved                                                          sel
                                                                                                                              RW 0x0



             GPLMUX9 Fields

             Bit                     Name                                  Description                             Access     Reset
             0       sel                          Select source for GPIO/LoanIO 9. 0 : LoanIO 9                     RW         0x0
                                                  controls GPIO/LOANIO[9] output and output enable
                                                  signals. 1 : GPIO 9 controls GPIO/LOANI[9] output
                                                  and output enable signals.


             GPLMUX10
                Selection between GPIO and LoanIO output and output enable for GPIO10 and LoanIO10. These signals
                drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
                Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
                configuration.There is no support for dynamically changing the Pin Mux selections.


                       Module Instance                         Base Address                           Register Address
             sysmgr                                    0xFFD08000                        0xFFD085FC


                   Offset: 0x5FC
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                  Reserved

             15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                             Reserved                                                          sel
                                                                                                                              RW 0x0




 System Manager                                                                                                      Altera Corporation

         Send Feedback
<!-- p.6-184 (pdf 402) -->
                                                                                                                                 cv_5v4
    6-184         GPLMUX11                                                                                                    2020.02.28

            GPLMUX10 Fields

            Bit                     Name                                  Description                             Access     Reset
            0        sel                         Select source for GPIO/LoanIO 10. 0 : LoanIO 10                   RW         0x0
                                                 controls GPIO/LOANIO[10] output and output
                                                 enable signals. 1 : GPIO 10 controls GPIO/
                                                 LOANI[10] output and output enable signals.


            GPLMUX11
               Selection between GPIO and LoanIO output and output enable for GPIO11 and LoanIO11. These signals
               drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
               Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
               configuration.There is no support for dynamically changing the Pin Mux selections.


                      Module Instance                         Base Address                           Register Address
            sysmgr                                    0xFFD08000                        0xFFD08600


                  Offset: 0x600
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                 Bit Fields

            31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                 Reserved

            15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                            Reserved                                                          sel
                                                                                                                             RW 0x0



            GPLMUX11 Fields

            Bit                     Name                                  Description                             Access     Reset
            0        sel                         Select source for GPIO/LoanIO 11. 0 : LoanIO 11                   RW         0x0
                                                 controls GPIO/LOANIO[11] output and output
                                                 enable signals. 1 : GPIO 11 controls GPIO/
                                                 LOANI[11] output and output enable signals.




Altera Corporation                                                                                                   System Manager

                                                                                                                     Send Feedback
<!-- p.6-185 (pdf 403) -->
cv_5v4
2020.02.28                                                                                                   GPLMUX12         6-185

             GPLMUX12
                Selection between GPIO and LoanIO output and output enable for GPIO12 and LoanIO12. These signals
                drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
                Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
                configuration.There is no support for dynamically changing the Pin Mux selections.


                       Module Instance                         Base Address                           Register Address
             sysmgr                                    0xFFD08000                        0xFFD08604


                   Offset: 0x604
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                  Reserved

             15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                             Reserved                                                          sel
                                                                                                                              RW 0x0



             GPLMUX12 Fields

             Bit                     Name                                  Description                             Access     Reset
             0       sel                          Select source for GPIO/LoanIO 12. 0 : LoanIO 12                   RW         0x0
                                                  controls GPIO/LOANIO[12] output and output
                                                  enable signals. 1 : GPIO 12 controls GPIO/
                                                  LOANI[12] output and output enable signals.


             GPLMUX13
                Selection between GPIO and LoanIO output and output enable for GPIO13 and LoanIO13. These signals
                drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
                Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
                configuration.There is no support for dynamically changing the Pin Mux selections.


                       Module Instance                         Base Address                           Register Address
             sysmgr                                    0xFFD08000                        0xFFD08608


                   Offset: 0x608


 System Manager                                                                                                      Altera Corporation

         Send Feedback
<!-- p.6-186 (pdf 404) -->
                                                                                                                                 cv_5v4
    6-186         GPLMUX14                                                                                                    2020.02.28

                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                 Bit Fields

            31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                 Reserved

            15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                            Reserved                                                          sel
                                                                                                                             RW 0x0



            GPLMUX13 Fields

            Bit                     Name                                  Description                             Access     Reset
            0        sel                         Select source for GPIO/LoanIO 13. 0 : LoanIO 13                   RW         0x0
                                                 controls GPIO/LOANIO[13] output and output
                                                 enable signals. 1 : GPIO 13 controls GPIO/
                                                 LOANI[13] output and output enable signals.


            GPLMUX14
               Selection between GPIO and LoanIO output and output enable for GPIO14 and LoanIO14. These signals
               drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
               Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
               configuration.There is no support for dynamically changing the Pin Mux selections.


                      Module Instance                         Base Address                           Register Address
            sysmgr                                    0xFFD08000                        0xFFD0860C


                  Offset: 0x60C
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.




Altera Corporation                                                                                                   System Manager

                                                                                                                     Send Feedback
<!-- p.6-187 (pdf 405) -->
cv_5v4
2020.02.28                                                                                                   GPLMUX15         6-187

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                  Reserved

             15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                             Reserved                                                          sel
                                                                                                                              RW 0x0



             GPLMUX14 Fields

             Bit                     Name                                  Description                             Access     Reset
             0       sel                          Select source for GPIO/LoanIO 14. 0 : LoanIO 14                   RW         0x0
                                                  controls GPIO/LOANIO[14] output and output
                                                  enable signals. 1 : GPIO 14 controls GPIO/
                                                  LOANI[14] output and output enable signals.


             GPLMUX15
                Selection between GPIO and LoanIO output and output enable for GPIO15 and LoanIO15. These signals
                drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
                Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
                configuration.There is no support for dynamically changing the Pin Mux selections.


                       Module Instance                         Base Address                           Register Address
             sysmgr                                    0xFFD08000                        0xFFD08610


                   Offset: 0x610
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                  Reserved

             15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                             Reserved                                                          sel
                                                                                                                              RW 0x0




 System Manager                                                                                                      Altera Corporation

         Send Feedback
<!-- p.6-188 (pdf 406) -->
                                                                                                                                 cv_5v4
    6-188         GPLMUX16                                                                                                    2020.02.28

            GPLMUX15 Fields

            Bit                     Name                                  Description                             Access     Reset
            0        sel                         Select source for GPIO/LoanIO 15. 0 : LoanIO 15                   RW         0x0
                                                 controls GPIO/LOANIO[15] output and output
                                                 enable signals. 1 : GPIO 15 controls GPIO/
                                                 LOANI[15] output and output enable signals.


            GPLMUX16
               Selection between GPIO and LoanIO output and output enable for GPIO16 and LoanIO16. These signals
               drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
               Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
               configuration.There is no support for dynamically changing the Pin Mux selections.


                      Module Instance                         Base Address                           Register Address
            sysmgr                                    0xFFD08000                        0xFFD08614


                  Offset: 0x614
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                 Bit Fields

            31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                 Reserved

            15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                            Reserved                                                          sel
                                                                                                                             RW 0x0



            GPLMUX16 Fields

            Bit                     Name                                  Description                             Access     Reset
            0        sel                         Select source for GPIO/LoanIO 16. 0 : LoanIO 16                   RW         0x0
                                                 controls GPIO/LOANIO[16] output and output
                                                 enable signals. 1 : GPIO 16 controls GPIO/
                                                 LOANI[16] output and output enable signals.




Altera Corporation                                                                                                   System Manager

                                                                                                                     Send Feedback
<!-- p.6-189 (pdf 407) -->
cv_5v4
2020.02.28                                                                                                   GPLMUX17         6-189

             GPLMUX17
                Selection between GPIO and LoanIO output and output enable for GPIO17 and LoanIO17. These signals
                drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
                Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
                configuration.There is no support for dynamically changing the Pin Mux selections.


                       Module Instance                         Base Address                           Register Address
             sysmgr                                    0xFFD08000                        0xFFD08618


                   Offset: 0x618
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                  Reserved

             15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                             Reserved                                                          sel
                                                                                                                              RW 0x0



             GPLMUX17 Fields

             Bit                     Name                                  Description                             Access     Reset
             0       sel                          Select source for GPIO/LoanIO 17. 0 : LoanIO 17                   RW         0x0
                                                  controls GPIO/LOANIO[17] output and output
                                                  enable signals. 1 : GPIO 17 controls GPIO/
                                                  LOANI[17] output and output enable signals.


             GPLMUX18
                Selection between GPIO and LoanIO output and output enable for GPIO18 and LoanIO18. These signals
                drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
                Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
                configuration.There is no support for dynamically changing the Pin Mux selections.


                       Module Instance                         Base Address                           Register Address
             sysmgr                                    0xFFD08000                        0xFFD0861C


                   Offset: 0x61C


 System Manager                                                                                                      Altera Corporation

         Send Feedback
<!-- p.6-190 (pdf 408) -->
                                                                                                                                 cv_5v4
    6-190         GPLMUX19                                                                                                    2020.02.28

                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                 Bit Fields

            31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                 Reserved

            15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                            Reserved                                                          sel
                                                                                                                             RW 0x0



            GPLMUX18 Fields

            Bit                     Name                                  Description                             Access     Reset
            0        sel                         Select source for GPIO/LoanIO 18. 0 : LoanIO 18                   RW         0x0
                                                 controls GPIO/LOANIO[18] output and output
                                                 enable signals. 1 : GPIO 18 controls GPIO/
                                                 LOANI[18] output and output enable signals.


            GPLMUX19
               Selection between GPIO and LoanIO output and output enable for GPIO19 and LoanIO19. These signals
               drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
               Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
               configuration.There is no support for dynamically changing the Pin Mux selections.


                      Module Instance                         Base Address                           Register Address
            sysmgr                                    0xFFD08000                        0xFFD08620


                  Offset: 0x620
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.




Altera Corporation                                                                                                   System Manager

                                                                                                                     Send Feedback
<!-- p.6-191 (pdf 409) -->
cv_5v4
2020.02.28                                                                                                   GPLMUX20         6-191

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                  Reserved

             15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                             Reserved                                                          sel
                                                                                                                              RW 0x0



             GPLMUX19 Fields

             Bit                     Name                                  Description                             Access     Reset
             0       sel                          Select source for GPIO/LoanIO 19. 0 : LoanIO 19                   RW         0x0
                                                  controls GPIO/LOANIO[19] output and output
                                                  enable signals. 1 : GPIO 19 controls GPIO/
                                                  LOANI[19] output and output enable signals.


             GPLMUX20
                Selection between GPIO and LoanIO output and output enable for GPIO20 and LoanIO20. These signals
                drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
                Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
                configuration.There is no support for dynamically changing the Pin Mux selections.


                       Module Instance                         Base Address                           Register Address
             sysmgr                                    0xFFD08000                        0xFFD08624


                   Offset: 0x624
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                  Reserved

             15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                             Reserved                                                          sel
                                                                                                                              RW 0x0




 System Manager                                                                                                      Altera Corporation

         Send Feedback
<!-- p.6-192 (pdf 410) -->
                                                                                                                                 cv_5v4
    6-192         GPLMUX21                                                                                                    2020.02.28

            GPLMUX20 Fields

            Bit                     Name                                  Description                             Access     Reset
            0        sel                         Select source for GPIO/LoanIO 20. 0 : LoanIO 20                   RW         0x0
                                                 controls GPIO/LOANIO[20] output and output
                                                 enable signals. 1 : GPIO 20 controls GPIO/
                                                 LOANI[20] output and output enable signals.


            GPLMUX21
               Selection between GPIO and LoanIO output and output enable for GPIO21 and LoanIO21. These signals
               drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
               Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
               configuration.There is no support for dynamically changing the Pin Mux selections.


                      Module Instance                         Base Address                           Register Address
            sysmgr                                    0xFFD08000                        0xFFD08628


                  Offset: 0x628
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                 Bit Fields

            31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                 Reserved

            15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                            Reserved                                                          sel
                                                                                                                             RW 0x0



            GPLMUX21 Fields

            Bit                     Name                                  Description                             Access     Reset
            0        sel                         Select source for GPIO/LoanIO 21. 0 : LoanIO 21                   RW         0x0
                                                 controls GPIO/LOANIO[21] output and output
                                                 enable signals. 1 : GPIO 21 controls GPIO/
                                                 LOANI[21] output and output enable signals.




Altera Corporation                                                                                                   System Manager

                                                                                                                     Send Feedback
<!-- p.6-193 (pdf 411) -->
cv_5v4
2020.02.28                                                                                                   GPLMUX22         6-193

             GPLMUX22
                Selection between GPIO and LoanIO output and output enable for GPIO22 and LoanIO22. These signals
                drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
                Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
                configuration.There is no support for dynamically changing the Pin Mux selections.


                       Module Instance                         Base Address                           Register Address
             sysmgr                                    0xFFD08000                        0xFFD0862C


                   Offset: 0x62C
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                  Reserved

             15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                             Reserved                                                          sel
                                                                                                                              RW 0x0



             GPLMUX22 Fields

             Bit                     Name                                  Description                             Access     Reset
             0       sel                          Select source for GPIO/LoanIO 22. 0 : LoanIO 22                   RW         0x0
                                                  controls GPIO/LOANIO[22] output and output
                                                  enable signals. 1 : GPIO 22 controls GPIO/
                                                  LOANI[22] output and output enable signals.


             GPLMUX23
                Selection between GPIO and LoanIO output and output enable for GPIO23 and LoanIO23. These signals
                drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
                Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
                configuration.There is no support for dynamically changing the Pin Mux selections.


                       Module Instance                         Base Address                           Register Address
             sysmgr                                    0xFFD08000                        0xFFD08630


                   Offset: 0x630


 System Manager                                                                                                      Altera Corporation

         Send Feedback
<!-- p.6-194 (pdf 412) -->
                                                                                                                                 cv_5v4
    6-194         GPLMUX24                                                                                                    2020.02.28

                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                 Bit Fields

            31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                 Reserved

            15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                            Reserved                                                          sel
                                                                                                                             RW 0x0



            GPLMUX23 Fields

            Bit                     Name                                  Description                             Access     Reset
            0        sel                         Select source for GPIO/LoanIO 23. 0 : LoanIO 23                   RW         0x0
                                                 controls GPIO/LOANIO[23] output and output
                                                 enable signals. 1 : GPIO 23 controls GPIO/
                                                 LOANI[23] output and output enable signals.


            GPLMUX24
               Selection between GPIO and LoanIO output and output enable for GPIO24 and LoanIO24. These signals
               drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
               Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
               configuration.There is no support for dynamically changing the Pin Mux selections.


                      Module Instance                         Base Address                           Register Address
            sysmgr                                    0xFFD08000                        0xFFD08634


                  Offset: 0x634
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.




Altera Corporation                                                                                                   System Manager

                                                                                                                     Send Feedback
<!-- p.6-195 (pdf 413) -->
cv_5v4
2020.02.28                                                                                                   GPLMUX25         6-195

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                  Reserved

             15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                             Reserved                                                          sel
                                                                                                                              RW 0x0



             GPLMUX24 Fields

             Bit                     Name                                  Description                             Access     Reset
             0       sel                          Select source for GPIO/LoanIO 24. 0 : LoanIO 24                   RW         0x0
                                                  controls GPIO/LOANIO[24] output and output
                                                  enable signals. 1 : GPIO 24 controls GPIO/
                                                  LOANI[24] output and output enable signals.


             GPLMUX25
                Selection between GPIO and LoanIO output and output enable for GPIO25 and LoanIO25. These signals
                drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
                Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
                configuration.There is no support for dynamically changing the Pin Mux selections.


                       Module Instance                         Base Address                           Register Address
             sysmgr                                    0xFFD08000                        0xFFD08638


                   Offset: 0x638
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                  Reserved

             15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                             Reserved                                                          sel
                                                                                                                              RW 0x0




 System Manager                                                                                                      Altera Corporation

         Send Feedback
<!-- p.6-196 (pdf 414) -->
                                                                                                                                 cv_5v4
    6-196         GPLMUX26                                                                                                    2020.02.28

            GPLMUX25 Fields

            Bit                     Name                                  Description                             Access     Reset
            0        sel                         Select source for GPIO/LoanIO 25. 0 : LoanIO 25                   RW         0x0
                                                 controls GPIO/LOANIO[25] output and output
                                                 enable signals. 1 : GPIO 25 controls GPIO/
                                                 LOANI[25] output and output enable signals.


            GPLMUX26
               Selection between GPIO and LoanIO output and output enable for GPIO26 and LoanIO26. These signals
               drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
               Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
               configuration.There is no support for dynamically changing the Pin Mux selections.


                      Module Instance                         Base Address                           Register Address
            sysmgr                                    0xFFD08000                        0xFFD0863C


                  Offset: 0x63C
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                 Bit Fields

            31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                 Reserved

            15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                            Reserved                                                          sel
                                                                                                                             RW 0x0



            GPLMUX26 Fields

            Bit                     Name                                  Description                             Access     Reset
            0        sel                         Select source for GPIO/LoanIO 26. 0 : LoanIO 26                   RW         0x0
                                                 controls GPIO/LOANIO[26] output and output
                                                 enable signals. 1 : GPIO 26 controls GPIO/
                                                 LOANI[26] output and output enable signals.




Altera Corporation                                                                                                   System Manager

                                                                                                                     Send Feedback
<!-- p.6-197 (pdf 415) -->
cv_5v4
2020.02.28                                                                                                   GPLMUX27         6-197

             GPLMUX27
                Selection between GPIO and LoanIO output and output enable for GPIO27 and LoanIO27. These signals
                drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
                Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
                configuration.There is no support for dynamically changing the Pin Mux selections.


                       Module Instance                         Base Address                           Register Address
             sysmgr                                    0xFFD08000                        0xFFD08640


                   Offset: 0x640
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                  Reserved

             15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                             Reserved                                                          sel
                                                                                                                              RW 0x0



             GPLMUX27 Fields

             Bit                     Name                                  Description                             Access     Reset
             0       sel                          Select source for GPIO/LoanIO 27. 0 : LoanIO 27                   RW         0x0
                                                  controls GPIO/LOANIO[27] output and output
                                                  enable signals. 1 : GPIO 27 controls GPIO/
                                                  LOANI[27] output and output enable signals.


             GPLMUX28
                Selection between GPIO and LoanIO output and output enable for GPIO28 and LoanIO28. These signals
                drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
                Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
                configuration.There is no support for dynamically changing the Pin Mux selections.


                       Module Instance                         Base Address                           Register Address
             sysmgr                                    0xFFD08000                        0xFFD08644


                   Offset: 0x644


 System Manager                                                                                                      Altera Corporation

         Send Feedback
<!-- p.6-198 (pdf 416) -->
                                                                                                                                 cv_5v4
    6-198         GPLMUX29                                                                                                    2020.02.28

                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                 Bit Fields

            31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                 Reserved

            15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                            Reserved                                                          sel
                                                                                                                             RW 0x0



            GPLMUX28 Fields

            Bit                     Name                                  Description                             Access     Reset
            0        sel                         Select source for GPIO/LoanIO 28. 0 : LoanIO 28                   RW         0x0
                                                 controls GPIO/LOANIO[28] output and output
                                                 enable signals. 1 : GPIO 28 controls GPIO/
                                                 LOANI[28] output and output enable signals.


            GPLMUX29
               Selection between GPIO and LoanIO output and output enable for GPIO29 and LoanIO29. These signals
               drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
               Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
               configuration.There is no support for dynamically changing the Pin Mux selections.


                      Module Instance                         Base Address                           Register Address
            sysmgr                                    0xFFD08000                        0xFFD08648


                  Offset: 0x648
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.




Altera Corporation                                                                                                   System Manager

                                                                                                                     Send Feedback
<!-- p.6-199 (pdf 417) -->
cv_5v4
2020.02.28                                                                                                   GPLMUX30         6-199

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                  Reserved

             15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                             Reserved                                                          sel
                                                                                                                              RW 0x0



             GPLMUX29 Fields

             Bit                     Name                                  Description                             Access     Reset
             0       sel                          Select source for GPIO/LoanIO 29. 0 : LoanIO 29                   RW         0x0
                                                  controls GPIO/LOANIO[29] output and output
                                                  enable signals. 1 : GPIO 29 controls GPIO/
                                                  LOANI[29] output and output enable signals.


             GPLMUX30
                Selection between GPIO and LoanIO output and output enable for GPIO30 and LoanIO30. These signals
                drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
                Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
                configuration.There is no support for dynamically changing the Pin Mux selections.


                       Module Instance                         Base Address                           Register Address
             sysmgr                                    0xFFD08000                        0xFFD0864C


                   Offset: 0x64C
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                  Reserved

             15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                             Reserved                                                          sel
                                                                                                                              RW 0x0




 System Manager                                                                                                      Altera Corporation

         Send Feedback
<!-- p.6-200 (pdf 418) -->
                                                                                                                                 cv_5v4
    6-200         GPLMUX31                                                                                                    2020.02.28

            GPLMUX30 Fields

            Bit                     Name                                  Description                             Access     Reset
            0        sel                         Select source for GPIO/LoanIO 30. 0 : LoanIO 30                   RW         0x0
                                                 controls GPIO/LOANIO[30] output and output
                                                 enable signals. 1 : GPIO 30 controls GPIO/
                                                 LOANI[30] output and output enable signals.


            GPLMUX31
               Selection between GPIO and LoanIO output and output enable for GPIO31 and LoanIO31. These signals
               drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
               Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
               configuration.There is no support for dynamically changing the Pin Mux selections.


                      Module Instance                         Base Address                           Register Address
            sysmgr                                    0xFFD08000                        0xFFD08650


                  Offset: 0x650
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                 Bit Fields

            31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                 Reserved

            15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                            Reserved                                                          sel
                                                                                                                             RW 0x0



            GPLMUX31 Fields

            Bit                     Name                                  Description                             Access     Reset
            0        sel                         Select source for GPIO/LoanIO 31. 0 : LoanIO 31                   RW         0x0
                                                 controls GPIO/LOANIO[31] output and output
                                                 enable signals. 1 : GPIO 31 controls GPIO/
                                                 LOANI[31] output and output enable signals.




Altera Corporation                                                                                                   System Manager

                                                                                                                     Send Feedback
<!-- p.6-201 (pdf 419) -->
cv_5v4
2020.02.28                                                                                                   GPLMUX32         6-201

             GPLMUX32
                Selection between GPIO and LoanIO output and output enable for GPIO32 and LoanIO32. These signals
                drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
                Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
                configuration.There is no support for dynamically changing the Pin Mux selections.


                       Module Instance                         Base Address                           Register Address
             sysmgr                                    0xFFD08000                        0xFFD08654


                   Offset: 0x654
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                  Reserved

             15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                             Reserved                                                          sel
                                                                                                                              RW 0x0



             GPLMUX32 Fields

             Bit                     Name                                  Description                             Access     Reset
             0       sel                          Select source for GPIO/LoanIO 32. 0 : LoanIO 32                   RW         0x0
                                                  controls GPIO/LOANIO[32] output and output
                                                  enable signals. 1 : GPIO 32 controls GPIO/
                                                  LOANI[32] output and output enable signals.


             GPLMUX33
                Selection between GPIO and LoanIO output and output enable for GPIO33 and LoanIO33. These signals
                drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
                Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
                configuration.There is no support for dynamically changing the Pin Mux selections.


                       Module Instance                         Base Address                           Register Address
             sysmgr                                    0xFFD08000                        0xFFD08658


                   Offset: 0x658


 System Manager                                                                                                      Altera Corporation

         Send Feedback
<!-- p.6-202 (pdf 420) -->
                                                                                                                                 cv_5v4
    6-202         GPLMUX34                                                                                                    2020.02.28

                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                 Bit Fields

            31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                 Reserved

            15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                            Reserved                                                          sel
                                                                                                                             RW 0x0



            GPLMUX33 Fields

            Bit                     Name                                  Description                             Access     Reset
            0        sel                         Select source for GPIO/LoanIO 33. 0 : LoanIO 33                   RW         0x0
                                                 controls GPIO/LOANIO[33] output and output
                                                 enable signals. 1 : GPIO 33 controls GPIO/
                                                 LOANI[33] output and output enable signals.


            GPLMUX34
               Selection between GPIO and LoanIO output and output enable for GPIO34 and LoanIO34. These signals
               drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
               Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
               configuration.There is no support for dynamically changing the Pin Mux selections.


                      Module Instance                         Base Address                           Register Address
            sysmgr                                    0xFFD08000                        0xFFD0865C


                  Offset: 0x65C
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.




Altera Corporation                                                                                                   System Manager

                                                                                                                     Send Feedback
<!-- p.6-203 (pdf 421) -->
cv_5v4
2020.02.28                                                                                                   GPLMUX35         6-203

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                  Reserved

             15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                             Reserved                                                          sel
                                                                                                                              RW 0x0



             GPLMUX34 Fields

             Bit                     Name                                  Description                             Access     Reset
             0       sel                          Select source for GPIO/LoanIO 34. 0 : LoanIO 34                   RW         0x0
                                                  controls GPIO/LOANIO[34] output and output
                                                  enable signals. 1 : GPIO 34 controls GPIO/
                                                  LOANI[34] output and output enable signals.


             GPLMUX35
                Selection between GPIO and LoanIO output and output enable for GPIO35 and LoanIO35. These signals
                drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
                Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
                configuration.There is no support for dynamically changing the Pin Mux selections.


                       Module Instance                         Base Address                           Register Address
             sysmgr                                    0xFFD08000                        0xFFD08660


                   Offset: 0x660
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                  Reserved

             15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                             Reserved                                                          sel
                                                                                                                              RW 0x0




 System Manager                                                                                                      Altera Corporation

         Send Feedback
<!-- p.6-204 (pdf 422) -->
                                                                                                                                 cv_5v4
    6-204         GPLMUX36                                                                                                    2020.02.28

            GPLMUX35 Fields

            Bit                     Name                                  Description                             Access     Reset
            0        sel                         Select source for GPIO/LoanIO 35. 0 : LoanIO 35                   RW         0x0
                                                 controls GPIO/LOANIO[35] output and output
                                                 enable signals. 1 : GPIO 35 controls GPIO/
                                                 LOANI[35] output and output enable signals.


            GPLMUX36
               Selection between GPIO and LoanIO output and output enable for GPIO36 and LoanIO36. These signals
               drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
               Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
               configuration.There is no support for dynamically changing the Pin Mux selections.


                      Module Instance                         Base Address                           Register Address
            sysmgr                                    0xFFD08000                        0xFFD08664


                  Offset: 0x664
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                 Bit Fields

            31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                 Reserved

            15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                            Reserved                                                          sel
                                                                                                                             RW 0x0



            GPLMUX36 Fields

            Bit                     Name                                  Description                             Access     Reset
            0        sel                         Select source for GPIO/LoanIO 36. 0 : LoanIO 36                   RW         0x0
                                                 controls GPIO/LOANIO[36] output and output
                                                 enable signals. 1 : GPIO 36 controls GPIO/
                                                 LOANI[36] output and output enable signals.




Altera Corporation                                                                                                   System Manager

                                                                                                                     Send Feedback
<!-- p.6-205 (pdf 423) -->
cv_5v4
2020.02.28                                                                                                   GPLMUX37         6-205

             GPLMUX37
                Selection between GPIO and LoanIO output and output enable for GPIO37 and LoanIO37. These signals
                drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
                Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
                configuration.There is no support for dynamically changing the Pin Mux selections.


                       Module Instance                         Base Address                           Register Address
             sysmgr                                    0xFFD08000                        0xFFD08668


                   Offset: 0x668
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                  Reserved

             15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                             Reserved                                                          sel
                                                                                                                              RW 0x0



             GPLMUX37 Fields

             Bit                     Name                                  Description                             Access     Reset
             0       sel                          Select source for GPIO/LoanIO 37. 0 : LoanIO 37                   RW         0x0
                                                  controls GPIO/LOANIO[37] output and output
                                                  enable signals. 1 : GPIO 37 controls GPIO/
                                                  LOANI[37] output and output enable signals.


             GPLMUX38
                Selection between GPIO and LoanIO output and output enable for GPIO38 and LoanIO38. These signals
                drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
                Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
                configuration.There is no support for dynamically changing the Pin Mux selections.


                       Module Instance                         Base Address                           Register Address
             sysmgr                                    0xFFD08000                        0xFFD0866C


                   Offset: 0x66C


 System Manager                                                                                                      Altera Corporation

         Send Feedback
<!-- p.6-206 (pdf 424) -->
                                                                                                                                 cv_5v4
    6-206         GPLMUX39                                                                                                    2020.02.28

                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                 Bit Fields

            31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                 Reserved

            15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                            Reserved                                                          sel
                                                                                                                             RW 0x0



            GPLMUX38 Fields

            Bit                     Name                                  Description                             Access     Reset
            0        sel                         Select source for GPIO/LoanIO 38. 0 : LoanIO 38                   RW         0x0
                                                 controls GPIO/LOANIO[38] output and output
                                                 enable signals. 1 : GPIO 38 controls GPIO/
                                                 LOANI[38] output and output enable signals.


            GPLMUX39
               Selection between GPIO and LoanIO output and output enable for GPIO39 and LoanIO39. These signals
               drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
               Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
               configuration.There is no support for dynamically changing the Pin Mux selections.


                      Module Instance                         Base Address                           Register Address
            sysmgr                                    0xFFD08000                        0xFFD08670


                  Offset: 0x670
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.




Altera Corporation                                                                                                   System Manager

                                                                                                                     Send Feedback
<!-- p.6-207 (pdf 425) -->
cv_5v4
2020.02.28                                                                                                   GPLMUX40         6-207

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                  Reserved

             15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                             Reserved                                                          sel
                                                                                                                              RW 0x0



             GPLMUX39 Fields

             Bit                     Name                                  Description                             Access     Reset
             0       sel                          Select source for GPIO/LoanIO 39. 0 : LoanIO 39                   RW         0x0
                                                  controls GPIO/LOANIO[39] output and output
                                                  enable signals. 1 : GPIO 39 controls GPIO/
                                                  LOANI[39] output and output enable signals.


             GPLMUX40
                Selection between GPIO and LoanIO output and output enable for GPIO40 and LoanIO40. These signals
                drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
                Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
                configuration.There is no support for dynamically changing the Pin Mux selections.


                       Module Instance                         Base Address                           Register Address
             sysmgr                                    0xFFD08000                        0xFFD08674


                   Offset: 0x674
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                  Reserved

             15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                             Reserved                                                          sel
                                                                                                                              RW 0x0




 System Manager                                                                                                      Altera Corporation

         Send Feedback
<!-- p.6-208 (pdf 426) -->
                                                                                                                                 cv_5v4
    6-208         GPLMUX41                                                                                                    2020.02.28

            GPLMUX40 Fields

            Bit                     Name                                  Description                             Access     Reset
            0        sel                         Select source for GPIO/LoanIO 40. 0 : LoanIO 40                   RW         0x0
                                                 controls GPIO/LOANIO[40] output and output
                                                 enable signals. 1 : GPIO 40 controls GPIO/
                                                 LOANI[40] output and output enable signals.


            GPLMUX41
               Selection between GPIO and LoanIO output and output enable for GPIO41 and LoanIO41. These signals
               drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
               Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
               configuration.There is no support for dynamically changing the Pin Mux selections.


                      Module Instance                         Base Address                           Register Address
            sysmgr                                    0xFFD08000                        0xFFD08678


                  Offset: 0x678
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                 Bit Fields

            31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                 Reserved

            15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                            Reserved                                                          sel
                                                                                                                             RW 0x0



            GPLMUX41 Fields

            Bit                     Name                                  Description                             Access     Reset
            0        sel                         Select source for GPIO/LoanIO 41. 0 : LoanIO 41                   RW         0x0
                                                 controls GPIO/LOANIO[41] output and output
                                                 enable signals. 1 : GPIO 41 controls GPIO/
                                                 LOANI[41] output and output enable signals.




Altera Corporation                                                                                                   System Manager

                                                                                                                     Send Feedback
<!-- p.6-209 (pdf 427) -->
cv_5v4
2020.02.28                                                                                                   GPLMUX42         6-209

             GPLMUX42
                Selection between GPIO and LoanIO output and output enable for GPIO42 and LoanIO42. These signals
                drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
                Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
                configuration.There is no support for dynamically changing the Pin Mux selections.


                       Module Instance                         Base Address                           Register Address
             sysmgr                                    0xFFD08000                        0xFFD0867C


                   Offset: 0x67C
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                  Reserved

             15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                             Reserved                                                          sel
                                                                                                                              RW 0x0



             GPLMUX42 Fields

             Bit                     Name                                  Description                             Access     Reset
             0       sel                          Select source for GPIO/LoanIO 42. 0 : LoanIO 42                   RW         0x0
                                                  controls GPIO/LOANIO[42] output and output
                                                  enable signals. 1 : GPIO 42 controls GPIO/
                                                  LOANI[42] output and output enable signals.


             GPLMUX43
                Selection between GPIO and LoanIO output and output enable for GPIO43 and LoanIO43. These signals
                drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
                Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
                configuration.There is no support for dynamically changing the Pin Mux selections.


                       Module Instance                         Base Address                           Register Address
             sysmgr                                    0xFFD08000                        0xFFD08680


                   Offset: 0x680


 System Manager                                                                                                      Altera Corporation

         Send Feedback
<!-- p.6-210 (pdf 428) -->
                                                                                                                                 cv_5v4
    6-210         GPLMUX44                                                                                                    2020.02.28

                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                 Bit Fields

            31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                 Reserved

            15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                            Reserved                                                          sel
                                                                                                                             RW 0x0



            GPLMUX43 Fields

            Bit                     Name                                  Description                             Access     Reset
            0        sel                         Select source for GPIO/LoanIO 43. 0 : LoanIO 43                   RW         0x0
                                                 controls GPIO/LOANIO[43] output and output
                                                 enable signals. 1 : GPIO 43 controls GPIO/
                                                 LOANI[43] output and output enable signals.


            GPLMUX44
               Selection between GPIO and LoanIO output and output enable for GPIO44 and LoanIO44. These signals
               drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
               Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
               configuration.There is no support for dynamically changing the Pin Mux selections.


                      Module Instance                         Base Address                           Register Address
            sysmgr                                    0xFFD08000                        0xFFD08684


                  Offset: 0x684
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.




Altera Corporation                                                                                                   System Manager

                                                                                                                     Send Feedback
<!-- p.6-211 (pdf 429) -->
cv_5v4
2020.02.28                                                                                                   GPLMUX45         6-211

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                  Reserved

             15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                             Reserved                                                          sel
                                                                                                                              RW 0x0



             GPLMUX44 Fields

             Bit                     Name                                  Description                             Access     Reset
             0       sel                          Select source for GPIO/LoanIO 44. 0 : LoanIO 44                   RW         0x0
                                                  controls GPIO/LOANIO[44] output and output
                                                  enable signals. 1 : GPIO 44 controls GPIO/
                                                  LOANI[44] output and output enable signals.


             GPLMUX45
                Selection between GPIO and LoanIO output and output enable for GPIO45 and LoanIO45. These signals
                drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
                Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
                configuration.There is no support for dynamically changing the Pin Mux selections.


                       Module Instance                         Base Address                           Register Address
             sysmgr                                    0xFFD08000                        0xFFD08688


                   Offset: 0x688
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                  Reserved

             15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                             Reserved                                                          sel
                                                                                                                              RW 0x0




 System Manager                                                                                                      Altera Corporation

         Send Feedback
<!-- p.6-212 (pdf 430) -->
                                                                                                                                 cv_5v4
    6-212         GPLMUX46                                                                                                    2020.02.28

            GPLMUX45 Fields

            Bit                     Name                                  Description                             Access     Reset
            0        sel                         Select source for GPIO/LoanIO 45. 0 : LoanIO 45                   RW         0x0
                                                 controls GPIO/LOANIO[45] output and output
                                                 enable signals. 1 : GPIO 45 controls GPIO/
                                                 LOANI[45] output and output enable signals.


            GPLMUX46
               Selection between GPIO and LoanIO output and output enable for GPIO46 and LoanIO46. These signals
               drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
               Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
               configuration.There is no support for dynamically changing the Pin Mux selections.


                      Module Instance                         Base Address                           Register Address
            sysmgr                                    0xFFD08000                        0xFFD0868C


                  Offset: 0x68C
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                 Bit Fields

            31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                 Reserved

            15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                            Reserved                                                          sel
                                                                                                                             RW 0x0



            GPLMUX46 Fields

            Bit                     Name                                  Description                             Access     Reset
            0        sel                         Select source for GPIO/LoanIO 46. 0 : LoanIO 46                   RW         0x0
                                                 controls GPIO/LOANIO[46] output and output
                                                 enable signals. 1 : GPIO 46 controls GPIO/
                                                 LOANI[46] output and output enable signals.




Altera Corporation                                                                                                   System Manager

                                                                                                                     Send Feedback
<!-- p.6-213 (pdf 431) -->
cv_5v4
2020.02.28                                                                                                   GPLMUX47         6-213

             GPLMUX47
                Selection between GPIO and LoanIO output and output enable for GPIO47 and LoanIO47. These signals
                drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
                Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
                configuration.There is no support for dynamically changing the Pin Mux selections.


                       Module Instance                         Base Address                           Register Address
             sysmgr                                    0xFFD08000                        0xFFD08690


                   Offset: 0x690
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                  Reserved

             15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                             Reserved                                                          sel
                                                                                                                              RW 0x0



             GPLMUX47 Fields

             Bit                     Name                                  Description                             Access     Reset
             0       sel                          Select source for GPIO/LoanIO 47. 0 : LoanIO 47                   RW         0x0
                                                  controls GPIO/LOANIO[47] output and output
                                                  enable signals. 1 : GPIO 47 controls GPIO/
                                                  LOANI[47] output and output enable signals.


             GPLMUX48
                Selection between GPIO and LoanIO output and output enable for GPIO48 and LoanIO48. These signals
                drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
                Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
                configuration.There is no support for dynamically changing the Pin Mux selections.


                       Module Instance                         Base Address                           Register Address
             sysmgr                                    0xFFD08000                        0xFFD08694


                   Offset: 0x694


 System Manager                                                                                                      Altera Corporation

         Send Feedback
<!-- p.6-214 (pdf 432) -->
                                                                                                                                 cv_5v4
    6-214         GPLMUX49                                                                                                    2020.02.28

                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                 Bit Fields

            31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                 Reserved

            15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                            Reserved                                                          sel
                                                                                                                             RW 0x0



            GPLMUX48 Fields

            Bit                     Name                                  Description                             Access     Reset
            0        sel                         Select source for GPIO/LoanIO 48. 0 : LoanIO 48                   RW         0x0
                                                 controls GPIO/LOANIO[48] output and output
                                                 enable signals. 1 : GPIO 48 controls GPIO/
                                                 LOANI[48] output and output enable signals.


            GPLMUX49
               Selection between GPIO and LoanIO output and output enable for GPIO49 and LoanIO49. These signals
               drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
               Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
               configuration.There is no support for dynamically changing the Pin Mux selections.


                      Module Instance                         Base Address                           Register Address
            sysmgr                                    0xFFD08000                        0xFFD08698


                  Offset: 0x698
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.




Altera Corporation                                                                                                   System Manager

                                                                                                                     Send Feedback
<!-- p.6-215 (pdf 433) -->
cv_5v4
2020.02.28                                                                                                   GPLMUX50         6-215

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                  Reserved

             15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                             Reserved                                                          sel
                                                                                                                              RW 0x0



             GPLMUX49 Fields

             Bit                     Name                                  Description                             Access     Reset
             0       sel                          Select source for GPIO/LoanIO 49. 0 : LoanIO 49                   RW         0x0
                                                  controls GPIO/LOANIO[49] output and output
                                                  enable signals. 1 : GPIO 49 controls GPIO/
                                                  LOANI[49] output and output enable signals.


             GPLMUX50
                Selection between GPIO and LoanIO output and output enable for GPIO50 and LoanIO50. These signals
                drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
                Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
                configuration.There is no support for dynamically changing the Pin Mux selections.


                       Module Instance                         Base Address                           Register Address
             sysmgr                                    0xFFD08000                        0xFFD0869C


                   Offset: 0x69C
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                  Reserved

             15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                             Reserved                                                          sel
                                                                                                                              RW 0x0




 System Manager                                                                                                      Altera Corporation

         Send Feedback
<!-- p.6-216 (pdf 434) -->
                                                                                                                                 cv_5v4
    6-216         GPLMUX51                                                                                                    2020.02.28

            GPLMUX50 Fields

            Bit                     Name                                  Description                             Access     Reset
            0        sel                         Select source for GPIO/LoanIO 50. 0 : LoanIO 50                   RW         0x0
                                                 controls GPIO/LOANIO[50] output and output
                                                 enable signals. 1 : GPIO 50 controls GPIO/
                                                 LOANI[50] output and output enable signals.


            GPLMUX51
               Selection between GPIO and LoanIO output and output enable for GPIO51 and LoanIO51. These signals
               drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
               Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
               configuration.There is no support for dynamically changing the Pin Mux selections.


                      Module Instance                         Base Address                           Register Address
            sysmgr                                    0xFFD08000                        0xFFD086A0


                  Offset: 0x6A0
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                 Bit Fields

            31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                 Reserved

            15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                            Reserved                                                          sel
                                                                                                                             RW 0x0



            GPLMUX51 Fields

            Bit                     Name                                  Description                             Access     Reset
            0        sel                         Select source for GPIO/LoanIO 51. 0 : LoanIO 51                   RW         0x0
                                                 controls GPIO/LOANIO[51] output and output
                                                 enable signals. 1 : GPIO 51 controls GPIO/
                                                 LOANI[51] output and output enable signals.




Altera Corporation                                                                                                   System Manager

                                                                                                                     Send Feedback
<!-- p.6-217 (pdf 435) -->
cv_5v4
2020.02.28                                                                                                   GPLMUX52         6-217

             GPLMUX52
                Selection between GPIO and LoanIO output and output enable for GPIO52 and LoanIO52. These signals
                drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
                Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
                configuration.There is no support for dynamically changing the Pin Mux selections.


                       Module Instance                         Base Address                           Register Address
             sysmgr                                    0xFFD08000                        0xFFD086A4


                   Offset: 0x6A4
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                  Reserved

             15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                             Reserved                                                          sel
                                                                                                                              RW 0x0



             GPLMUX52 Fields

             Bit                     Name                                  Description                             Access     Reset
             0       sel                          Select source for GPIO/LoanIO 52. 0 : LoanIO 52                   RW         0x0
                                                  controls GPIO/LOANIO[52] output and output
                                                  enable signals. 1 : GPIO 52 controls GPIO/
                                                  LOANI[52] output and output enable signals.


             GPLMUX53
                Selection between GPIO and LoanIO output and output enable for GPIO53 and LoanIO53. These signals
                drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
                Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
                configuration.There is no support for dynamically changing the Pin Mux selections.


                       Module Instance                         Base Address                           Register Address
             sysmgr                                    0xFFD08000                        0xFFD086A8


                   Offset: 0x6A8


 System Manager                                                                                                      Altera Corporation

         Send Feedback
<!-- p.6-218 (pdf 436) -->
                                                                                                                                 cv_5v4
    6-218         GPLMUX54                                                                                                    2020.02.28

                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                 Bit Fields

            31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                 Reserved

            15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                            Reserved                                                          sel
                                                                                                                             RW 0x0



            GPLMUX53 Fields

            Bit                     Name                                  Description                             Access     Reset
            0        sel                         Select source for GPIO/LoanIO 53. 0 : LoanIO 53                   RW         0x0
                                                 controls GPIO/LOANIO[53] output and output
                                                 enable signals. 1 : GPIO 53 controls GPIO/
                                                 LOANI[53] output and output enable signals.


            GPLMUX54
               Selection between GPIO and LoanIO output and output enable for GPIO54 and LoanIO54. These signals
               drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
               Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
               configuration.There is no support for dynamically changing the Pin Mux selections.


                      Module Instance                         Base Address                           Register Address
            sysmgr                                    0xFFD08000                        0xFFD086AC


                  Offset: 0x6AC
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.




Altera Corporation                                                                                                   System Manager

                                                                                                                     Send Feedback
<!-- p.6-219 (pdf 437) -->
cv_5v4
2020.02.28                                                                                                   GPLMUX55         6-219

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                  Reserved

             15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                             Reserved                                                          sel
                                                                                                                              RW 0x0



             GPLMUX54 Fields

             Bit                     Name                                  Description                             Access     Reset
             0       sel                          Select source for GPIO/LoanIO 54. 0 : LoanIO 54                   RW         0x0
                                                  controls GPIO/LOANIO[54] output and output
                                                  enable signals. 1 : GPIO 54 controls GPIO/
                                                  LOANI[54] output and output enable signals.


             GPLMUX55
                Selection between GPIO and LoanIO output and output enable for GPIO55 and LoanIO55. These signals
                drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
                Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
                configuration.There is no support for dynamically changing the Pin Mux selections.


                       Module Instance                         Base Address                           Register Address
             sysmgr                                    0xFFD08000                        0xFFD086B0


                   Offset: 0x6B0
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                  Reserved

             15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                             Reserved                                                          sel
                                                                                                                              RW 0x0




 System Manager                                                                                                      Altera Corporation

         Send Feedback
<!-- p.6-220 (pdf 438) -->
                                                                                                                                 cv_5v4
    6-220         GPLMUX56                                                                                                    2020.02.28

            GPLMUX55 Fields

            Bit                     Name                                  Description                             Access     Reset
            0        sel                         Select source for GPIO/LoanIO 55. 0 : LoanIO 55                   RW         0x0
                                                 controls GPIO/LOANIO[55] output and output
                                                 enable signals. 1 : GPIO 55 controls GPIO/
                                                 LOANI[55] output and output enable signals.


            GPLMUX56
               Selection between GPIO and LoanIO output and output enable for GPIO56 and LoanIO56. These signals
               drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
               Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
               configuration.There is no support for dynamically changing the Pin Mux selections.


                      Module Instance                         Base Address                           Register Address
            sysmgr                                    0xFFD08000                        0xFFD086B4


                  Offset: 0x6B4
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                 Bit Fields

            31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                 Reserved

            15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                            Reserved                                                          sel
                                                                                                                             RW 0x0



            GPLMUX56 Fields

            Bit                     Name                                  Description                             Access     Reset
            0        sel                         Select source for GPIO/LoanIO 56. 0 : LoanIO 56                   RW         0x0
                                                 controls GPIO/LOANIO[56] output and output
                                                 enable signals. 1 : GPIO 56 controls GPIO/
                                                 LOANI[56] output and output enable signals.




Altera Corporation                                                                                                   System Manager

                                                                                                                     Send Feedback
<!-- p.6-221 (pdf 439) -->
cv_5v4
2020.02.28                                                                                                   GPLMUX57         6-221

             GPLMUX57
                Selection between GPIO and LoanIO output and output enable for GPIO57 and LoanIO57. These signals
                drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
                Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
                configuration.There is no support for dynamically changing the Pin Mux selections.


                       Module Instance                         Base Address                           Register Address
             sysmgr                                    0xFFD08000                        0xFFD086B8


                   Offset: 0x6B8
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                  Reserved

             15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                             Reserved                                                          sel
                                                                                                                              RW 0x0



             GPLMUX57 Fields

             Bit                     Name                                  Description                             Access     Reset
             0       sel                          Select source for GPIO/LoanIO 57. 0 : LoanIO 57                   RW         0x0
                                                  controls GPIO/LOANIO[57] output and output
                                                  enable signals. 1 : GPIO 57 controls GPIO/
                                                  LOANI[57] output and output enable signals.


             GPLMUX58
                Selection between GPIO and LoanIO output and output enable for GPIO58 and LoanIO58. These signals
                drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
                Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
                configuration.There is no support for dynamically changing the Pin Mux selections.


                       Module Instance                         Base Address                           Register Address
             sysmgr                                    0xFFD08000                        0xFFD086BC


                   Offset: 0x6BC


 System Manager                                                                                                      Altera Corporation

         Send Feedback
<!-- p.6-222 (pdf 440) -->
                                                                                                                                 cv_5v4
    6-222         GPLMUX59                                                                                                    2020.02.28

                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                 Bit Fields

            31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                 Reserved

            15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                            Reserved                                                          sel
                                                                                                                             RW 0x0



            GPLMUX58 Fields

            Bit                     Name                                  Description                             Access     Reset
            0        sel                         Select source for GPIO/LoanIO 58. 0 : LoanIO 58                   RW         0x0
                                                 controls GPIO/LOANIO[58] output and output
                                                 enable signals. 1 : GPIO 58 controls GPIO/
                                                 LOANI[58] output and output enable signals.


            GPLMUX59
               Selection between GPIO and LoanIO output and output enable for GPIO59 and LoanIO59. These signals
               drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
               Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
               configuration.There is no support for dynamically changing the Pin Mux selections.


                      Module Instance                         Base Address                           Register Address
            sysmgr                                    0xFFD08000                        0xFFD086C0


                  Offset: 0x6C0
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.




Altera Corporation                                                                                                   System Manager

                                                                                                                     Send Feedback
<!-- p.6-223 (pdf 441) -->
cv_5v4
2020.02.28                                                                                                   GPLMUX60         6-223

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                  Reserved

             15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                             Reserved                                                          sel
                                                                                                                              RW 0x0



             GPLMUX59 Fields

             Bit                     Name                                  Description                             Access     Reset
             0       sel                          Select source for GPIO/LoanIO 59. 0 : LoanIO 59                   RW         0x0
                                                  controls GPIO/LOANIO[59] output and output
                                                  enable signals. 1 : GPIO 59 controls GPIO/
                                                  LOANI[59] output and output enable signals.


             GPLMUX60
                Selection between GPIO and LoanIO output and output enable for GPIO60 and LoanIO60. These signals
                drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
                Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
                configuration.There is no support for dynamically changing the Pin Mux selections.


                       Module Instance                         Base Address                           Register Address
             sysmgr                                    0xFFD08000                        0xFFD086C4


                   Offset: 0x6C4
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                  Reserved

             15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                             Reserved                                                          sel
                                                                                                                              RW 0x0




 System Manager                                                                                                      Altera Corporation

         Send Feedback
<!-- p.6-224 (pdf 442) -->
                                                                                                                                 cv_5v4
    6-224         GPLMUX61                                                                                                    2020.02.28

            GPLMUX60 Fields

            Bit                     Name                                  Description                             Access     Reset
            0        sel                         Select source for GPIO/LoanIO 60. 0 : LoanIO 60                   RW         0x0
                                                 controls GPIO/LOANIO[60] output and output
                                                 enable signals. 1 : GPIO 60 controls GPIO/
                                                 LOANI[60] output and output enable signals.


            GPLMUX61
               Selection between GPIO and LoanIO output and output enable for GPIO61 and LoanIO61. These signals
               drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
               Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
               configuration.There is no support for dynamically changing the Pin Mux selections.


                      Module Instance                         Base Address                           Register Address
            sysmgr                                    0xFFD08000                        0xFFD086C8


                  Offset: 0x6C8
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                 Bit Fields

            31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                 Reserved

            15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                            Reserved                                                          sel
                                                                                                                             RW 0x0



            GPLMUX61 Fields

            Bit                     Name                                  Description                             Access     Reset
            0        sel                         Select source for GPIO/LoanIO 61. 0 : LoanIO 61                   RW         0x0
                                                 controls GPIO/LOANIO[61] output and output
                                                 enable signals. 1 : GPIO 61 controls GPIO/
                                                 LOANI[61] output and output enable signals.




Altera Corporation                                                                                                   System Manager

                                                                                                                     Send Feedback
<!-- p.6-225 (pdf 443) -->
cv_5v4
2020.02.28                                                                                                   GPLMUX62         6-225

             GPLMUX62
                Selection between GPIO and LoanIO output and output enable for GPIO62 and LoanIO62. These signals
                drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
                Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
                configuration.There is no support for dynamically changing the Pin Mux selections.


                       Module Instance                         Base Address                           Register Address
             sysmgr                                    0xFFD08000                        0xFFD086CC


                   Offset: 0x6CC
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                  Reserved

             15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                             Reserved                                                          sel
                                                                                                                              RW 0x0



             GPLMUX62 Fields

             Bit                     Name                                  Description                             Access     Reset
             0       sel                          Select source for GPIO/LoanIO 62. 0 : LoanIO 62                   RW         0x0
                                                  controls GPIO/LOANIO[62] output and output
                                                  enable signals. 1 : GPIO 62 controls GPIO/
                                                  LOANI[62] output and output enable signals.


             GPLMUX63
                Selection between GPIO and LoanIO output and output enable for GPIO63 and LoanIO63. These signals
                drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
                Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
                configuration.There is no support for dynamically changing the Pin Mux selections.


                       Module Instance                         Base Address                           Register Address
             sysmgr                                    0xFFD08000                        0xFFD086D0


                   Offset: 0x6D0


 System Manager                                                                                                      Altera Corporation

         Send Feedback
<!-- p.6-226 (pdf 444) -->
                                                                                                                                 cv_5v4
    6-226         GPLMUX64                                                                                                    2020.02.28

                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                 Bit Fields

            31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                 Reserved

            15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                            Reserved                                                          sel
                                                                                                                             RW 0x0



            GPLMUX63 Fields

            Bit                     Name                                  Description                             Access     Reset
            0        sel                         Select source for GPIO/LoanIO 63. 0 : LoanIO 63                   RW         0x0
                                                 controls GPIO/LOANIO[63] output and output
                                                 enable signals. 1 : GPIO 63 controls GPIO/
                                                 LOANI[63] output and output enable signals.


            GPLMUX64
               Selection between GPIO and LoanIO output and output enable for GPIO64 and LoanIO64. These signals
               drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
               Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
               configuration.There is no support for dynamically changing the Pin Mux selections.


                      Module Instance                         Base Address                           Register Address
            sysmgr                                    0xFFD08000                        0xFFD086D4


                  Offset: 0x6D4
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.




Altera Corporation                                                                                                   System Manager

                                                                                                                     Send Feedback
<!-- p.6-227 (pdf 445) -->
cv_5v4
2020.02.28                                                                                                   GPLMUX65         6-227

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                  Reserved

             15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                             Reserved                                                          sel
                                                                                                                              RW 0x0



             GPLMUX64 Fields

             Bit                     Name                                  Description                             Access     Reset
             0       sel                          Select source for GPIO/LoanIO 64. 0 : LoanIO 64                   RW         0x0
                                                  controls GPIO/LOANIO[64] output and output
                                                  enable signals. 1 : GPIO 64 controls GPIO/
                                                  LOANI[64] output and output enable signals.


             GPLMUX65
                Selection between GPIO and LoanIO output and output enable for GPIO65 and LoanIO65. These signals
                drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
                Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
                configuration.There is no support for dynamically changing the Pin Mux selections.


                       Module Instance                         Base Address                           Register Address
             sysmgr                                    0xFFD08000                        0xFFD086D8


                   Offset: 0x6D8
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                  Reserved

             15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                             Reserved                                                          sel
                                                                                                                              RW 0x0




 System Manager                                                                                                      Altera Corporation

         Send Feedback
<!-- p.6-228 (pdf 446) -->
                                                                                                                                 cv_5v4
    6-228         GPLMUX66                                                                                                    2020.02.28

            GPLMUX65 Fields

            Bit                     Name                                  Description                             Access     Reset
            0        sel                         Select source for GPIO/LoanIO 65. 0 : LoanIO 65                   RW         0x0
                                                 controls GPIO/LOANIO[65] output and output
                                                 enable signals. 1 : GPIO 65 controls GPIO/
                                                 LOANI[65] output and output enable signals.


            GPLMUX66
               Selection between GPIO and LoanIO output and output enable for GPIO66 and LoanIO66. These signals
               drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
               Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
               configuration.There is no support for dynamically changing the Pin Mux selections.


                      Module Instance                         Base Address                           Register Address
            sysmgr                                    0xFFD08000                        0xFFD086DC


                  Offset: 0x6DC
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                 Bit Fields

            31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                 Reserved

            15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                            Reserved                                                          sel
                                                                                                                             RW 0x0



            GPLMUX66 Fields

            Bit                     Name                                  Description                             Access     Reset
            0        sel                         Select source for GPIO/LoanIO 66. 0 : LoanIO 66                   RW         0x0
                                                 controls GPIO/LOANIO[66] output and output
                                                 enable signals. 1 : GPIO 66 controls GPIO/
                                                 LOANI[66] output and output enable signals.




Altera Corporation                                                                                                   System Manager

                                                                                                                     Send Feedback
<!-- p.6-229 (pdf 447) -->
cv_5v4
2020.02.28                                                                                                   GPLMUX67         6-229

             GPLMUX67
                Selection between GPIO and LoanIO output and output enable for GPIO67 and LoanIO67. These signals
                drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
                Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
                configuration.There is no support for dynamically changing the Pin Mux selections.


                       Module Instance                         Base Address                           Register Address
             sysmgr                                    0xFFD08000                        0xFFD086E0


                   Offset: 0x6E0
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                  Reserved

             15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                             Reserved                                                          sel
                                                                                                                              RW 0x0



             GPLMUX67 Fields

             Bit                     Name                                  Description                             Access     Reset
             0       sel                          Select source for GPIO/LoanIO 67. 0 : LoanIO 67                   RW         0x0
                                                  controls GPIO/LOANIO[67] output and output
                                                  enable signals. 1 : GPIO 67 controls GPIO/
                                                  LOANI[67] output and output enable signals.


             GPLMUX68
                Selection between GPIO and LoanIO output and output enable for GPIO68 and LoanIO68. These signals
                drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
                Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
                configuration.There is no support for dynamically changing the Pin Mux selections.


                       Module Instance                         Base Address                           Register Address
             sysmgr                                    0xFFD08000                        0xFFD086E4


                   Offset: 0x6E4


 System Manager                                                                                                      Altera Corporation

         Send Feedback
<!-- p.6-230 (pdf 448) -->
                                                                                                                                 cv_5v4
    6-230         GPLMUX69                                                                                                    2020.02.28

                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                 Bit Fields

            31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                 Reserved

            15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                            Reserved                                                          sel
                                                                                                                             RW 0x0



            GPLMUX68 Fields

            Bit                     Name                                  Description                             Access     Reset
            0        sel                         Select source for GPIO/LoanIO 68. 0 : LoanIO 68                   RW         0x0
                                                 controls GPIO/LOANIO[68] output and output
                                                 enable signals. 1 : GPIO 68 controls GPIO/
                                                 LOANI[68] output and output enable signals.


            GPLMUX69
               Selection between GPIO and LoanIO output and output enable for GPIO69 and LoanIO69. These signals
               drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
               Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
               configuration.There is no support for dynamically changing the Pin Mux selections.


                      Module Instance                         Base Address                           Register Address
            sysmgr                                    0xFFD08000                        0xFFD086E8


                  Offset: 0x6E8
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.




Altera Corporation                                                                                                   System Manager

                                                                                                                     Send Feedback
<!-- p.6-231 (pdf 449) -->
cv_5v4
2020.02.28                                                                                                   GPLMUX70         6-231

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                  Reserved

             15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                             Reserved                                                          sel
                                                                                                                              RW 0x0



             GPLMUX69 Fields

             Bit                     Name                                  Description                             Access     Reset
             0       sel                          Select source for GPIO/LoanIO 69. 0 : LoanIO 69                   RW         0x0
                                                  controls GPIO/LOANIO[69] output and output
                                                  enable signals. 1 : GPIO 69 controls GPIO/
                                                  LOANI[69] output and output enable signals.


             GPLMUX70
                Selection between GPIO and LoanIO output and output enable for GPIO70 and LoanIO70. These signals
                drive the Pin Mux. The Pin Mux must be configured to use GPIO/LoanIO in addition to these settings
                Only reset by a cold reset (ignores warm reset). NOTE: These registers should not be modified after IO
                configuration.There is no support for dynamically changing the Pin Mux selections.


                       Module Instance                         Base Address                           Register Address
             sysmgr                                    0xFFD08000                        0xFFD086EC


                   Offset: 0x6EC
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                  Reserved

             15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                             Reserved                                                          sel
                                                                                                                              RW 0x0




 System Manager                                                                                                      Altera Corporation

         Send Feedback
<!-- p.6-232 (pdf 450) -->
                                                                                                                                     cv_5v4
    6-232         UART0USEFPGA                                                                                                    2020.02.28

             GPLMUX70 Fields

            Bit                  Name                                         Description                            Access      Reset
             0       sel                         Select source for GPIO/LoanIO 70. 0 : LoanIO 70                       RW         0x0
                                                 controls GPIO/LOANIO[70] output and output
                                                 enable signals. 1 : GPIO 70 controls GPIO/
                                                 LOANI[70] output and output enable signals.


             UART0USEFPGA
                Selection between HPS Pins and FPGA Interface for UART0 signals. Only reset by a cold reset (ignores
                warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
                dynamically changing the Pin Mux selections.


                  Module Instance                    Base Address                                     Register Address
             sysmgr                          0xFFD08000                            0xFFD086F4


                  Offset: 0x6F4
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                   Bit Fields

        31         30      29      28   27      26    25      24         23       22        21   20      19     18         17      16

                                                                   Reserved

        15         14      13      12   11      10    9       8           7        6        5    4        3      2          1      0

                                                           Reserved                                                               sel
                                                                                                                                 RW 0x0



             UART0USEFPGA Fields

        Bit                     Name                                      Description                                Access      Reset
         0        sel                          Select connection for UART0. 0 : UART0 uses HPS                        RW          0x0
                                               Pins. 1 : UART0 uses the FPGA Interface.


             RGMII1USEFPGA
               Selection between HPS Pins and FPGA Interface for RGMII1 signals. Only reset by a cold reset (ignores
               warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
               dynamically changing the Pin Mux selections.




Altera Corporation                                                                                                         System Manager

                                                                                                                         Send Feedback
<!-- p.6-233 (pdf 451) -->
cv_5v4
2020.02.28                                                                                                    SPIS0USEFPGA       6-233

                       Module Instance                          Base Address                           Register Address
             sysmgr                                     0xFFD08000                        0xFFD086F8


                   Offset: 0x6F8
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                   Bit Fields

             31        30       29      28   27   26      25       24      23     22      21    20       19      18         17     16

                                                                   Reserved

             15        14       13      12   11   10      9        8        7     6        5    4         3       2         1      0

                                                              Reserved                                                            sel
                                                                                                                                 RW 0x0



             RGMII1USEFPGA Fields

             Bit                     Name                                   Description                               Access     Reset
             0       sel                          Select connection for RGMII1. 0 : RGMII1 uses HPS                    RW         0x0
                                                  Pins. 1 : RGMII1 uses the FPGA Interface.


             SPIS0USEFPGA
                 Selection between HPS Pins and FPGA Interface for SPIS0 signals. Only reset by a cold reset (ignores
                 warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
                 dynamically changing the Pin Mux selections.


                   Module Instance                     Base Address                                  Register Address
             sysmgr                          0xFFD08000                          0xFFD086FC


                   Offset: 0x6FC
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.




 System Manager                                                                                                         Altera Corporation

         Send Feedback
<!-- p.6-234 (pdf 452) -->
                                                                                                                                cv_5v4
    6-234        CAN0USEFPGA                                                                                                 2020.02.28

                                                                 Bit Fields

        31        30     29      28   27      26    25      24         23     22      21    20      19     18         17      16

                                                                 Reserved

        15        14     13      12   11      10     9      8           7     6       5     4        3      2         1       0

                                                         Reserved                                                            sel
                                                                                                                            RW 0x0



             SPIS0USEFPGA Fields

        Bit                   Name                                      Description                             Access      Reset
         0      sel                          Select connection for SPIS0. 0 : SPIS0 uses HPS Pins. 1 :           RW          0x0
                                             SPIS0 uses the FPGA Interface.


             CAN0USEFPGA
                Selection between HPS Pins and FPGA Interface for CAN0 signals. Only reset by a cold reset (ignores
                warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
                dynamically changing the Pin Mux selections.


                Module Instance                    Base Address                                  Register Address
             sysmgr                        0xFFD08000                          0xFFD08700


                 Offset: 0x700
                 Access: RW
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.

                                                                 Bit Fields

        31        30     29      28   27      26    25      24         23     22      21    20      19     18         17      16

                                                                 Reserved

        15        14     13      12   11      10     9      8           7     6       5     4        3      2         1       0

                                                         Reserved                                                            sel
                                                                                                                            RW 0x0



             CAN0USEFPGA Fields

        Bit                   Name                                      Description                             Access      Reset
         0      sel                          Select connection for CAN0. 0 : CAN0 uses HPS Pins.                 RW          0x0
                                             1 : CAN0 uses the FPGA Interface.


Altera Corporation                                                                                                    System Manager

                                                                                                                    Send Feedback
<!-- p.6-235 (pdf 453) -->
cv_5v4
2020.02.28                                                                                                    I2C0USEFPGA        6-235

             I2C0USEFPGA
                Selection between HPS Pins and FPGA Interface for I2C0 signals. Only reset by a cold reset (ignores warm
                reset). NOTE: These registers should not be modified after IO configuration.There is no support for
                dynamically changing the Pin Mux selections.


                       Module Instance                          Base Address                           Register Address
             sysmgr                                     0xFFD08000                        0xFFD08704


                   Offset: 0x704
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                   Bit Fields

             31        30       29      28   27   26      25       24      23     22      21    20       19      18         17     16

                                                                   Reserved

             15        14       13      12   11   10      9        8        7     6        5    4         3      2          1      0

                                                              Reserved                                                            sel
                                                                                                                                 RW 0x0



             I2C0USEFPGA Fields

             Bit                     Name                                   Description                               Access     Reset
             0       sel                          Select connection for I2C0. 0 : I2C0 uses HPS Pins. 1 :              RW         0x0
                                                  I2C0 uses the FPGA Interface.


             SDMMCUSEFPGA
                Selection between HPS Pins and FPGA Interface for SDMMC signals. Only reset by a cold reset (ignores
                warm reset). NOTE: These registers should not be modified after IO configuration. There is no support for
                dynamically changing the Pin Mux selections


                   Module Instance                     Base Address                                  Register Address
             sysmgr                          0xFFD08000                          0xFFD08708


                   Offset: 0x708
                   Access: R/W
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

 System Manager                                                                                                         Altera Corporation

         Send Feedback
<!-- p.6-236 (pdf 454) -->
                                                                                                                               cv_5v4
    6-236        QSPIUSEFPGA                                                                                                2020.02.28

                                                                 Bit Fields

        31        30     29      28   27      26    25      24         23     22      21    20      19     18       17       16

                                                                 Reserved

        15        14     13      12   11      10    9       8           7     6       5     4        3      2       1         0

                                                         Reserved                                                           sel
                                                                                                                           RW 0x0



             SDMMCUSEFPGA Fields

        Bit                   Name                                      Description                             Access     Reset
                                                                                                                            (sic)
         0      sel                          Select connection for SDMMC. 0 : SDMMC uses HPS                     R/W        R/W
                                             Pins. 1 : SDMMC uses the FPGA Interface.


             QSPIUSEFPGA
                Selection between HPS Pins and FPGA Interface for QSPI signals. Only reset by a cold reset (ignores
                warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
                dynamically changing the Pin Mux selections.


                Module Instance                    Base Address                                  Register Address
             sysmgr                        0xFFD08000                          0xFFD0870C


                 Offset: 0x70C
                 Access: RW
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.

                                                                 Bit Fields

        31        30     29      28   27      26    25      24         23     22      21    20      19     18       17       16

                                                                 Reserved

        15        14     13      12   11      10    9       8           7     6       5     4        3      2       1         0

                                                         Reserved                                                           sel
                                                                                                                           RW 0x0




Altera Corporation                                                                                                  System Manager

                                                                                                                    Send Feedback
<!-- p.6-237 (pdf 455) -->
cv_5v4
2020.02.28                                                                                                SPIS1USEFPGA        6-237

              QSPIUSEFPGA Fields

         Bit                   Name                                      Description                              Access     Reset
         0       sel                          Select connection for QSPI. 0 : QSPI uses HPS Pins. 1 :              RW         0x0
                                              QSPI uses the FPGA Interface.


              SPIS1USEFPGA
                  Selection between HPS Pins and FPGA Interface for SPIS1 signals. Only reset by a cold reset (ignores
                  warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
                  dynamically changing the Pin Mux selections.


                  Module Instance                   Base Address                                  Register Address
              sysmgr                        0xFFD08000                          0xFFD08710


                  Offset: 0x710
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                  Bit Fields

         31        30     29      28   27      26    25      24         23     22      21    20      19      18         17     16

                                                                  Reserved

         15        14     13      12   11      10     9      8           7     6       5     4        3      2          1       0

                                                          Reserved                                                             sel
                                                                                                                             RW 0x0



              SPIS1USEFPGA Fields

         Bit                   Name                                      Description                              Access     Reset
         0       sel                          Select connection for SPIS1. 0 : SPIS1 uses HPS Pins. 1 :            RW         0x0
                                              SPIS1 uses the FPGA Interface.


              RGMII0USEFPGA
                Selection between HPS Pins and FPGA Interface for RGMII0 signals. Only reset by a cold reset (ignores
                warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
                dynamically changing the Pin Mux selections.




 System Manager                                                                                                      Altera Corporation

         Send Feedback
<!-- p.6-238 (pdf 456) -->
                                                                                                                                   cv_5v4
    6-238         UART1USEFPGA                                                                                                  2020.02.28

                      Module Instance                          Base Address                           Register Address
            sysmgr                                     0xFFD08000                        0xFFD08714


                  Offset: 0x714
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                  Bit Fields

            31        30       29      28   27   26      25       24      23     22      21    20       19     18         17     16

                                                                  Reserved

            15        14       13      12   11   10      9        8        7     6        5    4         3     2          1      0

                                                             Reserved                                                           sel
                                                                                                                               RW 0x0



            RGMII0USEFPGA Fields

            Bit                     Name                                   Description                              Access     Reset
            0        sel                         Select connection for RGMII0. 0 : RGMII0 uses HPS                   RW         0x0
                                                 Pins. 1 : RGMII0 uses the FPGA Interface.


            UART1USEFPGA
               Selection between HPS Pins and FPGA Interface for UART1 signals. Only reset by a cold reset (ignores
               warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
               dynamically changing the Pin Mux selections.


                  Module Instance                     Base Address                                  Register Address
            sysmgr                          0xFFD08000                          0xFFD08718


                  Offset: 0x718
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.




Altera Corporation                                                                                                     System Manager

                                                                                                                       Send Feedback
<!-- p.6-239 (pdf 457) -->
cv_5v4
2020.02.28                                                                                                CAN1USEFPGA         6-239

                                                                  Bit Fields

         31        30     29      28   27      26    25      24         23     22      21    20      19      18         17     16

                                                                  Reserved

         15        14     13      12   11      10    9       8           7     6       5     4        3      2          1       0

                                                          Reserved                                                             sel
                                                                                                                             RW 0x0



              UART1USEFPGA Fields

         Bit                   Name                                      Description                              Access     Reset
         0       sel                          Select connection for UART1. 0 : UART1 uses HPS                      RW         0x0
                                              Pins. 1 : UART1 uses the FPGA Interface.


              CAN1USEFPGA
                 Selection between HPS Pins and FPGA Interface for CAN1 signals. Only reset by a cold reset (ignores
                 warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
                 dynamically changing the Pin Mux selections.


                 Module Instance                    Base Address                                  Register Address
              sysmgr                        0xFFD08000                          0xFFD0871C


                  Offset: 0x71C
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                  Bit Fields

         31        30     29      28   27      26    25      24         23     22      21    20      19      18         17     16

                                                                  Reserved

         15        14     13      12   11      10    9       8           7     6       5     4        3      2          1       0

                                                          Reserved                                                             sel
                                                                                                                             RW 0x0



              CAN1USEFPGA Fields

         Bit                   Name                                      Description                              Access     Reset
         0       sel                          Select connection for CAN1. 0 : CAN1 uses HPS Pins.                  RW         0x0
                                              1 : CAN1 uses the FPGA Interface.

 System Manager                                                                                                      Altera Corporation

         Send Feedback
<!-- p.6-240 (pdf 458) -->
                                                                                                                                  cv_5v4
    6-240         I2C3USEFPGA                                                                                                  2020.02.28

            I2C3USEFPGA
               Selection between HPS Pins and FPGA Interface for I2C3 signals. Only reset by a cold reset (ignores warm
               reset). NOTE: These registers should not be modified after IO configuration.There is no support for
               dynamically changing the Pin Mux selections.


                      Module Instance                          Base Address                           Register Address
            sysmgr                                    0xFFD08000                         0xFFD08724


                  Offset: 0x724
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                  Bit Fields

            31        30       29      28   27   26     25        24      23     22      21    20      19     18         17     16

                                                                  Reserved

            15        14       13      12   11   10      9        8        7     6        5    4        3     2          1      0

                                                             Reserved                                                          sel
                                                                                                                              RW 0x0



            I2C3USEFPGA Fields

            Bit                     Name                                   Description                             Access     Reset
            0        sel                         Select connection for I2C3. 0 : I2C3 uses HPS Pins. 1 :            RW         0x0
                                                 I2C3 uses the FPGA Interface.


            I2C2USEFPGA
               Selection between HPS Pins and FPGA Interface for I2C2 signals. Only reset by a cold reset (ignores warm
               reset). NOTE: These registers should not be modified after IO configuration.There is no support for
               dynamically changing the Pin Mux selections.


                      Module Instance                          Base Address                           Register Address
            sysmgr                                    0xFFD08000                         0xFFD08728


                  Offset: 0x728
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.


Altera Corporation                                                                                                    System Manager

                                                                                                                      Send Feedback
<!-- p.6-241 (pdf 459) -->
cv_5v4
2020.02.28                                                                                                   I2C1USEFPGA        6-241

                                                                   Bit Fields

             31        30       29      28   27   26     25        24      23     22      21    20      19      18         17     16

                                                                   Reserved

             15        14       13      12   11   10      9        8        7     6        5    4        3      2          1      0

                                                              Reserved                                                           sel
                                                                                                                                RW 0x0



             I2C2USEFPGA Fields

             Bit                     Name                                   Description                              Access     Reset
             0       sel                          Select connection for I2C2. 0 : I2C2 uses HPS Pins. 1 :             RW         0x0
                                                  I2C2 uses the FPGA Interface.


             I2C1USEFPGA
                Selection between HPS Pins and FPGA Interface for I2C1 signals. Only reset by a cold reset (ignores warm
                reset). NOTE: These registers should not be modified after IO configuration.There is no support for
                dynamically changing the Pin Mux selections.


                       Module Instance                          Base Address                           Register Address
             sysmgr                                    0xFFD08000                         0xFFD0872C


                   Offset: 0x72C
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                   Bit Fields

             31        30       29      28   27   26     25        24      23     22      21    20      19      18         17     16

                                                                   Reserved

             15        14       13      12   11   10      9        8        7     6        5    4        3      2          1      0

                                                              Reserved                                                           sel
                                                                                                                                RW 0x0



             I2C1USEFPGA Fields

             Bit                     Name                                   Description                              Access     Reset
             0       sel                          Select connection for I2C1. 0 : I2C1 uses HPS Pins. 1 :             RW         0x0
                                                  I2C1 uses the FPGA Interface.

 System Manager                                                                                                        Altera Corporation

         Send Feedback
<!-- p.6-242 (pdf 460) -->
                                                                                                                                 cv_5v4
    6-242         SPIM1USEFPGA                                                                                                2020.02.28

            SPIM1USEFPGA
               Selection between HPS Pins and FPGA Interface for SPIM1 signals. Only reset by a cold reset (ignores
               warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
               dynamically changing the Pin Mux selections.


                      Module Instance                         Base Address                           Register Address
            sysmgr                                    0xFFD08000                        0xFFD08730


                  Offset: 0x730
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                 Bit Fields

            31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                 Reserved

            15        14       13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                            Reserved                                                          sel
                                                                                                                             RW 0x0



            SPIM1USEFPGA Fields

            Bit                     Name                                  Description                             Access     Reset
            0        sel                         Select connection for SPIM1. 0 : SPIM1 uses HPS                   RW         0x0
                                                 Pins. 1 : SPIM1 uses the FPGA Interface.


            SPIM0USEFPGA
               Selection between HPS Pins and FPGA Interface for SPIM0 signals. Only reset by a cold reset (ignores
               warm reset). NOTE: These registers should not be modified after IO configuration.There is no support for
               dynamically changing the Pin Mux selections.


                      Module Instance                         Base Address                           Register Address
            sysmgr                                    0xFFD08000                        0xFFD08738


                  Offset: 0x738
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.


Altera Corporation                                                                                                   System Manager

                                                                                                                     Send Feedback
<!-- p.6-243 (pdf 461) -->
cv_5v4
2020.02.28                                                                                       SPIM0USEFPGA        6-243

                                                           Bit Fields

             31     30   29      28   27   26     25       24      23     22      21   20   19       18         17     16

                                                           Reserved

             15     14   13      12   11   10     9        8        7     6       5    4    3        2          1      0

                                                      Reserved                                                        sel
                                                                                                                     RW 0x0



             SPIM0USEFPGA Fields

             Bit              Name                                  Description                           Access     Reset
             0     sel                     Select connection for SPIM0. 0 : SPIM0 uses HPS                 RW         0x0
                                           Pins. 1 : SPIM0 uses the FPGA Interface.




 System Manager                                                                                             Altera Corporation

         Send Feedback
