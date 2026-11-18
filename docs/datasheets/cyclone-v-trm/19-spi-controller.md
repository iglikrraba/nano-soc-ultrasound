<!-- source: cv_5v4.pdf | pdf pages 2907-2992 | printed pages 20-1 to 20-86 | revision 5v4 (2020.02.28, Quartus Prime 20.1) -->
<!-- cite as: chapter file + printed page, never the PDF page -->

# 20. SPI Controller

<!-- no printed page (pdf 2907) -->
        2020.02.28
                                                                                                                               SPI Controller
                                                                                                                                                                         20
       cv_5v4                       Subscribe                 Send Feedback


                The hard processor system (HPS) provides two serial peripheral interface (SPI) masters and two SPI slaves.
                The SPI masters and slaves are instances of the Synopsys DesignWare Synchronous Serial Interface (SSI)
                controller (DW_apb_ssi). †(60)


    Features of the SPI Controller
                The SPI controller has the following features: †
                • Serial master and serial slave controllers – Enable serial communication with serial-master or
                  serial-slave peripheral devices. †
                • Serial interface operation – Programmable choice of the following protocols:
                     • Motorola SPI protocol
                     • Texas Instruments Synchronous Serial Protocol
                     • National Semiconductor Microwire
                •    DMA controller interface integrated with HPS DMA controller
                •    SPI master supports received serial data bit (RXD) sample delay
                •    Transmit and receive FIFO buffers are 256 words deep
                •    SPI master supports up to four slave selects
                •    Programmable master serial bit rate
                •    Programmable data item size of 4 to 16 bits
                •    Support for Multi-master mode through the FPGA logic




      (60)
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
<!-- p.20-2 (pdf 2908) -->
                                                                                                                                    cv_5v4
    20-2       SPI Block Diagram and System Integration                                                                          2020.02.28



      SPI Block Diagram and System Integration
               The SPI supports data bus widths of 32 bits. †

      SPI Block Diagram
      Figure 20-1: SPI Block Diagram


                                 SPI Master (2)
                                                                                                                      MPU
                                       Shift Control       FSM Control       Interrupt
                                                                                                                IRQ         IRQ
                                                                             Controller
            SPI Master                                                                      DMA Peripheral
             Interface                    Clock             TX and RX                       Request Interface
                                                                            DMA Interface
                                        Pre-Scale              FIFO
                                                                                                                      DMA
                                                                                                                    Controller
                                                          Register Block


                                                          Slave Interface


                                  L4 Peripheral Bus

                                 SPI Slave (2)
                                                          Slave Interface


                                                          Register Block



                                          Clock             TX and RX       DMA Interface           DMA Interface
                                        Pre-Scale              FIFO
             SPI Slave
             Interface                                                       Interrupt
                                       Shift Control       FSM Control
                                                                             Controller




               The functional groupings of the main interfaces to the SPI block are as follows: †
               •     System bus interface
               •     DMA peripheral request interface
               •     Interrupt interface
               •     SPI interface


Altera Corporation                                                                                                     SPI Controller

                                                                                                                 Send Feedback
<!-- p.20-3 (pdf 2909) -->
cv_5v4
2020.02.28                                                                             SPI Controller Signal Description     20-3



      SPI Controller Signal Description
                   Signals from the two SPI masters and two SPI slaves can be routed to the FPGA or the HPS I/O pins. The
                   following sections describe the signals available.


      Interface to HPS I/O

      Table 20-1: SPI Master Interface Pins
                   Signal Name         Signal Width   Direction                              Description
             CLK                             1        Out         Serial clock output from the SPI master

             MOSI                            1        Out         Transmit data line for the SPI master

             MISO                            1        In          Receive data line for the SPI master

             SS0                             1        Out         Slave Select 0
                                                                  Slave select signal from SPI master

             SS1                             1        Out         Slave Select 1
                                                                  Slave select signal from SPI master


      Table 20-2: SPI Slave Interface Pins
             CLK                             1        In          Serial clock input to the SPI slave

             MOSI                            1        In          Receive data line for the SPI slave

             MISO                            1        Out         Transmit data line for the SPI slave

             SS0                             1        In          Slave select input to the SPI slave


      FPGA Routing

      Table 20-3: SPI Master Signals for FPGA routing:
                     Signal Name                 Signal Width              Direction                       Description
             spim_txd                                  1            Out                        Transmit data line for the SPI
                                                                                               master

             spim_rxd                                  1            In                         Receive data line for the SPI
                                                                                               master



 SPI Controller                                                                                                    Altera Corporation

         Send Feedback
<!-- p.20-4 (pdf 2910) -->
                                                                                                                         cv_5v4
    20-4       Functional Description of the SPI Controller                                                           2020.02.28

                     Signal Name                   Signal Width         Direction                  Description
           spim_ss_in_n                                  1        In                    Master Contention Input

           spim_ssi_oe_n                                 1        Out                   Output enable for the SPI
                                                                                        master

           spim_ss_0_n                                   1        Out                   Slave Select 0
                                                                                        Slave select signal from SPI
                                                                                        master

           spim_ss_1_n                                   1        Out                   Slave Select 1
                                                                                        Allows second slave to be
                                                                                        connected to this master

           spim_ss_2_n                                   1        Out                   Slave Select 2
                                                                                        Allows third slave to be
                                                                                        connected to this master

           spim_ss_3_n                                   1        Out                   Slave Select 3
                                                                                        Allows fourth slave to be
                                                                                        connected to this master


      Table 20-4: SPI Slave Signals for FPGA Routing
           spis_txd                                      1        Out                   Transmit data line for the SPI
                                                                                        slave

           spis_rxd                                      1        In                    Receive data line for the SPI
                                                                                        slave

           spis_ss_in_n                                  1        In                    Master Contention Input

           spis_ssi_oe_n                                 1        Out                   Output enable for the SPI
                                                                                        slave

           spis_sclk_in                                  1        In                    Serial clock input




      Functional Description of the SPI Controller
      Protocol Details and Standards Compliance
               This section describes the functional operation of the SPI controller.



Altera Corporation                                                                                              SPI Controller

                                                                                                             Send Feedback
<!-- p.20-5 (pdf 2911) -->
cv_5v4
2020.02.28                                                                                      SPI Controller Overview      20-5

                  The host processor accesses data, control, and status information about the SPI controller through the
                  system bus interface. The SPI also interfaces with the DMA Controller. †
                  The HPS includes two general-purpose SPI master controllers and two general-purpose SPI slave control‐
                  lers.
                  The SPI controller can connect to any other SPI device using any of the following protocols:
                  • Motorola SPI Protocol †
                  • Texas Instruments Serial Protocol (SSP) †
                  • National Semiconductor Microwire Protocol †

      SPI Controller Overview
                  In order for the SPI controller to connect to a serial-master or serial-slave peripheral device, the peripheral
                  must have a least one of the following interfaces: †
                  • Motorola SPI protocol – A four-wire, full-duplex serial protocol from Motorola. The slave select line is
                    held high when the SPI controller is idle or disabled. For more information, refer to “Motorola SPI
                    Protocol”. †
                  • Texas Instruments Serial Protocol (SSP) – A four-wire, full-duplex serial protocol. The slave select line
                    used for SPI and Microwire protocols doubles as the frame indicator for the SSP protocol. For more
                    information, refer to “Texas Instruments Synchronous Serial Protocol (SSP)”. †
                  • National Semiconductor Microwire – A half-duplex serial protocol, which uses a control word
                    transmitted from the serial master to the target serial slave. For more information, refer to “National
                    Semiconductor Microwire Protocol”. You can program the FRF (frame format) bit field in the Control
                    Register 0 (CTRLR0) to select which protocol is used. †
                  The serial protocols supported by the SPI controller allow for serial slaves to be selected or addressed using
                  hardware. Serial slaves are selected under the control of dedicated hardware select lines. The number of
                  select lines generated from the serial master is equal to the number of serial slaves present on the bus. The
                  serial-master device asserts the select line of the target serial slave before data transfer begins. This
                  architecture is illustrated in part A of Figure 20-2. †
                  When implemented in software, the input select line for all serial slave devices should originate from a
                  single slave select output on the serial master. In this mode it is assumed that the serial master has only a
                  single slave select output. If there are multiple serial masters in the system, the slave select output from all
                  masters can be logically ANDed to generate a single slave select input for all serial slave devices. †
                  The main program in the software domain controls selection of the target slave device; this architecture is
                  illustrated in part B of the Figure 20-2 figure below. Software would control which slave is to respond to
                  the serial transfer request from the master device. †




 SPI Controller                                                                                                    Altera Corporation

         Send Feedback
<!-- p.20-6 (pdf 2912) -->
                                                                                                                                                             cv_5v4
    20-6       Serial Bit-Rate Clocks                                                                                                                     2020.02.28

      Figure 20-2: Hardware/Software Slave Selection


                               A                                                            B
                                                   Data Bus                                                          Data Bus
                                   Master                               Slave                      Master                             Slave
                                        ss_0                    ss                                          ss                   ss
                                        ss_1




                                                                        Slave                                                         Slave
                                                                ss                                                               ss


                         ss = Slave Select Line


               Related Information
               • Motorola SPI Protocol on page 20-16
               • Texas Instruments Synchronous Serial Protocol (SSP) on page 20-18
               • National Semiconductor Microwire Protocol on page 20-19

      Serial Bit-Rate Clocks

           SPI Master Bit-Rate Clock
               The maximum frequency of the SPI master bit-rate clock (sclk_out) is one-half the frequency of SPI
               master clock (spi_m_clk). This allows the shift control logic to capture data on one clock edge of
               sclk_out and propagate data on the opposite edge. The sclk_out line toggles only when an active
               transfer is in progress. At all other times it is held in an inactive state, as defined by the serial protocol
               under which it operates. †
      Figure 20-3: Maximum sclk_out/spi_m_clk Ratio

                                              Capture         Drive 1           Capture 1       Drive 2          Capture 2      Drive 3       Capture 3

               spi_m_clk



                sclk_out

                     txd/rxd                MSB


               The frequency of sclk_out can be derived from the equation below, where <SPI clock> is spi_m_clk for
               the master SPI modules and l4_main_clk for the slave SPI modules. †


Altera Corporation                                                                                                                               SPI Controller

                                                                                                                                              Send Feedback
<!-- p.20-7 (pdf 2913) -->
cv_5v4
2020.02.28                                                                                     SPI Slave Bit-Rate Clock     20-7

                  Fsclk_out = F<SPI clock> / SCKDV
                  SCKDV is a bit field in the register BAUDR, holding any even value in the range 2 to 65,534. If SCKDV is 0, then
                  sclk_out is disabled. †

                  The following equation describes the frequency ratio restrictions between the bit-rate clock sclk_out and
                  the SPI master peripheral clock. The SPI master peripheral clock must be at least double the offchip master
                  clock. †

      Table 20-5: SPI Master Peripheral Clock

       •                                                 SPI Master Peripheral Clock

             Fspi_m_clk >= 2 x (maximum Fsclk_out) †


             SPI Slave Bit-Rate Clock
                  The minimum frequency of l4_main_clk depends on the operation of the slave peripheral. If the slave
                  device is receive only, the minimum frequency of l4_main_clk is six times the maximum expected
                  frequency of the bit-rate clock from the master device (sclk_in). The sclk_in signal is double synchron‐
                  ized to the l4_main_clk domain, and then it is edge detected; this synchronization requires three
                  l4_main_clk periods. †

                  If the slave device is transmit and receive, the minimum frequency of l4_main_clk is eight times the
                  maximum expected frequency of the bit-rate clock from the master device (sclk_in). This ensures that
                  data on the master rxd line is stable before the master shift control logic captures the data. †
                  The frequency ratio restrictions between the bit-rate clock sclk_in and the SPI slave peripheral clock are
                  as follows: †
                  • Slave (receive only): Fl4_main_clk >= 6 multiply (maximum Fsclk_in) †
                  • Slave: Fl4_main_clk >= 8 multiply (maximum Fsclk_in) †

      Transmit and Receive FIFO Buffers
                  There are two 16-bit FIFO buffers, a transmit FIFO buffer and a receive FIFO buffer, with a depth of 256.
                  Data frames that are less than 16 bits in size must be right-justified when written into the transmit FIFO
                  buffer. The shift control logic automatically right-justifies receive data in the receive FIFO buffer. †
                  Each data entry in the FIFO buffers contains a single data frame. It is impossible to store multiple data
                  frames in a single FIFO buffer location; for example, you may not store two 8-bit data frames in a single
                  FIFO buffer location. If an 8-bit data frame is required, the upper 8-bits of the FIFO buffer entry are
                  ignored or unused when the serial shifter transmits the data. †
                  The transmit and receive FIFO buffers are cleared when the SPI controller is disabled (SSIENR=0) or reset.
                  The transmit FIFO buffer is loaded by write commands to the SPI data register (DR). Data are popped
                  (removed) from the transmit FIFO buffer by the shift control logic into the transmit shift register. The
                  transmit FIFO buffer generates a transmit FIFO empty interrupt request when the number of entries in
                  the FIFO buffer is less than or equal to the FIFO buffer threshold value. The threshold value, set through
                  the register TXFTLR, determines the level of FIFO buffer entries at which an interrupt is generated. The
                  threshold value allows you to provide early indication to the processor that the transmit FIFO buffer is
                  nearly empty. A Transmit FIFO Overflow Interrupt is generated if you attempt to write data into an
                  already full transmit FIFO buffer. †



 SPI Controller                                                                                                   Altera Corporation

           Send Feedback
<!-- p.20-8 (pdf 2914) -->
                                                                                                                           cv_5v4
    20-8       SPI Interrupts                                                                                           2020.02.28

               Data are popped from the receive FIFO buffer by read commands to the SPI data register (DR). The receive
               FIFO buffer is loaded from the receive shift register by the shift control logic. The receive FIFO buffer
               generates a receive FIFO full interrupt request when the number of entries in the FIFO buffer is greater
               than or equal to the FIFO buffer threshold value plus one. The threshold value, set through register
               RXFTLR, determines the level of FIFO buffer entries at which an interrupt is generated. †

               The threshold value allows you to provide early indication to the processor that the receive FIFO buffer is
               nearly full. A Receive FIFO Overrun Interrupt is generated when the receive shift logic attempts to load
               data into a completely full receive FIFO buffer. However, the newly received data are lost. A Receive FIFO
               Underflow Interrupt is generated if you attempt to read from an empty receive FIFO buffer. This alerts the
               processor that the read data are invalid. †
               Related Information
               Reset Manager on page 4-1
               For more information, refer to the Reset Manager chapter.

      SPI Interrupts
               The SPI controller supports combined interrupt requests, which can be masked. The combined interrupt
               request is the ORed result of all other SPI interrupts after masking. All SPI interrupts have active-high
               polarity level. The SPI interrupts are described as follows: †
               • Transmit FIFO Empty Interrupt – Set when the transmit FIFO buffer is equal to or below its threshold
                 value and requires service to prevent an underrun. The threshold value, set through a
                 software-programmable register, determines the level of transmit FIFO buffer entries at which an
                 interrupt is generated. This interrupt is cleared by hardware when data are written into the transmit
                 FIFO buffer, bringing it over the threshold level. †
               • Transmit FIFO Overflow Interrupt – Set when a master attempts to write data into the transmit FIFO
                 buffer after it has been completely filled. When set, new data writes are discarded. This interrupt
                 remains set until you read the transmit FIFO overflow interrupt clear register (TXOICR). †
               • Receive FIFO Full Interrupt – Set when the receive FIFO buffer is equal to or above its threshold value
                 plus 1 and requires service to prevent an overflow. The threshold value, set through a
                 software-programmable register, determines the level of receive FIFO buffer entries at which an
                 interrupt is generated. This interrupt is cleared by hardware when data are read from the receive FIFO
                 buffer, bringing it below the threshold level. †
               • Receive FIFO Overflow Interrupt – Set when the receive logic attempts to place data into the receive
                 FIFO buffer after it has been completely filled. When set, newly received data are discarded. This
                 interrupt remains set until you read the receive FIFO overflow interrupt clear register (RXOICR). †
               • Receive FIFO Underflow Interrupt – Set when a system bus access attempts to read from the receive
                 FIFO buffer when it is empty. When set, zeros are read back from the receive FIFO buffer. This
                 interrupt remains set until you read the receive FIFO underflow interrupt clear register (RXUICR). †
               • Combined Interrupt Request – ORed result of all the above interrupt requests after masking. To mask
                 this interrupt signal, you must mask all other SPI interrupt requests. †
               Transmit FIFO Overflow, Transmit FIFO Empty, Receive FIFO Full, Receive FIFO Underflow, and Receive
               FIFO Overflow interrupts can all be masked independently, using the Interrupt Mask Register (IMR). †

      Transfer Modes
               When transferring data on the serial bus, the SPI controller operates one of several modes. The transfer
               mode (TMOD) is set by writing to the TMOD field in control register 0 (CTRLR0).
               Note: The transfer mode setting does not affect the duplex of the serial transfer. TMOD is ignored for
                     Microwire transfers, which are controlled by the MWCR register. †



Altera Corporation                                                                                              SPI Controller

                                                                                                             Send Feedback
<!-- p.20-9 (pdf 2915) -->
cv_5v4
2020.02.28                                                                                        Transmit and Receive      20-9

      Transmit and Receive
                  When TMOD = 0, both transmit and receive logic are valid. The data transfer occurs as normal according
                  to the selected frame format (serial protocol). Transmit data are popped from the transmit FIFO buffer
                  and sent through the txd line to the target device, which replies with data on the rxd line. The receive data
                  from the target device is moved from the receive shift register into the receive FIFO buffer at the end of
                  each data frame. †

      Transmit Only
                  When TMOD = 1, any receive data are ignored. The data transfer occurs as normal, according to the
                  selected frame format (serial protocol). Transmit data are popped from the transmit FIFO buffer and sent
                  through the txd line to the target device, which replies with data on the rxd line. At the end of the data
                  frame, the receive shift register does not load its newly received data into the receive FIFO buffer. The data
                  in the receive shift register is overwritten by the next transfer. You should mask interrupts originating from
                  the receive logic when this mode is entered. †

      Receive Only
                  When TMOD = 2, the transmit data are invalid. In the case of the SPI slave, the transmit FIFO buffer is
                  never popped in Receive Only mode. The txd output remains at a constant logic level during the transmis‐
                  sion. The data transfer occurs as normal according to the selected frame format (serial protocol). The
                  receive data from the target device is moved from the receive shift register into the receive FIFO buffer at
                  the end of each data frame. You should mask interrupts originating from the transmit logic when this
                  mode is entered. †

      EEPROM Read
                  Note: This transfer mode is only valid for serial masters. †
                  When TMOD = 3, the transmit data is used to transmit an opcode, an address, or both to the EEPROM
                  device. This takes three data frames (8-bit opcode followed by 8-bit upper address and 8-bit lower
                  address). During the transmission of the opcode and address, no data is captured by the receive logic (as
                  long as the SPI master is transmitting data on its txd line, data on the rxd line is ignored). The SPI master
                  continues to transmit data until the transmit FIFO buffer is empty. You should ONLY have enough data
                  frames in the transmit FIFO buffer to supply the opcode and address to the EEPROM. If more data frames
                  are in the transmit FIFO buffer than are needed, then Read data is lost.
                  When the transmit FIFO buffer becomes empty (all control information has been sent), data on the
                  receive line (rxd) is valid and is stored in the receive FIFO buffer; the txd output is held at a constant logic
                  level. The serial transfer continues until the number of data frames received by the SPI master matches the
                  value of the NDF field in the CTRLR1 register plus one. †
                  Note: EEPROM read mode is not supported when the SPI controller is configured to be in the SSP mode.
                        †

      SPI Master
                  The SPI master initiates and controls all serial transfers with serial-slave peripheral devices. †
                  The serial bit-rate clock, generated and controlled by the SPI controller, is driven out on the sclk_out line.
                  When the SPI controller is disabled, no serial transfers can occur and sclk_out is held in “inactive” state,
                  as defined by the serial protocol under which it operates. †
                  Related Information
                  SPI Block Diagram on page 20-2


 SPI Controller                                                                                                   Altera Corporation

         Send Feedback
