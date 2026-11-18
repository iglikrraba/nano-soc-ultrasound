<!-- source: cv_5v4.pdf | pdf pages 3468-3502 | printed pages 31-1 to ? | revision 5v4 (2020.02.28, Quartus Prime 20.1) -->
<!-- cite as: chapter file + printed page, never the PDF page -->

# A. Booting and Configuration

<!-- no printed page (pdf 3468) -->
        2020.02.28
                                                                                           Booting and Configuration
                                                                                                                                                                            A
       cv_5v4                       Subscribe                 Send Feedback


                The Intel system-on-a-chip (SoC) device provides a variety of ways to boot the hard processor system
                (HPS) and configure the FPGA portion.


    Boot Overview
                The boot flow of the HPS is a multi-stage process. Each stage is responsible for loading the next stage.
                The first software stage is the boot ROM. The boot ROM code locates and executes the second software
                stage, called the preloader. The preloader locates, and if present, executes the next software stage. The
                preloader and subsequent software stages (if present) are collectively referred to as user software.
                Only the boot ROM code is located in the HPS. Subsequent software is located external to the HPS and is
                provided by users. The boot ROM code is only aware of the preloader and not aware of any potential
                subsequent software stages.
                The figure below illustrates the typical boot flow. However, there may be more or less software stages in the
                user software than shown and the roles of the software stages may vary.
    Figure A-1: Typical Boot Flow


                                                                    User Software
                 Reset                Boot ROM                         Preloader                   UBoot Loader                     Operating                 Application
                                                                                                                                     System




    FPGA Configuration Overview
                After power is applied to the FPGA and HPS portion of the SoC, configuration may begin. The FPGA may
                be configured through a variety of ways, such as through the HPS, JTAG, or an external host.
                The control block (CB) in the FPGA portion of the device is responsible for obtaining an FPGA configura‐
                tion image and configuring the FPGA. The FPGA configuration ends when the configuration image has
                been fully loaded and the FPGA enters user mode. The FPGA configuration image is provided by users
                and is typically stored in external non-volatile flash-based memory. The FPGA CB can obtain a configura‐


     Intel Corporation. All rights reserved. Intel, the Intel logo, Altera, Arria, Cyclone, Enpirion, MAX, Nios, Quartus and Stratix words and logos are trademarks of
     Intel Corporation or its subsidiaries in the U.S. and/or other countries. Intel warrants performance of its FPGA and semiconductor products to current                 ISO
     specifications in accordance with Intel's standard warranty, but reserves the right to make changes to any products and services at any time without notice.        9001:2015
     Intel assumes no responsibility or liability arising out of the application or use of any information, product, or service described herein except as expressly     Registered
     agreed to in writing by Intel. Intel customers are advised to obtain the latest version of device specifications before relying on any published information
     and before placing orders for products or services.
     *Other names and brands may be claimed as the property of others.

www.altera.com
101 Innovation Drive, San Jose, CA 95134
<!-- no printed page (pdf 3469) -->
                                                                                                                      cv_5v4
     A-2       Booting and Configuration Options                                                                   2020.02.28

               tion image from the HPS through the FPGA manager or from any of the sources supported by the
               Cyclone V FPGA family.

               Related Information
               • FPGA Manager on page 5-1
                 For more information regarding programming the FPGA through the HPS, refer to the FPGA Manager
                 chapter.
               • Configuration, Design Security, and Remote System Upgrades in Cyclone V Devices


      Booting and Configuration Options
               SoC initialization includes the booting of the HPS and the configuration of the FPGA fabric and I/O.
               Depending on the initialization option you choose, the I/O configuration is handled differently. You can
               choose one of the three initialization options:
               • The HPS boot and FPGA configuration occur separately.
               • The HPS boots first and then configures the FPGA.
               • The HPS boots from the FPGA after the FPGA is configured.
               Note: The HPS and FPGA fabric must be powered at the same time. You must not power-down the HPS
                     or FPGA independently in the middle of device operation.
               The following three figures illustrate the possible HPS boot and FPGA configuration schemes. The arrows
               in the figures denote the data flow direction.




Altera Corporation                                                                                Booting and Configuration

                                                                                                          Send Feedback
<!-- no printed page (pdf 3470) -->
cv_5v4
2020.02.28                                                                  Booting and Configuration Options         A-3

      Figure A-2: Separate FPGA Configuration and HPS Booting

              In the figure below, the FPGA configuration and HPS boot can occur independently. The FPGA obtains its
              configuration image from a non-HPS source, while the HPS boot ROM obtains its preloader from a non-
              FPGA fabric source.


                                                             SoC Device
                                              FPGA Portion                       HPS Portion
                                PCIe                                                        Quad SPI
                                                                           MPU           Flash Controller
                                Active Serial/                                                                          Boot
                                                                                             SD/MMC                     Sources
        Configuration          Active Serial x4        FPGA                              Flash Controller
              Sources                                  Fabric
                                   Passive                                                    NAND
                                    Serial                                               Flash Controller
                                   Passive                                Boot       On-Chip
                                   Parallel                               ROM         RAM




 Booting and Configuration                                                                                  Altera Corporation

         Send Feedback
<!-- no printed page (pdf 3471) -->
                                                                                                                   cv_5v4
     A-4       Booting and Configuration Options                                                                2020.02.28

      Figure A-3: HPS Boots First and then Configures the FPGA

               In the figure below, the HPS boots first through one of its non-FPGA fabric boot sources. The FPGA does
               not need to be configured in order for the HPS to boot. However, the FPGA must be in a power-on state
               for the HPS to reset properly. The software on the HPS obtains the FPGA configuration image from any of
               its flash memory devices or communication interfaces, for example, the Ethernet media access controller
               (EMAC).


                                              SoC Device
                           FPGA Portion                              HPS Portion

                                                                           Quad SPI
                                                            MPU         Flash Controller

                                     FPGA                                   SD/MMC                Boot
                                                            FPGA        Flash Controller          Sources
                                     Fabric
                                                           Manager
                                                                             NAND
                                                                        Flash Controller

                                                                             EMAC               Configuration Source




Altera Corporation                                                                             Booting and Configuration

                                                                                                        Send Feedback
<!-- no printed page (pdf 3472) -->
cv_5v4
2020.02.28                                                                                      Boot Definitions      A-5

      Figure A-4: HPS Boots From FPGA

              In the figure below, the FPGA is configured first through one of its non-HPS configuration sources and
              then the HPS executes the preloader from the FPGA. In this situation, the HPS should not be released
              from reset until the FPGA is powered on and programmed. Once the FPGA is in user mode and the HPS
              has been released from reset, the boot ROM code begins executing. The HPS boot ROM code executes the
              preloader from the FPGA fabric over the HPS-to-FPGA bridge.


                                                                    SoC Device
                                                     FPGA Portion                       HPS Portion
                                                PCIe
                                                                                       MPU
                                                Active Serial/
                           Boot &
                                               Active Serial x4   FPGA
                     Configuration                                                HPS-to-FPGA
                           Sources               Passive          Fabric            Bridge
                                                  Serial
                                                                                       Boot
                                                 Passive                               ROM
                                                 Parallel




      Boot Definitions
              The following sections contain basic terms and definitions that are part of the boot process.

      Reset
              Reset precedes the boot stages and is an important part of device initialization. There are two different
              reset types: cold reset and warm reset.
              The boot process begins when the CPU in the MPU exits from the reset state. When the CPU exits from
              reset, it starts executing code at the reset exception address where the boot ROM code is located.
              With warm reset, some software registers are preserved and the boot process may skip some steps
              depending on software settings. In addition, on a warm reset, the preloader has the ability to be executed
              from on-chip RAM.

      Boot ROM
              The boot ROM code is 64 KB in size and located in on-chip ROM at address range 0xFFFD0000 to
              0xFFFDFFFF. The function of the boot ROM code is to determine the boot source, initialize the HPS after
              a reset, and jump to the preloader. In the case of indirect execution, the boot ROM code loads the




 Booting and Configuration                                                                                  Altera Corporation

         Send Feedback
<!-- no printed page (pdf 3473) -->
                                                                                                                          cv_5v4
     A-6         Boot Select                                                                                           2020.02.28

                 preloader image from the flash memory to on-chip RAM. The boot ROM performs the following actions
                 to initialize the HPS:
                 •   Enable instruction cache, branch predictor, floating point unit, NEON vector unit of CPU0
                 •   Sets up the level 4 (L4) watchdog 0 timer
                 •   Configures the main PLL and peripheral PLL based on the CSEL value
                 •   Initializes the flash controller to default settings
                 When booting from flash memory, the boot ROM code uses the top 4 KB of the on-chip RAM as data
                 workspace. This area is reserved for the boot ROM code after a reset until the boot ROM code passes
                 software control to preloader. For a warm RAM boot or a cold boot from FPGA, the boot ROM code does
                 not reserve the top 4 KB of the on-chip RAM, and the user may place user data in this area without being
                 overwritten by boot ROM.
                 The boot process begins when CPU0 exits from the reset state. The boot ROM code only executes on
                 CPU0. CPU1 is held in reset while boot ROM executes on CPU0. When a CPU0 exits from reset, it starts
                 executing code at the reset exception address.
                 When CPU0 exits the boot ROM code and starts executing user software, the boot ROM access is
                 disabled. The user software in CPU0 must map the user software exception vectors at 0x0 (which is
                 previously mapped to boot ROM exception vectors). The user software also has the option of releasing
                 CPU1 from reset. If CPU1 is released from reset, CPU1 executes the user software exception instead of
                 boot ROM.


      Boot Select
                 The boot select (BSEL) pins offer multiple methods to obtain the preloader image. On a cold reset or when
                 a RAM boot has not been requested, the user asserts the BSEL pins on the device to indicate the boot
                 source that is required. These pins are sampled on deassertion of cold reset and are written to the
                 bootinfo register in the System Manager. The value of this register is read during boot ROM execution so
                 that the appropriate interface pins can be initialized. If the boot source is from FPGA, the bsel field value
                 reads as 0x1 in the bootinfo register and no HPS interface is configured for external boot.
                 Note: The acronyms BSEL and BOOTSEL are used interchangeably to define the boot select pins.

      Table A-1: BSEL Values for Boot Source Selection

                               BSEL[2:0] Value                                            Flash Device

           0x0                                                      Reserved

           0x1                                                      FPGA (HPS-to-FPGA bridge)

           0x2                                                      1.8 V NAND flash memory

           0x3                                                      3.3 V NAND flash memory

           0x4                                                      1.8 V SD/MMC flash memory with external
                                                                    transceiver

           0x5                                                      3.3 V SD/MMC flash memory with internal
                                                                    transceiver




