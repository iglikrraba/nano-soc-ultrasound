<!-- source: DE0-Nano-SoC_User_manual.pdf | pdf pages 8-12 | printed pages 7 to 11 | revision v1.8, rev.D0 board, 2019-11-07 -->
<!-- cite as: chapter file + printed page, never the PDF page -->

# Chapter 2  Introduction of the DE0-Nano-SoC Board

<!-- p.7 (pdf 8) -->
                                                                                   Chapter 2

                                                          Introduction of the
                                               DE0-Nano-SoC Board

This chapter provides an introduction to the features and design characteristics of the board.


2.1 Layout and Components

Figure 2-1 and Figure 2-2 shows a photograph of the board. It depicts the layout of the board and
indicates the location of the connectors and key components.




                      Figure 2-1 DE0-Nano-SoC development board (top view)




              DE0-Nano-SoC                     7                                        www.terasic.com
              User Manual                                                              November 7, 2019
<!-- p.8 (pdf 9) -->
                   Figure 2-2 DE0-Nano-SoC development board (bottom view)



The DE0-Nano-SoC board has many features that allow users to implement a wide range of
designed circuits, from simple circuits to various multimedia projects.

The following hardware is provided on the board:


◼ FPGA

⚫   Altera Cyclone® V SE 5CSEMA4U23C6N device
⚫   Serial configuration device – EPCS
⚫   USB-Blaster II onboard for programming; JTAG Mode
⚫   2 push-buttons
⚫   4 slide switches
⚫   8 green user LEDs
⚫   Three 50MHz clock sources from the clock generator
⚫   Two 40-pin expansion header
⚫   One Arduino expansion header (Uno R3 compatibility), can connect with Arduino shields.
⚫   One 10-pin Analog input expansion header. (shared with Arduino Analog input)
⚫   A/D converter, 4-wire SPI interface with FPGA


             DE0-Nano-SoC                    8                                    www.terasic.com
             User Manual                                                         November 7, 2019
<!-- p.9 (pdf 10) -->
◼ HPS (Hard Processor System)

⚫   925MHz Dual-core ARM Cortex-A9 processor
⚫   1GB DDR3 SDRAM (32-bit data bus)
⚫   1 Gigabit Ethernet PHY with RJ45 connector
⚫   port USB OTG, USB Micro-AB connector
⚫   Micro SD card socket
⚫   Accelerometer (I2C interface + interrupt)
⚫   UART to USB, USB Mini-B connector
⚫   Warm reset button and cold reset button
⚫   One user button and one user LED
⚫   LTC 2x7 expansion header


2.2 Block Diagram of the DE0-Nano-SoC Board

Figure 2-3 is the block diagram of the board. All the connections are established through the
Cyclone V SoC FPGA device to provide maximum flexibility for users. Users can configure the
FPGA to implement any system design.




             DE0-Nano-SoC                  9                                    www.terasic.com
             User Manual                                                       November 7, 2019
<!-- p.10 (pdf 11) -->
                             Figure 2-3 Block diagram of DE0-Nano-SoC



Detailed information about Figure 2-3 are listed below.


FPGA Device

⚫   Cyclone V SoC 5CSEMA4U23C6N Device
⚫   Dual-core ARM Cortex-A9 (HPS)
⚫   40K programmable logic elements
⚫   2,460 Kbits embedded memory
⚫   5 fractional PLLs
⚫   2 hard memory controllers

Configuration and Debug

⚫   Serial configuration device – EPCS on FPGA
⚫   Onboard USB-Blaster II (Mini-B USB connector)



              DE0-Nano-SoC                   10                          www.terasic.com
              User Manual                                               November 7, 2019
<!-- p.11 (pdf 12) -->
Memory Device

⚫   1GB (2x256Mx16) DDR3 SDRAM on HPS
⚫   Micro SD card socket on HPS

Communication

⚫   One USB 2.0 OTG (ULPI interface with USB Micro-AB connector)
⚫   UART to USB (USB Mini-B connector)
⚫   10/100/1000 Ethernet

Connectors

⚫   Two 40-pin expansion headers
⚫   Arduino expansion header
⚫   One 10-pin ADC input header
⚫   One LTC connector (one Serial Peripheral Interface (SPI) Master ,one I2C and one GPIO
    interface )

ADC

⚫   12-Bit Resolution, 500Ksps Sampling Rate. SPI Interface.
⚫   8-Channel Analog Input. Input Range : 0V ~ 4.096V.

Switches, Buttons, and Indicators

⚫   3 user Keys (FPGA x2, HPS x1)
⚫   4 user switches (FPGA x4)
⚫   9 user LEDs (FPGA x8, HPS x 1)
⚫   2 HPS reset buttons (HPS_RESET_n and HPS_WARM_RST_n)

Sensors

⚫   G-Sensor on HPS

Power

⚫   5V DC input




             DE0-Nano-SoC                   11                                    www.terasic.com
             User Manual                                                         November 7, 2019