<!-- p.20-10 (pdf 2916) -->
                                                                                                                                  cv_5v4
    20-10      RXD Sample Delay                                                                                                2020.02.28

      RXD Sample Delay
               The SPI master device is capable of delaying the default sample time of the rxd signal in order to increase
               the maximum achievable frequency on the serial bus.
               Round trip routing delays on the sclk_out signal from the master and the rxd signal from the slave can
               mean that the timing of the rxd signal, as seen by the master, has moved away from the normal sampling
               time.
               Without the RXD sample delay, you must increase the baud rate for the transfer in order to ensure that the
               setup times on the rxd signal are within range. This reduces the frequency of the serial interface.
               Additional logic is included in the SPI master to delay the default sample time of the rxd signal. This
               additional logic can help to increase the maximum achievable frequency on the serial bus. †
               By writing to the rsd field of the RXD sample delay register (rx_sample_dly), you specify an additional
               amount of delay applied to the rxd sample. The delay is in number of l4_main_clk clock cycles, with 64
               maximum cycles allowed (zero is reserved). If the rsd field is programmed with a value exceeding 64, a
               zero delay is applied to the rxd sample.
               The sample delay logic has a resolution of one l4_main_clk cycle. Software can “train” the serial bus by
               coding a loop that continually reads from the slave and increments the master's RXD sample delay value
               until the correct data is received by the master. †
      Figure 20-4: Effects of Round Trip Routing Delays on sclk_out Signal

                                           dly=0

                                                            dly=4

                                                                                            baud-rate = 4

             spi_m_clk

              sclk_out

               txd_mst                      MSB                                                             LSB

               rxd_mst                                          MSB                                                       LSB



                sclk_in

               rxd_slv                              MSB                                                            LSB

               txd_slv                                      MSB                                                          LSB

               Red arrows indicates routing delay between master and slave devices
               Blue arrow indicates sampling delay within slave from receiving slk_in to driving txd out




Altera Corporation                                                                                                   SPI Controller

                                                                                                                  Send Feedback
<!-- p.20-11 (pdf 2917) -->
cv_5v4
2020.02.28                                                                                               Data Transfers     20-11

      Data Transfers
                  The SPI master starts data transfers when all the following conditions are met:
                  • The SPI master is enabled
                  • There is at least one valid entry in the transmit FIFO buffer
                  • A slave device is selected
                  When actively transferring data, the busy flag (BUSY) in the status register (SR) is set. You must wait until
                  the busy flag is cleared before attempting a new serial transfer. †
                  Note: The BUSY status is not set when the data are written into the transmit FIFO buffer. This bit gets set
                        only when the target slave has been selected and the transfer is underway. After writing data into
                        the transmit FIFO buffer, the shift logic does not begin the serial transfer until a positive edge of the
                        sclk_out signal is present. The delay in waiting for this positive edge depends on the baud rate of
                        the serial transfer. Before polling the BUSY status, you should first poll the Transit FIFO Empty (TFE)
                        status (waiting for 1) or wait for (BAUDR * SPI clock) clock cycles. †

      Master SPI and SSP Serial Transfers
                  “Motorola SPI Protocol” and “Texas Instruments Synchronous Serial Protocol (SSP)” describe the SPI and
                  SSP serial protocols, respectively. †
                  When the transfer mode is “transmit and receive” or “transmit only” (TMOD = 0 or TMOD = 1,
                  respectively), transfers are terminated by the shift control logic when the transmit FIFO buffer is empty.
                  For continuous data transfers, you must ensure that the transmit FIFO buffer does not become empty
                  before all the data have been transmitted. The transmit FIFO threshold level (TXFTLR) can be used to early
                  interrupt (Transmit FIFO Empty Interrupt) the processor indicating that the transmit FIFO buffer is
                  nearly empty. †
                  When the DMA is used in conjunction with the SPI master, the transmit data level (DMATDLR) can be
                  used to early request the DMA Controller, indicating that the transmit FIFO buffer is nearly empty. The
                  FIFO buffer can then be refilled with data to continue the serial transfer. The user may also write a block of
                  data (at least two FIFO buffer entries) into the transmit FIFO buffer before enabling a serial slave. This
                  ensures that serial transmission does not begin until the number of data frames that make up the
                  continuous transfer are present in the transmit FIFO buffer. †
                  When the transfer mode is “receive only” (TMOD = 2), a serial transfer is started by writing one “dummy”
                  data word into the transmit FIFO buffer when a serial slave is selected. The txd output from the SPI
                  controller is held at a constant logic level for the duration of the serial transfer. The transmit FIFO buffer is
                  popped only once at the beginning and may remain empty for the duration of the serial transfer. The end
                  of the serial transfer is controlled by the “number of data frames” (NDF) field in control register 1
                  (CTRLR1). †
                  If, for example, you want to receive 24 data frames from a serial-slave peripheral, you should program the
                  NDF field with the value 23; the receive logic terminates the serial transfer when the number of frames
                  received is equal to the NDF value plus one. This transfer mode increases the bandwidth of the system bus
                  as the transmit FIFO buffer never needs to be serviced during the transfer. The receive FIFO buffer should
                  be read each time the receive FIFO buffer generates a FIFO full interrupt request to prevent an overflow. †
                  When the transfer mode is “eeprom_read” (TMOD = 3), a serial transfer is started by writing the opcode
                  or address, or both, into the transmit FIFO buffer when a serial slave (EEPROM) is selected. The opcode
                  and address are transmitted to the EEPROM device, after which read data is received from the EEPROM
                  device and stored in the receive FIFO buffer. The end of the serial transfer is controlled by the NDF field in
                  the control register 1 (CTRLR1).
                  Note: EEPROM read mode is not supported when the SPI controller is configured to be in the SSP mode.
                        †

 SPI Controller                                                                                                    Altera Corporation

         Send Feedback
<!-- p.20-12 (pdf 2918) -->
                                                                                                                            cv_5v4
    20-12      Master Microwire Serial Transfers                                                                         2020.02.28

               The receive FIFO threshold level (RXFTLR) can be used to give early indication that the receive FIFO buffer
               is nearly full. When a DMA is used, the receive data level (DMARDLR) can be used to early request the
               DMA Controller, indicating that the receive FIFO buffer is nearly full. †
               Related Information
               • Motorola SPI Protocol on page 20-16
               • Texas Instruments Synchronous Serial Protocol (SSP) on page 20-18
               • SPI Controller Address Map and Register Definitions on page 20-33

      Master Microwire Serial Transfers
               “National Semiconductor Microwire Protocol” describes the Microwire serial protocol in detail. †
               Microwire serial transfers from the SPI serial master are controlled by the Microwire Control Register
               (MWCR). The MHS bit field enables and disables the Microwire handshaking interface. The MDD bit field
               controls the direction of the data frame (the control frame is always transmitted by the master and
               received by the slave). The MWMOD bit field defines whether the transfer is sequential or nonsequential. †
               All Microwire transfers are started by the SPI serial master when there is at least one control word in the
               transmit FIFO buffer and a slave is enabled. When the SPI master transmits the data frame (MDD =1), the
               transfer is terminated by the shift logic when the transmit FIFO buffer is empty. When the SPI master
               receives the data frame (MDD = 1), the termination of the transfer depends on the setting of the MWMOD bit
               field. If the transfer is nonsequential (MWMOD = 0), it is terminated when the transmit FIFO buffer is empty
               after shifting in the data frame from the slave. When the transfer is sequential (MWMOD = 1), it is terminated
               by the shift logic when the number of data frames received is equal to the value in the CTRLR1 register plus
               one. †
               When the handshaking interface on the SPI master is enabled (MHS =1), the status of the target slave is
               polled after transmission. Only when the slave reports a ready status does the SPI master complete the
               transfer and clear its BUSY status. If the transfer is continuous, the next control/data frame is not sent until
               the slave device returns a ready status. †
               Related Information
               National Semiconductor Microwire Protocol on page 20-19

      SPI Slave
               The SPI slave handles serial communication with transfer initiated and controlled by serial master
               peripheral devices.
               •     sclk_in—serial clock to the SPI slave †
               •     ss_in_n—slave select input to the SPI slave †
               •     ss_oe_n—output enable for the SPI master or slave †
               •     txd—transmit data line for the SPI master or slave †
               •     rxd—receive data line for the SPI master or slave †

               When the SPI serial slave is selected, it enables its txd data onto the serial bus. All data transfers to and
               from the serial slave are regulated on the serial clock line (sclk_in), driven from the SPI master device.
               Data are propagated from the serial slave on one edge of the serial clock line and sampled on the opposite
               edge. †
               When the SPI serial slave is not selected, it must not interfere with data transfers between the serial-master
               and other serial-slave devices. When the serial slave is not selected, its txd output is buffered, resulting in a
               high impedance drive onto the SPI master rxd line. The buffers shown in the Figure 20-5 figure are
               external to the SPI controller. spi_oe_n is the SPI slave output enable signal. †


Altera Corporation                                                                                                 SPI Controller

                                                                                                               Send Feedback
<!-- p.20-13 (pdf 2919) -->
cv_5v4
2020.02.28                                                                             Slave SPI and SSP Serial Transfers     20-13

                  The serial clock that regulates the data transfer is generated by the serial-master device and input to the
                  SPI slave on sclk_in. The slave remains in an idle state until selected by the bus master. When not actively
                  transmitting data, the slave must hold its txd line in a high impedance state to avoid interference with
                  serial transfers to other slave devices. The SPI slave output enable (ss_oe_n) signal is available for use to
                  control the txd output buffer. The slave continues to transfer data to and from the master device as long as
                  it is selected. If the master transmits to all serial slaves, a control bit (SLV_OE) in the SPI control register 0
                  (CTRLR0) can be programmed to inform the slave if it should respond with data from its txd line. †
      Figure 20-5: SPI Slave


                                                                                    HPS

                                       Master Device                                           SPI Slave
                                                  DO                                          rxd
                                                   DI                                         txd
                                                                                              ss_oe_n
                                                SCLK                                          sclk_in
                                                SS_O                                          ss_in_n

                                                SS_X



                                                                                              DI
                                                                                              DO
                                                                                              SCLK
                                                                                              SS
                                                                                                 Slave
                                                                                              Peripheral n


                  The slv_oe bit in the control register is only valid if the SPI slave interface is routed to the FPGA. To use
                  the SPI slave in a multi master system or in a system that requires the SPI slave TXD to be tri-stated, you
                  can do the following:
                  • If you want the SPI slave to control the tri-state of TXD, it must be routed to the FPGA first and use the
                    FPGA IO. HPS I/O can also be used via the Loan I/O interface (timing permitting).
                  • If you do not want to route to the FPGA, then software control of the TXD (tri-state) must be
                    performed with the already included code to control via an HPS GPIO input. Please refer to the pin
                    connection guidelines to find which GPIO pins correspond to which HPS SPI slave SS ports.

      Slave SPI and SSP Serial Transfers
                  “Motorola SPI Protocol” and the “Texas Instruments Synchronous Serial Protocol (SSP)” contain a
                  description of the SPI and SSP serial protocols, respectively. †
                  If the SPI slave is receive only (TMOD=2), the transmit FIFO buffer need not contain valid data because
                  the data currently in the transmit shift register is resent each time the slave device is selected. The TXE

 SPI Controller                                                                                                      Altera Corporation

         Send Feedback
<!-- p.20-14 (pdf 2920) -->
                                                                                                                          cv_5v4
    20-14      Serial Transfers                                                                                        2020.02.28

               error flag in the status register (SR) is not set when TMOD=2. You should mask the Transmit FIFO Empty
               Interrupt when this mode is used. †
               If the SPI slave transmits data to the master, you must ensure that data exists in the transmit FIFO buffer
               before a transfer is initiated by the serial-master device. If the master initiates a transfer to the SPI slave
               when no data exists in the transmit FIFO buffer, an error flag (TXE) is set in the SPI status register, and the
               previously transmitted data frame is resent on txd. For continuous data transfers, you must ensure that the
               transmit FIFO buffer does not become empty before all the data have been transmitted. The transmit FIFO
               threshold level register (TXFTLR) can be used to early interrupt (Transmit FIFO Empty Interrupt) the
               processor, indicating that the transmit FIFO buffer is nearly empty. When a DMA Controller is used, the
               DMA transmit data level register (DMATDLR) can be used to early request the DMA Controller, indicating
               that the transmit FIFO buffer is nearly empty. The FIFO buffer can then be refilled with data to continue
               the serial transfer. †
               The receive FIFO buffer should be read each time the receive FIFO buffer generates a FIFO full interrupt
               request to prevent an overflow. The receive FIFO threshold level register (RXFTLR) can be used to give early
               indication that the receive FIFO buffer is nearly full. When a DMA Controller is used, the DMA receive
               data level register (DMARDLR) can be used to early request the DMA controller, indicating that the receive
               FIFO buffer is nearly full. †
               Related Information
               • Motorola SPI Protocol on page 20-16
               • Texas Instruments Synchronous Serial Protocol (SSP) on page 20-18

      Serial Transfers
               “National Semiconductor Microwire Protocol” describes the Microwire serial protocol in detail, including
               timing diagrams and information about how data are structured in the transmit and receive FIFO buffers
               before and after a serial transfer. The Microwire protocol operates in much the same way as the SPI
               protocol. There is no decode of the control frame by the SPI slave device. †
               Related Information
               National Semiconductor Microwire Protocol on page 20-19




Altera Corporation                                                                                               SPI Controller

                                                                                                              Send Feedback
<!-- p.20-15 (pdf 2921) -->
cv_5v4
2020.02.28                                                                               Glue Logic for Master Port ss_in_n          20-15

      Glue Logic for Master Port ss_in_n
                  When configured as a master, the SPI has an input, ssi_in_n, which can be used by the deciding logic in a
                  multi-master system to disable one master when another has priority. The polarity of this signal depends
                  on the serial protocol in use, and the protocol is dynamically selectable.
                  Note: The signals necessary to support multi-master mode are only provided through the FPGA logic.
                  The table below lists the three protocols and the effect of ss_in_n on the ability of the master to transfer
                  data. Note that for the SSP protocol the effect of ss_in_n is inverted with respect to the other protocols.


                           Protocol                           ss_in_n value                            Effect on Serial Transfer
                                                                    1                                           Enabled
             Motorola SPI
                                                                    0                                           Disabled
                                                                    1                                           Enabled
             National Semiconductor Microwire
                                                                    0                                           Disabled
             Texas Instruments Serial Protocol                      1                                           Disabled
             (SSP)                                                  0                                           Enabled


      Figure 20-6: Arbitration Between Multiple Serial Masters

                                 SPI Master 1                                                          Slave Peripheral 1


                                            txd                                                          DI
                                      ssi_oe_n
                                            rxd                                                          DO
                                       sclk_out                                                          SCLK
                                        ss_n[0]                                XOR gate for SSP          SS
                                                                               interfaces
                                       ss_in_n
                                                                               XNOR gate for SSI and
                                                                               Microwire interfaces


                                 SPI Master 2

                                            txd
                                      ssi_oe_n
                                            rxd
                                       sclk_out
                                        ss_n[0]
                                       ss_in_n




 SPI Controller                                                                                                             Altera Corporation

         Send Feedback
<!-- p.20-16 (pdf 2922) -->
                                                                                                                                cv_5v4
    20-16      Partner Connection Interfaces                                                                                 2020.02.28

      Figure 20-7: SPI Configured as Master Device




                                SPI Master 1                                                   Slave Peripheral 1


                                          txd                                                   DI
                                    ssi_oe_n                                                    DO
                                          rxd                                                   SCLK
                                     sclk_out                                                   SS
                                      ss_n[0]                                                           .
                                      ss_n[1]                                                           .
                                                                                                        .
                                     ss_in_n                                                   Slave Peripheral n


                                                                                                DI
                                                                                                DO
                                                                                                SCLK
                                                    Glue
                                                    Logic
                                                                                                SS




      Partner Connection Interfaces
               The SPI can connect to any serial-master or serial-slave peripheral device using one of several interfaces.

      Motorola SPI Protocol
               With SPI, the clock polarity (SCPOL) configuration parameter determines whether the inactive state of
               the serial clock is high or low. The data frame can be 4 to 16 bits in length. †
               When the configuration parameter (SCPH = 0), data transmission begins on the falling edge of the slave
               select signal. The first data bit is captured by the master and slave peripherals on the first edge of the serial
               clock; therefore, valid data must be present on the txd and rxd lines prior to the first serial clock edge. †
               The slave select signal takes effect only when used as slave SPI. For master SPI, the data transmission
               begins as soon as the output enable signal is deasserted.
               The following signals are illustrated in the timing diagrams in this section: †




Altera Corporation                                                                                                     SPI Controller

                                                                                                                    Send Feedback