Altera Corporation                                                                                    Booting and Configuration

                                                                                                              Send Feedback
<!-- no printed page (pdf 3474) -->
cv_5v4
2020.02.28                                                                                    Boot Source I/O Mapping      A-7


                                 BSEL[2:0] Value                                              Flash Device

             0x6                                                       1.8 V quad SPI flash memory

             0x7                                                       3.3 V quad SPI flash memory


                   Note: If the BSEL value is set to 0x4 or 0x5, an external translation transceiver may be required to supply
                         level-shifting and isolation if the SD cards interfacing to the SD/MMC controller must operate at a
                         different voltage than the controller interface. Please refer to the SD/MMC Controller chapter for
                         more information.
                   The HPS flash sources can store various file types, such as:
                   •   FPGA programming files
                   •   Preloader binary file (up to four copies)
                   •   Boot loader binary file
                   •   Operating system binary files
                   •   Application file system
                   When BSEL = 0x1, the boot source is the FPGA and the CSEL pins are ignored. PLLs are bypassed so that
                   OSC1 drives all the clocks.
                   If an HPS flash interface has been selected to load the boot image, then the boot ROM enables and
                   configures that interface before loading the boot image into on-chip RAM, verifying it and passing
                   software control to the preloader.
                   If the external RAM boot source is invalid or if the boot ROM code cannot find a valid image in flash, then
                   the boot ROM code checks to see if there is a fallback image in the FPGA. If there is then the boot ROM
                   executes that.
                   If the FPGA fabric is the boot source, the boot ROM code waits until the FPGA portion of the device is in
                   user mode, and is ready to execute code and then passes software control to the preloader in the FPGA
                   RAM.
                   Related Information
                   SD/MMC Controller on page 15-1
                   Refer to the SD/MMC Controller chapter for more information regarding features and functionality.

      Boot Source I/O Mapping
                   The table below shows how the boot source signals are mapped to the I/O pins when the BSEL pins are
                   configured.

      Table A-2: Boot Source I/O Mappings
                   Note: "-" means that the pin is not used for that boot select interface.
                                                                                  Boot Interface Signals
                               Pin                       NAND (BSEL[2:0]     SD/MMC (BSEL[2:0] =       QSPI (BSEL[2:0] = 0x6 or
                                                          = 0x2 or 0x3)          0x4 or 0x5)                    0x7)
                           MIXED1IO0                        NAND_ALE                    -                          -
                           MIXED1IO1                         NAND_CE                    -                          -

 Booting and Configuration                                                                                       Altera Corporation

         Send Feedback
<!-- no printed page (pdf 3475) -->
                                                                                                           cv_5v4
     A-8       Boot Source I/O Mapping                                                                  2020.02.28

                                                              Boot Interface Signals
                          Pin            NAND (BSEL[2:0]   SD/MMC (BSEL[2:0] =       QSPI (BSEL[2:0] = 0x6 or
                                          = 0x2 or 0x3)        0x4 or 0x5)                    0x7)
                      MIXED1IO2            NAND_CLE                 -                           -
                      MIXED1IO3             NAND_RE                 -                           -
                      MIXED1IO4             NAND_RB                 -                           -
                      MIXED1IO5            NAND_DQ0                 -                           -
                      MIXED1IO6            NAND_DQ1                 -                           -
                      MIXED1IO7            NAND_DQ2                 -                           -
                      MIXED1IO8            NAND_DQ3                 -                           -
                      MIXED1IO9            NAND_DQ4                 -                           -
                     MIXED1IO10            NAND_DQ5                 -                           -
                     MIXED1IO11            NAND_DQ6                 -                           -
                     MIXED1IO12            NAND_DQ7                 -                           -
                     MIXED1IO13             NAND_WP                 -                           -
                     MIXED1IO14             NAND_WE                 -                           -
                     MIXED1IO15                 -                   -                       QSPI_IO0

                     MIXED1IO16                 -                   -                       QSPI_IO1

                     MIXED1IO17                 -                   -                       QSPI_IO2

                     MIXED1IO18                 -                   -                       QSPI_IO3

                     MIXED1IO19                 -                   -                       QSPI_SS0

                     MIXED1IO20                 -                   -                       QSPI_CLK

                     MIXED1IO21                 -                   -                       QSPI_SS1

                       FLASHIO0                 -              SDMMC_CMD         -
                       FLASHIO1                 -                   -                           -
                       FLASHIO2                 -              SDMMC_D0                         -
                       FLASHIO3                 -                   -                           -
                       FLASHIO4                 -                   -                           -
                       FLASHIO5                 -                   -                           -
                       FLASHIO6                 -                   -                           -
                       FLASHIO7                 -                   -                           -
                       FLASHIO8                 -                   -                           -
                       FLASHIO9                 -              SDMMC_CLK                        -
                      FLASHIO10                 -                   -                           -




Altera Corporation                                                                     Booting and Configuration

                                                                                               Send Feedback
<!-- no printed page (pdf 3476) -->
cv_5v4
2020.02.28                                                                          Boot Source I/O Configuration           A-9

             Boot Source I/O Configuration
                The following tables list the boot source I/O settings configured by the boot ROM during initialization.
                After the preloader is executed, any custom settings you program in Quartus take effect.

      Table A-3: QSPI Flash 3.0 V Boot Configuration (BSEL=0x7)
                In the "Direction" column for this table, B= bi-directional, I=input, O=output
               Pin        Signal    Configured    Directio   I/O Standard      Drive      Slew      Open            Pull-up
                                                     n                       Strength     Rate      Drain
                                                                                         Settin
                                                                                            g
        MIXED1IO15       QSPI_IO0       Yes          B          3.0-V          4 mA       Fast       No               No
                                                              LVCMOS                      (1)
        MIXED1IO16       QSPI_IO1       Yes          B          3.0-V          4 mA       Fast       No               No
                                                              LVCMOS                      (1)
        MIXED1IO17       QSPI_IO2       Yes          B          3.0-V          4 mA       Fast       No               No
                                                              LVCMOS                      (1)
        MIXED1IO18       QSPI_IO3       Yes          B          3.0-V          4 mA       Fast       No               No
                                                              LVCMOS                      (1)
        MIXED1IO19       QSPI_SS0       Yes          O          3.0-V          4 mA       Fast       No               Yes
                                                              LVCMOS                      (1)
        MIXED1IO20       QSPI_CLK       Yes          O          3.0-V          4 mA       Fast       No               No
                                                              LVCMOS                      (1)
        MIXED1IO21       QSPI_SS1       No           I          3.0-V         12 mA       Fast       No               Yes
                                                              LVCMOS                      (1)


      Table A-4: QSPI Flash 1.8 V Boot Configuration (BSEL=0x6)
                In the "Direction" column for this table, B= bi-directional, I=input, O=output
               Pin        Signal    Configured    Directio   I/O Standard      Drive      Slew      Open            Pull-up
                                                     n                       Strength     Rate      Drain
                                                                                         Settin
                                                                                            g
        MIXED1IO15       QSPI_IO0       Yes          B          1.8-V          4 mA       Fast       No               No
                                                              LVCMOS                      (1)
        MIXED1IO16       QSPI_IO1       Yes          B          1.8-V          4 mA       Fast       No               No
                                                              LVCMOS                      (1)
        MIXED1IO17       QSPI_IO2       Yes          B          1.8-V          4 mA       Fast       No               No
                                                              LVCMOS                      (1)
        MIXED1IO18       QSPI_IO3       Yes          B          1.8-V          4 mA       Fast       No               No
                                                              LVCMOS                      (1)
        MIXED1IO19       QSPI_SS0       Yes          O          1.8-V          4 mA       Fast       No               Yes
                                                              LVCMOS                      (1)
        MIXED1IO20       QSPI_CLK       Yes          O          1.8-V          4 mA       Fast       No               No
                                                              LVCMOS                      (1)

 Booting and Configuration                                                                                   Altera Corporation

         Send Feedback
