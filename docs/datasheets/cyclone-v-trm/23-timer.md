<!-- source: cv_5v4.pdf | pdf pages 3148-3162 | printed pages 24-1 to 24-15 | revision 5v4 (2020.02.28, Quartus Prime 20.1) -->
<!-- cite as: chapter file + printed page, never the PDF page -->

# 24. Timer

<!-- no printed page (pdf 3148) -->
        2020.02.28
                                                                                                                                                     Timer
                                                                                                                                                                         24
       cv_5v4                       Subscribe                 Send Feedback


                The hard processor system (HPS) provides four 32-bit general-purpose timers connected to the level 4
                (L4) peripheral bus.The timers optionally generate an interrupt when the 32-bit binary count-down timer
                reaches zero. The timers are instances of the Synopsys DesignWare APB Timers (DW_apb_timers)
                peripheral. (65)


                Related Information
                Cortex-A9 Microprocessor Unit Subsystem on page 10-1
                The MPU subsystem provides additional timers. For more information about the timers in the MPU, refer
                to the Cortex-A9 MPU chapter.


    Features of the Timer
                • Supports interrupt generation
                • Supports free-running mode
                • Supports user-defined count mode


    Timer Block Diagram and System Integration
                Each timer includes a slave interface for control and status register (CSR) access, a register block, and a
                programmable 32-bit down counter that generates interrupts on reaching zero. The timer operates on a
                single clock domain driven by the clock manager.




      (65)
             Portions © 2017 Synopsys, Inc. Used with permission. All rights reserved. Synopsys & DesignWare are
             registered trademarks of Synopsys, Inc. All documentation is provided "as is" and without any warranty.
             Synopsys expressly disclaims any and all warranties, express, implied, or otherwise, including the implied
             warranties of merchantability, fitness for a particular purpose, and non-infringement, and any warranties
             arising out of a course of dealing or usage of trade.
             Paragraphs marked with the dagger (†) symbol are Synopsys Proprietary. Used with permission.

     Intel Corporation. All rights reserved. Intel, the Intel logo, Altera, Arria, Cyclone, Enpirion, MAX, Nios, Quartus and Stratix words and logos are trademarks of
     Intel Corporation or its subsidiaries in the U.S. and/or other countries. Intel warrants performance of its FPGA and semiconductor products to current                 ISO
     specifications in accordance with Intel's standard warranty, but reserves the right to make changes to any products and services at any time without notice.        9001:2015
     Intel assumes no responsibility or liability arising out of the application or use of any information, product, or service described herein except as expressly     Registered
     agreed to in writing by Intel. Intel customers are advised to obtain the latest version of device specifications before relying on any published information
     and before placing orders for products or services.
     *Other names and brands may be claimed as the property of others.

www.altera.com
101 Innovation Drive, San Jose, CA 95134
<!-- p.24-2 (pdf 3149) -->
                                                                                                                         cv_5v4
    24-2       Functional Description of the Timer                                                                    2020.02.28

      Figure 24-1: Timer Block Diagram


                                                                           Timer
                                  Reset                             Interrupt and       Interrupt
                                                                                                    MPU
                                 Manager                         System Reset Control

                                  Clock
                                 Manager                            Register Block


                                                                    Slave Interface

                                            L4 Peripheral Bus (osc1_clk)




      Functional Description of the Timer
               The 32-bit timer counts down from a programmed value and generates an interrupt when the count
               reaches zero. The timer has an independent clock input connected to the system clock signal or to an
               external clock source. †
               The timer supports the following modes of operation:
               • Free-running mode—decrementing from the maximum value (0xFFFFFFFF). Reloads maximum value
                 upon reaching zero.
               • User-defined count mode—generates a periodic interrupt. Decrements from the user-defined count
                 value loaded from the timer1 load count register (timer1loadcount). Reloads the user-defined count
                 upon reaching zero.
               The initial value for the timer (that is, the value from which it counts down) is loaded into the timer by the
               timer1loadcount register. The following events can cause a timer to load the initial count from the
               timer1loadcount register: †

               • Timer is enabled after being reset or disabled
               • Timer counts down to 0




