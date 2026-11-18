<!-- source: cv_5v4.pdf | pdf pages 3163-3183 | printed pages 25-1 to 25-21 | revision 5v4 (2020.02.28, Quartus Prime 20.1) -->
<!-- cite as: chapter file + printed page, never the PDF page -->

# 25. Watchdog Timer

<!-- no printed page (pdf 3163) -->
        2020.02.28
                                                                                                                       Watchdog Timer
                                                                                                                                                                         25
       cv_5v4                       Subscribe                 Send Feedback


                The watchdog timers are peripherals you can use to recover from system lockup that might be caused by
                software or system related issues. The hard processor system (HPS) provides two programmable watchdog
                timers, which are connected to the level 4 (L4) peripheral bus. The watchdog timers are instances of the
                Synopsys DesignWare APB Watchdog Timer (DW_apb_wdt) peripheral. (66)
                The microprocessor unit (MPU) subsystem provides two additional watchdog timers.

                Related Information
                Cortex-A9 Microprocessor Unit Subsystem on page 10-1
                For more information about the watchdog timers in the MPU, refer to Cortex A9 Microprocessor Unit
                Subsystem chapter.


    Features of the Watchdog Timer
                The following list describes the features of the watchdog timer:
                • Programmable 32-bit timeout range
                • Timer counts down from a preset value to zero, then performs one of the following user-configurable
                  operations:
                     • Generates a system reset †
                     • Generates an interrupt, restarts the timer, and if the timer is not cleared before a second timeout
                        occurs, generates a system reset
                •    Dual programmable timeout period, used when the time to wait after the first start is different than
                     that required for subsequent restarts †
                •    Prevention of accidental restart of the watchdog counter †
                •    Prevention of accidental disabling of the watchdog counter †
                •    Pause mode for debugging



      (66)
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
<!-- p.25-2 (pdf 3164) -->
                                                                                                                         cv_5v4
    25-2       Watchdog Timer Block Diagram and System Integration                                                    2020.02.28



      Watchdog Timer Block Diagram and System Integration
               Each watchdog timer consists of a slave interface for control and status register (CSR) access, a register
               block, and a 32-bit down counter that operates on the slave interface clock (osc1_clk). A pause input,
               driven by the system manager, optionally pauses the counter when a CPU is being debugged.
               The watchdog timer drives an interrupt request to the MPU and a reset request to the reset manager.
      Figure 25-1: Watchdog Timer Block Diagram


                                                               Watchdog Timer      Reset
                                                                                   Request      Reset
                                     System                        Interrupt &                 Manager
                                                Pause
                                     Manager                      System Reset
                                                                                   Interrupt
                                                                     Control                    MPU


                                                                 Register Block


                                                                 Slave Interface

                                         L4 Peripheral Bus (osc1_clk)


               Related Information
               • Reset Manager on page 4-1
                 For more information, refer to the Reset Manager chapter.
               • Cortex-A9 Microprocessor Unit Subsystem on page 10-1
                 For more information about the watchdog timers in the MPU, refer to Cortex A9 Microprocessor Unit
                 Subsystem chapter.


      Functional Description of the Watchdog Timer
      Watchdog Timer Counter
               Each watchdog timer is a programmable, little-endian down counter that decrements by one on each clock
               cycle. The watchdog timer supports 16 fixed timeout period values, Software chooses which timeout
               periods are desired. A timeout period is 2<n>osc1_clk clock periods, where n is an integer from 16 to 31
               inclusive.
               Software must regularly restart the timer (which reloads the counter with the restart timeout period value)
               to indicate that the system is functioning normally. Software can reload the counter at any time by writing
               to the restart register. If the counter reaches zero, the watchdog timer has timed out, indicating an
               unrecoverable error has occurred and a system reset is needed.




Altera Corporation                                                                                            Watchdog Timer

                                                                                                             Send Feedback
