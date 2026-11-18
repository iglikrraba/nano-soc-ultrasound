<!-- source: DE0-Nano-SoC_User_manual.pdf | pdf pages 13-42 | printed pages 12 to 41 | revision v1.8, rev.D0 board, 2019-11-07 -->
<!-- cite as: chapter file + printed page, never the PDF page -->

# Chapter 3  Using the DE0-Nano-SoC Board

<!-- p.12 (pdf 13) -->
                                                                                  Chapter 3

                                                                              Using the
                                               DE0-Nano-SoC Board
This chapter provides an instruction to use the board and describes the peripherals.


3.1 Settings of FPGA Configuration Mode

When the DE0-Nano-SoC board is powered on, the FPGA can be configured from EPCS or HPS.

The MSEL[4:0] pins are used to select the configuration scheme. It is implemented as a 6-pin DIP
switch SW10 on the DE0-Nano-SoC board, as shown in Figure 3-1.




                       Figure 3-1 DIP switch (SW10) setting of FPP x32 mode




              DE0-Nano-SoC                     12                                       www.terasic.com
              User Manual                                                              November 7, 2019
<!-- p.13 (pdf 14) -->
Table 3-1 shows the relation between MSEL[4:0] and DIP switch (SW10).

                        Table 3-1 FPGA Configuration Mode Switch (SW10)
       Board Reference Signal Name      Description                             Default
       SW10.1               MSEL0                                               ON (“0”)
       SW10.2               MSEL1                                               OFF (“1”)
                                        Use these pins to set the FPGA
       SW10.3               MSEL2                                               ON (“0”)
                                        Configuration scheme
       SW10.4               MSEL3                                               OFF (“1”)
       SW10.5               MSEL4                                               ON (“0”)
       SW10.6               N/A         N/A                                     N/A

Table 3-2 shows MSEL[4:0] setting for FPGA configure, and default setting is FPPx32 mode on
DE0-Nano-SoC.

When the board is powered on and MSEL[4:0] set to “10010”, the FPGA is configured from
EPCS, which is pre-programmed with the default code. If developers wish to configure FPGA from
an application software running on Linux, the MSEL[4:0] needs to be set to “01010” before the
programming process begins. If developers using the "Linux Console with frame buffer" or "Linux
LXDE Desktop" SD Card image, the MSEL[4:0] needs to be set to “00000” before the board is
powered on.



                Table 3-2 MSEL Pin Settings for FPGA Configure of DE0-Nano-SoC
                     SW10.1 SW10.2 SW10.3 SW10.4 SW10.5 SW10.6
Configuration                                                            Description
                     MSEL0 MSEL1 MSEL2 MSEL3 MSEL4
AS                     ON         OFF   ON     ON     OFF      N/A       FPGA configured from EPCS
                                                                         FPGA configured from HPS
FPPx32 (Default)       ON         OFF   ON    OFF      ON      N/A
                                                                         software: Linux (default)
                                                                         FPGA configured from HPS
                                                                         software: U-Boot, with image
                                                                         stored on the SD card, like
FPPx16                 ON         ON    ON     ON      ON      N/A
                                                                         LXDE Desktop or console
                                                                         Linux with frame buffer
                                                                         edition.




                DE0-Nano-SoC                  13                                        www.terasic.com
                User Manual                                                            November 7, 2019
<!-- p.14 (pdf 15) -->
3.2 Configuration of Cyclone V SoC FPGA on DE0-Nano-SoC

There are two types of programming method supported by DE0-Nano-SoC:

1.   JTAG programming: It is named after the IEEE standards Joint Test Action Group.

The configuration bit stream is downloaded directly into the Cyclone V SoC FPGA. The FPGA will
retain its current status as long as the power keeps applying to the board; the configuration
information will be lost when the power is off.

2.   AS programming: The other programming method is Active Serial configuration.

The configuration bit stream is downloaded into the serial configuration device (EPCS), which
provides non-volatile storage for the bit stream. The information is retained within EPCS even if the
DE0-Nano-SoC board is turned off. When the board is powered on, the configuration data in the
EPCS device is automatically loaded into the Cyclone V SoC FPGA.


◼ JTAG Chain on DE0-Nano-SoC Board
The FPGA device can be configured through JTAG interface on DE0-Nano-SoC board, but the
JTAG chain must form a closed loop, which allows Quartus II programmer to the detect FPGA
device. Figure 3-2 illustrates the JTAG chain on DE0-Nano-SoC board.




                                 Figure 3-2 Path of the JTAG chain




◼ Configure the FPGA in JTAG Mode
There are two devices (FPGA and HPS) on the JTAG chain. The following shows how the FPGA is
programmed in JTAG mode step by step.


              DE0-Nano-SoC                    14                                       www.terasic.com
              User Manual                                                             November 7, 2019
<!-- p.15 (pdf 16) -->
Open the Quartus II programmer and click “Auto Detect”, as circled in Figure 3-3




                                Figure 3-3 Detect FPGA device in JTAG mode



Select detected device associated with the board, as circled in Figure 3-4.




                                     Figure 3-4 Select 5CSEMA4 device




              DE0-Nano-SoC                     15                                   www.terasic.com
              User Manual                                                          November 7, 2019
<!-- p.16 (pdf 17) -->
Both FPGA and HPS are detected, as shown in Figure 3-5.




                         Figure 3-5 FPGA and HPS detected in Quartus programmer


Right click on the FPGA device and open the .sof file to be programmed, as highlighted in Figure
3-6.




                    Figure 3-6 Open the .sof file to be programmed into the FPGA device


              DE0-Nano-SoC                   16                                      www.terasic.com
              User Manual                                                           November 7, 2019
<!-- p.17 (pdf 18) -->
Select the .sof file to be programmed, as shown in Figure 3-7.




                   Figure 3-7 Select the .sof file to be programmed into the FPGA device
Click “Program/Configure” check box and then click “Start” button to download the .sof file into
the FPGA device, as shown in Figure 3-8.




                             Figure 3-8 Program .sof file into the FPGA device


              DE0-Nano-SoC                       17                                   www.terasic.com
              User Manual                                                            November 7, 2019
<!-- p.18 (pdf 19) -->
◼ Configure the FPGA in AS Mode

The DE0-Nano-SoC board uses a serial configuration device (EPCS) to store configuration data for
the Cyclone V SoC FPGA. This configuration data is automatically loaded from the serial
configuration device chip into the FPGA when the board is powered up.

Users need to use Serial Flash Loader (SFL) to program the serial configuration device via JTAG
interface. The FPGA-based SFL is a soft intellectual property (IP) core within the FPGA that bridge
the JTAG and Flash interfaces. The SFL Megafunction is available in Quartus II. Figure 3-9 shows
the programming method when adopting SFL solution.