Altera Corporation                                                                                                      Timer

                                                                                                             Send Feedback
<!-- p.24-3 (pdf 3150) -->
cv_5v4
2020.02.28                                                                                                    Clocks      24-3

      Clocks

      Table 24-1: Timer Clock Characteristics

                            Timer                             System Clock                            Notes

             OSC1 timer 0
                                                      osc1_clk                                          —
             OSC1 timer 1

             SP timer 0
                                                                                     Timer must be disabled if clock
                                                      l4_sp_clk
                                                                                     frequency changes
             SP timer 1


                The timers above are labeled according to the clock it receives. OSC timers receive the oscillator clock
                osc1_clk and the SP timers receives the l4 slave peripheral clock l4_sp_clk .

                SP timer 0 and SP timer 1 must be disabled before l4_sp_clk is changed to another frequency. You can
                then re-enable the timer once the clock frequency change takes effect. You cannot change the frequency of
                OSC1 timer 0 and OSC1 timer 1.
                Related Information
                Clock Manager on page 3-1
                For more information about clock performance, refer to the Clock Manager chapter.

      Resets
                The timers are reset by a cold or warm reset. Resetting the timers produces the following results in the
                following order:
                1. The timer is disabled.
                2. The interrupt is enabled.
                3. The timer enters free-running mode.
                4. The timer count load register value is set to zero.

      Interrupts
                The timer1 interrupt status (timer1intstat) and timer1 end of interrupt (timer1eoi) registers handle
                the interrupts. The timer1intstat register allows you to read the status of the interrupt. Reading from the
                timer1eoi register clears the interrupt. †

                The timer1 control register (timer1controlreg) contains the timer1 interrupt mask bit
                (timer1_interrupt_mask) to mask the interrupt. In both the free-running and user-defined count modes
                of operation, the timer generates an interrupt signal when the timer count reaches zero and the interrupt
                mask bit of the control register is high.
                If the timer interrupt is set, then it is cleared when the timer is disabled.

      FPGA Interface
                The timer interrupts can be routed to the FPGA interface. You can configure and route the interrupts
                when you instantiate the HPS component in Platform Designer (Standard).


 Timer                                                                                                          Altera Corporation

         Send Feedback
<!-- p.24-4 (pdf 3151) -->
                                                                                                                      cv_5v4
    24-4       FPGA Interface                                                                                      2020.02.28

               Related Information
               Interrupts on page 28-5
               For more information about configuring and routing timer interrupts, refer to the interrupt section of
               theInstantiating the HPS Component chapter in the Hard Processor System Technical Reference Manual.




Altera Corporation                                                                                                  Timer

                                                                                                          Send Feedback
<!-- p.24-5 (pdf 3152) -->
cv_5v4
2020.02.28                                                                            Timer Programming Model        24-5



      Timer Programming Model
      Initialization
              To initialize the timer, perform the following steps: †
              1. Initialize the timer through the timer1controlreg register: †
                 • Disable the timer by writing a 0 to the timer1 enable bit (timer1_enable) of the
                   timer1controlreg register. †

                 Note: Before writing to a timer1 load count register (timer1loadcount), you must disable the timer
                       by writing a 0 to the timer1_enable bit of the timer1controlreg register to avoid potential
                       synchronization problems. †
                 • Program the timer mode—user-defined count or free-running—by writing a 0 or 1, respectively, to
                   the timer1 mode bit (timer1_mode) of the timer1controlreg register. †
                 • Set the interrupt mask as either masked or not masked by writing a 1 or 0, respectively, to the
                    timer1_interrupt_mask bit of the timer1controlreg register. †
              2. Load the timer counter value into the timer1loadcount register. †
              3. Enable the timer by writing a 1 to the timer1_enable bit of the timer1controlreg register. †

      Enabling the Timer
              When a timer transitions to the enabled state, the current value of timer1loadcount register is loaded
              into the timer counter. †
              1. To enable the timer, write a 1 to the timer1_enable bit of the timer1controlreg register.

      Disabling the Timer
              When the timer enable bit is cleared to 0, the timer counter and any associated registers in the timer clock
              domain, are asynchronously reset. †
              1. To disable the timer, write a 0 to the timer1_enable bit. †

      Loading the Timer Countdown Value
              When a timer counter is enabled after being reset or disabled, the count value is loaded from the
              timer1loadcount register; this occurs in both free-running and user-defined count modes. †

              When a timer counts down to 0, it loads one of two values, depending on the timer operating mode: †
              • User-defined count mode—timer loads the current value of the timer1loadcount register. Use this
                mode if you want a fixed, timed interrupt. Designate this mode by writing a 1 to the timer1_mode bit
                of the timer1controlreg register. †
              • Free-running mode—timer loads the maximum value (0xFFFFFFFF). The timer max count value
                allows for a maximum amount of time to reprogram or disable the timer before another interrupt
                occurs. Use this mode if you want a single timed interrupt. Enable this mode by writing a 0 to the
                timer1_mode bit of the timer1controlreg register. †




 Timer                                                                                                    Altera Corporation

         Send Feedback