<!-- p.25-3 (pdf 3165) -->
cv_5v4
2020.02.28                                                                          Watchdog Timer Pause Mode          25-3

              Software configures the watchdog timer to one of the following output response modes:
              • On timeout, generate a reset request.
              • On timeout, assert an interrupt request and restart the watchdog timer. Software must service the
                interrupt and reset the watchdog timer before a second timeout occurs. Otherwise, generate a reset
                request.
              If a restart occurs at the same time the watchdog counter reaches zero, an interrupt is not generated.
              Note: After the watchdog timer reaches zero and generates a reset or interrupt, the counter resets and
                    continues to count.

              Related Information
              •   Watchdog Timer Clocks on page 25-3
              •   Setting the Timeout Period Values on page 25-4
              •   Selecting the Output Response Mode on page 25-4
              •   Reloading a Watchdog Counter on page 25-5

      Watchdog Timer Pause Mode
              The watchdog timers can be paused during debugging. The watchdog timer pause mode is controlled by
              the system manager. The following options are available:
              •   Pause the timer while either CPU0 or CPU1 is in debug mode
              •   Pause the timer while only CPU1 is in debug mode
              •   Pause the timer while only CPU0 is in debug mode
              •   Do not pause the timer
              When pause mode is enabled, the system manager pauses the watchdog timer while debugging. When
              pause mode is disabled, the watchdog timer runs while debugging.
              At reset, the watchdog pausing feature is enabled for both CPUs by default.
              Related Information
              Pausing a Watchdog Timer on page 25-5

      Watchdog Timer Clocks
              Each watchdog timer is connected to the osc1_clk clock so that timer operation is not dependent on the
              phase-locked loops (PLLs) in the clock manager. This independence allows recovery from software that
              inadvertently programs the PLLs in the clock manager incorrectly.
              Related Information
              Clock Manager on page 3-1
              For more information, refer to the Clock Manager chapter.

      Watchdog Timer Resets
              Watchdog timers are reset by a cold or warm reset from the reset manager, and are disabled when exiting
              reset. †

              Related Information
              Reset Manager on page 4-1
              For more information, refer to the Reset Manager chapter.

 Watchdog Timer                                                                                           Altera Corporation

         Send Feedback
<!-- p.25-4 (pdf 3166) -->
                                                                                                                          cv_5v4
    25-4       Taking the Watchdog Timer Out of Reset                                                                  2020.02.28

      Taking the Watchdog Timer Out of Reset
               When a cold or warm reset is issued in the HPS, the reset manager resets this module and holds it in reset
               until software releases it.
               After the Cortex-A9 MPCore CPU boots, it can deassert the reset signal by clearing the appropriate bits in
               the reset manager's corresponding reset register. For details about reset registers, refer to "Module Reset
               Signals".

      FPGA Interface
               The watchdog timer interrupts can be routed to the FPGA interface. You can configure and route the
               interrupts when you instantiate the HPS component in Platform Designer (Standard)


      Watchdog Timer Programming Model
      Setting the Timeout Period Values
               The watchdog timers have a dual timeout period. The counter uses the initial start timeout period value
               the first the timer is started. All subsequent restarts use the restart timeout period. The valid values are
               2(16+<i>) – 1 clock cycles, where i is an integer from 0 to 15. To set the programmable timeout periods,
               perform the following actions in no specific order:
               Note: Set the timeout values before enabling the timer.
               • To set the initial start timeout period, write i to the timeout period for the initialization field
                 (top_init) of the watchdog timeout range register (wdt_torr).
               • To set the restart timeout period, write i to the timeout period field (top) of the wdt_torr register

      Selecting the Output Response Mode
               The watchdog timers have two output response modes. To select the desired mode, perform one of the
               following actions:
               • To generate a system reset request when a timeout occurs, write 0 to the output response mode bit
                 (rmod) of the watchdog timer control register (wdt_cr).
               • To generate an interrupt and restart the timer when a timeout occurs, write 1 to the rmod field of the
                 wdt_cr register.

               If a restart occurs at the same time the watchdog counter reaches zero, a system reset is not generated. †

               Related Information
               Watchdog Timer Counter on page 25-2




Altera Corporation                                                                                             Watchdog Timer

                                                                                                              Send Feedback
<!-- p.25-5 (pdf 3167) -->
cv_5v4
2020.02.28                                                       Enabling and Initially Starting a Watchdog Timer     25-5

      Enabling and Initially Starting a Watchdog Timer
              To enable and start a watchdog timer, write the value 1 to the watchdog timer enable bit (wdt_en) of the
              wdt_cr register.


      Reloading a Watchdog Counter
              To reload a watchdog counter, write the value 0x76 to the counter restart register (wdt_crr). This unique
              8-bit value is used as a safety feature to prevent accidental restarts.

      Pausing a Watchdog Timer
              Pausing the watchdog timers is controlled by the L4 watchdog debug register (wddbg) in the system
              manager.

              Related Information
              Features of the System Manager on page 6-1
              For more information, refer to the System Manager chapter.

      Disabling and Stopping a Watchdog Timer
              The watchdog timers are disabled and stopped by resetting them from the reset manager.

              Related Information
              Reset Manager on page 4-1
              For more information, refer to the Reset Manager chapter.

      Watchdog Timer State Machine
              The following figure illustrates the behavior of the watchdog timer, including the behavior of both output
              response modes. Once initialized, the counter decrements at every clock cycle. The state machine remains
              in the Decrement Counter state until the counter reaches zero, or the watchdog timer is restarted. If
              software reads the interrupt clear register (wdt_eoi), or writes 0x76 to the wdt_crr register, the state
              changes from Decrement Counter to Load Counter with Restart Timeout Value. In this state, the
              watchdog counter gets reloaded with the restart timeout value, and then the state changes back to
              Decrement Counter.




 Watchdog Timer                                                                                             Altera Corporation

         Send Feedback
