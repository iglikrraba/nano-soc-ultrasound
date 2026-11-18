<!-- source: cv_5v4.pdf | pdf pages 3126-3147 | printed pages 23-1 to 23-22 | revision 5v4 (2020.02.28, Quartus Prime 20.1) -->
<!-- cite as: chapter file + printed page, never the PDF page -->

# 23. General-Purpose I/O Interface

<!-- no printed page (pdf 3126) -->
        2020.02.28
                                                                                  General-Purpose I/O Interface
                                                                                                                                                                         23
       cv_5v4                       Subscribe                 Send Feedback


                The hard processor system (HPS) provides three general-purpose I/O (GPIO) interface modules. The
                GPIO modules are instances of the Synopsys DesignWare APB General Purpose Programming I/O
                (DW_apb_gpio) peripheral.† (64)


    Features of the GPIO Interface
                The GPIO interface offers the following features:
                • Supports digital debounce
                • Configurable interrupt mode
                • Supports up to 67 I/O pins and 14 input-only pins




      (64)
             Portions © 2017 Synopsys, Inc. Used with permission. All rights reserved. Synopsys & DesignWare are
             registered trademarks of Synopsys, Inc. All documentation is provided "as is" and without any warranty.
             Synopsys expressly disclaims any and all warranties, express, implied, or otherwise, including the implied
             warranties of merchantability, fitness for a particular purpose, and non-infringement, and any warranties
             arising out of a course of dealing or usage of trade.
             †Paragraphs marked with the dagger (†) symbol are Synopsys Proprietary. Used with permission.

     Intel Corporation. All rights reserved. Intel, the Intel logo, Altera, Arria, Cyclone, Enpirion, MAX, Nios, Quartus and Stratix words and logos are trademarks of
     Intel Corporation or its subsidiaries in the U.S. and/or other countries. Intel warrants performance of its FPGA and semiconductor products to current                 ISO
     specifications in accordance with Intel's standard warranty, but reserves the right to make changes to any products and services at any time without notice.        9001:2015
     Intel assumes no responsibility or liability arising out of the application or use of any information, product, or service described herein except as expressly     Registered
     agreed to in writing by Intel. Intel customers are advised to obtain the latest version of device specifications before relying on any published information
     and before placing orders for products or services.
     *Other names and brands may be claimed as the property of others.

www.altera.com
101 Innovation Drive, San Jose, CA 95134
<!-- p.23-2 (pdf 3127) -->
                                                                                                                                       cv_5v4
    23-2       GPIO Interface Block Diagram and System Integration                                                                  2020.02.28



      GPIO Interface Block Diagram and System Integration
               The figure below shows a block diagram of the GPIO interface. The following table shows a pin table of the
               GPIO interface:
      Figure 23-1: Cyclone V SoC GPIO


                            Reset      gpio_rst_n[n]             GPIO Interface
                           Manager
                                                                                         gpio_intr_in   Cortex A9 Subsystem
                                                                           Interrupt &
                                                                                                        Core Generic Interrupt
                                         clk                                 Control
                            Clock                                                                             Controller
                           Manager

                                                                            Register
                                        GPIO[28:0]         GPIO 0            Block
                              I/O       GPIO[57:29]
                                                           GPIO 1
                                        GPIO[66:58]
                                                           GPIO 2             Slave
                                                                            Interface
                                     HLGPI[13:0]
                                                       L4 Peripheral Bus


      Table 23-1: GPIO Interface pin table
                         Pin Name                        Mapped to GPIO Signal                               Comments
                                                                Name
           GPIO [28:0]                                 GPIO 0 [28:0]                     Input / Output
           GPIO [57:29]                                GPIO 1 [28:0]                     Input / Output
           GPIO [66:58]                                GPIO 2 [8:0]                      Input / Output
           HLGPI [13:0]                                GPIO 2 [26:13]                    Input only


               Related Information
               http://www.altera.com/literature/hb/cyclone-v/cv_52005.pdf
               For more information on I/O banks locations on device, refer to Cyclone V I/O Features.


      Functional Description of the GPIO Interface
      Debounce Operation
               The GPIO modules provided in the HPS include optional debounce capabilities. The external signal can be
               debounced to remove any spurious glitches that are less than one period of the external debouncing clock,
               gpio_db_clk. †




Altera Corporation                                                                                            General-Purpose I/O Interface

                                                                                                                            Send Feedback