Please refer to Chapter 8: Steps of Programming the Serial Configuration Device for the basic
programming instruction on the serial configuration device.




              Figure 3-9 Programming a serial configuration device with SFL solution




              DE0-Nano-SoC                   18                                         www.terasic.com
              User Manual                                                              November 7, 2019
<!-- p.19 (pdf 20) -->
3.3 Board Status Elements

In addition to the 9 LEDs that FPGA/HPS device can control, there are 6 indicators which can
indicate the board status (See Figure 3-10), please refer the details in Table 3-3




                            Figure 3-10 LED Indicators on DE0-Nano-SoC


                                    Table 3-3 LED Indicators
Board Reference   LED Name           Description
LED9              3.3-V Power        Illuminate when 3.3V power is active.

LED10             CONF_DONE          Illuminates when the FPGA is successfully configured.

LED11             JTAG_TX            Illuminate when data is transferred from JTAG to USB Host.

LED12             JTAG_RX            Illuminate when data is transferred from USB Host to JTAG.

TXD               UART TXD           Illuminate when data is transferred from FT232R to USB Host.

RXD               UART RXD           Illuminate when data is transferred from USB Host to FT232R.




             DE0-Nano-SoC                    19                                      www.terasic.com
             User Manual                                                            November 7, 2019
<!-- p.20 (pdf 21) -->
3.4 Board Reset Elements

There are two HPS reset buttons on DE0-Nano-SoC, HPS (cold) reset and HPS warm reset, as
shown in Figure 3-11. Table 3-4 describes the purpose of these two HPS reset buttons. Figure 3-12
is the reset tree for DE0-Nano-SoC.




               Figure 3-11 HPS cold reset and warm reset buttons on DE0-Nano-SoC


             Table 3-4 Description of Two HPS Reset Buttons on DE0-Nano-SoC
Board Reference Signal Name           Description
                                      Cold reset to the HPS, Ethernet PHY and USB host device.
KEY4             HPS_RESET_N
                                      Active low input which resets all HPS logics that can be reset.
                                      Warm reset to the HPS block. Active low input affects the
KEY3             HPS_WARM_RST_N
                                      system reset domain for debug purpose.




             DE0-Nano-SoC                    20                                       www.terasic.com
             User Manual                                                             November 7, 2019
<!-- p.21 (pdf 22) -->
                        Figure 3-12 HPS reset tree on DE0-Nano-SoC board




3.5 Clock Circuitr y

Figure 3-13 shows the default frequency of all external clocks to the Cyclone V SoC FPGA. A
clock generator is used to distribute clock signals with low jitter. The two 50MHz clock signals
connected to the FPGA are used as clock sources for user logic. Three 25MHz clock signal are
connected to two HPS clock inputs, and the other one is connected to the clock input of Gigabit
Ethernet Transceiver. One 24MHz clock signal is connected to the USB controller for USB Blaster
II circuit and FPGA. One 24MHz clock signals are connected to the clock inputs of USB OTG PHY.
The associated pin assignment for clock inputs to FPGA I/O pins is listed in Table 3-5.




             DE0-Nano-SoC                   21                                    www.terasic.com
             User Manual                                                         November 7, 2019
<!-- p.22 (pdf 23) -->
               Figure 3-13 Block diagram of the clock distribution on DE0-Nano-SoC


                             Table 3-5 Pin Assignment of Clock Inputs
Signal Name      FPGA Pin No.     Description                                      I/O Standard
FPGA_CLK1_50     PIN_V11          50 MHz clock input                               3.3V
FPGA_CLK2_50     PIN_Y13          50 MHz clock input                               3.3V
FPGA_CLK3_50     PIN_E11          50 MHz clock input (share with FPGA_CLK1_50)     3.3V
HPS_CLK1_25      PIN_E20          25 MHz clock input                               3.3V
HPS_CLK2_25      PIN_D20          25 MHz clock input                               3.3V



3.6 Peripherals Connected to the FPGA

This section describes the interfaces connected to the FPGA. Users can control or monitor different
interfaces with user logic from the FPGA.




              DE0-Nano-SoC                   22                                       www.terasic.com
              User Manual                                                            November 7, 2019
<!-- p.23 (pdf 24) -->
3.6.1 User Push-buttons, Switches and LEDs

The board has two push-buttons connected to the FPGA, as shown in Figure 3-14 Connections
between the push-buttons and the Cyclone V SoC FPGA. Schmitt trigger circuit is implemented and act
as switch debounce in Figure 3-15 for the push-buttons connected. The two push-buttons named
KEY0 and KEY1 coming out of the Schmitt trigger device are connected directly to the Cyclone V
SoC FPGA. The push-button generates a low logic level or high logic level when it is pressed or not,
respectively. Since the push-buttons are debounced, they can be used as clock or reset inputs in a
circuit.




              Figure 3-14 Connections between the push-buttons and the Cyclone V SoC FPGA




                   Pushbutton depressed                  Pushbutton released

     Before
   Debouncing



Schmitt Trigger
 Debounced




                                          Figure 3-15 Switch debouncing


There are four slide switches connected to the FPGA, as shown in Figure 3-16. These switches are


                  DE0-Nano-SoC                      23                               www.terasic.com
                  User Manual                                                       November 7, 2019
<!-- p.24 (pdf 25) -->
not debounced and to be used as level-sensitive data inputs to a circuit. Each switch is connected
directly and individually to the FPGA. When the switch is set to the DOWN position (towards the
edge of the board), it generates a low logic level to the FPGA. When the switch is set to the UP
position, a high logic level is generated to the FPGA.




         Figure 3-16 Connections between the slide switches and the Cyclone V SoC FPGA


There are also eight user-controllable LEDs connected to the FPGA. Each LED is driven directly
and individually by the Cyclone V SoC FPGA; driving its associated pin to a high logic level or low
level to turn the LED on or off, respectively. Figure 3-17 shows the connections between LEDs and
Cyclone V SoC FPGA. Table 3-6, Table 3-7 and Table 3-8 list the pin assignment of user
push-buttons, switches, and LEDs.




              DE0-Nano-SoC                   24                                      www.terasic.com
              User Manual                                                           November 7, 2019
<!-- p.25 (pdf 26) -->
              Figure 3-17 Connections between the LEDs and the Cyclone V SoC FPGA


                             Table 3-6 Pin Assignment of Slide Switches