<!-- no printed page (pdf 3477) -->
                                                                                                                          cv_5v4
    A-10       Boot Source I/O Configuration                                                                           2020.02.28

             Pin          Signal     Configured   Directio   I/O Standard      Drive     Slew       Open          Pull-up
                                                     n                       Strength    Rate       Drain
                                                                                        Settin
                                                                                           g
       MIXED1IO21       QSPI_SS1         No          I          1.8-V        12 mA       Fast        No             Yes
                                                              LVCMOS                     (1)


      Table A-5: SD/MMC Internal Transceiver 3.0-V Boot Configuration (BSEL=0x5)
               In the "Direction" column for this table, B= bi-directional, I=input, O=output
             Pin            Signal      Configur Direction    I/O Standard     Drive      Slew         Open         Pull-up
                                          ed                                 Strength     Rate         Drain
                                                                                         Setting
           FLASHIO0     SDMMC_CMD         Yes         B          3.0-V         4 mA      Fast (1)         No          No
                                                               LVCMOS
           FLASHIO1     SDMMC_             No         I          3.0-V        12 mA      Fast (1)         No          Yes
                        PWREN                                  LVCMOS
           FLASHIO2     SDMMC_D0          Yes         B          3.0-V         4 mA      Fast (1)         No          No
                                                               LVCMOS
           FLASHIO3     SDMMC_D1           No         I          3.0-V        12 mA      Fast (1)         No          Yes
                                                               LVCMOS
           FLASHIO4     SDMMC_D4           No         I          3.0-V        12 mA      Fast (1)         No          Yes
                                                               LVCMOS
           FLASHIO5     SDMMC_D5           No         I          3.0-V        12 mA      Fast (1)         No          Yes
                                                               LVCMOS
           FLASHIO6     SDMMC_D6           No         I          3.0-V        12 mA      Fast (1)         No          Yes
                                                               LVCMOS
           FLASHIO7     SDMMC_D7           No         I          3.0-V        12 mA      Fast (1)         No          Yes
                                                               LVCMOS
           FLASHIO8     SDMMC_             No         I          3.0-V        12 mA      Fast (1)         No          Yes
                        CLKIN                                  LVCMOS
           FLASHIO9     SDMMC_CLK         Yes        O           3.0-V         4 mA      Fast (1)         No          No
                                                               LVCMOS
         FLASHIO10      SDMMC_D2           No         I          3.0-V        12 mA      Fast (1)         No          Yes
                                                               LVCMOS
         FLASHIO11      SDMMC_D3           No         I          3.0-V        12 mA      fast (1)         No          Yes
                                                               LVCMOS


      Table A-6: SD/MMC Internal Transceiver 1.8-V Boot Configuration (BSEL=0x4)
               In the "Direction" column for this table, B= bi-directional, I=input, O=output




Altera Corporation                                                                                  Booting and Configuration

                                                                                                               Send Feedback
<!-- no printed page (pdf 3478) -->
cv_5v4
2020.02.28                                                                           Boot Source I/O Configuration      A-11

               Pin           Signal     Configur Direction     I/O Standard      Drive      Slew        Open         Pull-up
                                          ed                                   Strength     Rate        Drain
                                                                                           Setting
             FLASHIO0     SDMMC_CMD       Yes          B          1.8-V          4 mA      Fast (1)      No            No
                                                                LVCMOS
             FLASHIO1     SDMMC_           No          I          1.8-V         12 mA      Fast (1)      No            Yes
                          PWREN                                 LVCMOS
             FLASHIO2     SDMMC_D0        Yes          B          1.8-V          4 mA      Fast (1)      No            No
                                                                LVCMOS
             FLASHIO3     SDMMC_D1         No          I          1.8-V         12 mA      Fast (1)      No            Yes
                                                                LVCMOS
             FLASHIO4     SDMMC_D4         No          I          1.8-V         12 mA      Fast (1)      No            Yes
                                                                LVCMOS
             FLASHIO5     SDMMC_D5         No          I          1.8-V         12 mA      Fast (1)      No            Yes
                                                                LVCMOS
             FLASHIO6     SDMMC_D6         No          I          1.8-V         12 mA      Fast (1)      No            Yes
                                                                LVCMOS
             FLASHIO7     SDMMC_D7         No          I          1.8-V         12 mA      Fast (1)      No            Yes
                                                                LVCMOS
             FLASHIO8     SDMMC_           No          I          1.8-V         12 mA      Fast (1)      No            Yes
                          CLKIN                                 LVCMOS
             FLASHIO9     SDMMC_CLK       Yes         O           1.8-V          4 mA      Fast (1)      No            No
                                                                LVCMOS
         FLASHIO10        SDMMC_D2         No          I          1.8-V         12 mA      Fast (1)      No            Yes
                                                                LVCMOS
         FLASHIO11        SDMMC_D3         No          I          1.8-V         12 mA      Fast (1)      No            Yes
                                                                LVCMOS


      Table A-7: NAND Flash 3.0-V Boot Configuration (BSEL=0x3)
                 In the "Direction" column for this table, B= bi-directional, I=input, O=output
               Pin           Signal     Configur Direction     I/O Standard      Drive      Slew        Open         Pull-up
                                          ed                                   Strength     Rate        Drain
                                                                                           Setting
         MIXED1IO0        NAND_ALE        Yes         O           3.0-V          4 mA      Fast (1)      No            No
                                                                LVCMOS
         MIXED1IO1        NAND_CE         Yes         O           3.0-V          4 mA      Fast (1)      No            Yes
                                                                LVCMOS
         MIXED1IO2        NAND_CLE        Yes         O           3.0-V          4 mA      fast (1)      No            No
                                                                LVCMOS
         MIXED1IO3        NAND_RE         Yes         O           3.0-V          4 mA      Fast (1)      No            Yes
                                                                LVCMOS



 Booting and Configuration                                                                                    Altera Corporation

         Send Feedback
<!-- no printed page (pdf 3479) -->
                                                                                                                         cv_5v4
    A-12       Boot Source I/O Configuration                                                                          2020.02.28

             Pin            Signal      Configur Direction   I/O Standard      Drive      Slew        Open         Pull-up
                                          ed                                 Strength     Rate        Drain
                                                                                         Setting
         MIXED1IO4      NAND_RB           Yes        I          3.0-V         12 mA      Fast (1)       No           No
                                                              LVCMOS
         MIXED1IO5      NAND_DQ0          Yes        B          3.0-V          4 mA      Fast (1)       No           No
                                                              LVCMOS
         MIXED1IO6      NAND_DQ1          Yes        B          3.0-V          4 mA      Fast (1)       No           No
                                                              LVCMOS
         MIXED1IO7      NAND_DQ2          Yes        B          3.0-V          4 mA      Fast (1)       No           No
                                                              LVCMOS
         MIXED1IO8      NAND_DQ3          Yes        B          3.0-V          4 mA      Fast (1)       No           No
                                                              LVCMOS
        MIXED1IO09      NAND_DQ4          Yes        B          3.0-V          4 mA      Fast (1)       No           No
                                                              LVCMOS
        MIXED1IO10      NAND_DQ5          Yes        B          3.0-V          4 mA      Fast (1)       No           No
                                                              LVCMOS
        MIXED1IO11      NAND_DQ6          Yes        B          3.0-V          4 mA      Fast (1)       No           No
                                                              LVCMOS
        MIXED1IO12      NAND_DQ7          Yes        B          3.0-V          4 mA      Fast (1)       No           No
                                                              LVCMOS
        MIXED1IO13      NAND_WP           Yes        O          3.0-V          4 mA      Fast (1)       No           Yes
                                                              LVCMOS
        MIXED1IO14      NAND_WE           Yes        O          3.0-V          4 mA      Fast (1)       No           Yes
                                                              LVCMOS


      Table A-8: NAND Flash 1.8-V Boot Configuration (BSEL=0x2)
               In the "Direction" column for this table, B= bi-directional, I=input, O=output
             Pin            Signal      Configur Direction   I/O Standard      Drive      Slew        Open         Pull-up
                                          ed                                 Strength     Rate        Drain
         MIXED1IO0      NAND_ALE          Yes        O          1.8-V          4 mA      Fast (1)       No           No
                                                              LVCMOS
         MIXED1IO1      NAND_CE           Yes        O          1.8-V          4 mA      Fast (1)       No           Yes
                                                              LVCMOS
         MIXED1IO2      NAND_CLE          Yes        O          1.8-V          4 mA      Fast (1)       No           No
                                                              LVCMOS
         MIXED1IO3      NAND_RE           Yes        O          1.8-V          4 mA      Fast (1)       No           Yes
                                                              LVCMOS
         MIXED1IO4      NAND_RB           Yes        I          1.8-V          4 mA      Fast (1)       No           No
                                                              LVCMOS
         MIXED1IO5      NAND_DQ0          Yes        B          1.8-V          4 mA      Fast (1)       No           No
                                                              LVCMOS



Altera Corporation                                                                                  Booting and Configuration

                                                                                                              Send Feedback
