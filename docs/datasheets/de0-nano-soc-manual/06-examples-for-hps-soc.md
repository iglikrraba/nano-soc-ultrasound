<!-- source: DE0-Nano-SoC_User_manual.pdf | pdf pages 54-65 | printed pages 53 to 64 | revision v1.8, rev.D0 board, 2019-11-07 -->
<!-- cite as: chapter file + printed page, never the PDF page -->

# Chapter 6  Examples for HPS SoC

<!-- p.53 (pdf 54) -->
                                                                               Chapter 6

                                                        Examples for HPS
                                                                                       SoC

This chapter provides several C-code examples based on the Altera SoC Linux built by Yocto
project. These examples demonstrate major features of peripherals connected to HPS interface on
DE0-Nano-SoC board such as users LED/KEY, I2C interfaced G-sensor. All the associated files can
be found in the directory Demonstrations/SOC of the DE0-Nano-SoC System CD. Please refer to
Chapter 5 "Running Linux on the DE0-Nano-SoC board" from the
DE0-Nano-SoC_Getting_Started_Guide.pdf to run Linux on DE0-Nano-SoC board.


◼ Installation of the Demonstrations

To install the demonstrations on the host computer:

Copy the directory Demonstrations into a local directory of your choice. Altera SoC EDS v14.0 is
required for users to compile the c-code project.


  6.1 Hello Program

This demonstration shows how to develop first HPS program with Altera SoC EDS tool. Please
refer to My_First_HPS.pdf from the system CD for more details.

The major procedures to develop and build HPS project are:

              ⚫    Install Altera SoC EDS on the host PC.
              ⚫    Create program .c/.h files with a generic text editor
              ⚫    Create a "Makefile" with a generic text editor
              ⚫    Build the project under Altera SoC EDS




              DE0-Nano-SoC                    53                                    www.terasic.com
              User Manual                                                          November 7, 2019
<!-- p.54 (pdf 55) -->
◼    Program File

The main program for the Hello World demonstration is:




◼    Makefile

A Makefile is required to compile a project. The Makefile used for this demo is:




◼    Compile

Please launch Altera SoC EDS Command Shell to compile a project by executing

                      C:\altera\14.0\embedded\Embedded_Command_Shell.bat

The "cd" command can change the current directory to where the Hello World project is located.


               DE0-Nano-SoC                   54                                    www.terasic.com
               User Manual                                                         November 7, 2019
<!-- p.55 (pdf 56) -->
The "make" command will build the project. The executable file "my_first_hps" will be generated
after the compiling process is successful. The "clean all" command removes all temporary files.

◼    Demonstration Source Code

 •   Build tool: Altera SoC EDS v14.0
 •   Project directory: \Demonstration\SoC\my_first_hps
 •   Binary file: my_first_hps
 •   Build command: make ("make clean" to remove all temporary files)
 •   Execute command: ./my_first_hps

◼    Demonstration Setup

 • Connect a USB cable to the USB-to-UART connector (J4) on the DE0-Nano-SoC board and
     the host PC.
 • Copy the demo file "my_first_hps" into a microSD card under the "/home/root" folder in
     Linux.
 • Insert the booting microSD card into the DE0-Nano-SoC board.
 • Power on the DE0-Nano-SoC board.
 • Launch PuTTY and establish connection to the UART port of Putty. Type "root" to login Altera
     Yocto Linux.
 • Type "./my_first_hps" in the UART terminal of PuTTY to start the program, and the "Hello
     World!" message will be displayed in the terminal.




    6.2 Users LED and KEY

This demonstration shows how to control the users LED and KEY by accessing the register of
GPIO controller through the memory-mapped device driver. The memory-mapped device driver
allows developer to access the system physical memory.

◼    Function Block Diagram

Figure 6-1 shows the function block diagram of this demonstration. The users LED and KEY are
connected to the GPIO1 controller in HPS. The behavior of GPIO controller is controlled by the
register in GPIO controller. The registers can be accessed by application software through the
memory-mapped device driver, which is built into Altera SoC Linux.


              DE0-Nano-SoC                  55                                    www.terasic.com
              User Manual                                                        November 7, 2019
