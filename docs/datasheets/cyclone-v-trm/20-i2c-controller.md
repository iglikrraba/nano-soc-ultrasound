<!-- source: cv_5v4.pdf | pdf pages 2993-3069 | printed pages 21-1 to 21-77 | revision 5v4 (2020.02.28, Quartus Prime 20.1) -->
<!-- cite as: chapter file + printed page, never the PDF page -->

# 21. I2C Controller

<!-- no printed page (pdf 2993) -->
        2020.02.28
                                                                                                                               I2C Controller
                                                                                                                                                                         21
       cv_5v4                       Subscribe                 Send Feedback


                The I2C controller provides support for a communication link between integrated circuits on a board. It is
                a simple two-wire bus which consists of a serial data line (SDA) and a serial clock (SCL) for use in applica‐
                tions such as temperature sensors and voltage level translators to EEPROMs, A/D and D/A converters,
                CODECs, and many types of microprocessors. †
                The hard processor system (HPS) provides four I2C controllers to enable system software to communicate
                serially with I2C buses. Each I2C controller can operate in master or slave mode, and support standard
                mode of up to 100 Kbps or fast mode of up to 400 Kbps. These I2C controllers are instances of the
                Synopsys DesignWare APB I2C (DW_apb_i2c) controller.
                Each I2C controller must be programmed to operate in either master or slave mode only. Operating as a
                master and slave simultaneously is not supported. † (62)


    Features of the I2C Controller
                The I2C controller has the following features:
                • Maximum clock speed of up to 400 Kbps
                • One of the following I2C operations:
                     • A master in an I2C system and programmed only as a master †
                     • A slave in an I2C system and programmed only as a slave †
                •    7- or 10-bit addressing †
                •    Mixed read and write combined-format transactions in both 7-bit and 10-bit addressing mode †
                •    Bulk transmit mode †
                •    Transmit and receive buffers †
                •    Handles bit and byte waiting at all bus speeds †
                •    DMA handshaking interface †

      (62)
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
<!-- p.21-2 (pdf 2994) -->
                                                                                                                                cv_5v4
    21-2       I2C Controller Block Diagram and System Integration                                                           2020.02.28



      I2C Controller Block Diagram and System Integration
               The I2C controller consists of an internal slave interface, an I2C interface, and FIFO logic to buffer data
               between the two interfaces. †
               The host processor accesses data, control, and status information about the I2C controller through a 32-bit
               slave interface.
      Figure 21-1: I2C Controller Block Diagram


                                         I2C Controller
                                                                                                                 MPU
                                                RX and RX FIFO                      Interrupt Controller   IRQ
                         I2C Interface
                         (to I/O Pins)
                                                TX and RX Shift       Control

                                                                                                               DMA
                                                   RX Filter                          DMA Interface
                                                                                                             Controller
                         Clock
                        Manager

                                                                  Register Block


                         Reset
                        Manager
                                                                  Slave Interface


                                           L4 Peripheral Bus



               The I2C controller consists of the following modules and interfaces:
               • Slave interface for control and status register (CSR) accesses and DMA transfers, allowing a master to
                 access the CSRs and the DMA to read or write data directly.
               • Two FIFO buffers for transmit and receive data, which hold the Rx FIFO and Tx FIFO buffer register
                 banks and controllers, along with their status levels. †
               • Shift logic for parallel-to-serial and serial-to-parallel conversion
                     • Rx shift – Receives data into the design and extracts it in byte format. †
                 • Tx shift – Presents data supplied by CPU for transfer on the I2C bus. †
               • Control logic responsible for implementing the I2C protocol.




Altera Corporation                                                                                                     I2C Controller

                                                                                                                  Send Feedback
<!-- p.21-3 (pdf 2995) -->
cv_5v4
2020.02.28                                                                             I2C Controller Signal Description      21-3

                   • DMA interface that generates handshaking signals to the DMA controller in order to automate the data
                     transfer without CPU intervention. †
                   • Interrupt controller that generates raw interrupts and interrupt flags, allowing them to be set and
                     cleared. †
                   • Receive filter for detecting events, such as start and stop conditions, in the bus; for example, start, stop
                     and arbitration lost. †


      I2C Controller Signal Description
                   All instances of the I2C controller connect to external pins through pin multiplexers. Pin multiplexing
                   allows all instances to function simultaneously and independently. The pins must be connected to a pull-
                   up resistors and the I2C bus capacitance cannot exceed 400 pF.

      Table 21-1: I2C Controller Interface HPS I/O Pins

                    Pin Name                    Signal Width                   Direction                      Description

             SCL                        1 bit                         Bidirectional                  Serial clock

             SDA                        1 bit                         Bidirectional                  Serial data


      Table 21-2: HPS I2C Signals for FPGA Routing

                   Signal Name                  Signal Width                   Direction                      Description

             i2c<#>_scl                 1 bit                         Input                          Incoming I2C clock
                                                                                                     source. This is the input
                                                                                                     SCL signal

             i2c<#>_out_clk             1 bit                         Output                         Outgoing I2C clock
                                                                                                     enable. Output SCL
                                                                                                     signal. This signal is
                                                                                                     logically inverted and is
                                                                                                     synchronous to the
                                                                                                     HPS peripheral clock

             i2c<#>_sda                 1 bit                         Input                          Incoming I2C data.
                                                                                                     This is the input SDA
                                                                                                     signal.

             i2c<#>_out_data            1 bit                         Output                         Outgoing I2C data
                                                                                                     enable. Output SDA
                                                                                                     signal. This signal is
                                                                                                     logically inverted and is
                                                                                                     synchronous to the
                                                                                                     HPS peripheral clock.




 I2C Controller                                                                                                     Altera Corporation

         Send Feedback
<!-- p.21-4 (pdf 2996) -->
                                                                                                                       cv_5v4
    21-4       Functional Description of the I2C Controller                                                         2020.02.28

      Figure 21-2: I2C Interface in FPGA Fabric


                                     External I/O FPGA
                                         VCC

                                                                             i2c_scl
                                    SCL                                      GND
                                              VCC             i2c_out_clk

                                                                      i2c_sda
                                   SDA                                 GND
                                                              i2c_out_data

               The figure above shows the typical connection on the I2C interface in FPGA fabric with alt_iobuff.
               For both I2C clock and data, external IO pins are open drain connection. When output enables
               i2c_out_data and i2c_out_clk are asserted, external signal will be driven to ground.

               Related Information
               I/O Buffer (ALTIOBUF)
               For more information on configuring open drain I/O buffer to connect I2C signals to external I/O pins,
               please refer to Altera I/O Buffer (ALTIOBUF) Megafunction User Guide.


      Functional Description of the I2C Controller
      Feature Usage
               The I2C controller can operate in standard mode (with data rates of up to 100 Kbps) or fast mode (with
               data rates less than or equal to 400 Kbps). Additionally, fast mode devices are downward compatible. For
               instance, fast mode devices can communicate with standard mode devices in 0 to 100 Kbps I2C bus
               system. However, standard mode devices are not upward compatible and should not be incorporated in a
               fast-mode I2C bus system as they cannot follow the higher transfer rate and therefore unpredictable states
               would occur. †



Altera Corporation                                                                                            I2C Controller

                                                                                                          Send Feedback
<!-- p.21-5 (pdf 2997) -->
cv_5v4
2020.02.28                                                                                                                    Behavior              21-5

                   You can attach any I2C controller to an I2C-bus and every device can talk with any master, passing
                   information back and forth. There needs to be at least one master (such as a microcontroller or DSP) on
                   the bus and there can be multiple masters, which require them to arbitrate for ownership. Multiple masters
                   and arbitration are explained later in this chapter. †

      Behavior
                   You can control the I2C controller via software to be in either mode:
                   • An I2C master only, communicating with other I2C slaves.
                   • An I2C slave only, communicating with one or more I2C masters.
                   The master is responsible for generating the clock and controlling the transfer of data. The slave is
                   responsible for either transmitting or receiving data to/from the master. The acknowledgement of data is
                   sent by the device that is receiving data, which can be either a master or a slave. As mentioned previously,
                   the I2C protocol also allows multiple masters to reside on the I2C bus and uses an arbitration procedure to
                   determine bus ownership. †
                   Each slave has a unique address that is determined by the system designer. When a master wants to
                   communicate with a slave, the master transmits a START/RESTART condition that is then followed by the
                   slave's address and a control bit (R/W) to determine if the master wants to transmit data or receive data
                   from the slave. The slave then sends an acknowledge (ACK) pulse after the address. †
                   If the master (master-transmitter) is writing to the slave (slave-receiver), the receiver receives one byte of
                   data. This transaction continues until the master terminates the transmission with a STOP condition. If
                   the master is reading from a slave (master-receiver), the slave transmits (slave-transmitter) a byte of data
                   to the master, and the master then acknowledges the transaction with an ACK pulse. This transaction
                   continues until the master terminates the transmission by not acknowledging (NACK) the transaction
                   after the last byte is received, and then the master issues a STOP condition or addresses another slave after
                   issuing a RESTART condition. †
      Figure 21-3: Data Transfer on the I2C Bus †

                                                                                                                          ACK
                                                                                                                      from Receiver        P or R
                                                                     ACK
             SDA                     MSB                    LSB
                                                                  from Slave


             SCL      S or R         1     2           7      8       9                          1          2   3-8       9                R or P


                  Start or Restart                                 Byte Complete     SCL Held Low while                                 Stop & Restart
                     Condition                                    Interrupt within   Servicing Interrupts                                 Condition
                                                                        Slave



                   The I2C controller is a synchronous serial interface. The SDA line is a bidirectional signal and changes only
                   while the SCL line is low, except for STOP, START, and RESTART conditions. The output drivers are open-
                   drain or open-collector to perform wire-AND functions on the bus. The maximum number of devices on
                   the bus is limited by only the maximum capacitance specification of 400 pF. Data is transmitted in byte
                   packages. †




 I2C Controller                                                                                                                       Altera Corporation

         Send Feedback
<!-- p.21-6 (pdf 2998) -->
                                                                                                                                  cv_5v4
    21-6          START and STOP Generation                                                                                    2020.02.28

      START and STOP Generation
                 When operating as a master, putting data into the transmit FIFO causes the I2C controller to generate a
                 START condition on the I2C bus. In order for the master to complete the transfer and issue a STOP
                 condition it must find a transmit FIFO entry tagged with a stop bit. Allowing the transmit FIFO to empty
                 without a stop bit set, the master will stall the transfer by holding the SCL line low. †
                 When operating as a slave, the I2C controller does not generate START and STOP conditions, as per the
                 protocol. However, if a read request is made to the I2C controller, it holds the SCL line low until read data
                 has been supplied to it. This stalls the I2C bus until read data is provided to the slave I2C controller, or the
                 I2C controller slave is disabled by writing a 0 to bit 0 of IC_ENABLE register. †

      Combined Formats
                 The I2C controller supports mixed read and write combined format transactions in both 7-bit and 10-bit
                 addressing modes. †
                 The I2C controller does not support mixed address and mixed address format—that is, a 7-bit address
                 transaction followed by a 10-bit address transaction or vice versa—combined format transactions. †
                 To initiate combined format transfers, the IC_RESTART_EN bit in the IC_CON register should be set to 1.
                 With this value set and operating as a master, when the I2C controller completes an I2C transfer, it checks
                 the transmit FIFO and executes the next transfer. If the direction of this transfer differs from the previous
                 transfer, the combined format is used to issue the transfer. If the IC_RESTART_EN is 0, a STOP will be
                 issued followed by a START condition. Another way to generate the RESTART condition is to set the
                 Restart bit [10] of the DATA_CMD register. Regardless if the direction of the transfer changes or not the
                 RESTART condition will be generated.†

      Protocol Details
      START and STOP Conditions
                 When the bus is idle, both the SCL and SDA signals are pulled high through pull-up resistors on the bus.
                 When the master wants to start a transmission on the bus, the master issues a START condition. This is
                 defined to be a high-to-low transition of the SDA signal while SCL is 1. When the master wants to
                 terminate the transmission, the master issues a STOP condition. This is defined to be a low-to-high
                 transition of the SDA line while SCL is 1. †
                 The following figure shows the timing of the START and STOP conditions. When data is being
                 transmitted on the bus, the SDA line must be stable when SCL is 1. †
      Figure 21-4: Timing Diagram for START and STOP Conditions



       SDA


        SCL      S                                                                                              P
                Start          Data Change                Data Line Stable               Data Change           Stop
              Condition          Allowed                     Data Valid                    Allowed           Condition




Altera Corporation                                                                                                       I2C Controller

                                                                                                                    Send Feedback
<!-- p.21-7 (pdf 2999) -->
cv_5v4
2020.02.28                                                                                          Addressing Slave Protocol      21-7

                  The signal transitions for the START or STOP condition, as shown in the figure, reflect those observed at
                  the output signals of the master driving the I2C bus. Care should be taken when observing the SDA or SCL
                  signals at the input signals of the slave(s), because unequal line delays may result in an incorrect SDA or
                  SCL timing relationship. †

      Addressing Slave Protocol

             7-Bit Address Format
                  During the 7-bit address format, the first seven bits (bits 7:1) of the first byte set the slave address and the
                  LSB bit (bit 0) is the R/W bit as shown in the following figure. When bit 0 (R/W) is set to 0, the master
                  writes to the slave. When bit 0 (R/W) is set to 1, the master reads from the slave. †
      Figure 21-5: 7- Bit Address Format

                                             MSB                                                        LSB
                                      S          A6       A5    A4       A3          A2   A1   A0       R/W    ACK

                                                                     Slave Address
                                  S: Start Condition
                                  R/W: Read/Write Pulse
                                  ACK: Acknowledge (Sent by Slave)


             10-Bit Address Format
                  During 10-bit addressing, two bytes are transferred to set the 10-bit address. The transfer of the first byte
                  contains the following bit definition. The first five bits (bits 7:3) notify the slaves that this is a 10-bit
                  transfer followed by the next two bits (bits 2:1), which set the slaves address bits 9:8, and the LSB bit (bit 0)
                  is the R/W bit. The second byte transferred sets bits 7:0 of the slave address. †
      Figure 21-6: 10-Bit Address Format


                             S    1    1     1        1   0    A9 A8 R/W ACK A7 A6 A5 A4 A3 A2 A1 A0 ACK

                                 Reserved for 10-Bit Address
                           S: Start Condition
                           R/W: Read/Write Pulse
                           ACK: Acknowledge (Sent by Slave)


                  The following table defines the special purpose and reserved first byte addresses. †




 I2C Controller                                                                                                          Altera Corporation

         Send Feedback
<!-- p.21-8 (pdf 3000) -->
                                                                                                                          cv_5v4
    21-8       Transmitting and Receiving Protocol                                                                     2020.02.28

      Table 21-3: I2C Definition of Bits in First Byte

                     Slave Address                            R/W Bit                              Description

           0000 000                             0                                     General call address. The I2C
                                                                                      controller places the data in the
                                                                                      receive buffer and issues a
                                                                                      general call interrupt.

           0000 000                             1                                     START byte. For more details,
                                                                                      refer to “START BYTE Transfer
                                                                                      Protocol”

           0000 001                             X                                     CBUS address. The I2C
                                                                                      controller ignores these accesses.

           0000 010                             X                                     Reserved

           0000 011                             X                                     Reserved

           0000 1XX                             X                                     Unused

           1111 1XX                             X                                     Reserved

           1111 0XX                             X                                     10-bit slave addressing.

           Note to Table: ‘X’ indicates do not care.


               Related Information
               START BYTE Transfer Protocol on page 21-10

      Transmitting and Receiving Protocol
               The master can initiate data transmission and reception to or from the bus, acting as either a master-
               transmitter or master-receiver. A slave responds to requests from the master to either transmit data or
               receive data to or from the bus, acting as either a slave-transmitter or slave-receiver, respectively. †

           Master-Transmitter and Slave-Receiver
               All data is transmitted in byte format, with no limit on the number of bytes transferred per data transfer.
               After the master sends the address and R/W bit or the master transmits a byte of data to the slave, the
               slave-receiver must respond with the acknowledge signal (ACK). When a slave-receiver does not respond
               with an ACK pulse, the master aborts the transfer by issuing a STOP condition. The slave must leave the
               SDA line high so that the master can abort the transfer. †
               If the master-transmitter is transmitting data as shown in the following figure, then the slave-receiver
               responds to the master-transmitter with an ACK pulse after every byte of data is received. †




Altera Corporation                                                                                               I2C Controller

                                                                                                             Send Feedback
<!-- p.21-9 (pdf 3001) -->
cv_5v4
2020.02.28                                                                                    Master-Receiver and Slave-Transmitter      21-9

      Figure 21-7: Master-Transmitter Protocol †

                                     7-Bit Address
                                       S    Slave Address       R/W       A      Data     A       Data   A/A P

                                                              0 (Write)
                                     10-Bit Address
                                             Slave Address                        Slave Address
                                       S       First 7 Bits
                                                                R/W       A        Second Byte
                                                                                                     A   Data    A/A P

                                              11110xxx        0 (Write)
                                      S: Start Condition                      From Master to Slave
                                      P: Stop Condition                       From Slave to Master
                                      R/W: Read/Write Pulse
                                      A: Acknowledge (SDA Low)
                                      A: No Acknowledge (SDA High)


             Master-Receiver and Slave-Transmitter
                  If the master is receiving data as shown in the following figure, then the master responds to the slave-
                  transmitter with an ACK pulse after a byte of data has been received, except for the last byte. This is the
                  way the master-receiver notifies the slave-transmitter that this is the last byte. The slave-transmitter
                  relinquishes the SDA line after detecting the No Acknowledge (NACK) bit so that the master can issue a
                  STOP condition. †
                  When a master does not want to relinquish the bus with a STOP condition, the master can issue a
                  RESTART condition. This is identical to a START condition except it occurs after the ACK pulse.
                  Operating in master mode, the I2C controller can then communicate with the same slave using a transfer
                  of a different direction. For a description of the combined format transactions that the I2C controller
                  supports, refer to “Combined Formats” section of this chapter. †
                  Note: The I2C controller must be inactive on the serial port before the target slave address register,
                        IC_TAR, can be reprogrammed. †




 I2C Controller                                                                                                                Altera Corporation

         Send Feedback
<!-- p.21-10 (pdf 3002) -->
                                                                                                                                                             cv_5v4
    21-10      START BYTE Transfer Protocol                                                                                                               2020.02.28

      Figure 21-8: Master-Receiver Protocol †

                      7-Bit Address
                       S       Slave Address          R/W       A       Data    A       Data       A   P

                                                    1 (Read)
                      10-Bit Address
                               Slave Address                            Slave Address                  Slave Address
                       S         First 7 bits         R/W       A        Second Byte       A   R         First 7 bits       R/W      A   Data   A    P

                                11110xxx            0 (Write)                                              11110xxx       1 (Read)
                      S: Start Condition                            From Master to Slave
                      R: Restart Condition                          From Slave to Master
                      P: Stop Condition
                      R/W: Read/Write Pulse
                      A: Acknowledge (SDA Low)
                      A: No Acknowledge (SDA High)


               Related Information
               Combined Formats on page 21-6

      START BYTE Transfer Protocol
               The START BYTE transfer protocol is set up for systems that do not have an on-board dedicated I2C
               hardware module. When the I2C controller is set as a slave, it always samples the I2C bus at the highest
               speed supported so that it never requires a START BYTE transfer. However, when I2C controller is set as a
               master, it supports the generation of START BYTE transfers at the beginning of every transfer in case a
               slave device requires it. This protocol consists of seven zeros being transmitted followed by a 1, as
               illustrated in the following figure. This allows the processor that is polling the bus to under-sample the
               address phase until the microcontroller detects a 0. Once the microcontroller detects a 0, it switches from
               the under sampling rate to the correct rate of the master. †
      Figure 21-9: START BYTE Transfer †



                SDA                                                                                         Dummy Acknowledge
                                                                                                                        (High)
                SCL        S                    1               2                              7             8            9              Sr
                                                                                                                         ACK
                                                                     Start Byte 00000001


               The START BYTE has the following procedure: †