<!-- p.25-6 (pdf 3168) -->
                                                                                                                                         cv_5v4
    25-6       Watchdog Timer State Machine                                                                                           2020.02.28

      Figure 25-2: Watchdog Timer State Machine


                                                                                   System Reset
                                                                                 (Timer Disabled)


                                                           Software Sets Initial and Restart Timeout Periods (WDT_TORR),
                                                                  Sets Output Response Mode (WDT_CR.RMOD),
                                                                     and Enables the Timer (WDT_CR.WDT_EN)


                                                                        Load Counter with Initial Timeout
                                                                               Value & Start Timer

                                                Software Reads WDT_EOI
                             Load Counter      or Writes 0x76 to WDT_CRR            Decrement
                              with Restart                                                                       Counter > 0
                                                                                     Counter
                             Timeout Value
                                                        Counter == 0 and                               Counter == 0 and
                                                      WDT_CR.RMOD == 1                                 WDT_CR.RMOD == 0

                                                                    Assert Interrupt &        Assert System
                                                                   Load Counter with          Reset Request
                                                                  Restart Timeout Value

                          Software Reads WDT_EOI
                          or Writes 0x76 to WDT_CRR
                                                                       Decrement
                                                 Counter > 0            Counter        Counter == 0



               If the counter reaches zero, the state changes based on the value of the output response mode setting
               defined in the rmod bit of the wdt_cr register. If the rmod bit of the wdt_cr register is 0, the output
               response mode is to generate a system reset request. In this case, the state changes to Assert System Reset
               Request. In response, the reset manager resets and disables the watchdog timer, and gives software the
               opportunity to reinitialize the timer.
               If the rmod bit of the wdt_cr register is 1, the output response mode is to generate an interrupt. In this
               case, the state changes to Assert Interrupt and Load Counter with Restart Timeout Value. An interrupt to
               the processor is generated, and the watchdog counter is reloaded with the restart timeout value. The state
               then changes to the second Decrement Counter state, and the counter resumes decrementing. If software
               reads the wdt_eoi register, or writes 0x76 to the wdt_crr register, the state changes from Decrement
               Counter to Load Counter with Restart Timeout Value. In this state, the watchdog counter gets reloaded
               with the restart timeout value, and then the state changes back to the first Decrement Counter state. If the
               counter again reaches zero, the state changes to Assert System Reset Request. In response, the reset
               manager resets the watchdog timer, and gives software the opportunity to reinitialize the timer.




Altera Corporation                                                                                                             Watchdog Timer

                                                                                                                           Send Feedback
<!-- p.25-7 (pdf 3169) -->
cv_5v4
2020.02.28                                                   Watchdog Timer Address Map and Register Definitions      25-7



      Watchdog Timer Address Map and Register Definitions
                The address map and register definitions for the HPS-FPGA bridge consist of the following regions:
                • L4 Watchdog Module 0
                • L4 Watchdog Module 1
                Related Information
                • Introduction to the Hard Processor System on page 2-1
                  For more information, refer to the Introduction to the Hard Processor System chapter.
                • https://www.intel.com/content/www/us/en/programmable/hps/cyclone-v/hps.html

      L4 Watchdog Module Address Map
                Registers in the L4 Watchdog module


                                Module Instance                                        Base Address
             l4wd0                                                0xFFD02000

             l4wd1                                                0xFFD03000


             L4 Watchdog Module

                     Register               Offset   Width Acces    Reset Value                  Description
                                                             s
             wdt_cr on page 25-8              0x0     32     RW         0x2        Control Register
             wdt_torr on page 25-             0x4     32     RW         0xFF       Timeout Range Register
             9

             wdt_ccvr on page 25-             0x8     32     RO     0x7FFFFFFF     Current Counter Value Register
             11

             wdt_crr on page 25-              0xC     32     WO         0x0        Counter Restart Register
             12

             wdt_stat on page 25-            0x10     32     RO         0x0        Interrupt Status Register.
             13

             wdt_eoi on page 25-             0x14     32     RO         0x0        Interrupt Clear Register
             14

             cp_wdt_user_top_max             0xE4     32     RO         0x0        Component Parameters Register 5
             on page 25-14

             cp_wdt_user_top_init_           0xE8     32     RO         0x0        Component Parameters Register 4
             max on page 25-15

             cd_wdt_top_rst on               0xEC     32     RO         0xFF       Component Parameters Register 3
             page 25-16

             cp_wdt_cnt_rst on               0xF0     32     RO     0x7FFFFFFF     Component Parameters Register 2
             page 25-16


 Watchdog Timer                                                                                             Altera Corporation

         Send Feedback