<!-- p.56 (pdf 57) -->
                            Figure 6-1 Block diagram of GPIO demonstration



◼   Block Diagram of GPIO Interface

The HPS provides three general-purpose I/O (GPIO) interface modules. Figure 6-2 shows the block
diagram of GPIO Interface. GPIO[28..0] is controlled by the GPIO0 controller and GPIO[57..29] is
controlled by the GPIO1 controller. GPIO[70..58] and input-only GPI[13..0] are controlled by the
GPIO2 controller.




                              Figure 6-2 Block diagram of GPIO Interface




◼ GPIO Register Block

             DE0-Nano-SoC                      56                                 www.terasic.com
             User Manual                                                         November 7, 2019
<!-- p.57 (pdf 58) -->
The behavior of I/O pin is controlled by the registers in the register block. There are three 32-bit
registers in the GPIO controller used in this demonstration. The registers are:
     ⚫ gpio_swporta_dr: write output data to output I/O pin
     ⚫ gpio_swporta_ddr: configure the direction of I/O pin
     ⚫ gpio_ext_porta: read input data of I/O input pin

The gpio_swporta_ddr configures the LED pin as output pin and drives it high or low by writing
data to the gpio_swporta_dr register. The first bit (least significant bit) of gpio_swporta_dr
controls the direction of first IO pin in the associated GPIO controller and the second bit controls
the direction of second IO pin in the associated GPIO controller and so on. The value "1" in the
register bit indicates the I/O direction is output, while the value "0" in the register bit indicates the
I/O direction is input.

The first bit of gpio_swporta_dr register controls the output value of first I/O pin in the associated
GPIO controller, the second bit controls the output value of second I/O pin in the associated GPIO
controller and so on. The value "1" in the register bit indicates the output value is high, and the
value "0" indicates the output value is low.

The status of KEY can be queried by reading the value of gpio_ext_porta register. The first bit
represents the input status of first IO pin in the associated GPIO controller, and the second bit
represents the input status of second IO pin in the associated GPIO controller and so on. The value
"1" in the register bit indicates the input state is high, and the value "0" indicates the input state is
low.

◼    GPIO Register Address Mapping

The registers of HPS peripherals are mapped to HPS base address space 0xFC000000 with 64KB
size. The registers of the GPIO1 controller are mapped to the base address 0xFF708000 with 4KB
size, and the registers of the GPIO2 controller are mapped to the base address 0xFF70A000 with
4KB size, as shown in Figure 6-3.




               DE0-Nano-SoC                     57                                        www.terasic.com
               User Manual                                                               November 7, 2019
<!-- p.58 (pdf 59) -->
                                    Figure 6-3 GPIO address map


◼   Software API

Developers can use the following software API to access the register of GPIO controller.

    ⚫   open: open memory mapped device driver
    ⚫   mmap: map physical memory to user space
    ⚫   alt_read_word: read a value from a specified register
    ⚫   alt_write_word: write a value into a specified register
    ⚫   munmap: clean up memory mapping
    ⚫   close: close device driver.

Developers can also use the following MACRO to access the register

    ⚫   alt_setbits_word: set specified bit value to one for a specified register
    ⚫   alt_clrbits_word: set specified bit value to zero for a specified register

The program must include the following header files to use the above API to access the registers of
GPIO controller.

                             #include <stdio.h>
                             #include <unistd.h>
                             #include <fcntl.h>



              DE0-Nano-SoC                     58                                     www.terasic.com
              User Manual                                                            November 7, 2019
<!-- p.59 (pdf 60) -->
                            #include <sys/mman.h>
                            #include "hwlib.h"
                            #include "socal/socal.h"
                            #include "socal/hps.h"
                            #include "socal/alt_gpio.h"


◼ LED and KEY Control