Altera Corporation                                                                                                                                  I2C Controller

                                                                                                                                                Send Feedback
<!-- p.21-11 (pdf 3003) -->
cv_5v4
2020.02.28                                                                                  Multiple Master Arbitration      21-11

                  1. Master generates a START condition. †
                  2. Master transmits the START byte (0000 0001). †
                  3. Master transmits the ACK clock pulse. (Present only to conform with the byte handling format used on
                     the bus) †
                  4. No slave sets the ACK signal to 0. †
                  5. Master generates a RESTART (R) condition. †
                  A hardware receiver does not respond to the START BYTE because it is a reserved address and resets after
                  the RESTART condition is generated. †

      Multiple Master Arbitration
                  The I2C controller bus protocol allows multiple masters to reside on the same bus. If there are two masters
                  on the same I2C-bus, there is an arbitration procedure if both try to take control of the bus at the same
                  time by simultaneously generating a START condition. Once a master (for example, a microcontroller) has
                  control of the bus, no other master can take control until the first master sends a STOP condition and
                  places the bus in an idle state. †
                  Arbitration takes place on the SDA line, while the SCL line is 1. The master, which transmits a 1 while the
                  other master transmits 0, loses arbitration and turns off its data output stage. The master that lost arbitra‐
                  tion can continue to generate clocks until the end of the byte transfer. If both masters are addressing the
                  same slave device, the arbitration could go into the data phase. †
                  Upon detecting that it has lost arbitration to another master, the I2C controller stops generating SCL. †
                  The following figure illustrates the timing of two masters arbitrating on the bus.
      Figure 21-10: Multiple Master Arbitration †



                       DATA1                     MSB                             1              DATA1 Loses Arbitration
                                                               Matching Data

                       DATA2                             MSB                            0
                                                                                                  SDA Mirrors DATA2

                         SDA                             MSB


                         SCL

                          SDA Lines Up with
                         DATA1 Start Condition


                  The bus control is determined by address or master code and data sent by competing masters, so there is
                  no central master nor any order of priority on the bus. †
                  Arbitration is not allowed between the following conditions: †



 I2C Controller                                                                                                     Altera Corporation

         Send Feedback
<!-- p.21-12 (pdf 3004) -->
                                                                                                                                           cv_5v4
    21-12      Clock Synchronization                                                                                                    2020.02.28

               • A RESTART condition and a data bit †
               • A STOP condition and a data bit †
               • A RESTART condition and a STOP condition †
               Slaves are not involved in the arbitration process. †

      Clock Synchronization
               When two or more masters try to transfer information on the bus at the same time, they must arbitrate
               and synchronize the SCL clock. All masters generate their own clock to transfer messages. Data is valid
               only during the high period of SCL clock. Clock synchronization is performed using the wired-AND
               connection to the SCL signal. When the master transitions the SCL clock to 0, the master starts counting
               the low time of the SCL clock and transitions the SCL clock signal to 1 at the beginning of the next clock
               period. However, if another master is holding the SCL line to 0, then the master goes into a HIGH wait
               state until the SCL clock line transitions to 1. †
               All masters then count off their high time, and the master with the shortest high time transitions the SCL
               line to 0. The masters then counts out their low time and the one with the longest low time forces the other
               master into a HIGH wait state. Therefore, a synchronized SCL clock is generated, which is illustrated in
               the following figure. Optionally, slaves may hold the SCL line low to slow down the timing on the I2C bus.
               †
      Figure 21-11: Multiple Master Clock Synchronization †

                                                         Wait State Start Counting High Period

                     CLKA


                     CLKB


                     SCL

                            SCL Low Transition Resets                                       SCL Transitions High
                            All Clocks; Start Counting                                      When All Clocks Are in a High State
                            Their Low Periods




Altera Corporation                                                                                                                I2C Controller

                                                                                                                           Send Feedback
<!-- p.21-13 (pdf 3005) -->
cv_5v4
2020.02.28                                                                                                 Clock Frequency Configuration     21-13

      Figure 21-12: Impact of SCL Rise Time and Fall Time on Generated SCL




                                  ic_clk


                            ic_clk_in_a/SCL

                                                          HCNT + IC_FS_SPKLEN + 6               LCNT + 1



                                                 SCL                                  SCL                         SCL
                                              rise time                             fall time                  rise time



                  The following equations can be used to compute SCL high and low time:
                  SCL_High_time = [(HCNT + IC_FS_SPKLEN + 6)*ic_clk] + SCL_Fall_time

                  SCL_Low_time = [(LCNT + 1)*ic_clk] - SCL_Fall_time + SCL_Rise_time


      Clock Frequency Configuration
                  When you configure the I2C controller as a master, the SCL count registers must be set before any I2C bus
                  transaction can take place in order to ensure proper I/O timing. † There are four SCL count registers:
                  •   Standard speed I2C clock SCL high count, IC_SS_SCL_HCNT †
                  •   Standard speed I2C clock SCL low count, IC_SS_SCL_LCNT †
                  •   Fast speed I2C clock SCL high count, IC_FS_SCL_HCNT †
                  •   Fast speed I2C clock SCL low count, IC_FS_SCL_LCNT †
                  It is not necessary to program any of the SCL count registers if the I2C controller is enabled to operate only
                  as an I2C slave, since these registers are used only to determine the SCL timing requirements for operation
                  as an I2C master. †

      Minimum High and Low Counts
                  When the I2C controller operates as an I2C master in both transmit and receive transfers, the minimum
                  value that can be programmed in the SCL low count registers is 8 while the minimum value allowed for
                  the SCL high count registers is 6. †
                  The minimum value of 8 for the low count registers is due to the time required for the I2C controller to
                  drive SDA after a negative edge of SCL. The minimum value of 6 for the high count register is due to the
                  time required for the I2C controller to sample SDA during the high period of SCL. †
                  The I2C controller adds one cycle to the low count register values in order to generate the low period of the
                  SCL clock.
                  The I2C controller adds seven cycles to the high count register values in order to generate the high period
                  of the SCL clock. This is due to the following factors: †




 I2C Controller                                                                                                                     Altera Corporation

         Send Feedback
<!-- p.21-14 (pdf 3006) -->
                                                                                                                         cv_5v4
    21-14       Calculating High and Low Counts                                                                       2020.02.28

                • The digital filtering applied to the SCL line incurs a delay of four l4_sp_clk cycles. This filtering
                  includes metastability removal and a 2-out-of-3 majority vote processing on SDA and SCL edges. †
                • Whenever SCL is driven 1 to 0 by the I2C controller—that is, completing the SCL high time—an
                  internal logic latency of three l4_sp_clk cycles incurs. †
                Consequently, the minimum SCL low time of which the I2C controller is capable is nine (9) l4_sp_clk
                periods (8+1), while the minimum SCL high time is thirteen (13) l4_sp_clk periods (6+1+3+3). †
                Note: The ic_fs_spklen register must be set before any I2C bus transaction can take place to ensure
                      stable operation. This register sets the duration measured in ic_clk cycles, of the longest spike in
                      the SCL or SDA lines that will be filtered out by the spike suppression logic.†

            Calculating High and Low Counts
                The calculations below show an example of how to calculate SCL high and low counts for each speed
                mode in the I2C controller.
                The equation to calculate the proper number of l4_sp_clk clock pulses required for setting the proper
                SCL clocks high and low times is as follows: †

      Table 21-4: Equation

            IC_HCNT = ceil(MIN_SCL_HIGHtime*OSCFREQ)
            IC_LCNT = ceil(MIN_SCL_LOWtime*OSCFREQ)

            MIN_SCL_HIGHtime = minimum high period
            MIN_SCL_HIGHtime =
            4000 ns for 100 kbps
            600 ns for 400 kbps
            60 ns for 3.4 Mbs, bus loading = 100pF
            160 ns for 3.4 Mbs, bus loading = 400pF

            MIN_SCL_LOWtime = minimum low period
            MIN_SCL_LOWtime =
            4700 ns for 100 kbps
            1300 ns for 400 kbps
            120 ns for 3.4Mbs, bus loading = 100pF
            320 ns for 3.4Mbs, bus loading = 400pF

            OSCFREQ = l4_sp_clk clock frequency (Hz)


                 Calculating High and Low Counts

                 OSCFREQ = 100 MHz
                 I2Cmode = fast, 400 kbps
                 MIN_SCL_HIGHtime = 600 ns
                 MIN_SCL_LOWtime = 1300 ns



Altera Corporation                                                                                              I2C Controller

                                                                                                             Send Feedback
<!-- p.21-15 (pdf 3007) -->
cv_5v4
2020.02.28                                                                                           SDA Hold Time      21-15


                   IC_HCNT = ceil(600 ns * 100 MHz) IC_HCNTSCL PERIOD = 60
                   IC_LCNT = ceil(1300 ns * 100 MHz) IC_LCNTSCL PERIOD = 130
                   Actual MIN_SCL_HIGHtime = 60*(1/100 MHz) = 600 ns
                   Actual MIN_SCL_LOWtime = 130*(1/100 MHz) = 1300 ns †

                  You may configure the SCL and SDA falling time using the parameters i2c-scl-falling-time-ns and
                  i2c-sda-falling-time-ns respectively.


      SDA Hold Time
                  The I2C protocol specification requires 300 ns of hold time on the SDA signal in standard and fast speed
                  modes. Board delays on the SCL and SDA signals can mean that the hold time requirement is met at the
                  I2C master, but not at the I2C slave (or vice-versa). As each application encounters differing board delays,
                  the I2C controller contains a software programmable register, IC_SDA_HOLD, to enable dynamic adjustment
                  of the SDA hold time. IC_SDA_HOLD effects both slave-transmitter and master mode.

      DMA Controller Interface
                  The I2C controller supports DMA signaling to indicate when data is ready to be read or when the transmit
                  FIFO needs data. This support requires 2 DMA channels, one for transmit data and one for receive data.
                  The I2C controller supports both single and burst DMA transfers. System software can choose the DMA
                  burst mode by programming an appropriate value into the threshold registers. The recommended setting
                  of the FIFO threshold register value is half full.
                  To enable the DMA controller interface on the I2C controller, you must write to the DMA control register
                  (DMACR) bits. Writing a 1 into the TDMAE bit field of DMACR register enables the I2C controller transmit
                  handshaking interface. Writing a 1 into the RDMAE bit field of the DMACR register enables the I2C controller
                  receive handshaking interface. †

                  Related Information
                  DMA Controller on page 17-1
                  For details about the DMA burst length microcode setup, refer to the DMA controller chapter.

      Clocks
                  Each I2C controller is connected to the l4_sp_clk clock, which clocks transfers in standard and fast
                  mode. The clock input is driven by the clock manager.
                  Related Information
                  Clock Manager on page 3-1
                  For more information, refer to Clock Manager chapter.

      Resets
                  Each I2C controller has a separate reset signal. The reset manager drives the signals on a cold or warm
                  reset.
                  Related Information
                  Reset Manager on page 4-1
                  For more information, refer to Reset Manager chapter.




 I2C Controller                                                                                                Altera Corporation

         Send Feedback
<!-- p.21-16 (pdf 3008) -->
                                                                                                                           cv_5v4
    21-16      Taking the I2C Controller Out of Reset                                                                   2020.02.28

      Taking the I2C Controller Out of Reset
               When a cold or warm reset is issued in the HPS, the reset manager resets this module and holds it in reset
               until software releases it.
               After the Cortex-A9 MPCore CPU boots, it can deassert the reset signal by clearing the appropriate bits in
               the reset manager's corresponding reset register. For details about reset registers, refer to "Module Reset
               Signals".


      I2C Controller Programming Model
               This section describes the programming model for the I2C controllers based on the two master and slave
               operation modes. †
               Note: Each I2C controller should be set to operate only as an I2C master or as an I2C slave, never set both
                     simultaneously. Ensure that bit 6 (IC_SLAVE_DISABLE) and 0 (IC_MASTER_MODE) of the IC_CON
                     register are never set to 0 and 1, respectively. †

      Slave Mode Operation
      Initial Configuration
               To use the I2C controller as a slave, perform the following steps: †
               1. Disable the I2C controller by writing a 0 to bit 0 of the IC_ENABLE register. †
               2. Write to the IC_SAR register (bits 9:0) to set the slave address. This is the address to which the I2C
                  controller responds. †
                  Note: The reset value for the I2C controller slave address is 0x55. If you are using 0x55 as the slave
                          address, you can safely skip this step.
               3. Write to the IC_CON register to specify which type of addressing is supported (7- or 10-bit by setting bit
                  3). Enable the I2C controller in slave-only mode by writing a 0 into bit 6 (IC_SLAVE_DISABLE) and a 0
                  to bit 0 (MASTER_MODE). †
                  Note: Slaves and masters do not have to be programmed with the same type of addressing 7- or 10-bit
                        address. For instance, a slave can be programmed with 7-bit addressing and a master with 10-bit
                        addressing, and vice versa. †
               4. Enable the I2C controller by writing a 1 in bit 0 of the IC_ENABLE register. †

      Slave-Transmitter Operation for a Single Byte
               When another I2C master device on the bus addresses the I2C controller and requests data, the I2C
               controller acts as a slave-transmitter and the following steps occur: †
               1. The other I2C master device initiates an I2C transfer with an address that matches the slave address in
                  the IC_SAR register of the I2C controller †
               2. The I2C controller acknowledges the sent address and recognizes the direction of the transfer to
                  indicate that it is acting as a slave-transmitter. †
               3. The I2C controller asserts the RD_REQ interrupt (bit 5 of the IC_RAW_INTR_STAT register) and waits for
                  software to respond. †
                     If the RD_REQ interrupt has been masked, due to bit 5 of the IC_INTR_MASK register (M_RD_REQ bit field)
                     being set to 0, then it is recommended that you instruct the CPU to perform periodic reads of the
                     IC_RAW_INTR_STAT register. †


Altera Corporation                                                                                                I2C Controller

                                                                                                              Send Feedback
<!-- p.21-17 (pdf 3009) -->
cv_5v4
2020.02.28                                                                   Slave-Receiver Operation for a Single Byte    21-17

                     • Reads that indicate bit 5 of the IC_RAW_INTR_STAT register (R_RD_REQ bit field) being set to 1 must
                       be treated as the equivalent of the RD_REQ interrupt being asserted. †
                     • Software must then act to satisfy the I2C transfer. †
                     • The timing interval used should be in the order of 10 times the fastest SCL clock period the I2C
                       controller can handle. For example, for 400 Kbps, the timing interval is 25 us. †
                         Note: The value of 10 is recommended here because this is approximately the amount of time
                                 required for a single byte of data transferred on the I2C bus.†
                  4. If there is any data remaining in the TX FIFO before receiving the read request, the I2C controller
                     asserts a TX_ABRT interrupt (bit 6 of the IC_RAW_INTR_STAT register) to flush the old data from the TX
                     FIFO. †
                     Note: Because the I2C controller's TX FIFO is forced into a flushed/reset state whenever a TX_ABRT
                           event occurs, it is necessary for software to release the I2C controller from this state by reading
                           the IC_CLR_TX_ABRT register before attempting to write into the TX FIFO. For more informa‐
                           tion, refer to the C_RAW_INTR_STAT register description in the register map.†
                     If the TX_ABRT interrupt has been masked, due to of IC_INTR_MASK[6] register (M_TX_ABRT bit field)
                     being set to 0, then it is recommended that the CPU performs periodic reads of the IC_RAW_INTR_STAT
                     register. †
                     • Reads that indicate bit 6 (R_TX_ABRT) being set to 1 must be treated as the equivalent of the TX_ABRT
                         interrupt being asserted. †
                     • There is no further action required from software. †
                     • The timing interval used should be similar to that described in the previous step for the
                         IC_RAW_INTR_STAT[5] register. †
                  5. Software writes to the DAT bits of the IC_DATA_CMD register with the data to be written and writes a 0 in
                     bit 8.†
                  6. Software must clear the RD_REQ and TX_ABRT interrupts (bits 5 and 6, respectively) of the
                     IC_RAW_INTR_STAT register before proceeding. †

                     If the RD_REQ or TX_ABRT interrupt is masked, then clearing of the IC_RAW_INTR_STAT register will
                     have already been performed when either the R_RD_REQ or R_TX_ABRT bit has been read as 1.
                  7. The I2C controller transmits the byte. †
                  8. The master may hold the I2C bus by issuing a RESTART condition or release the bus by issuing a STOP
                     condition. †

      Slave-Receiver Operation for a Single Byte
                  When another I2C master device on the bus addresses the I2C controller and is sending data, the I2C
                  controller acts as a slave-receiver and the following steps occur:†
                  1. The other I2C master device initiates an I2C transfer with an address that matches the I2C controller's
                     slave address in the IC_SAR register. †
                  2. The I2C controller acknowledges the sent address and recognizes the direction of the transfer to
                     indicate that the I2C controller is acting as a slave-receiver. †
                  3. I2C controller receives the transmitted byte and places it in the receive buffer. †
                     Note: If the RX FIFO is completely filled with data when a byte is pushed, then an overflow occurs and
                           the I2C controller continues with subsequent I2C transfers. Because a NACK is not generated,
                           software must recognize the overflow when indicated by the I2C controller (by the R_RX_OVER
                           bit in the IC_INTR_STAT register) and take appropriate actions to recover from lost data. Hence,
                           there is a real time constraint on software to service the RX FIFO before the latter overflow as
                           there is no way to reapply pressure to the remote transmitting master. †
                  4. I2C controller asserts the RX_FULL interrupt (IC_RAW_INTR_STAT[2] register). †


 I2C Controller                                                                                                   Altera Corporation

         Send Feedback