<!-- p.20-17 (pdf 2923) -->
cv_5v4
2020.02.28                                                                                       Motorola SPI Protocol     20-17

                  •   sclk_out—serial clock from SPI master †
                  •   sclk_in—serial clock from SPI slave †
                  •   ss_0_n—slave select signal from SPI master †
                  •   ss_oe_n—output enable for the SPI master or slave †
                  •   txd—transmit data line for the SPI master or slave †
                  •   rxd—receive data line for the SPI master or slave †

      Figure 20-8: SPI Serial Format (SCPH = 0)


                  sclk_out/in 0



                             txd        MS B                                                                    LS B
                                                                      4 - 16 bits
                             rxd      MS B                                                                      LS B
             ss_0_n/ss_in_n

                      ss_oe_n


                  There are four possible transfer modes on the SPI controller for performing SPI serial transactions; refer to
                  “Transfer Modes” . For transmit and receive transfers (transfer mode field (9:8) of the Control Register 0 =
                  0), data transmitted from the SPI controller to the external serial device is written into the transmit FIFO
                  buffer. Data received from the external serial device into the SPI controller is pushed into the receive FIFO
                  buffer. †
                  Note: For transmit only transfers (transfer mode field (9:8) of the Control Register 0 = 1), data transmitted
                        from the SPI controller to the external serial device is written into the transmit FIFO buffer. As the
                        data received from the external serial device is deemed invalid, it is not stored in the SPI receive
                        FIFO buffer. †
                  For receive only transfers (transfer mode field (9:8) of the Control Register 0 = 2), data transmitted from
                  the SPI controller to the external serial device is invalid, so a single dummy word is written into the
                  transmit FIFO buffer to begin the serial transfer. The txd output from the SPI controller is held at a
                  constant logic level for the duration of the serial transfer. Data received from the external serial device into
                  the SPI controller is pushed into the receive FIFO buffer. †
                  For EEPROM read transfers (transfer mode field [9:8] of the Control Register 0 = 3), the opcode or the
                  EEPROM address, or both, are written into the transmit FIFO buffer. During transmission of these control
                  frames, received data is not captured by the SPI master. After the control frames have been transmitted,
                  receive data from the EEPROM is stored in the receive FIFO buffer.




 SPI Controller                                                                                                   Altera Corporation

         Send Feedback
<!-- p.20-18 (pdf 2924) -->
                                                                                                                          cv_5v4
    20-18      Texas Instruments Synchronous Serial Protocol (SSP)                                                     2020.02.28

            SPI Serial Format
               Two different modes of continuous data transfers are supported:
               • When clock phase SCPH = 0 and clock polarity SCPOL = 0, the SPI Controller deasserts the slave
                 select signal between each data word and the serial clock is held to its default value while the slave
                 select signal is deasserted.†
               • When SCPH = 1 and SCPOL = 1, the slave select is held asserted (active low) for the duration of the
                 transfer.†
      Figure 20-9: Serial Format Continuous Transfers (SCPH = 0 and SCPOL = 0)


                         sclk_out/in 0
                         sclk_out/in 1
                                txd/rxd    LSB              MSB                   LSB             MSB
                     ss_0_n/ss_in_n
                             ssi_oe_n


      Figure 20-10: Serial Format Continuous Transfers (SCPH = 1 and SCPOL = 1)


                        sclk_out/in 0
                        sclk_out/in 1
                                   txd           MSB                   LSB    MSB                       LSB

                                   rxd           MSB                   LSB    MSB                       LSB
                     ss_0_n/ss_in_n
                            ssi_oe_n

               Related Information
               Transfer Modes on page 20-8

      Texas Instruments Synchronous Serial Protocol (SSP)
               Data transfers begin by asserting the frame indicator line (ss_0_n) for one serial clock period. Data to be
               transmitted are driven onto the txd line one serial clock cycle later; similarly data from the slave are
               driven onto the rxd line. Data are propagated on the rising edge of the serial clock (sclk_out/sclk_in)
               and captured on the falling edge. The length of the data frame ranges from 4 to 16 bits.




Altera Corporation                                                                                               SPI Controller

                                                                                                              Send Feedback
<!-- p.20-19 (pdf 2925) -->
cv_5v4
2020.02.28                                                                   National Semiconductor Microwire Protocol      20-19

                  Note: The slave select signal (ss_0_n) takes effect only when used as slave SPI. For master SPI, the data
                        transmission begins as soon as the output enable signal is deasserted.
      Figure 20-11: SSP Serial Format


                   sclk_out/in

                        txd/rxd                           MSB                                       LSB
             ss_0_n/ss_in_n

                     ss_oe_n


                  Continuous data frames are transferred in the same way as single data frames. The frame indicator is
                  asserted for one clock period during the same cycle as the LSB from the current transfer, indicating that
                  another data frame follows. †
      Figure 20-12: SSP Serial Format Continuous Transfer


                      sclk_out/in

                          txd/rxd                       MSB                                  LSB           MSB
               ss_0_n/ss_in_n

                        ss_oe_n



      National Semiconductor Microwire Protocol
                  For the master SPI, data transmission begins as soon as the output enable signal is deasserted. One-half
                  serial clock (sclk_out) period later, the first bit of the control is sent out on the txd line. The length of the
                  control word can be in the range 1 to 16 bits and is set by writing bit field CFS (bits 15:12) in CTRLR0. The
                  remainder of the control word is transmitted (propagated on the falling edge of sclk_out) by the SPI
                  serial master. During this transmission, no data are present (high impedance) on the serial master's rxd
                  line. †
                  The direction of the data word is controlled by the MDD bit field (bit 1) in the Microwire Control Register
                  (MWCR). When MDD=0, this indicates that the SPI serial master receives data from the external serial slave.
                  One clock cycle after the LSB of the control word is transmitted, the slave peripheral responds with a
                  dummy 0 bit, followed by the data frame, which can be 4 to 16 bits in length. Data are propagated on the
                  falling edge of the serial clock and captured on the rising edge. †
                  Continuous transfers from the Microwire protocol can be sequential or nonsequential, and are controlled
                  by the MWMOD bit field (bit 0) in the MWCR. †


 SPI Controller                                                                                                    Altera Corporation

         Send Feedback
<!-- p.20-20 (pdf 2926) -->
                                                                                                                         cv_5v4
    20-20      National Semiconductor Microwire Protocol                                                              2020.02.28

               Nonsequential continuous transfers occur, with the control word for the next transfer following
               immediately after the LSB of the current data word. †
               The only modification needed to perform a continuous nonsequential transfer is to write more control
               words into the transmit FIFO buffer. †
               During sequential continuous transfers, only one control word is transmitted from the SPI master. The
               transfer is started in the same manner as with nonsequential read operations, but the cycle is continued to
               read further data. The slave device automatically increments its address pointer to the next location and
               continues to provide data from that location. Any number of locations can be read in this manner; the SPI
               master terminates the transfer when the number of words received is equal to the value in the CTRLR1
               register plus one. †
               When MDD = 1, this indicates that the SPI serial master transmits data to the external serial slave.
               Immediately after the LSB of the control word is transmitted, the SPI master begins transmitting the data
               frame to the slave peripheral. †
               Note: The SPI controller does not support continuous sequential Microwire writes, where MDD = 1 and
                     MWMOD = 1. †

               Continuous transfers occur with the control word for the next transfer following immediately after the
               LSB of the current data word.
               The Microwire handshaking interface can also be enabled for SPI master write operations to external
               serial-slave devices. To enable the handshaking interface, you must write 1 into the MHS bit field (bit 2) on
               the MWCR register. When MHS is set to 1, the SPI serial master checks for a ready status from the slave
               device before completing the transfer, or transmitting the next control word for continuous transfers. †
               After the first data word has been transmitted to the serial-slave device, the SPI master polls the rxd input
               waiting for a ready status from the slave device. Upon reception of the ready status, the SPI master begins
               transmission of the next control word. After transmission of the last data frame has completed, the SPI
               master transmits a start bit to clear the ready status of the slave device before completing the transfer. †
               In the SPI slave, data transmission begins with the falling edge of the slave select signal (ss_in_0).
               One-half serial clock (sclk_in) period later, the first bit of the control is present on the rxd line. The
               length of the control word can be in the range of 1 to 16 bits and is set by writing bit field CFS in the
               CTRLR0 register. The CFS bit field must be set to the size of the expected control word from the serial
               master. The remainder of the control word is received (captured on the rising edge of sclk_in) by the SPI
               serial slave. During this reception, no data are driven (high impedance) on the serial slave's txd line. †
               The direction of the data word is controlled by the MDD bit field (bit 1) MWCR register. When MDD=0, this
               indicates that the SPI serial slave is to receive data from the external serial master. Immediately after the
               control word is transmitted, the serial master begins to drive the data frame onto the SPI slave rxd line.
               Data are propagated on the falling edge of the serial clock and captured on the rising edge. The slave-select
               signal is held active-low during the transfer and is deasserted one-half clock cycle later after the data are
               transferred. The SPI slave output enable signal is held inactive for the duration of the transfer. †
               When MDD=1, this indicates that the SPI serial slave transmits data to the external serial master.
               Immediately after the LSB of the control word is transmitted, the SPI slave transmits a dummy 0 bit,
               followed by the 4- to 16-bit data frame on the txd line. †
               Continuous transfers for a SPI slave occur in the same way as those specified for the SPI master. The SPI
               slave does not support the handshaking interface, as there is never a busy period. †




Altera Corporation                                                                                              SPI Controller

                                                                                                             Send Feedback
<!-- p.20-21 (pdf 2927) -->
cv_5v4
2020.02.28                                                                                        DMA Controller Interface     20-21

      Figure 20-13: Single SPI Serial Master Microwire Serial Transfer (MDD=0)


                            sclk_out
                                                  Control Word
                                    txd     MSB                  LSB
                                                                                    4 - 16 Bits
                                   rxd                                     MSB                          LSB

                            ssi_oe_n



      Figure 20-14: Single SPI Slave Microwire Serial Transfer (MDD=1)


                         sclk_out
                                                                                    Data Word
                             txd                                       0   MSB                            LSB
                                                Control Word

                             rxd          MSB                    LSB

                          ss_in_0

                         ssi_oe_n



      DMA Controller Interface
                  The SPI controller supports DMA signaling to indicate when the receive FIFO buffer has data ready to be
                  read or when the transmit FIFO buffer needs data. It requires two DMA channels, one for transmit data
                  and one for receive data. The SPI controller can issue single or burst DMA transfers and accepts burst
                  acknowledges from the DMA. System software can trigger the DMA burst mode by programming an
                  appropriate value into the threshold registers. The typical setting of the threshold register value is half full.
                  To enable the DMA Controller interface on the SPI controller, you must write the DMA Control Register
                  (DMACR). Writing a 1 into the TDMAE bit field of DMACR register enables the SPI transmit handshaking
                  interface. Writing a 1 into the RDMAE bit field of the DMACR register enables the SPI receive handshaking
                  interface. †

      Slave Interface
                  The host processor accesses data, control, and status information about the SPI controller through the
                  slave interface. The SPI supports a data bus width of 32 bits.




 SPI Controller                                                                                                       Altera Corporation

         Send Feedback
<!-- p.20-22 (pdf 2928) -->
                                                                                                                             cv_5v4
    20-22       Control and Status Register Access                                                                        2020.02.28

      Control and Status Register Access
                Control and status registers within the SPI controller are byte-addressable. The maximum width of the
                control or status register in the SPI controller is 16 bits. Therefore, all read and write operations to the SPI
                control and status registers require only one access. †

      Data Register Access
                The data register (DR) within the SPI controller is 16 bits wide in order to remain consistent with the
                maximum serial transfer size (data frame). A write operation to DR moves data from the slave write data
                bus into the transmit FIFO buffer. An read operation from DR moves data from the receive FIFO buffer
                onto the slave readback data bus. †
                Note: The DR register in the SPI controller occupies sixty-four 32-bit locations of the memory map to
                      facilitate burst transfers. There are no burst transactions on the system bus itself, but SPI supports
                      bursts on the system interconnect. Writing to any of these address locations has the same effect as
                      pushing the data from the slave write data bus into the transmit FIFO buffer. Reading from any of
                      these locations has the same effect as popping data from the receive FIFO buffer onto the slave
                      readback data bus. The FIFO buffers on the SPI controller are not addressable.

      Clocks and Resets
                The SPI controller uses the clock and reset signals shown in the following table.

      Table 20-6: SPI Controller Clocks and Resets

                                                                Master                                 Slave

            SPI clock                                spi_m_clk                      l4_main_clk


            SPI bit-rate clock                       sclk_out                       sclk_in


            Reset                                    spim_rst_n                     spis_rst_n



      Taking the SPI Controller Out of Reset
                When a cold or warm reset is issued in the HPS, the reset manager resets this module and holds it in reset
                until software releases it.
                After the Cortex-A9 MPCore CPU boots, it can deassert the reset signal by clearing the appropriate bits in
                the reset manager's corresponding reset register. For details about reset registers, refer to "Module Reset
                Signals".




Altera Corporation                                                                                                  SPI Controller

                                                                                                                 Send Feedback
<!-- p.20-23 (pdf 2929) -->
cv_5v4
2020.02.28                                                                                SPI Programming Model      20-23



      SPI Programming Model
                  This section describes the programming model for the SPI controller, for the following master and slave
                  transfer types:
                  •   Master SPI and SSP serial transfers
                  •   Master Microwire serial transfers
                  •   Slave SPI and SSP serial transfers
                  •   Slave Microwire serial transfers
                  •   Software Control for slave selection




 SPI Controller                                                                                             Altera Corporation

         Send Feedback
<!-- p.20-24 (pdf 2930) -->
                                                                                                                                          cv_5v4
    20-24      Master SPI and SSP Serial Transfers                                                                                     2020.02.28

      Master SPI and SSP Serial Transfers
      Figure 20-15: Master SPI or SSP Serial Transfer Software Flow

                                                               Idle



                                                           Disable SPI


                                                     Configure Slave by Writing
                                                      CTRLR0, CTRLR1, TXFTLR,
                                                       RXFTLR, MWCR, & IMR


                                                           Enable SPI



                                                           Write Data
                                                           to Tx FIFO
                                                                           TMOD = 10

                                                         Wait for Master
                                                         to Select Slave


                                                            Transfer
                                                           in Progress



                                                                             yes          Interrupt Service
                                                            Interrupt?
                                                                                               Routine
                                                                                   If the transmit FIFO makes the request
                                                                  no
                                                                                   and all data has not been sent, write
                                                                                   data to the transmit FIFO.

                                                                            yes    If the receive FIFO makes the request,
                                                              Busy?
                                                                                   read data from the receive FIFO.
                                                                                                                  TMOD = 01
                                                                   no
                                                             Read Rx
                                                              FIFO




               To complete an SPI or SSP serial transfer from the SPI master, follow these steps:
               1. If the SPI master is enabled, disable it by writing 0 to the SSI Enable register (SSIENR).
               2. Set up the SPI master control registers for the transfer. You can set these registers in any order.




Altera Corporation                                                                                                               SPI Controller

                                                                                                                              Send Feedback
<!-- p.20-25 (pdf 2931) -->
cv_5v4
2020.02.28                                                                         Master SPI and SSP Serial Transfers    20-25

                     • Write Control Register 0 (CTRLLR0). For SPI transfers, you must set the serial clock polarity and
                        serial clock phase parameters identical to the target slave device.
                     • If the transfer mode is receive only, write Control Register 1 (CTRLR1) with the number of frames in
                        the transfer minus 1. For example, if you want to receive four data frames, write 3 to this register.
                     • Write the Baud Rate Select Register (BAUDR) to set the baud rate for the transfer.
                     • Write the Transmit and Receive FIFO Threshold Level registers (TXFTLR and RXFTLR) to set FIFO
                        buffer threshold levels.
                     • Write the IMR register to set up interrupt masks.
                     • Write the Slave Enable Register (SER) register to enable the target slave for selection. If a slave is
                        enabled at this time, the transfer begins as soon as one valid data entry is present in the transmit
                        FIFO buffer. If no slaves are enabled prior to writing to the Data Register (DR), the transfer does not
                        begin until a slave is enabled.
                  3. Enable the SPI master by writing 1 to the SSIENR register.
                  4. Write data for transmission to the target slave into the transmit FIFO buffer (write DR). If no slaves
                     were enabled in the SER register at this point, enable it now to begin the transfer.
                  5. Poll the BUSY status to wait for the transfer to complete. If a transmit FIFO empty interrupt request is
                     made, write the transmit FIFO buffer (write DR). If a receive FIFO full interrupt request is made, read
                     the receive FIFO buffer (read DR).




 SPI Controller                                                                                                  Altera Corporation

         Send Feedback
<!-- p.20-26 (pdf 2932) -->
                                                                                                                                      cv_5v4
    20-26      Master Microwire Serial Transfers                                                                                   2020.02.28

               6. The shift control logic stops the transfer when the transmit FIFO buffer is empty. If the transfer mode is
                  receive only (TMOD = 2), the shift control logic stops the transfer when the specified number of frames
                  have been received. When the transfer is done, the BUSY status is reset to 0.
               7. If the transfer mode is not transmit only (TMOD is not equal to 1), read the receive FIFO buffer until it is
                  empty
               8. Disable the SPI master by writing 0 to SSIENR.

      Master Microwire Serial Transfers
      Figure 20-16: Microwire Serial

                                                         Idle



                                                     Disable SPI


                                             Configure Master by Writing
                                              CTRLR0, CTRLR1, BAUDR,
                                               TXFTLR, RXFTLR, MWCR,
                                                      IMR & SER


                                                     Enable SPI


                                                                           If the master receives data, the user only
                                                   Write Control &
                                                                           needs to write control frames into the TX
                                                   Data to Tx FIFO
                                                                           FIFO. Transfer begins when the first control
                                                                           word is present in the transmit FIFO and a
                                                      Transfer             slave is enabled.
                                                     in Progress



                                                                     yes           Interrupt Service
                                                      Interrupt?
                                                                                        Routine

                                                                           If the transmit FIFO makes the request
                                                            no
                                                                           and all data has not been sent, write
                                                                           data to the transmit FIFO.

                                                                     yes If the receive FIFO makes the request,
                                                        Busy?
                                                                           read data from the receive FIFO.
                                                                                                          MWCR[1] = 1
                                                            no
                                                      Read Rx
                                                       FIFO

Altera Corporation                                                                                                           SPI Controller

                                                                                                                          Send Feedback
<!-- p.20-27 (pdf 2933) -->
cv_5v4
2020.02.28                                                                             Master Microwire Serial Transfers     20-27

                  To complete a Microwire serial transfer from the SPI master, follow these steps:
                  1. If the SPI master is enabled, disable it by writing 0 to SSIENR.
                  2. Set up the SPI control registers for the transfer. You can set these registers in any order.
                     • Write CTRLR0 to set transfer parameters. If the transfer is sequential and the SPI master receives
                       data, write CTRLR1 with the number of frames in the transfer minus 1. For example, if you want to
                       receive four data frames, write 3 to this register.
                     • Write BAUDR to set the baud rate for the transfer.
                     • Write TXFTLR and RXFTLR to set FIFO buffer threshold levels.
                     • Write the IMR register to set up interrupt masks.
                     You can write the SER register to enable the target slave for selection. If a slave is enabled here, the
                     transfer begins as soon as one valid data entry is present in the transmit FIFO buffer. If no slaves are
                     enabled prior to writing to the DR register, the transfer does not begin until a slave is enabled.
                  3. Enable the SPI master by writing 1 to the SSIENR register.
                  4. If the SPI master transmits data, write the control and data words into the transmit FIFO buffer (write
                     DR). If the SPI master receives data, write the control word or words into the transmit FIFO buffer. If no
                     slaves were enabled in the SER register at this point, enable now to begin the transfer.
                  5. Poll the BUSY status to wait for the transfer to complete. If a transmit FIFO empty interrupt request is
                     made, write the transmit FIFO buffer (write DR). If a receive FIFO full interrupt request is made, read
                     the receive FIFO buffer (read DR).
                  6. The shift control logic stops the transfer when the transmit FIFO buffer is empty. If the transfer mode is
                     sequential and the SPI master receives data, the shift control logic stops the transfer when the specified
                     number of data frames is received. When the transfer is done, the BUSY status is reset to 0.
                  7. If the SPI master receives data, read the receive FIFO buffer until it is empty.
                  8. Disable the SPI master by writing 0 to SSIENR.
                  Related Information
                  SPI Controller Address Map and Register Definitions on page 20-33




 SPI Controller                                                                                                     Altera Corporation

         Send Feedback