<!-- p.25-8 (pdf 3170) -->
                                                                                                                                             cv_5v4
    25-8         wdt_cr                                                                                                                   2020.02.28

                     Register                    Offset     Width Acces             Reset Value                      Description
                                                                    s
           wdt_comp_param_1 on                   0xF4         32        RO          0x10FF0254         Component Parameters Register 1
           page 25-17

           wdt_comp_version on                   0xF8         32        RO          0x3130362A         Component Version Register
           page 25-19

           wdt_comp_type on page                 0xFC         32        RO          0x44570120         Component Type Register
           25-20


      wdt_cr
                 Contains fields that control operating functions.


                      Module Instance                              Base Address                                Register Address
           l4wd0                                            0xFFD02000                        0xFFD02000

           l4wd1                                            0xFFD03000                        0xFFD03000


                 Offset: 0x0
                 Access: RW
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.

                                                                       Bit Fields

           31         30       29      28   27        26      25       24      23       22        21      20    19       18         17     16

                                                                       Reserved

           15         14       13      12   11        10      9        8        7        6        5        4     3       2          1      0

                                                            Reserved                                                             rmod    wdt_en
                                                                                                                                  RW     RW 0x0
                                                                                                                                 0x1



           wdt_cr Fields

           Bit                      Name                                        Description                                   Access     Reset
           1         rmod                            Selects the output response generated to a timeout.                       RW         0x1

                                                      Value                           Description
                                                      0x0     Generate a warm reset request
                                                      0x1     First generate an interrupt, and if it is not
                                                              cleared by the time a second timeout occurs,
                                                              then generate a warm reset request.



Altera Corporation                                                                                                                Watchdog Timer

                                                                                                                                 Send Feedback
<!-- p.25-9 (pdf 3171) -->
cv_5v4
2020.02.28                                                                                                         wdt_torr        25-9

             Bit                      Name                                     Description                             Access     Reset
             0        wdt_en                           This bit is used to enable and disable the watchdog.             RW         0x0
                                                       When disabled, the counter does not decrement.
                                                       Thus, no interrupts or warm reset requests are
                                                       generated. Once this bit has been enabled, it can only
                                                       be cleared only by resetting the watchdog.

                                                            Value                    Description
                                                       0x0            Watchdog disabled
                                                       0x1            Watchdog enabled



      wdt_torr
                   Contains fields that determine the watchdog timeout.


                        Module Instance                             Base Address                          Register Address
             l4wd0                                           0xFFD02000                      0xFFD02004

             l4wd1                                           0xFFD03000                      0xFFD03004


                   Offset: 0x4
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                      Bit Fields

             31        30        29      28       27   26      25     24      23     22      21    20      19     18         17     16

                                                                      Reserved

             15        14        13      12       11   10      9      8        7     6        5    4        3     2          1      0

                                       Reserved                                      top_init                            top
                                                                                      RW 0xF                           RW 0xF




 Watchdog Timer                                                                                                          Altera Corporation

         Send Feedback
<!-- p.25-10 (pdf 3172) -->
                                                                                                                cv_5v4
    25-10         wdt_torr                                                                                   2020.02.28

            wdt_torr Fields

            Bit                 Name                         Description                          Access    Reset
            7:4      top_init          Used to select the timeout period that the watchdog         RW        0xF
                                       counter restarts from for the first counter restart
                                       (kick). This register should be written after reset and
                                       before the watchdog is enabled. A change of the
                                       TOP_INIT is seen only once the watchdog has been
                                       enabled, and any change after the first kick is not seen
                                       as subsequent kicks use the period specified by the
                                       TOP bits. The timeout period (in clocks) is: t = 2**(16
                                       + top_init)

                                        Value                     Description
                                       0x0       Timeout = 65536 osc1_clk
                                       0x1       Timeout = 131072 osc1_clk
                                       0x2       Timeout = 262144 osc1_clk
                                       0x3       Timeout = 524288 osc1_clk
                                       0x4       Timeout = 1048576 osc1_clk
                                       0x5       Timeout = 2097152 osc1_clk
                                       0x6       Timeout = 4194304 osc1_clk
                                       0x7       Timeout = 8388608 osc1_clk
                                       0x8       Timeout = 16777216 osc1_clk
                                       0x9       Timeout = 33554432 osc1_clk
                                       0xa       Timeout = 67108864 osc1_clk
                                       0xb       Timeout = 134217728 osc1_clk
                                       0xc       Timeout = 268435456 osc1_clk
                                       0xd       Timeout = 536870912 osc1_clk
                                       0xe       Timeout = 1073741824 osc1_clk
                                       0xf       Timeout = 2147483648 osc1_clk