<!-- p.21-18 (pdf 3010) -->
                                                                                                                              cv_5v4
    21-18      Slave-Transfer Operation for Bulk Transfers                                                                 2020.02.28

                  If the RX_FULL interrupt has been masked, due to setting IC_INTR_MASK[2] register to 0 or setting
                  IC_TX_TL to a value larger than 0, then it is recommended that the CPU does periodic reads of the
                  IC_STATUS register. Reads of the IC_STATUS register, with bit 3 (RFNE) set at 1, must then be treated by
                  software as the equivalent of the RX_FULL interrupt being asserted. †
               5. Software may read the byte from the IC_DATA_CMD register (bits 7:0). †
               6. The other master device may hold the I2C bus by issuing a RESTART condition or release the bus by
                  issuing a STOP condition. †

      Slave-Transfer Operation for Bulk Transfers
               In the standard I2C protocol, all transactions are single byte transactions and the programmer responds to
               a remote master read request by writing one byte into the slave's TX FIFO. When a slave (slave-
               transmitter) is issued with a read request (RD_REQ) from the remote master (master-receiver), at a
               minimum there should be at least one entry placed into the slave-transmitter's TX FIFO. The I2C
               controller is designed to handle more data in the TX FIFO so that subsequent read requests can receive
               that data without raising an interrupt to request more data. Ultimately, this eliminates the possibility of
               significant latencies being incurred between raising the interrupt for data each time had there been a
               restriction of having only one entry placed in the TX FIFO. †
               This mode only occurs when I2C controller is acting as a slave-transmitter. If the remote master acknowl‐
               edges the data sent by the slave-transmitter and there is no data in the slave's TX FIFO, the I2C controller
               raises the read request interrupt (RD_REQ) and waits for data to be written into the TX FIFO before it can
               be sent to the remote master. †
               If the RD_REQ interrupt is masked, due to bit 5 (M_RD_REQ) of the IC_INTR_STAT register being set to 0,
               then it is recommended that the CPU does periodic reads of the IC_RAW_INTR_STAT register. Reads of
               IC_RAW_INTR_STAT that return bit 5 (R_RD_REQ) set to 1 must be treated as the equivalent of the RD_REQ
               interrupt referred to in this section.†
               The RD_REQ interrupt is raised upon a read request, and like interrupts, must be cleared when exiting the
               interrupt service handling routine (ISR). The ISR allows you to either write 1 byte or more than 1 byte into
               the TX FIFO. During the transmission of these bytes to the master, if the master acknowledges the last
               byte then the slave must raise the RD_REQ again because the master is requesting for more data. †
               If the programmer knows in advance that the remote master is requesting a packet of n bytes, then when
               another master addresses the I2C controller and requests data, the TX FIFO could be written with n
               number bytes and the remote master receives it as a continuous stream of data. For example, the I2C
               controller slave continues to send data to the remote master as long as the remote master is acknowledging
               the data sent and there is data available in the TX FIFO. There is no need to issue RD_REQ again. †
               If the remote master is to receive n bytes from the I2C controller but the programmer wrote a number of
               bytes larger than n to the TX FIFO, then when the slave finishes sending the requested n bytes, it clears the
               TX FIFO and ignores any excess bytes. †
               The I2C controller generates a transmit abort (TX_ABRT) event to indicate the clearing of the TX FIFO in
               this example. At the time an ACK/NACK is expected, if a NACK is received, then the remote master has
               all the data it wants. At this time, a flag is raised within the slave's state machine to clear the leftover data
               in the TX FIFO. This flag is transferred to the processor bus clock domain where the FIFO exists and the
               contents of the TX FIFO are cleared at that time. †

      Master Mode Operation
      Initial Configuration
               For master mode operation, the target address and address format can be changed dynamically without
               having to disable the I2C controller. This feature is only applicable when the I2C controller is acting as a


Altera Corporation                                                                                                   I2C Controller

                                                                                                                  Send Feedback
<!-- p.21-19 (pdf 3011) -->
cv_5v4
2020.02.28                                                          Dynamic IC_TAR or IC_10BITADDR_MASTER Update        21-19

                  master because the slave requires the component to be disabled before any changes can be made to the
                  address. To use the I2C controller as a master, perform the following steps: †
                  For multiple I2C transfers, perform additional writes to the Tx FIFO such that the Tx FIFO does not
                  become empty during the I2C transaction. IF the Tx FIFO is completely emptied at any stage, then the
                  master stalls the transfer by holding the SCL line low because there was no stop bit indicating the master
                  to issue a STOP. The master will complete the transfer when it finds a Tx FIFO entry tagged with a Stop
                  bit.
                  1. Disable the I2C controller by writing 0 to bit 0 of the IC_ENABLE register. †
                  2. Write to the IC_CON register to set the maximum speed mode supported for slave operation (bits 2:1)
                     and to specify whether the I2C controller starts its transfers in 7/10 bit addressing mode when the
                     device is a slave (bit 3). †
                  3. Write to the IC_TAR register the address of the I2C device to be addressed. It also indicates whether a
                     General Call or a START BYTE command is going to be performed by I2C. The desired speed of the
                     I2C controller master-initiated transfers, either 7-bit or 10-bit addressing, is controlled by the
                     IC_10BITADDR_MASTER bit field (bit 12). †
                  4. Enable the I2C controller by writing a 1 in bit 0 of the IC_ENABLE register. †
                  5. Now write the transfer direction and data to be sent to the IC_DATA_CMD register. If the IC_DATA_CMD
                     register is written before the I2C controller is enabled, the data and commands are lost as the buffers are
                     kept cleared when the I2C controller is not enabled. †

      Dynamic IC_TAR or IC_10BITADDR_MASTER Update
                  The I2C controller supports dynamic updating of the IC_TAR (bits 9:0) and IC_10BITADDR_MASTER (bit 12)
                  bit fields of the IC_TAR register. You can dynamically write to the IC_TAR register provided the following
                  conditions are met: †
                  • The I2C controller is not enabled (IC_ENABLE=0); †
                  • The I2C controller is enabled (IC_ENABLE=1); AND I2C controller is NOT engaged in any Master (TX,
                    RX) operation (IC_STATUS[5]=0); AND I2C controller is enabled to operate in Master mode
                    (IC_CON[0]=1); AND there are no entries in the TX FIFO (IC_STATUS[2]=1) †

      Master Transmit and Master Receive
                  The I2C controller supports switching back and forth between reading and writing dynamically. To
                  transmit data, write the data to be written to the lower byte of the I2C Rx/Tx Data Buffer and Command
                  Register (IC_DATA_CMD). The CMD bit [8] should be written to 0 for I2C write operations. Subsequently, a
                  read command may be issued by writing "don't cares" to the lower byte of the IC_DATA_CMD register, and a
                  1 should be written to the CMD bit.†

      Disabling the I2C Controller
                  The register IC_ENABLE_STATUS is added to allow software to unambiguously determine when the
                  hardware has completely shutdown in response to the IC_ENABLE register being set from 1 to 0. †
                  1. Define a timer interval (ti2c_poll) equal to the 10 times the signaling period for the highest I2C
                     transfer speed used in the system and supported by the I2C controller. For example, if the highest I2C
                     transfer mode is 400 Kbps, then ti2c_poll is 25 us. †
                  2. Define a maximum time-out parameter, MAX_T_POLL_COUNT, such that if any repeated polling
                     operation exceeds this maximum value, an error is reported. †
                  3. Execute a blocking thread/process/function that prevents any further I2C master transactions to be
                     started by software, but allows any pending transfers to be completed.

 I2C Controller                                                                                                Altera Corporation

         Send Feedback
<!-- p.21-20 (pdf 3012) -->
                                                                                                                       cv_5v4
    21-20      DMA Controller Operation                                                                             2020.02.28

                  • This step can be ignored if the I2C controller is programmed to operate as an I2C slave only. †
               4. The variable POLL_COUNT is initialized to zero. †
               5. Set IC_ENABLE to 0. †
               6. Read the IC_ENABLE_STATUS register and test the IC_EN bit (bit 0). Increment POLL_COUNT by one. If
                  POLL_COUNT >= MAX_T_POLL_COUNT, exit with the relevant error code. †
               7. If IC_ENABLE_STATUS[0] is 1, then sleep for ti2c_poll and proceed to the previous step. Otherwise,
                  exit with a relevant success code. †

      DMA Controller Operation
               To enable the DMA controller interface on the I2C controller, you must write the DMA Control Register
               (IC_DMA_CR). Writing a 1 to the TDMAE bit field of IC_DMA_CR register enables the I2C controller transmit
               handshaking interface. Writing a 1 to the RDMAE bit field of the IC_DMA_CR register enables the I2C
               controller receive handshaking interface.†
               The FIFO buffer depth (FIFO_DEPTH) for both the RX and TX buffers in the I2C controller is 64 entries.

               Related Information
               DMA Controller on page 17-1
               For details about the DMA burst length microcode setup, refer to the DMA controller chapter.

      Transmit FIFO Underflow
               During I2C serial transfers, transmit FIFO requests are made to the DMA controller whenever the number
               of entries in the transmit FIFO is less than or equal to the value in DMA Transmit Data Level Register
               (IC_DMA_TDLR), also known as the watermark level. The DMA controller responds by writing a burst of
               data to the transmit FIFO buffer, of length specified as DMA burst length. †
               Note: Data should be fetched from the DMA often enough for the transmit FIFO to perform serial
                     transfers continuously, that is, when the FIFO begins to empty, another DMA request should be
                     triggered. Otherwise, the FIFO will run out of the data (underflow) causing the maser to stall the
                     transfer by holding the SCL line low. To prevent this condition, you must set the watermark level
                     correctly.†

               Related Information
               DMA Controller on page 17-1
               For details about the DMA burst length microcode setup, refer to the DMA controller chapter.

      Transmit Watermark Level
               Consider the example where the assumption is made: †
               DMA burst length = FIFO_DEPTH - IC_DMA_TDLR †
               Here the number of data items to be transferred in a DMA burst is equal to the empty space in the
               transmit FIFO. Consider the following two different watermark level settings: †
               • Case 1: IC_DMA_TDLR = 16: †
                     •   Transmit FIFO watermark level = IC_DMA_TDLR = 16: †
                     •   DMA burst length = FIFO_DEPTH - IC_DMA_TDLR = 48: †
                     •   I2C transmit FIFO_DEPTH = 64: †
                     •   Block transaction size = 240: †



Altera Corporation                                                                                            I2C Controller

                                                                                                           Send Feedback
<!-- p.21-21 (pdf 3013) -->
cv_5v4
2020.02.28                                                                                          Transmit Watermark Level        21-21

      Figure 21-13: Transmit FIFO Watermark Level = 16

                                                                Transmit
                                                               FIFO Buffer
                                          FIFO_DEPTH = 64                        FIFO_DEPTH - IC_DMA_TDLR = 48


                                                                  Empty                             Data In     DMA
                                Transmit FIFO                                    IC_DMA_TDLR = 16             Controller
                               Watermark Level
                                      Data Out                        Full


                  The number of burst transactions needed equals the block size divided by the number of data items per
                  burst:
                  Block transaction size/DMA burst length = 240/48 = 5
                  The number of burst transactions in the DMA block transfer is 5. But the watermark level, IC_DMA_TDLR,
                  is quite low. Therefore, the probability of transmit underflow is high where the I2C serial transmit line
                  needs to transmit data, but there is no data left in the transmit FIFO. This occurs because the DMA has
                  not had time to service the DMA request before the FIFO becomes empty.
                  • Case 2: IC_DMA_TDLR = 48 †
                     •   Transmit FIFO watermark level = IC_DMA_TDLR = 48 †
                     •   DMA burst length = FIFO_DEPTH - IC_DMA_TDLR = 16 †
                     •   I2C transmit FIFO_DEPTH = 64 †
                     •   Block transaction size = 240 †
      Figure 21-14: Transmit FIFO Watermark Level = 48

                                                             Transmit
                                                            FIFO Buffer
                                   FIFO_DEPTH = 64            Empty
                           Transmit FIFO
                                                                             FIFO_DEPTH - IC_DMA_TDLR = 16
                         Watermark Level
                                                                                                      Data In        DMA
                                                               Full                                                Controller
                               Data Out                                      IC_DMA_TDLR = 48



                  Number of burst transactions in block: †
                  Block transaction size/DMA burst length = 240/16 = 15 †
                  In this block transfer, there are 15 destination burst transactions in a DMA block transfer. But the
                  watermark level, IC_DMA_TDLR, is high. Therefore, the probability of I2C transmit underflow is low because
                  the DMA controller has plenty of time to service the destination burst transaction request before the I2C
                  transmit FIFO becomes empty. †


 I2C Controller                                                                                                            Altera Corporation

         Send Feedback
<!-- p.21-22 (pdf 3014) -->
                                                                                                                            cv_5v4
    21-22      Transmit FIFO Overflow                                                                                    2020.02.28

               Thus, the second case has a lower probability of underflow at the expense of more burst transactions per
               block. This provides a potentially greater amount of bursts per block and worse bus utilization than the
               former case. †
               Therefore, the goal in choosing a watermark level is to minimize the number of transactions per block,
               while at the same time keeping the probability of an underflow condition to an acceptable level. In
               practice, this is a function of the ratio of the rate at which the I2C transmits data to the rate at which the
               DMA can respond to destination burst requests. †

      Transmit FIFO Overflow
               Setting the DMA burst length to a value greater than the watermark level that triggers the DMA request
               might cause overflow when there is not enough space in the transmit FIFO to service the destination burst
               request. Therefore, the following equation must be adhered to in order to avoid overflow: †
               DMA burst length <= FIFO_DEPTH - IC_DMA_TDLR
               In case 2: IC_DMA_TDLR = 48, the amount of space in the transmit FIFO at the time of the burst request is
               made is equal to the DMA burst length. Thus, the transmit FIFO may be full, but not overflowed, at the
               completion of the burst transaction. †
               Therefore, for optimal operation, DMA burst length should be set at the FIFO level that triggers a transmit
               DMA request; that is: †
               DMA burst length = FIFO_DEPTH - IC_DMA_TDLR
               Adhering to this equation reduces the number of DMA bursts needed for block transfer, and this in turn
               improves bus utilization. †
               The transmit FIFO will not be full at the end of a DMA burst transfer if the I2C controller has successfully
               transmitted one data item or more on the I2C serial transmit line during the transfer. †

      Receive FIFO Overflow
               During I2C serial transfers, receive FIFO requests are made to the DMA whenever the number of entries
               in the receive FIFO is at or above the DMA Receive Data Level Register, that is IC_DMA_RDLR + 1. This is
               known as the watermark level. The DMA responds by fetching a burst of data from the receive FIFO. †
               Data should be fetched by the DMA often enough for the receive FIFO to accept serial transfers continu‐
               ously, that is, when the FIFO begins to fill, another DMA transfer is requested. Otherwise the FIFO will fill
               with data (overflow). To prevent this condition, the user must set the watermark level correctly. †

      Receive Watermark Level
               Similar to choosing the transmit watermark level described earlier, the receive watermark level,
               IC_DMA_RDLR + 1, should be set to minimize the probability of overflow, as shown in the Receive FIFO
               Buffer diagram. It is a trade off between the number of DMA burst transactions required per block versus
               the probability of an overflow occurring. †

      Receive FIFO Underflow
               Setting the source transaction burst length greater than the watermark level can cause underflow where
               there is not enough data to service the source burst request. Therefore, the following equation must be
               adhered to avoid underflow: †
               DMA burst length = IC_DMA_RDLR + 1


Altera Corporation                                                                                                 I2C Controller

                                                                                                                Send Feedback
<!-- p.21-23 (pdf 3015) -->
cv_5v4
2020.02.28                                                           I2C Controller Address Map and Register Definitions    21-23

                  If the number of data items in the receive FIFO is equal to the source burst length at the time of the burst
                  request is made, the receive FIFO may be emptied, but not underflowed, at the completion of the burst
                  transaction. For optimal operation, DMA burst length should be set at the watermark level, IC_DMA_RDLR
                  + 1. †
                  Adhering to this equation reduces the number of DMA bursts in a block transfer, which in turn can avoid
                  underflow and improve bus utilization. †
                  Note: The receive FIFO will not be empty at the end of the source burst transaction if the I2C controller
                        has successfully received one data item or more on the I2C serial receive line during the burst. †
      Figure 21-15: Receive FIFO Buffer

                                                            Receive
                                                          FIFO Buffer

                                                             Empty
                                  Transmit FIFO                                          Data Out     DMA
                                 Watermark Level                                                    Controller
                                                                            IC_DMA_RDLR + 1
                                                              Full
                                         Data In




      I2C Controller Address Map and Register Definitions
                  The address map and register definitions for the HPS-FPGA bridges consist of the following regions:
                  •   I2C Module 0
                  •   I2C Module 1
                  •   I2C Module 2
                  •   I2C Module 3
                  Related Information
                  • Introduction to the Hard Processor System on page 2-1
                    For more information, refer to Introduction to the Hard Processor System chapter.
                  • https://www.intel.com/content/www/us/en/programmable/hps/cyclone-v/hps.html

      I2C Module Address Map
                  Registers in the I2C module


                              Module Instance                                                 Base Address
             i2c0                                                       0xFFC04000

             i2c1                                                       0xFFC05000

             i2c2                                                       0xFFC06000

             i2c3                                                       0xFFC07000


 I2C Controller                                                                                                    Altera Corporation

         Send Feedback
<!-- p.21-24 (pdf 3016) -->
                                                                                                                  cv_5v4
    21-24      I2C Module Address Map                                                                          2020.02.28

            I2C Module

                     Register           Offset   Width Acces   Reset Value                Description
                                                         s
            ic_con on page 21-26         0x0      32    RW        0x7D       Control Register
            ic_tar on page 21-28         0x4      32    RW      0x1055       Target Address Register
            ic_sar on page 21-30         0x8      32    RW        0x55       Slave Address Register
            ic_data_cmd on page         0x10      32    RW        0x0        Tx Rx Data and Command
            21-31                                                            Register
            ic_ss_scl_hcnt on           0x14      32    RW       0x190       Std Spd Clock SCL HCNT
            page 21-33                                                       Register
            ic_ss_scl_lcnt on           0x18      32    RW       0x1D6       Std Spd Clock SCL LCNT Register
            page 21-34

            ic_fs_scl_hcnt on           0x1C      32    RW        0x3C       Fast Spd Clock SCL HCNT
            page 21-35                                                       Register
            ic_fs_scl_lcnt on           0x20      32    RW        0x82       Fast Spd Clock SCL LCNT
            page 21-36                                                       Register
            ic_intr_stat on page        0x2C      32    RO        0x0        Interrupt Status Register
            21-37

            ic_intr_mask on page        0x30      32    RW       0x8FF       Interrupt Mask Register
            21-40

            ic_raw_intr_stat on         0x34      32    RO        0x0        Raw Interrupt Status Register
            page 21-43

            ic_rx_tl on page 21-        0x38      32    RW        0x0        Receive FIFO Threshold Register
            45

            ic_tx_tl on page 21-        0x3C      32    RW        0x0        Transmit FIFO Threshold Level
            46                                                               Register
            ic_clr_intr on page         0x40      32    RO        0x0        Combined and Individual
            21-47                                                            Interrupt Register
            ic_clr_rx_under on          0x44      32    RO        0x0        Rx Under Interrupt Register
            page 21-48

            ic_clr_rx_over on           0x48      32    RO        0x0        RX Over Interrupt Register
            page 21-49

            ic_clr_tx_over on           0x4C      32    RO        0x0        TX Over Interrupt Register
            page 21-49

            ic_clr_rd_req on page       0x50      32    RO        0x0        Interrupt Read Request Register
            21-50

            ic_clr_tx_abrt on           0x54      32    RO        0x0        Tx Abort Interrupt Register
            page 21-51

            ic_clr_rx_done on           0x58      32    RO        0x0        Rx Done Interrupt Register
            page 21-52




Altera Corporation                                                                                       I2C Controller

                                                                                                      Send Feedback
<!-- p.21-25 (pdf 3017) -->
cv_5v4
2020.02.28                                                                    I2C Module Address Map        21-25

                   Register          Offset   Width Acces   Reset Value                Description
                                                      s
             ic_clr_activity on      0x5C      32    RO        0x0        Activity Interrupt Register
             page 21-53

             ic_clr_stop_det on      0x60      32    RO        0x0        Stop Detect Interrupt Register
             page 21-53

             ic_clr_start_det on     0x64      32    RO        0x0        Start Detect Interrupt Register
             page 21-54

             ic_clr_gen_call on      0x68      32    RO        0x0        GEN CALL Interrupt Register
             page 21-55

             ic_enable on page 21-   0x6C      32    RW        0x0        Enable Register
             56

             ic_status on page 21-   0x70      32    RO        0x6        Status Register
             57

             ic_txflr on page 21-    0x74      32    RO        0x0        Transmit FIFO Level Register
             59

             ic_rxflr on page 21-    0x78      32    RO        0x0        Receive FIFO Level Register
             60

             ic_sda_hold on page     0x7C      32    RW        0x1        SDA Hold Register
             21-61

             ic_tx_abrt_source on    0x80      32    RW        0x0        Transmit Abort Source Register
             page 21-62

             ic_slv_data_nack_only   0x84      32    RW        0x0        Generate Slave Data NACK
             on page 21-65

             ic_dma_cr on page 21-   0x88      32    RW        0x0        DMA Control
             66

             ic_dma_tdlr on page     0x8C      32    RW        0x0        DMA Transmit Data Level
             21-67

             ic_dma_rdlr on page     0x90      32    RW        0x0        Receive Data Level
             21-68

             ic_sda_setup on page    0x94      32    RW        0x64       SDA Setup Register
             21-69

             ic_ack_general_call     0x98      32    RW        0x1        ACK General Call
             on page 21-70

             ic_enable_status on     0x9C      32    RO        0x0        Enable Status Register
             page 21-71

             ic_fs_spklen on page    0xA0      32    RW        0x2        SS and FS Spike Suppression Limit
             21-73                                                        Register
             ic_comp_param_1 on      0xF4      32    RO     0x3F3FEA      Component Parameter Register 1
             page 21-73

             ic_comp_version on      0xF8      32    RO     0x3132302A    Component Version Register
             page 21-75


 I2C Controller                                                                                    Altera Corporation

         Send Feedback