<!-- p.23-3 (pdf 3128) -->
cv_5v4
2020.02.28                                                                                                   Pin Directions         23-3

                 When input signals are debounced using the gpio_db_clk debounce clock, the signals must be active for
                 a minimum of two cycles of the debounce clock to guarantee that they are registered. Any input pulse
                 widths less than a debounce clock period are filtered out. If the input signal pulse width is between one
                 and two debounce clock widths, it may or may not be filtered out, depending on its phase relationship to
                 the debounce clock. If the input pulse spans two rising edges of the debounce clock, it is registered. If it
                 spans only one rising edge, it is not registered. †
                 The figure below shows a timing diagram of the debounce circuitry for both cases: a bounced input signal,
                 and later, a propagated input signal.
      Figure 23-2: Debounce Timing With Asynchronous Reset Flip-Flops


               gpio_db_clk

             gpio_ext_porta

               gpio_intr_in
                                                                                                      Because the signal is
                                                                                                      registered, it generates
                                                                                                      the interrupt signal. Interrupt
                                 The signal is not registered       This signal is registered because                          Cleared
                                 because it does not meet the       it meets the debounce clock’s 2-cycle
                                 debounce clock’s 2-cycle           requirements
                                 requirement.


                 Note: Enabling the debounce circuitry increases interrupt latency by two clock cycles of the debounce
                       clock.

      Pin Directions
                 The pins GPIO0 through GPIO66 can be configured to be either input or output signals. The pins HLGPI0
                 through HLGPI13 share pins with the HPS DDR controller and are input-only signals.

      Taking the GPIO Interface Out of Reset
                 When a cold or warm reset is issued in the HPS, the reset manager resets this module and holds it in reset
                 until software releases it.
                 After the Cortex-A9 MPCore CPU boots, it can deassert the reset signal by clearing the appropriate bits in
                 the reset manager's corresponding reset register. For details about reset registers, refer to "Module Reset
                 Signals".

      GPIO Pin State During Reset
                 Ensure you understand the state of the GPIO during a warm or cold reset.
                 Cold reset: HPS I/O are in tri-state with a weak pull-up. The pin multiplexer and the GPIO/LoanIO
                 multiplexer are in the default state meaning they are set to their reset value. You can find the default, reset
                 value in the registers of the Pin Mux Control Group.
                 Warm reset: HPS I/O retain their configuration. The pin multiplexer and GPIO/LoanIO Multiplexer do
                 not change configuration during warm reset meaning they are not reset to the default, reset value but
                 maintain the current settings. For example, the pin multiplexer determines which signals go to the pins.

 General-Purpose I/O Interface                                                                                          Altera Corporation

         Send Feedback
<!-- p.23-4 (pdf 3129) -->
                                                                                                                       cv_5v4
    23-4       GPIO Interface Programming Model                                                                     2020.02.28

               Thus, if a pin multiplexer is set to be a GPIO it remains as a GPIO after warm reset. And when warm reset
               is triggered, the GPIO block is reset and the GPIO data direction register (gpio_swporta_ddr) is reset to
               0x0 which is input, meaning the HPS I/O are inputs. In summary, a warm reset retains the pin multiplexer
               configuration but not the direction and output level which is controlled by the GPIO block. This block is
               reset under warm reset.


      GPIO Interface Programming Model
               Debounce capability for each of the input signals can be enabled or disabled under software control by
               setting the corresponding bits in the gpio_debounce register, accordingly. The debounce clock must be
               stable and operational before the debounce capability is enabled.
               Under software control, the direction of the external I/O pad is controlled by a write to the
               gpio_swportx_ddr register. When configured as input mode, reading gpio_ext_porta would read the
               values on the signal of the external I/O pad. When configured as output mode, the data written to the
               gpio_swporta_dr register drives the output buffer of the I/O pad. The same pins are shared for both input
               and output modes, so they cannot be configured as input and output modes at the same time. †


      General-Purpose I/O Interface Address Map and Register Definitions
               The address map and register definitions for the GPIO consist of the following regions:
               • GPIO Module 0
               • GPIO Module 1
               • GPIO Module 2
               Related Information
               • Introduction to the Hard Processor System on page 2-1
                 For more information, refer to Introduction to the Hard Processor System chapter.
               • https://www.intel.com/content/www/us/en/programmable/hps/cyclone-v/hps.html

      GPIO Module Address Map
               Registers in the GPIO module


                                Module Instance                                       Base Address
           gpio0                                                  0xFF708000

           gpio1                                                  0xFF709000

           gpio2                                                  0xFF70A000


           GPIO Module

                     Register               Offset   Width Acces    Reset Value                 Description
                                                             s
           gpio_swporta_dr on                 0x0     32     RW         0x0        Port A Data Register
           page 23-5




Altera Corporation                                                                             General-Purpose I/O Interface

                                                                                                           Send Feedback