<!-- p.20-28 (pdf 2934) -->
                                                                                                                                         cv_5v4
    20-28      Slave SPI and SSP Serial Transfers                                                                                     2020.02.28

      Slave SPI and SSP Serial Transfers
      Figure 20-17: Slave SPI or SSP Serial Transfer Software Flow

                                                              Idle



                                                          Disable SPI


                                                    Configure Slave by Writing
                                                     CTRLR0, CTRLR1, TXFTLR,
                                                      RXFTLR, MWCR, & IMR


                                                          Enable SPI



                                                          Write Data
                                                          to Tx FIFO
                                                                          TMOD = 10

                                                        Wait for Master
                                                        to Select Slave


                                                           Transfer
                                                          in Progress



                                                                            yes          Interrupt Service
                                                           Interrupt?
                                                                                              Routine
                                                                                  If the transmit FIFO makes the request
                                                                 no
                                                                                  and all data has not been sent, write
                                                                                  data to the transmit FIFO.

                                                                           yes    If the receive FIFO makes the request,
                                                             Busy?
                                                                                  read data from the receive FIFO.
                                                                                                                 TMOD = 01
                                                                  no
                                                            Read Rx
                                                             FIFO




               To complete a continuous serial transfer from a serial master to the SPI slave, follow these steps:
               1. If the SPI slave is enabled, disable it by writing 0 to SSIENR.
               2. Set up the SPI control registers for the transfer. You can set these registers in any order.




Altera Corporation                                                                                                              SPI Controller

                                                                                                                             Send Feedback
<!-- p.20-29 (pdf 2935) -->
cv_5v4
2020.02.28                                                                              Slave Microwire Serial Transfers    20-29

                     • Write CTRLR0 (for SPI transfers, set SCPH and SCPOL identical to the master device).
                     • Write TXFTLR and RXFTLR to set FIFO buffer threshold levels.
                     • Write the IMR register to set up interrupt masks.
                  3. Enable the SPI slave by writing 1 to the SSIENR register.
                  4. If the transfer mode is transmit and receive (TMOD= 0) or transmit only (TMOD= 1), write data for
                     transmission to the master into the transmit FIFO buffer (write DR). If the transfer mode is receive only
                     (TMOD= 2), you need not write data into the transmit FIFO buffer. The current value in the transmit
                     shift register is retransmitted.
                  5. The SPI slave is now ready for the serial transfer. The transfer begins when a serial-master device selects
                     the SPI slave.
                  6. When the transfer is underway, the BUSY status can be polled to return the transfer status. If a transmit
                     FIFO empty interrupt request is made, write the transmit FIFO buffer (write DR). If a receive FIFO full
                     interrupt request is made, read the receive FIFO buffer (read DR).
                  7. The transfer ends when the serial master removes the select input to the SPI slave. When the transfer is
                     completed, the BUSY status is reset to 0.
                  8. If the transfer mode is not transmit only (TMOD != 1), read the receive FIFO buffer until empty.
                  9. Disable the SPI slave by writing 0 to SSIENR.

      Slave Microwire Serial Transfers
                  For the SPI slave, the Microwire protocol operates in much the same way as the SPI protocol. The SPI slave
                  does not decode the control frame.

      Software Control for Slave Selection
                  When using software to select slave devices, the input select lines from serial slave devices is connected to
                  a single slave select output on the SPI master.

      Example: Slave Selection Software Flow for SPI Master
                  1. If the SPI master is enabled, disable it by writing 0 to SSIENR.
                  2. Write CTRLR0 to match the required transfer.
                  3. If the transfer is receive only, write the number of frames into CTRLR1.
                  4. Write BAUDR to set the transfer baud rate.
                  5. Write TXFTLR and RXFTLR to set FIFO buffer threshold levels.
                  6. Write IMR register to set interrupt masks.
                  7. Write SER register bit 0 to 1 to select slave 1 in this example.
                  8. Write SSIENR register bit 0 to 1 to enable SPI master.

      Example: Slave Selection Software Flow for SPI Slave
                  1. If the SPI slave is enabled, disable it by writing 0 to SSIENR.
                  2. Write CTRLR0 to match the required transfer.
                  3. Write TXFTLR and RXFTLR to set FIFO buffer threshold levels.
                  4. Write IMR register to set interrupt masks.
                  5. Write SSIENR register bit 0 to 1 to enable SPI slave.
                  6. If the SPI slave transmits data, write data into TX FIFO buffer.
                     Note: All other SPI slaves are disabled (SSIENR = 0) and therefore will not respond to an active level on
                           their ss_in_n port.
                  The FIFO buffer depth (FIFO_DEPTH) for both the RX and TX buffers in the SPI controller is 256 entries.

 SPI Controller                                                                                                    Altera Corporation

         Send Feedback
<!-- p.20-30 (pdf 2936) -->
                                                                                                                            cv_5v4
    20-30      DMA Controller Operation                                                                                  2020.02.28

      DMA Controller Operation
               To enable the DMA controller interface on the SPI controller, you must write the DMA Control Register
               (DMACR). Writing a 1 to the TDMAE bit field of DMACR register enables the SPI controller transmit
               handshaking interface. Writing a 1 to the RDMAE bit field of the DMACR register enables the SPI controller
               receive handshaking.†
               Related Information
               DMA Controller on page 17-1
               For details about the DMA controller, refer to the DMA Controller chapter.

      Transmit FIFO Buffer Underflow
               During SPI serial transfers, transmit FIFO buffer requests are made to the DMA Controller whenever the
               number of entries in the transmit FIFO buffer is less or equal to the value in DMA Transmit Data Level
               Register (DMATDLR); also known as the watermark level. The DMA Controller responds by writing a burst
               of data to the transmit FIFO buffer, of length specified as DMA burst length.†
               Note: Data should be fetched from the DMA often enough for the transmit FIFO buffer to perform serial
                     transfers continuously, that is, when the FIFO buffer begins to empty, another DMA request should
                     be triggered. Otherwise, the FIFO buffer will run out of data (underflow). To prevent this condition,
                     you must set the watermark level correctly.†
               Related Information
               DMA Controller on page 17-1
               For details about the DMA burst length microcode setup, refer to the DMA Controller chapter.

      Transmit FIFO Watermark

               Therefore, the goal in choosing a watermark level is to minimize the number of transactions per block,
               while at the same time keeping the probability of an underflow condition to an acceptable level. In
               practice, this is a function of the ratio of the rate at which the SPI transmits data to the rate at which the
               DMA can respond to destination burst requests. †

            Example 1: Transmit FIFO Watermark Level = 64
               Consider the example where the assumption is made: †
               DMA burst length = FIFO_DEPTH - DMATDLR
               Here the number of data items to be transferred in a DMA burst is equal to the empty space in the
               transmit FIFO buffer.
               Consider the following:
               •     Transmit FIFO watermark level = DMATDLR = 64 †
               •     DMA burst length = FIFO_DEPTH - DMATDLR = 192 †
               •     SPI transmit FIFO_DEPTH = 256 †
               •     Block transaction size = 960 †




Altera Corporation                                                                                                 SPI Controller

                                                                                                                Send Feedback
<!-- p.20-31 (pdf 2937) -->
cv_5v4
2020.02.28                                                             Example 2: Transmit FIFO Watermark Level = 192         20-31

      Figure 20-18: Transmit FIFO Watermark Level = 64

                                                          Transmit
                                                         FIFO Buffer

                                    FIFO_DEPTH = 256                     FIFO_DEPTH - DMATDLR = 192

                                                             Empty                                     Data In     DMA
                    Transmit FIFO                                        DMATDLR = 64                            Controller
                  Watermark Level
                         Data Out                             Full


                  The number of burst transactions needed equals the block size divided by the number of data items per
                  burst:
                  Block transaction size/DMA burst length = 960/192 = 5
                  The number of burst transactions in the DMA block transfer is 5. But the watermark level, DMATDLR, is
                  quite low. Therefore, there is a high probability that the SPI serial transmit line will need to transmit data
                  when there is no data left in the transmit FIFO buffer. This is a transmit underflow condition. This occurs
                  because the DMA has not had time to service the DMA request before the FIFO buffer becomes empty.

             Example 2: Transmit FIFO Watermark Level = 192
                  Consider the example where the assumption is made: †
                  DMA burst length = FIFO_DEPTH - DMATDLR
                  Here the number of data items to be transferred in a DMA burst is equal to the empty space in the
                  transmit FIFO buffer. Consider the following:
                  •   Transmit FIFO watermark level = DMATDLR = 192 †
                  •   DMA burst length = FIFO_DEPTH - DMATDLR = 64 †
                  •   SPI transmit FIFO_DEPTH = 256 †
                  •   Block transaction size = 960 †
      Figure 20-19: Transmit FIFO Watermark Level = 192

                                                          Transmit
                                                         FIFO Buffer
                                    FIFO_DEPTH = 256       Empty
                    Transmit FIFO
                                                                        FIFO_DEPTH - DMATDLR = 64
                  Watermark Level
                                                                                                      Data In      DMA
                                                             Full                                                Controller
                                                                        DMATDLR = 192
                        Data Out



                  Number of burst transactions in block: †

 SPI Controller                                                                                                  Altera Corporation

         Send Feedback
<!-- p.20-32 (pdf 2938) -->
                                                                                                                           cv_5v4
    20-32      Transmit FIFO Buffer Overflow                                                                            2020.02.28

               Block transaction size/DMA burst length = 960/64 = 15 †
               In this block transfer, there are 15 destination burst transactions in a DMA block transfer. But the
               watermark level, DMATDLR, is high. Therefore, the probability of SPI transmit underflow is low because the
               DMA controller has plenty of time to service the destination burst transaction request before the SPI
               transmit FIFO buffer becomes empty. †
               This case has a lower probability of underflow at the expense of more burst transactions per block. This
               provides a potentially greater amount of bursts per block and worse bus utilization than the former case.

      Transmit FIFO Buffer Overflow
               Setting the DMA transaction burst length to a value greater than the watermark level that triggers the
               DMA request may cause overflow when there is not enough space in the transmit FIFO buffer to service
               the destination burst request. Therefore, the following equation must be adhered to in order to avoid
               overflow: †
               DMA burst length <= FIFO_DEPTH - DMATDLR
               In Example 2: Transmit Watermark Level = 192, the amount of space in the transmit FIFO buffer at the
               time of the burst request is made is equal to the DMA burst length. Thus, the transmit FIFO buffer may be
               full, but not overflowed, at the completion of the burst transaction.
               Therefore, for optimal operation, DMA burst length should be set at the FIFO buffer level that triggers a
               transmit DMA request; that is: †
               DMA burst length = FIFO_DEPTH - DMATDLR
               Adhering to this equation reduces the number of DMA bursts needed for block transfer, and this in turn
               improves bus utilization. †
               The transmit FIFO buffer will not be full at the end of a DMA burst transfer if the SPI controller has
               successfully transmitted one data item or more on the serial transmit line during the transfer. †
               Related Information
               Transmit FIFO Watermark on page 20-30

      Receive FIFO Buffer Overflow
               During SPI serial transfers, receive FIFO buffer requests are made to the DMA whenever the number of
               entries in the receive FIFO buffer is at or above the DMA Receive Data Level Register, that is
               DMARDLR + 1.This is known as the watermark level. The DMA responds by fetching a burst of data from the
               receive FIFO buffer. †
               Data should be fetched by the DMA often enough for the receive FIFO buffer to accept serial transfers
               continuously, that is, when the FIFO buffer begins to fill, another DMA transfer is requested. Otherwise
               the FIFO buffer will fill with data (overflow). To prevent this condition, the user must set the watermark
               level correctly. †

      Choosing Receive Watermark Level
               Similar to choosing the transmit watermark level, the receive watermark level, DMATDLR + 1, should be set
               to minimize the probability of overflow. It is a trade off between the number of DMA burst transactions
               required per block versus the probability of an overflow occurring. †
               Related Information
               Texas Instruments Synchronous Serial Protocol (SSP) on page 20-18



Altera Corporation                                                                                             SPI Controller

                                                                                                            Send Feedback
<!-- p.20-33 (pdf 2939) -->
cv_5v4
2020.02.28                                                                              Receive FIFO Buffer Underflow        20-33

      Receive FIFO Buffer Underflow
                  Setting the source transaction burst length greater than the watermark level can cause underflow where
                  there is not enough data to service the source burst request. Therefore, the following equation must be
                  adhered to avoid underflow: †
                  DMA burst length = DMATDLR + 1
                  If the number of data items in the receive FIFO buffer is equal to the source burst length at the time of the
                  burst request is made, the receive FIFO buffer may be emptied, but not underflowed, at the completion of
                  the burst transaction. For optimal operation, DMA burst length should be set at the watermark
                  level,DMATDLR + 1. †
                  Adhering to this equation reduces the number of DMA bursts in a block transfer, which in turn can
                  improve bus utilization. †
                  Note: The receive FIFO buffer will not be empty at the end of the source burst transaction if the SPI
                        controller has successfully received one data item or more on the serial receive line during the burst.
                        †
      Figure 20-20: Receive FIFO Buffer

                                                          Receive
                                                        FIFO Buffer

                                                           Empty
                                                                                        Data Out                  DMA
                   Transmit FIFO
                  Watermark Level                                                                               Controller
                                                                          DMARDLR + 1
                                                            Full
                         Data In




      SPI Controller Address Map and Register Definitions
                  The address map and register definitions for the HPS-FPGA bridges consist of the following regions:
                  •   SPI Slave Module 0
                  •   SPI Slave Module 1
                  •   SPI Master Module 0
                  •   SPI Master Module 1
                  Related Information
                  • Introduction to the Hard Processor System on page 2-1
                    The base addresses of all modules are also listed in the Introduction to the Hard Processor System
                    chapter.
                  • https://www.intel.com/content/www/us/en/programmable/hps/cyclone-v/hps.html

      SPI Master Module Address Map
                  Registers in the SPI Master module


 SPI Controller                                                                                                  Altera Corporation

         Send Feedback
<!-- p.20-34 (pdf 2940) -->
                                                                                                                       cv_5v4
    20-34      SPI Master Module Address Map                                                                        2020.02.28

                                Module Instance                                     Base Address
            spim0                                                0xFFF00000

            spim1                                                0xFFF01000


            SPI Master Module

                     Register               Offset   Width Acces   Reset Value                Description
                                                             s
            ctrlr0 on page 20-35              0x0     32    RW        0x7        Control Register 0
            ctrlr1 on page 20-38              0x4     32    RW        0x0        Control Register 1
            spienr on page 20-39              0x8     32    RW        0x0        Enable Register
            mwcr on page 20-40                0xC     32    RW        0x0        Microwire Control Register
            ser on page 20-42                0x10     32    RW        0x0        Slave Enable Register
            baudr on page 20-43              0x14     32    RW        0x0        Baud Rate Select Register
            txftlr on page 20-43             0x18     32    RW        0x0        Transmit FIFO Threshold Level
                                                                                 Register
            rxftlr on page 20-44             0x1C     32    RW        0x0        Receive FIFO Threshold Level
                                                                                 Register
            txflr on page 20-45              0x20     32    RO        0x0        Transmit FIFO Level Register
            rxflr on page 20-46              0x24     32    RO        0x0        Receive FIFO Level Register
            sr on page 20-46                 0x28     32    RO        0x6        Status Register
            imr on page 20-48                0x2C     32    RW        0x3F       Interrupt Mask Register
            isr on page 20-49                0x30     32    RO        0x0        Interrupt Status Register
            risr on page 20-51               0x34     32    RO        0x0        Raw Interrupt Status Register
            txoicr on page 20-53             0x38     32    RO        0x0        Transmit FIFO Overflow Interrupt
                                                                                 Clear Register
            rxoicr on page 20-53             0x3C     32    RO        0x0        Receive FIFO Overflow Interrupt
                                                                                 Clear Register
            rxuicr on page 20-54             0x40     32    RO        0x0        Receive FIFO Underflow Interrupt
                                                                                 Clear Register
            icr on page 20-55                0x48     32    RO        0x0        Interrupt Clear Register
            dmacr on page 20-56              0x4C     32    RW        0x0        DMA Control Register
            dmatdlr on page 20-              0x50     32    RW        0x0        DMA Transmit Data Level
            57                                                                   Register
            dmardlr on page 20-              0x54     32    RW        0x0        DMA Receive Data Level Register
            58

            idr on page 20-58                0x58     32    RO     0x5510000     Identification Register




Altera Corporation                                                                                            SPI Controller

                                                                                                           Send Feedback
<!-- p.20-35 (pdf 2941) -->
cv_5v4
2020.02.28                                                                                                                          ctrlr0    20-35

                     Register                    Offset     Width Acces                Reset Value                        Description
                                                                    s
             spi_version_id on                   0x5C         32           RW          0x3332302A         Component Version Register
             page 20-59

             dr on page 20-60                    0x60         32           RW             0x0             Data Register
             rx_sample_dly on page               0xF0         32           RW             0x0             RX Sample Delay Register
             20-60


      ctrlr0
                  This register controls the serial data transfer. It is impossible to write to this register when the SPI Master is
                  enabled. The SPI Master is enabled and disabled by writing to the SPIENR register.


                       Module Instance                                          Base Address                                Register Address
             spim0                                          0xFFF00000                                               0xFFF00000

             spim1                                          0xFFF01000                                               0xFFF01000


                  Offset: 0x0
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                          Bit Fields

             31       30        29   28     27        26      25          24      23       22        21         20   19       18       17       16

                                                                          Reserved

             15       14        13   12     11        10      9           8        7        6        5          4    3        2         1       0

                       cfs                 srl      Reser          tmod         scpol     scph            frf                       dfs
                                                     ved
                     RW 0x0                 RW                 RW 0x0             RW        RW        RW 0x0                       RW 0x7
                                           0x0                                   0x0       0x0




 SPI Controller                                                                                                                      Altera Corporation

         Send Feedback