<!-- p.21-26 (pdf 3018) -->
                                                                                                                                             cv_5v4
    21-26        ic_con                                                                                                                   2020.02.28

                     Register                  Offset    Width Acces           Reset Value                      Description
                                                                 s
            ic_comp_type on page               0xFC        32      RO          0x44570140         Component Type Register
            21-76


      ic_con
                 This register can be written only when the I2C is disabled, which corresponds to the Bit [0] of the Enable
                 Register being set to 0. Writes at other times have no effect.


                      Module Instance                           Base Address                              Register Address
            i2c0                                         0xFFC04000                      0xFFC04000

            i2c1                                         0xFFC05000                      0xFFC05000

            i2c2                                         0xFFC06000                      0xFFC06000

            i2c3                                         0xFFC07000                      0xFFC07000


                 Offset: 0x0
                 Access: RW
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.

                                                                  Bit Fields

            31       30        29   28    27        26     25     24      23       22        21      20    19       18      17             16

                                                                  Reserved

            15       14        13   12    11        10     9      8        7        6        5        4     3       2           1           0

                                     Reserved                                      ic_   ic_   ic_   ic_                speed           master_
                                                                                  slave resta 10bit 10bit                                mode
                                                                                                                     RW 0x2
                                                                                     _  rt_en addr_ addr_
                                                                                                                                        RW 0x1
                                                                                  disab       maste slave
                                                                                          RW
                                                                                    le           r
                                                                                         0x1          RW
                                                                                    RW          RW   0x1
                                                                                   0x1         0x1




Altera Corporation                                                                                                                  I2C Controller

                                                                                                                            Send Feedback
<!-- p.21-27 (pdf 3019) -->
cv_5v4
2020.02.28                                                                                            ic_con     21-27

             ic_con Fields

             Bit             Name                               Description                           Access    Reset
             6     ic_slave_disable      This bit controls whether I2C has its slave disabled.         RW        0x1
                                         The slave will be disabled, after reset. NOTE: Software
                                         should ensure that if this bit is written with 0, then bit
                                         [0] of this register should also be written with a 0.

                                                Value                    Description
                                         0x1                 slave disable
                                         0x0                 slave enable

             5     ic_restart_en         Determines whether RESTART conditions may be                  RW        0x1
                                         sent when acting as a master. Some older slaves do
                                         not support handling RESTART conditions; however,
                                         RESTART conditions are used in several I2C
                                         operations. When RESTART is disabled, the master is
                                         prohibited from performing the following functions -
                                         Changing direction within a transfer (split), - Sending
                                         a START BYTE, - High-speed mode operation, -
                                         Combined format transfers in 7-bit addressing
                                         modes, - Read operation with a 10-bit address, -
                                         Sending multiple bytes per transfer, By replacing
                                         RESTART condition followed by a STOP and a
                                         subsequent START condition, split operations are
                                         broken down into multiple I2C transfers. If the above
                                         operations are performed, it will result in setting bit
                                         [6](tx_abort) of the Raw Interrupt Status Register.

                                            Value                     Description
                                         0x0            restart master disable
                                         0x1            restart master enable

             4     ic_10bitaddr_master   This bit controls whether the I2C starts its transfers in     RW        0x1
                                         7-or 10-bit addressing mode when acting as a master.

                                               Value                   Description
                                         0x0              7-bit addressing
                                         0x1              10-bit addressing




 I2C Controller                                                                                         Altera Corporation

         Send Feedback