<!-- p.24-6 (pdf 3153) -->
                                                                                                                        cv_5v4
    24-6       Servicing Interrupts                                                                                  2020.02.28

      Servicing Interrupts
      Clearing the Interrupt
               An active timer interrupt can be cleared in two ways.
               1. If you clear the interrupt at the same time as the timer reaches 0, the interrupt remains asserted. This
                  action happens because setting the timer interrupt takes precedence over clearing the interrupt. †
               2. To clear an active timer interrupt, read the timer1eoi register or disable the timer. When the timer is
                  enabled, its interrupt remains asserted until it is cleared by reading the timer1eoi register. †

      Checking the Interrupt Status
               You can query the interrupt status of the timer without clearing its interrupt.
               1. To check the interrupt status, read the timer1intstat register. †

      Masking the Interrupt
               The timer interrupt can be masked using the timer1controlreg register.
               To mask an interrupt, write a 1 to the timer1_interrupt_mask bit of the timer1controlreg register. †


      Timer Address Map and Register Definitions
               The address map and register definitions for the HPS-FPGA bridges consist of the following regions:
               •     OSC1 Timer Module 0
               •     OSC1 Timer Module 1
               •     SP Timer Module 0
               •     SP Timer Module 1
               Related Information
               • Introduction to the Hard Processor System on page 2-1
                 For more information, refer to the Introduction to the Hard Processor System chapter.
               • https://www.intel.com/content/www/us/en/programmable/hps/cyclone-v/hps.html

      Timer Module Address Map
               Registers in the timer module. The timer IP core supports multiple timers but it is configured for just one
               timer. The term Timer1 refers to this one timer in the IP core and not the module instance.


                            Module Instance                                             Base Address
           sptimer0                                               0xFFC08000

           sptimer1                                               0xFFC09000

           osc1timer0                                             0xFFD00000

           osc1timer1                                             0xFFD01000




Altera Corporation                                                                                                     Timer

                                                                                                            Send Feedback
<!-- p.24-7 (pdf 3154) -->
cv_5v4
2020.02.28                                                                                   timer1loadcount       24-7

             Timer Module

                   Register              Offset    Width Acces    Reset Value                  Description
                                                           s
             timer1loadcount on           0x0       32      RW          0x0     Timer1 Load Count Register
             page 24-7

             timer1currentval on          0x4       32      RO          0x0     Timer1 Current Value Register
             page 24-8

             timer1controlreg on          0x8       32      RW          0x0     Timer1 Control Register
             page 24-9

             timer1eoi on page 24-        0xC       32      RO          0x0     Timer1 End-of-Interrupt Register
             10

             timer1intstat on page        0x10      32      RO          0x0     Timer1 Interrupt Status Register
             24-11

             timersintstat on page        0xA0      32      RO          0x0     Timers Interrupt Status Register
             24-12

             timerseoi on page 24-        0xA4      32      RO          0x0     Timers End-of-Interrupt Register
             13

             timersrawintstat on          0xA8      32      RO          0x0     Timers Raw Interrupt Status
             page 24-14                                                         Register
             timerscompversion on         0xAC      32      RO    0x3230352A    Timers Component Version
             page 24-15                                                         Register


      timer1loadcount
                Used to load counter value into Timer1


                     Module Instance                     Base Address                      Register Address
             sptimer0                             0xFFC08000                  0xFFC08000

             sptimer1                             0xFFC09000                  0xFFC09000

             osc1timer0                           0xFFD00000                  0xFFD00000

             osc1timer1                           0xFFD01000                  0xFFD01000


                Offset: 0x0
                Access: RW




 Timer                                                                                                  Altera Corporation

         Send Feedback
