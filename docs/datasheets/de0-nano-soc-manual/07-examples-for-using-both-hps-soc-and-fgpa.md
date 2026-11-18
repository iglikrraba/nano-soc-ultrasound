<!-- source: DE0-Nano-SoC_User_manual.pdf | pdf pages 66-69 | printed pages 65 to 68 | revision v1.8, rev.D0 board, 2019-11-07 -->
<!-- cite as: chapter file + printed page, never the PDF page -->

# Chapter 7  Examples for using both HPS SoC and FGPA

<!-- p.65 (pdf 66) -->
                                                                            Chapter 7

                                                   Examples for using
                                                   both HPS SoC and
                                                                                FGPA

Although HPS and FPGA can operate independently, they are tightly coupled via a high-bandwidth
system interconnect built from high-performance ARM AMBA® AXITM bus bridges. Both FPGA
fabric and HPS can access to each other via these interconnect bridges. This chapter provides
demonstrations on how to achieve superior performance and lower latency through these
interconnect bridges when comparing to solutions containing a separate FPGA and discrete
processor.


7.1 HPS Control FPGA LED

This demonstration shows how HPS controls the FPGA LED through Lightweight HPS-to-FPGA
Bridge. The FPGA is configured by HPS through FPGA manager in HPS.

◼   A brief view on FPGA manager

The FPGA manager in HPS configures the FPGA fabric from HPS. It also monitors the state of
FPGA and drives or samples signals to or from the FPGA fabric. The command is provided to
configure FPGA through the FPGA manager. The FPGA configuration data is stored in the file
with .rbf extension. The MSEL[4:0] must be set to 00000 before executing the command on HPS.

◼   Function Block Diagram

Figure 7-1 shows the block diagram of this demonstration. The HPS uses Lightweight
HPS-to-FPGA AXI Bridge to communicate with FPGA. The hardware in FPGA part is built into
Qsys. The data transferred through Lightweight HPS-to-FPGA Bridge is converted into Avalon-MM


             DE0-Nano-SoC                  65                                    www.terasic.com
             User Manual                                                        November 7, 2019
<!-- p.66 (pdf 67) -->
master interface. The PIO Controller works as Avalon-MM slave in the system. They control the
associated pins to change the state of LED . This is similar to a system using Nios II processor to
control LED.




                             Figure 7-1 FPGA LED are controlled by HPS


◼    LED Control Software Design

The Lightweight HPS-to-FPGA Bridge is a peripheral of HPS. The software running on Linux
cannot access the physical address of the HPS peripheral. The physical address must be mapped to
the user space before the peripheral can be accessed. Alternatively, a customized device driver
module can be added to the kernel. The entire CSR span of HPS is mapped to access various
registers within that span. The mapping function and the macro defined below can be reused if any
other peripherals whose physical address is also in this span.




The start address of Lightweight HPS-to-FPGA Bridge after mapping can be retrieved by
ALT_LWFPGASLVS_OFST, which is defined in altera_hps hardware library. The slave IP
connected to the bridge can then be accessed through the base address and the register offset in
these IPs. For instance, the base address of the PIO slave IP in this system is 0x0001_0040, the
direction control register offset is 0x01, and the data register offset is 0x00. The following statement
is used to retrieve the base address of PIO slave IP.


              DE0-Nano-SoC                      66                                       www.terasic.com
              User Manual                                                               November 7, 2019
<!-- p.67 (pdf 68) -->
        h2p_lw_led_addr=virtual_base+( ( unsigned long )( ALT_LWFPGASLVS_OFST
        + LED_PIO_BASE ) & ( unsigned long)( HW_REGS_MASK ) );

Considering this demonstration only needs to set the direction of PIO as output, which is the default
direction of the PIO IP, the step above can be skipped. The following statement is used to set the
output state of the PIO.

        alt_write_word(h2p_lw_led_addr, Mask );


The Mask in the statement decides which bit in the data register of the PIO IP is high or low. The
bits in data register decide the output state of the pins connected to the LED.


◼    Demonstration Source Code

 •   Build tool: Altera SoC EDS V14.0
 •   Project directory: \Demonstration\ SoC_FPGA\HPS_CONTROL_FPGA_LED
 •   FPGA configuration file : HPS_CONTROL_FPGA_LED.rbf
 •   Binary file: HPS_CONTROL_FPGA_LED
 •   Build app command: make ('make clean' to remove all temporal files)
 •   Execute app command:./ HPS_CONTROL_FPGA_LED

◼    Demonstration Setup

 • Quartus II and SoCEDS must be installed on the host PC.
 • The MSEL[4:0] is set to 00000.
 • Connect a USB cable to the USB-to-UART connector (J4) on the DE0-Nano-SoC board and
     the host PC.
 • Copy the executable files "HPS_CONTROL_FPGA_LED" and the FPGA configuration file "
     HPS_CONTROL_FPGA_LED.rbf " into the microSD card under the "/home/root" folder in
     Linux.
 • Insert the booting microSD card into the DE0-Nano-SoC board. Please refer to the chapter 5
     "Running Linux on the DE0-Nano-SoC board" on DE0-Nano-SoC
     _Getting_Started_Guide.pdf on how to build a booting microSD card image.
 • Power on the DE0-Nano-SoC board.
 • Launch PuTTY to establish connection to the UART port of the DE0-Nano-SoC board. Type
     "root" to login Altera Yocto Linux.
 • Execute "dd if= HPS_CONTROL_FPGA_LED.rbf of=/dev/fpga0 bs=1M" in the UART
     terminal of PuTTY to configure the FPGA through the FPGA manager. After the
     configuration is successful, the message shown in Figure 7-2 will be displayed in the


              DE0-Nano-SoC                    67                                       www.terasic.com
              User Manual                                                             November 7, 2019
<!-- p.68 (pdf 69) -->
    terminal.




                      Figure 7-2 Running command to configure the FPGA


• Execute "./HPS_CONTROL_FPGA_LED" in the UART terminal of PuTTY to start the
   program.
• The message shown in Figure 7-3, will be displayed in the terminal. The LED[7:0] will be
   flashing.




                       Figure 7-3 Running result in the terminal of PuTTY


• Press "CTRL + C" to terminate the program.




            DE0-Nano-SoC                    68                                   www.terasic.com
            User Manual                                                         November 7, 2019