<!-- p.20-36 (pdf 2942) -->
                                                                                                              cv_5v4
    20-36         ctrlr0                                                                                   2020.02.28

            ctrlr0 Fields

            Bit             Name                         Description                        Access       Reset
        15:12        cfs           Selects the length of the control word for the            RW            0x0
                                   Microwire frame format. The length (in bits) is the
                                   value of this field plus 1.

                                       Value                    Description
                                   0x0           1-bit control word
                                   0x1           2-bit control word
                                   0x2           3-bit control word
                                   0x3           4-bit control word
                                   0x4           5-bit control word
                                   0x5           6-bit control word
                                   0x6           7-bit control word
                                   0x7           8-bit control word
                                   0x8           9-bit control word
                                   0x9           10-bit control word
                                   0xA           11-bit control word
                                   0xB           12-bit control word
                                   0xC           13-bit control word
                                   0xD           14-bit control word
                                   0xE           15-bit control word
                                   0xF           16-bit control word

            11       srl           Used for testing purposes only. When internally           RW            0x0
                                   active, connects the transmit shift register output to
                                   the receive shift register input.

                                     Value                     Description
                                   0x0         Normal Mode Operation
                                   0x1         Test Mode Operation




Altera Corporation                                                                                   SPI Controller

                                                                                               Send Feedback
<!-- p.20-37 (pdf 2943) -->
cv_5v4
2020.02.28                                                                                     ctrlr0    20-37

             Bit           Name                           Description                         Access    Reset
             9:8   tmod           Selects the mode of transfer for serial communica‐           RW        0x0
                                  tion. This field does not affect the transfer duplicity.
                                  Only indicates whether the receive or transmit data
                                  are valid. In transmit-only mode, data received from
                                  the external device is not valid and is not stored in the
                                  receive FIFO memory. It is overwritten on the next
                                  transfer. In receive-only mode, transmitted data are
                                  not valid. After the first write to the transmit FIFO,
                                  the same word is retransmitted for the duration of the
                                  transfer. In transmit-and-receive mode, both transmit
                                  and receive data are valid. The transfer continues until
                                  the transmit FIFO is empty. Data received from the
                                  external device are stored into the receive FIFO
                                  memory, where it can be accessed by the host
                                  processor.

                                     Value                      Description
                                  0x0           Transmit & and Receive
                                  0x1           Transmit Only
                                  0x2           Receive Only
                                  0x3           EEPROM Read

             7     scpol          Valid when the frame format (FRF) is set to Motorola         RW        0x0
                                  SPI. Used to select the polarity of the inactive serial
                                  clock, which is held inactive when the SPI Master is
                                  not actively transferring data on the serial bus.

                                   Value                       Description
                                  0x0        Inactive state of serial clock is low
                                  0x1        Inactive state of serial clock is high

             6     scph           Valid when the frame format (FRF) is set to Motorola         RW        0x0
                                  SPI. The serial clock phase selects the relationship of
                                  the serial clock with the slave select signal. When
                                  SCPH = 0, data are captured on the first edge of the
                                  serial clock. When SCPH = 1, the serial clock starts
                                  toggling one cycle after the slave select line is
                                  activated, and data are captured on the second edge of
                                  the serial clock.

                                  Value                       Description
                                  0x0      Serial clock toggles in middle of first data bit
                                  0x1      Serial clock toggles at start of first data bit




 SPI Controller                                                                                 Altera Corporation

         Send Feedback
<!-- p.20-38 (pdf 2944) -->
                                                                                                                               cv_5v4
    20-38         ctrlr1                                                                                                    2020.02.28

            Bit                   Name                                  Description                          Access       Reset
            5:4      frf                         Selects which serial protocol transfers the data.             RW           0x0

                                                    Value                     Description
                                                  0x0         Motorola SPI
                                                  0x1         Texas Instruments SSP
                                                  0x2         National Semi Microwire

            3:0      dfs                         Selects the data frame length. When the data frame            RW           0x7
                                                 size is programmed to be less than 16 bits, the receive
                                                 data are automatically right-justified by the receive
                                                 logic, with the upper bits of the receive FIFO zero-
                                                 padded. You must right-justify transmit data before
                                                 writing into the transmit FIFO. The transmit logic
                                                 ignores the upper unused bits when transmitting the
                                                 data.

                                                    Value                     Description
                                                  0x3         4-bit serial data transfer
                                                  0x4         5-bit serial data transfer
                                                  0x5         6-bit serial data transfer
                                                  0x6         7-bit serial data transfer
                                                  0x7         8-bit serial data transfer
                                                  0x8         9-bit serial data transfer
                                                  0x9         10-bit serial data transfer
                                                  0xA         11-but serial data
                                                  0xB         12-bit serial data
                                                  0xC         13-bit serial data
                                                  0xD         14-bit serial data
                                                  0xE         15-bit serial data
                                                  0xF         16-bit serial data



      ctrlr1
                  Control register 1 controls the end of serial transfers when in receive-only mode. It is impossible to write
                  to this register when the SPI Master is enabled.The SPI Master is enabled and disabled by writing to the
                  SPIENR register.


                           Module Instance                    Base Address                         Register Address
            spim0                                       0xFFF00000                    0xFFF00004




Altera Corporation                                                                                                    SPI Controller

                                                                                                                 Send Feedback
<!-- p.20-39 (pdf 2945) -->
cv_5v4
2020.02.28                                                                                                           spienr     20-39

                        Module Instance                        Base Address                            Register Address
             spim1                                      0xFFF01000                        0xFFF01004


                   Offset: 0x4
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30        29      28   27   26     25     24         23    22      21    20      19     18         17      16

                                                                 Reserved

             15        14        13      12   11   10     9      8          7     6        5    4        3     2          1       0

                                                                      ndf
                                                                  RW 0x0



             ctrlr1 Fields

             Bit                      Name                                  Description                             Access     Reset
         15:0         ndf                          When TMOD = 10 or TMOD =11, this register field                   RW         0x0
                                                   sets the number of data frames to be continuously
                                                   received by the SPI Master. The SPI Master continues
                                                   to receive serial data until the number of data frames
                                                   received is equal to this register value plus 1, which
                                                   enables you to receive up to 64 KB of data in a
                                                   continuous transfer.


      spienr
                   Enables and Disables all SPI operations.


                        Module Instance                        Base Address                            Register Address
             spim0                                      0xFFF00000                        0xFFF00008

             spim1                                      0xFFF01000                        0xFFF01008


                   Offset: 0x8
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.



 SPI Controller                                                                                                        Altera Corporation

         Send Feedback
<!-- p.20-40 (pdf 2946) -->
                                                                                                                                          cv_5v4
    20-40         mwcr                                                                                                                 2020.02.28

                                                                     Bit Fields

            31        30        29      28   27   26       25       24       23     22      21    20      19     18         17          16

                                                                    Reserved

            15        14        13      12   11   10       9         8        7     6        5    4        3     2          1           0

                                                               Reserved                                                              spi_en
                                                                                                                                     RW 0x0



            spienr Fields

            Bit                      Name                                     Description                             Access         Reset
            0        spi_en                       Enables and disables all SPI Master operations. When                 RW              0x0
                                                  disabled, all serial transfers are halted immediately.
                                                  Transmit and receive FIFO buffers are cleared when
                                                  the device is disabled. It is impossible to program
                                                  some of the SPI Master control registers when
                                                  enabled.

                                                   Value                          Description
                                                  0x0           Disables serial transfer operations
                                                  0x1           Enables serial transfer operations



      mwcr
                  This register controls the direction of the data word for the half-duplex Microwire serial protocol. It is
                  impossible to write to this register when the SPI Master is enabled. The SPI Master is enabled and disabled
                  by writing to the SPIENR register.


                         Module Instance                          Base Address                           Register Address
            spim0                                       0xFFF00000                          0xFFF0000C

            spim1                                       0xFFF01000                          0xFFF0100C


                  Offset: 0xC
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.




Altera Corporation                                                                                                               SPI Controller

                                                                                                                         Send Feedback
<!-- p.20-41 (pdf 2947) -->
cv_5v4
2020.02.28                                                                                                   mwcr      20-41

                                                                Bit Fields

             31     30     29      28   27   26       25       24       23     22      21   20   19    18         17     16

                                                               Reserved

             15     14     13      12   11   10       9        8         7     6       5    4    3      2         1      0

                                               Reserved                                                mhs     mdd     mwmod
                                                                                                        RW      RW     RW 0x0
                                                                                                       0x0     0x0



             mwcr Fields

             Bit                Name                                     Description                        Access     Reset
             2     mhs                       Used to enable and disable the busy/ready                       RW         0x0
                                             handshaking interface for the Microwire protocol.
                                             When enabled, the SPI Master checks for a ready
                                             status from the target slave, after the transfer of the
                                             last data/control bit, before clearing the BUSY status
                                             in the SR register.

                                              Value                          Description
                                             0x0           Handshaking interface is disabled
                                             0x1           Handshaking interface is enabled

             1     mdd                       Defines the direction of the data word when the                 RW         0x0
                                             Microwire serial protocol is used.

                                                  Value                       Description
                                             0x0             SPI Master receives data
                                             0x1             SPI Master transmits data

             0     mwmod                     Defines whether the Microwire transfer is sequential            RW         0x0
                                             or non-sequential. When sequential mode is used,
                                             only one control word is needed to transmit or receive
                                             a block of data words. When non-sequential mode is
                                             used, there must be a control word for each data word
                                             that is transmitted or received.

                                                  Value                       Description
                                             0x0             non-sequential transfer
                                             0x1             sequential transfer




 SPI Controller                                                                                               Altera Corporation

         Send Feedback
<!-- p.20-42 (pdf 2948) -->
                                                                                                                                        cv_5v4
    20-42         ser                                                                                                                2020.02.28

      ser
                  The register enables the individual slave select output lines from the SPI Master. Up to 4 slave-select output
                  pins are available on the SPI Master. You cannot write to this register when SPI Master is busy and when
                  SPI_EN = 1.


                         Module Instance                         Base Address                          Register Address
            spim0                                       0xFFF00000                        0xFFF00010

            spim1                                       0xFFF01000                        0xFFF01010


                  Offset: 0x10
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                   Bit Fields

            31           30    29      28   27    26        25     24      23     22      21    20      19     18         17          16

                                                                   Reserved

            15           14    13      12   11    10        9      8        7     6        5    4        3     2          1           0

                                                 Reserved                                                             ser
                                                                                                                    RW 0x0



            ser Fields

            Bit                     Name                                    Description                             Access         Reset
            3:0         ser                       Each bit in this register corresponds to a slave select            RW              0x0
                                                  line (spim_ss_x_n] from the SPI Master. When a bit
                                                  in this register is set (1), the corresponding slave
                                                  select line from the master is activated when a serial
                                                  transfer begins. It should be noted that setting or
                                                  clearing bits in this register have no effect on the
                                                  corresponding slave select outputs until a transfer is
                                                  started. Before beginning a transfer, you should
                                                  enable the bit in this register that corresponds to the
                                                  slave device with which the master wants to
                                                  communicate. When not operating in broadcast
                                                  mode, only one bit in this field should be set.

                                                       Value                      Description
                                                  0x0             Slave x Not Selected
                                                  0x1             Slave x Selected




Altera Corporation                                                                                                             SPI Controller

                                                                                                                       Send Feedback
<!-- p.20-43 (pdf 2949) -->
cv_5v4
2020.02.28                                                                                                              baudr     20-43

      baudr
                   This register derives the frequency of the serial clock that regulates the data transfer. The 16-bit field in this
                   register defines the spi_m_clk divider value. It is impossible to write to this register when the SPI Master is
                   enabled. The SPI Master is enabled and disabled by writing to the SPIENR register.


                        Module Instance                         Base Address                              Register Address
             spim0                                       0xFFF00000                          0xFFF00014

             spim1                                       0xFFF01000                          0xFFF01014


                   Offset: 0x14
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                   Bit Fields

             31        30       29      28   27     26     25      24      23        22      21    20      19     18         17     16

                                                                   Reserved

             15        14       13      12   11     10      9      8           7     6        5    4        3     2          1      0

                                                                       sckdv
                                                                    RW 0x0



             baudr Fields

             Bit                     Name                                      Description                             Access     Reset
         15:0         sckdv                        The LSB for this field is always set to 0 and is                     RW         0x0
                                                   unaffected by a write operation, which ensures an
                                                   even value is held in this register. If the value is 0, the
                                                   serial output clock (spim_sclk_out) is disabled. The
                                                   frequency of the spim_sclk_out is derived from the
                                                   following equation: Fspim_sclk_out = Fspi_m_clk/
                                                   SCKDV where SCKDV is any even value between 2
                                                   and 65534. For example: for Fspi_m_clk =
                                                   3.6864MHz and SCKDV =2 Fspim_sclk_out =
                                                   3.6864/2 = 1.8432MHz


      txftlr
                   This register controls the threshold value for the transmit FIFO memory. It is impossible to write to this
                   register when the SPI Master is enabled. The SPI Master is enabled and disabled by writing to the SPIENR
                   register.




 SPI Controller                                                                                                          Altera Corporation

         Send Feedback
<!-- p.20-44 (pdf 2950) -->
                                                                                                                                         cv_5v4
    20-44         rxftlr                                                                                                              2020.02.28

                           Module Instance                        Base Address                          Register Address
            spim0                                          0xFFF00000                      0xFFF00018

            spim1                                          0xFFF01000                      0xFFF01018


                  Offset: 0x18
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                    Bit Fields

            31         30       29      28       27   26     25     24      23     22      21    20      19     18         17          16

                                                                    Reserved

            15         14       13      12       11   10     9      8        7     6        5    4        3     2          1           0

                                      Reserved                                                          tft
                                                                                                      RW 0x0



            txftlr Fields

            Bit                      Name                                    Description                             Access         Reset
            7:0      tft                              Controls the level of entries (or below) at which the           RW              0x0
                                                      transmit FIFO controller triggers an interrupt. When
                                                      the number of transmit FIFO entries is less than or
                                                      equal to this value, the transmit FIFO empty interrupt
                                                      is triggered.


      rxftlr
                  This register controls the threshold value for the receive FIFO memory. It is impossible to write to this
                  register when the SPI Master is enabled. The SPI Master is enabled and disabled by writing to the SPIENR
                  register.


                           Module Instance                        Base Address                          Register Address
            spim0                                          0xFFF00000                      0xFFF0001C

            spim1                                          0xFFF01000                      0xFFF0101C


                  Offset: 0x1C
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.


Altera Corporation                                                                                                              SPI Controller

                                                                                                                        Send Feedback
<!-- p.20-45 (pdf 2951) -->
cv_5v4
2020.02.28                                                                                                              txflr    20-45

                                                                     Bit Fields

             31        30       29      28       27   26     25     24       23     22      21    20       19    18         17     16

                                                                    Reserved

             15        14       13      12       11   10      9      8        7     6        5    4        3     2          1      0

                                      Reserved                                                           rft
                                                                                                       RW 0x0



             rxftlr Fields

             Bit                     Name                                     Description                             Access     Reset
             7:0     rft                              Controls the level of entries (or above) at which the            RW         0x0
                                                      receive FIFO controller triggers an interrupt. When
                                                      the number of receive FIFO entries is greater than or
                                                      equal to this value + 1, the receive FIFO full interrupt
                                                      is triggered.


      txflr
                   This register contains the number of valid data entries in the transmit FIFO memory. Ranges from 0 to
                   256.


                        Module Instance                           Base Address                           Register Address
             spim0                                         0xFFF00000                       0xFFF00020

             spim1                                         0xFFF01000                       0xFFF01020


                   Offset: 0x20
                   Access: RO
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                     Bit Fields

             31        30       29      28       27   26     25     24       23     22      21    20       19    18         17     16

                                                                    Reserved

             15        14       13      12       11   10      9      8        7     6        5    4        3     2          1      0

                                  Reserved                                                        txtfl
                                                                                                  RO 0x0




 SPI Controller                                                                                                         Altera Corporation

         Send Feedback
<!-- p.20-46 (pdf 2952) -->
                                                                                                                                      cv_5v4
    20-46         rxflr                                                                                                            2020.02.28

            txflr Fields

            Bit                     Name                                  Description                             Access         Reset
            8:0      txtfl                       Contains the number of valid data entries in the                  RO              0x0
                                                 transmit FIFO.


      rxflr
                  This register contains the number of valid data entries in the receive FIFO memory. This register can be
                  read at any time. Ranges from 0 to 256.


                          Module Instance                     Base Address                           Register Address
            spim0                                      0xFFF00000                       0xFFF00024

            spim1                                      0xFFF01000                       0xFFF01024


                  Offset: 0x24
                  Access: RO
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                 Bit Fields

            31            30   29      28   27    26     25     24       23     22      21    20       19    18         17          16

                                                                Reserved

            15            14   13      12   11    10     9      8         7     6        5    4        3     2          1           0

                                 Reserved                                                     rxtfl
                                                                                              RO 0x0



            rxflr Fields

            Bit                     Name                                  Description                             Access         Reset
            8:0      rxtfl                       Contains the number of valid data entries in the                  RO              0x0
                                                 receive FIFO.


      sr
                  This register is used to indicate the current transfer status, FIFO status, and any transmission/reception
                  errors that may have occurred. The status register may be read at any time. None of the bits in this register
                  request an interrupt.




Altera Corporation                                                                                                           SPI Controller

                                                                                                                     Send Feedback
<!-- p.20-47 (pdf 2953) -->
cv_5v4
2020.02.28                                                                                                                 sr   20-47

                         Module Instance                         Base Address                           Register Address
             spim0                                        0xFFF00000                       0xFFF00028

             spim1                                        0xFFF01000                       0xFFF01028


                   Offset: 0x28
                   Access: RO
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                    Bit Fields

             31        30       29      28   27    26       25     24       23     22      21    20      19     18         17     16

                                                                    Reserved

             15        14       13      12   11    10       9       8        7     6        5    4        3     2          1      0

                                              Reserved                                          rff     rfne   tfe      tfnf     busy
                                                                                                 RO       RO    RO       RO     RO 0x0
                                                                                                0x0      0x0   0x1      0x1



             sr Fields

             Bit                     Name                                    Description                             Access     Reset
             4       rff                          Reports receive FIFO condition.                                     RO         0x0

                                                        Value                     Description
                                                   0x0            Receive FIFO is not full
                                                   0x1            Receive FIFO is full

             3       rfne                         Reports receive FIFO condition.                                     RO         0x0

                                                        Value                     Description
                                                   0x0           Receive FIFO is empty
                                                   0x1           Receive FIFO is not empty

             2       tfe                          Reports transmit FIFO condition.                                    RO         0x1

                                                        Value                    Description
                                                   0x1           Transmit FIFO is empty
                                                   0x0           Transmit FIFO is not empty




 SPI Controller                                                                                                        Altera Corporation

         Send Feedback