<!-- p.23-5 (pdf 3130) -->
cv_5v4
2020.02.28                                                                                   gpio_swporta_dr         23-5

                     Register            Offset    Width Acces      Reset Value                Description
                                                           s
             gpio_swporta_ddr on          0x4        32      RW         0x0       Port A Data Direction Register
             page 23-6

             gpio_inten on page           0x30       32      RW         0x0       Interrupt Enable Register
             23-7

             gpio_intmask on page         0x34       32      RW         0x0       Interrupt Mask Register
             23-8

             gpio_inttype_level on        0x38       32      RW         0x0       Interrupt Level Register
             page 23-9

             gpio_int_polarity on         0x3C       32      RW         0x0       Interrupt Polarity Register
             page 23-10

             gpio_intstatus on            0x40       32      RO         0x0       Interrupt Status Register
             page 23-11

             gpio_raw_intstatus on        0x44       32      RO         0x0       Raw Interrupt Status Register
             page 23-12

             gpio_debounce on page        0x48       32      RW         0x0       Debounce Enable Register
             23-13

             gpio_porta_eoi on            0x4C       32      WO         0x0       Clear Interrupt Register
             page 23-14

             gpio_ext_porta on            0x50       32      RO         0x0       External Port A Register
             page 23-15

             gpio_ls_sync on page         0x60       32      RW         0x0       Synchronization Level Register
             23-16

             gpio_id_code on page         0x64       32      RO         0x0       ID Code Register
             23-17

             gpio_ver_id_code on          0x6C       32      RO    0x3230382A     GPIO Version Register
             page 23-17

             gpio_config_reg2 on          0x70       32      RO      0x39CFC      Configuration Register 2
             page 23-18

             gpio_config_reg1 on          0x74       32      RO      0x1FF0F2     Configuration Register 1
             page 23-20


      gpio_swporta_dr
                This GPIO Data register is used to output data on the GPIO signals. Check the GPIO chapter in the
                handbook for details on how GPIO2 is implemented.


                Module Instance                   Base Address                          Register Address
             gpio0                      0xFF708000                      0xFF708000

             gpio1                      0xFF709000                      0xFF709000

             gpio2                      0xFF70A000                      0xFF70A000


 General-Purpose I/O Interface                                                                             Altera Corporation

         Send Feedback
<!-- p.23-6 (pdf 3131) -->
                                                                                                                               cv_5v4
    23-6        gpio_swporta_ddr                                                                                            2020.02.28

                Offset: 0x0
                Access: RW
                Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                           software or hardware. Any area of the memory map that is not explicitly defined as a register
                           space or accessible memory is considered reserved.

                                                                Bit Fields

        31       30      29      28     27   26     25     24         23       22       21   20   19       18         17      16

              Reserved                                                     gpio_swporta_dr
                                                                               RW 0x0

        15       14      13      12     11   10      9      8          7        6       5    4    3         2         1       0

                                                         gpio_swporta_dr
                                                                RW 0x0



             gpio_swporta_dr Fields

        Bit                   Name                                     Description                              Access     Reset
       28:0     gpio_swporta_dr              Values written to this register are output on the I/O               RW         0x0
                                             signals of the GPIO Data Register, if the corresponding
                                             data direction bits for GPIO Data Direction Field are
                                             set to Output mode. The value read back is equal to the
                                             last value written to this register. Note that only
                                             bits[26:0] are implemented for gpio2.


      gpio_swporta_ddr
                This register establishes the direction of each corresponding GPIO Data Field Bit. Check the GPIO chapter
                in the handbook for details on how GPIO2 is implemented.


                      Module Instance                                 Base Address                         Register Address
             gpio0                                  0xFF708000                                    0xFF708004

             gpio1                                  0xFF709000                                    0xFF709004

             gpio2                                  0xFF70A000                                    0xFF70A004


                Offset: 0x4
                Access: RW
                Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                           software or hardware. Any area of the memory map that is not explicitly defined as a register
                           space or accessible memory is considered reserved.




Altera Corporation                                                                                     General-Purpose I/O Interface

                                                                                                                   Send Feedback