<!-- no printed page (pdf 3480) -->
cv_5v4
2020.02.28                                                                             Flash Memory Devices for Booting       A-13

             Pin             Signal         Configur Direction     I/O Standard       Drive        Slew       Open        Pull-up
                                              ed                                    Strength       Rate       Drain
         MIXED1IO6       NAND_DQ1             Yes          B              1.8-V      12 mA        Fast (1)     No            No
                                                                        LVCMOS
         MIXED1IO7       NAND_DQ2             Yes          B              1.8-V       4 mA        Fast (1)     No            No
                                                                        LVCMOS
         MIXED1IO8       NAND_DQ3             Yes          B              1.8-V       4 mA        Fast (1)     No            No
                                                                        LVCMOS
        MIXED1IO09       NAND_DQ4             Yes          B              1.8-V       4 mA        Fast (1)     No            No
                                                                        LVCMOS
        MIXED1IO10       NAND_DQ5             Yes          B              1.8-V       4 mA        Fast (1)     No            No
                                                                        LVCMOS
        MIXED1IO11       NAND_DQ6             Yes          B              1.8-V       4 mA        Fast (1)     No            No
                                                                        LVCMOS
        MIXED1IO12       NAND_DQ7             Yes          B              1.8-V       4 mA        Fast (1)     No            No
                                                                        LVCMOS
        MIXED1IO13       NAND_WP              Yes          O              1.8-V       4 mA        Fast (1)     No            No
                                                                        LVCMOS
        MIXED1IO14       NAND_WE              Yes          O              1.8-V       4 mA        Fast (1)     No            No
                                                                        LVCMOS


      Flash Memory Devices for Booting
              The memory controllers and devices that contain the boot loader image have configuration requirements
              for proper boot from flash.

      SD/MMC Flash Devices
              The following figure shows an SD/MMC flash image layout example for boot. The master boot record
              (MBR) is located in the first 512 bytes of the memory. The MBR contains information about the partitions
              (address and size of partition). The preloader image is stored in partition A2. Partition A2 is a custom raw
              partition with no file system.
      Figure A-5: SD/MMC Flash Image Layout


                                                    Preloader Image 3
                                                    Preloader Image 2             Partition Type: A2
                                                                                  Partition Size: 64 KB x 4
                                                    Preloader Image 1
                                                 Preloader Image 0
                                                         ...
                                              Master Boot Record (MBR)        MBR Partition Size: 512 Bytes
                                      0x0


 Booting and Configuration                                                                                          Altera Corporation

         Send Feedback
<!-- no printed page (pdf 3481) -->
                                                                                                                              cv_5v4
    A-14       SD/MMC Flash Devices                                                                                        2020.02.28

               The SD/MMC controller supports two booting modes:
               • MBR (partition) mode
                 • The boot image is read from a custom partition (0xA2)
                 • The first image is located at the beginning of the partition, at offset 0x0
                 • Start address = partition start address
               • Raw mode
                     • If the MBR signature is not found, SD/MMC driver assumes it is in raw mode
                     • The boot image data is read directly from sectors in the user area and is located at the first sector of
                       the SD/MMC
                     • The first image is located at the start of the memory card, at offset 0x0
                     • Start address = 0x0
               The MBR contains the partition table, which is always located in the first sector (LBA0) with a memory
               size of 512 bytes. The MBR consists of executable code, four partition entries, and the MBR signature. A
               MBR can be created by specific tools like the FDISK program.

      Table A-9: MBR Structure

                         Offset                              Size (In Bytes)                          Description

           0x000                                 446                                     Code area

           0x1BE                                 16                                      Partition entry for partition 1

           0x1CE                                 16                                      Partition entry for partition 2

           0x1DE                                 16                                      Partition entry for partition 3

           0x1EE                                 16                                      Partition entry for partition 4

           0x1FE                                 2                                       MBR signature: 0xAA55


               The standard MBR structure contains a partition with four 16-byte entries. Thus, memory cards using this
               standard table cannot have more than four primary partitions or up to three primary partitions and one
               extended partition.
               Each partition type is defined by the partition entry. The boot images are stored in a primary partition
               with custom partition type (0xA2). The SD/MMC flash driver does not support a file system, so the boot
               images are located in partition A2 at fixed locations.




Altera Corporation                                                                                     Booting and Configuration

                                                                                                                Send Feedback
<!-- no printed page (pdf 3482) -->
cv_5v4
2020.02.28                                                                      Default Settings of the SD/MMC Controller       A-15

      Table A-10: Partition Entry

                            Offset                            Size (In Bytes)                              Description

               0x0                                 1                                         Boot indicator. 0x80 indicates
                                                                                             that it is bootable.

               0x1                                 3                                         Starting CHS value

               0x4                                 1                                         Partition type

               0x5                                 3                                         Ending CHS value

               0x8                                 4                                         LBA of first sector in partition

               0xB                                 4                                         Number of sectors in partition


                     The boot ROM code configures the SD/MMC controller to default settings for the supported SD/MMC
                     flash memory.

                     Related Information
                     SD/MMC Controller on page 15-1
                     Refer to the SD/MMC Controller chapter for more information regarding features and functionality.

               Default Settings of the SD/MMC Controller

      Table A-11: SD/MMC Controller Default Settings

                                     Parameter                                     Default                    Register Value

                                     Card type                                      1 bit              The card type register
                                                                                                       (ctype) in the SD/MMC
                                                                                                       controller registers (sdmmc)
                                                                                                       = 0x0

                                     Bus mode                                        —                 SD/MMC(71)

                                     Timeout                                     Maximum               The timeout register
                                                                                                       (tmout) = 0xFFFFFFFF

                       FIFO threshold RX watermark level                              1                The RX watermark level
                                                                                                       field (rx_wmark) of the
                                                                                                       FIFO threshold watermark
                                                                                                       register (fifoth) = 0x1




        (71)
               SPI cards are not supported for boot.

 Booting and Configuration                                                                                           Altera Corporation

          Send Feedback
<!-- no printed page (pdf 3483) -->
                                                                                                                 cv_5v4
    A-16       Default Settings of the SD/MMC Controller                                                      2020.02.28

                               Parameter                              Default                Register Value

                              Clock source                               0             The clock source register
                                                                                       (clksrc) = 0x0

                               Block size                               512            The block size register
                                                                                       (blksiz) = 0x200

                                          Identification mode           32             The clock divider register
                                                                                       (clkdiv)= 0x10 (2*16=32)
              Clock divider
                                          Data transfer mode          Bypass           The clock divider register
                                                                                       (clkdiv)= 0x00

                     External Device Power enable               Disabled (Power Off)   The power_enable bit in
                                                                                       the pwren register is
                                                                                       programmed to 0x0 out of
                                                                                       reset, meaning the sdmmc_
                                                                                       pwren signal is not active
                                                                                       and does not do anything at
                                                                                       boot time. A pull-up should
                                                                                       be attached to the sdmmc_
                                                                                       pwren pin for proper
                                                                                       functionality.
                                                                                       Note: If the SD/MMC
                                                                                             controller is used as
                                                                                             the boot source, then
                                                                                             power to the
                                                                                             corresponding SD
                                                                                             card must be
                                                                                             supplied from a
                                                                                             power controller on
                                                                                             the board. After boot
                                                                                             has completed and
                                                                                             the SD/MMC
                                                                                             controller has been
                                                                                             fully configured, the
                                                                                             sdmmc_pwren signal
                                                                                             can be used to turn
                                                                                             on and off the SD
                                                                                             card through the
                                                                                             pwren register.




Altera Corporation                                                                         Booting and Configuration

                                                                                                    Send Feedback
<!-- no printed page (pdf 3484) -->
cv_5v4
2020.02.28                                                                   CSEL Settings for the SD/MMC Controller      A-17

             CSEL Settings for the SD/MMC Controller

      Table A-12: SD/MMC Controller CSEL Pin Settings
                                                                            CSEL[1:0] Pin Value
                        Setting
                                                     0                  1                  2                      3

             osc1_clk (HPS1_CLK pin)         10–50 MHz         10–12.5 MHz        12.5–25 MHz        25–50 MHz
             range

                            Device clock     osc1_clk/512, osc1_clk/128, osc1_clk/256, osc1_clk/512,
                            (sdmmc_cclk_     97.66 KHz max 97.66 KHz max 97.66 KHz max 97.66 KHz max
                            out)
             ID mode
                            Controller baud 32                 32                 32                 32
                            rate divisor

                            Device clock     osc1_clk/4,       osc1_clk*1,        osc1_clk/2,        osc1_clk/4,
                            (sdmmc_cclk_     12.5 MHz max      12.5 MHz max       12.5 MHz max       12.5 MHz max
                            out)
             Data
             transfer       Controller baud 1 (bypass)         1 (bypass)         1 (bypass)         1 (bypass)
             mode           rate divisor
                            (even numbers
                            only)

             Controller clock (sdmmc_clk) osc1_clk,            osc1_clk,          osc1_clk,          osc1_clk,

                                             50 MHz max        50 MHz max         50 MHz max         50 MHz max

             mpu_clk                         osc1_clk,         osc1_clk*32,       osc1_clk*16,       osc1_clk*8,
                                             50 MHz max        400 MHz max        400 MHz max        400 MHz max

             PLL modes                       Bypassed          Locked             Locked             Locked


      NAND Flash Devices
                 The NAND subsystem reserves at least the first 256 KB on the NAND device. If the NAND flash device
                 has blocks greater than 64 KB, then the NAND subsystem reserves the first four blocks on the device. For a
                 NAND device with less than 64 KB block size, the preloader image must be placed in multiple blocks. The
                 NAND subsystem expects to find up to four preloader images on the NAND device. You may have less
                 than four if required. The preloader image should always be at the start of a physical page. Because a block
                 is the smallest area used for erase operation, any update to a particular image does not affect other images.




 Booting and Configuration                                                                                      Altera Corporation

         Send Feedback
<!-- no printed page (pdf 3485) -->
                                                                                                  cv_5v4
    A-18       NAND Flash Devices                                                              2020.02.28

      Figure A-6: NAND Flash Image Layout for 64 KB Memory Blocks

                     0x3FFFF

                                            Preloader Image 3

                     0x30000

                                            Preloader Image 2

                     0x20000                                        Each block available for
                                                                    the preloader image
                                            Preloader Image 1        is 64 KB

                     0x10000

                                            Preloader Image 0

                     0x00000




Altera Corporation                                                     Booting and Configuration

                                                                                   Send Feedback