<!-- p.21-28 (pdf 3020) -->
                                                                                                                                   cv_5v4
    21-28         ic_tar                                                                                                        2020.02.28

            Bit                Name                                        Description                           Access       Reset
            3        ic_10bitaddr_slave           When acting as a slave, this bit controls whether the            RW           0x1
                                                  I2C responds to 7- or 10-bit addresses. In 7-bit
                                                  addressing, only the lower 7 bits of the Slave Address
                                                  Register are compared. The I2C responds will only
                                                  respond to 10-bit addressing transfers that match the
                                                  full 10 bits of the Slave Address register.

                                                         Value                    Description
                                                   0x0               7-bit addressing
                                                   0x1               10-bit addressing

            2:1      speed                        These bits control at which speed the I2C operates, its          RW           0x2
                                                  setting is relevant only if one is operating the I2C in
                                                  master mode. Hardware protects against illegal values
                                                  being programmed by software. This field should be
                                                  programmed only with standard or fast speed.

                                                     Value                      Description
                                                   0x1           standard mode (100 kbit/s)
                                                   0x2           fast mode (400 kbit/s)

            0        master_mode                  This bit controls whether the i2c master is enabled.             RW           0x1
                                                  NOTE: Software should ensure that if this bit is
                                                  written with '1', then bit 6 should also be written with
                                                  a '1'.

                                                         Value                     Description
                                                   0x0                master disabled
                                                   0x1                master enabled



      ic_tar
                  This register can be written to only when the ic_enable register is set to 0. This register is 13 bits wide. All
                  bits can be dynamically updated as long as any set of the following conditions are true, (Enable Register bit
                  0 is set to 0) or (Enable Register bit 0 is set to 1 AND (I2C is NOT engaged in any Master [tx, rx] operation
                  [ic_status register mst_activity bit 5 is set to 0]) AND (I2C is enabled to operate in Master mode[ic_con
                  bit[0] is set to one]) AND (there are NO entries in the TX FIFO Register [IC_STATUS bit [2] is set to 1])


                       Module Instance                           Base Address                          Register Address
            i2c0                                         0xFFC04000                       0xFFC04004

            i2c1                                         0xFFC05000                       0xFFC05004

            i2c2                                         0xFFC06000                       0xFFC06004

            i2c3                                         0xFFC07000                       0xFFC07004



Altera Corporation                                                                                                        I2C Controller

                                                                                                                     Send Feedback
<!-- p.21-29 (pdf 3021) -->
cv_5v4
2020.02.28                                                                                                            ic_tar    21-29

                   Offset: 0x4
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                    Bit Fields

             31         30       29      28    27    26      25    24       23     22      21      20     19    18         17     16

                                                                   Reserved

             15         14       13      12    11    10       9     8        7      6      5        4     3     2          1      0

                   Reserved              ic_ speci gc_                                          ic_tar
                                        10bit  al   or_
                                                                                                RW 0x55
                                        addr_      start
                                               RW
                                        maste
                                              0x0    RW
                                           r
                                                    0x0
                                          RW
                                         0x1



             ic_tar Fields

             Bit                      Name                                   Description                             Access     Reset
             12       ic_10bitaddr_master           This bit controls whether the i2c starts its transfers in         RW         0x1
                                                    7-bit or 10-bit addressing mode when acting as a
                                                    master.

                                                          Value                    Description
                                                     0x0          Master Address, 7bit
                                                     0x1          Master Address, 10bit

             11       special                       This bit indicates whether software performs a                    RW         0x0
                                                    General Call or START BYTE command.

                                                     Value                       Description
                                                     0x0     Ignore bit 10 gc_or_start and use ic_tar
                                                             normally
                                                     0x1     Perform special I2C command as specified in
                                                             gc_or_start




 I2C Controller                                                                                                        Altera Corporation

         Send Feedback
<!-- p.21-30 (pdf 3022) -->
                                                                                                                              cv_5v4
    21-30         ic_sar                                                                                                   2020.02.28

            Bit                 Name                                   Description                          Access       Reset
            10       gc_or_start                If bit 11 (SPECIAL) of this Register is set to 1, then        RW           0x0
                                                this bit indicates whether a General Call or START
                                                byte command is to be performed by the I2C or
                                                General Call Address after issuing a General Call,
                                                only writes may be performed. Attempting to issue a
                                                read command results in setting bit 6 (TX_ABRT) of
                                                the Raw Interrupt_Status register. The I2C remains in
                                                General Call mode until the special bit value (bit 11)
                                                is cleared.

                                                       Value                    Description
                                                0x0                  General Call
                                                0x1                  START Byte

            9:0      ic_tar                     This is the target address for any master transaction.        RW          0x55
                                                When transmitting a General Call, these bits are
                                                ignored. To generate a START BYTE, the CPU needs
                                                to write only once into these bits. If the ic_tar and ic_
                                                sar are the same, loopback exists but the FIFOs are
                                                shared between master and slave, so full loopback is
                                                not feasible. Only one direction loopback mode is
                                                supported (simplex), not duplex. A master cannot
                                                transmit to itself; it can transmit to only a slave.


      ic_sar
                  Holds Address of Slave


                       Module Instance                         Base Address                       Register Address
            i2c0                                      0xFFC04000                     0xFFC04008

            i2c1                                      0xFFC05000                     0xFFC05008

            i2c2                                      0xFFC06000                     0xFFC06008

            i2c3                                      0xFFC07000                     0xFFC07008


                  Offset: 0x8
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.




Altera Corporation                                                                                                   I2C Controller

                                                                                                                Send Feedback
<!-- p.21-31 (pdf 3023) -->
cv_5v4
2020.02.28                                                                                                   ic_data_cmd       21-31

                                                                 Bit Fields

             31        30       29      28   27    26     25     24      23     22      21      20      19     18         17     16

                                                                 Reserved

             15        14       13      12   11    10     9      8        7     6        5       4       3     2          1      0

                             Reserved                                                        ic_sar
                                                                                             RW 0x55



             ic_sar Fields

             Bit                     Name                                 Description                               Access     Reset
             9:0      ic_sar                      The Slave Address register holds the slave address                 RW        0x55
                                                  when the I2C is operating as a slave. For 7-bit
                                                  addressing, only Field Bits [6:0] of the Slave Address
                                                  Register are used. This register can be written only
                                                  when the I2C interface is disabled, which corresponds
                                                  to field bit 0 of the Enable Register being set to 0.
                                                  Writes at other times have no effect. Note, the default
                                                  values cannot be any of the reserved address
                                                  locations: that is, 0x00 to 0x07, or 0x78 to 0x7f. The
                                                  correct operation of the device is not guaranteed if
                                                  you program the Slave Address Register or Target
                                                  Address Register to a reserved value.


      ic_data_cmd
                   This is the register the CPU writes to when filling the TX FIFO. Reading from this register returns bytes
                   from RX FIFO.


                        Module Instance                        Base Address                            Register Address
             i2c0                                       0xFFC04000                      0xFFC04010

             i2c1                                       0xFFC05000                      0xFFC05010

             i2c2                                       0xFFC06000                      0xFFC06010

             i2c3                                       0xFFC07000                      0xFFC07010


                   Offset: 0x10
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.




 I2C Controller                                                                                                       Altera Corporation

         Send Feedback
<!-- p.21-32 (pdf 3024) -->
                                                                                                                                      cv_5v4
    21-32         ic_data_cmd                                                                                                      2020.02.28

                                                                  Bit Fields

            31        30    29      28   27    26       25       24       23     22      21    20      19    18         17          16

                                                                  Reserved

            15        14    13      12   11    10        9        8        7     6       5     4       3     2          1            0

                       Reserved               resta    stop      cmd                                 dat
                                                rt
                                                         WO       WO                                RW 0x0
                                                WO      0x0      0x0
                                               0x0



            ic_data_cmd Fields

            Bit                  Name                                      Description                            Access         Reset
            10       restart                   This bit controls whether a RESTART is issued before                WO              0x0
                                               the byte is sent or received. 1 = A RESTART is issued
                                               before the data is sent/received (according to the
                                               value of CMD), regardless of whether or not the
                                               transfer direction is changing from the previous
                                               command. 0 = A RESTART is issued only if the
                                               transfer direction is changing from the previous
                                               command.

                                                Value                          Description
                                               0x1           Issue Restart
                                               0x0           Issue Restart On Direction Change

            9        stop                      This bit controls whether a STOP is issued after the                WO              0x0
                                               byte is sent or received. 1 = STOP is issued after this
                                               byte, regardless of whether or not the Tx FIFO is
                                               empty. If the Tx FIFO is not empty, the master
                                               immediately tries to start a new transfer by issuing a
                                               START and arbitrating for the bus. 0 = STOP is not
                                               issued after this byte, regardless of whether or not the
                                               Tx FIFO is empty. If the Tx FIFO is not empty, the
                                               master continues the current transfer by sending/
                                               receiving data bytes according to the value of the
                                               CMD bit. If the Tx FIFO is empty, the master holds
                                               the SCL line low and stalls the bus until a new
                                               command is available in the Tx FIFO.

                                                      Value                      Description
                                               0x1                Issue Stop
                                               0x0                Do Not Issue Stop




Altera Corporation                                                                                                           I2C Controller

                                                                                                                     Send Feedback
<!-- p.21-33 (pdf 3025) -->
cv_5v4
2020.02.28                                                                                               ic_ss_scl_hcnt    21-33

             Bit                  Name                                  Description                            Access     Reset
             8       cmd                          This bit controls whether a read or a write is                 WO        0x0
                                                  performed. This bit does not control the direction
                                                  when the I2C acts as a slave. It controls only the
                                                  direction when it acts as a master. When a command
                                                  is entered in the TX FIFO, this bit distinguishes the
                                                  write and read commands. In slave-receiver mode,
                                                  this bit is a 'don't care' because writes to this register
                                                  are not required. In slave-transmitter mode, a '0'
                                                  indicates that the CPU data is to be transmitted.
                                                  When programming this bit, you should remember
                                                  the following: attempting to perform a read operation
                                                  after a General Call command has been sent results in
                                                  a tx_abrt interrupt (bit 6 of the Raw Intr Status
                                                  Register), unless bit 11 special in the Target Address
                                                  Register has been cleared. If a '1' is written to this bit
                                                  after receiving a RD_REQ interrupt, then a tx_abrt
                                                  interrupt occurs. NOTE: It is possible that while
                                                  attempting a master I2C read transfer on I2C, a RD_
                                                  REQ interrupt may have occurred simultaneously due
                                                  to a remote I2C master addressing I2C. In this type of
                                                  scenario, I2C ignores the Data Cmd write, generates a
                                                  tx_abrt interrupt, and waits to service the RD_REQ
                                                  interrupt.

                                                        Value                     Description
                                                  0x1                Master Read
                                                  0x0                Master Write

             7:0     dat                          This Field contains the data to be transmitted or              RW        0x0
                                                  received on the I2C bus. If you are writing to these
                                                  bits and want to perform a read, bits 7:0 (dat) are
                                                  ignored by the I2C. However, when you read from
                                                  this register, these bits return the value of data
                                                  received on the I2C interface.


      ic_ss_scl_hcnt
                   This register sets the SCL clock high-period count for standard speed.


                        Module Instance                         Base Address                       Register Address
             i2c0                                       0xFFC04000                    0xFFC04014

             i2c1                                       0xFFC05000                    0xFFC05014

             i2c2                                       0xFFC06000                    0xFFC06014

             i2c3                                       0xFFC07000                    0xFFC07014


                   Offset: 0x14

 I2C Controller                                                                                                   Altera Corporation

         Send Feedback
<!-- p.21-34 (pdf 3026) -->
                                                                                                                                     cv_5v4
    21-34         ic_ss_scl_lcnt                                                                                                  2020.02.28

                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                Bit Fields

            31         30      29      28   27   26     25     24       23     22      21    20      19     18         17          16

                                                               Reserved

            15         14      13      12   11   10      9      8        7     6        5    4        3     2          1            0

                                                             ic_ss_scl_hcnt
                                                                RW 0x190



            ic_ss_scl_hcnt Fields

            Bit                     Name                                 Description                             Access         Reset
         15:0        ic_ss_scl_hcnt              This register must be set before any I2C bus transac‐            RW            0x190
                                                 tion can take place to ensure proper I/O timing. This
                                                 field sets the SCL clock high-period count for
                                                 standard speed. This register can be written only
                                                 when the I2C interface is disabled which corresponds
                                                 to the Enable Register being set to 0. Writes at other
                                                 times have no effect. The minimum valid value is 6;
                                                 hardware prevents values less than this being written,
                                                 and if attempted results in 6 being set. It is readable
                                                 and writeable. NOTE: This register must not be
                                                 programmed to a value higher than 65525, because
                                                 I2C uses a 16-bit counter to flag an I2C bus idle
                                                 condition when this counter reaches a value of IC_
                                                 SS_SCL_HCNT + 10.


      ic_ss_scl_lcnt
                  This register sets the SCL clock low-period count for standard speed


                       Module Instance                       Base Address                           Register Address
            i2c0                                      0xFFC04000                       0xFFC04018

            i2c1                                      0xFFC05000                       0xFFC05018

            i2c2                                      0xFFC06000                       0xFFC06018

            i2c3                                      0xFFC07000                       0xFFC07018


                  Offset: 0x18
                  Access: RW



Altera Corporation                                                                                                          I2C Controller

                                                                                                                    Send Feedback
<!-- p.21-35 (pdf 3027) -->
cv_5v4
2020.02.28                                                                                                  ic_fs_scl_hcnt     21-35

                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30       29      28   27    26     25     24       23     22      21    20      19      18         17     16

                                                                 Reserved

             15        14       13      12   11    10     9       8        7     6        5    4        3       2         1      0

                                                               ic_ss_scl_lcnt
                                                                  RW 0x1D6



             ic_ss_scl_lcnt Fields

             Bit                     Name                                  Description                              Access     Reset
         15:0         ic_ss_scl_lcnt              This register must be set before any I2C bus transac‐              RW        0x1D6
                                                  tion can take place to ensure proper I/O timing. This
                                                  field sets the SCL clock low period count for standard
                                                  speed. This register can be written only when the I2C
                                                  interface is disabled which corresponds to the Enable
                                                  Register register being set to 0. Writes at other times
                                                  have no effect. The minimum valid value is 8;
                                                  hardware prevents values less than this from being
                                                  written, and if attempted, results in 8 being set.


      ic_fs_scl_hcnt
                   This register sets the SCL clock high-period count for fast speed


                        Module Instance                        Base Address                           Register Address
             i2c0                                       0xFFC04000                       0xFFC0401C

             i2c1                                       0xFFC05000                       0xFFC0501C

             i2c2                                       0xFFC06000                       0xFFC0601C

             i2c3                                       0xFFC07000                       0xFFC0701C


                   Offset: 0x1C
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.




 I2C Controller                                                                                                       Altera Corporation

         Send Feedback
<!-- p.21-36 (pdf 3028) -->
                                                                                                                                     cv_5v4
    21-36         ic_fs_scl_lcnt                                                                                                  2020.02.28

                                                                Bit Fields

            31         30      29      28   27   26     25     24       23     22      21    20      19     18         17          16

                                                               Reserved

            15         14      13      12   11   10      9      8        7     6        5    4        3     2          1            0

                                                             ic_fs_scl_hcnt
                                                                RW 0x3C



            ic_fs_scl_hcnt Fields

            Bit                     Name                                 Description                             Access         Reset
         15:0        ic_fs_scl_hcnt              This register must be set before any I2C bus transac‐            RW             0x3C
                                                 tion can take place to ensure proper I/O timing. This
                                                 register sets the SCL clock high-period count for fast
                                                 speed. It is used in high-speed mode to send the
                                                 Master Code and START BYTE or General CALL.
                                                 This register goes away and becomes read-only
                                                 returning 0s if in Standard Speed Mode. This register
                                                 can be written only when the I2C interface is
                                                 disabled, which corresponds to the Enable Register
                                                 being set to 0. Writes at other times have no effect.
                                                 The minimum valid value is 6; hardware prevents
                                                 values less than this from being written, and if
                                                 attempted results in 6 being set.


      ic_fs_scl_lcnt
                  This register sets the SCL clock low period count


                       Module Instance                       Base Address                           Register Address
            i2c0                                      0xFFC04000                       0xFFC04020

            i2c1                                      0xFFC05000                       0xFFC05020

            i2c2                                      0xFFC06000                       0xFFC06020

            i2c3                                      0xFFC07000                       0xFFC07020


                  Offset: 0x20
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.




Altera Corporation                                                                                                          I2C Controller

                                                                                                                    Send Feedback
<!-- p.21-37 (pdf 3029) -->
cv_5v4
2020.02.28                                                                                                   ic_intr_stat     21-37

                                                                  Bit Fields

             31        30       29      28   27    26     25     24       23     22      21    20      19     18         17     16

                                                                 Reserved

             15        14       13      12   11    10     9       8        7     6        5    4        3     2          1      0

                                                               ic_fs_scl_lcnt
                                                                  RW 0x82



             ic_fs_scl_lcnt Fields

             Bit                     Name                                  Description                             Access     Reset
         15:0         ic_fs_scl_lcnt              This register must be set before any I2C bus transac‐             RW        0x82
                                                  tion can take place to ensure proper I/O timing. This
                                                  field sets the SCL clock low period count for fast
                                                  speed. It is used in high-speed mode to send the
                                                  Master Code and START BYTE or General CALL.
                                                  This register can be written only when the I2C
                                                  interface is disabled, which corresponds to the Enable
                                                  Register being set to 0. Writes at other times have no
                                                  effect.The minimum valid value is 8; hardware
                                                  prevents values less than this being written, and if
                                                  attempted results in 8 being set.


      ic_intr_stat
                   Each bit in this register has a corresponding mask bit in the Interrupt Mask Register. These bits are cleared
                   by reading the matching Interrupt Clear Register. The unmasked raw versions of these bits are available in
                   the Raw Interrupt Status Register.


                        Module Instance                        Base Address                           Register Address
             i2c0                                       0xFFC04000                       0xFFC0402C

             i2c1                                       0xFFC05000                       0xFFC0502C

             i2c2                                       0xFFC06000                       0xFFC0602C

             i2c3                                       0xFFC07000                       0xFFC0702C


                   Offset: 0x2C
                   Access: RO
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.




 I2C Controller                                                                                                      Altera Corporation

         Send Feedback
<!-- p.21-38 (pdf 3030) -->
                                                                                                                                             cv_5v4
    21-38         ic_intr_stat                                                                                                            2020.02.28

                                                                      Bit Fields

            31         30        29      28    27     26      25     24       23     22      21    20     19        18         17          16

                                                                     Reserved

            15         14        13      12    11     10      9       8        7     6       5     4       3        2          1            0

                    Reserved                   r_       r_   r_    r_  r_rx_ r_tx_ r_rd_ r_tx_ r_tx_ r_rx_ r_rx_                         r_rx_
                                              gen_   start stop_ activ done abrt    req empty over full over                             under
                                              call    _det  det   ity
                                                                         RO    RO    RO    RO    RO    RO    RO                         RO 0x0
                                               RO       RO   RO    RO   0x0   0x0   0x0   0x0   0x0   0x0   0x0
                                              0x0      0x0  0x0   0x0



            ic_intr_stat Fields

            Bit                       Name                                     Description                               Access         Reset
            11       r_gen_call                       Set only when a General Call address is received and                RO              0x0
                                                      it is acknowledged. It stays set until it is cleared either
                                                      by disabling I2C or when the CPU reads bit 0 of the
                                                      ic_clr_gen_call register. I2C stores the received data
                                                      in the Rx buffer.

            10       r_start_det                      Indicates whether a START or RESTART condition                      RO              0x0
                                                      has occurred on the I2C interface regardless of
                                                      whether I2C is operating in slave or master mode.

            9        r_stop_det                       Indicates whether a STOP condition has occurred on                  RO              0x0
                                                      the I2C interface regardless of whether I2C is
                                                      operating in slave or master mode.

            8        r_activity                       This bit captures I2C activity and stays set until it is            RO              0x0
                                                      cleared. There are four ways to clear it: - Disabling the
                                                      I2C - Reading the ic_clr_activity register - Reading
                                                      the ic_clr_intr register - I2C reset Once this bit is set,
                                                      it stays set unless one of the four methods is used to
                                                      clear it. Even if the I2C module is idle, this bit
                                                      remains set until cleared, indicating that there was
                                                      activity on the bus.

            7        r_rx_done                        When the I2C is acting as a slave-transmitter, this bit             RO              0x0
                                                      is set to 1, if the master does not acknowledge a
                                                      transmitted byte. This occurs on the last byte of the
                                                      transmission, indicating that the transmission is
                                                      done.




Altera Corporation                                                                                                                  I2C Controller

                                                                                                                            Send Feedback
<!-- p.21-39 (pdf 3031) -->
cv_5v4
2020.02.28                                                                                       ic_intr_stat    21-39

             Bit              Name                          Description                             Access      Reset
             6     r_tx_abrt         This bit indicates if I2C, as an I2C transmitter, is              RO        0x0
                                     unable to complete the intended actions on the
                                     contents of the transmit FIFO. This situation can
                                     occur both as an I2C master or an I2C slave, and is
                                     referred to as a 'transmit abort'.When this bit is set to
                                     1, the ic_tx_abrt_source register indicates the reason
                                     why the transmit abort takes places. NOTE: The I2C
                                     flushes/resets/empties the TX FIFO whenever this bit
                                     is set. The TX FIFO remains in this flushed state until
                                     the register ic_clr_tx_abrt is read. Once this read is
                                     performed, the TX FIFO is then ready to accept more
                                     data bytes from the APB interface.

             5     r_rd_req          This bit is set to 1 when i2c is acting as a slave and            RO        0x0
                                     another I2C master is attempting to read data from
                                     I2C. The I2C holds the I2C bus in a wait state
                                     (SCL=0) until this interrupt is serviced, which means
                                     that the slave has been addressed by a remote master
                                     that is asking for data to be transferred. The processor
                                     must respond to this interrupt and then write the
                                     requested data to the IC_DATA_CMD register. This
                                     bit is set to 0 just after the processor reads the ic_clr_
                                     rd_req register.

             4     r_tx_empty        This bit is set to 1 when the transmit buffer is at or            RO        0x0
                                     below the threshold value set in the ic_tx_tl register. It
                                     is automatically cleared by hardware when the buffer
                                     level goes above the threshold. When the ic_enable bit
                                     0 is 0, the TX FIFO is flushed and held in reset. There
                                     the TX FIFO looks like it has no data within it, so this
                                     bit is set to 1, provided there is activity in the master
                                     or slave state machines. When there is no longer
                                     activity, this bit is set to 0.

             3     r_tx_over         Set during transmit if the transmit buffer is filled to 64        RO        0x0
                                     and the processor attempts to issue another I2C
                                     command by writing to the Data and Command
                                     Register. When the module is disabled, this bit keeps
                                     its level until the master or slave state machines goes
                                     into idle, then interrupt is cleared.

             2     r_rx_full         Set when the receive buffer reaches or goes above the             RO        0x0
                                     Receive FIFO Threshold Value(rx_tl). It is automati‐
                                     cally cleared by hardware when buffer level goes
                                     below the threshold. If the module is disabled, Bit [0]
                                     of the Enable Register set to 0, the RX FIFO is flushed
                                     and held in reset; therefore the RX FIFO is not full. So
                                     this bit is cleared once the Enable Register Bit 0 is
                                     programmed with a 0, regardless of the activity that
                                     continues.


 I2C Controller                                                                                         Altera Corporation

         Send Feedback
<!-- p.21-40 (pdf 3032) -->
                                                                                                                                          cv_5v4
    21-40         ic_intr_mask                                                                                                         2020.02.28

            Bit                     Name                                     Description                              Access         Reset
            1        r_rx_over                      Set if the receive buffer is completely filled to 64 and           RO              0x0
                                                    an additional byte is received from an external I2C
                                                    device. The I2C acknowledges this, but any data bytes
                                                    received after the FIFO is full are lost. If the module is
                                                    disabled, Enable Register bit[0] is set to 0 this bit
                                                    keeps its level until the master or slave state machines
                                                    go into idle, then this interrupt is cleared.

            0        r_rx_under                    Set if the processor attempts to read the receive buffer            RO              0x0
                                                   when it is empty by reading from the Tx Rx Data and
                                                   Command Register. If the module is disabled, Enable
                                                   Register is set to 0, this bit keeps its level until the
                                                   master or slave state machines go into idle, then this
                                                   interrupt is cleared.


      ic_intr_mask
                  These bits mask their corresponding interrupt status bits.


                       Module Instance                          Base Address                            Register Address
            i2c0                                         0xFFC04000                        0xFFC04030

            i2c1                                         0xFFC05000                        0xFFC05030

            i2c2                                         0xFFC06000                        0xFFC06030

            i2c3                                         0xFFC07000                        0xFFC07030


                  Offset: 0x30
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                    Bit Fields

            31        30       29      28    27     26     25      24       23     22      21    20      19      18         17          16

                                                                   Reserved

            15        14       13      12    11     10      9      8         7     6        5    4        3      2          1            0

                    Reserved                 m_       m_   m_    m_  m_rx_ m_tx_ m_rd_ m_tx_ m_tx_ m_rx_ m_rx_                        m_rx_
                                            gen_   start stop_ activ done abrt    req empty over full over                            under
                                            call    _det  det   ity
                                                                       RW    RW    RW    RW    RW    RW    RW                        RW 0x1
                                             RW       RW   RW    RW   0x1   0x1   0x1   0x1   0x1   0x1   0x1
                                            0x1      0x0  0x0   0x0




Altera Corporation                                                                                                               I2C Controller

                                                                                                                         Send Feedback
<!-- p.21-41 (pdf 3033) -->
cv_5v4
2020.02.28                                                                                  ic_intr_mask     21-41

             ic_intr_mask Fields

             Bit            Name                          Description                            Access     Reset
             11    m_gen_call      Set only when a General Call address is received and            RW        0x1
                                   it is acknowledged. It stays set until it is cleared either
                                   by disabling I2C or when the CPU reads bit 0 of the
                                   ic_clr_gen_call register. I2C stores the received data
                                   in the Rx buffer.

             10    m_start_det     Indicates whether a START or RESTART condition                 RW         0x0
                                   has occurred on the I2C interface regardless of
                                   whether I2C is operating in slave or master mode.

             9     m_stop_det      Indicates whether a STOP condition has occurred on             RW         0x0
                                   the I2C interface regardless of whether i2c is
                                   operating in slave or master mode.

             8     m_activity      This bit captures i2c activity and stays set until it is        RW        0x0
                                   cleared. There are four ways to clear it: - Disabling the
                                   i2c - Reading the ic_clr_activity register - Reading the
                                   ic_clr_intr register - System reset Once this bit is set,
                                   it stays set unless one of the four methods is used to
                                   clear it. Even if the I2C module is idle, this bit
                                   remains set until cleared, indicating that there was
                                   activity on the bus.

             7     m_rx_done       When the I2C is acting as a slave-transmitter, this bit        RW         0x1
                                   is set to 1, if the master does not acknowledge a
                                   transmitted byte. This occurs on the last byte of the
                                   transmission, indicating that the transmission is
                                   done.

             6     m_tx_abrt       This bit indicates if I2C, as an I2C transmitter, is           RW         0x1
                                   unable to complete the intended actions on the
                                   contents of the transmit FIFO. This situation can
                                   occur both as an I2C master or an I2C slave, and is
                                   referred to as a 'transmit abort'. When this bit is set to
                                   1, the ic_tx_abrt_source register indicates the reason
                                   why the transmit abort takes places. NOTE: The I2C
                                   flushes/resets/empties the TX FIFO whenever this bit
                                   is set. The TX FIFO remains in this flushed state until
                                   the register ic_clr_tx_abrt is read. Once this read is
                                   performed, the TX FIFO is then ready to accept more
                                   data bytes from the APB interface.




 I2C Controller                                                                                     Altera Corporation

         Send Feedback
<!-- p.21-42 (pdf 3034) -->
                                                                                                                       cv_5v4
    21-42         ic_intr_mask                                                                                      2020.02.28

            Bit                  Name                          Description                           Access       Reset
            5        m_rd_req           This bit is set to 1 when I2C is acting as a slave and        RW            0x1
                                        another I2C master is attempting to read data from
                                        I2C. The I2C holds the I2C bus in a wait state
                                        (SCL=0) until this interrupt is serviced, which means
                                        that the slave has been addressed by a remote master
                                        that is asking for data to be transferred. The processor
                                        must respond to this interrupt and then write the
                                        requested data to the ic_data_cmd register. This bit is
                                        set to 0 just after the processor reads the ic_clr_rd_req
                                        register.

            4        m_tx_empty         This bit is set to 1 when the transmit buffer is at or        RW            0x1
                                        below the threshold value set in the ic_tx_tl register. It
                                        is automatically cleared by hardware when the buffer
                                        level goes above the threshold. When the ic_enable bit
                                        0 is 0, the TX FIFO is flushed and held in reset. There
                                        the TX FIFO looks like it has no data within it, so this
                                        bit is set to 1, provided there is activity in the master
                                        or slave state machines. When there is no longer
                                        activity, then this bit is set to 0.

            3        m_tx_over          Set during transmit if the transmit buffer is filled to 64    RW            0x1
                                        and the processor attempts to issue another I2C
                                        command by writing to the ic_data_cmd register.
                                        When the module is disabled, this bit keeps its level
                                        until the master or slave state machines go into idle,
                                        then this interrupt is cleared.

            2        m_rx_full          Set when the receive buffer reaches or goes above the         RW            0x1
                                        RX_TL threshold in the ic_rx_tl register. It is
                                        automatically cleared by hardware when buffer level
                                        goes below the threshold. If the module is disabled ic_
                                        enable[0]=0, the RX FIFO is flushed and held in reset;
                                        therefore the RX FIFO is not full. So this bit is cleared
                                        once the ic_enable bit 0 is programmed with a 0,
                                        regardless of the activity that continues.

            1        m_rx_over          Set if the receive buffer is completely filled to 64 and      RW            0x1
                                        an additional byte is received from an external I2C
                                        device. The I2C acknowledges this, but any data bytes
                                        received after the FIFO is full are lost. If the module is
                                        disabled ic_enable[0]=0, this bit keeps its level until
                                        the master or slave state machines go into idle, then
                                        this interrupt is cleared.




Altera Corporation                                                                                            I2C Controller

                                                                                                        Send Feedback
<!-- p.21-43 (pdf 3035) -->
cv_5v4
2020.02.28                                                                                                      ic_raw_intr_stat      21-43

             Bit                     Name                                     Description                                 Access     Reset
             0        m_rx_under                     Set if the processor attempts to read the receive buffer              RW          0x1
                                                     when it is empty by reading from the ic_data_cmd
                                                     register. If the module is disabled ic_enable[0]=0, this
                                                     bit keeps its level until the master or slave state
                                                     machines go into idle, and then this interrupt is
                                                     cleared.


      ic_raw_intr_stat
                   Unlike the ic_intr_stat register, these bits are not masked so they always show the true status of the I2C.


                        Module Instance                           Base Address                            Register Address
             i2c0                                         0xFFC04000                        0xFFC04034

             i2c1                                         0xFFC05000                        0xFFC05034

             i2c2                                         0xFFC06000                        0xFFC06034

             i2c3                                         0xFFC07000                        0xFFC07034


                   Offset: 0x34
                   Access: RO
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                     Bit Fields

             31        30       29      28    27     26      25     24       23     22      21     20      19        18         17      16

                                                                    Reserved

             15        14       13      12    11     10      9       8        7     6        5      4       3         2         1       0

                     Reserved                gen_   start stop_ activ       rx_    tx_      rd_    tx_     tx_       rx_      rx_    rx_under
                                             call    _det  det   ity       done   abrt      req   empty   over      full     over
                                                                                                                                      RO 0x0
                                              RO     RO      RO     RO       RO     RO       RO     RO      RO        RO      RO
                                             0x0    0x0     0x0    0x0      0x0    0x0      0x0    0x0     0x0       0x0     0x0



             ic_raw_intr_stat Fields

             Bit                     Name                                     Description                                 Access     Reset
             11       gen_call                       Set only when a General Call address is received and                  RO          0x0
                                                     it is acknowledged. It stays set until it is cleared either
                                                     by disabling I2C or when the CPU reads bit 0 of the
                                                     ic_clr_gen_call register. I2C stores the received data
                                                     in the Rx buffer.



 I2C Controller                                                                                                             Altera Corporation

         Send Feedback
<!-- p.21-44 (pdf 3036) -->
                                                                                                                      cv_5v4
    21-44         ic_raw_intr_stat                                                                                 2020.02.28

            Bit                 Name                          Description                           Access       Reset
            10       start_det         Indicates whether a START or RESTART condition                RO            0x0
                                       has occurred on the I2C interface regardless of
                                       whether I2C is operating in slave or master mode.

            9        stop_det          Indicates whether a STOP condition has occurred on            RO            0x0
                                       the I2C interface regardless of whether I2C is
                                       operating in slave or master mode.

            8        activity          This bit captures i2c activity and stays set until it is      RO            0x0
                                       cleared. There are four ways to clear it: - Disabling the
                                       I2C - Reading the ic_clr_activity register - Reading
                                       the ic_clr_intr register - System reset Once this bit is
                                       set, it stays set unless one of the four methods is used
                                       to clear it. Even if the i2c module is idle, this bit
                                       remains set until cleared, indicating that there was
                                       activity on the bus.

            7        rx_done           When the I2C is acting as a slave-transmitter, this bit       RO            0x0
                                       is set to 1 if the master does not acknowledge a
                                       transmitted byte. This occurs on the last byte of the
                                       transmission, indicating that the transmission is
                                       done.

            6        tx_abrt           This bit indicates if I2C, as an I2C transmitter, is          RO            0x0
                                       unable to complete the intended actions on the
                                       contents of the transmit FIFO. This situation can
                                       occur both as an I2C master or an I2C slave, and is
                                       referred to as a 'transmit abort'. When this bit is set to
                                       1, the IC_TX_ABRT_SOURCE register indicates the
                                       reason why the transmit abort takes places. NOTE:
                                       The I2C flushes/resets/empties the TX FIFO
                                       whenever this bit is set. The TX FIFO remains in this
                                       flushed state until the register ic_clr_tx_abrt is read.
                                       Once this read is performed, the TX FIFO is then
                                       ready to accept more data bytes from the APB
                                       interface.

            5        rd_req            This bit is set to 1 when I2C is acting as a slave and        RO            0x0
                                       another I2C master is attempting to read data from
                                       I2C. The i2c holds the I2C bus in a wait state (SCL=0)
                                       until this interrupt is serviced, which means that the
                                       slave has been addressed by a remote master that is
                                       asking for data to be transferred. The processor must
                                       respond to this interrupt and then write the requested
                                       data to the ic_data_cmd register. This bit is set to 0
                                       just after the processor reads the ic_clr_rd_req
                                       register.




Altera Corporation                                                                                           I2C Controller

                                                                                                       Send Feedback
<!-- p.21-45 (pdf 3037) -->
cv_5v4
2020.02.28                                                                                                   ic_rx_tl    21-45

             Bit                Name                                   Description                           Access     Reset
             4       tx_empty                   This bit is set to 1 when the transmit buffer is at or         RO        0x0
                                                below the threshold value set in the ic_tx_tl register. It
                                                is automatically cleared by hardware when the buffer
                                                level goes above the threshold. When the IC_
                                                ENABLE bit 0 is 0, the TX FIFO is flushed and held in
                                                reset. There the TX FIFO looks like it has no data
                                                within it, so this bit is set to 1, provided there is
                                                activity in the master or slave state machines. When
                                                there is no longer activity, then this bit is set to 0.

             3       tx_over                    Set during transmit if the transmit buffer is filled to 64     RO        0x0
                                                and the processor attempts to issue another I2C
                                                command by writing to the ic_data_cmd register.
                                                When the module is disabled, this bit keeps its level
                                                until the master or slave state machines go into idle,
                                                then this interrupt is cleared.

             2       rx_full                    Set when the receive buffer reaches or goes above the          RO        0x0
                                                RX_TL threshold in the ic_rx_tl register. It is
                                                automatically cleared by hardware when buffer level
                                                goes below the threshold. If the module is disabled ic_
                                                enable[0]=0, the RX FIFO is flushed and held in reset;
                                                therefore the RX FIFO is not full. So this bit is cleared
                                                once the ic_enable bit 0 is programmed with a 0,
                                                regardless of the activity that continues.

             1       rx_over                    Set if the receive buffer is completely filled to 64 and       RO        0x0
                                                an additional byte is received from an external I2C
                                                device. The I2C acknowledges this, but any data bytes
                                                received after the FIFO is full are lost. If the module is
                                                disabled ic_enable[0]=0), this bit keeps its level until
                                                the master or slave state machines go into then, this
                                                interrupt is cleared.

             0       rx_under                   Set if the processor attempts to read the receive buffer       RO        0x0
                                                when it is empty by reading from the ic_data_cmd
                                                register. If the module is disabled ic_enable[0]=0, this
                                                bit keeps its level until the master or slave state
                                                machines go into idle, then this interrupt is cleared.


      ic_rx_tl
                   I2C Receive FIFO Threshold Register.


                       Module Instance                      Base Address                          Register Address
             i2c0                                    0xFFC04000                      0xFFC04038

             i2c1                                    0xFFC05000                      0xFFC05038

             i2c2                                    0xFFC06000                      0xFFC06038


 I2C Controller                                                                                                 Altera Corporation

         Send Feedback