<!-- p.23-7 (pdf 3132) -->
cv_5v4
2020.02.28                                                                                                      gpio_inten        23-7

                                                                     Bit Fields

             31         30      29      28   27     26      25      24       23        22       21    20   19    18         17     16

                   Reserved                                                       gpio_swporta_ddr
                                                                                       RW 0x0

             15         14      13      12   11     10       9       8        7        6        5     4    3     2          1      0

                                                                 gpio_swporta_ddr
                                                                     RW 0x0



             gpio_swporta_ddr Fields

             Bit                     Name                                     Description                             Access     Reset
         28:0         gpio_swporta_ddr             Values written to this register independently control               RW         0x0
                                                   the direction of the corresponding data bit in the Port
                                                   A Data Register. Note that only bits[26:0] are
                                                   implemented for gpio2.

                                                          Value                         Description
                                                    0x0              Input Direction
                                                    0x1              Output Direction



      gpio_inten
                   The Interrupt enable register allows interrupts for each bit of the Port A data register.


                        Module Instance                                    Base Address                         Register Address
             gpio0                                        0xFF708000                                       0xFF708030

             gpio1                                        0xFF709000                                       0xFF709030

             gpio2                                        0xFF70A000                                       0xFF70A030


                   Offset: 0x30
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.




 General-Purpose I/O Interface                                                                                          Altera Corporation

         Send Feedback
<!-- p.23-8 (pdf 3133) -->
                                                                                                                                 cv_5v4
    23-8           gpio_intmask                                                                                               2020.02.28

                                                                  Bit Fields

            31         30      29      28   27   26       25      24      23     22       21   20   19       18         17     16

                  Reserved                                                     gpio_inten
                                                                                 RW 0x0

            15         14      13      12   11   10       9       8        7     6        5    4    3         2         1      0

                                                                 gpio_inten
                                                                   RW 0x0



            gpio_inten Fields

            Bit                     Name                                   Description                            Access     Reset
           28:0      gpio_inten                  Allows each bit of Port A Data Register to be                     RW         0x0
                                                 configured for interrupt capability. Interrupts are
                                                 disabled on the corresponding bits of Port A Data
                                                 Register if the corresponding data direction register is
                                                 set to Output. Note that only bits[26:0] are
                                                 implemented for gpio2.

                                                      Value                     Description
                                                 0x0           Disable Interrupt on Port A
                                                 0x1           Enable Interrupt on Port A



      gpio_intmask
                  Controls which pins cause interrupts on Port A Data Register inputs.


                       Module Instance                                  Base Address                        Register Address
            gpio0                                       0xFF708000                                  0xFF708034

            gpio1                                       0xFF709000                                  0xFF709034

            gpio2                                       0xFF70A000                                  0xFF70A034


                  Offset: 0x34
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.




Altera Corporation                                                                                      General-Purpose I/O Interface

                                                                                                                     Send Feedback
<!-- p.23-9 (pdf 3134) -->
cv_5v4
2020.02.28                                                                                              gpio_inttype_level       23-9

                                                                     Bit Fields

             31         30      29      28   27     26       25      24      23      22       21   20    19     18         17     16

                   Reserved                                                       gpio_intmask
                                                                                     RW 0x0

             15         14      13      12   11     10       9       8        7      6        5    4     3      2          1      0

                                                                   gpio_intmask
                                                                      RW 0x0



             gpio_intmask Fields

             Bit                     Name                                     Description                            Access     Reset
         28:0         gpio_intmask                 Controls whether an interrupt on Port A Data                       RW         0x0
                                                   Register can generate an interrupt to the interrupt
                                                   controller by not masking it. The unmasked status can
                                                   be read as well as the resultant status after masking.
                                                   Note that only bits[26:0] are implemented for gpio2.

                                                         Value                      Description
                                                    0x0           Interrupt bits are unmasked
                                                    0x1           Mask Interrupt



      gpio_inttype_level
                   The interrupt level register defines the type of interrupt (edge or level).


                        Module Instance                                    Base Address                       Register Address
             gpio0                                         0xFF708000                                   0xFF708038

             gpio1                                         0xFF709000                                   0xFF709038

             gpio2                                         0xFF70A000                                   0xFF70A038


                   Offset: 0x38
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.




 General-Purpose I/O Interface                                                                                         Altera Corporation

         Send Feedback
<!-- p.23-10 (pdf 3135) -->
                                                                                                                                      cv_5v4
    23-10          gpio_int_polarity                                                                                               2020.02.28

                                                                  Bit Fields

            31         30      29      28   27   26      25      24       23     22       21        20   19       18         17     16

                  Reserved                                                 gpio_inttype_level
                                                                                RW 0x0

            15         14      13      12   11   10      9        8        7      6        5        4    3         2         1      0

                                                             gpio_inttype_level
                                                                   RW 0x0



            gpio_inttype_level Fields

            Bit                     Name                                   Description                                 Access     Reset
         28:0         gpio_inttype_level         This field controls the type of interrupt that can occur               RW         0x0
                                                 on the Port A Data Register. Note that only bits[26:0]
                                                 are implemented for gpio2.

                                                       Value                          Description
                                                 0x0                  Level-sensitive
                                                 0x1                  Edge-sensitive



      gpio_int_polarity
                  Controls the Polarity of Interrupts that can occur on inputs of Port A Data Register


                        Module Instance                                 Base Address                             Register Address
            gpio0                                      0xFF708000                                        0xFF70803C

            gpio1                                      0xFF709000                                        0xFF70903C

            gpio2                                      0xFF70A000                                        0xFF70A03C


                  Offset: 0x3C
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.