Signal Name          FPGA Pin No.         Description                I/O Standard
SW[0]                PIN_L10              Slide Switch[0]            3.3V
SW[1]                PIN_L9               Slide Switch[1]            3.3V
SW[2]                PIN_H6               Slide Switch[2]            3.3V
SW[3]                PIN_H5               Slide Switch[3]            3.3V


                             Table 3-7 Pin Assignment of Push-buttons
Signal Name         FPGA Pin No.          Description                I/O Standard
KEY[0]              PIN_AH17              Push-button[0]             3.3V
KEY[1]              PIN_AH16              Push-button[1]             3.3V


                                 Table 3-8 Pin Assignment of LEDs
Signal Name         FPGA Pin No.          Description                I/O Standard
LED[0]              PIN_W15               LED [0]                    3.3V
LED[1]              PIN_AA24              LED [1]                    3.3V
LED[2]              PIN_V16               LED [2]                    3.3V
LED[3]              PIN_V15               LED [3]                    3.3V
LED[4]              PIN_AF26              LED [4]                    3.3V
LED[5]              PIN_AE26              LED [5]                    3.3V
LED[6]              PIN_Y16               LED [6]                    3.3V
LED[7]              PIN_AA23              LED [7]                    3.3V



              DE0-Nano-SoC                    25                                     www.terasic.com
              User Manual                                                           November 7, 2019
<!-- p.26 (pdf 27) -->
    3.6.2 2x20 GPIO Expansion Headers

    The board has two 40-pin expansion headers. Each header has 36 user pins connected directly to the
    Cyclone V SoC FPGA. It also comes with DC +5V (VCC5), DC +3.3V (VCC3P3), and two GND
    pins. Figure 3-18 shows the I/O distribution of the GPIO connector. The maximum power
    consumption allowed for a daughter card connected to one or two GPIO ports is shown in Table 3-9
    and Table 3-10 shows all the pin assignments of the GPIO connector.




                         GPIO 0 (JP1)                                                        GPIO 1 (JP7)
PIN_V12    GPIO_0[0]     1         2    GPIO_0[1]    PIN_AF7         PIN_Y15    GPIO_1[0]    1         2     GPIO_1[1]    PIN_AG28
PIN_W12    GPIO_0[2]     3         4    GPIO_0[3]    PIN_AF8         PIN_AA15   GPIO_1[2]    3         4     GPIO_1[3]    PIN_AH27
PIN_Y8     GPIO_0[4]     5         6    GPIO_0[5]    PIN_AB4         PIN_AG26   GPIO_1[4]    5         6     GPIO_1[5]    PIN_AH24
PIN_W8     GPIO_0[6]     7         8    GPIO_0[7]    PIN_Y4          PIN_AF23   GPIO_1[6]    7         8     GPIO_1[7]    PIN_AE22
PIN_Y5     GPIO_0[8]     9         10   GPIO_0[9]    PIN_U11         PIN_AF21   GPIO_1[8]    9         10    GPIO_1[9]    PIN_AG20
           5V            11        12   GND                                     5V           11        12    GND
PIN_T8     GPIO_0[10]    13        14   GPIO_0[11]   PIN_T12         PIN_AG19   GPIO_1[10]   13        14    GPIO_1[11]   PIN_AF20
PIN_AH5    GPIO_0[12]    15        16   GPIO_0[13]   PIN_AH6         PIN_AC23   GPIO_1[12]   15        16    GPIO_1[13]   PIN_AG18
PIN_AH4    GPIO_0[14]    17        18   GPIO_0[15]   PIN_AG5         PIN_AH26   GPIO_1[14]   17        18    GPIO_1[15]   PIN_AA19
PIN_AH3    GPIO_0[16]    19        20   GPIO_0[17]   PIN_AH2         PIN_AG24   GPIO_1[16]   19        20    GPIO_1[17]   PIN_AF25
PIN_AF4    GPIO_0[18]    21        22   GPIO_0[19]   PIN_AG6         PIN_AH23   GPIO_1[18]   21        22    GPIO_1[19]   PIN_AG23
PIN_AF5    GPIO_0[20]    23        24   GPIO_0[21]   PIN_AE4         PIN_AE19   GPIO_1[20]   23        24    GPIO_1[21]   PIN_AF18
PIN_T13    GPIO_0[22]    25        26   GPIO_0[23]   PIN_T11         PIN_AD19   GPIO_1[22]   25        26    GPIO_1[23]   PIN_AE20
PIN_AE7    GPIO_0[24]    27        28   GPIO_0[25]   PIN_AF6         PIN_AE24   GPIO_1[24]   27        28    GPIO_1[25]   PIN_AD20
           3.3V          29        30   GND                                     3.3V         29        30    GND
PIN_AF9    GPIO_0[26]    31        32   GPIO_0[27]   PIN_AE8         PIN_AF22   GPIO_1[26]   31        32    GPIO_1[27]   PIN_AH22
PIN_AD10   GPIO_0[28]    33        34   GPIO_0[29]   PIN_AE9         PIN_AH19   GPIO_1[28]   33        34    GPIO_1[29]   PIN_AH21
PIN_AD11   GPIO_0[30]    35        36   GPIO_0[31]   PIN_AF10        PIN_AG21   GPIO_1[30]   35        36    GPIO_1[31]   PIN_AH18
PIN_AD12   GPIO_0[32]    37        38   GPIO_0[33]   PIN_AE11        PIN_AD23   GPIO_1[32]   37        38    GPIO_1[33]   PIN_AE23
PIN_AF11   GPIO_0[34]    39        40   GPIO_0[35]   PIN_AE12        PIN_AA18   GPIO_1[34]   39        40    GPIO_1[35]   PIN_AC22



                                              Figure 3-18 GPIO Pin Arrangement
                        DE0-Nano-SoC                            26                                           www.terasic.com
                        User Manual                                                                         November 7, 2019
<!-- p.27 (pdf 28) -->
              Table 3-9 Voltage and Max. Current Limit of Expansion Header(s)
Supplied Voltage                           Max. Current Limit
5V                                         1A (depend on the power adapter specification.)
3.3V                                       1.5A


                   Table 3-10 Show all Pin Assignment of Expansion Headers