<!-- p.21-46 (pdf 3038) -->
                                                                                                                                          cv_5v4
    21-46         ic_tx_tl                                                                                                             2020.02.28

                        Module Instance                          Base Address                           Register Address
            i2c3                                          0xFFC07000                       0xFFC07038


                  Offset: 0x38
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                    Bit Fields

            31         30      29      28       27   26     25      24      23     22      21    20      19      18         17          16

                                                                    Reserved

            15         14      13      12       11   10      9      8        7     6        5    4        3      2          1            0

                                     Reserved                                                         rx_tl
                                                                                                      RW 0x0



            ic_rx_tl Fields

            Bit                     Name                                     Description                              Access         Reset
            7:0      rx_tl                           Controls the level of entries (or above) that triggers            RW              0x0
                                                     the RX_FULL interrupt (bit 2 in IC_RAW_INTR_
                                                     STAT register). The valid range is 0-255, with the
                                                     additional restriction that hardware does not allow
                                                     this value to be set to a value larger than the depth of
                                                     the buffer. If an attempt is made to do that, the actual
                                                     value set will be the maximum depth of the buffer. A
                                                     value of 0 sets the threshold for 1 entry, and a value of
                                                     255 sets the threshold for 256 entries.


      ic_tx_tl
                  Sets FIFO depth for Interrupt.


                        Module Instance                          Base Address                           Register Address
            i2c0                                          0xFFC04000                       0xFFC0403C

            i2c1                                          0xFFC05000                       0xFFC0503C

            i2c2                                          0xFFC06000                       0xFFC0603C

            i2c3                                          0xFFC07000                       0xFFC0703C


                  Offset: 0x3C
                  Access: RW


Altera Corporation                                                                                                               I2C Controller

                                                                                                                         Send Feedback
<!-- p.21-47 (pdf 3039) -->
cv_5v4
2020.02.28                                                                                                        ic_clr_intr     21-47

                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                     Bit Fields

             31        30       29      28       27   26     25     24       23     22      21    20      19      18         17     16

                                                                    Reserved

             15        14       13      12       11   10      9      8        7     6        5    4        3      2          1      0

                                      Reserved                                                         tx_tl
                                                                                                       RW 0x0



             ic_tx_tl Fields

             Bit                     Name                                     Description                              Access     Reset
             7:0     tx_tl                            Controls the level of entries (or below) that trigger the         RW         0x0
                                                      TX_EMPTY interrupt (bit 4 in ic_raw_intr_stat
                                                      register). The valid range is 0-255, with the additional
                                                      restriction that it may not be set to value larger than
                                                      the depth of the buffer. If an attempt is made to do
                                                      that, the actual value set will be the maximum depth
                                                      of the buffer. A value of 0 sets the threshold for 0
                                                      entries, and a value of 255 sets the threshold for 255
                                                      entries.


      ic_clr_intr
                   Controls Interrupts


                        Module Instance                           Base Address                           Register Address
             i2c0                                          0xFFC04000                       0xFFC04040

             i2c1                                          0xFFC05000                       0xFFC05040

             i2c2                                          0xFFC06000                       0xFFC06040

             i2c3                                          0xFFC07000                       0xFFC07040


                   Offset: 0x40
                   Access: RO
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.




 I2C Controller                                                                                                          Altera Corporation

         Send Feedback
<!-- p.21-48 (pdf 3040) -->
                                                                                                                                        cv_5v4
    21-48         ic_clr_rx_under                                                                                                    2020.02.28

                                                                   Bit Fields

            31        30       29      28    27   26     25        24      23     22      21    20      19     18         17          16

                                                                   Reserved

            15        14       13      12    11   10      9        8        7     6        5    4        3     2          1            0

                                                              Reserved                                                            clr_intr
                                                                                                                                   RO 0x0



            ic_clr_intr Fields

            Bit                     Name                                    Description                             Access         Reset
            0        clr_intr                     Read this register to clear the combined interrupt, all            RO              0x0
                                                  individual interrupts, and the IC_TX_ABRT_
                                                  SOURCE register. This bit does not clear hardware
                                                  clearable interrupts but software clearable interrupts.
                                                  Refer to Bit 9 of the ic_tx_abrt_source register for an
                                                  exception to clearing ic_tx_abrt_source.


      ic_clr_rx_under
                  Rx Under Interrupt Bits.


                       Module Instance                          Base Address                           Register Address
            i2c0                                       0xFFC04000                         0xFFC04044

            i2c1                                       0xFFC05000                         0xFFC05044

            i2c2                                       0xFFC06000                         0xFFC06044

            i2c3                                       0xFFC07000                         0xFFC07044


                  Offset: 0x44
                  Access: RO
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                   Bit Fields

            31        30       29      28    27   26     25        24      23     22      21    20      19     18         17          16

                                                                   Reserved

            15        14       13      12    11   10      9        8        7     6        5    4        3     2          1            0

                                                              Reserved                                                             clr_rx_
                                                                                                                                    under
                                                                                                                                   RO 0x0




Altera Corporation                                                                                                             I2C Controller

                                                                                                                       Send Feedback
<!-- p.21-49 (pdf 3041) -->
cv_5v4
2020.02.28                                                                                                  ic_clr_rx_over      21-49

             ic_clr_rx_under Fields

             Bit                     Name                                  Description                              Access     Reset
             0        clr_rx_under                Read this register to clear the RX_UNDER interrupt                 RO         0x0
                                                  bit 0 of the ic_raw_intr_stat register.


      ic_clr_rx_over
                   Clears Rx over Interrupt Bit


                        Module Instance                        Base Address                           Register Address
             i2c0                                      0xFFC04000                        0xFFC04048

             i2c1                                      0xFFC05000                        0xFFC05048

             i2c2                                      0xFFC06000                        0xFFC06048

             i2c3                                      0xFFC07000                        0xFFC07048


                   Offset: 0x48
                   Access: RO
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19      18         17     16

                                                                  Reserved

             15        14       13      12   11   10     9        8        7     6        5    4        3       2         1       0

                                                             Reserved                                                          clr_rx_
                                                                                                                                over
                                                                                                                               RO 0x0



             ic_clr_rx_over Fields

             Bit                     Name                                  Description                              Access     Reset
             0        clr_rx_over                 Read this register to clear the RX_OVER interrupt bit              RO         0x0
                                                  1 of the ic_raw_intr_stat register.


      ic_clr_tx_over
                   Clears Over Interrupts




 I2C Controller                                                                                                       Altera Corporation

         Send Feedback
<!-- p.21-50 (pdf 3042) -->
                                                                                                                                      cv_5v4
    21-50         ic_clr_rd_req                                                                                                    2020.02.28

                       Module Instance                        Base Address                           Register Address
            i2c0                                      0xFFC04000                        0xFFC0404C

            i2c1                                      0xFFC05000                        0xFFC0504C

            i2c2                                      0xFFC06000                        0xFFC0604C

            i2c3                                      0xFFC07000                        0xFFC0704C


                  Offset: 0x4C
                  Access: RO
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                 Bit Fields

            31        30       29      28   27   26     25       24      23     22      21    20      19     18         17          16

                                                                 Reserved

            15        14       13      12   11   10     9        8        7     6        5    4        3     2          1            0

                                                            Reserved                                                             clr_tx_
                                                                                                                                  over
                                                                                                                                 RO 0x0



            ic_clr_tx_over Fields

            Bit                     Name                                  Description                             Access         Reset
            0        clr_tx_over                 Read this register to clear the TX_OVER interrupt                 RO              0x0
                                                 (bit 3) of the ic_raw_intr_stat register.


      ic_clr_rd_req
                  Clear RD_REQ Interrupt Register


                       Module Instance                        Base Address                           Register Address
            i2c0                                      0xFFC04000                        0xFFC04050

            i2c1                                      0xFFC05000                        0xFFC05050

            i2c2                                      0xFFC06000                        0xFFC06050

            i2c3                                      0xFFC07000                        0xFFC07050


                  Offset: 0x50
                  Access: RO




Altera Corporation                                                                                                           I2C Controller

                                                                                                                     Send Feedback
<!-- p.21-51 (pdf 3043) -->
cv_5v4
2020.02.28                                                                                                  ic_clr_tx_abrt      21-51

                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19      18         17     16

                                                                  Reserved

             15        14       13      12   11   10     9        8        7     6        5    4        3       2         1       0

                                                             Reserved                                                          clr_rd_
                                                                                                                                 req
                                                                                                                               RO 0x0



             ic_clr_rd_req Fields

             Bit                     Name                                  Description                              Access     Reset
             0       clr_rd_req                   Read this register to clear the RD_REQ interrupt (bit              RO         0x0
                                                  5) of the ic_raw_intr_stat register.


      ic_clr_tx_abrt
                   Clear TX_ABRT Interrupt


                        Module Instance                        Base Address                           Register Address
             i2c0                                      0xFFC04000                        0xFFC04054

             i2c1                                      0xFFC05000                        0xFFC05054

             i2c2                                      0xFFC06000                        0xFFC06054

             i2c3                                      0xFFC07000                        0xFFC07054


                   Offset: 0x54
                   Access: RO
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30       29      28   27   26     25       24      23     22      21    20      19      18         17     16

                                                                  Reserved

             15        14       13      12   11   10     9        8        7     6        5    4        3       2         1       0

                                                             Reserved                                                          clr_tx_
                                                                                                                                abort
                                                                                                                               RO 0x0



 I2C Controller                                                                                                       Altera Corporation

         Send Feedback
<!-- p.21-52 (pdf 3044) -->
                                                                                                                                       cv_5v4
    21-52         ic_clr_rx_done                                                                                                    2020.02.28

            ic_clr_tx_abrt Fields

            Bit                     Name                                   Description                             Access         Reset
            0        clr_tx_abort                Read this register to clear the TX_ABRT interrupt (bit             RO              0x0
                                                 6) of the ic_raw_intr_stat register, and the ic_tx_abrt_
                                                 source register. This also releases the TX FIFO from
                                                 the flushed/reset state, allowing more writes to the TX
                                                 FIFO. Refer to Bit 9 of the ic_tx_abrt_source register
                                                 for an exception to clearing ic_tx_abrt_source.


      ic_clr_rx_done
                  Clear RX_DONE Interrupt Register


                       Module Instance                         Base Address                           Register Address
            i2c0                                      0xFFC04000                         0xFFC04058

            i2c1                                      0xFFC05000                         0xFFC05058

            i2c2                                      0xFFC06000                         0xFFC06058

            i2c3                                      0xFFC07000                         0xFFC07058


                  Offset: 0x58
                  Access: RO
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                  Bit Fields

            31        30       29      28   27   26     25        24      23     22      21    20      19     18         17          16

                                                                  Reserved

            15        14       13      12   11   10      9        8        7     6        5    4        3     2          1            0

                                                             Reserved                                                             clr_rx_
                                                                                                                                   done
                                                                                                                                  RO 0x0



            ic_clr_rx_done Fields

            Bit                     Name                                   Description                             Access         Reset
            0        clr_rx_done                 Read this register to clear the RX_DONE interrupt                  RO              0x0
                                                 (bit 7) of the ic_raw_intr_stat register.




Altera Corporation                                                                                                            I2C Controller

                                                                                                                      Send Feedback
<!-- p.21-53 (pdf 3045) -->
cv_5v4
2020.02.28                                                                                                   ic_clr_activity      21-53

      ic_clr_activity
                   Clears ACTIVITY Interrupt


                        Module Instance                         Base Address                           Register Address
             i2c0                                      0xFFC04000                         0xFFC0405C

             i2c1                                      0xFFC05000                         0xFFC0505C

             i2c2                                      0xFFC06000                         0xFFC0605C

             i2c3                                      0xFFC07000                         0xFFC0705C


                   Offset: 0x5C
                   Access: RO
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                   Bit Fields

             31        30       29      28   27   26     25        24      23     22      21    20      19       18         17      16

                                                                   Reserved

             15        14       13      12   11   10      9        8        7     6        5    4        3       2          1       0

                                                              Reserved                                                             clr_
                                                                                                                                 activity
                                                                                                                                  RO 0x0



             ic_clr_activity Fields

             Bit                     Name                                   Description                               Access     Reset
             0        clr_activity                Reading this register clears the ACTIVITY interrupt                  RO          0x0
                                                  if the I2C is not active anymore. If the I2C module is
                                                  still active on the bus, the ACTIVITY interrupt bit
                                                  continues to be set. It is automatically cleared by
                                                  hardware if the module is disabled and if there is no
                                                  further activity on the bus. The value read from this
                                                  register to get status of the ACTIVITY interrupt (bit
                                                  8) of the ic_raw_intr_stat register.


      ic_clr_stop_det
                   Clear Interrupts.


                        Module Instance                         Base Address                           Register Address
             i2c0                                      0xFFC04000                         0xFFC04060



 I2C Controller                                                                                                         Altera Corporation

         Send Feedback
<!-- p.21-54 (pdf 3046) -->
                                                                                                                                       cv_5v4
    21-54         ic_clr_start_det                                                                                                  2020.02.28

                       Module Instance                         Base Address                           Register Address
            i2c1                                      0xFFC05000                         0xFFC05060

            i2c2                                      0xFFC06000                         0xFFC06060

            i2c3                                      0xFFC07000                         0xFFC07060


                  Offset: 0x60
                  Access: RO
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                  Bit Fields

            31        30       29      28   27   26     25        24      23     22      21    20      19     18         17          16

                                                                  Reserved

            15        14       13      12   11   10      9        8        7     6        5    4        3     2          1            0

                                                             Reserved                                                              clr_
                                                                                                                                 stop_det
                                                                                                                                  RO 0x0



            ic_clr_stop_det Fields

            Bit                     Name                                   Description                             Access         Reset
            0        clr_stop_det                Read this register to clear the clr_stop_det interrupt             RO              0x0
                                                 (bit 9) of the ic_raw_intr_stat register.


      ic_clr_start_det
                  Clears START_DET Interrupt


                       Module Instance                         Base Address                           Register Address
            i2c0                                      0xFFC04000                         0xFFC04064

            i2c1                                      0xFFC05000                         0xFFC05064

            i2c2                                      0xFFC06000                         0xFFC06064

            i2c3                                      0xFFC07000                         0xFFC07064


                  Offset: 0x64
                  Access: RO
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.


Altera Corporation                                                                                                            I2C Controller

                                                                                                                      Send Feedback
<!-- p.21-55 (pdf 3047) -->
cv_5v4
2020.02.28                                                                                                   ic_clr_gen_call      21-55

                                                                   Bit Fields

             31        30       29      28   27   26     25        24      23     22      21    20      19       18         17      16

                                                                   Reserved

             15        14       13      12   11   10      9        8        7     6        5    4        3        2         1       0

                                                              Reserved                                                             clr_
                                                                                                                                  start_
                                                                                                                                    det
                                                                                                                                  RO 0x0



             ic_clr_start_det Fields

             Bit                     Name                                   Description                               Access     Reset
             0       clr_start_det                Read this register to clear the start_det interrupt (bit             RO          0x0
                                                  10) of the ic_raw_intr_stat register.


      ic_clr_gen_call
                   Clear GEN_CALL Interrupt Register


                        Module Instance                         Base Address                           Register Address
             i2c0                                      0xFFC04000                         0xFFC04068

             i2c1                                      0xFFC05000                         0xFFC05068

             i2c2                                      0xFFC06000                         0xFFC06068

             i2c3                                      0xFFC07000                         0xFFC07068


                   Offset: 0x68
                   Access: RO
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                   Bit Fields

             31        30       29      28   27   26     25        24      23     22      21    20      19       18         17      16

                                                                   Reserved

             15        14       13      12   11   10      9        8        7     6        5    4        3        2         1       0

                                                              Reserved                                                           clr_gen_
                                                                                                                                   call
                                                                                                                                  RO 0x0




 I2C Controller                                                                                                         Altera Corporation

         Send Feedback
<!-- p.21-56 (pdf 3048) -->
                                                                                                                                      cv_5v4
    21-56         ic_enable                                                                                                        2020.02.28

            ic_clr_gen_call Fields

            Bit                     Name                                  Description                             Access         Reset
            0        clr_gen_call                Read this register to clear the GEN_CALL interrupt                RO              0x0
                                                 (bit 11) of ic_raw_intr_stat register.


      ic_enable
                  Enable and disable i2c operation


                       Module Instance                       Base Address                            Register Address
            i2c0                                      0xFFC04000                        0xFFC0406C

            i2c1                                      0xFFC05000                        0xFFC0506C

            i2c2                                      0xFFC06000                        0xFFC0606C

            i2c3                                      0xFFC07000                        0xFFC0706C


                  Offset: 0x6C
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                 Bit Fields

            31        30       29      28   27   26     25       24      23     22      21    20      19     18         17          16

                                                                 Reserved

            15        14       13      12   11   10     9        8        7     6        5    4        3     2          1            0

                                                      Reserved                                                      txabo        enable
                                                                                                                     rt
                                                                                                                                 RW 0x0
                                                                                                                      RW
                                                                                                                     0x0



            ic_enable Fields

            Bit                     Name                                  Description                             Access         Reset
            1        txabort                     Write 1 does a TX abort. Self cleared on abort                    RW              0x0
                                                 completion