Altera Corporation                                                                                           General-Purpose I/O Interface

                                                                                                                          Send Feedback
<!-- p.23-11 (pdf 3136) -->
cv_5v4
2020.02.28                                                                                                    gpio_intstatus      23-11

                                                                      Bit Fields

             31         30      29      28   27     26      25       24       23     22       21    20   19       18         17     16

                   Reserved                                                    gpio_int_polarity
                                                                                     RW 0x0

             15         14      13      12   11     10      9        8         7     6        5     4    3        2          1      0

                                                                 gpio_int_polarity
                                                                      RW 0x0



             gpio_int_polarity Fields

             Bit                     Name                                      Description                             Access     Reset
         28:0         gpio_int_polarity            Controls the polarity of edge or level sensitivity that              RW         0x0
                                                   can occur on input of Port A Data Register. Note that
                                                   only bits[26:0] are implemented for gpio2.

                                                           Value                          Description
                                                    0x0                     Active low
                                                    0x1                     Active high



      gpio_intstatus
                   The Interrupt status is reported for all Port A Data Register Bits.


                        Module Instance                                     Base Address                        Register Address
             gpio0                                        0xFF708000                                     0xFF708040

             gpio1                                        0xFF709000                                     0xFF709040

             gpio2                                        0xFF70A000                                     0xFF70A040


                   Offset: 0x40
                   Access: RO
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.




 General-Purpose I/O Interface                                                                                           Altera Corporation

         Send Feedback
<!-- p.23-12 (pdf 3137) -->
                                                                                                                                   cv_5v4
    23-12          gpio_raw_intstatus                                                                                           2020.02.28

                                                                  Bit Fields

            31         30      29       28   27   26      25     24       23       22       21   20   19       18         17     16

                  Reserved                                                     gpio_intstatus
                                                                                   RO 0x0

            15         14      13       12   11   10      9       8        7       6        5     4   3         2         1      0

                                                               gpio_intstatus
                                                                  RO 0x0



            gpio_intstatus Fields

            Bit                     Name                                   Description                              Access     Reset
         28:0        gpio_intstatus               Interrupt status of Port A Data Register. Note that                RO         0x0
                                                  only bits[26:0] are implemented for gpio2.

                                                         Value                          Description
                                                  0x0                   Inactive
                                                  0x1                   Active



      gpio_raw_intstatus
                  This is the Raw Interrupt Status Register for Port A Data Register. It is used with the Interrupt Mask
                  Register to allow interrupts from the Port A Data Register.


                        Module Instance                                 Base Address                          Register Address
            gpio0                                       0xFF708000                                    0xFF708044

            gpio1                                       0xFF709000                                    0xFF709044

            gpio2                                       0xFF70A000                                    0xFF70A044


                  Offset: 0x44
                  Access: RO
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.




Altera Corporation                                                                                        General-Purpose I/O Interface

                                                                                                                       Send Feedback
<!-- p.23-13 (pdf 3138) -->
cv_5v4
2020.02.28                                                                                                  gpio_debounce       23-13

                                                                   Bit Fields

             31         30      29      28   27   26      25      24       23       22      21    20   19       18         17     16

                   Reserved                                                 gpio_raw_intstatus
                                                                                  RO 0x0

             15         14      13      12   11   10      9        8        7       6       5      4   3         2         1      0

                                                              gpio_raw_intstatus
                                                                    RO 0x0



             gpio_raw_intstatus Fields

             Bit                     Name                                   Description                              Access     Reset
         28:0         gpio_raw_intstatus          Raw interrupt of status of Port A Data Register                     RO         0x0
                                                  (premasking bits). Note that only bits[26:0] are
                                                  implemented for gpio2.

                                                         Value                           Description
                                                  0x0                    Inactive
                                                  0x1                    Active



      gpio_debounce
                   Debounces each IO Pin


                        Module Instance                                  Base Address                          Register Address
             gpio0                                      0xFF708000                                     0xFF708048

             gpio1                                      0xFF709000                                     0xFF709048

             gpio2                                      0xFF70A000                                     0xFF70A048


                   Offset: 0x48
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.




 General-Purpose I/O Interface                                                                                         Altera Corporation

         Send Feedback