Signal Name         FPGA Pin No.      Description                     I/O Standard
GPIO_0[0]           PIN_V12           GPIO Connection 0[0]            3.3V
GPIO_0[1]           PIN_AF7           GPIO Connection 0[1]            3.3V
GPIO_0[2]           PIN_W12           GPIO Connection 0[2]            3.3V
GPIO_0[3]           PIN_AF8           GPIO Connection 0[3]            3.3V
GPIO_0[4]           PIN_Y8            GPIO Connection 0[4]            3.3V
GPIO_0[5]           PIN_AB4           GPIO Connection 0[5]            3.3V
GPIO_0[6]           PIN_W8            GPIO Connection 0[6]            3.3V
GPIO_0[7]           PIN_Y4            GPIO Connection 0[7]            3.3V
GPIO_0[8]           PIN_Y5            GPIO Connection 0[8]            3.3V
GPIO_0[9]           PIN_U11           GPIO Connection 0[9]            3.3V
GPIO_0[10]          PIN_T8            GPIO Connection 0[10]           3.3V
GPIO_0[11]          PIN_T12           GPIO Connection 0[11]           3.3V
GPIO_0[12]          PIN_AH5           GPIO Connection 0[12]           3.3V
GPIO_0[13]          PIN_AH6           GPIO Connection 0[13]           3.3V
GPIO_0[14]          PIN_AH4           GPIO Connection 0[14]           3.3V
GPIO_0[15]          PIN_AG5           GPIO Connection 0[15]           3.3V
GPIO_0[16]          PIN_AH3           GPIO Connection 0[16]           3.3V
GPIO_0[17]          PIN_AH2           GPIO Connection 0[17]           3.3V
GPIO_0[18]          PIN_AF4           GPIO Connection 0[18]           3.3V
GPIO_0[19]          PIN_AG6           GPIO Connection 0[19]           3.3V
GPIO_0[20]          PIN_AF5           GPIO Connection 0[20]           3.3V
GPIO_0[21]          PIN_AE4           GPIO Connection 0[21]           3.3V
GPIO_0[22]          PIN_T13           GPIO Connection 0[22]           3.3V
GPIO_0[23]          PIN_T11           GPIO Connection 0[23]           3.3V
GPIO_0[24]          PIN_AE7           GPIO Connection 0[24]           3.3V
GPIO_0[25]          PIN_AF6           GPIO Connection 0[25]           3.3V
GPIO_0[26]          PIN_AF9           GPIO Connection 0[26]           3.3V
GPIO_0[27]          PIN_AE8           GPIO Connection 0[27]           3.3V
GPIO_0[28]          PIN_AD10          GPIO Connection 0[28]           3.3V
GPIO_0[29]          PIN_AE9           GPIO Connection 0[29]           3.3V
GPIO_0[30]          PIN_AD11          GPIO Connection 0[30]           3.3V
GPIO_0[31]          PIN_AF10          GPIO Connection 0[31]           3.3V
GPIO_0[32]          PIN_AD12          GPIO Connection 0[32]           3.3V
GPIO_0[33]          PIN_AE11          GPIO Connection 0[33]           3.3V
GPIO_0[34]          PIN_AF11          GPIO Connection 0[34]           3.3V
GPIO_0[35]          PIN_AE12          GPIO Connection 0[35]           3.3V



              DE0-Nano-SoC                 27                                     www.terasic.com
              User Manual                                                        November 7, 2019
<!-- p.28 (pdf 29) -->
GPIO_1[0]          PIN_Y15    GPIO Connection 1[0]    3.3V
GPIO_1[1]          PIN_AG28   GPIO Connection 1[1]    3.3V
GPIO_1[2]          PIN_AA15   GPIO Connection 1[2]    3.3V
GPIO_1[3]          PIN_AH27   GPIO Connection 1[3]    3.3V
GPIO_1[4]          PIN_AG26   GPIO Connection 1[4]    3.3V
GPIO_1[5]          PIN_AH24   GPIO Connection 1[5]    3.3V
GPIO_1[6]          PIN_AF23   GPIO Connection 1[6]    3.3V
GPIO_1[7]          PIN_AE22   GPIO Connection 1[7]    3.3V
GPIO_1[8]          PIN_AF21   GPIO Connection 1[8]    3.3V
GPIO_1[9]          PIN_AG20   GPIO Connection 1[9]    3.3V
GPIO_1[10]         PIN_AG19   GPIO Connection 1[10]   3.3V
GPIO_1[11]         PIN_AF20   GPIO Connection 1[11]   3.3V
GPIO_1[12]         PIN_AC23   GPIO Connection 1[12]   3.3V
GPIO_1[13]         PIN_AG18   GPIO Connection 1[13]   3.3V
GPIO_1[14]         PIN_AH26   GPIO Connection 1[14]   3.3V
GPIO_1[15]         PIN_AA19   GPIO Connection 1[15]   3.3V
GPIO_1[16]         PIN_AG24   GPIO Connection 1[16]   3.3V
GPIO_1[17]         PIN_AF25   GPIO Connection 1[17]   3.3V
GPIO_1[18]         PIN_AH23   GPIO Connection 1[18]   3.3V
GPIO_1[19]         PIN_AG23   GPIO Connection 1[19]   3.3V
GPIO_1[20]         PIN_AE19   GPIO Connection 1[20]   3.3V
GPIO_1[21]         PIN_AF18   GPIO Connection 1[21]   3.3V
GPIO_1[22]         PIN_AD19   GPIO Connection 1[22]   3.3V
GPIO_1[23]         PIN_AE20   GPIO Connection 1[23]   3.3V
GPIO_1[24]         PIN_AE24   GPIO Connection 1[24]   3.3V
GPIO_1[25]         PIN_AD20   GPIO Connection 1[25]   3.3V
GPIO_1[26]         PIN_AF22   GPIO Connection 1[26]   3.3V
GPIO_1[27]         PIN_AH22   GPIO Connection 1[27]   3.3V
GPIO_1[28]         PIN_AH19   GPIO Connection 1[28]   3.3V
GPIO_1[29]         PIN_AH21   GPIO Connection 1[29]   3.3V
GPIO_1[30]         PIN_AG21   GPIO Connection 1[30]   3.3V
GPIO_1[31]         PIN_AH18   GPIO Connection 1[31]   3.3V
GPIO_1[32]         PIN_AD23   GPIO Connection 1[32]   3.3V
GPIO_1[33]         PIN_AE23   GPIO Connection 1[33]   3.3V
GPIO_1[34]         PIN_AA18   GPIO Connection 1[34]   3.3V
GPIO_1[35]         PIN_AC22   GPIO Connection 1[35]   3.3V




             DE0-Nano-SoC         28                          www.terasic.com
             User Manual                                     November 7, 2019
<!-- p.29 (pdf 30) -->
3.6.3 Arduino Uno R3 Expansion Header

The board provides Arduino Uno revision 3 compatibility expansion header which comes with four
independent headers. The expansion header has 17 user pins (16pins GPIO and 1pin Reset)
connected directly to the Cyclone V SoC FPGA. 6-pins Analog input connects to ADC, and also
provides DC +9V (VCC9), DC +5V (VCC5), DC +3.3V (VCC3P3 and IOREF), and three GND
pins.