Altera Corporation                                                                                    Watchdog Timer

                                                                                                     Send Feedback
<!-- p.25-11 (pdf 3173) -->
cv_5v4
2020.02.28                                                                                           wdt_ccvr     25-11

             Bit                 Name                           Description                           Access     Reset
             3:0      top                  This field is used to select the timeout period from         RW        0xF
                                           which the watchdog counter restarts. A change of the
                                           timeout period takes effect only after the next counter
                                           restart (kick). The timeout period (in clocks) is: t =
                                           2**(16 + top)

                                            Value                     Description
                                           0x0       Timeout = 65536 osc1_clk
                                           0x1       Timeout = 131072 osc1_clk
                                           0x2       Timeout = 262144 osc1_clk
                                           0x3       Timeout = 524288 osc1_clk
                                           0x4       Timeout = 1048576 osc1_clk
                                           0x5       Timeout = 2097152 osc1_clk
                                           0x6       Timeout = 4194304 osc1_clk
                                           0x7       Timeout = 8388608 osc1_clk
                                           0x8       Timeout = 16777216 osc1_clk
                                           0x9       Timeout = 33554432 osc1_clk
                                           0xa       Timeout = 67108864 osc1_clk
                                           0xb       Timeout = 134217728 osc1_clk
                                           0xc       Timeout = 268435456 osc1_clk
                                           0xd       Timeout = 536870912 osc1_clk
                                           0xe       Timeout = 1073741824 osc1_clk
                                           0xf       Timeout = 2147483648 osc1_clk



      wdt_ccvr
                   See Field Description


                        Module Instance                Base Address                        Register Address
             l4wd0                               0xFFD02000                   0xFFD02008

             l4wd1                               0xFFD03000                   0xFFD03008


                   Offset: 0x8
                   Access: RO




 Watchdog Timer                                                                                          Altera Corporation

         Send Feedback
<!-- p.25-12 (pdf 3174) -->
                                                                                                                                      cv_5v4
    25-12         wdt_crr                                                                                                          2020.02.28

                                                                     Bit Fields

            31        30        29      28       27   26     25     24       23     22      21    20      19     18         17      16

                                                                    wdt_ccvr
                                                                  RO 0x7FFFFFFF

            15        14        13      12       11   10      9      8        7     6        5    4        3     2          1       0

                                                                    wdt_ccvr
                                                                  RO 0x7FFFFFFF



            wdt_ccvr Fields

            Bit                      Name                                     Description                             Access      Reset
         31:0        wdt_ccvr                         This register provides the current value of the internal         RO        0x7FFFF
                                                      counter.                                                                     FFF



      wdt_crr
                  Restarts the watchdog.


                       Module Instance                            Base Address                           Register Address
            l4wd0                                          0xFFD02000                       0xFFD0200C

            l4wd1                                          0xFFD03000                       0xFFD0300C


                  Offset: 0xC
                  Access: WO
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                     Bit Fields

            31        30        29      28       27   26     25     24       23     22      21    20      19     18         17      16

                                                                    Reserved

            15        14        13      12       11   10      9      8        7     6        5    4        3     2          1       0

                                      Reserved                                                         wdt_crr
                                                                                                       WO 0x0




Altera Corporation                                                                                                        Watchdog Timer

                                                                                                                         Send Feedback