<!-- no printed page (pdf 3486) -->
cv_5v4
2020.02.28                                                           NAND Flash Devices              A-19

      Figure A-7: NAND Flash Image Layout for 128 KB Memory Blocks

                  0x0007FFFF

                                                   Unused




                                              Preloader Image 3

                  0x00060000

                                                   Unused




                                              Preloader Image 2

                  0x00040000

                                                   Unused




                                              Preloader Image 1

                  0x00020000

                                                   Unused

                                                                       128 KB is reserved for each
                                                                       preloader image, but only
                                                                       64 KB is used by the actual
                                              Preloader Image 0
                                                                       image
                  0x00000000




 Booting and Configuration                                                            Altera Corporation

         Send Feedback
<!-- no printed page (pdf 3487) -->
                                                                                                                         cv_5v4
    A-20       NAND Flash Devices                                                                                     2020.02.28

      Figure A-8: NAND Flash Image Layout for 32 KB Memory Blocks


                                          0x3FFFF
                                                         Preloader Image 3
                                                               Part 2

                                          0x38000

                                                         Preloader Image 3
                                                               Part 1

                                          0x30000
                                                         Preloader Image 2
                                                               Part 2
                                          0x28000

                                                         Preloader Image 2
                                                               Part 1
                                          0x20000                                      Each block size
                                                                                       available for the
                                                         Preloader Image 1             preloader image
                                                               Part 2                  is 32 KB
                                          0x18000

                                                         Preloader Image 1
                                                               Part 1
                                          0x10000

                                                         Preloader Image 0
                                                               Part 2

                                           0x8000

                                                         Preloader Image 0
                                                               Part 1
                                           0x0000


               Related Information
               NAND Flash Controller on page 14-1
               Refer to the NAND Flash Controller chapter for more information regarding features and functionality.




Altera Corporation                                                                                   Booting and Configuration

                                                                                                             Send Feedback
<!-- no printed page (pdf 3488) -->
cv_5v4
2020.02.28                                               NAND Flash Driver Features Supported in the Boot ROM Code      A-21

             NAND Flash Driver Features Supported in the Boot ROM Code

      Table A-13: NAND Flash Support Features

                           Feature                                               Driver Support

             Device                             Open NAND Flash Interface (ONFI) 1.0 raw NAND or electronic
                                                signature devices, single layer cell (SLC) and multiple layer cell (MLC)

             Chip select                        CS0 only. Only CS0 is available to the HPS, the other three chip selects
                                                are routed out to the FPGA portion of the device

             Bus width                          8-bit only

             Page size                          512 bytes, 2 KB, 4 KB, or 8 KB

             Page per block                     32, 64, 128, 384 and 512

             ECC                                512-bytes with 8-bit correction


             CSEL Settings for the NAND Controller

      Table A-14: NAND Controller CSEL Pin Settings
                                                                            CSEL[1:0] Pin Value
                         Setting
                                                    0                   1                   2                   3

             osc1_clk (HPS1_CLK pin)         10–50 MHz         10–12.5 MHz         12.5–25 MHz     25–50 MHz
             range

             Device frequency (nand_x_       osc1_clk/4,       osc1_clk*8/4,       osc1_clk*4/4,   osc1_clk2/4, 25
             clk/4)                          12.5 MHz max      25 MHz max          25 MHz max      MHz max

             Controller clock (nand_x_       osc1_clk,         osc1_clk*8,         osc1_clk*4,     osc1_clk*2, 100
             clk)                            50 MHz max        100 MHz max         100 MHz max     MHz max

             mpu_clk                         osc1_clk,         osc1_clk*32,        osc1_clk*16,    osc1_clk*8,
                                             50 MHz max        400 MHz max         400 MHz max     400 MHz max

             PLL modes                       Bypassed          Locked              Locked          Locked


      Quad SPI Flash Devices
                 The figure below shows the quad SPI flash image layout. The preloader image is always located at offsets
                 that are multiples of 64 KB.




 Booting and Configuration                                                                                    Altera Corporation

         Send Feedback
<!-- no printed page (pdf 3489) -->
                                                                                                                            cv_5v4
    A-22       Quad SPI Controller Default Settings                                                                      2020.02.28

      Figure A-9: Quad SPI Flash Image Layout


                                                      Preloader Image 3
                                                      Preloader Image 2
                                                                                    Multiple of 64 KB
                                                      Preloader Image 1
                                                      Preloader Image 0
                                       0x0

               The boot ROM code configures the quad SPI controller to default settings for the supported SPI or quad
               SPI flash memory.

               Related Information
               Quad SPI Flash Controller on page 16-1
               Refer to the Quad SPI Flash Controller chapter for more information regarding features and functionality.

           Quad SPI Controller Default Settings

      Table A-15: Quad SPI Controller Default Settings

                           Parameter                          Default Setting                   Register Value

           SPI baud rate                                   Divide by 4           The master mode baud rate divisor field
                                                                                 (bauddiv) of the quad SPI configuration
                                                                                 register (cfg) in the quad SPI controller
                                                                                 registers (qspiregs) = 1.

           Read opcode                                     CSEL = 0 or 1:        The read opcode in non-XIP mode field
                                                           Normal read           (rdopcode) in the device read instruc‐
                                                                                 tion register (devrd) = 0x3 (for normal
                                                           CSEL = 2 or 3: Fast   read) and 0xB (for fast read).
                                                           read

           Instruction type                                Single I/O (1 bit     The address transfer width field
                                                           wide)                 (addrwidth) and data transfer width
                                                                                 field (datawidth) of the devrd register =
                                                                                 0.

           Number of address bytes                         3 bytes               The number of address bytes field
                                                                                 (numaddrbytes) of the device size
                                                                                 register (devsz) = 2.
                                                                                 Note: Before a reset, you must
                                                                                       ensure that the QSPI flash
                                                                                       device is configured to 3 byte
                                                                                       address mode for the boot
                                                                                       ROM to function properly.




Altera Corporation                                                                                      Booting and Configuration

                                                                                                                 Send Feedback
<!-- no printed page (pdf 3490) -->
cv_5v4
2020.02.28                                                                          Quad SPI Flash Delay Configuration        A-23


                           Parameter                         Default Setting                       Register Value

             Delay in terms of qspi_ref_clkclock         The default setting in The clock delay for chip select deassert
             cycles for the length that the master       clock cycles must      (field nss in the quad SPI device delay
             mode chip select outputs are deasserted     equal 200 ns           register (delay)).
             between words when the clock phase is
             zero                                                                  Refer to delay[31:24] in the "Quad SPI
                                                                                   Flash Delay Configuration" table in the
                                                                                   "Quad SPI Flash Delay Configuration"
                                                                                   section for calculations.

             Delay in terms of qspi_ref_clk clock       The default setting is The clock delay for chip select deactiva‐
             cycles between one chip select being       0 clock cycles.        tion (field btwn in the delay register =
             deactivated and the activation of                                 0x0).
             another. This delay ensures a quiet
             period between the selection of two
             different slaves and requires the transmit
             FIFO to be empty

             Delay in terms of qspi_ref_clk clock         The default setting in   The clock delay for last transaction bit
             cycles between the last bit of the current clock cycles must          (field after in the delay register).
             transaction and the first bit of the next    equal 20 ns.
             transaction. If the clock phase is zero,                              Refer to delay[15:8] in the "Quad SPI
             the first bit of the next transaction refers                          Flash Delay Configuration" table in the
             to the cycle in which the chip select is                              "Quad SPI Flash Delay Configuration"
             deselected                                                            section for calculations.

             Added delay in terms of qspi_ref_clk The default setting in The clock delay of qspi_n_ss_out (field
             clock cycles between setting qspi_n_ss_ clock cycles must   init in the delay register).
             out low and first bit transfer          equal 20 ns.
                                                                         Refer to delay[7:0] in the "Quad SPI
                                                                         Flash Delay Configuration" table in the
                                                                         "Quad SPI Flash Delay Configuration"
                                                                         section for calculations.


             Quad SPI Flash Delay Configuration
                 The delay register in the quad SPI controller configures relative delay of the generation of the master
                 output signals. All timings are defined in cycles of qspi_ref_clk.




 Booting and Configuration                                                                                          Altera Corporation

         Send Feedback
<!-- no printed page (pdf 3491) -->
                                                                                                                                 cv_5v4
    A-24         Quad SPI Flash Delay Configuration                                                                           2020.02.28

                 The quad SPI flash memory must meet the following timing requirements:
                 • TSLCH: 20 ns
                   • TSLCH is used to calculate the init field (delay[7:0]) in the delay register. The init field
                     represents the delay in qspi_ref_clk clocks between pulling the device chip select
                     (qspi_n_ss_out) low and the first bit transfer.
                 • TCHSH: 20 ns
                   • TCHSH is used to calculate the after field (delay[15:8]) in the delay register. The after field
                      represents the delay in the qspi_ref_clk clocks between last bit of the current transaction and the
                      deassertion of the device chip select (qspi_n_ss_out).
                 • TSHSL: 200 ns
                   • TSHSL is used to calculate the nss field (delay[31:24]) in the delay register and is the delay in the
                      qspi_ref_clk clocks for the length that the master mode chip select outputs are deasserted
                      between transactions.
                 • Tqspi_ref_clk is the master reference clock/external clock, qspi_ref_clk.
                 The formulas to calculate the fields in the delay register are:
                 delay[7:0]= init = TSLCH/Tqspi_ref_clk

                 delay[15:8]= after = TCHSH/Tqspi_ref_clk

                 delay[31:24]= nss = (TSHSL - Tqspi_clk)/Tqspi_ref_clk


      Table A-16: Quad SPI Flash Delay Configuration

                                  Tqspi_ref_clk        Tqspi_clk                             Device Delay Register
           CSEL[1:0] Pin
              Value                   (ns)               (ns)            delay[7:0] (init)    delay[15:8] (after) delay[31:24] (nss)

           0                 20                   80                 1                        1                  6
           1                 10                   40                 2                        2                  16
           2–3               5                    20                 4                        4                  36


                 Read data capture delay is also configured when booting from QSPI. Depending on the CSEL pin settings,
                 the Boot ROM configures the delay field of the rddatacap register in the QSPI differently. When CSEL
                 Pins[1:0]=0x0 or 0x1, the Boot ROM leaves the delay field in the rddatacap register untouched. When
                 CSEL Pins[1:0]= 0x2 or 0x3, the boot ROM calibrates the interface by reading the QSPI signal for all
                 delay values of the rddatacap register. The Boot ROM analyzes all of the delay values that return a valid
                 signature and uses the delay value in the middle of the valid window as the value it programs into the
                 delay field of the rddatacap register.