Please refer to Figure 3-19 for detailed pin-out information. The blue font represents the Arduino
Uno R3 board pin-out definition.




    Figure 3-19 lists the all the pin-out signal name of the Arduino Uno connector. The blue font
                             represents the Arduino pin-out definition.


The 16 GPIO pins are provided to the Arduino Header for digital I/O. Table 3-11 lists the all the pin
assignments of the Arduino Uno connector (digital), signal names relative to the Cyclone V SoC
FPGA.




              DE0-Nano-SoC                    29                                       www.terasic.com
              User Manual                                                             November 7, 2019
<!-- p.30 (pdf 31) -->
         Table 3-11     Pin Assignments for Arduino Uno Expansion Header connector
Schematic                                                        Specific features
                      FPGA Pin No. Description                                       I/O Standard
Signal Name                                                      For Arduino
Arduino_IO0           PIN_AG13     Arduino IO0                   RXD                 3.3-V
Arduino_IO1           PIN_AF13     Arduino IO1                   TXD                 3.3-V
Arduino_IO2           PIN_AG10     Arduino IO2                                       3.3-V
Arduino_IO3           PIN_AG9      Arduino IO3                                       3.3-V
Arduino_IO4           PIN_U14      Arduino IO4                                       3.3-V
Arduino_IO5           PIN_U13      Arduino IO5                                       3.3-V
Arduino_IO6           PIN_AG8      Arduino IO6                                       3.3-V
Arduino_IO7           PIN_AH8      Arduino IO7                                       3.3-V
Arduino_IO8           PIN_AF17     Arduino IO8                                       3.3-V
Arduino_IO9           PIN_AE15     Arduino IO9                                       3.3-V
Arduino_IO10          PIN_AF15     Arduino IO10                  SS                  3.3-V
Arduino_IO11          PIN_AG16     Arduino IO11                  MOSI                3.3-V
Arduino_IO12          PIN_AH11     Arduino IO12                  MISO                3.3-V
Arduino_IO13          PIN_AH12     Arduino IO13                  SCK                 3.3-V
Arduino_IO14          PIN_AH9      Arduino IO14                  SDA                 3.3-V
Arduino_IO15          PIN_AG11     Arduino IO15                  SCL                 3.3-V
Arduino_Reset_n       PIN_AH7      Reset signal, low active.                         3.3-V



Besides 16 pins for digital GPIO, there are also 6 analog inputs on the Arduino Uno R3 Expansion
Header (ADC_IN0 ~ ADC_IN5). Consequently, we use ADC LTC2308 from Linear Technology on
the board for possible future analog-to-digital applications. We will introduce in the next section.




               DE0-Nano-SoC                   30                                       www.terasic.com
               User Manual                                                            November 7, 2019
<!-- p.31 (pdf 32) -->
3.6.4 A/D Converter and Analog Input

The DE0-Nano-SoC has an analog-to-digital converter (LTC2308).

The LTC2308 is a low noise, 500ksps, 8-channel, 12-bit ADC with a SPI/MICROWIRE compatible
serial interface. This ADC includes an internal reference and a fully differential sample-and-hold
circuit to reduce common mode noise. The internal conversion clock allows the external serial
output data clock (SCK) to operate at any frequency up to 40MHz.

It can be configured to accept eight input signals at inputs ADC_IN0 through ADC_IN7. These
eight input signals are connected to a 2x5 header, as shown in Figure 3-20.




                               Figure 3-20 Signals of the 2x5 Header


These Analog inputs are shared with the Arduino's analog input pin (ADC_IN0 ~ ADC_IN5),
Figure 3-21 shows the connections between the FPGA, 2x5 header, Arduino Analog input, and the
A/D converter.
More information about the A/D converter chip is available in its datasheet. It can be found on
manufacturer’s website or in the directory \Datasheet\ADC of DE0-Nano-SoC system CD.




              DE0-Nano-SoC                   31                                     www.terasic.com
              User Manual                                                          November 7, 2019
<!-- p.32 (pdf 33) -->
        Figure 3-21 Connections between the FPGA, 2x5 header, and the A/D converter



                           Table 3-12 Pin Assignment of ADC
Signal Name        FPGA Pin No.      Description                         I/O Standard
ADC_CONVST         PIN_U9            Conversion Start                    3.3V
ADC_SCK            PIN_V10           Serial Data Clock                   3.3V
ADC_SDI            PIN_AC4           Serial Data Input (FPGA to ADC)     3.3V
ADC_SDO            PIN_AD4           Serial Data Out (ADC to FPGA)       3.3V




           DE0-Nano-SoC                  32                                     www.terasic.com
           User Manual                                                         November 7, 2019
<!-- p.33 (pdf 34) -->
3.7 Peripherals Connected to Hard Processor System (HPS)

This section introduces the interfaces connected to the HPS section of the Cyclone V SoC FPGA.
Users can access these interfaces via the HPS processor.



3.7.1 User Push-buttons and LEDs

Similar to the FPGA, the HPS also has its set of switches, buttons, LEDs, and other interfaces
connected exclusively. Users can control these interfaces to monitor the status of HPS.

Table 3-13 gives the pin assignment of all the LEDs, switches, and push-buttons.



                Table 3-13 Pin Assignment of LEDs, Switches and Push-buttons
Signal Name     FPGA Pin No.           HPS GPIO                   Register/bit      Function
HPS_KEY         PIN_J18                GPIO54                 GPIO1[25]             I/O
HPS_LED         PIN_A20                GPIO53                 GPIO1[24]             I/O




3.7.2 Gigabit Ether net

The board supports Gigabit Ethernet transfer by an external Micrel KSZ9031RN PHY chip and
HPS Ethernet MAC function. The KSZ9031RN chip with integrated 10/100/1000 Mbps Gigabit
Ethernet transceiver also supports RGMII MAC interface. Figure 3-22 shows the connections
between the HPS, Gigabit Ethernet PHY, and RJ-45 connector.

The pin assignment associated to Gigabit Ethernet interface is listed in Table 3-14. More
information about the KSZ9031RN PHY chip and its datasheet, as well as the application notes,
which are available on the manufacturer’s website.




              DE0-Nano-SoC                   33                                     www.terasic.com
              User Manual                                                          November 7, 2019
<!-- p.34 (pdf 35) -->
                 Figure 3-22 Connections between the HPS and Gigabit Ethernet



                     Table 3-14 Pin Assignment of Gigabit Ethernet PHY