<!-- p.20-48 (pdf 2954) -->
                                                                                                                                          cv_5v4
    20-48         imr                                                                                                                  2020.02.28

            Bit                     Name                                      Description                             Access         Reset
            1        tfnf                        Reports transmit FIFO condition.                                      RO              0x1

                                                       Value                       Description
                                                  0x0             Transmit FIFO is full
                                                  0x1             Transmit FIFO is not full

            0        busy                        Reports the staus of a serial transfer                                RO              0x0

                                                  Value                           Description
                                                  0x0          SPI Master is inactive (idle or disabled)
                                                  0x1          SPI Master is actively transferring data



      imr
                  This register masks or enables all interrupts generated by the SPI Master.


                        Module Instance                           Base Address                           Register Address
            spim0                                       0xFFF00000                          0xFFF0002C

            spim1                                       0xFFF01000                          0xFFF0102C


                  Offset: 0x2C
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                     Bit Fields

            31          30     29      28   27    26       25       24       23     22      21    20       19    18         17          16

                                                                    Reserved

            15          14     13      12   11    10       9         8        7     6        5    4        3     2          1           0

                                             Reserved                                            rxfim rxoim rxuim txoim              txeim
                                                                                                  RW       RW    RW       RW         RW 0x1
                                                                                                 0x1      0x1   0x1      0x1




Altera Corporation                                                                                                               SPI Controller

                                                                                                                         Send Feedback
<!-- p.20-49 (pdf 2955) -->
cv_5v4
2020.02.28                                                                                                           isr   20-49

             imr Fields

             Bit                Name                                    Description                          Access        Reset
             4        rxfim                       Full Mask                                                     RW          0x1

                                                   Value                      Description
                                                   0x0     spi_rxf_intr interrupt is masked (disabled)
                                                   0x1     spi_rxf_intr interrupt is enabled

             3        rxoim                       Overflow Mask.                                                RW          0x1

                                                   Value                      Description
                                                   0x0     spi_rxo_intr interrupt is masked (disabled)
                                                   0x1     spi_rxo_intr interrupt is enabled

             2        rxuim                       Underflow Mask                                                RW          0x1

                                                   Value                      Description
                                                   0x0     spi_rxu_intr interrupt is masked (disabled)
                                                   0x1     spi_rxu_intr interrupt is enabled

             1        txoim                       Overflow Mask                                                 RW          0x1

                                                   Value                      Description
                                                   0x0     spi_txo_intr interrupt is masked (disabled)
                                                   0x1     spi_txo_intr interrupt is enabled

             0        txeim                       Empty mask.                                                   RW          0x1

                                                   Value                      Description
                                                   0x0     spi_txe_intr interrupt is masked (disabled)
                                                   0x1     spi_txe_intr interrupt is enabled



      isr
                   This register reports the status of the SPI Master interrupts after they have been masked.


                        Module Instance                        Base Address                        Register Address
             spim0                                       0xFFF00000                   0xFFF00030

             spim1                                       0xFFF01000                   0xFFF01030




 SPI Controller                                                                                                 Altera Corporation

            Send Feedback
<!-- p.20-50 (pdf 2956) -->
                                                                                                                                            cv_5v4
    20-50         isr                                                                                                                    2020.02.28

                  Offset: 0x30
                  Access: RO
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                       Bit Fields

            31           30     29      28    27        26      25     24      23     22      21    20       19    18         17          16

                                                                       Reserved

            15           14     13      12    11        10      9      8        7      6       5     4        3     2         1           0

                                             Reserved                                      mstis rxfis rxois rxuis txois                txeis
                                                                                               RO    RO       RO    RO      RO         RO 0x0
                                                                                              0x0   0x0      0x0   0x0     0x0



            isr Fields

            Bit                      Name                                       Description                             Access         Reset
            5           mstis                       Multi-master contention status.                                      RO              0x0

                                                        Value                       Description
                                                        0x0     0 = ssi_mst_intr interrupt not active after
                                                                masking
                                                        0x1     1 = ssi_mst_intr interrupt is active after
                                                                masking

            4           rxfis                       Full Status.                                                         RO              0x0

                                                        Value                       Description
                                                        0x0     spi_rxf_intr interrupt is not active after
                                                                masking
                                                        0x1     spi_rxf_intr interrupt is full after masking

            3           rxois                       Overflow Status.                                                     RO              0x0

                                                        Value                       Description
                                                        0x0     spi_rxo_intr interrupt is not active after
                                                                masking
                                                        0x1     spi_rxo_intr interrupt is active after masking




Altera Corporation                                                                                                                 SPI Controller

                                                                                                                           Send Feedback
<!-- p.20-51 (pdf 2957) -->
cv_5v4
2020.02.28                                                                                                         risr    20-51

             Bit                  Name                                   Description                           Access     Reset
             2        rxuis                       Underflow Status.                                              RO        0x0

                                                   Value                     Description
                                                   0x0     spi_rxu_intr interrupt is not active after
                                                           masking
                                                   0x1     spi_rxu_intr interrupt is active after masking

             1        txois                       Overflow Status.                                               RO        0x0

                                                   Value                     Description
                                                   0x0     spi_txo_intr interrupt is not active after
                                                           masking
                                                   0x1     spi_txo_intr interrupt is active after masking

             0        txeis                       Empty status.                                                  RO        0x0

                                                   Value                     Description
                                                   0x0     spi_txe_intr interrupt is not active after
                                                           masking
                                                   0x1     spi_txe_intr interrupt is active after masking



      risr
                   This register reports the status of the SPI Master interrupts prior to masking.


                        Module Instance                        Base Address                          Register Address
             spim0                                       0xFFF00000                    0xFFF00034

             spim1                                       0xFFF01000                    0xFFF01034


                   Offset: 0x34
                   Access: RO
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.




 SPI Controller                                                                                                   Altera Corporation

         Send Feedback
<!-- p.20-52 (pdf 2958) -->
                                                                                                                                    cv_5v4
    20-52         risr                                                                                                           2020.02.28

                                                                Bit Fields

            31           30   29      28   27    26      25     24      23     22      21    20      19    18         17          16

                                                                Reserved

            15           14   13      12   11    10      9      8        7      6      5     4        3     2         1           0

                                            Reserved                                        rxfir rxoir rxuir txoir             txeir
                                                                                             RO       RO    RO      RO         RO 0x0
                                                                                            0x0      0x0   0x0     0x0



            risr Fields

            Bit                    Name                                  Description                            Access         Reset
            4        rxfir                      The interrupt is active or inactive prior to masking.            RO              0x0

                                                 Value                       Description
                                                 0x0     spi_rxf_intr interrupt is not active prior to
                                                         masking
                                                 0x1     spi_rxf_intr interrupt is active prior to
                                                         masking

            3        rxoir                      The interrupt is active or inactive prior to masking.            RO              0x0

                                                 Value                       Description
                                                 0x0     spi_rxo_intr interrupt is not active prior to
                                                         masking
                                                 0x1     spi_rxo_intr interrupt is active prior masking

            2        rxuir                      The interrupt is active or inactive prior to masking.            RO              0x0

                                                 Value                       Description
                                                 0x0     spi_rxu_intr interrupt is not active prior to
                                                         masking
                                                 0x1     spi_rxu_intr interrupt is active prior to
                                                         masking

            1        txoir                      The interrupt is active or inactive prior to masking.            RO              0x0

                                                 Value                       Description
                                                 0x0     spi_txo_intr interrupt is not active prior to
                                                         masking
                                                 0x1     spi_txo_intr interrupt is active prior masking




Altera Corporation                                                                                                         SPI Controller

                                                                                                                   Send Feedback
<!-- p.20-53 (pdf 2959) -->
cv_5v4
2020.02.28                                                                                                           txoicr    20-53

             Bit                     Name                                   Description                             Access     Reset
             0       txeir                        The interrupt is active or inactive prior to masking.              RO         0x0

                                                  Value                         Description
                                                  0x0     spi_txe_intr interrupt is not active prior to
                                                          masking
                                                  0x1     spi_txe_intr interrupt is active prior masking



      txoicr
                   Transmit FIFO Overflow Interrupt Clear Register


                        Module Instance                         Base Address                           Register Address
             spim0                                      0xFFF00000                        0xFFF00038

             spim1                                      0xFFF01000                        0xFFF01038


                   Offset: 0x38
                   Access: RO
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                   Bit Fields

             31        30       29      28   27   26      25       24      23     22      21    20      19     18         17     16

                                                                   Reserved

             15        14       13      12   11   10      9        8        7      6       5    4        3     2          1      0

                                                              Reserved                                                         txoicr
                                                                                                                               RO 0x0



             txoicr Fields

             Bit                     Name                                   Description                             Access     Reset
             0       txoicr                       This register reflects the status of the interrupt. A read         RO         0x0
                                                  from this register clears the spi_txo_intr interrupt;
                                                  writing has no effect.


      rxoicr
                   Receive FIFO Overflow Interrupt Clear Register




 SPI Controller                                                                                                       Altera Corporation

         Send Feedback
<!-- p.20-54 (pdf 2960) -->
                                                                                                                                       cv_5v4
    20-54         rxuicr                                                                                                            2020.02.28

                       Module Instance                         Base Address                           Register Address
            spim0                                     0xFFF00000                         0xFFF0003C

            spim1                                     0xFFF01000                         0xFFF0103C


                  Offset: 0x3C
                  Access: RO
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                  Bit Fields

            31         30      29      28   27   26     25        24      23     22      21    20      19     18         17          16

                                                                  Reserved

            15         14      13      12   11   10      9        8        7     6        5    4        3     2          1           0

                                                             Reserved                                                             rxoicr
                                                                                                                                  RO 0x0



            rxoicr Fields

            Bit                     Name                                   Description                             Access         Reset
            0        rxoicr                      This register reflects the status of the interrupt. A read         RO              0x0
                                                 from this register clears the spi_rxo_intr interrupt;
                                                 writing has no effect.


      rxuicr
                  Receive FIFO Underflow Interrupt Clear Register


                       Module Instance                         Base Address                           Register Address
            spim0                                     0xFFF00000                         0xFFF00040

            spim1                                     0xFFF01000                         0xFFF01040


                  Offset: 0x40
                  Access: RO
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.




Altera Corporation                                                                                                            SPI Controller

                                                                                                                      Send Feedback
<!-- p.20-55 (pdf 2961) -->
cv_5v4
2020.02.28                                                                                                                icr   20-55

                                                                   Bit Fields

             31        30       29      28   27   26     25        24      23     22      21    20      19     18         17      16

                                                                   Reserved

             15        14       13      12   11   10      9        8        7     6        5    4        3     2          1       0

                                                              Reserved                                                          rxuicr
                                                                                                                                RO 0x0



             rxuicr Fields

             Bit                     Name                                   Description                             Access      Reset
             0       rxuicr                       This register reflects the status of the interrupt. A read         RO          0x0
                                                  from this register clears the spi_rxu_intr interrupt;
                                                  writing has no effect.


      icr
                   Clear Interrupt


                        Module Instance                         Base Address                           Register Address
             spim0                                     0xFFF00000                         0xFFF00048

             spim1                                     0xFFF01000                         0xFFF01048


                   Offset: 0x48
                   Access: RO
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                   Bit Fields

             31        30       29      28   27   26     25        24      23     22      21    20      19     18         17      16

                                                                   Reserved

             15        14       13      12   11   10      9        8        7     6        5    4        3     2          1       0

                                                              Reserved                                                           icr
                                                                                                                                RO 0x0




 SPI Controller                                                                                                       Altera Corporation

         Send Feedback
<!-- p.20-56 (pdf 2962) -->
                                                                                                                                        cv_5v4
    20-56         dmacr                                                                                                              2020.02.28

            icr Fields

            Bit                     Name                                    Description                             Access         Reset
            0        icr                         This register is set if any of the interrupts are active. A         RO              0x0
                                                 read clears the spi_txo_intr, spi_rxu_intr, spi_rxo_
                                                 intr, and the spi_mst_intr interrupts. Writing to this
                                                 register has no effect.


      dmacr
                  This register is used to enable the DMA Controller interface operation.


                       Module Instance                         Base Address                            Register Address
            spim0                                      0xFFF00000                         0xFFF0004C

            spim1                                      0xFFF01000                         0xFFF0104C


                  Offset: 0x4C
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                   Bit Fields

            31        30       29      28   27   26       25       24      23     22      21    20      19     18         17          16

                                                                   Reserved

            15        14       13      12   11   10       9        8        7     6        5    4        3     2          1           0

                                                        Reserved                                                      tdmae         rdmae
                                                                                                                        RW         RW 0x0
                                                                                                                       0x0



            dmacr Fields

            Bit                     Name                                    Description                             Access         Reset
            1        tdmae                       This bit enables/disables the transmit FIFO DMA                     RW              0x0
                                                 channel.

                                                      Value                      Description
                                                 0x0           Transmit DMA disabled
                                                 0x1           Transmit DMA enabled




Altera Corporation                                                                                                             SPI Controller

                                                                                                                       Send Feedback
<!-- p.20-57 (pdf 2963) -->
cv_5v4
2020.02.28                                                                                                             dmatdlr     20-57

             Bit                     Name                                     Description                              Access      Reset
             0       rdmae                            This bit enables/disables the receive FIFO DMA                     RW         0x0
                                                      channel.

                                                           Value                   Description
                                                      0x0          Receive DMA disabled
                                                      0x1          Receive DMA enabled



      dmatdlr
                   Controls the FIFO Level for a DMA transmit request


                        Module Instance                            Base Address                          Register Address
             spim0                                          0xFFF00000                      0xFFF00050

             spim1                                          0xFFF01000                      0xFFF01050


                   Offset: 0x50
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                     Bit Fields

             31        30       29      28       27   26      25     24      23     22      21    20      19      18          17     16

                                                                     Reserved

             15        14       13      12       11   10       9     8        7     6        5    4        3      2           1      0

                                      Reserved                                                         dmatdl
                                                                                                       RW 0x0



             dmatdlr Fields

             Bit                     Name                                     Description                              Access      Reset
             7:0     dmatdl                           This bit field controls the level at which a DMA                   RW         0x0
                                                      request is made by the transmit logic. It is equal to the
                                                      watermark level; that is, the dma_tx_req signal is
                                                      generated when the number of valid data entries in
                                                      the transmit FIFO is equal to or below this field value,
                                                      and TDMAE = 1.




 SPI Controller                                                                                                           Altera Corporation

         Send Feedback
<!-- p.20-58 (pdf 2964) -->
                                                                                                                                        cv_5v4
    20-58         dmardlr                                                                                                            2020.02.28

      dmardlr
                  Controls the FIFO Level for a DMA receeive request


                       Module Instance                           Base Address                          Register Address
            spim0                                         0xFFF00000                      0xFFF00054

            spim1                                         0xFFF01000                      0xFFF01054


                  Offset: 0x54
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                   Bit Fields

            31        30       29      28       27   26     25     24      23     22      21    20      19     18         17          16

                                                                   Reserved

            15        14       13      12       11   10     9      8        7     6        5    4        3     2          1           0

                                     Reserved                                                        dmardl
                                                                                                     RW 0x0



            dmardlr Fields

            Bit                     Name                                    Description                             Access         Reset
            7:0      dmardl                          This bit field controls the level at which a DMA                RW              0x0
                                                     request is made by the receive logic. The watermark
                                                     level = DMARDL+1; that is, dma_rx_req is generated
                                                     when the number of valid data entries in the receive
                                                     FIFO is equal to or above this field value + 1, and
                                                     RDMAE=1.


      idr
                  This register contains the peripherals identification code, which is 0x05510000.


                       Module Instance                           Base Address                          Register Address
            spim0                                         0xFFF00000                      0xFFF00058

            spim1                                         0xFFF01000                      0xFFF01058


                  Offset: 0x58
                  Access: RO



Altera Corporation                                                                                                             SPI Controller

                                                                                                                       Send Feedback
<!-- p.20-59 (pdf 2965) -->
cv_5v4
2020.02.28                                                                                                  spi_version_id       20-59

                                                                 Bit Fields

             31        30       29      28   27   26     25     24         23    22      21    20      19       18         17      16

                                                                     idr
                                                               RO 0x5510000

             15        14       13      12   11   10      9      8         7     6        5    4        3       2          1       0

                                                                     idr
                                                               RO 0x5510000



             idr Fields

             Bit                     Name                                  Description                               Access      Reset
         31:0        idr                          This register contains the peripherals identification               RO        0x55100
                                                  code                                                                             00



      spi_version_id
                   Version ID Register value


                        Module Instance                       Base Address                            Register Address
             spim0                                     0xFFF00000                        0xFFF0005C

             spim1                                     0xFFF01000                        0xFFF0105C


                   Offset: 0x5C
                   Access: RW

                                                                 Bit Fields

             31        30       29      28   27   26     25     24         23    22      21    20      19       18         17      16

                                                              spi_version_id
                                                              RW 0x3332302A

             15        14       13      12   11   10      9      8         7     6        5    4        3       2          1       0

                                                              spi_version_id
                                                              RW 0x3332302A



             spi_version_id Fields

             Bit                     Name                                  Description                               Access      Reset
         31:0        spi_version_id               Contains the hex representation of the Synopsys                     RW        0x33323
                                                  component version. Consists of ASCII value for each                             02A
                                                  number in the version.


 SPI Controller                                                                                                        Altera Corporation

         Send Feedback
<!-- p.20-60 (pdf 2966) -->
                                                                                                                                        cv_5v4
    20-60         dr                                                                                                                 2020.02.28

      dr
                  This register is a 16-bit read/write buffer for the transmit/receive FIFOs. When the register is read, data in
                  the receive FIFO buffer is accessed. When it is written to, data are moved into the transmit FIFO buffer; a
                  write can occur only when SPI_EN = 1. FIFOs are reset when SPI_EN = 0. The data register occupies
                  thirty-six 32-bit locations in the address map (0x60 to 0xec). These are all aliases for the same data register.
                  This is done to support burst accesses. .


                        Module Instance                                 Base Address                         Register Address
            spim0                                        0xFFF00000                                     0xFFF00060 to
                                                                                                        0xFFF000EC

            spim1                                        0xFFF01000                                     0xFFF01060 to
                                                                                                        0xFFF010EC


                  Offset: 0x60 to 0xEC
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                  Bit Fields

            31          30     29      28   27     26      25    24         23    22      21   20       19     18         17          16

                                                                 Reserved

            15          14     13      12   11     10      9      8         7     6       5    4         3     2          1           0

                                                                       dr
                                                                  RW 0x0



            dr Fields

            Bit                     Name                                    Description                             Access         Reset
           15:0        dr                         When writing to this register, you must right-justify              RW              0x0
                                                  the data. Read data are automatically right-justified.
                                                  Read = Receive FIFO buffer Write = Transmit FIFO
                                                  buffer


      rx_sample_dly
                  This register controls the number of spi_m_clk cycles that are delayed (from the default sample time)
                  before the actual sample of the rxd input occurs. It is impossible to write to this register when the SPI
                  Master is enabled. The SPI Master is enabled and disabled by writing to the SPIENR register.


                  Module Instance                       Base Address                                Register Address
            spim0                           0xFFF00000                           0xFFF000F0



Altera Corporation                                                                                                             SPI Controller

                                                                                                                       Send Feedback