Figure 6-4 shows the HPS users LED and KEY pin assignment for the DE0-NANO-SoC board.
The LED is connected to HPS_GPIO53 and the KEY is connected to HPS_GPIO54. They are
controlled by the GPIO1 controller, which also controls HPS_GPIO29 ~ HPS_GPIO57.




                            Figure 6-4 Pin assignment of LED and KEY


Figure 6-5 shows the gpio_swporta_ddr register of the GPIO1 controller. The bit-0 controls the
pin direction of HPS_GPIO29. The bit-24 controls the pin direction of HPS_GPIO53, which
connects to HPS_LED, the bit-25 controls the pin direction of HPS_GPIO54, which connects to
HPS_KEY , and so on. The pin direction of HPS_LED and HPS_KEY are controlled by the bit-24
and bit-25 in the gpio_swporta_ddr register of the GPIO1 controller, respectively. Similarly, the
output status of HPS_LED is controlled by the bit-24 in the gpio_swporta_dr register of the
GPIO1 controller. The status of KEY can be queried by reading the value of the bit-24 in the
gpio_ext_porta register of the GPIO1 controller.




                  Figure 6-5 gpio_swporta_ddr register in the GPIO1 controller


             DE0-Nano-SoC                   59                                     www.terasic.com
             User Manual                                                          November 7, 2019
<!-- p.60 (pdf 61) -->
The following mask is defined in the demo code to control LED and KEY direction and LED’s
output value.

       #define USER_IO_DIR             (0x01000000)

       #define BIT_LED                 (0x01000000)

       #define BUTTON_MASK             (0x02000000)

The following statement is used to configure the LED associated pins as output pins.

                alt_setbits_word( ( virtual_base +
                ( ( uint32_t )( ALT_GPIO1_SWPORTA_DDR_ADDR ) &
                ( uint32_t )( HW_REGS_MASK ) ) ), USER_IO_DIR );

The following statement is used to turn on the LED.

               alt_setbits_word( ( virtual_base +
               ( ( uint32_t )( ALT_GPIO1_SWPORTA_DR_ADDR ) &
               ( uint32_t )( HW_REGS_MASK ) ) ), BIT_LED );

The following statement is used to read the content of gpio_ext_porta register. The bit mask is used
to check the status of the key.

           alt_read_word( ( virtual_base +
           ( ( uint32_t )( ALT_GPIO1_EXT_PORTA_ADDR ) &
           ( uint32_t )( HW_REGS_MASK ) ) ) );

◼    Demonstration Source Code

 •   Build tool: Altera SoC EDS V14.0
 •   Project directory: \Demonstration\SoC\hps_gpio
 •   Binary file: hps_gpio
 •   Build command: make ('make clean' to remove all temporal files)
 •   Execute command: ./hps_gpio

◼    Demonstration Setup

 • Connect a USB cable to the USB-to-UART connector (J4) on the DE0-Nano-SoC board and
    the host PC.
 • Copy the executable file "hps_gpio" into the microSD card under the "/home/root" folder in
    Linux.

              DE0-Nano-SoC                    60                                        www.terasic.com
              User Manual                                                              November 7, 2019
<!-- p.61 (pdf 62) -->
 • Insert the booting micro SD card into the DE0-Nano-SoC board.
 • Power on the DE0-Nano-SoC board.
 • Launch PuTTY and establish connection to the UART port of Putty. Type "root" to login Altera
     Yocto Linux.
 • Type "./hps_gpio " in the UART terminal of PuTTY to start the program.




 • HPS_LED will flash twice and users can control the user LED with push-button.
 • Press HPS_KEY to light up HPS_LED.
 • Press "CTRL + C" to terminate the application.



    6.3 I2C Interfaced G-sensor

This demonstration shows how to control the G-sensor by accessing its registers through the built-in
I2C kernel driver in Altera Soc Yocto Powered Embedded Linux.

◼    Function Block Diagram