<!-- p.23-14 (pdf 3139) -->
                                                                                                                                   cv_5v4
    23-14          gpio_porta_eoi                                                                                               2020.02.28

                                                                  Bit Fields

            31         30      29      28   27   26      25      24       23      22       21    20   19       18         17     16

                  Reserved                                                     gpio_debounce
                                                                                  RW 0x0

            15         14      13      12   11   10      9       8         7       6       5     4    3         2         1      0

                                                               gpio_debounce
                                                                  RW 0x0



            gpio_debounce Fields

            Bit                     Name                                   Description                              Access     Reset
         28:0        gpio_debounce               Controls whether an external signal that is the source              RW         0x0
                                                 of an interrupt needs to be debounced to remove any
                                                 spurious glitches. A signal must be valid for two
                                                 periods of an external clock (gpio_db_clk) before it is
                                                 internally processed. Note that only bits[26:0] are
                                                 implemented for gpio2.

                                                       Value                       Description
                                                 0x0              No debounce
                                                 0x1              Enable debounce



      gpio_porta_eoi
                  Port A Data Register interrupt handling.


                        Module Instance                                 Base Address                          Register Address
            gpio0                                      0xFF708000                                     0xFF70804C

            gpio1                                      0xFF709000                                     0xFF70904C

            gpio2                                      0xFF70A000                                     0xFF70A04C


                  Offset: 0x4C
                  Access: WO
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.




Altera Corporation                                                                                        General-Purpose I/O Interface

                                                                                                                       Send Feedback
<!-- p.23-15 (pdf 3140) -->
cv_5v4
2020.02.28                                                                                                      gpio_ext_porta      23-15

                                                                   Bit Fields

             31         30      29      28   27   26      25      24       23       22       21   20       19       18         17     16

                   Reserved                                                     gpio_porta_eoi
                                                                                    WO 0x0

             15         14      13      12   11   10       9       8        7       6        5    4         3        2         1      0

                                                                gpio_porta_eoi
                                                                   WO 0x0



             gpio_porta_eoi Fields

             Bit                     Name                                   Description                                  Access     Reset
         28:0         gpio_porta_eoi              Controls the clearing of edge type interrupts from the                  WO         0x0
                                                  Port A Data Register. Note that only bits[26:0] are
                                                  implemented for gpio2.

                                                        Value                       Description
                                                  0x0              No interrupt clear
                                                  0x1              Clear interrupt



      gpio_ext_porta
                   This GPIO register is used to read input data. Check the GPIO chapter in the Technical Reference Manual
                   for details on how GPIO2 is implemented.


                   Module Instance                     Base Address                                    Register Address
             gpio0                           0xFF708000                            0xFF708050

             gpio1                           0xFF709000                            0xFF709050

             gpio2                           0xFF70A000                            0xFF70A050


                   Offset: 0x50
                   Access: RO
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.




 General-Purpose I/O Interface                                                                                             Altera Corporation

         Send Feedback
<!-- p.23-16 (pdf 3141) -->
                                                                                                                                                                 cv_5v4
    23-16          gpio_ls_sync                                                                                                                               2020.02.28

                                                                                       Bit Fields

        31          30        29        28        27        26        25          24         23         22       21      20       19       18          17      16

                 Reserved                                                                           gpio_ext_porta
                                                                                                        RO 0x0

        15          14        13        12        11        10        9           8           7         6        5       4        3         2          1       0

                                                                                 gpio_ext_porta
                                                                                        RO 0x0



             gpio_ext_porta Fields

        Bit                        Name                                                       Description                                        Access     Reset
       28:0       gpio_ext_porta                            When Port A Data Register is configured as Input, then                                RO         0x0
                                                            reading this location reads the values on the signals.
                                                            When the data direction of Port A Data Register is set
                                                            as Output, reading this location reads Port A Data
                                                            Register. Note that only bits[26:0] are implemented for
                                                            gpio2.



      gpio_ls_sync
                   The Synchronization level register is used to synchronize input with l4_mp_clk


                         Module Instance                                         Base Address                                    Register Address
             gpio0                                                    0xFF708000                                 0xFF708060

             gpio1                                                    0xFF709000                                 0xFF709060

             gpio2                                                    0xFF70A000                                 0xFF70A060


                   Offset: 0x60
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                                       Bit Fields

            31           30        29        28        27        26        25          24         23        22    21      20      19        18         17      16

                                                                                       Reserved

            15           14        13        12        11        10        9           8          7          6       5       4     3         2         1       0

                                                                               Reserved                                                                     gpio_ls_
                                                                                                                                                              sync
                                                                                                                                                             RW 0x0




Altera Corporation                                                                                                                     General-Purpose I/O Interface

                                                                                                                                                    Send Feedback