Signal Name                 FPGA Pin No.    Description                           I/O Standard
HPS_ENET_TX_EN              PIN_A12         GMII and MII transmit enable          3.3V
HPS_ENET_TX_DATA[0]         PIN_A16         MII transmit data[0]                  3.3V
HPS_ENET_TX_DATA[1]         PIN_J14         MII transmit data[1]                  3.3V
HPS_ENET_TX_DATA[2]         PIN_A15         MII transmit data[2]                  3.3V
HPS_ENET_TX_DATA[3]         PIN_D17         MII transmit data[3]                  3.3V
HPS_ENET_RX_DV              PIN_J13         GMII and MII receive data valid       3.3V
HPS_ENET_RX_DATA[0]         PIN_A14         GMII and MII receive data[0]          3.3V
HPS_ENET_RX_DATA[1]         PIN_A11         GMII and MII receive data[1]          3.3V
HPS_ENET_RX_DATA[2]         PIN_C15         GMII and MII receive data[2]          3.3V
HPS_ENET_RX_DATA[3]         PIN_A9          GMII and MII receive data[3]          3.3V
HPS_ENET_RX_CLK             PIN_J12         GMII and MII receive clock            3.3V
HPS_ENET_RESET_N            PIN_B14         Hardware Reset Signal                 3.3V
HPS_ENET_MDIO               PIN_E16         Management Data                       3.3V
HPS_ENET_MDC                PIN_A13         Management Data Clock Reference       3.3V
HPS_ENET_INT_N              PIN_B14         Interrupt Open Drain Output           3.3V
HPS_ENET_GTX_CLK            PIN_J15         GMII Transmit Clock                   3.3V

There are two LEDs, green LED (LEDG) and yellow LED (LEDY), which represent the status of
Ethernet PHY (KSZ9031RN). The LED control signals are connected to the LEDs on the RJ45
connector. The state and definition of LEDG and LEDY are listed in Table 3-15. For instance, the
connection from board to Gigabit Ethernet is established once the LEDG lights on.



             DE0-Nano-SoC                   34                                    www.terasic.com
             User Manual                                                         November 7, 2019
<!-- p.35 (pdf 36) -->
                       Table 3-15 State and Definition of LED Mode Pins
LED (State)                  LED (Definition)             Link /Activity
LEDG          LEDY           LEDG           LEDY
H             H              OFF            OFF           Link off
L             H              ON             OFF           1000 Link / No Activity
Toggle        H              Blinking       OFF           1000 Link / Activity (RX, TX)
H             L              OFF            ON            100 Link / No Activity
H             Toggle         OFF            Blinking      100 Link / Activity (RX, TX)
L             L              ON             ON            10 Link/ No Activity
Toggle        Toggle         Blinking       Blinking      10 Link / Activity (RX, TX)



3.7.3 UART

The board has one UART interface connected for communication with the HPS. This interface
doesn’t support HW flow control signals. The physical interface is implemented by UART-USB
onboard bridge from a FT232R chip to the host with an USB Mini-B connector. More information
about the chip is available on the manufacturer’s website, or in the directory
\Datasheets\UART_TO_USB of DE0-Nano-SoC system CD. Figure 3-23 shows the connections
between the HPS, FT232R chip, and the USB Mini-B connector. Table 3-16 lists the pin
assignment of UART interface connected to the HPS.




                    Figure 3-23 Connections between the HPS and FT232R Chip




              DE0-Nano-SoC                      35                                 www.terasic.com
              User Manual                                                         November 7, 2019
<!-- p.36 (pdf 37) -->
                            Table 3-16 Pin Assignment of UART Interface
Signal Name                     FPGA Pin No.        Description                    I/O Standard
HPS_UART_RX                     PIN_A22             HPS UART Receiver              3.3V
HPS_UART_TX                     PIN_B21             HPS UART Transmitter           3.3V
HPS_CONV_USB_N                  PIN_C6              Reserve                        3.3V



3.7.4 DDR3 Memor y

The DDR3 devices connected to the HPS are the exact same model as the ones connected to the
FPGA. The capacity is 1GB and the data bandwidth is in 32-bit, comprised of two x16 devices with
a single address/command bus. The signals are connected to the dedicated Hard Memory Controller
for HPS I/O banks and the target speed is 400 MHz. Table 3-17 lists the pin assignment of DDR3
and its description with I/O standard.

                            Table 3-17 Pin Assignment of DDR3 Memory
Signal Name            FPGA Pin No. Description                I/O Standard
HPS_DDR3_A[0]          PIN_C28      HPS DDR3 Address[0]        SSTL-15 Class I
HPS_DDR3_A[1]          PIN_B28      HPS DDR3 Address[1]        SSTL-15 Class I
HPS_DDR3_A[2]          PIN_E26      HPS DDR3 Address[2]        SSTL-15 Class I
HPS_DDR3_A[3]          PIN_D26      HPS DDR3 Address[3]        SSTL-15 Class I
HPS_DDR3_A[4]          PIN_J21      HPS DDR3 Address[4]        SSTL-15 Class I
HPS_DDR3_A[5]          PIN_J20      HPS DDR3 Address[5]        SSTL-15 Class I
HPS_DDR3_A[6]          PIN_C26      HPS DDR3 Address[6]        SSTL-15 Class I
HPS_DDR3_A[7]          PIN_B26      HPS DDR3 Address[7]        SSTL-15 Class I
HPS_DDR3_A[8]          PIN_F26      HPS DDR3 Address[8]        SSTL-15 Class I
HPS_DDR3_A[9]          PIN_F25      HPS DDR3 Address[9]        SSTL-15 Class I
HPS_DDR3_A[10]         PIN_A24      HPS DDR3 Address[10]       SSTL-15 Class I
HPS_DDR3_A[11]         PIN_B24      HPS DDR3 Address[11]       SSTL-15 Class I
HPS_DDR3_A[12]         PIN_D24      HPS DDR3 Address[12]       SSTL-15 Class I
HPS_DDR3_A[13]         PIN_C24      HPS DDR3 Address[13]       SSTL-15 Class I
HPS_DDR3_A[14]         PIN_G23      HPS DDR3 Address[14]       SSTL-15 Class I
HPS_DDR3_BA[0]         PIN_A27      HPS DDR3 Bank Address[0]   SSTL-15 Class I
HPS_DDR3_BA[1]         PIN_H25      HPS DDR3 Bank Address[1]   SSTL-15 Class I
HPS_DDR3_BA[2]         PIN_G25      HPS DDR3 Bank Address[2]   SSTL-15 Class I
HPS_DDR3_CAS_n         PIN_A26      DDR3 Column Address Strobe SSTL-15 Class I
HPS_DDR3_CKE           PIN_L28      HPS DDR3 Clock Enable      SSTL-15 Class I
HPS_DDR3_CK_n          PIN_N20      HPS DDR3 Clock             Differential 1.5-V SSTL Class I
HPS_DDR3_CK_p          PIN_N21      HPS DDR3 Clock p           Differential 1.5-V SSTL Class I
HPS_DDR3_CS_n          PIN_L21      HPS DDR3 Chip Select       SSTL-15 Class I
HPS_DDR3_DM[0]         PIN_G28      HPS DDR3 Data Mask[0]      SSTL-15 Class I
HPS_DDR3_DM[1]         PIN_P28      HPS DDR3 Data Mask[1]      SSTL-15 Class I
HPS_DDR3_DM[2]         PIN_W28      HPS DDR3 Data Mask[2]      SSTL-15 Class I


             DE0-Nano-SoC                      36                                 www.terasic.com
             User Manual                                                         November 7, 2019