Figure 6-6 shows the function block diagram of this demonstration. The G-sensor on the
DE0-Nano-SoC board is connected to the I2C0 controller in HPS. The G-Sensor I2C 7-bit device
address is 0x53. The system I2C bus driver is used to access the register files in the G-sensor. The
G-sensor interrupt signal is connected to the PIO controller. This demonstration uses polling method
to read the register data.




              DE0-Nano-SoC                    61                                      www.terasic.com
              User Manual                                                            November 7, 2019
<!-- p.62 (pdf 63) -->
                      Figure 6-6 Block diagram of the G-sensor demonstration



◼    I2C Driver

The procedures to read a register value from G-sensor register files by the existing I2C bus driver in
the system are:

     1. Open I2C bus driver "/dev/i2c-0": file = open("/dev/i2c-0", O_RDWR);
     2. Specify G-sensor's I2C address 0x53: ioctl(file, I2C_SLAVE, 0x53);
     3. Specify desired register index in g-sensor: write(file, &Addr8, sizeof(unsigned char));
     4. Read one-byte register value: read(file, &Data8, sizeof(unsigned char));

The G-sensor I2C bus is connected to the I2C0 controller, as shown in the Figure 6-7. The driver
name given is '/dev/i2c-0'.




                              Figure 6-7 Connection of HPS I2C signals


The step 4 above can be changed to the following to write a value into a register.

                             write(file, &Data8, sizeof(unsigned char));

The step 4 above can also be changed to the following to read multiple byte values.

                  read(file, &szData8, sizeof(szData8)); // where szData is an array of bytes

The step 4 above can be changed to the following to write multiple byte values.



              DE0-Nano-SoC                     62                                      www.terasic.com
              User Manual                                                             November 7, 2019
<!-- p.63 (pdf 64) -->
                 write(file, &szData8, sizeof(szData8)); // where szData is an array of bytes


◼    G-sensor Control

The ADI ADXL345 provides I2C and SPI interfaces. I2C interface is selected by setting the CS pin
to high on the DE0-Nano-SoC board.

The ADI ADXL345 G-sensor provides user-selectable resolution up to 13-bit ± 16g. The
resolution can be configured through the DATA_FORAMT(0x31) register. The data format in this
demonstration is configured as:

     ⚫   Full resolution mode
     ⚫   ± 16g range mode
     ⚫   Left-justified mode

The X/Y/Z data value can be derived from the DATAX0(0x32), DATAX1(0x33), DATAY0(0x34),
DATAY1(0x35), DATAZ0(0x36), and DATAX1(0x37) registers. The DATAX0 represents the least
significant byte and the DATAX1 represents the most significant byte. It is recommended to
perform multiple-byte read of all registers to prevent change in data between sequential registers
read. The following statement reads 6 bytes of X, Y, or Z value.

            read(file, szData8, sizeof(szData8)); // where szData is an array of six-bytes


◼    Demonstration Source Code

 •   Build tool: Altera SoC EDS v14.0
 •   Project directory: \Demonstration\SoC\hps_gsensor
 •   Binary file: gsensor
 •   Build command: make ('make clean' to remove all temporal files)
 •   Execute command: ./gsensor [loop count]

◼    Demonstration Setup

 • Connect a USB cable to the USB-to-UART connector (J4) on the DE0-Nano-SoC board and
     the host PC.
 • Copy the executable file "gsensor" into the microSD card under the "/home/root" folder in
     Linux.
 • Insert the booting microSD card into the DE0-Nano-SoC board.
 • Power on the DE0-Nano-SoC board.


              DE0-Nano-SoC                     63                                       www.terasic.com
              User Manual                                                              November 7, 2019
<!-- p.64 (pdf 65) -->
• Launch PuTTY to establish connection to the UART port of DE0-Nano-SoC board. Type
   "root" to login Yocto Linux.
• Execute "./gsensor" in the UART terminal of PuTTY to start the G-sensor polling.
• The demo program will show the X, Y, and Z values in the PuTTY, as shown in Figure 6-8.




                   Figure 6-8 Terminal output of the G-sensor demonstration


• Press "CTRL + C" to terminate the program.




            DE0-Nano-SoC                   64                                   www.terasic.com
            User Manual                                                        November 7, 2019
