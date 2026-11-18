<!-- source: DE0-Nano-SoC_User_manual.pdf | pdf pages 50-53 | printed pages 49 to 52 | revision v1.8, rev.D0 board, 2019-11-07 -->
<!-- cite as: chapter file + printed page, never the PDF page -->

# Chapter 5  Examples For FPGA

<!-- p.49 (pdf 50) -->
                                                                                 Chapter 5

                                                    Examples For FPGA
This chapter provides examples of advanced designs implemented by RTL or Qsys on the
DE0-Nano-SoC board. These reference designs cover the features of peripherals connected to the
FPGA, such as A/D Converter. All the associated files can be found in the directory
\Demonstrations\FPGA of DE0-Nano-SoC System CD.


◼ Installation of Demonstrations

Install the demonstrations on your computer:

Copy the folder Demonstrations to a local directory of your choice. It is important to make sure the
path to your local directory contains NO space. Otherwise it will lead to error in Nios II.

Note Quartus II v14.0 or later is required for all DE0-Nano-SoC demonstrations to support Cyclone
V SoC device.


5.1 DE0-Nano-SoC Factor y Configuration

The DE0-Nano-SoC board has a default configuration bit-stream pre-programmed, which
demonstrates some of the basic features on board. The setup required for this demonstration and the
location of its files are shown below.


◼ Demonstration Setup, File Locations, and Instructions

 • Project directory: DE0_NANO_SOC_Default
 • Bitstream used: DE0_NANO_SOC_Default.sof or DE0_NANO_SOC_Default.jic
 • Power on the DE0-Nano-SoC board with the USB cable connected to the USB-Blaster II port.
    If necessary (that is, if the default factory configuration is not currently stored in the EPCS
    device), download the bit stream to the board via JTAG interface.
 • You should now be able to observe the LEDs are blinking.
 • For the ease of execution, a demo_batch folder is provided in the project. It is able to not only

              DE0-Nano-SoC                     49                                     www.terasic.com
              User Manual                                                            November 7, 2019
<!-- p.50 (pdf 51) -->
      load the bit stream into the FPGA in command line, but also program or erase .jic file to the
      EPCS by executing the test.bat file shown in Figure 5-1

      If users want to program a new design into the EPCS device, the easiest method is to copy the
      new .sof file into the demo_batch folder and execute the test.bat. Option “2” will convert
      the .sof to .jic and option”3” will program .jic file into the EPCS device.




          Figure 5-1 Command line of the batch file to program the FPGA and EPCS device



5.2 ADC Reading

This demonstration illustrates steps to evaluate the performance of the 8-channel 12-bit A/D
Converter LTC2308. The DC 5.0V on the 2x5 header is used to drive the analog signals by a
trimmer potentiometer. The voltage can be adjusted within the range between 0 and 4.096V. The
12-bit voltage measurement is displayed on the NIOS II console. Figure 5-2 shows the block
diagram of this demonstration.

If the input voltage is -2.0V ~ 2.0V, a pre-scale circuit can be used to adjust it to 0 ~ 4V.




               DE0-Nano-SoC                      50                                        www.terasic.com
               User Manual                                                                November 7, 2019
<!-- p.51 (pdf 52) -->
                             Figure 5-2 Block diagram of ADC reading


Figure 5-3 depicts the pin arrangement of the 2x5 header. This header is the input source of ADC
convertor in this demonstration. Users can connect a trimmer to the specified ADC channel
(ADC_IN0 ~ ADC_IN7) that provides voltage to the ADC convert. The FPGA will read the
associated register in the convertor via serial interface and translates it to voltage value to be
displayed on the Nios II console.




                     Figure 5-3 Pin distribution of the 2x5 Header for the ADC




              DE0-Nano-SoC                   51                                     www.terasic.com
              User Manual                                                          November 7, 2019
<!-- p.52 (pdf 53) -->
◼ System Requirements

The following items are required for this demonstration.

 • DE0-Nano-SoC board x1
 • Trimmer Potentiometer x1
 • Wire Strip x3


◼    Demonstration File Locations

 •   Hardware project directory: DE0_NANO_SOC_ADC
 •   Bitstream used: DE0_NANO_SOC_ADC.sof
 •   Software project directory: DE0_NANO_SOC_ADC \software
 •   Demo batch file : DE0_NANO_SOC_ADC \demo_batch\ DE0_NANO_SOC_ADC.bat

◼    Demonstration Setup and Instructions

 • Connect the trimmer to corresponding ADC channel on the 2x5 header, as shown in Figure 5-4,
    as well as the +5V and GND signals. The setup shown above is connected to ADC channel 0.
 • Execute the demo batch file DE0_NANO_SOC_ADC.bat to load the bitstream and software
    execution file to the FPGA.
 • The Nios II console will display the voltage of the specified channel voltage result information




                Figure 5-4 Hardware setup for the ADC reading demonstration




              DE0-Nano-SoC                    52                                     www.terasic.com
              User Manual                                                           November 7, 2019