<!-- p.24-8 (pdf 3155) -->
                                                                                                                                  cv_5v4
    24-8          timer1currentval                                                                                             2020.02.28

                                                                  Bit Fields

            31        30        29      28   27   26     25      24       23     22      21    20      19     18         17     16

                                                              timer1loadcount
                                                                   RW 0x0

            15        14        13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                              timer1loadcount
                                                                   RW 0x0



            timer1loadcount Fields

            Bit                      Name                                  Description                             Access     Reset
           31:0      timer1loadcount              Value to be loaded into Timer1. This is the value from            RW         0x0
                                                  which counting commences. Any value written to this
                                                  register is loaded into the associated timer.


      timer1currentval
                  Provides current value of Timer1


                       Module Instance                         Base Address                           Register Address
            sptimer0                                   0xFFC08000                        0xFFC08004

            sptimer1                                   0xFFC09000                        0xFFC09004

            osc1timer0                                 0xFFD00000                        0xFFD00004

            osc1timer1                                 0xFFD01000                        0xFFD01004


                  Offset: 0x4
                  Access: RO

                                                                  Bit Fields

            31        30        29      28   27   26     25      24       23     22      21    20      19     18         17     16

                                                              timer1currentval
                                                                   RO 0x0

            15        14        13      12   11   10     9        8        7     6        5    4        3     2          1      0

                                                              timer1currentval
                                                                   RO 0x0




Altera Corporation                                                                                                              Timer

                                                                                                                      Send Feedback
<!-- p.24-9 (pdf 3156) -->
cv_5v4
2020.02.28                                                                                             timer1controlreg       24-9

             timer1currentval Fields

             Bit                      Name                                Description                             Access     Reset
         31:0         timer1currentval             Current value of Timer1.                                        RO         0x0



      timer1controlreg
                   This register controls enabling, operating mode (free-running or user-defined-count), and interrupt mask
                   of Timer1. You can program this register to enable or disable Timer1 and to control its mode of operation.


                        Module Instance                        Base Address                          Register Address
             sptimer0                                   0xFFC08000                      0xFFC08008

             sptimer1                                   0xFFC09000                      0xFFC09008

             osc1timer0                                 0xFFD00000                      0xFFD00008

             osc1timer1                                 0xFFD01000                      0xFFD01008


                   Offset: 0x8
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                 Bit Fields

             31        30        29      28   27   26     25     24      23     22      21    20      19     18         17     16

                                                                 Reserved

             15        14        13      12   11   10     9      8        7     6        5    4        3      2         1       0

                                                    Reserved                                               timer timer       timer1_
                                                                                                              1_   1_         enable
                                                                                                           inter mode
                                                                                                                             RW 0x0
                                                                                                           rupt_
                                                                                                                   RW
                                                                                                            mask
                                                                                                                  0x0
                                                                                                              RW
                                                                                                             0x0




 Timer                                                                                                              Altera Corporation

         Send Feedback