Altera Corporation                                                                                          Booting and Configuration

                                                                                                                      Send Feedback
<!-- no printed page (pdf 3492) -->
cv_5v4
2020.02.28                                                                            Quad SPI Controller CSEL Settings       A-25

               Quad SPI Controller CSEL Settings

      Table A-17: Quad SPI Controller CSEL Pin Settings
                                                                        CSEL[1:0] Pin Value
                  Setting
                                           0(72)                    1                         2                           3
               osc1_clk (HPS1_    10–50 MHz               20–50 MHz               25–50 MHz                10–25 MHz
               CLK pin) range

               Device clock       osc1_clk/4,             osc1_clk/2, 25 MHz osc1_clk*1, 50 MHz osc1_clk*2,
               (qspi_clk)         12.5 MHz max            max                     max                      50 MHz max
               Controller clock   osc1_clk, 50 MHz        osc1_clk*2,             osc1_clk*4,              osc1_clk*8,
               (qspi_ref_clk)     max                     100 MHz max             200 MHz max              200 MHz max
               Controller baud 4                          4                       4                        4
               rate divisor (even
               numbers only)
               Flash read         READ                    READ                    READ_FAST                READ_FAST
               instruction (1
               dummy byte for
               READ_FAST)
                                  osc1_clk, 50 MHz        osc1_clk*8,             osc1_clk*8,              osc1_clk*16,
                mpu_clk
                                  max                     400 MHz max             400 MHz max              400 MHz max
               PLL modes          Bypassed                Locked                  Locked                   Locked


      Clock Select
                   The boot ROM reads the clock select values to determine what frequency has been selected for the CPU
                   clock and any interface clock during boot.
                   The clock select (CSEL) pins are asserted to select the speed of the HPS boot interface. If the FPGA is used
                   as the boot source, the CSEL pins are ignored. The CSEL values define the main PLL, l2_mp_clk and
                   l4_sp_clk. Based on the clock source and clock select settings, boot ROM configures the main PLL and
                   peripheral PLL parameters and the clock dividers for clocks derived from the PLLs.
                   Note: The terms CSEL and CLKSEL are used interchangeably in Intel documentation to refer to clock
                         select.
                   Note: At power-up or reset, when CSEL[1:0]=0x0 or BSEL[2:0] is configured to boot from FPGA, the
                         HPS PLLs are in bypass mode. Thus, HPS user clocks exported to the FPGA fabric run at osc1_clk
                         frequency.

      I/O Configuration
                   The flash devices needed for booting must be connected to specific I/Os. The Boot ROM configures these
                   I/Os depending on the flash device selected by boot select setting. To configure the I/Os, the boot ROM
                   performs pin muxing and pin configuration on these I/Os.
                   At power up, the dedicated I/O are in tri-state with a weak pull-up until the Boot ROM or preloader
                   configures the I/O. On cold reset, the boot ROM always configures the pin muxes and pin configurations.

        (72)
                Not applicable when on WARM reset.

 Booting and Configuration                                                                                         Altera Corporation

          Send Feedback
<!-- no printed page (pdf 3493) -->
                                                                                                                         cv_5v4
    A-26       L4 Watchdog 0 Timer                                                                                    2020.02.28

               On warm reset, the user has the capability to specify whether or not the boot ROM code configures the
               I/Os and pin muxes for boot pins after a warm reset. This configuration on warm reset is enabled by
               programming the ctrl register in the Boot ROM Code Register group of the System Manager.

      L4 Watchdog 0 Timer
               The boot ROM enables the L4 Watchdog 0 Timer early in the boot process.
               This watchdog is reserved for the boot ROM until the preloader indicates that it has started correctly and
               taken control of the exception vectors. The timeout is at least one second, depending on the clock select
               setting. Because the watchdog is reset just before the control passes to preloader, the preloader must reset
               the watchdog when it begins execution.
               The L4 watchdog 0 timer is reserved for boot ROM use. While booting, if a watchdog reset happens before
               software control passes to the preloader, the boot ROM code attempts to load the last valid preloader
               image, identified by the initswlastld register in the System Manager.
               If the watchdog reset happens after the preloader has started executing but before it writes a valid value to
               initswstate register, the boot ROM increments initswlastld and attempts to load that image. If the
               watchdog reset happens after the preloader writes a valid value to initswstate register, the boot ROM
               code attempts to load the image indicated by initswlastld register.

      Preloader
               The function of the preloader is user-defined. However, typical functions include:
               • Initializing the SDRAM interface
               • Configuring the HPS I/O pins
               • Initializing the interface that loads the next stage of software
               Initializing the SDRAM allows the preloader to load the next stage of the boot software (that might not fit
               in the 60 KB available in the on-chip RAM) into SDRAM. A typical next software stage is the open source
               boot loader, U-boot. The preloader is allowed to load the next boot software stage from any device
               available to the HPS. Typical sources include the same flash device that contains the preloader, a different
               flash device, or a communication interface such as an EMAC.


      U-Boot Loader
               The optional U-boot loader loads the operating system and passes software control to the operating
               system.


      Boot ROM Flow
               On a cold reset, the HPS boot process starts when CPU0 is released from reset (for example, on a power
               up) and executes code in the internal boot ROM at the reset exception address. The boot ROM code brings
               the SoC out of reset and into a known state. After boot ROM code is exited, control passes to the next
               stage of the boot software, referred to as the preloader. The preloader can be customized and is typically
               stored external to the HPS in a nonvolatile flash-based memory or in on-chip RAM within the FPGA.
               Beyond that, another boot layer can be executed before loading the operating system software.
               This section describes the software flow from reset until the boot ROM code passes software control to the
               preloader.




Altera Corporation                                                                                  Booting and Configuration

                                                                                                             Send Feedback
<!-- no printed page (pdf 3494) -->
cv_5v4
2020.02.28                                                                                                                                     Boot ROM Flow             A-27

              The following figure illustrates that the boot ROM code can perform a warm boot from on-chip RAM, a
              cold boot from the FPGA portion of the device, or a cold boot from flash memory.
      Figure A-10: BOOT ROM FLOW


                      Reset



                                    no
                     CPU 0?



                           yes

                     Warm Boot                     Cold Boot            no               Cold Boot from
                                         no
                    from On-Chip                     from                                Flash Memory
                        RAM?                        FPGA?


                                                         yes
                          yes
                                                                                             Valid
                                                                                                                     Fallback              Perform Post-
                                                                                           Preloader      no                          no
                                                 Execute Code                                                         Image                Mortem Dump
                                                                                            Image
                                                   in FPGA                                                           Found?
                                                                                            Found?
                                                                                                                          yes
                                                                                               yes
                       Valid                                                              Execute Second           Execute Fallback                             Jump to CPU1
                                         no                                                                                                 Wait for Reset        Boot Code
                     Preloader                    Load Preloader                         Stage Boot Loader              Image
                      Image?                  Image from Flash Memory



                          yes                        Valid
                                                                             Fallback
                                                   Preloader      no                         no      Perform Post-
                                                                              Image
                                                    Image                                            Mortem Dump
                                                                             Found?
                                                    Found?

                                                       yes                         yes

                     Execute Code              Execute Second           Execute Fallback
                   in On-Chip RAM             Stage Boot Loader              Image                Wait for Reset




              After a reset, the boot ROM code determines which CPU it is executing on. If it is executing on CPU 1,
              then control is passed to CPU1 and the boot ROM execution is complete. This event only happens if the
              user code releases CPU1 without resetting the exception vectors.
              If the boot ROM is executing on CPU0, it checks to see if an on-chip RAM boot is requested. An on-chip
              RAM boot can only occur on a warm reset. Warm boot from on-chip RAM has the highest priority to
              execute if the warmramgrp registers in the romcodegrp group in the system manager has been configured
              to support booting from on-chip RAM on a warm reset. If the enable register in the System Manager is
              set to 0xAE9EFEBC, then the boot ROM code will attempt to boot from on-chip RAM on a warm reset
              and the boot ROM will not configure boot I/Os, pin-muxes or clocks. The datastart and length registers
              in System Manager allow you to program the offset of the beginning of code and the length of the region



 Booting and Configuration                                                                                                                                   Altera Corporation

         Send Feedback