<!-- p.37 (pdf 38) -->
HPS_DDR3_DM[3]       PIN_AB28   HPS DDR3 Data Mask[3]       SSTL-15 Class I
HPS_DDR3_DQ[0]       PIN_J25    HPS DDR3 Data[0]            SSTL-15 Class I
HPS_DDR3_DQ[1]       PIN_J24    HPS DDR3 Data[1]            SSTL-15 Class I
HPS_DDR3_DQ[2]       PIN_E28    HPS DDR3 Data[2]            SSTL-15 Class I
HPS_DDR3_DQ[3]       PIN_D27    HPS DDR3 Data[3]            SSTL-15 Class I
HPS_DDR3_DQ[4]       PIN_J26    HPS DDR3 Data[4]            SSTL-15 Class I
HPS_DDR3_DQ[5]       PIN_K26    HPS DDR3 Data[5]            SSTL-15 Class I
HPS_DDR3_DQ[6]       PIN_G27    HPS DDR3 Data[6]            SSTL-15 Class I
HPS_DDR3_DQ[7]       PIN_F28    HPS DDR3 Data[7]            SSTL-15 Class I
HPS_DDR3_DQ[8]       PIN_K25    HPS DDR3 Data[8]            SSTL-15 Class I
HPS_DDR3_DQ[9]       PIN_L25    HPS DDR3 Data[9]            SSTL-15 Class I
HPS_DDR3_DQ[10]      PIN_J27    HPS DDR3 Data[10]           SSTL-15 Class I
HPS_DDR3_DQ[11]      PIN_J28    HPS DDR3 Data[11]           SSTL-15 Class I
HPS_DDR3_DQ[12]      PIN_M27    HPS DDR3 Data[12]           SSTL-15 Class I
HPS_DDR3_DQ[13]      PIN_M26    HPS DDR3 Data[13]           SSTL-15 Class I
HPS_DDR3_DQ[14]      PIN_M28    HPS DDR3 Data[14]           SSTL-15 Class I
HPS_DDR3_DQ[15]      PIN_N28    HPS DDR3 Data[15]           SSTL-15 Class I
HPS_DDR3_DQ[16]      PIN_N24    HPS DDR3 Data[16]           SSTL-15 Class I
HPS_DDR3_DQ[17]      PIN_N25    HPS DDR3 Data[17]           SSTL-15 Class I
HPS_DDR3_DQ[18]      PIN_T28    HPS DDR3 Data[18]           SSTL-15 Class I
HPS_DDR3_DQ[19]      PIN_U28    HPS DDR3 Data[19]           SSTL-15 Class I
HPS_DDR3_DQ[20]      PIN_N26    HPS DDR3 Data[20]           SSTL-15 Class I
HPS_DDR3_DQ[21]      PIN_N27    HPS DDR3 Data[21]           SSTL-15 Class I
HPS_DDR3_DQ[22]      PIN_R27    HPS DDR3 Data[22]           SSTL-15 Class I
HPS_DDR3_DQ[23]      PIN_V27    HPS DDR3 Data[23]           SSTL-15 Class I
HPS_DDR3_DQ[24]      PIN_R26    HPS DDR3 Data[24]           SSTL-15 Class I
HPS_DDR3_DQ[25]      PIN_R25    HPS DDR3 Data[25]           SSTL-15 Class I
HPS_DDR3_DQ[26]      PIN_AA28   HPS DDR3 Data[26]           SSTL-15 Class I
HPS_DDR3_DQ[27]      PIN_W26    HPS DDR3 Data[27]           SSTL-15 Class I
HPS_DDR3_DQ[28]      PIN_R24    HPS DDR3 Data[28]           SSTL-15 Class I
HPS_DDR3_DQ[29]      PIN_T24    HPS DDR3 Data[29]           SSTL-15 Class I
HPS_DDR3_DQ[30]      PIN_Y27    HPS DDR3 Data[30]           SSTL-15 Class I
HPS_DDR3_DQ[31]      PIN_AA27   HPS DDR3 Data[31]           SSTL-15 Class I
HPS_DDR3_DQS_n[0]    PIN_R16    HPS DDR3 Data Strobe n[0]   Differential 1.5-V SSTL Class I
HPS_DDR3_DQS_n[1]    PIN_R18    HPS DDR3 Data Strobe n[1]   Differential 1.5-V SSTL Class I
HPS_DDR3_DQS_n[2]    PIN_T18    HPS DDR3 Data Strobe n[2]   Differential 1.5-V SSTL Class I
HPS_DDR3_DQS_n[3]    PIN_T20    HPS DDR3 Data Strobe n[3]   Differential 1.5-V SSTL Class I
HPS_DDR3_DQS_p[0]    PIN_R17    HPS DDR3 Data Strobe p[0]   Differential 1.5-V SSTL Class I
HPS_DDR3_DQS_p[1]    PIN_R19    HPS DDR3 Data Strobe p[1]   Differential 1.5-V SSTL Class I
HPS_DDR3_DQS_p[2]    PIN_T19    HPS DDR3 Data Strobe p[2]   Differential 1.5-V SSTL Class I
HPS_DDR3_DQS_p[3]    PIN_U19    HPS DDR3 Data Strobe p[3]   Differential 1.5-V SSTL Class I
HPS_DDR3_ODT         PIN_D28    HPS DDR3 On-die Termination SSTL-15 Class I
HPS_DDR3_RAS_n       PIN_A25    DDR3 Row Address Strobe     SSTL-15 Class I
HPS_DDR3_RESET_n     PIN_V28    HPS DDR3 Reset              SSTL-15 Class I


           DE0-Nano-SoC                37                                     www.terasic.com
           User Manual                                                       November 7, 2019