<!-- p.20-61 (pdf 2967) -->
cv_5v4
2020.02.28                                                                                        SPI Slave Module Address Map             20-61

                   Module Instance                          Base Address                                   Register Address
               spim1                             0xFFF01000                         0xFFF010F0


                   Offset: 0xF0
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                      Bit Fields

             31         30      29      28       27    26      25    24       23     22      21       20       19         18         17     16

                                                                     Reserved

             15         14      13      12       11    10      9      8        7     6       5         4        3         2          1       0

                                            Reserved                                                                rsd
                                                                                                               RW 0x0



               rx_sample_dly Fields

             Bit                     Name                                      Description                                     Access     Reset
             6:0       rsd                             This register is used to delay the sample of the rxd                     RW        0x0(61)
                                                       input port. Each value represents a single spi_m_clk
                                                       delay on the sample of rxd. Note; If this register is
                                                       programmed with a value that exceeds 64, a 0 delay
                                                       will be applied to the receive sample. The maximum
                                                       delay is 64 spi_m_clk cycles.


      SPI Slave Module Address Map
                   Registers in the SPI Slave module


                                  Module Instance                                                     Base Address
               spis0                                                        0xFFE02000

               spis1                                                        0xFFE03000




        (61)
               Intel recommends to use a non-zero value while supporting the SPI device at frequency greater than 25 MHz.
               For example,use value 3 to support the N25Q128 SPI device at 50MHz.

 SPI Controller                                                                                                                  Altera Corporation

          Send Feedback
<!-- p.20-62 (pdf 2968) -->
                                                                                                                              cv_5v4
    20-62      ctrlr0                                                                                                      2020.02.28

            SPI Slave Module

                     Register              Offset     Width Acces       Reset Value                   Description
                                                              s
            ctrlr0 on page 20-62            0x0         32      RW          0x7         Control Register 0
            spienr on page 20-67            0x8         32      RW          0x0         Enable Register
            mwcr on page 20-68              0xC         32      RW          0x0         Microwire Control Register
            txftlr on page 20-69            0x18        32      RW          0x0         Transmit FIFO Threshold Level
                                                                                        Register
            rxftlr on page 20-70            0x1C        32      RW          0x0         Receive FIFO Threshold Level
                                                                                        Register
            txflr on page 20-71             0x20        32      RO          0x0         Transmit FIFO Level Register
            rxflr on page 20-72             0x24        32      RO          0x0         Receive FIFO Level Register
            sr on page 20-72                0x28        32      RO          0x6         Status Register
            imr on page 20-74               0x2C        32      RW          0x1F        Interrupt Mask Register
            isr on page 20-75               0x30        32      RO          0x0         Interrupt Status Register
            risr on page 20-77              0x34        32      RO          0x0         Raw Interrupt Status Register
            txoicr on page 20-78            0x38        32      RO          0x0         Transmit FIFO Overflow Interrupt
                                                                                        Clear Register
            rxoicr on page 20-79            0x3C        32      RO          0x0         Receive FIFO Overflow Interrupt
                                                                                        Clear Register
            rxuicr on page 20-80            0x40        32      RO          0x0         Receive FIFO Underflow Interrupt
                                                                                        Clear Register
            icr on page 20-81               0x48        32      RO          0x0         Interrupt Clear Register
            dmacr on page 20-81             0x4C        32      RW          0x0         DMA Control Register
            dmatdlr on page 20-             0x50        32      RW          0x0         DMA Transmit Data Level
            82                                                                          Regoster
            dmardlr on page 20-             0x54        32      RW          0x0         DMA Receive Data Level Register
            83

            idr on page 20-84               0x58        32      RO      0x5510005       Identification Register
            spi_version_id on               0x5C        32      RW      0x3332302A      Component Version Register
            page 20-85

            dr on page 20-85                0x60        32      RW          0x0         Data Register


      ctrlr0
               This register controls the serial data transfer. It is impossible to write to this register when the SPI Slave is
               enabled. The SPI Slave is enabled and disabled by writing to the SPIENR register.




Altera Corporation                                                                                                   SPI Controller

                                                                                                                  Send Feedback
<!-- p.20-63 (pdf 2969) -->
cv_5v4
2020.02.28                                                                                                            ctrlr0    20-63

                       Module Instance                                     Base Address                        Register Address
             spis0                                     0xFFE02000                                         0xFFE02000

             spis1                                     0xFFE03000                                         0xFFE03000


                  Offset: 0x0
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                     Bit Fields

             31       30        29   28   27     26      25          24      23     22    21         20   19    18       17       16

                                                                     Reserved

             15       14        13   12   11     10      9           8        7     6     5          4    3     2        1        0

                       cfs                srl   slv_          tmod         scpol   scph        frf                    dfs
                                                 oe
                     RW 0x0                RW             RW 0x0             RW     RW     RW 0x0                    RW 0x7
                                          0x0    RW                         0x0    0x0
                                                0x0




 SPI Controller                                                                                                        Altera Corporation

         Send Feedback
<!-- p.20-64 (pdf 2970) -->
                                                                                                              cv_5v4
    20-64         ctrlr0                                                                                   2020.02.28

            ctrlr0 Fields

            Bit             Name                         Description                        Access       Reset
        15:12        cfs           Selects the length of the control word for the            RW            0x0
                                   Microwire frame format. The length (in bits) is the
                                   value of this field plus 1.

                                       Value                    Description
                                   0x0           1-bit control word
                                   0x1           2-bit control word
                                   0x2           3-bit control word
                                   0x3           4-bit control word
                                   0x4           5-bit control word
                                   0x5           6-bit control word
                                   0x6           7-bit control word
                                   0x7           8-bit control word
                                   0x8           9-bit control word
                                   0x9           10-bit control word
                                   0xA           11-bit control word
                                   0xB           12-bit control word
                                   0xC           13-bit control word
                                   0xD           14-bit control word
                                   0xE           15-bit control word
                                   0xF           16-bit control word

            11       srl           Used for testing purposes only. When internally           RW            0x0
                                   active, connects the transmit shift register output to
                                   the receive shift register input.

                                     Value                     Description
                                   0x0         Normal Mode Operation
                                   0x1         Test Mode Operation




Altera Corporation                                                                                   SPI Controller

                                                                                               Send Feedback
<!-- p.20-65 (pdf 2971) -->
cv_5v4
2020.02.28                                                                                      ctrlr0    20-65

             Bit            Name                           Description                         Access    Reset
             10    slv_oe          This bit enables or disables the setting of the spis0_       RW        0x0
                                   ssi_oe_n output from the SPI Slave. When SLV_OE =
                                   1, the spis0_ssi_oe_n output can never be active.
                                   When the spis0_ssi_oe_n output controls the tri-state
                                   buffer on the txd output from the slave, a high
                                   impedance state is always present on the slave spis0_
                                   txd output when SLV_OE = 1. This is useful when the
                                   master transmits in broadcast mode (master
                                   transmits data to all slave devices). Only one slave
                                   may respond with data on the master spis0_rxd line.
                                   This bit is enabled after reset and must be disabled by
                                   software (when broadcast mode is used), if you do not
                                   want this device to respond with data.

                                       Value                      Description
                                   0x0            Slave txd is enabled
                                   0x1            Slave txd is disabled

             9:8   tmod            Selects the mode of transfer for serial communica‐           RW        0x0
                                   tion. This field does not affect the transfer duplicity.
                                   Only indicates whether the receive or transmit data
                                   are valid. In transmit-only mode, data received from
                                   the external device is not valid and is not stored in the
                                   receive FIFO memory; it is overwritten on the next
                                   transfer. In receive-only mode, transmitted data are
                                   not valid. After the first write to the transmit FIFO,
                                   the same word is retransmitted for the duration of the
                                   transfer. In transmit-and-receive mode, both transmit
                                   and receive data are valid. The transfer continues until
                                   the transmit FIFO is empty. Data received from the
                                   external device are stored into the receive FIFO
                                   memory

                                      Value                      Description
                                   0x0           Transmit & and Receive
                                   0x1           Transmit Only
                                   0x2           Receive Only

             7     scpol           Valid when the frame format (FRF) is set to Motorola         RW        0x0
                                   SPI. Used to select the polarity of the inactive serial
                                   clock, which is held inactive when the spi master is
                                   not actively transferring data on the serial bus.

                                    Value                       Description
                                   0x0        Inactive state of serial clock is low
                                   0x1        Inactive state of serial clock is high


 SPI Controller                                                                                  Altera Corporation

         Send Feedback
<!-- p.20-66 (pdf 2972) -->
                                                                                                                cv_5v4
    20-66         ctrlr0                                                                                     2020.02.28

            Bit             Name                          Description                         Access       Reset
            6        scph          Valid when the frame format (FRF) is set to Motorola        RW            0x0
                                   SPI. The serial clock phase selects the relationship of
                                   the serial clock with the slave select signal. When
                                   SCPH = 0, data are captured on the first edge of the
                                   serial clock. When SCPH = 1, the serial clock starts
                                   toggling one cycle after the slave select line is
                                   activated, and data are captured on the second edge of
                                   the serial clock.

                                   Value                      Description
                                   0x0     Serial clock toggles in middle of first data bit
                                   0x1     Serial clock toggles at start of first data bit

            5:4      frf           Selects which serial protocol transfers the data.           RW            0x0

                                     Value                      Description
                                   0x0         Motorola SPI
                                   0x1         Texas instruments SSP
                                   0x2         National Semi Microwire




Altera Corporation                                                                                     SPI Controller

                                                                                                 Send Feedback
<!-- p.20-67 (pdf 2973) -->
cv_5v4
2020.02.28                                                                                                    spienr     20-67

             Bit                 Name                                   Description                          Access     Reset
             3:0      dfs                         Selects the data frame length. When the data frame           RW        0x7
                                                  size is programmed to be less than 16 bits, the receive
                                                  data are automatically right-justified by the receive
                                                  logic, with the upper bits of the receiver FIFO zero-
                                                  padded. You must right-justify transmit data before
                                                  writing into the transmit FIFO. The transmit logic
                                                  ignores the upper unused bits when transmitting the
                                                  data.

                                                     Value                    Description
                                                   0x3        4-bit serial data transfer
                                                   0x4        5-bit serial data transfer
                                                   0x5        6-bit serial data transfer
                                                   0x6        7-bit serial data transfer
                                                   0x7        8-bit serial data transfer
                                                   0x8        9-bit serial data transfer
                                                   0x9        10-bit serial data transfer
                                                   0xA        11-but serial data
                                                   0xB        12-bit serial data
                                                   0xC        13-bit serial data
                                                   0xD        14-bit serial data
                                                   0xE        15-bit serial data
                                                   0xF        16-bit serial data



      spienr
                   Enables and disables all SPI operations.


                        Module Instance                       Base Address                         Register Address
             spis0                                       0xFFE02000                   0xFFE02008

             spis1                                       0xFFE03000                   0xFFE03008


                   Offset: 0x8
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.




 SPI Controller                                                                                                 Altera Corporation

         Send Feedback
<!-- p.20-68 (pdf 2974) -->
                                                                                                                                          cv_5v4
    20-68         mwcr                                                                                                                 2020.02.28

                                                                     Bit Fields

            31        30        29      28   27   26       25       24       23     22      21    20      19     18         17          16

                                                                    Reserved

            15        14        13      12   11   10       9         8        7     6        5    4        3     2          1           0

                                                               Reserved                                                              spi_en
                                                                                                                                     RW 0x0



            spienr Fields

            Bit                      Name                                     Description                             Access         Reset
            0        spi_en                       When disabled, all serial transfers are halted                       RW              0x0
                                                  immediately. Transmit and receive FIFO buffers are
                                                  cleared when the device is disabled. It is impossible to
                                                  program some of the SPI Slave control registers when
                                                  enabled.

                                                   Value                          Description
                                                  0x0           Disables serial transfer operations
                                                  0x1           Enables serial transfer operations



      mwcr
                  This register controls the direction of the data word for the half-duplex Microwire serial protocol. It is
                  impossible to write to this register when the SPI Slave is enabled. The SPI Slave is enabled and disabled by
                  writing to the SPIENR register.


                         Module Instance                          Base Address                           Register Address
            spis0                                       0xFFE02000                          0xFFE0200C

            spis1                                       0xFFE03000                          0xFFE0300C


                  Offset: 0xC
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.




Altera Corporation                                                                                                               SPI Controller

                                                                                                                         Send Feedback
<!-- p.20-69 (pdf 2975) -->
cv_5v4
2020.02.28                                                                                                              txftlr    20-69

                                                                     Bit Fields

             31        30       29      28   27    26       25       24      23     22      21    20      19     18         17      16

                                                                     Reserved

             15        14       13      12   11    10       9        8        7     6        5    4        3     2          1       0

                                                          Reserved                                                        mdd     mwmod
                                                                                                                           RW    RW 0x0
                                                                                                                          0x0



             mwcr Fields

             Bit                     Name                                     Description                             Access     Reset
             1        mdd                         Defines the direction of the data word when the                      RW         0x0
                                                  Microwire serial protocol is used.

                                                        Value                      Description
                                                   0x0           SPI Slave receives data
                                                   0x1           SPI Slave transmits data

             0        mwmod                       Defines whether the Microwire transfer is sequential                 RW         0x0
                                                  or non-sequential. When sequential mode is used,
                                                  only one control word is needed to transmit or receive
                                                  a block of data words. When non-sequential mode is
                                                  used, there must be a control word for each data word
                                                  that is transmitted or received.

                                                        Value                      Description
                                                   0x0           non-sequential transfer
                                                   0x1           sequential transfer



      txftlr
                   This register controls the threshold value for the transmit FIFO memory. It is impossible to write to this
                   register when the SPI Slave is enabled. The SPI Slave is enabled and disabled by writing to the SPIENR
                   register.


                        Module Instance                          Base Address                            Register Address
             spis0                                       0xFFE02000                         0xFFE02018

             spis1                                       0xFFE03000                         0xFFE03018


                   Offset: 0x18
                   Access: RW



 SPI Controller                                                                                                          Altera Corporation

         Send Feedback
<!-- p.20-70 (pdf 2976) -->
                                                                                                                                         cv_5v4
    20-70         rxftlr                                                                                                              2020.02.28

                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                    Bit Fields

            31         30       29      28       27   26     25     24      23     22      21    20      19     18         17          16

                                                                    Reserved

            15         14       13      12       11   10     9      8        7     6        5    4        3     2          1           0

                                      Reserved                                                          tft
                                                                                                      RW 0x0



            txftlr Fields

            Bit                      Name                                    Description                             Access         Reset
            7:0      tft                              Controls the level of entries (or below) at which the           RW              0x0
                                                      transmit FIFO controller triggers an interrupt. When
                                                      the number of transmit FIFO entries is less than or
                                                      equal to this value, the transmit FIFO empty interrupt
                                                      is triggered.


      rxftlr
                  This register controls the threshold value for the receive FIFO memory. It is impossible to write to this
                  register when the SPI Slave is enabled. The SPI Slave is enabled and disabled by writing to the SPIENR
                  register.


                           Module Instance                        Base Address                          Register Address
            spis0                                          0xFFE02000                      0xFFE0201C

            spis1                                          0xFFE03000                      0xFFE0301C


                  Offset: 0x1C
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.




Altera Corporation                                                                                                              SPI Controller

                                                                                                                        Send Feedback
<!-- p.20-71 (pdf 2977) -->
cv_5v4
2020.02.28                                                                                                              txflr    20-71

                                                                     Bit Fields

             31        30       29      28       27   26     25     24       23     22      21    20       19    18         17     16

                                                                    Reserved

             15        14       13      12       11   10      9      8        7     6        5    4        3     2          1      0

                                      Reserved                                                           rft
                                                                                                       RW 0x0



             rxftlr Fields

             Bit                     Name                                     Description                             Access     Reset
             7:0     rft                              Controls the level of entries (or above) at which the            RW         0x0
                                                      receive FIFO controller triggers an interrupt. When
                                                      the number of receive FIFO entries is greater than or
                                                      equal to this value + 1, the receive FIFO full interrupt
                                                      is triggered.


      txflr
                   This register contains the number of valid data entries in the transmit FIFO memory. Ranges from 0 to
                   256.


                        Module Instance                           Base Address                           Register Address
             spis0                                         0xFFE02000                       0xFFE02020

             spis1                                         0xFFE03000                       0xFFE03020


                   Offset: 0x20
                   Access: RO
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                     Bit Fields

             31        30       29      28       27   26     25     24       23     22      21    20       19    18         17     16

                                                                    Reserved

             15        14       13      12       11   10      9      8        7     6        5    4        3     2          1      0

                                  Reserved                                                        txtfl
                                                                                                  RO 0x0




 SPI Controller                                                                                                         Altera Corporation

         Send Feedback
<!-- p.20-72 (pdf 2978) -->
                                                                                                                                    cv_5v4
    20-72         rxflr                                                                                                          2020.02.28

            txflr Fields

            Bit                     Name                                Description                             Access         Reset
            8:0      txtfl                       Contains the number of valid data entries in the                RO              0x0
                                                 transmit FIFO.


      rxflr
                  This register contains the number of valid data entriesin the receive FIFO memory. This register can be
                  read at any time. Ranges from 0 to 256.


                          Module Instance                    Base Address                          Register Address
            spis0                                     0xFFE02000                      0xFFE02024

            spis1                                     0xFFE03000                      0xFFE03024


                  Offset: 0x24
                  Access: RO
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                               Bit Fields

            31            30   29      28   27   26     25     24      23     22      21    20       19    18         17          16

                                                               Reserved

            15            14   13      12   11   10     9      8        7     6        5    4        3     2          1           0

                                 Reserved                                                   rxtfl
                                                                                            RO 0x0



            rxflr Fields

            Bit                     Name                                Description                             Access         Reset
            8:0      rxtfl                       Contains the number of valid data entries in the                RO              0x0
                                                 receive FIFO.


      sr
                  Reports FIFO transfer status, and any transmission/reception errors that may have occurred. The status
                  register may be read at any time. None of the bits in this register request an interrupt.




Altera Corporation                                                                                                         SPI Controller

                                                                                                                   Send Feedback
<!-- p.20-73 (pdf 2979) -->
cv_5v4
2020.02.28                                                                                                                      sr   20-73

                         Module Instance                              Base Address                           Register Address
             spis0                                            0xFFE02000                        0xFFE02028

             spis1                                            0xFFE03000                        0xFFE03028


                   Offset: 0x28
                   Access: RO
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                         Bit Fields

             31        30       29      28    27        26       25     24       23     22      21    20      19     18         17     16

                                                                        Reserved

             15        14       13      12    11        10       9       8        7     6        5     4       3     2          1      0

                                             Reserved                                           txe   rff    rfne   tfe      tfnf     busy
                                                                                                 RO    RO      RO    RO       RO     RO 0x0
                                                                                                0x0   0x0     0x0   0x1      0x1



             sr Fields

             Bit                     Name                                         Description                             Access     Reset
             5       txe                            Data from the previous transmission is resent on the                   RO         0x0
                                                    txd line. This bit is cleared when read.

                                                              Value                     Description
                                                        0x0             No Error
                                                        0x1             Transmission Error

             4       rff                            Reports the status of receive FIFO Full                                RO         0x0

                                                             Value                     Description
                                                        0x0           Receive FIFO is not full
                                                        0x1           Receive FIFO is full

             3       rfne                           Reports the status of receive FIFO empty.                              RO         0x0

                                                             Value                     Description
                                                        0x0           Receive FIFO is empty
                                                        0x1           Receive FIFO is not empty




 SPI Controller                                                                                                             Altera Corporation

         Send Feedback