<!-- p.24-10 (pdf 3157) -->
                                                                                                                          cv_5v4
    24-10         timer1eoi                                                                                            2020.02.28

            timer1controlreg Fields

            Bit                 Name                                  Description                          Access     Reset
            2        timer1_interrupt_mask      Timer1 interrupt mask                                        RW        0x0

                                                  Value                      Description
                                                0x0        interrupt not masked (enabled)
                                                0x1        interrupt masked (disabled)

            1        timer1_mode                Sets operating mode. NOTE: You must set the                  RW        0x0
                                                timer1loadcount register to all ones before enabling
                                                the timer in free-running mode.

                                                  Value                      Description
                                                0x0           Free-running mode
                                                0x1           User-defined count mode

            0        timer1_enable              Timer1 enable/disable bit.                                   RW        0x0

                                                      Value                    Description
                                                0x0              Timer1 Disabled
                                                0x1              Timer1 Enabled



      timer1eoi
                  Clears Timer1 interrupt when read.


                       Module Instance                        Base Address                       Register Address
            sptimer0                                   0xFFC08000                   0xFFC0800C

            sptimer1                                   0xFFC09000                   0xFFC0900C

            osc1timer0                                 0xFFD00000                   0xFFD0000C

            osc1timer1                                 0xFFD01000                   0xFFD0100C


                  Offset: 0xC
                  Access: RO
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.




Altera Corporation                                                                                                      Timer

                                                                                                               Send Feedback
<!-- p.24-11 (pdf 3158) -->
cv_5v4
2020.02.28                                                                                                  timer1intstat       24-11

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19      18         17      16

                                                                  Reserved

             15        14       13      12   11   10     9        8        7     6        5    4        3      2          1       0

                                                             Reserved                                                          timer1eo
                                                                                                                                   i
                                                                                                                                RO 0x0



             timer1eoi Fields

             Bit                     Name                                  Description                              Access     Reset
             0       timer1eoi                    Reading from this register clears the interrupt from               RO          0x0
                                                  Timer1 and returns 0.


      timer1intstat
                   Provides the interrupt status of Timer1 after masking.


                        Module Instance                        Base Address                           Register Address
             sptimer0                                  0xFFC08000                        0xFFC08010

             sptimer1                                  0xFFC09000                        0xFFC09010

             osc1timer0                                0xFFD00000                        0xFFD00010

             osc1timer1                                0xFFD01000                        0xFFD01010


                   Offset: 0x10
                   Access: RO
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19      18         17      16

                                                                  Reserved

             15        14       13      12   11   10     9        8        7     6        5    4        3      2          1       0

                                                             Reserved                                                          timer1in
                                                                                                                                 tstat
                                                                                                                                RO 0x0




 Timer                                                                                                                Altera Corporation

         Send Feedback
<!-- p.24-12 (pdf 3159) -->
                                                                                                                                     cv_5v4
    24-12         timersintstat                                                                                                   2020.02.28

            timer1intstat Fields

            Bit                     Name                                     Description                             Access     Reset
            0        timer1intstat               Provides the interrupt status for Timer1. The status                 RO          0x0
                                                 reported is after the interrupt mask has been applied.
                                                 Reading from this register does not clear any active
                                                 interrupts.

                                                   Value                         Description
                                                  0x0           Timer1 interrupt is not active
                                                  0x1           Timer1 interrupt is active



      timersintstat
                  Provides the interrupt status for all timers after masking. Because there is only Timer1 in this module
                  instance, this status is the same as timer1intstat.


                       Module Instance                           Base Address                           Register Address
            sptimer0                                    0xFFC08000                         0xFFC080A0

            sptimer1                                    0xFFC09000                         0xFFC090A0

            osc1timer0                                  0xFFD00000                         0xFFD000A0

            osc1timer1                                  0xFFD01000                         0xFFD010A0


                  Offset: 0xA0
                  Access: RO
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                    Bit Fields

            31        30       29      28   27    26      25        24      23     22      21    20      19     18         17      16

                                                                    Reserved

            15        14       13      12   11    10       9        8        7     6        5    4        3     2          1       0

                                                               Reserved                                                         timersin
                                                                                                                                  tstat
                                                                                                                                 RO 0x0




Altera Corporation                                                                                                                 Timer

                                                                                                                        Send Feedback