Altera Corporation                                                                                                           I2C Controller

                                                                                                                     Send Feedback
<!-- p.21-57 (pdf 3049) -->
cv_5v4
2020.02.28                                                                                                     ic_status    21-57

             Bit                Name                                     Description                            Access     Reset
             0        enable                       Controls whether the I2C is enabled. Software can              RW        0x0
                                                   disable I2C while it is active. However, it is important
                                                   that care be taken to ensure that I2C is disabled
                                                   properly. When the I2C is disabled, the following
                                                   occurs: The TX FIFO and RX FIFO get flushed. Status
                                                   bits in the IC_INTR_STAT register are still active
                                                   until I2C goes into IDLE state. If the module is
                                                   transmitting, it stops as well as deletes the contents of
                                                   the transmit buffer after the current transfer is
                                                   complete. If the module is receiving, the I2C stops the
                                                   current transfer at the end of the current byte and
                                                   does not acknowledge the transfer. The l4_sp_clk
                                                   synchronizes pclk and ic_clk. The register ic_enable_
                                                   status is added to allow software to determine when
                                                   the hardware has completely shutdown in response to
                                                   the IC_ENABLE register being set from 1 to 0. Only
                                                   one register is required to be monitored. Procedure
                                                   for Disabling I2C 1. Define a timer interval (ti2c_poll)
                                                   equal to the 10 times the signaling period for the
                                                   highest I2C transfer speed used in the system and
                                                   supported by I2C. For example, if the highest I2C
                                                   transfer mode is 400 kb/s, then this ti2c_poll is 25us.
                                                   2. Define a maximum time-out parameter, MAX_T_
                                                   POLL_COUNT, such that if any repeated polling
                                                   operation exceeds this maximum value, an error is
                                                   reported. 3. Execute a blocking thread/process/
                                                   function that prevents any further I2C master
                                                   transactions to be started by software, but allows any
                                                   pending transfers to be completed. 4. The variable
                                                   POLL_COUNT is initialized to zero. 5. Set IC_
                                                   ENABLE to 0. 6. Read the IC_ENABLE_STATUS
                                                   register and test the IC_EN bit (bit 0). Increment
                                                   POLL_COUNT by one. If POLL_COUNT >= MAX_
                                                   T_POLL_COUNT, exit with the relevant error code.
                                                   7. If IC_ENABLE_STATUS[0] is 1, then sleep for
                                                   ti2c_poll and proceed to the previous step. Otherwise,
                                                   exit with a relevant success code.

                                                   Value                     Description
                                                   0x0     Disables i2c. TX and RX FIFOs are held in an
                                                           erased state
                                                   0x1     Enables i2c. Software can disable i2c while it
                                                           is active



      ic_status
                   This is a read-only register used to indicate the current transfer status and FIFO status. The status register
                   may be read at any time. None of the bits in this register request an interrupt.When the I2C is disabled by



 I2C Controller                                                                                                    Altera Corporation

         Send Feedback
<!-- p.21-58 (pdf 3050) -->
                                                                                                                                          cv_5v4
    21-58         ic_status                                                                                                            2020.02.28

                  writing 0 in bit 0 of the ic_enable register: - Bits 1 and 2 are set to 1 - Bits 3 and 4 are set to 0 When the
                  master or slave state machines goes to idle - Bits 5 and 6 are set to 0


                       Module Instance                             Base Address                          Register Address
            i2c0                                            0xFFC04000                      0xFFC04070

            i2c1                                            0xFFC05000                      0xFFC05070

            i2c2                                            0xFFC06000                      0xFFC06070

            i2c3                                            0xFFC07000                      0xFFC07070


                  Offset: 0x70
                  Access: RO
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                     Bit Fields

            31        30       29      28       27    26      25     24      23     22      21    20      19     18         17          16

                                                                     Reserved

            15        14       13      12       11    10      9      8        7      6       5     4       3     2          1            0

                                           Reserved                                slv_ mst_      rff    rfne   tfe      tfnf       activity
                                                                                   activ activ
                                                                                                   RO      RO    RO       RO         RO 0x0
                                                                                    ity   ity
                                                                                                  0x0     0x0   0x1      0x1
                                                                                     RO      RO
                                                                                    0x0     0x0



            ic_status Fields

            Bit                     Name                                      Description                             Access         Reset
            6        slv_activity                     Slave FSM Activity Status. When the Slave Finite State           RO              0x0
                                                      Machine (FSM) is not in the IDLE state, this bit is set.

                                                      Value                       Description
                                                      0x0     Slave FSM is in IDLE state so the Slave part of
                                                              i2c is not Active
                                                      0x1     Slave FSM is not in IDLE state so the Slave
                                                              part of i2c is Active




Altera Corporation                                                                                                               I2C Controller

                                                                                                                         Send Feedback
<!-- p.21-59 (pdf 3051) -->
cv_5v4
2020.02.28                                                                                                    ic_txflr    21-59

             Bit                 Name                                   Description                          Access      Reset
             5        mst_activity                When the Master Finite State Machine (FSM) is not            RO         0x0
                                                  in the IDLE state, this bit is set. Note:IC_STATUS[0]-
                                                  that is, ACTIVITY bit-is the OR of SLV_ACTIVITY
                                                  and MST_ACTIVITY bits.

                                                   Value                    Description
                                                   0x0     Master FSM is in IDLE state. Master part of
                                                           i2c is not Active
                                                   0x1     Master FSM is not in IDLE state. Master part
                                                           of i2c is Active

             4        rff                         Receive FIFO Completely Full.                                RO         0x0

                                                      Value                   Description
                                                   0x0         Receive FIFO is not full
                                                   0x1         Receive FIFO is full

             3        rfne                        Receive FIFO Not Empty.                                      RO         0x0

                                                     Value                    Description
                                                   0x0        Receive FIFO is empty
                                                   0x1        Receive FIFO is not empty

             2        tfe                         Transmit FIFO Empty.                                         RO         0x1

                                                     Value                    Description
                                                   0x0        Transmit FIFO is not empty
                                                   0x1        Transmit FIFO is empty

             1        tfnf                        Transmit Fifo Full                                           RO         0x1

                                                     Value                    Description
                                                   0x0         Transmit FIFO is full
                                                   0x1         Transmit FIFO is not full

             0        activity                    I2C Activity.                                                RO         0x0



      ic_txflr
                   This register contains the number of valid data entries in the transmit FIFO buffer. It is cleared whenever: -
                   The I2C is disabled - There is a transmit abort that is, TX_ABRT bit is set in the ic_raw_intr_stat register.
                   The slave bulk transmit mode is aborted The register increments whenever data is placed into the transmit
                   FIFO and decrements when data is taken from the transmit FIFO.

 I2C Controller                                                                                                  Altera Corporation

         Send Feedback
<!-- p.21-60 (pdf 3052) -->
                                                                                                                                           cv_5v4
    21-60         ic_rxflr                                                                                                              2020.02.28

                        Module Instance                           Base Address                          Register Address
            i2c0                                           0xFFC04000                      0xFFC04074

            i2c1                                           0xFFC05000                      0xFFC05074

            i2c2                                           0xFFC06000                      0xFFC06074

            i2c3                                           0xFFC07000                      0xFFC07074


                  Offset: 0x74
                  Access: RO
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                    Bit Fields

            31         30      29      28       27    26     25     24      23     22      21    20      19       18         17          16

                                                                    Reserved

            15         14      13      12       11    10     9      8        7     6        5    4        3       2          1            0

                                           Reserved                                                       txflr
                                                                                                         RO 0x0



            ic_txflr Fields

            Bit                     Name                                     Description                               Access         Reset
            6:0      txflr                            Transmit FIFO Level.Contains the number of valid                  RO              0x0
                                                      data entries in the transmit FIFO.


      ic_rxflr
                  This register contains the number of valid data entries in the receive FIFO buffer. It is cleared whenever: -
                  The I2C is disabled - Whenever there is a transmit abort caused by any of the events tracked in
                  ic_tx_abrt_source The register increments whenever data is placed into the receive FIFO and decrements
                  when data is taken from the receive FIFO.


                        Module Instance                           Base Address                          Register Address
            i2c0                                           0xFFC04000                      0xFFC04078

            i2c1                                           0xFFC05000                      0xFFC05078

            i2c2                                           0xFFC06000                      0xFFC06078

            i2c3                                           0xFFC07000                      0xFFC07078


                  Offset: 0x78



Altera Corporation                                                                                                                I2C Controller

                                                                                                                          Send Feedback
<!-- p.21-61 (pdf 3053) -->
cv_5v4
2020.02.28                                                                                                     ic_sda_hold         21-61

                   Access: RO
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                     Bit Fields

             31        30       29      28       27    26     25     24      23     22      21    20      19       18         17     16

                                                                     Reserved

             15        14       13      12       11    10     9      8        7     6        5    4        3       2          1      0

                                            Reserved                                                       rxflr
                                                                                                          RO 0x0



             ic_rxflr Fields

             Bit                     Name                                     Description                               Access     Reset
             6:0     rxflr                             Receive FIFO Level. Contains the number of valid                  RO         0x0
                                                       data entries in the receive FIFO.


      ic_sda_hold
                   This register controls the amount of time delay (in terms of number of l4_sp_clk clock periods) introduced
                   in the falling edge of SCL, relative to SDA changing, when I2C services a read request in a slave-
                   transmitter operation. The relevant I2C requirement is thd:DAT as detailed in the I2C Bus Specification.


                        Module Instance                            Base Address                          Register Address
             i2c0                                           0xFFC04000                      0xFFC0407C

             i2c1                                           0xFFC05000                      0xFFC0507C

             i2c2                                           0xFFC06000                      0xFFC0607C

             i2c3                                           0xFFC07000                      0xFFC0707C


                   Offset: 0x7C
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.




 I2C Controller                                                                                                           Altera Corporation

         Send Feedback
<!-- p.21-62 (pdf 3054) -->
                                                                                                                                       cv_5v4
    21-62         ic_tx_abrt_source                                                                                                 2020.02.28

                                                                  Bit Fields

            31        30       29      28   27     26      25    24       23     22      21   20       19     18         17          16

                                                                 Reserved

            15        14       13      12   11     10      9      8        7     6       5    4         3     2          1            0

                                                                ic_sda_hold
                                                                  RW 0x1



            ic_sda_hold Fields

            Bit                     Name                                   Description                             Access         Reset
         15:0        ic_sda_hold                  Program to a minimum 0f 300ns.                                    RW              0x1



      ic_tx_abrt_source
                  This register has 16 bits that indicate the source of the TX_ABRT bit. Except for Bit 9, this register is
                  cleared whenever the ic_clr_tx_abrt register or the ic_clr_intr register is read. To clear Bit 9, the source of
                  the abrt_sbyte_norstrt must be fixed first; RESTART must be enabled (ic_con[5]=1), the special bit must
                  be cleared (ic_tar[11]), or the gc_or_start bit must be cleared (ic_tar[10]). Once the source of the
                  abrt_sbyte_norstrt is fixed, then this bit can be cleared in the same manner as other bits in this register. If
                  the source of the abrt_sbyte_norstrt is not fixed before attempting to clear this bit, Bit 9 clears for one cycle
                  and is then re-asserted.


                  Module Instance                       Base Address                               Register Address
            i2c0                            0xFFC04000                          0xFFC04080

            i2c1                            0xFFC05000                          0xFFC05080

            i2c2                            0xFFC06000                          0xFFC06080

            i2c3                            0xFFC07000                          0xFFC07080


                  Offset: 0x80
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.




Altera Corporation                                                                                                            I2C Controller

                                                                                                                      Send Feedback
<!-- p.21-63 (pdf 3055) -->
cv_5v4
2020.02.28                                                                                            ic_tx_abrt_source        21-63

                                                                     Bit Fields

         31        30    29      28       27        26   25     24         23     22      21   20    19      18         17      16

                                     tx_flush_cnt                                              Reserved                        abrt_
                                                                                                                             user_abrt
                                        RO 0x0                                                                                 RO 0x0

         15        14    13      12       11        10   9      8           7     6       5    4     3       2          1        0

       abrt_      abrt_ abrt_   arb_    abrt_ abrt_ abrt_ abrt_ abrt_ abrt_ abrt_ abrt_ abrt_ abrt_ abrt_                    abrt_7b_
       slvrd       slv_ slvfl   lost    maste 10b_ sbyte   hs_  sbyte  hs_  gcall gcall txdat 10add 10add                      addr_
       _intx      arblo ush_            r_dis  rd_     _  norst    _  ackde _read   _     a_   r2_   r1_                       noack
                                 RW
                     st txfif                 norst norst   rt  ackde   t         noack noack noack noack
         RW                     0x0       RW                                  RW                                              RW 0x0
                          o                     rt    rt           t
        0x0          RW                  0x0                RW         RW    0x0    RW    RW    RW    RW
                    0x0  RW                     RW    RW   0x0    RW   0x0         0x0   0x0   0x0   0x0
                         0x0                   0x0   0x0         0x0



              ic_tx_abrt_source Fields

         Bit                  Name                                          Description                           Access      Reset
       31:23 tx_flush_cnt                        This field indicates the number of Tx FIFO Data                   RO          0x0
                                                 Commands which are flushed due to TX_ABRT
                                                 interrupt. It is cleared whenever I2C is disabled. Reset
                                                 value: 0x0 Role of the I2C module: Master-Transmitter
                                                 or Slave-Transmitter

         16       abrt_user_abrt                 This is a master-mode-only bit. Master has detected the           RO          0x0
                                                 transfer abort (IC_ENABLE[1]) Reset value: 0x0 Role
                                                 of the I2C module: Master-Transmitter

         15       abrt_slvrd_intx                When the processor side responds to a slave mode                  RW          0x0
                                                 request for data to be transmitted to a remote master
                                                 and user writes a 1 in CMD (bit 8) of IC_DATA_CMD
                                                 register. Role of I2C: Slave-Transmitter

         14       abrt_slv_arblost               Slave lost the bus while transmitting data to a remote            RW          0x0
                                                 master. IC_TX_ABRT_SOURCE[12] is set at the same
                                                 time. Note: Even though the slave never 'owns' the bus,
                                                 something could go wrong on the bus. This is a fail safe
                                                 check. For instance, during a data transmission at the
                                                 low-to-high transition of SCL, if what is on the data bus
                                                 is not what is supposed to be transmitted, then I2C no
                                                 longer own the bus. Role of I2C: Slave-Transmitter

         13       abrt_slvflush_txfifo           Slave has received a read command and some data                   RW          0x0
                                                 exists in the TX FIFO so the slave issues a TX_ABRT
                                                 interrupt to flush old data in TX FIFO. Role of I2C:
                                                 Slave-Transmitter




 I2C Controller                                                                                                      Altera Corporation

         Send Feedback
<!-- p.21-64 (pdf 3056) -->
                                                                                                                      cv_5v4
    21-64      ic_tx_abrt_source                                                                                   2020.02.28

        Bit               Name                               Description                            Access       Reset
        12     arb_lost              Master has lost arbitration, or if IC_TX_ABRT_                  RW            0x0
                                     SOURCE[14] is also set, then the slave transmitter has
                                     lost arbitration. Note: I2C can be both master and slave
                                     at the same time. Role of i2c: Master-Transmitter or
                                     Slave-Transmitter

        11     abrt_master_dis       User tries to initiate a Master operation with the Master       RW            0x0
                                     mode disabled. Role of I2C: Master-Transmitter or
                                     Master-Receiver

        10     abrt_10b_rd_norstrt   The restart is disabled (ic_restart_en bit (ic_con[5]) =0)      RW            0x0
                                     and the master sends a read command in 10-bit
                                     addressing mode. Role of I2C: Master-Receiver

         9     abrt_sbyte_norstrt    To clear Bit 9, the source of then abrt_sbyte_norstrt           RW            0x0
                                     must be fixed first; restart must be enabled (ic_
                                     con[5]=1), the SPECIAL bit must be cleared (ic_
                                     tar[11]), or the GC_OR_START bit must be cleared
                                     (ic_tar[10]). Once the source of the abrt_sbyte_norstrt
                                     is fixed, then this bit can be cleared in the same manner
                                     as other bits in this register. If the source of the abrt_
                                     sbyte_norstrt is not fixed before attempting to clear this
                                     bit, bit 9 clears for one cycle and then gets reasserted. 1:
                                     The restart is disabled (IC_RESTART_EN bit (ic_
                                     con[5]) =0) and the user is trying to send a START
                                     Byte. Role of I2C: Master

         8     abrt_hs_norstrt       The restart is disabled (IC_RESTART_EN bit (IC_                 RW            0x0
                                     CON[5]) =0) and the user is trying to use the master to
                                     transfer data in High Speed mode. Role of i2c: Master-
                                     Transmitter or Master-Receiver

         7     abrt_sbyte_ackdet     Master has sent a START Byte and the START Byte was             RW            0x0
                                     acknowledged (wrong behavior). Role of i2c: Master

         6     abrt_hs_ackdet        Master is in High Speed mode and the High Speed                 RW            0x0
                                     Master code was acknowledged (wrong behavior). Role
                                     of i2c: Master

         5     abrt_gcall_read       i2c in master mode sent a General Call but the user             RW            0x0
                                     programmed the byte following the General Call to be a
                                     read from the bus (IC_DATA_CMD[9] is set to 1). Role
                                     of i2c: Master-Transmitter

         4     abrt_gcall_noack      i2c in master mode sent a General Call and no slave on          RW            0x0
                                     the bus acknowledged the General Call. Role of i2c:
                                     Master-Transmitter




Altera Corporation                                                                                           I2C Controller

                                                                                                       Send Feedback
<!-- p.21-65 (pdf 3057) -->
cv_5v4
2020.02.28                                                                                         ic_slv_data_nack_only       21-65

         Bit                   Name                                       Description                              Access     Reset
         3        abrt_txdata_noack             This is a master-mode only bit. Master has received an              RW         0x0
                                                acknowledgement for the address, but when it sent data
                                                byte(s) following the address, it did not receive an
                                                acknowledge from the remote slave(s). Role of i2c:
                                                Master-Transmitter

         2        abrt_10addr2_noack            Master is in 10-bit address mode and the second                     RW         0x0
                                                address byte of the 10-bit address was not acknowl‐
                                                edged by any slave. Role of i2c: Master-Transmitter or
                                                Master-Receiver

         1        abrt_10addr1_noack            Master is in 10-bit address mode and the first 10-bit               RW         0x0
                                                address byte was not acknowledged by any slave. Role
                                                of i2c: Master-Transmitter or Master-Receiver

         0        abrt_7b_addr_noack            Master is in 7-bit addressing mode and the address sent             RW         0x0
                                                was not acknowledged by any slave. Role of i2c: Master-
                                                Transmitter or Master-Receiver


      ic_slv_data_nack_only
                  The register is used to generate a NACK for the data part of a transfer when i2c is acting as a slave-receiver.


                       Module Instance                          Base Address                         Register Address
             i2c0                                       0xFFC04000                      0xFFC04084

             i2c1                                       0xFFC05000                      0xFFC05084

             i2c2                                       0xFFC06000                      0xFFC06084

             i2c3                                       0xFFC07000                      0xFFC07084


                  Offset: 0x84
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                   Bit Fields

             31       30       29     28   27      26     25       24      23    22     21    20       19     18         17      16

                                                                   Reserved

             15       14       13     12   11      10     9        8        7    6       5    4        3       2         1       0

                                                              Reserved                                                         nack
                                                                                                                              RW 0x0




 I2C Controller                                                                                                       Altera Corporation

         Send Feedback