<!-- p.20-74 (pdf 2980) -->
                                                                                                                                          cv_5v4
    20-74         imr                                                                                                                  2020.02.28

            Bit                     Name                                      Description                             Access         Reset
            2        tfe                         Reports the status of transmit FIFO empty. This bit                   RO              0x1
                                                 field does not request an interrupt.

                                                       Value                       Description
                                                  0x1            Transmit FIFO is empty
                                                  0x0            Transmit FIFO is not empty

            1        tfnf                        Reports the status of the transmit FIFO.                              RO              0x1

                                                       Value                       Description
                                                  0x0             Transmit FIFO is full
                                                  0x1             Transmit FIFO is not full

            0        busy                        Reports the status of a serial transfer                               RO              0x0

                                                   Value                          Description
                                                  0x0          SPI Slave is inactive (idle or disabled)
                                                  0x1          SPI Slave is actively transferring data



      imr
                  This register masks or enables all interrupts generated by the SPI Slave.


                        Module Instance                           Base Address                           Register Address
            spis0                                        0xFFE02000                         0xFFE0202C

            spis1                                        0xFFE03000                         0xFFE0302C


                  Offset: 0x2C
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                     Bit Fields

            31          30     29      28   27    26       25       24       23     22      21    20      19     18         17          16

                                                                    Reserved

            15          14     13      12   11    10       9         8        7     6        5    4        3     2          1           0

                                             Reserved                                            rxfim rxoim rxuim txoim              txeim
                                                                                                  RW       RW    RW       RW         RW 0x1
                                                                                                 0x1      0x1   0x1      0x1




Altera Corporation                                                                                                               SPI Controller

                                                                                                                         Send Feedback
<!-- p.20-75 (pdf 2981) -->
cv_5v4
2020.02.28                                                                                                           isr   20-75

             imr Fields

             Bit                Name                                    Description                            Access      Reset
             4        rxfim                       FIFO Full Mask.                                               RW          0x1

                                                   Value                      Description
                                                   0x0     spi_rxf_intr interrupt is masked (disabled)
                                                   0x1     spi_rxf_intr interrupt is enabled

             3        rxoim                       Overflow Mask.                                                RW          0x1

                                                   Value                      Description
                                                   0x0     spi_rxo_intr interrupt is masked (disabled)
                                                   0x1     spi_rxo_intr interrupt is enabled

             2        rxuim                       Underfow Mask                                                 RW          0x1

                                                   Value                      Description
                                                   0x0     spi_rxu_intr interrupt is masked (disabled)
                                                   0x1     spi_rxu_intr interrupt is enabled

             1        txoim                       Overflow mask.                                                RW          0x1

                                                   Value                      Description
                                                   0x0     spi_txo_intr interrupt is masked (disabled)
                                                   0x1     spi_txo_intr interrupt is enabled

             0        txeim                       Empty mask.                                                   RW          0x1

                                                   Value                      Description
                                                   0x0     spi_txe_intr interrupt is masked (disabled)
                                                   0x1     spi_txe_intr interrupt is enabled



      isr
                   This register reports the status of the SPI Slave interrupts after they have been masked.


                        Module Instance                        Base Address                        Register Address
             spis0                                       0xFFE02000                   0xFFE02030

             spis1                                       0xFFE03000                   0xFFE03030




 SPI Controller                                                                                                  Altera Corporation

            Send Feedback
<!-- p.20-76 (pdf 2982) -->
                                                                                                                                       cv_5v4
    20-76         isr                                                                                                               2020.02.28

                  Offset: 0x30
                  Access: RO
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                  Bit Fields

            31           30     29      28   27    26      25     24      23     22      21    20       19    18         17          16

                                                                  Reserved

            15           14     13      12   11    10      9      8        7      6      5     4         3     2         1           0

                                              Reserved                                        rxfis rxois rxuis txois              txeis
                                                                                               RO        RO    RO      RO         RO 0x0
                                                                                              0x0       0x0   0x0     0x0



            isr Fields

            Bit                      Name                                  Description                             Access         Reset
            4           rxfis                     Full Status                                                       RO              0x0

                                                   Value                       Description
                                                   0x0     spi_rxf_intr interrupt is not active after
                                                           masking
                                                   0x1     spi_rxf_intr interrupt is full after masking

            3           rxois                     Overflow Status.                                                  RO              0x0

                                                   Value                       Description
                                                   0x0     spi_rxo_intr interrupt is not active after
                                                           masking
                                                   0x1     spi_rxo_intr interrupt is active after masking

            2           rxuis                     Underflow Status.                                                 RO              0x0

                                                   Value                       Description
                                                   0x0     spi_rxu_intr interrupt is not active after
                                                           masking
                                                   0x1     spi_rxu_intr interrupt is active after masking




Altera Corporation                                                                                                            SPI Controller

                                                                                                                      Send Feedback
<!-- p.20-77 (pdf 2983) -->
cv_5v4
2020.02.28                                                                                                             risr    20-77

             Bit                     Name                                   Description                             Access     Reset
             1        txois                        Overflow Status.                                                  RO         0x0

                                                   Value                        Description
                                                   0x0     spi_txo_intr interrupt is not active after
                                                           masking
                                                   0x1     spi_txo_intr interrupt is active after masking

             0        txeis                        Empty Status.                                                     RO         0x0

                                                   Value                        Description
                                                   0x0     spi_txe_intr interrupt is not active after
                                                           masking
                                                   0x1     spi_txe_intr interrupt is active after masking



      risr
                   This register reports the status of the SPI Slave interrupts prior to masking.


                        Module Instance                         Base Address                           Register Address
             spis0                                       0xFFE02000                       0xFFE02034

             spis1                                       0xFFE03000                       0xFFE03034


                   Offset: 0x34
                   Access: RO
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                   Bit Fields

             31        30       29      28   27    26      25      24      23     22      21    20      19     18         17     16

                                                                   Reserved

             15        14       13      12   11    10      9       8        7      6       5    4        3     2          1      0

                                              Reserved                                         rxfir rxoir rxuir txoir         txeir
                                                                                                RO       RO    RO       RO     RO 0x0
                                                                                               0x0      0x0   0x0      0x0




 SPI Controller                                                                                                       Altera Corporation

         Send Feedback
<!-- p.20-78 (pdf 2984) -->
                                                                                                               cv_5v4
    20-78         txoicr                                                                                    2020.02.28

            risr Fields

            Bit              Name                         Description                        Access       Reset
            4        rxfir          The interrupt is active or inactive prior to masking.     RO            0x0

                                    Value                     Description
                                    0x0     spi_rxf_intr interrupt is not active prior to
                                            masking
                                    0x1     spi_rxf_intr interrupt is active prior to
                                            masking

            3        rxoir          The interrupt is active or inactive prior to masking.     RO            0x0

                                    Value                     Description
                                    0x0     spi_rxo_intr interrupt is not active prior to
                                            masking
                                    0x1     spi_rxo_intr interrupt is active prior masking

            2        rxuir          The interrupt is active or inactive prior to masking.     RO            0x0

                                    Value                     Description
                                    0x0     spi_rxu_intr interrupt is not active prior to
                                            masking
                                    0x1     spi_rxu_intr interrupt is active prior to
                                            masking

            1        txoir          The interrupt is active or inactive prior to masking.     RO            0x0

                                    Value                     Description
                                    0x0     spi_txo_intr interrupt is not active prior to
                                            masking
                                    0x1     spi_txo_intr interrupt is active prior masking

            0        txeir          The interrupt is active or inactive prior to masking.     RO            0x0

                                    Value                     Description
                                    0x0     spi_txe_intr interrupt is not active prior to
                                            masking
                                    0x1     spi_txe_intr interrupt is active prior masking



      txoicr




Altera Corporation                                                                                    SPI Controller

                                                                                                Send Feedback
<!-- p.20-79 (pdf 2985) -->
cv_5v4
2020.02.28                                                                                                           rxoicr    20-79

                        Module Instance                         Base Address                           Register Address
             spis0                                     0xFFE02000                         0xFFE02038

             spis1                                     0xFFE03000                         0xFFE03038


                   Offset: 0x38
                   Access: RO
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                   Bit Fields

             31        30       29      28   27   26     25        24      23     22      21    20      19     18         17     16

                                                                   Reserved

             15        14       13      12   11   10      9        8        7     6        5    4        3     2          1      0

                                                              Reserved                                                         txoicr
                                                                                                                               RO 0x0



             txoicr Fields

             Bit                     Name                                   Description                             Access     Reset
             0       txoicr                       This register reflects the status of the interrupt. A read         RO         0x0
                                                  from this register clears the ssi_txo_intr interrupt;
                                                  writing has no effect.


      rxoicr


                        Module Instance                         Base Address                           Register Address
             spis0                                     0xFFE02000                         0xFFE0203C

             spis1                                     0xFFE03000                         0xFFE0303C


                   Offset: 0x3C
                   Access: RO
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.




 SPI Controller                                                                                                       Altera Corporation

         Send Feedback
<!-- p.20-80 (pdf 2986) -->
                                                                                                                                       cv_5v4
    20-80         rxuicr                                                                                                            2020.02.28

                                                                  Bit Fields

            31         30      29      28   27   26     25        24      23     22      21    20      19     18         17          16

                                                                  Reserved

            15         14      13      12   11   10      9        8        7     6        5    4        3     2          1           0

                                                             Reserved                                                             rxoicr
                                                                                                                                  RO 0x0



            rxoicr Fields

            Bit                     Name                                   Description                             Access         Reset
            0        rxoicr                      This register reflects the status of the interrupt. A read         RO              0x0
                                                 from this register clears the ssi_rxo_intr interrupt;
                                                 writing has no effect.


      rxuicr


                       Module Instance                         Base Address                           Register Address
            spis0                                     0xFFE02000                         0xFFE02040

            spis1                                     0xFFE03000                         0xFFE03040


                  Offset: 0x40
                  Access: RO
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                  Bit Fields

            31         30      29      28   27   26     25        24      23     22      21    20      19     18         17          16

                                                                  Reserved

            15         14      13      12   11   10      9        8        7     6        5    4        3     2          1           0

                                                             Reserved                                                             rxuicr
                                                                                                                                  RO 0x0




Altera Corporation                                                                                                            SPI Controller

                                                                                                                      Send Feedback
<!-- p.20-81 (pdf 2987) -->
cv_5v4
2020.02.28                                                                                                                icr   20-81

             rxuicr Fields

             Bit                     Name                                   Description                             Access      Reset
             0       rxuicr                       This register reflects the status of the interrupt. A read         RO          0x0
                                                  from this register clears the ssi_rxu_intr interrupt;
                                                  writing has no effect.


      icr


                        Module Instance                         Base Address                           Register Address
             spis0                                     0xFFE02000                         0xFFE02048

             spis1                                     0xFFE03000                         0xFFE03048


                   Offset: 0x48
                   Access: RO
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                   Bit Fields

             31        30       29      28   27   26     25        24      23     22      21    20      19     18         17      16

                                                                   Reserved

             15        14       13      12   11   10      9        8        7     6        5    4        3     2          1       0

                                                              Reserved                                                           icr
                                                                                                                                RO 0x0



             icr Fields

             Bit                     Name                                   Description                             Access      Reset
             0       icr                          This register is set if any of the interrupts below are            RO          0x0
                                                  active. A read clears the ssi_txo_intr, ssi_rxu_intr, ssi_
                                                  rxo_intr, and the ssi_mst_intr interrupts. Writing to
                                                  this register has no effect.


      dmacr
                   The register is used to enable the DMA Controller interface operation.




 SPI Controller                                                                                                       Altera Corporation

         Send Feedback
<!-- p.20-82 (pdf 2988) -->
                                                                                                                                        cv_5v4
    20-82         dmatdlr                                                                                                            2020.02.28

                       Module Instance                         Base Address                            Register Address
            spis0                                      0xFFE02000                         0xFFE0204C

            spis1                                      0xFFE03000                         0xFFE0304C


                  Offset: 0x4C
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                   Bit Fields

            31        30       29      28   27   26       25       24      23     22      21    20      19     18         17          16

                                                                   Reserved

            15        14       13      12   11   10       9        8        7     6        5    4        3     2          1           0

                                                        Reserved                                                      tdmae         rdmae
                                                                                                                        RW         RW 0x0
                                                                                                                       0x0



            dmacr Fields

            Bit                     Name                                    Description                             Access         Reset
            1        tdmae                       This bit enables/disables the transmit FIFO DMA                     RW              0x0
                                                 channel.

                                                      Value                      Description
                                                 0x0           Transmit DMA disabled
                                                 0x1           Transmit DMA enabled

            0        rdmae                       This bit enables/disables the receive FIFO DMA                      RW              0x0
                                                 channel

                                                      Value                      Description
                                                 0x0           Receive DMA disabled
                                                 0x1           Receive DMA enabled



      dmatdlr
                  Controls DMA Transmit FIFO Threshold




Altera Corporation                                                                                                             SPI Controller

                                                                                                                       Send Feedback
<!-- p.20-83 (pdf 2989) -->
cv_5v4
2020.02.28                                                                                                             dmardlr     20-83

                        Module Instance                           Base Address                           Register Address
             spis0                                         0xFFE02000                       0xFFE02050

             spis1                                         0xFFE03000                       0xFFE03050


                   Offset: 0x50
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                     Bit Fields

             31        30       29      28       27   26     25      24      23     22      21    20      19      18          17     16

                                                                     Reserved

             15        14       13      12       11   10      9      8        7     6        5    4        3      2           1      0

                                      Reserved                                                         dmatdl
                                                                                                       RW 0x0



             dmatdlr Fields

             Bit                     Name                                     Description                              Access      Reset
             7:0     dmatdl                           This bit field controls the level at which a DMA                   RW         0x0
                                                      request is made by the transmit logic. It is equal to the
                                                      watermark level; that is, the dma_tx_req signal is
                                                      generated when the number of valid data entries in
                                                      the transmit FIFO is equal to or below this field value,
                                                      and TDMAE = 1.


      dmardlr
                   Controls DMA Receive FIFO Threshold


                        Module Instance                           Base Address                           Register Address
             spis0                                         0xFFE02000                       0xFFE02054

             spis1                                         0xFFE03000                       0xFFE03054


                   Offset: 0x54
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.


 SPI Controller                                                                                                           Altera Corporation

         Send Feedback
<!-- p.20-84 (pdf 2990) -->
                                                                                                                                            cv_5v4
    20-84         idr                                                                                                                    2020.02.28

                                                                     Bit Fields

            31           30      29      28       27   26     25     24         23    22      21    20      19     18         17          16

                                                                     Reserved

            15           14      13      12       11   10     9      8          7     6        5    4        3     2          1           0

                                       Reserved                                                          dmardl
                                                                                                         RW 0x0



            dmardlr Fields

            Bit                       Name                                      Description                             Access         Reset
            7:0         dmardl                         This bit field controls the level at which a DMA                  RW              0x0
                                                       request is made by the receive logic. The watermark
                                                       level = DMARDL+1; that is, dma_rx_req is generated
                                                       when the number of valid data entries in the receive
                                                       FIFO is equal to or above this field value + 1, and
                                                       RDMAE=1.


      idr
                  This register stores a peripheral identification code


                         Module Instance                           Base Address                            Register Address
            spis0                                           0xFFE02000                        0xFFE02058

            spis1                                           0xFFE03000                        0xFFE03058


                  Offset: 0x58
                  Access: RO

                                                                     Bit Fields

            31           30      29      28       27   26     25     24         23    22      21    20      19     18         17          16

                                                                          idr
                                                                   RO 0x5510005

            15           14      13      12       11   10     9      8          7     6        5    4        3     2          1           0

                                                                          idr
                                                                   RO 0x5510005




Altera Corporation                                                                                                                 SPI Controller

                                                                                                                           Send Feedback
<!-- p.20-85 (pdf 2991) -->
cv_5v4
2020.02.28                                                                                                  spi_version_id       20-85

             idr Fields

             Bit                     Name                                  Description                               Access      Reset
           31:0       idr                         This filed contains the peripherals identification code,            RO        0x55100
                                                  0x05510005.                                                                     05



      spi_version_id
                   This read-only register stores the specific SPI Slave component version.


                        Module Instance                        Base Address                           Register Address
             spis0                                      0xFFE02000                       0xFFE0205C

             spis1                                      0xFFE03000                       0xFFE0305C


                   Offset: 0x5C
                   Access: RW

                                                                  Bit Fields

             31        30       29      28   27    26     25     24       23     22      21    20      19       18         17      16

                                                               spi_version_id
                                                               RW 0x3332302A

             15        14       13      12   11    10     9       8        7     6        5    4        3       2          1       0

                                                               spi_version_id
                                                               RW 0x3332302A



             spi_version_id Fields

             Bit                     Name                                  Description                               Access      Reset
           31:0       spi_version_id              Contains the hex representation of the Synopsys                     RW        0x33323
                                                  component version. Consists of ASCII value for each                             02A
                                                  number in the version.


      dr
                   The data register is a 16-bit read/write buffer for the transmit/receive FIFOs. When the register is read,
                   data in the receive FIFO buffer is accessed. When it is written to, data are moved into the transmit FIFO
                   buffer; a write can occur only when SPI_EN = 1. FIFOs are reset when SPI_EN = 0. Note that the data
                   register occupies thirty-six 32-bit address locations of the memory map to facilitate burst transfers.
                   Writing to any of these address locations has the same effect as pushing the data from the bus into the
                   TxFIFO and reading from any of these location has the same effect as popping data from the RxFIFO onto
                   the bus.


 SPI Controller                                                                                                        Altera Corporation

           Send Feedback
<!-- p.20-86 (pdf 2992) -->
                                                                                                                                    cv_5v4
    20-86         dr                                                                                                             2020.02.28

                        Module Instance                               Base Address                        Register Address
            spis0                                     0xFFE02000                                  0xFFE02060 to
                                                                                                  0xFFE020EC

            spis1                                     0xFFE03000                                  0xFFE03060 to
                                                                                                  0xFFE030EC


                  Offset: 0x60 to 0xEC
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                Bit Fields

            31          30     29      28   27   26     25     24        23    22      21   20    19       18         17          16

                                                               Reserved

            15          14     13      12   11   10      9      8        7     6       5    4      3       2          1           0

                                                                    dr
                                                                RW 0x0



            dr Fields

            Bit                     Name                                 Description                            Access         Reset
         15:0          dr                        When writing to this register, you must right-justify           RW              0x0
                                                 the data. Read data are automatically right-justified.
                                                 Read = Receive FIFO buffer Write = Transmit FIFO
                                                 buffer




Altera Corporation                                                                                                         SPI Controller

                                                                                                                   Send Feedback