<!-- p.25-13 (pdf 3175) -->
cv_5v4
2020.02.28                                                                                                         wdt_stat        25-13

             wdt_crr Fields

             Bit                     Name                                      Description                             Access     Reset
             7:0      wdt_crr                       This register is used to restart the watchdog counter.              WO          0x0
                                                    As a safety feature to prevent accidental restarts, the
                                                    kick value of 0x76 must be written. A restart also
                                                    clears the watchdog interrupt.

                                                     Value                         Description
                                                    0x76      Value to write to restart watchdog timer



      wdt_stat
                   Provides interrupt status


                        Module Instance                            Base Address                           Register Address
             l4wd0                                        0xFFD02000                         0xFFD02010

             l4wd1                                        0xFFD03000                         0xFFD03010


                   Offset: 0x10
                   Access: RO
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                      Bit Fields

             31        30       29      28     27   26       25       24      23     22      21    20      19     18         17      16

                                                                      Reserved

             15        14       13      12     11   10       9        8        7     6        5    4        3     2          1       0

                                                                 Reserved                                                         wdt_stat
                                                                                                                                   RO 0x0



             wdt_stat Fields

             Bit                     Name                                      Description                             Access     Reset
             0        wdt_stat                      Provides the interrupt status of the watchdog.                      RO          0x0

                                                         Value                       Description
                                                    0x1              Interrupt is active
                                                    0x0              Interrupt is inactive


 Watchdog Timer                                                                                                          Altera Corporation

         Send Feedback
<!-- p.25-14 (pdf 3176) -->
                                                                                                                                 cv_5v4
    25-14         wdt_eoi                                                                                                     2020.02.28

      wdt_eoi
                  Clears the watchdog interrupt when read.


                       Module Instance                        Base Address                           Register Address
            l4wd0                                     0xFFD02000                        0xFFD02014

            l4wd1                                     0xFFD03000                        0xFFD03014


                  Offset: 0x14
                  Access: RO
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                 Bit Fields

            31        30       29      28   27   26     25       24      23     22      21    20      19     18         17     16

                                                                 Reserved

            15        14       13      12   11   10     9        8        7     6        5    4        3     2          1       0

                                                            Reserved                                                         wdt_eoi
                                                                                                                             RO 0x0



            wdt_eoi Fields

            Bit                     Name                                  Description                             Access     Reset
            0        wdt_eoi                     Clears the watchdog interrupt. This can be used to                RO         0x0
                                                 clear the interrupt without restarting the watchdog
                                                 counter.


      cp_wdt_user_top_max
                  This is a constant read-only register that contains encoded information about the component's parameter
                  settings.


                       Module Instance                        Base Address                           Register Address
            l4wd0                                     0xFFD02000                        0xFFD020E4

            l4wd1                                     0xFFD03000                        0xFFD030E4


                  Offset: 0xE4
                  Access: RO




Altera Corporation                                                                                                    Watchdog Timer

                                                                                                                     Send Feedback
<!-- p.25-15 (pdf 3177) -->
cv_5v4
2020.02.28                                                                                  cp_wdt_user_top_init_max        25-15

                                                                Bit Fields

             31        30       29      28   27   26     25     24      23     22      21    20      19     18         17     16

                                                          cp_wdt_user_top_max
                                                                 RO 0x0

             15        14       13      12   11   10     9      8        7     6        5     4       3     2          1      0

                                                          cp_wdt_user_top_max
                                                                 RO 0x0



             cp_wdt_user_top_max Fields

             Bit                     Name                                Description                             Access     Reset
         31:0        cp_wdt_user_top_max          Upper limit of Timeout Period parameters.                       RO         0x0



      cp_wdt_user_top_init_max
                   This is a constant read-only register that contains encoded information about the component's parameter
                   settings


                        Module Instance                       Base Address                          Register Address
             l4wd0                                     0xFFD02000                      0xFFD020E8

             l4wd1                                     0xFFD03000                      0xFFD030E8


                   Offset: 0xE8
                   Access: RO

                                                                Bit Fields

             31        30       29      28   27   26     25     24      23     22      21    20      19     18         17     16

                                                       cp_wdt_user_top_init_max
                                                                 RO 0x0

             15        14       13      12   11   10     9      8        7     6        5     4       3     2          1      0

                                                       cp_wdt_user_top_init_max
                                                                 RO 0x0



             cp_wdt_user_top_init_max Fields

             Bit                     Name                                Description                             Access     Reset
         31:0        cp_wdt_user_top_init_        Upper limit of Initial Timeout Period parameters.               RO         0x0
                     max




 Watchdog Timer                                                                                                    Altera Corporation

         Send Feedback