<!-- p.23-17 (pdf 3142) -->
cv_5v4
2020.02.28                                                                                                    gpio_id_code       23-17

             gpio_ls_sync Fields

             Bit                     Name                                    Description                              Access     Reset
             0       gpio_ls_sync                 The level-sensitive interrupts is synchronized to l4_                RW         0x0
                                                  mp_clk.

                                                   Value                         Description
                                                  0x0           No synchronization to l4_mp_clk
                                                  0x1           Synchronize to l4_mp_clk



      gpio_id_code
                   GPIO ID code.


                        Module Instance                           Base Address                          Register Address
             gpio0                                      0xFF708000                         0xFF708064

             gpio1                                      0xFF709000                         0xFF709064

             gpio2                                      0xFF70A000                         0xFF70A064


                   Offset: 0x64
                   Access: RO

                                                                    Bit Fields

             31        30       29      28   27   26       25       24      23     22      21    20      19      18         17     16

                                                                  gpio_id_code
                                                                     RO 0x0

             15        14       13      12   11   10       9        8        7     6        5    4        3      2          1      0

                                                                  gpio_id_code
                                                                     RO 0x0



             gpio_id_code Fields

             Bit                     Name                                    Description                              Access     Reset
         31:0        gpio_id_code                 Chip identification                                                  RO         0x0



      gpio_ver_id_code
                   GPIO Component Version




 General-Purpose I/O Interface                                                                                          Altera Corporation

         Send Feedback
<!-- p.23-18 (pdf 3143) -->
                                                                                                                                       cv_5v4
    23-18         gpio_config_reg2                                                                                                  2020.02.28

                       Module Instance                          Base Address                           Register Address
            gpio0                                       0xFF708000                        0xFF70806C

            gpio1                                       0xFF709000                        0xFF70906C

            gpio2                                       0xFF70A000                        0xFF70A06C


                  Offset: 0x6C
                  Access: RO

                                                                   Bit Fields

            31        30       29      28   27     26     25      24       23     22      21    20      19        18         17      16

                                                               gpio_ver_id_code
                                                                RO 0x3230382A

            15        14       13      12   11     10     9        8        7     6        5    4        3         2         1       0

                                                               gpio_ver_id_code
                                                                RO 0x3230382A



            gpio_ver_id_code Fields

            Bit                     Name                                    Description                                Access      Reset
         31:0        gpio_ver_id_code             ASCII value for each number in the version, followed                  RO        0x32303
                                                  by *. For example. 32_30_31_2A represents the                                     82A
                                                  version 2.01


      gpio_config_reg2
                  Specifies the bit width of port A.


                       Module Instance                          Base Address                           Register Address
            gpio0                                       0xFF708000                        0xFF708070

            gpio1                                       0xFF709000                        0xFF709070

            gpio2                                       0xFF70A000                        0xFF70A070


                  Offset: 0x70
                  Access: RO
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.




Altera Corporation                                                                                           General-Purpose I/O Interface

                                                                                                                          Send Feedback
<!-- p.23-19 (pdf 3144) -->
cv_5v4
2020.02.28                                                                                         gpio_config_reg2        23-19

                                                                 Bit Fields

             31     30     29      28     27    26        25     24      23     22      21    20   19      18         17     16

                                               Reserved                                                 encoded_id_pwidth_d
                                                                                                                RO 0x7

             15     14     13      12     11    10        9      8        7     6         5   4    3       2          1      0

       encoded_          encoded_id_pwidth_c                   encoded_id_pwidth_b                 encoded_id_pwidth_a
          id_
                                 RO 0x7                               RO 0x7                              RO 0x1C
       pwidth_d
        RO 0x7



             gpio_config_reg2 Fields

             Bit                Name                                      Description                           Access     Reset
         19:15     encoded_id_pwidth_d          Specifies the width of GPIO Port D. Ignored because              RO         0x7
                                                there is no Port D in the GPIO.

                                                     Value                     Description
                                                0x7            Width (less 1) of 8 bits
                                                0x1c           Width (less 1) of 29 bits

         14:10     encoded_id_pwidth_c          Specifies the width of GPIO Port C. Ignored because              RO         0x7
                                                there is no Port C in the GPIO.

                                                     Value                     Description
                                                0x7            Width (less 1) of 8 bits
                                                0x1c           Width (less 1) of 29 bits

             9:5   encoded_id_pwidth_b          Specifies the width of GPIO Port B. Ignored because              RO         0x7
                                                there is no Port B in the GPIO.

                                                     Value                     Description
                                                0x7            Width (less 1) of 8 bits
                                                0x1c           Width (less 1) of 29 bits

             4:0   encoded_id_pwidth_a          Specifies the width of GPIO Port A. The value 28                 RO        0x1C
                                                represents the 29-bit width less one.

                                                     Value                     Description
                                                0x7            Width (less 1) of 8 bits
                                                0x1c           Width (less 1) of 29 bits




 General-Purpose I/O Interface                                                                                    Altera Corporation

         Send Feedback