<!-- p.38 (pdf 39) -->
HPS_DDR3_WE_n           PIN_E25      HPS DDR3 Write Enable          SSTL-15 Class I
HPS_DDR3_RZQ            PIN_D25      External reference ball for    1.5 V
                                     output drive calibration



3.7.5 Micro SD Card Socket

The board supports Micro SD card interface with x4 data lines. It serves not only an external
storage for the HPS, but also an alternative boot option for DE0-Nano0-SoC board. Figure 3-24
shows signals connected between the HPS and Micro SD card socket.

Table 3-18 lists the pin assignment of Micro SD card socket to the HPS.




                  Figure 3-24 Connections between the FPGA and SD card socket


                      Table 3-18 Pin Assignment of Micro SD Card Socket
Signal Name                  FPGA Pin No.    Description                               I/O Standard
HPS_SD_CLK                   PIN_B8          HPS SD Clock                              3.3V
HPS_SD_CMD                   PIN_D14         HPS SD Command Line                       3.3V
HPS_SD_DATA[0]               PIN_C13         HPS SD Data[0]                            3.3V
HPS_SD_DATA[1]               PIN_B6          HPS SD Data[1]                            3.3V
HPS_SD_DATA[2]               PIN_B11         HPS SD Data[2]                            3.3V
HPS_SD_DATA[3]               PIN_B9          HPS SD Data[3]                            3.3V




              DE0-Nano-SoC                   38                                        www.terasic.com
              User Manual                                                             November 7, 2019
<!-- p.39 (pdf 40) -->
3.7.6 USB 2.0 OTG PHY

The board provides USB interfaces using the SMSC USB3300 controller. A SMSC USB3300
device in a 32-pin QFN package device is used to interface to a single Type AB Micro-USB
connector. This device supports UTMI+ Low Pin Interface (ULPI) to communicate to USB 2.0
controller in HPS. As defined by OTG mode, the PHY can operate in Host or Device modes. When
operating in Host mode, the interface will supply the power to the device through the Micro-USB
interface. Figure 3-25 shows the connections of USB PTG PHY to the HPS. Table 3-19 lists the pin
assignment of USB OTG PHY to the HPS.




                   Figure 3-25 Connections between the HPS and USB OTG PHY


                             Table 3-19 Pin Assignment of USB OTG PHY
Signal Name                     FPGA Pin No.   Description                         I/O Standard
HPS_USB_CLKOUT                  PIN_G4         60MHz Reference Clock Output        3.3V
HPS_USB_DATA[0]                 PIN_C10        HPS USB_DATA[0]                     3.3V
HPS_USB_DATA[1]                 PIN_F5         HPS USB_DATA[1]                     3.3V
HPS_USB_DATA[2]                 PIN_C9         HPS USB_DATA[2]                     3.3V
HPS_USB_DATA[3]                 PIN_C4         HPS USB_DATA[3]                     3.3V
HPS_USB_DATA[4]                 PIN_C8         HPS USB_DATA[4]                     3.3V
HPS_USB_DATA[5]                 PIN_D4         HPS USB_DATA[5]                     3.3V
HPS_USB_DATA[6]                 PIN_C7         HPS USB_DATA[6]                     3.3V
HPS_USB_DATA[7]                 PIN_F4         HPS USB_DATA[7]                     3.3V
HPS_USB_DIR                     PIN_E5         Direction of the Data Bus           3.3V
HPS_USB_NXT                     PIN_D5         Throttle the Data                   3.3V
HPS_USB_RESET                   PIN_H12        HPS USB PHY Reset                   3.3V
HPS_USB_STP                     PIN_C5         Stop Data Stream on the Bus         3.3V




              DE0-Nano-SoC                     39                                 www.terasic.com
              User Manual                                                        November 7, 2019
<!-- p.40 (pdf 41) -->
3.7.7 G-sensor

The board comes with a digital accelerometer sensor module (ADXL345), commonly known as
G-sensor. This G-sensor is a small, thin, ultralow power assumption 3-axis accelerometer with
high-resolution measurement. Digitalized output is formatted as 16-bit in two’s complement and
can be accessed through I2C interface. The I2C address of G-sensor is 0xA6/0xA7. More
information about this chip can be found in its datasheet, which is available on manufacturer’s
website or in the directory \Datasheet\G-Sensor folder of DE0-Nano-SoC system CD. Figure 3-26
shows the connections between the HPS and G-sensor. Table 3-20 lists the pin assignment of
G-senor to the HPS.




               Figure 3-26 Connections between Cyclone V SoC FPGA and G-Sensor



                             Table 3-20 Pin Assignment of G-senor
Signal Name                  FPGA Pin No.    Description                             I/O Standard
HPS_GSENSOR_INT              PIN_A17         HPS GSENSOR Interrupt Output            3.3V
HPS_I2C0_SCLK                PIN_C18         HPS I2C0 Clock                          3.3V
HPS_I2C0_SDAT                PIN_A19         HPS I2C0 Data                           3.3V



3.7.8 LTC Connector

The board has a 14-pin header, which is originally used to communicate with various daughter
cards from Linear Technology. It is connected to the SPI Master and I2C ports of HPS. The
communication with these two protocols is bi-directional. The 14-pin header can also be used for
GPIO, SPI, or I2C based communication with the HPS. Connections between the HPS and LTC


              DE0-Nano-SoC                   40                                      www.terasic.com
              User Manual                                                           November 7, 2019
<!-- p.41 (pdf 42) -->
connector are shown in Figure 3-27, and the pin assignment of LTC connector is listed in Table
3-21.




                   Figure 3-27 Connections between the HPS and LTC connector


                             Table 3-21 Pin Assignment of LTC Connector
Signal Name                     FPGA Pin No.   Description                          I/O Standard
HPS_LTC_GPIO                    PIN_H13        HPS LTC GPIO                         3.3V
HPS_I2C1_SCLK                   PIN_B21        HPS I2C1 Clock                       3.3V
HPS_I2C1_SDAT                   PIN_A21        HPS I2C1 Data                        3.3V
HPS_SPIM_CLK                    PIN_C19        SPI Clock                            3.3V
HPS_SPIM_MISO                   PIN_B19        SPI Master Input/Slave Output        3.3V
HPS_SPIM_MOSI                   PIN_B16        SPI Master Output /Slave Input       3.3V
HPS_SPIM_SS                     PIN_C16        SPI Slave Select                     3.3V




              DE0-Nano-SoC                     41                                   www.terasic.com
              User Manual                                                          November 7, 2019