<!-- no printed page (pdf 3495) -->
                                                                                                                        cv_5v4
    A-28       Typical Preloader Boot Flow                                                                           2020.02.28

               of on-chip RAM for CRC validation. If the length register is clear, then boot ROM will not perform a
               CRC calculation on the on-chip RAM.
               If a valid preloader image cannot be found in the on-chip RAM, or the preloader in the on-chip RAM fails
               the CRC check, the boot ROM code attempts to load the last valid preloader image loaded from the flash
               memory, identified by the index field of the initial software last image loaded register (initswlastld) in
               the romcodegrp group in the system manager. If the image is invalid, boot ROM code attempts to load up
               to three subsequent images from flash memory. If a valid preloader image cannot be found in the on-chip
               RAM or flash memory, the boot ROM code checks the FPGA portion of the device for a fallback image.
               If the warm RAM boot has failed or if a cold reset has occurred, then the boot ROM reads the BSEL value
               in the bootinfo register of the System Manager. If the FPGA is selected as the boot source, then the boot
               ROM code attempts to execute code at address 0xC0000000 across the HPS-to-FPGA bridge (offset
               0x00000000 from bridge). No error conditions are generated if the FPGA does not initialize properly and
               the watchdog is not enabled for time-out. Instead, the boot ROM continues to wait until the FPGA is
               available.
               If the BSEL bits indicate a boot from external flash, then the boot ROM code attempts to load an image
               from a flash device into the on-chip RAM, verify and execute it. If the BSEL is invalid or the boot ROM
               code cannot find a valid image in the flash, then the boot ROM code checks if there is a fallback image in
               the FPGA. If there is, then the boot ROM executes the fallback image. If there is no fallback image then the
               boot ROM performs a post-mortem dump of information into the on-chip RAM and awaits a reset.
               Note: The acronyms BSEL and BOOTSEL are used interchangeably to define the boot select pins.


      Typical Preloader Boot Flow
               This section describes a typical software flow from the preloader entry point until the software passes
               control to the next stage boot software.




Altera Corporation                                                                                 Booting and Configuration

                                                                                                            Send Feedback
<!-- no printed page (pdf 3496) -->
cv_5v4
2020.02.28                                                                                  Typical Preloader Boot Flow      A-29

      Figure A-11: Typical Preloader Flow


                                    Preloader Entry
                                                                       Timer & UART Initialization

                              Low-Level Initialization
                                                                  SDRAM Interface Initialization (Include
                                                                    Calibration & PLL Configuration)
                     Ensure All HPS I/O Banks Are Frozen
                          by the Freeze Controller
                                                                                 Success? no
                     Assert Reset to Affected Peripherals/
                   Components during PLL Reconfiguration                              yes

                                                                   Next Stage Boot Device Initialization
                             Clock Reconfiguration

                                                                    Checking Boot Image’s Checksum
                      Initiate Scan Manager to Configure                      (Optional)
                                 the HPS I/O CSR

                     Configure Pin Multiplexing through                         Checksum no
                            the System Manager                                   Passed?

                                                                                      yes
                         Reset Deassertion through the
                                Reset Manager                   Copy the Next Stage Boot Image from the
                                                                  Next Stage Boot Device to the SDRAM
                      Thaw (Unfreeze) All HPS I/O Banks
                        through the Freeze Controller                Write Magic Value to the Initial
                                                                        Software State Register
                           L3/L4 Interconnect Configuration
                                                                        Pass Control to Next Boot           Error Handler
                                                                        Stage Software in SDRAM


              Low-level initialization steps include reconfiguring or disabling the L4 watchdog 0 timer, invalidating the
              instruction cache and branch predictor, remapping the on-chip RAM to the lowest memory region, and
              setting up the data area.
              Upon entering the preloader, the L4 watchdog 0 timer is active. The preloader can disable, reconfigure, or
              leave the watchdog timer unchanged. Once enabled after reset, the watchdog timer cannot be disabled,
              only paused.
              The instruction cache and branch predictor, which were previously enabled by the boot ROM code, need
              to be invalidated.

 Booting and Configuration                                                                                         Altera Corporation

         Send Feedback
<!-- no printed page (pdf 3497) -->
                                                                                                                        cv_5v4
    A-30       Typical Preloader Boot Flow                                                                           2020.02.28

               The preloader needs to remap the exception vector table because the exception vectors are still pointing to
               the exception handler in the boot ROM when the preloader starts executing. By setting the L3 intercon‐
               nect remap bit 0 to high, the on-chip RAM mirrors to the lowest region of the memory map. After this
               remap, the exception vectors will use the exception handlers in the preloader image.
               The figure below shows the memory map before and after remap.
      Figure A-12: Remapping the On-Chip RAM


                                      Boot ROM                          Preloader
                                                 0xFFFF_FFFF                       0xFFFF_FFFF
                                     On-Chip RAM                       On-Chip RAM
                                                 0xFFFF_0000                       0xFFFF_0000
                                          ...                               ...
                                                 0xFFFD_FFFF                       0xFFFD_FFFF
                                     On-Chip ROM                       On-Chip ROM
                                                 0xFFFD_0000                       0xFFFD_0000
                                          ...                               ...
                                                 0xBFFF_FFFF                       0xBFFF_FFFF
                                       SDRAM                             SDRAM
                                                 0x0010_0000                       0x0010_0000
                                       Unused                            Unused
                                                 0x0001_0000                       0x0001_0000
                                      Boot ROM                         On-Chip RAM
                                                 0x0                               0x0
                                        Before                            After

               The preloader can reconfigure all HPS clocks. During clock reconfiguration, the preloader asserts reset to
               the peripherals in the HPS affected by the clock changes.
               The preloader configures HPS I/O pins through the scan manager and pin multiplexing through the
               system manager. The preloader initiates the freeze controller in the scan manager to freeze all the I/O pins
               and put them in a safe state during I/O configuration and pin multiplexing.
               The SDRAM goes through full initialization for cold boot or a partial initialization for warm boot. For full
               initialization, the preloader configures the SDRAM PLL before releasing the SDRAM interface from reset.
               SDRAM calibration adjusts I/O delays and FIFO settings to compensate for any board skew or
               impairment in the board, FPGA portion of the device, or memory device. For partial initialization,
               SDRAM PLL configuration and SDRAM calibration is not necessary.
               The preloader looks for a valid next stage boot image in the next stage boot device by checking the boot
               image validation data and checksum in the mirror image. Once validated, the preloader copies the next
               stage boot image from the next stage boot device to the SDRAM.
               Before software passes control to the next stage boot software, the preloader can write a valid value
               (0x49535756) to be read by the preloader in the initswstate register under the romcodegrp group in the
               system manager. This value indicates that there is a valid boot image in the on-chip RAM. The initisw-
               lastld register holds the index of the last preloader software image loaded by the Boot ROM from the
               boot device. When a warm reset occurs, the Boot ROM will load the image indicated by the
               initswlastld register if the BSEL value is the same as the last boot.




Altera Corporation                                                                                 Booting and Configuration

                                                                                                            Send Feedback
<!-- no printed page (pdf 3498) -->
cv_5v4
2020.02.28                                                                   HPS State on Entry to the Preloader     A-31

      HPS State on Entry to the Preloader
              When the boot ROM code is ready to pass control to the preloader, the processor (CPU0) is in the
              following state:
              •   Instruction cache is enabled
              •   Branch predictor is enabled
              •   Data cache is disabled
              •   MMU is disabled
              •   Floating point unit is enabled
              •   NEON vector unit is enabled
              •   Processor is in Arm secure supervisor mode
              The boot ROM code sets the Arm Cortex-A9 MPCore registers to the following values:
              • r0—contains the pointer to the shared memory block, which is used to pass information from the boot
                ROM code to the preloader. The shared memory block is located in the top 4 KB of on-chip RAM.
              • r1—contains the length of the shared memory.
              • r2—unused and set to 0x0.
              • r3—reserved.
              All other MPCore registers are undefined.
              Note: When booting CPU0 using the FPGA boot, or when booting CPU1 using any boot source, all
                    MPCore registers, caches, the MMU, the floating point unit, and the NEON vector unit are
                    undefined. HPS subsystems and the PLLs are undefined.
              When the boot ROM code passes control to the preloader, the following conditions also exist:
              • The boot ROM is still mapped to address 0x0.
              • The L4 watchdog 0 timer is active and has been toggled.
              The boot ROM also saves the state of the reset cause in the stat register of the Reset Manager and this
              information is available for the preloader to read.

      Shared Memory
              The shared memory contains information that the boot ROM code passes to the preloader. The boot ROM
              code passes the location of shared memory to the preloader in register r0, as described in the HPS State on
              Entry to Preloader section.
              The shared memory holds the last value of the stat register in the Reset Manager Module and a version
              number that is passed by the boot ROM. The value of the stat register in shared memory is only valid if
              the version number passed by the boot ROM is 0x00000000. The table below shows where the stat
              register value and version number reside in the shared memory as an offset from the address stored in
              register r0.




 Booting and Configuration                                                                                 Altera Corporation

         Send Feedback
<!-- no printed page (pdf 3499) -->
                                                                                                                          cv_5v4
    A-32       Loading the Preloader Image                                                                             2020.02.28

      Table A-18: Shared Memory Locations
           Shared Memory Content                   Address Location                        Description
           Version Number                r0 + 0x0008                     The stat register value in shared memory is
                                                                         only valid if the value of this shared
                                                                         memory location is 0x00000000.
           stat Register                 r0 + 0x0038                     This location holds the last value the boot
                                                                         ROM writes to the stat register in the
                                                                         Reset Manager before it is erased.


      Loading the Preloader Image
               The boot ROM code loads the image from flash memory into the on-chip RAM and passes control to the
               preloader. The boot ROM code checks for a valid image by verifying the header and cyclic redundancy
               check (CRC) in the preloader image.
               The boot ROM code checks the header for the following information:
               • Validation word—validates the preloader image. The validation word has a fixed value of 0x31305341.
               • Version—indicates the header version.
               • Program length—the total length of the image (in 32-bit words) from offset 0x0 to the end of code area,
                 including exception vectors and CRC.
               • Checksum—a checksum of all the bytes in the header, from offset 0x40 to 0x49.
               The preloader image has a maximum size of 60 KB. This size is limited by the on-chip RAM size of 64 KB,
               where 4 KB is reserved as a workspace for the boot ROM data and stack. The preloader can use this 4 KB
               region (for its stack and data, for example) after the boot ROM code passes control to the preloader. This
               4 KB region is overwritten by the boot ROM code on a subsequent reset. The following figure shows the
               preloader image layout in the on-chip RAM after being loaded from the boot ROM.
      Figure A-13: Preloader Image Layout

                      0xFFFFFFFF
                                                                                                          0x4C
                                             Reserved at Reset                        Checksum
                                                                                                          0x4A
                      0xFFFFF000                                                    Spare (0x0000)
                                               Spare/Unused                                               0x48
                                                    CRC                            Program Length
                                                                                                          0x46
                                                                                        Flags
                                             User-Defined Code                                            0x45
                                                                                       Version
                       0xFFFF0050                                                                         0x44
                                                 Entry Point                       Validation Word
                      0xFFFF004C                                                                          0x40
                                                  Header
                       0xFFFF0040
                                               Exception Vectors
                       0xFFFF0000