<!-- p.24-13 (pdf 3160) -->
cv_5v4
2020.02.28                                                                                                      timerseoi        24-13

             timersintstat Fields

             Bit                     Name                                    Description                             Access     Reset
             0       timersintstat                Provides the interrupt status for Timer1. Because                   RO          0x0
                                                  there is only Timer1 in this module instance, this
                                                  status is the same as timer1intstat. The status reported
                                                  is after the interrupt mask has been applied. Reading
                                                  from this register does not clear any active interrupts.

                                                       Value                      Description
                                                  0x0             timer_intr is not active
                                                  0x1             timer_intr is active



      timerseoi
                   Clears Timer1 interrupt when read. Because there is only Timer1 in this module instance, reading this
                   register has the same effect as reading timer1eoi.


                        Module Instance                          Base Address                           Register Address
             sptimer0                                   0xFFC08000                         0xFFC080A4

             sptimer1                                   0xFFC09000                         0xFFC090A4

             osc1timer0                                 0xFFD00000                         0xFFD000A4

             osc1timer1                                 0xFFD01000                         0xFFD010A4


                   Offset: 0xA4
                   Access: RO
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                    Bit Fields

             31        30       29      28   27   26      25        24      23     22      21    20      19     18         17      16

                                                                    Reserved

             15        14       13      12   11   10       9        8        7     6        5    4        3     2          1       0

                                                               Reserved                                                         timerseo
                                                                                                                                    i
                                                                                                                                 RO 0x0




 Timer                                                                                                                 Altera Corporation

         Send Feedback
<!-- p.24-14 (pdf 3161) -->
                                                                                                                                   cv_5v4
    24-14         timersrawintstat                                                                                              2020.02.28

            timerseoi Fields

            Bit                     Name                                   Description                             Access     Reset
            0        timerseoi                   Reading from this register clears the interrupt all                RO          0x0
                                                 timers and returns 0. Because there is only Timer1 in
                                                 this module instance, reading this register has the
                                                 same effect as reading timer1eoi.


      timersrawintstat
                  Provides the interrupt status for all timers before masking. Note that there is only Timer1 in this module
                  instance.


                       Module Instance                         Base Address                           Register Address
            sptimer0                                   0xFFC08000                        0xFFC080A8

            sptimer1                                   0xFFC09000                        0xFFC090A8

            osc1timer0                                 0xFFD00000                        0xFFD000A8

            osc1timer1                                 0xFFD01000                        0xFFD010A8


                  Offset: 0xA8
                  Access: RO
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                  Bit Fields

            31        30       29      28   27    26     25       24      23     22      21    20      19     18         17      16

                                                                  Reserved

            15        14       13      12   11    10     9        8        7     6        5    4        3     2          1       0

                                                             Reserved                                                         timersra
                                                                                                                              wintstat
                                                                                                                               RO 0x0




Altera Corporation                                                                                                               Timer

                                                                                                                      Send Feedback
<!-- p.24-15 (pdf 3162) -->
cv_5v4
2020.02.28                                                                                               timerscompversion        24-15

             timersrawintstat Fields

             Bit                     Name                                     Description                             Access      Reset
             0       timersrawintstat             Provides the interrupt status for Timer1. Because                    RO          0x0
                                                  there is only Timer1 in this module instance, this
                                                  status is the same as timer1intstat. The status reported
                                                  is before the interrupt mask has been applied.
                                                  Reading from this register does not clear any active
                                                  interrupts.

                                                    Value                         Description
                                                  0x0            Timer1 interrupt is not active
                                                  0x1            Timer1 interrupt is active



      timerscompversion


                        Module Instance                           Base Address                           Register Address
             sptimer0                                   0xFFC08000                          0xFFC080AC

             sptimer1                                   0xFFC09000                          0xFFC090AC

             osc1timer0                                 0xFFD00000                          0xFFD000AC

             osc1timer1                                 0xFFD01000                          0xFFD010AC


                   Offset: 0xAC
                   Access: RO

                                                                     Bit Fields

             31        30       29      28   27   26      25        24       23     22      21    20      19     18         17      16

                                                                timerscompversion
                                                                  RO 0x3230352A

             15        14       13      12   11   10        9        8        7     6        5    4        3     2          1       0

                                                                timerscompversion
                                                                  RO 0x3230352A



             timerscompversion Fields

             Bit                     Name                                     Description                             Access      Reset
         31:0        timerscompversion            Current revision number of the timers component.                     RO        0x32303
                                                                                                                                   52A



 Timer                                                                                                                  Altera Corporation

         Send Feedback