<!-- p.21-66 (pdf 3058) -->
                                                                                                                                        cv_5v4
    21-66         ic_dma_cr                                                                                                          2020.02.28

            ic_slv_data_nack_only Fields

            Bit                     Name                                    Description                             Access         Reset
            0        nack                        This Bit control Nack generation                                    RW              0x0

                                                  Value                         Description
                                                  0x1      Generate NACK after data byte receive
                                                  0x0      Generate NACK/ACK normally



      ic_dma_cr
                  The register is used to enable the DMA Controller interface operation. There is a separate bit for transmit
                  and receive. This can be programmed regardless of the state of IC_ENABLE.


                       Module Instance                         Base Address                            Register Address
            i2c0                                        0xFFC04000                        0xFFC04088

            i2c1                                        0xFFC05000                        0xFFC05088

            i2c2                                        0xFFC06000                        0xFFC06088

            i2c3                                        0xFFC07000                        0xFFC07088


                  Offset: 0x88
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                   Bit Fields

            31        30       29      28   27    26      25       24      23     22      21    20      19     18         17          16

                                                                   Reserved

            15        14       13      12   11    10      9        8        7     6        5    4        3     2          1            0

                                                        Reserved                                                      tdmae         rdmae
                                                                                                                        RW         RW 0x0
                                                                                                                       0x0




Altera Corporation                                                                                                             I2C Controller

                                                                                                                       Send Feedback
<!-- p.21-67 (pdf 3059) -->
cv_5v4
2020.02.28                                                                                                        ic_dma_tdlr       21-67

             ic_dma_cr Fields

             Bit                     Name                                       Description                              Access     Reset
             1       tdmae                          This bit enables/disables the transmit FIFO DMA                       RW         0x0
                                                    channel.

                                                             Value                   Description
                                                        0x0          Transmit DMA disable
                                                        0x1          Transmit DMA enabled

             0       rdmae                          This bit enables/disables the receive FIFO DMA                        RW         0x0
                                                    channel.

                                                             Value                   Description
                                                        0x0          Receive DMA disable
                                                        0x1          Receive DMA enabled



      ic_dma_tdlr
                   This register supports DMA Transmit Operation.


                        Module Instance                              Base Address                          Register Address
             i2c0                                             0xFFC04000                      0xFFC0408C

             i2c1                                             0xFFC05000                      0xFFC0508C

             i2c2                                             0xFFC06000                      0xFFC0608C

             i2c3                                             0xFFC07000                      0xFFC0708C


                   Offset: 0x8C
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                       Bit Fields

             31        30       29      28    27        26      25     24      23     22      21    20      19      18         17     16

                                                                       Reserved

             15        14       13      12    11        10       9     8        7     6        5    4        3      2          1      0

                                             Reserved                                                            dmatdl
                                                                                                                 RW 0x0




 I2C Controller                                                                                                            Altera Corporation

         Send Feedback
<!-- p.21-68 (pdf 3060) -->
                                                                                                                                            cv_5v4
    21-68         ic_dma_rdlr                                                                                                            2020.02.28

            ic_dma_tdlr Fields

            Bit                      Name                                      Description                              Access         Reset
            5:0      dmatdl                         This bit field controls the level at which a DMA                     RW              0x0
                                                    request is made by the transmit logic. It is equal to the
                                                    watermark level; that is, the i2c_dma_tx_req signal is
                                                    generated when the number of valid data entries in
                                                    the transmit FIFO is equal to or below this field value,
                                                    and TDMAE = 1.


      ic_dma_rdlr
                  DMA Control Signals Interface.


                       Module Instance                              Base Address                          Register Address
            i2c0                                             0xFFC04000                      0xFFC04090

            i2c1                                             0xFFC05000                      0xFFC05090

            i2c2                                             0xFFC06000                      0xFFC06090

            i2c3                                             0xFFC07000                      0xFFC07090


                  Offset: 0x90
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                      Bit Fields

            31        30        29      28    27        26     25     24      23     22      21    20      19      18         17          16

                                                                      Reserved

            15        14        13      12    11        10     9      8        7     6        5    4        3      2          1            0

                                             Reserved                                                           dmardl
                                                                                                                RW 0x0




Altera Corporation                                                                                                                 I2C Controller

                                                                                                                           Send Feedback
<!-- p.21-69 (pdf 3061) -->
cv_5v4
2020.02.28                                                                                                      ic_sda_setup      21-69

             ic_dma_rdlr Fields

             Bit                     Name                                    Description                               Access     Reset
             5:0     dmardl                           This bit field controls the level at which a DMA                  RW         0x0
                                                      request is made by the receive logic. The watermark
                                                      level \= DMARDL+1; that is, dma_rx_req is
                                                      generated when the number of valid data entries in
                                                      the receive FIFO is equal to or more than this field
                                                      value + 1, and RDMAE =1. For instance, when
                                                      DMARDL is 0, then dma_rx_req is asserted when or
                                                      more data entries are present in the receive FIFO.


      ic_sda_setup
                   This register controls the amount of time delay (in terms of number of l4_sp_clk clock periods) introduced
                   in the rising edge of SCL relative to SDA changing by holding SCL low when I2C services a read request
                   while operating as a slave-transmitter. The relevant I2C requirement is tSU:DAT (note 4) as detailed in the
                   I2C Bus Specification. This register must be programmed with a value equal to or greater than 2. Note: The
                   length of setup time is calculated using [(IC_SDA_SETUP - 1) * (l4_sp_clk)], so if the user requires 10
                   l4_sp_clk periods of setup time, they should program a value of 11. The IC_SDA_SETUP register is only
                   used by the I2C when operating as a slave transmitter.


                        Module Instance                           Base Address                          Register Address
             i2c0                                          0xFFC04000                      0xFFC04094

             i2c1                                          0xFFC05000                      0xFFC05094

             i2c2                                          0xFFC06000                      0xFFC06094

             i2c3                                          0xFFC07000                      0xFFC07094


                   Offset: 0x94
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                    Bit Fields

             31        30       29      28       27   26     25     24      23     22      21    20      19       18         17     16

                                                                    Reserved

             15        14       13      12       11   10     9      8        7     6        5    4        3        2         1      0

                                      Reserved                                                       sda_setup
                                                                                                      RW 0x64




 I2C Controller                                                                                                          Altera Corporation

         Send Feedback
<!-- p.21-70 (pdf 3062) -->
                                                                                                                                       cv_5v4
    21-70         ic_ack_general_call                                                                                               2020.02.28

            ic_sda_setup Fields

            Bit                     Name                                   Description                             Access         Reset
            7:0      sda_setup                    It is recommended that if the required delay is                   RW             0x64
                                                  1000ns, then for an l4_sp_clk frequency of 10 MHz,
                                                  ic_sda_setup should be programmed to a value of 11.


      ic_ack_general_call
                  The register controls whether i2c responds with a ACK or NACK when it receives an I2C General Call
                  address.


                       Module Instance                         Base Address                           Register Address
            i2c0                                       0xFFC04000                        0xFFC04098

            i2c1                                       0xFFC05000                        0xFFC05098

            i2c2                                       0xFFC06000                        0xFFC06098

            i2c3                                       0xFFC07000                        0xFFC07098


                  Offset: 0x98
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                  Bit Fields

            31        30       29       28   27   26     25       24      23     22      21    20      19     18         17          16

                                                                  Reserved

            15        14       13       12   11   10     9        8        7     6        5    4        3     2          1            0

                                                             Reserved                                                            ack_gen_
                                                                                                                                   call
                                                                                                                                  RW 0x1




Altera Corporation                                                                                                            I2C Controller

                                                                                                                      Send Feedback
<!-- p.21-71 (pdf 3063) -->
cv_5v4
2020.02.28                                                                                                 ic_enable_status      21-71

             ic_ack_general_call Fields

             Bit                     Name                                     Description                             Access     Reset
             0        ack_gen_call                 When an ACK is asserted, (by asserting i2c_out_data)                RW         0x1
                                                   when it receives a General call. Otherwise, i2c
                                                   responds with a NACK (by negating i2c_out_data).

                                                         Value                     Description
                                                    0x0           I2C responds with a NACK
                                                    0x1           I2C responds with an ACK



      ic_enable_status
                   This register is used to report the i2c hardware status when the IC_ENABLE register is set from 1 to 0; that
                   is, when i2c is disabled. If IC_ENABLE has been set to 1, bits 2:1 are forced to 0, and bit 0 is forced to 1. If
                   IC_ENABLE has been set to 0, bits 2:1 are only valid as soon as bit 0 is read as '0'. Note: When ic_enable
                   has been written with '0' a delay occurs for bit 0 to be read as '0' because disabling the i2c depends on I2C
                   bus activities.


                        Module Instance                           Base Address                           Register Address
             i2c0                                          0xFFC04000                       0xFFC0409C

             i2c1                                          0xFFC05000                       0xFFC0509C

             i2c2                                          0xFFC06000                       0xFFC0609C

             i2c3                                          0xFFC07000                       0xFFC0709C


                   Offset: 0x9C
                   Access: RO
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                     Bit Fields

             31        30       29      28   27     26       25     24       23     22      21    20      19     18         17     16

                                                                    Reserved

             15        14       13      12   11     10       9       8        7     6        5    4        3     2          1      0

                                                     Reserved                                                   slv_ slv_        ic_en
                                                                                                                 rx_ disab
                                                                                                                                 RO 0x0
                                                                                                               data_ led_
                                                                                                                lost while
                                                                                                                     _busy
                                                                                                                  RO
                                                                                                                 0x0   RO
                                                                                                                      0x0




 I2C Controller                                                                                                         Altera Corporation

         Send Feedback
<!-- p.21-72 (pdf 3064) -->
                                                                                                                        cv_5v4
    21-72         ic_enable_status                                                                                   2020.02.28

            ic_enable_status Fields

            Bit                 Name                             Description                          Access       Reset
            2        slv_rx_data_lost      This bit indicates if a Slave-Receiver operation has        RO            0x0
                                           been aborted with at least one data byte received from
                                           an I2C transfer due to the setting of IC ENABLE from
                                           1 to 0. When read as 1, i2c is deemed to have been
                                           actively engaged in an aborted I2C transfer (with
                                           matching address) and the data phase of the I2C
                                           transfer has been entered, even though a data byte has
                                           been responded with a NACK. NOTE: If the remote
                                           I2C master terminates the transfer with a STOP
                                           condition before the i2c has a chance to NACK a
                                           transfer, and ic_enable has been set to 0, then this bit
                                           is also set to 1. When read as 0, i2c is deemed to have
                                           been disabled without being actively involved in the
                                           data phase of a Slave-Receiver transfer. NOTE: The
                                           CPU can safely read this bit when IC_EN (bit 0) is
                                           read as 0.

            1        slv_disabled_while_   This bit indicates if a potential or active Slave           RO            0x0
                     busy                  operation has been aborted due to the setting of the
                                           ic_enable register from 1 to 0. This bit is set when the
                                           CPU writes a 0 to the ic_enable register while: (a) I2C
                                           is receiving the address byte of the Slave-Transmitter
                                           operation from a remote master; OR, (b) address and
                                           data bytes of the Slave-Receiver operation from a
                                           remote master. When read as 1, I2C is deemed to
                                           have forced a NACK during any part of an I2C
                                           transfer, irrespective of whether the I2C address
                                           matches the slave address set in i2c (IC_SAR register)
                                           OR if the transfer is completed before IC_ENABLE is
                                           set to 0 but has not taken effect. NOTE: If the remote
                                           I2C master terminates the transfer with a STOP
                                           condition before the i2c has a chance to NACK a
                                           transfer, and IC_ENABLE has been set to 0, then this
                                           bit will also be set to 1. When read as 0, i2c is deemed
                                           to have been disabled when there is master activity, or
                                           when the I2C bus is idle. NOTE: The CPU can safely
                                           read this bit when IC_EN (bit 0) is read as 0.

            0        ic_en                 This bit always reflects the value driven on the output     RO            0x0
                                           port ic_en. Not used in current application. When
                                           read as 1, i2c is deemed to be in an enabled state.
                                           When read as 0, i2c is deemed completely inactive.
                                           NOTE: The CPU can safely read this bit anytime.
                                           When this bit is read as 0, the CPU can safely read
                                           slv_rx_data_lost (bit 2) and slv_disabled_while_busy
                                           (bit 1).




Altera Corporation                                                                                             I2C Controller

                                                                                                         Send Feedback
<!-- p.21-73 (pdf 3065) -->
cv_5v4
2020.02.28                                                                                                      ic_fs_spklen      21-73

      ic_fs_spklen
                   This register is used to store the duration, measured in ic_clk cycles, of the longest spike that is filtered out
                   by the spike suppression logic when the component is operating in SS or FS modes.


                        Module Instance                           Base Address                           Register Address
             i2c0                                          0xFFC04000                       0xFFC040A0

             i2c1                                          0xFFC05000                       0xFFC050A0

             i2c2                                          0xFFC06000                       0xFFC060A0

             i2c3                                          0xFFC07000                       0xFFC070A0


                   Offset: 0xA0
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                     Bit Fields

             31        30       29      28       27   26     25     24       23     22      21    20      19      18         17     16

                                                                    Reserved

             15        14       13      12       11   10      9     8         7     6        5    4        3      2          1      0

                                      Reserved                                                         spklen
                                                                                                       RW 0x2



             ic_fs_spklen Fields

             Bit                     Name                                     Description                              Access     Reset
             7:0      spklen                          This register must be set before any I2C bus transac‐             RW         0x2
                                                      tion can take place to ensure stable operation. This
                                                      register sets the duration, measured in ic_clk cycles,
                                                      of the longest spike in the SCL or SDA lines that are
                                                      filtered out by the spike suppression logic. This
                                                      register can be written only when the I2C interface is
                                                      disabled, which corresponds to the IC_ENABLE
                                                      register being set to 0. Writes at other times have no
                                                      effect. The minimum valid value is 1; hardware
                                                      prevents values less than this being written, and if
                                                      attempted results in 2 being set.


      ic_comp_param_1
                   This is a constant read-only register that contains encoded information about the component's parameter
                   settings.


 I2C Controller                                                                                                          Altera Corporation

         Send Feedback
<!-- p.21-74 (pdf 3066) -->
                                                                                                                                           cv_5v4
    21-74         ic_comp_param_1                                                                                                       2020.02.28

                       Module Instance                             Base Address                           Register Address
            i2c0                                            0xFFC04000                       0xFFC040F4

            i2c1                                            0xFFC05000                       0xFFC050F4

            i2c2                                            0xFFC06000                       0xFFC060F4

            i2c3                                            0xFFC07000                       0xFFC070F4


                  Offset: 0xF4
                  Access: RO
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                      Bit Fields

            31        30       29      28       27   26       25     24       23     22      21    20      19     18         17          16

                                     Reserved                                                     tx_buffer_depth
                                                                                                        RO 0x3F

            15        14       13      12       11   10       9       8        7     6        5    4        3     2          1            0

                                 rx_buffer_depth                            add_    has_   intr_ hc_      max_speed_      apb_data_width
                                                                            encod    dma     io  count       mode
                                      RO 0x3F                                                                                     RO 0x2
                                                                             ed_                   _
                                                                                     RO      RO             RO 0x2
                                                                            param                value
                                                                                    0x1     0x1
                                                                              s                    s
                                                                              RO                   RO
                                                                             0x1                  0x0



            ic_comp_param_1 Fields

            Bit                     Name                                       Description                             Access         Reset
        23:16        tx_buffer_depth                 Sets Tx FIFO Depth.                                                RO             0x3F

                                                          Value                     Description
                                                     0x40          Tx Buffer Depth 64 Entries

         15:8        rx_buffer_depth                 Sets Rx FIFO Depth.                                                RO             0x3F

                                                          Value                     Description
                                                     0x40          Rx Fifo Depth 64 Entries




Altera Corporation                                                                                                                I2C Controller

                                                                                                                          Send Feedback
<!-- p.21-75 (pdf 3067) -->
cv_5v4
2020.02.28                                                                                           ic_comp_version     21-75

             Bit                Name                                     Description                         Access     Reset
             7       add_encoded_params          By adding in the encoded parameters, this gives               RO        0x1
                                                 firmware an easy and quick way of identifying the
                                                 DesignWare component within an I/O memory map.
                                                 Some critical design-time options determine how a
                                                 driver should interact with the peripheral. There is a
                                                 minimal area overhead by including these
                                                 parameters. Allows a single driver to be developed for
                                                 each component which will be self-configurable.

                                                       Value                   Description
                                                  0x1            Add Encoded Params

             6       has_dma                     This configures the inclusion of DMA handshaking              RO        0x1
                                                 interface signals.

                                                         Value                    Description
                                                  0x1                  Has DMA

             5       intr_io                     All interrupt sources are combined in to a single             RO        0x1
                                                 output.

                                                      Value                   Description
                                                  0x1          Combined Interrupt Output

             4       hc_count_values             This makes the *CNT registers readable and writable.          RO        0x0

                                                      Value                   Description
                                                  0x0          *CNT registers read/write

             3:2     max_speed_mode              The value of this field determines the maximum i2c            RO        0x2
                                                 bus interface speed.

                                                      Value                    Description
                                                  0x2            Fast Mode (400 kbit/s)

             1:0     apb_data_width              Sets the APB Data Width.                                      RO        0x2

                                                      Value                   Description
                                                  0x2          APB Data Width is 32 Bits



      ic_comp_version
                   Describes the version of the I2C



 I2C Controller                                                                                                 Altera Corporation

         Send Feedback
<!-- p.21-76 (pdf 3068) -->
                                                                                                                                       cv_5v4
    21-76         ic_comp_type                                                                                                      2020.02.28

                       Module Instance                        Base Address                            Register Address
            i2c0                                      0xFFC04000                        0xFFC040F8

            i2c1                                      0xFFC05000                        0xFFC050F8

            i2c2                                      0xFFC06000                        0xFFC060F8

            i2c3                                      0xFFC07000                        0xFFC070F8


                  Offset: 0xF8
                  Access: RO

                                                                 Bit Fields

            31        30       29      28   27   26     25      24       23     22      21    20       19     18         17          16

                                                             ic_comp_version
                                                              RO 0x3132302A

            15        14       13      12   11   10     9        8        7     6        5     4        3     2          1            0

                                                             ic_comp_version
                                                              RO 0x3132302A



            ic_comp_version Fields

            Bit                     Name                                  Description                              Access         Reset
         31:0        ic_comp_version             Specifies I2C release number (encoded as 4 ASCII                   RO           0x31323
                                                 characters)                                                                       02A

                                                             Value                      Description
                                                 0x3132302a                   Version 1.20a



      ic_comp_type
                  Describes a unique ASCII value


                       Module Instance                        Base Address                            Register Address
            i2c0                                      0xFFC04000                        0xFFC040FC

            i2c1                                      0xFFC05000                        0xFFC050FC

            i2c2                                      0xFFC06000                        0xFFC060FC

            i2c3                                      0xFFC07000                        0xFFC070FC


                  Offset: 0xFC
                  Access: RO



Altera Corporation                                                                                                            I2C Controller

                                                                                                                      Send Feedback
<!-- p.21-77 (pdf 3069) -->
cv_5v4
2020.02.28                                                                                       ic_comp_type        21-77

                                                           Bit Fields

             31     30    29      28   27   26     25     24       23     22      21   20   19      18         17      16

                                                        ic_comp_type
                                                        RO 0x44570140

             15     14    13      12   11   10     9      8         7     6       5    4    3       2          1       0

                                                        ic_comp_type
                                                        RO 0x44570140



             ic_comp_type Fields

             Bit               Name                                 Description                          Access      Reset
         31:0      ic_comp_type             Designware Component Type number = 0x44_57_                   RO        0x44570
                                            01_40. This assigned unique hex value is constant and                     140
                                            is derived from the two ASCII letters 'DW' followed
                                            by a 16-bit unsigned number.




 I2C Controller                                                                                            Altera Corporation

         Send Feedback