<!-- p.25-16 (pdf 3178) -->
                                                                                                                                cv_5v4
    25-16         cd_wdt_top_rst                                                                                             2020.02.28

      cd_wdt_top_rst
                  This is a constant read-only register that contains encoded information about the component's parameter
                  settings.


                       Module Instance                       Base Address                           Register Address
            l4wd0                                     0xFFD02000                       0xFFD020EC

            l4wd1                                     0xFFD03000                       0xFFD030EC


                  Offset: 0xEC
                  Access: RO

                                                                Bit Fields

            31        30       29      28   27   26     25     24       23     22      21    20      19     18         17     16

                                                             cd_wdt_top_rst
                                                                RO 0xFF

            15        14       13      12   11   10     9       8        7     6        5    4        3     2          1      0

                                                             cd_wdt_top_rst
                                                                RO 0xFF



            cd_wdt_top_rst Fields

            Bit                     Name                                 Description                             Access     Reset
         31:0        cd_wdt_top_rst              Contains the reset value of the WDT_TORR register.               RO        0xFF



      cp_wdt_cnt_rst
                  This is a constant read-only register that contains encoded information about the component's parameter
                  settings.


                       Module Instance                       Base Address                           Register Address
            l4wd0                                     0xFFD02000                       0xFFD020F0

            l4wd1                                     0xFFD03000                       0xFFD030F0


                  Offset: 0xF0
                  Access: RO




Altera Corporation                                                                                                   Watchdog Timer

                                                                                                                    Send Feedback
<!-- p.25-17 (pdf 3179) -->
cv_5v4
2020.02.28                                                                                                    wdt_comp_param_1          25-17

                                                                         Bit Fields

             31         30      29      28     27     26       25     24         23     22       21     20      19     18         17      16

                                                                    cp_wdt_cnt_rst
                                                                    RO 0x7FFFFFFF

             15         14      13      12     11     10       9       8          7     6        5      4       3       2         1       0

                                                                    cp_wdt_cnt_rst
                                                                    RO 0x7FFFFFFF



             cp_wdt_cnt_rst Fields

             Bit                     Name                                         Description                               Access      Reset
         31:0         cp_wdt_cnt_rst                  The timeout period range is fixed. The range                           RO        0x7FFFF
                                                      increments by the power of 2 from 2 to the 16 to 2 to                              FFF
                                                      the 31.


      wdt_comp_param_1
                   This is a constant read-only register that contains encoded information about the component's parameter
                   settings.


                        Module Instance                             Base Address                              Register Address
             l4wd0                                         0xFFD02000                           0xFFD020F4

             l4wd1                                         0xFFD03000                           0xFFD030F4


                   Offset: 0xF4
                   Access: RO
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                         Bit Fields

             31         30      29      28     27     26       25     24         23     22       21     20      19     18         17      16

                   Reserved                   cp_wdt_cnt_width                    cp_wdt_dflt_top_init                cp_wdt_dflt_top
                                                    RO 0x10                              RO 0xF                             RO 0xF

             15         14      13      12     11     10       9       8          7     6        5      4       3       2         1       0

                   Reserved             cp_wdt_dflt_rpl       cp_wdt_apb_        cp_    cp_      cp_    cp_     cp_     cp_   cp_      cp_wdt_
                                                               data_width       wdt_   wdt_     wdt_   wdt_    wdt_    wdt_ wdt_       always_
                                             RO 0x0
                                                                               pause   use_      hc_    hc_     hc_   dual_ dflt_         en
                                                                RO 0x2
                                                                                       fix_      top    rpl    rmod     top  rmod
                                                                                 RO                                                     RO 0x0
                                                                                        top
                                                                                0x0              RO     RO      RO     RO       RO
                                                                                        RO      0x0    0x1     0x0    0x1      0x0
                                                                                       0x1




 Watchdog Timer                                                                                                               Altera Corporation

         Send Feedback
<!-- p.25-18 (pdf 3180) -->
                                                                                                                     cv_5v4
    25-18         wdt_comp_param_1                                                                                2020.02.28

            wdt_comp_param_1 Fields

            Bit              Name                                   Description                        Access    Reset
        28:24        cp_wdt_cnt_width        Width of counter in bits less 16.                          RO       0x10

                                                Value                      Description
                                             0x10          Counter width is 32 bits

        23:20        cp_wdt_dflt_top_init    Specifies the initial timeout period that is available     RO        0xF
                                             directly after reset.

                                              Value                     Description
                                             0xf       Initial timeout period is 15 (2**31 cycles).

        19:16        cp_wdt_dflt_top         Specifies the timeout period that is available directly    RO        0xF
                                             after reset.

                                              Value                      Description
                                             0xf        Timeout period is 15 (2**31 cycles).

        12:10        cp_wdt_dflt_rpl         Specifies the reset pulse length in cycles.                RO        0x0

                                               Value                      Description
                                             0x0         Reset pulse length of 2 cycles.

            9:8      cp_wdt_apb_data_width   APB Bus Width                                              RO        0x2

                                               Value                      Description
                                             0x2          APB Data Width is 32 Bits

            7        cp_wdt_pause            Should specify if the pause input is included or not.      RO        0x0
                                             However, this field is always hardwired to 0 so you
                                             can't figure this out by reading this field. The pause
                                             input is included and can be used to pause the
                                             watchdog when the MPU is in debug mode.

            6        cp_wdt_use_fix_top      Specifies if the watchdog uses the pre-defined timeout     RO        0x1
                                             values or if these were overriden with customer values
                                             when the watchdog was configured.

                                             Value                      Description
                                             0x1      Use pre-defined (fixed) timeout values (range
                                                      from 2**16 to 2**31)