Altera Corporation                                                                                Booting and Configuration

                                                                                                           Send Feedback
<!-- no printed page (pdf 3500) -->
cv_5v4
2020.02.28                                                                                          FPGA Configuration      A-33

              Exception vectors—Exception vectors are located at the start of the on-chip RAM. Typically, the second-
              stage boot loader remaps the lowest region of the memory map to the on-chip RAM (from the boot ROM)
              to create easier access to the exception vectors.
              Header—contains information such as validation word, version, flags, program length, and checksum for
              the boot ROM code to validate the preloader boot loader image before passing control to the second-stage
              boot loader.
              Entry point—After the boot ROM code validates the header, the boot ROM code jumps to this address.
              User-defined code—typically contains the program code of the preloader.
              CRC—contains a CRC of data from address 0xFFFF0000 to 0xFFFF0000+(Program Length*4)–0x0004.
              The polynomial used to validate the preloader image is:
              x 32 + x 26 + x 23 + x 22 + x 16 + x 12 + x 11 + x 10 + x 8 + x 7 + x 5 + x 4 + x 2 + x + 1
              There is no reflection of the bits. The initial value of the remainder is 0xFFFFFFFF and the final value is
              XORed with 0xFFFFFFFF.
              Reserved at reset—the top 4 KB is reserved for the boot ROM code after a reset. The boot ROM code uses
              this area for internal structures, workspace, and post-mortem dump. This area includes the shared
              memory where the boot ROM code passes information to the preloader.


      FPGA Configuration
              You can configure the FPGA portion of the SoC device with non-HPS sources or by utilizing the HPS.
              When the HPS handles the initial FPGA configuration, software executing on the HPS writes the configu‐
              ration image to the FPGA Manager in the HPS. Software can control the configuration process and
              monitor the FPGA status by accessing the control and status register (CSR) interface in the FPGA
              Manager.

              Related Information
              • FPGA Manager on page 5-1
                For more information regarding programming the FPGA through the HPS, refer to the FPGA Manager
                chapter.
              • Configuration, Design Security, and Remote System Upgrades in Cyclone V Devices

      Full Configuration
              The HPS uses the FPGA manager to configure the FPGA portion of the device. The following sequence
              suggests one way for software to perform a full configuration:
              • CONF_DONE = 1 and nSTATUS = 1 indicates successful configuration.
              • CONF_DONE = 0 or nSTATUS = 0 indicates unsuccessful configuration. Complete steps 12 and 13, then go
                back and repeat steps 3 to 10 to reload the configuration image.
              • If DCLK is unused, write a value of 4 to the DCLK count register (dclkcnt).
              • If DCLK is used, write a value of 20,480 (0x5000) to the dclkcnt register.




 Booting and Configuration                                                                                        Altera Corporation

         Send Feedback
<!-- no printed page (pdf 3501) -->
                                                                                                                           cv_5v4
    A-34       Partial Reconfiguration                                                                                  2020.02.28

               If the HPS resets in the middle of a normal configuration data transfer before entering user mode, software
               can assume that the configuration is unsuccessful. After the HPS resets, software must repeat the steps for
               full configuration.
               1. Set the cdratio and cfgwdth bits of the ctrl register in the FPGA manager registers (fpgamgrregs) to
                  match the characteristics of the configuration image. These settings are dependent on the MSEL pins
                  input.
               2. Set the nce bit of the ctrl register to 0 to enable HPS configuration.
               3. Set the en bit of the ctrl register to 1 to give the FPGA manager control of the configuration input
                  signals.
               4. Set the nconfigpull bit of the ctrl register to 1 to pull down the nCONFIG pin and put the FPGA
                  portion of the device into the reset phase.
               5. Poll the mode bit of the stat register and wait until the FPGA enters the reset phase.
               6. Set the nconfigpull bit of the ctrl register to 0 to release the FPGA from reset.
               7. Read the mode bit of the stat register and wait until the FPGA enters the configuration phase.
               8. Clear the interrupt bit of nSTATUS (ns) in the gpio interrupt register ( fpgamgr-
                  regs.mon.gpio_porta_eoi).
               9. Set the axicfgen bit of the ctrl register to 1 to enable sending configuration data to the FPGA.
               10.Write the configuration image to the configuration data register (data) in the FPGA manager module
                  configuration data registers (fpgamgrdata). You can also choose to use a DMA controller to transfer
                  the configuration image from a peripheral device to the FPGA manager.
               11.Use the fpgamgrregs.mon.gpio_ext_porta registers to monitor the CONF_DONE (cd) and nSTATUS
                  (ns) bits.
               12.Set the axicfgen bit of the ctrl register to 0 to disable configuration data on AXI slave.
               13.Clear any previous DONE status by writing a 1 to the dcntdone bit of the DCLK status register
                  (dclkstat) to clear the completed status flag.
               14.Send the DCLKs required by the FPGA to enter the initialization phase.
               15.Poll the dcntdone bit of the DCLK status register (dclkstat) until it changes to 1, which indicates that
                  all the DCLKs have been sent.
               16.Write a 1 to the dcntdone bit of the DCLK status register to clear the completed status flag.
               17.Read the mode bit of the stat register to wait for the FPGA to enter user mode.
               18.Set the en bit of the ctrl register to 0 to allow the external pins to drive the configuration input signals.

      Partial Reconfiguration
               Partial reconfiguration allows you to reconfigure part of the device while other sections remain running.
               The HPS performs partial reconfiguration while the FPGA portion of the device is in user mode. The
               following sequence suggests one way for software to perform a partial configuration:
               • If PR_READY=1, continue to step 7.
               • If PR_READY is 0, then go back and repeat step 5. Note that a minimum of 16 DCLK pulses are required.




Altera Corporation                                                                                    Booting and Configuration

                                                                                                               Send Feedback
<!-- no printed page (pdf 3502) -->
cv_5v4
2020.02.28                                                                                 Partial Reconfiguration     A-35

              If the HPS resets in the middle of a partial reconfiguration, software can assume that the configuration is
              unsuccessful. After an HPS warm reset, software must repeat the steps for partial configuration. After an
              HPS cold reset, software must repeat the steps for Full Configuration on page 31-33.
              1. Read the mode bit of the stat register in fpgamgrregs to ensure that the FPGA is in user mode.
              2. Set the cdratio bit of the ctrl register to match the characteristics of the partial reconfiguration image
                 and set the cfgwdth bit of the ctrl register to 0 for 16-bit configuration data width.
              3. Set the en bit of the ctrl register to 1 to give the FPGA manager control of the configuration input
                 signals.
              4. Set the prreq bit of the ctrl register to 1 to assert PR_REQUEST.
              5. Write a value of 1 to the dclkcnt register to generate DCLK pulses for one clock cycle.
              6. Poll the fpgamgrregs.mon registers to observe the PR_READY (prr) bit.
              7. Write a value of 3 to the dclkcnt register to generate DCLK pulses for three clock cycles.
              8. Set the axicfgen bit of the ctrl register to 1 to enable sending configuration data to the FPGA.
              9. Write the partial reconfiguration image to the data register in the FPGA manager fpgamgrdata
                 registers. You can also choose to use a DMA to transfer the configuration image from a peripheral
                 device to the FPGA manager.
              10.Poll the fpgamgrregs.mon registers to observe the PR_DONE (prd), PR_READY (prr), PR_ERROR (pre),
                 and CRC_ERROR (crc) bits until the bits match one of the completion statuses shown in Table A–12.
              11.Set the axicfgen bit of the ctrl register to 0 to disable sending configuration data to the FPGA.
              12.Set the prreq bit of the ctrl register to 0 to deassert PR_REQUEST.
              13.Write a value of 128 to the dclkcnt register to generate DCLK pulses for 128 clock cycles.
              14.Poll the dcntdone bit of the dclkstat register until it changes to 1, which indicates that all the DCLKs
                 have been sent.
              15.Write a 1 to the dcntdone bit of the dclkstat register to clear the completed status flag.
              16.Poll the fpgamgrregs.mon registers to observe the PR_DONE (prd), PR_READY (prr), PR_ERROR (pre),
                 and CRC_ERROR (crc) bits. When all bits are set to 0, the FPGA is ready for the next transaction.
              17.Set the en bit of the ctrl register to 0 to allow the external pins to drive the configuration input signals.

              Related Information
              • Full Configuration on page 31-33
              • FPGA Manager on page 5-1
                For more information regarding programming the FPGA through the HPS, refer to the FPGA Manager
                chapter.




 Booting and Configuration                                                                                   Altera Corporation

         Send Feedback