<!-- p.23-20 (pdf 3145) -->
                                                                                                                                            cv_5v4
    23-20         gpio_config_reg1                                                                                                       2020.02.28

      gpio_config_reg1
                  Reports settings of various GPIO configuration parameters


                       Module Instance                                     Base Address                             Register Address
            gpio0                                         0xFF708000                                        0xFF708074

            gpio1                                         0xFF709000                                        0xFF709074

            gpio2                                         0xFF70A000                                        0xFF70A074


                  Offset: 0x74
                  Access: RO
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                     Bit Fields

            31        30       29      28   27      26       25     24       23     22       21        20   19       18         17        16

                                             Reserved                                                        encoded_id_width
                                                                                                                    RO 0x1F

            15        14       13      12   11      10       9      8         7      6        5        4    3         2         1         0

       gpio_id        add_ debou porta           Reserved           hw_ portd portc portb porta             num_ports        apb_data_width
                     encod nce _intr                               porta    _    _     _      _
        RO 0x1                                                                                               RO 0x0                  RO 0x2
                       ed_                                               singl singl singl singl
                             RO    RO                                RO
                     param                                               e_ctl e_ctl e_ctl e_ctl
                            0x1   0x1                               0x0
                        s
                                                                           RO    RO    RO    RO
                      RO                                                  0x1   0x1   0x1   0x1
                     0x1



            gpio_config_reg1 Fields

            Bit                     Name                                      Description                                 Access        Reset
        20:16        encoded_id_width              This value is fixed at 32 bits.                                         RO           0x1F

                                                          Value                      Description
                                                    0x1f             Width of ID Field

            15       gpio_id                       Provides an ID code value                                               RO            0x1

                                                           Value                         Description
                                                    0x1                  GPIO ID Code




Altera Corporation                                                                                              General-Purpose I/O Interface

                                                                                                                             Send Feedback
<!-- p.23-21 (pdf 3146) -->
cv_5v4
2020.02.28                                                                                 gpio_config_reg1     23-21

             Bit              Name                            Description                           Access     Reset
             14    add_encoded_params   Fixed to allow the indentification of the Designware          RO        0x1
                                        IP component.

                                           Value                    Description
                                        0x1          Enable IP indentification

             13    debounce             The value of this field is fixed to allow debouncing of       RO        0x1
                                        the Port A signals.

                                           Value                     Description
                                        0x1           Debounce is Enabled

             12    porta_intr           The value of this field is fixed to allow interrupts on       RO        0x1
                                        Port A.

                                          Value                     Description
                                        0x1          Port A Interrupts Enabled

             8     hw_porta             The value is fixed to enable Port A configuration to be       RO        0x0
                                        controlled by software only.

                                         Value                     Description
                                        0x0       Software Configuration Control Enabled

             7     portd_single_ctl     Indicates the mode of operation of Port D to be               RO        0x1
                                        software controlled only. Ignored because there is no
                                        Port D in the GPIO.

                                         Value                    Description
                                        0x1      Software Enabled Individual Port Control

             6     portc_single_ctl     Indicates the mode of operation of Port C to be               RO        0x1
                                        software controlled only. Ignored because there is no
                                        Port C in the GPIO.

                                         Value                    Description
                                        0x1      Software Enabled Individual Port Control




 General-Purpose I/O Interface                                                                         Altera Corporation

         Send Feedback
<!-- p.23-22 (pdf 3147) -->
                                                                                                                     cv_5v4
    23-22         gpio_config_reg1                                                                                2020.02.28

            Bit                Name                           Description                            Access      Reset
            5        portb_single_ctl   Indicates the mode of operation of Port B to be                RO         0x1
                                        software controlled only. Ignored because there is no
                                        Port B in the GPIO.

                                         Value                    Description
                                        0x1       Software Enabled Individual Port Control

            4        porta_single_ctl   Indicates the mode of operation of Port A to be                RO         0x1
                                        software controlled only.

                                         Value                    Description
                                        0x1       Software Enabled Individual Port Control

            3:2      num_ports          The value of this register is fixed at one port (Port A).      RO         0x0

                                          Value                     Description
                                        0x0         Number of GPIO Ports = 1

            1:0      apb_data_width     Fixed to support an ABP data bus width of 32-bits.             RO         0x2

                                          Value                     Description
                                        0x2          APB Data Width = 32-bits




Altera Corporation                                                                           General-Purpose I/O Interface

                                                                                                         Send Feedback