Altera Corporation                                                                                         Watchdog Timer

                                                                                                          Send Feedback
<!-- p.25-19 (pdf 3181) -->
cv_5v4
2020.02.28                                                                                 wdt_comp_version     25-19

             Bit             Name                              Description                           Access    Reset
             5       cp_wdt_hc_top      Specifies if the timeout period is programmable or            RO        0x0
                                        hardcoded.

                                         Value                       Description
                                        0x0        Timeout period is programmable.

             4       cp_wdt_hc_rpl      Specifies if the reset pulse length is programmable or        RO        0x1
                                        hardcoded.

                                          Value                      Description
                                        0x1         Reset pulse length is hardcoded.

             3       cp_wdt_hc_rmod     Specifies if response mode (when counter reaches 0)           RO        0x0
                                        is programmable or hardcoded.

                                         Value                       Description
                                        0x0       Output response mode is programmable.

             2       cp_wdt_dual_top    Specifies whether a second timeout period that is             RO        0x1
                                        used for initialization prior to the first kick is present
                                        or not.

                                         Value                       Description
                                        0x1         Second timeout period is present

             1       cp_wdt_dflt_rmod   Specifies default output response mode after reset.           RO        0x0

                                        Value                      Description
                                        0x0       Generate a warm reset request (don't
                                                  generate an interrupt first)

             0       cp_wdt_always_en   Specifies whether watchdog starts after reset or not.         RO        0x0

                                          Value                       Description
                                        0x0          Watchdog disabled on reset



      wdt_comp_version


                      Module Instance                 Base Address                        Register Address
             l4wd0                            0xFFD02000                     0xFFD020F8



 Watchdog Timer                                                                                        Altera Corporation

         Send Feedback
<!-- p.25-20 (pdf 3182) -->
                                                                                                                                  cv_5v4
    25-20         wdt_comp_type                                                                                                2020.02.28

                       Module Instance                        Base Address                           Register Address
            l4wd1                                     0xFFD03000                        0xFFD030F8


                  Offset: 0xF8
                  Access: RO

                                                                 Bit Fields

            31        30       29      28   27   26     25      24       23     22      21    20      19     18         17      16

                                                             wdt_comp_version
                                                              RO 0x3130362A

            15        14       13      12   11   10     9        8        7     6        5    4        3     2          1       0

                                                             wdt_comp_version
                                                              RO 0x3130362A



            wdt_comp_version Fields

            Bit                     Name                                  Description                             Access      Reset
         31:0        wdt_comp_version            ASCII value for each number in the version, followed              RO        0x31303
                                                 by *. For example, 32_30_31_2A represents the                                 62A
                                                 version 2.01*.


      wdt_comp_type


                       Module Instance                        Base Address                           Register Address
            l4wd0                                     0xFFD02000                        0xFFD020FC

            l4wd1                                     0xFFD03000                        0xFFD030FC


                  Offset: 0xFC
                  Access: RO

                                                                 Bit Fields

            31        30       29      28   27   26     25      24       23     22      21    20      19     18         17      16

                                                              wdt_comp_type
                                                              RO 0x44570120

            15        14       13      12   11   10     9        8        7     6        5    4        3     2          1       0

                                                              wdt_comp_type
                                                              RO 0x44570120




Altera Corporation                                                                                                    Watchdog Timer

                                                                                                                     Send Feedback
<!-- p.25-21 (pdf 3183) -->
cv_5v4
2020.02.28                                                                   wdt_comp_type     25-21

             wdt_comp_type Fields

             Bit           Name                       Description                  Access     Reset
         31:0      wdt_comp_type    Designware Component Type number = 0x44_57_      RO      0x44570
                                    01_20.                                                     120




 Watchdog Timer                                                                       Altera Corporation

         Send Feedback
