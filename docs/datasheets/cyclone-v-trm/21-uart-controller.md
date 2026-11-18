<!-- source: cv_5v4.pdf | pdf pages 3070-3125 | printed pages 22-1 to 22-56 | revision 5v4 (2020.02.28, Quartus Prime 20.1) -->
<!-- cite as: chapter file + printed page, never the PDF page -->

# 22. UART Controller

<!-- no printed page (pdf 3070) -->
        2020.02.28
                                                                                                                        UART Controller
                                                                                                                                                                         22
       cv_5v4                       Subscribe                 Send Feedback


                The hard processor system (HPS) provides two UART controllers for asynchronous serial communication.
                The UART controllers are based on an industry standard 16550 UART controller. The UART controllers
                are instances of the Synopsys DesignWare APB Universal Asynchronous Receiver/Transmitter
                (DW_apb_uart) peripheral. (63)


    UART Controller Features
                The UART controller provides the following functionality and features:
                • Programmable character properties, such as number of data bits per character, optional parity bits, and
                  number of stop bits †
                • Line break generation and detection †
                • Direct memory access (DMA) controller interface
                • Prioritized interrupt identification †
                • Programmable baud rate
                • False start bit detection †
                • Automatic flow control mode per 16750 standard †
                • Internal loopback mode support
                • 128-byte transmit and receive FIFO buffers
                     • FIFO buffer status registers †
                  • FIFO buffer access mode (for FIFO buffer testing) enables write of receive FIFO buffer by master
                     and read of transmit FIFO buffer by master †
                • Shadow registers reduce software overhead and provide programmable reset †
                • Transmitter holding register empty (THRE) interrupt mode †




      (63)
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
<!-- p.22-2 (pdf 3071) -->
                                                                                                                               cv_5v4
    22-2       UART Controller Block Diagram and System Integration                                                         2020.02.28



      UART Controller Block Diagram and System Integration
      Figure 22-1: UART Block Diagram

                                                                  UART Controller
                                                      Serial Transmitter/ Interrupt and System          MPU
                                                           Receiver              Reset Control        IRQ
                                To I/O                    FIFO Buffer             Baud Clock
                                  Pins      RX                                    Generator
                                            TX                           DMA                            DMA
                                            RTS                        Interface                      Controller
                                            CTS
                                                                                                       Clock
                                                                   Register Block
                                                                                                      Manager

                                                                                                       Reset
                                                                   Slave Interface                    Manager

                                                   L4 Peripheral Bus


      Table 22-1: UART Controller Block Descriptions

                                  Block                                                          Description

           Slave interface                                             Slave interface between the component and L4
                                                                       peripheral bus.

           Register block                                              Provides main UART control, status, and interrupt
                                                                       generation functions.†

           FIFO buffer                                                 Provides FIFO buffer control and storage. †

           Baud clock generator                                        Generates the transmitter and receiver baud clock.
                                                                       With a reference clock of 100 MHz, the UART
                                                                       controller supports transfer rates of 95 baud to
                                                                       6.25 Mbaud. This supports communication with all
                                                                       known 16550 devices. The baud rate is controlled by
                                                                       programming the interrupt enable or divisor latch
                                                                       high (IER_DLH) and receive buffer, transmit holding,
                                                                       or divisor latch low (RBR_THR_DLL) registers.

           Serial transmitter                                          Converts parallel data written to the UART into
                                                                       serial data and adds all additional bits, as specified
                                                                       by the control register, for transmission. This
                                                                       makeup of serial data, referred to as a character,
                                                                       exits the block in serial UART. †



Altera Corporation                                                                                                  UART Controller

                                                                                                                   Send Feedback
<!-- p.22-3 (pdf 3072) -->
cv_5v4
2020.02.28                                                                        UART Controller Signal Description      22-3


                                    Block                                                  Description

             Serial receiver                                       Converts the serial data character (as specified by
                                                                   the control register) received in the UART format to
                                                                   parallel form. Parity error detection, framing error
                                                                   detection and line break detection is carried out in
                                                                   this block. †

             DMA interface                                         The UART controller includes a DMA controller
                                                                   interface to indicate when received data is available
                                                                   or when the transmit FIFO buffer requires data. The
                                                                   DMA requires two channels, one for transmit and
                                                                   one for receive. The UART controller supports
                                                                   single and burst transfers. You can use DMA in
                                                                   FIFO buffer and non-FIFO buffer mode.


                   Related Information
                   DMA Controller on page 17-1
                   For more information, refer to the DMA Controller chapter.


      UART Controller Signal Description

      HPS I/O Pins

      Table 22-2: HPS I/O UART Pin Descriptions

                          Pin                        Width                 Direction                     Description

             RX                              1 bit                 Input                    Serial Input

             TX                              1 bit                 Output                   Serial Output

             CTS                             1 bit                 Input                    Clear to send

             RTS                             1 bit                 Output                   Request to send


      FPGA Routing

      Table 22-3: Signals for FPGA Routing

                        Signal                       Width                 Direction                     Description

             uart_rxd                        1 bit                 Input                    Serial input

             uart_txd                        1 bit                 Output                   Serial output


 UART Controller                                                                                                Altera Corporation

         Send Feedback
<!-- p.22-4 (pdf 3073) -->
                                                                                                                          cv_5v4
    22-4       Functional Description of the UART Controller                                                           2020.02.28

                      Signal                         Width                Direction                  Description

           uart_cts                         1 bit                 Input                   Clear to send

           uart_rts                         1 bit                 Output                  Request to send

           uart_dsr                         1 bit                 Input                   Data set ready

           uart_dcd                         1 bit                 Input                   Data carrier detect

           uart_ri                          1 bit                 Input                   Ring indicator

           uart_dtr                         1 bit                 Output                  Data terminal ready

           uart_out1_n                      1 bit                 Output                  User defined output 1

           uart_out2_n                      1 bit                 Output                  User defined output 2



      Functional Description of the UART Controller
               The HPS UART is based on an industry-standard 16550 UART. The UART supports serial communication
               with a peripheral, modem (data carrier equipment), or data set. The master (CPU) writes data over the
               slave bus to the UART. The UART converts the data to serial format and transmits to the destination
               device. The UART also receives serial data and stores it for the master (CPU). †
               The UART’s registers control the character length, baud rate, parity generation and checking, and
               interrupt generation. The UART’s single interrupt output signal is supported by several prioritized
               interrupt types that trigger assertion. You can separately enable or disable each of the interrupt types with
               the control registers. †

      FIFO Buffer Support
               The UART controller includes 128-byte FIFO buffers to buffer transmit and receive data. FIFO buffer
               access mode allows the master to write the receive FIFO buffer and to read the transmit FIFO buffer for
               test purposes. FIFO buffer access mode is enabled with the FIFO access register (FAR). Once enabled, the
               control portions of the transmit and receive FIFO buffers are reset and the FIFO buffers are treated as
               empty. †
               When FIFO buffer access mode is enabled, you can write data to the transmit FIFO buffer as normal;
               however, no serial transmission occurs in this mode and no data leaves the FIFO buffer. You can read back
               the data that is written to the transmit FIFO buffer with the transmit FIFO read (TFR) register. The TFR
               register provides the current data at the top of the transmit FIFO buffer. †
               Similarly, you can also read data from the receive FIFO buffer in FIFO buffer access mode. Since the
               normal operation of the UART is halted in this mode, you must write data to the receive FIFO buffer to
               read it back. The receive FIFO write (RFW) register writes data to the receive FIFO buffer. The upper two
               bits of the 10-bit register write framing errors and parity error detection information to the receive FIFO
               buffer. Bit 9 of RFW indicates a framing error and bit 8 of RFW indicates a parity error. Although you cannot
               read these bits back from the receive buffer register, you can check the bits by reading the line status
               register (LSR), and by checking the corresponding bits when the data in question is at the top of the receive
               FIFO buffer. †


Altera Corporation                                                                                              UART Controller

                                                                                                             Send Feedback
<!-- p.22-5 (pdf 3074) -->
cv_5v4
2020.02.28                                                                                    UART(RS232) Serial Protocol              22-5

      UART(RS232) Serial Protocol
              Because the serial communication between the UART controller and the selected device is asynchronous,
              additional bits (start and stop) are added to the serial data to indicate the beginning and end. Utilizing
              these bits allows two devices to be synchronized. This structure of serial data accompanied by start and
              stop bits is referred to as a character, as shown in below.†
      Figure 22-2: Serial Data Format

                                    Bit Time

                   Serial Data       Start     Data Bits 5 - 8                       Parity         Stop Bits        1, 1.5, 2

                                                                       One Character


              An additional parity bit may be added to the serial character. This bit appears after the last data bit and
              before the stop bit(s) in the character structure to provide the UART controller with the ability to perform
              simple error checking on the received data.†
              The Control Register is used to control the serial character characteristics. The individual bits of the data
              word are sent after the start bit, starting with the least- significant bit (LSB). These are followed by the
              optional parity bit, followed by the stop bit(s), which can be 1, 1.5 or 2.†
              All the bits in the transmission (with exception to the half stop bit when 1.5 stop bits are used) are
              transmitted for exactly the same time duration. This is referred to as a Bit Period or Bit Time. One Bit
              Time equals 16 baud clocks. To ensure stability on the line, the receiver samples the serial input data at
              approximately the midpoint of the Bit Time once the start bit has been detected. Because the exact number
              of baud clocks that each bit transmission is known, calculating the midpoint for sampling is not difficult.
              That is, every 16 baud clocks after the midpoint sample of the start bit.†
              Together with serial input debouncing, this feature also contributes to avoid the detection of false start
              bits. Short glitches are filtered out by debouncing, and no transition is detected on the line. If a glitch is
              wide enough to avoid filtering by debouncing, a falling edge is detected. However, a start bit is detected
              only if the line is sampled low again after half a bit time has elapsed. †
      Figure 22-3: Receiver Serial Data Sample Points

                   Serial Data In               Start                 Data Bit 0 (LSB)                          Data Bit 1


                                          8                      16                            16


              The baud rate of the UART controller is controlled by the serial clock and the Divisor Latch Register
              ( DLH and DLL ).†

      Automatic Flow Control
              The UART includes 16750-compatible request-to-send (RTS) and clear-to-send (CTS) serial data
              automatic flow control mode. You enable automatic flow control with the modem control register
              (MCR.AFCE). †


 UART Controller                                                                                                             Altera Corporation

         Send Feedback
<!-- p.22-6 (pdf 3075) -->
                                                                                                                              cv_5v4
    22-6       Automatic RTS mode                                                                                          2020.02.28

      Automatic RTS mode
               Automatic RTS mode becomes active when the following conditions occur: †
               • RTS (MCR.RTS bit and MCR.AFCE bit are both set)
               • FIFO buffers are enabled (FCR.FIFOE bit is set)
               When rts_n is connected to the cts_n input pin of another UART device, the other UART stops sending
               serial data until the receive FIFO buffer has available space (until it is completely empty). †
               The selectable receive FIFO buffer threshold values are 1, ¼, ½, and 2 less than full. Because one additional
               character may be transmitted to the UART after rts_n is inactive (due to data already having entered the
               transmitter block in the other UART), setting the threshold to 2 less than full allows maximum use of the
               FIFO buffer with a margin of one character. †
               Once the receive FIFO buffer is completely emptied by reading the receiver buffer register (RBR_THR_DLL),
               rts_n again becomes active (low), signaling the other UART to continue sending data.†

               Even when you set the correct MCR bits, if the FIFO buffers are disabled through FCR.FIFOE, automatic
               flow control is also disabled. When auto RTS is not implemented or disabled, rts_n is controlled solely by
               MCR.RTS. In the Automatic RTS Timing diagram, the character T is received because rts_n is not detected
               prior to the next character entering the sending UART transmitter. †
      Figure 22-4: Automatic RTS Timing



                                       sin
                                             start character T   stop start       character T+1   stop

                                 rts_n
                                                                     1        2        3                 T   T+1
                        rx_fifo_read


      Automatic CTS mode
               Automatic CTS mode becomes active when the following conditions occur: †
               • AFCE (MCR.AFCE bit is set)
               • FIFO buffers are enabled (through FIFO buffer control register IIR_FCR.FIFOE) bit
               When automatic CTS is enabled (active), the UART transmitter is disabled whenever the cts_n input
               becomes inactive (high). This prevents overflowing the FIFO buffer of the receiving UART. †
               If the cts_n input is not deactivated before the middle of the last stop bit, another character is transmitted
               before the transmitter is disabled. While the transmitter is disabled, you can continue to write and even
               overflow to the transmit FIFO buffer. †
               Automatic CTS mode requires the following sequence:
               1. The UART status register are read to verify that the transmit FIFO buffer is full (UART status register
                  USR.TFNF set to zero). †
               2. The current FIFO buffer level is read via the transmit FIFO level (TFL) register. †
               3. Programmable THRE interrupt mode must be enabled to access the FIFO buffer full status from the
                  LSR. †




Altera Corporation                                                                                                  UART Controller

                                                                                                                   Send Feedback
<!-- p.22-7 (pdf 3076) -->
cv_5v4
2020.02.28                                                                                                              Clocks      22-7

                 When using the FIFO buffer full status, software can poll this before each write to the transmit FIFO
                 buffer. When the cts_n input becomes active (low) again, transmission resumes. If the FIFO buffers are
                 disabled with the FCR.FIFOE bit, automatic flow control is also disabled regardless of any other settings.
                 When auto CTS is not implemented or disabled, the transmitter is unaffected by cts_n.†
      Figure 22-5: Automatic CTS Timing

                   sout
                              start   data bits   stop       start   data bits        stop       start   data bits       stop

                                                                                      Disabled
                 cts_n


      Clocks
                 The UART controller is connected to the l4_sp_clk clock. The clock input is driven by the clock manager.
                 Related Information
                 Clock Manager on page 3-1
                 For more information, refer to the Clock Manager chapter.

      Resets
                 The UART controller is connected to the uart_rst_n reset signal. The reset manager drives the signal on a
                 cold or warm reset.

      Taking the UART Controller Out of Reset
                 When a cold or warm reset is issued in the HPS, the reset manager resets this module and holds it in reset
                 until software releases it.
                 After the Cortex-A9 MPCore CPU boots, it can deassert the reset signal by clearing the appropriate bits in
                 the reset manager's corresponding reset register. For details about reset registers, refer to "Module Reset
                 Signals".
                 Related Information
                 Reset Manager on page 4-1
                 For more information, refer to the Reset Manager chapter.

      Interrupts
                 The assertion of the UART interrupt output signal occurs when one of the following interrupt types are
                 enabled and active: †

      Table 22-4: Interrupt Types and Priority †

             Interrupt Type            Priority                              Source                            Interrupt Reset Control

             Receiver line       Highest                 Overrun, parity and framing errors,              Reading the line status
             status                                      break condition.                                 Register.




 UART Controller                                                                                                          Altera Corporation

         Send Feedback
<!-- p.22-8 (pdf 3077) -->
                                                                                                                         cv_5v4
    22-8       Programmable THRE Interrupt                                                                            2020.02.28

           Interrupt Type           Priority                      Source                          Interrupt Reset Control

           Received data    Second               Receiver data available (FIFOs disabled) Reading the receiver
           available                             or RCVR FIFO trigger level reached       buffer register (FIFOs
                                                 (FIFOs enabled).                         disabled) or the FIFO
                                                                                          drops below the trigger
                                                                                          level (FIFOs enabled)

           Character        Second               No characters in or out of the Receive      Reading the receiver
           timeout                               FIFO during the last 4 character times      buffer Register.
           indication                            and there is at least 1 character in it
                                                 during this Time.

           Transmit         Third                Transmitter holding register empty
           holding register                      (Programmable THRE Mode disabled) Reading the IIR register
           empty                                 or Transmit FIFO at or below threshold (if source of interrupt); or,
                                                 (Programmable THRE Mode enabled). writing into THR (FIFOs
                                                                                        or Programmable THRE
                                                                                        Mode not enabled) or
                                                                                        Transmit FIFO above
                                                                                        threshold (FIFOs and
                                                                                        Programmable THRE
                                                                                        Mode enabled).

           Modem Status     Fourth               Clear to send or data set ready or ring     Reading the Modem
                                                 indicator or data carrier detect. If auto   status Register.
                                                 flow control mode is enabled, a change
                                                 in CTS (that is, DCTS set) does not
                                                 cause an interrupt.


               You can enable the interrupt types with the interrupt enable register (IER_DLH).
               Note: Received Data Available" and "Character Timeout Indication" are enabled by a single bit in the
                     IER_DLH register, because they have the same priority.
               Once an interrupt is signaled, you can determine the interrupt source by reading the Interrupt Identity
               Register (IIR).

      Programmable THRE Interrupt
               The UART has a programmable THRE interrupt mode to increase system performance. You enable the
               programmable THRE interrupt mode with the interrupt enable register (IER_DLH.PTIME). When the
               THRE mode is enabled, THRE interrupts and the dma_tx_req signal are active at and below a
               programmed transmit FIFO buffer empty threshold level, as shown in the flowchart. †




Altera Corporation                                                                                             UART Controller

                                                                                                             Send Feedback
<!-- p.22-9 (pdf 3078) -->
cv_5v4
2020.02.28                                                                              Programmable THRE Interrupt      22-9

      Figure 22-6: Programmable THRE Interrupt


                                                          Clear INTR




                                                        FIFO Level > TX       yes
                                                        Empty Trigger?

                                                                no



                                                         THRE Interrupt            no
                                                           Enabled?

                                                                yes



                                                           Set INTR




                                                        FIFO Level > TX       no
                                                        Empty Trigger?

                                                                yes


              The threshold level is programmed into FCR.TET. The available empty thresholds are empty, 2, ¼, and ½.
              The optimum threshold value depends on the system's ability to begin a new transmission sequence in a
              timely manner. However, one of these thresholds should prove optimum in increasing system performance
              by preventing the transmit FIFO buffer from running empty.
              In addition to the interrupt change, line status register (LSR.THRE) also switches from indicating that the
              transmit FIFO buffer is empty, to indicating that the FIFO buffer is full. This change allows software to fill
              the FIFO buffer for each transmit sequence by polling LSR.THRE before writing another character. This
              directs the UART to fill the transmit FIFO buffer whenever an interrupt occurs and there is data to
              transmit, instead of waiting until the FIFO buffer is completely empty. Waiting until the FIFO buffer is
              empty reduces performance whenever the system is too busy to respond immediately. You can increase
              system efficiency when this mode is enabled in combination with automatic flow control.
              When not selected or disabled, THRE interrupts and LSR.THRE function normally, reflecting an empty
              THR or FIFO buffer.




 UART Controller                                                                                               Altera Corporation

         Send Feedback
<!-- p.22-10 (pdf 3079) -->
                                                                                                                    cv_5v4
    22-10      DMA Controller Operation                                                                          2020.02.28

      Figure 22-7: Interrupt Generation without Programmable THRE Interrupt Mode


                                                         Clear INTR




                                                           TX FIFO       no
                                                           Empty?

                                                               yes


                                                            THRE
                                                                              no
                                                          Interrupt
                                                          Enabled?
                                                                 yes


                                                           Set INTR
                                                     (INTR Is Asserted If
                                                   There Are No Interrupts)



                                                         TX FIFO Not     no
                                                           Empty?

                                                               yes




      DMA Controller Operation
               The UART controller includes a DMA controller interface to indicate when the receive FIFO buffer data is
               available or when the transmit FIFO buffer requires data. The DMA requires two channels, one for
               transmit and one for receive. The UART controller supports both single and burst transfers.
               The FIFO buffer depth (FIFO_DEPTH) for both the RX and TX buffers in the UART controller is 128
               entries.
               Related Information
               DMA Controller on page 17-1
               For more information, refer to the DMA Controller chapter.




Altera Corporation                                                                                       UART Controller

                                                                                                        Send Feedback
<!-- p.22-11 (pdf 3080) -->
cv_5v4
2020.02.28                                                                                Transmit FIFO Underflow     22-11

      Transmit FIFO Underflow
              During UART serial transfers, transmit FIFO requests are made to the DMA controller whenever the
              number of entries in the transmit FIFO is less than or equal to the decoded level of the Transmit Empty
              Trigger (TET) field in the FIFO Control Register (FCR), also known as the watermark level. The DMA
              controller responds by writing a burst of data to the transmit FIFO buffer, of length specified as DMA
              burst length. †
              Data should be fetched from the DMA often enough for the transmit FIFO to perform serial transfers
              continuously, that is, when the FIFO begins to empty, another DMA request should be triggered.
              Otherwise, the FIFO will run out of data (underflow) causing a STOP to be inserted on the UART bus. To
              prevent this condition, you must set the watermark level correctly. †
              Related Information
              DMA Controller on page 17-1
              For more information, refer to the DMA Controller chapter.

      Transmit Watermark Level
              Consider the example where the following assumption is made: †
              DMA burst length = FIFO_DEPTH - decoded watermark level of IIR_FCR.TET †
              Here the number of data items to be transferred in a DMA burst is equal to the empty space in the
              transmit FIFO. Consider the following two different watermark level settings: †

      IIR_FCR.TET = 1
              IIR_FCR.TET = 1 decodes to a watermark level of 16.

              •    Transmit FIFO watermark level = decoded watermark level of IIR_FCR.TET = 16 †
              •    DMA burst length = FIFO_DEPTH - decoded watermark level of IIR_FCR.TET = 112 †
              •    UART transmit FIFO_DEPTH = 128 †
              •    Block transaction size = 448†
      Figure 22-8: Transmit FIFO Watermark Level = 16

                                                    Transmit
                                                   FIFO Buffer

                                FIFO_DEPTH = 128
                                                                    FIFO_DEPTH - IIR_FCR.TET = 112
                                                      Empty
                                                                                                               DMA
               Transmit FIFO                                                                    Data In      Controller
             Watermark Level                                        Decoded watermark
                    Data Out                           Full         level of IIR_FCR.TET = 16


              The number of burst transactions needed equals the block size divided by the number of data items per
              burst:
              Block transaction size/DMA burst length = 448/112 = 4



 UART Controller                                                                                             Altera Corporation

         Send Feedback
<!-- p.22-12 (pdf 3081) -->
                                                                                                                           cv_5v4
    22-12      IIR_FCR.TET = 3                                                                                          2020.02.28

               The number of burst transactions in the DMA block transfer is 4. But the watermark level, decoded level
               of IIR_FCR.TET, is quite low. Therefore, the probability of transmit underflow is high where the UART
               serial transmit line needs to transmit data, but there is no data left in the transmit FIFO. This occurs
               because the DMA has not had time to service the DMA request before the FIFO becomes empty.

      IIR_FCR.TET = 3
               IIR_FCR.TET = 3 decodes to a watermark level of 64.

               •     Transmit FIFO watermark level = decoded watermark level of IIR_FCR.TET = 64 †
               •     DMA burst length = FIFO_DEPTH - decoded watermark level of IIR_FCR.TET = 64†
               •     UART transmit FIFO_DEPTH = 128 †
               •     Block transaction size = 448 †
      Figure 22-9: Transmit FIFO Watermark Level = 64

                                                     Transmit
                                                    FIFO Buffer
                                 FIFO_DEPTH = 128      Empty
                                                                    FIFO_DEPTH - IIR_FCR.TET = 64

               Transmit FIFO                                        Decoded watermark                            DMA
             Watermark Level                            Full                                        Data In
                                                                    level of IIR_FCR.TET = 64                  Controller
                   Data Out



               Number of burst transactions in block: †
               Block transaction size/DMA burst length = 448/64 = 7 †
               In this block transfer, there are 15 destination burst transactions in a DMA block transfer. But the
               watermark level, decoded level of IIR_FCR.TET, is high. Therefore, the probability of UART transmit
               underflow is low because the DMA controller has plenty of time to service the destination burst transac‐
               tion request before the UART transmit FIFO becomes empty. †
               Thus, the second case has a lower probability of underflow at the expense of more burst transactions per
               block. This provides a potentially greater amount of bursts per block and worse bus utilization than the
               former case. †
               Therefore, the goal in choosing a watermark level is to minimize the number of transactions per block,
               while at the same time keeping the probability of an underflow condition to an acceptable level. In
               practice, this is a function of the ratio of the rate at which the UART transmits data to the rate at which the
               DMA can respond to destination burst requests. †

      Transmit FIFO Overflow
               Setting the DMA burst length to a value greater than the watermark level that triggers the DMA request
               might cause overflow when there is not enough space in the transmit FIFO to service the destination burst
               request. Therefore, the following equation must be adhered to in order to avoid overflow: †
               DMA burst length <= FIFO_DEPTH - decoded watermark level of IIR_FCR.TET




Altera Corporation                                                                                             UART Controller

                                                                                                              Send Feedback
<!-- p.22-13 (pdf 3082) -->
cv_5v4
2020.02.28                                                                                Receive FIFO Overflow     22-13

              In case 2: decoded watermark level of IIR_FCR.TET = 64, the amount of space in the transmit FIFO at the
              time of the burst request is made is equal to the DMA burst length. Thus, the transmit FIFO may be full,
              but not overflowed, at the completion of the burst transaction. †
              Therefore, for optimal operation, DMA burst length must be set at the FIFO level that triggers a transmit
              DMA request; that is: †
              DMA burst length = FIFO_DEPTH - decoded watermark level of IIR_FCR.TET
              Adhering to this equation reduces the number of DMA bursts needed for block transfer, and this in turn
              improves bus utilization. †
              The transmit FIFO will not be full at the end of a DMA burst transfer if the UART controller has success‐
              fully transmitted one data item or more on the UART serial transmit line during the transfer. †

      Receive FIFO Overflow
              During UART serial transfers, receive FIFO requests are made to the DMA whenever the number of
              entries in the receive FIFO is at or above the decoded level of Receive Trigger (RT) field in the FIFO
              Control Register (IIR_FCR). This is known as the watermark level. The DMA responds by fetching a burst
              of data from the receive FIFO. †
              Data should be fetched by the DMA often enough for the receive FIFO to accept serial transfers continu‐
              ously, that is, when the FIFO begins to fill, another DMA transfer is requested. Otherwise the FIFO will fill
              with data (overflow). To prevent this condition, the user must set the watermark level correctly. †

      Receive Watermark Level
              Similar to choosing the transmit watermark level described earlier, the receive watermark level, decoded
              watermark level of IIR_FCR.RT, should be set to minimize the probability of overflow, as shown in the
              Receive FIFO Buffer diagram. It is a tradeoff between the number of DMA burst transactions required per
              block versus the probability of an overflow occurring. †

      Receive FIFO Underflow
              Setting the source transaction burst length greater than the watermark level can cause underflow where
              there is not enough data to service the source burst request. Therefore, the following equation must be
              adhered to avoid underflow: †
              DMA burst length = decoded watermark level of IIR_FCR.RT + 1
              If the number of data items in the receive FIFO is equal to the source burst length at the time of the burst
              request is made, the receive FIFO may be emptied, but not underflowed, at the completion of the burst
              transaction. For optimal operation, DMA burst length should be set at the watermark level, decoded
              watermark level of IIR_FCR.RT. †
              Adhering to this equation reduces the number of DMA bursts in a block transfer, which in turn can avoid
              underflow and improve bus utilization. †
              The receive FIFO will not be empty at the end of the source burst transaction if the UART controller has
              successfully received one data item or more on the UART serial receive line during the burst. †




 UART Controller                                                                                           Altera Corporation

         Send Feedback
<!-- p.22-14 (pdf 3083) -->
                                                                                                                                   cv_5v4
    22-14      UART Controller Address Map and Register Definitions                                                             2020.02.28

      Figure 22-10: Receive FIFO Buffer

                                                         Receive
                                                       FIFO Buffer

                                                          Empty

                Receive FIFO                                                                                         DMA
               Watermark Level                                                                 Data Out            Controller
                                                                           Decoded watermark
                                                             Full
                        Data In                                            level of IIR_FCR.RT




      UART Controller Address Map and Register Definitions
               The address map and register definitions for the HPS-FPGA bridges consist of the following regions:
               • UART Module 0
               • UART Module 1
               Related Information
               • Introduction to the Hard Processor System on page 2-1
                 For more information, refer to the Introduction to the Hard Processor System chapter.
               • https://www.intel.com/content/www/us/en/programmable/hps/cyclone-v/hps.html

      UART Module Address Map
               Registers in the UART module


                                Module Instance                                                  Base Address
            uart0                                                        0xFFC02000

            uart1                                                        0xFFC03000


            UART Module

                     Register               Offset    Width Acces          Reset Value                    Description
                                                              s
            rbr_thr_dll on page               0x0       32          RW         0x0           Rx Buffer, Tx Holding, and
            22-15                                                                            Divisor Latch Low
            ier_dlh on page 22-               0x4       32          RW         0x0           Interrupt Enable and Divisor
            17                                                                               Latch High
            iir on page 22-19                 0x8       32          RO         0x1           Interrupt Identity Register (when
                                                                                             read)
            fcr on page 22-20                 0x8       32          WO         0x0           FIFO Control (when written)


Altera Corporation                                                                                                   UART Controller

                                                                                                                    Send Feedback
<!-- p.22-15 (pdf 3084) -->
cv_5v4
2020.02.28                                                                                              rbr_thr_dll     22-15

                     Register              Offset     Width Acces      Reset Value                  Description
                                                              s
             lcr on page 22-23              0xC        32       RW         0x0        Line Control Register (When
                                                                                      Written)
             mcr on page 22-25              0x10       32       RW         0x0        Modem Control Register
             lsr on page 22-28              0x14       32       RO         0x60       Line Status Register
             msr on page 22-31              0x18       32       RO         0x0        Modem Status Register
             scr on page 22-35              0x1C       32       RW         0x0        Scratchpad Register
             srbr on page 22-35             0x30       32       RW         0x0        Shadow Receive Buffer Register
             sthr on page 22-36             0x34       32       RW         0x0        Shadow Transmit Buffer Register
             far on page 22-37              0x70       32       RW         0x0        FIFO Access Register
             tfr on page 22-38              0x74       32       RO         0x0        Transmit FIFO Read Register
             RFW on page 22-39              0x78       32       WO         0x0        Receive FIFO Write
             usr on page 22-40              0x7C       32       RO         0x6        UART Status Register
             tfl on page 22-42              0x80       32       RO         0x0        Transmit FIFO Level
             rfl on page 22-42              0x84       32       RO         0x0        Receive FIFO Level Write
             srr on page 22-43              0x88       32       WO         0x0        Software Reset Register
             srts on page 22-44             0x8C       32       RW         0x0        Shadow Request to Send
             sbcr on page 22-45             0x90       32       RW         0x0        Shadow Break Control Register
             sdmam on page 22-46            0x94       32       RW         0x0        Shadow DMA Mode
             sfe on page 22-47              0x98       32       RW         0x0        Shadow FIFO Enable
             srt on page 22-48              0x9C       32       RW         0x0        Shadow Rx Trigger
             stet on page 22-49             0xA0       32       RW         0x0        Shadow Tx Empty Trigger
             htx on page 22-50              0xA4       32       RW         0x0        Halt Tx
             dmasa on page 22-51            0xA8       32       WO         0x0        DMA Software Acknowledge
             cpr on page 22-52              0xF4       32       RO      0x373F32      Component Parameter Register
             ucv on page 22-54              0xF8       32       RO     0x3331312A     Component Version
             ctr on page 22-55              0xFC       32       RO     0x44570110     Component Type Register


      rbr_thr_dll
                This is a multi-function register. This register holds receives and transmit data and controls the least-
                signficant 8 bits of the baud rate divisor.


                      Module Instance                       Base Address                        Register Address
             uart0                                   0xFFC02000                    0xFFC02000

             uart1                                   0xFFC03000                    0xFFC03000



 UART Controller                                                                                               Altera Corporation

         Send Feedback
<!-- p.22-16 (pdf 3085) -->
                                                                                                                     cv_5v4
    22-16        rbr_thr_dll                                                                                      2020.02.28

                 Offset: 0x0
                 Access: RW
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.

                                                              Bit Fields

            31       30        29    28        27   26   25   24      23   22   21     20      19    18    17       16

                                                              Reserved

            15       14        13    12        11   10   9    8        7   6     5     4       3     2     1        0

                                    Reserved                                                value
                                                                                            RW 0x0




Altera Corporation                                                                                         UART Controller

                                                                                                          Send Feedback
<!-- p.22-17 (pdf 3086) -->
cv_5v4
2020.02.28                                                                                                       ier_dlh    22-17

             rbr_thr_dll Fields

             Bit                 Name                                     Description                            Access    Reset
             7:0      value                        Receive Buffer Register: This register contains the            RW        0x0
                                                   data byte received on the serial input port (uart_rxd).
                                                   The data in this register is valid only if the Data Ready
                                                   ( bit [0] in the Line Status Register(LSR)) is set to 1. If
                                                   FIFOs are disabled(bit[0] of Register FCR is set to 0)
                                                   the data in the RBR must be read before the next data
                                                   arrives, otherwise it will be overwritten, resulting in
                                                   an overrun error. If FIFOs are enabled(bit [0] of
                                                   Register FCR is set to 1) this register accesses the head
                                                   of the receive FIFO. If the receive FIFO is full, and
                                                   this register is not read before the next data character
                                                   arrives, then the data already in the FIFO will be
                                                   preserved but any incoming data will be lost. An
                                                   overrun error will also occur. Transmit Holding
                                                   Register: This register contains data to be transmitted
                                                   on the serial output port. Data should only be written
                                                   to the THR when the THR Empty bit [5] of the LSR
                                                   Register is set to 1. If FIFOs are disabled (bit [0] of
                                                   Register FCR) is set to 0 and THRE is set to 1, writing
                                                   a single character to the THR clears the THRE. Any
                                                   additional writes to the THR before the THRE is set
                                                   again causes the THR data to be overwritten. If
                                                   FIFO's are enabled bit [0] of Register FCR is set to 1
                                                   and THRE is set up to 128 characters of data may be
                                                   written to the THR before the FIFO is full. Any
                                                   attempt to write data when the FIFO is full results in
                                                   the write data being lost. Divisor Latch Low: This
                                                   register makes up the lower 8-bits of a 16-bit, Read/
                                                   write, Divisor Latch register that contains the baud
                                                   rate divisor for the UART. This register may only be
                                                   accessed when the DLAB bit [7] of the LCR Register
                                                   is set to 1. The output baud rate is equal to the serial
                                                   clock l4_sp_clk frequency divided by sixteen times
                                                   the value of the baud rate divisor, as follows: baud rate
                                                   = (serial clock freq) / (16 * divisor) Note that with the
                                                   Divisor Latch Registers (DLL and DLH) set to zero,
                                                   the baud clock is disabled and no serial communica‐
                                                   tions will occur. Also, once the DLL is set, at least 8
                                                   l4_sp_clk clock cycles should be allowed to pass
                                                   before transmitting or receiving data.


      ier_dlh
                   This is a multi-function register. This register enables/disables receive and transmit interrupts and also
                   controls the most-significant 8-bits of the baud rate divisor. Divisor Latch High Register: This register is
                   accessed when the DLAB bit [7] of the LCR Register is set to 1.Bits[7:0] contain the high order 8-bits of the
                   baud rate divisor.The output baud rate is equal to the serial clock l4_sp_clk frequency divided by sixteen
                   times the value of the baud rate divisor, as follows: baud rate = (serial clock freq) / (16 * divisor): Note that

 UART Controller                                                                                                   Altera Corporation

         Send Feedback
<!-- p.22-18 (pdf 3087) -->
                                                                                                                                           cv_5v4
    22-18         ier_dlh                                                                                                               2020.02.28

                  with the Divisor Latch Registers (DLLand DLH) set to zero, the baud clock is disabled and no serial
                  communications will occur. Also, once the DLL is set, at least 8 l4_sp_clk clock cycles should be allowed to
                  pass before transmitting or receiving data. Interrupt Enable Register: This register may only be accessed
                  when the DLAB bit [7] of the LCR Register is set to 0.Allows control of the Interrupt Enables for transmit
                  and receive functions.


                       Module Instance                                Base Address                            Register Address
            uart0                                           0xFFC02000                          0xFFC02004

            uart1                                           0xFFC03000                          0xFFC03004


                  Offset: 0x4
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                         Bit Fields

            31        30        29      28       27   26       25       24       23     22       21     20     19     18         17       16

                                                                        Reserved

            15        14        13      12       11   10       9         8        7      6       5      4       3     2          1        0

                                      Reserved                                 ptime   dlh6     dlh5   dlh4   edssi elsi_ etbei        erbfi_
                                                                               _dlh7                          _dhl3 dhl2 _dlhl          dlh0
                                                                                         RW      RW     RW
                                                                                 RW     0x0     0x0    0x0      RW    RW       RW      RW 0x0
                                                                                0x0                            0x0   0x0      0x0



            ier_dlh Fields

            Bit                      Name                                         Description                              Access      Reset
            7        ptime_dlh7                       Divisor Latch High Register: Bit 7 of DLH value.                      RW          0x0
                                                      Interrupt Enable Register: This is used to enable/
                                                      disable the generation of THRE Interrupt.

                                                       Value                           Description
                                                      0x0           disable tx-hold-reg-empty interrupt
                                                      0x1           enable tx-hold-reg-empty interrupt

            6        dlh6                             Bit 6 of DLH value.                                                   RW          0x0

            5        dlh5                             Bit 5 of DLH value.                                                   RW          0x0

            4        dlh4                             Bit 4 of DLH value.                                                   RW          0x0




Altera Corporation                                                                                                               UART Controller

                                                                                                                              Send Feedback
<!-- p.22-19 (pdf 3088) -->
cv_5v4
2020.02.28                                                                                                     iir   22-19

             Bit                Name                                      Description                    Access      Reset
             3       edssi_dhl3                  Divisor Latch High Register: Bit 3 of DLH value.         RW          0x0
                                                 Interrupt Enable Register: This is used to enable/
                                                 disable the generation of Modem Status Interrupts.
                                                 This is the fourth highest priority interrupt.

                                                   Value                       Description
                                                 0x0           disable modem status interrupt
                                                 0x1           enable modem status interrupt

             2       elsi_dhl2                   Divisor Latch High Register: Bit 2 of DLH value.         RW          0x0
                                                 Interrupt Enable Register: This is used to enable/
                                                 disable the generation of Receiver Line Status
                                                 Interrupt. This is the highest priority interrupt.

                                                   Value                        Description
                                                 0x0            Disable interrupt line stat
                                                 0x1            Enable interrupt line stat

             1       etbei_dlhl                  Divisor Latch High Register: Bit 1 of DLH value.         RW          0x0
                                                 Interrupt Enable Register: Enable Transmit Holding
                                                 Register Empty Interrupt. This is used to enable/
                                                 disable the generation of Transmitter Holding
                                                 Register Empty Interrupt. This is the third highest
                                                 priority interrupt.

                                                        Value                        Description
                                                 0x0                    Tx disable
                                                 0x1                    Tx enable

             0       erbfi_dlh0                  Divisor Latch High Register: Bit 0 of DLH value.         RW          0x0
                                                 Interrupt Enable Register: Used to enable/disable the
                                                 generation of the Receive Data Available Interrupt
                                                 and the Character Timeout Interrupt(if FIFO's
                                                 enabled). These are the second highest priority
                                                 interrupts.

                                                       Value                     Description
                                                 0x0               Interrupt Disable
                                                 0x1               Interrupt Enable



      iir
                   Returns interrupt identification and FIFO enable/disable when read.



 UART Controller                                                                                           Altera Corporation

            Send Feedback
<!-- p.22-20 (pdf 3089) -->
                                                                                                                                              cv_5v4
    22-20         fcr                                                                                                                      2020.02.28

                         Module Instance                             Base Address                                Register Address
            uart0                                            0xFFC02000                          0xFFC02008

            uart1                                            0xFFC03000                          0xFFC03008


                  Offset: 0x8
                  Access: RO
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                       Bit Fields

            31           30      29      28       27   26      25      24      23        22       21        20    19     18         17       16

                                                                       Reserved

            15           14      13      12       11   10       9      8        7        6         5        4      3     2          1        0

                                       Reserved                                     fifoen        Reserved                      id
                                                                                    RO 0x0                                    RO 0x1



            iir Fields

            Bit                       Name                                      Description                                   Access      Reset
            7:6         fifoen                         This is used to indicate whether the FIFO's are                         RO          0x0
                                                       enabled or disabled.

                                                             Value                            Description
                                                       0x0                  FIFO disabled
                                                       0x3                  FIFO enabled

            3:0         id                             This indicates the highest priority pending interrupt.                  RO          0x1

                                                            Value                        Description
                                                       0x0            Modem status
                                                       0x1            No Interrupt pending
                                                       0x2            THR empty
                                                       0x4            Receive data available
                                                       0x6            Receive line status
                                                       0xc            Character timeout



      fcr
                  Controls FIFO Operations when written.


Altera Corporation                                                                                                                  UART Controller

                                                                                                                                 Send Feedback
<!-- p.22-21 (pdf 3090) -->
cv_5v4
2020.02.28                                                                                                                       fcr    22-21

                        Module Instance                             Base Address                                Register Address
             uart0                                           0xFFC02000                        0xFFC02008

             uart1                                           0xFFC03000                        0xFFC03008


                   Offset: 0x8
                   Access: WO
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                      Bit Fields

             31        30        29      28       27   26      25     24      23          22    21         20    19     18         17     16

                                                                      Reserved

             15        14        13      12       11   10      9      8        7          6     5          4      3      2         1      0

                                       Reserved                                      rt              tet        dmam   xfifo rfifo      fifoe
                                                                                                                         r     r
                                                                                   WO 0x0        WO 0x0           WO                    WO 0x0
                                                                                                                 0x0    WO       WO
                                                                                                                       0x0      0x0



             fcr Fields

             Bit                      Name                                     Description                                   Access     Reset
             7:6      rt                               This register is configured to implement FIFOs.                        WO         0x0
                                                       Bits[7:6], Rx Trigger (or RT): This is used to select the
                                                       trigger level in the receiver FIFO at which the
                                                       Received Data Available Interrupt will be generated.
                                                       In auto flow control mode it is used to determine
                                                       when the uart_rts_n signal will be de-asserted. It also
                                                       determines when the uart_dma_rx_req_n signal will
                                                       be asserted when in certain modes of operation.

                                                            Value                         Description
                                                       0x0           one character in fifo
                                                       0x1           FIFO 1/4 full
                                                       0x2           FIFO 1/2 full
                                                       0x3           FIFO 2 less than full




 UART Controller                                                                                                               Altera Corporation

         Send Feedback
<!-- p.22-22 (pdf 3091) -->
                                                                                                              cv_5v4
    22-22         fcr                                                                                      2020.02.28

            Bit                Name                        Description                        Access      Reset
            5:4         tet           This is used to select the empty threshold level at      WO          0x0
                                      which the THRE Interrupts will be generated when
                                      the mode is active. It also determines when the uart
                                      DMA transmit request signal uart_dma_tx_req_n
                                      will be asserted when in certain modes of operation.

                                         Value                    Description
                                      0x0         FIFO empty
                                      0x1         Two characters in FIFO
                                      0x2         FIFO 1/4 full
                                      0x3         FIFO 1/2 full

            3           dmam          This determines the DMA signalling mode used for         WO          0x0
                                      the uart_dma_tx_req_n and uart_dma_rx_req_n
                                      output signals when additional DMA handshaking
                                      signals are not selected. DMA mode 0 supports single
                                      DMA data transfers at a time. In mode 0, the uart_
                                      dma_tx_req_n signal goes active low under the
                                      following conditions: -When the Transmitter Holding
                                      Register is empty in non-FIFO mode. -When the
                                      transmitter FIFO is empty in FIFO mode with
                                      Programmable THRE interrupt mode disabled. -
                                      When the transmitter FIFO is at or below the
                                      programmed threshold with Programmable THRE
                                      interrupt mode enabled. It goes inactive under the
                                      following conditions -When a single character has
                                      been written into the Transmitter Holding Register or
                                      transmitter FIFO with Programmable THRE
                                      interrupt mode disabled. -When the transmitter FIFO
                                      is above the threshold with Programmable THRE
                                      interrupt mode enabled. DMA mode 1 supports
                                      multi-DMA data transfers, where multiple transfers
                                      are made continuously until the receiver FIFO has
                                      been emptied or the transmit FIFO has been filled. In
                                      mode 1 the uart_dma_tx_req_n signal is asserted
                                      under the following conditions: -When the
                                      transmitter FIFO is empty with Programmable THRE
                                      interrupt mode disabled. -When the transmitter FIFO
                                      is at or below the programmed threshold with
                                      Programmable THRE interrupt mode enabled.

                                        Value                     Description
                                      0x0        Single DMA Transfer Mode
                                      0x1        Multiple DMA Transfer Mode




Altera Corporation                                                                                  UART Controller

                                                                                                 Send Feedback
<!-- p.22-23 (pdf 3092) -->
cv_5v4
2020.02.28                                                                                                            lcr   22-23

             Bit                 Name                                   Description                             Access      Reset
             2        xfifor                     Resets the control portion of the transmit FIFO and             WO          0x0
                                                 treats the FIFO as empty. This will also de-assert the
                                                 DMA Tx request and single signals when additional
                                                 DMA handshaking is used. Note that this bit is 'self-
                                                 clearing' and it is not necessary to clear this bit.

                                                   Value                      Description
                                                 0x0        No Reset of Tx FIFO Control
                                                 0x1        Resets Tx FIFO Control

             1        rfifor                     Resets the control portion of the receive FIFO and              WO          0x0
                                                 treats the FIFO as empty. This will also de-assert the
                                                 DMA Rxrequest and single signals. Note that this bit
                                                 is self-clearing' and it is not necessary to clear this bit.

                                                   Value                      Description
                                                 0x0        No Reset of Rx FIFO Control
                                                 0x1        Resets of Rx FIFO Control

             0        fifoe                      Enables/disables the transmit (Tx) and receive (Rx )            WO          0x0
                                                 FIFO's. Whenever the value of this bit is changed both
                                                 the Tx and Rx controller portion of FIFO's will be
                                                 reset.

                                                       Value                     Description
                                                 0x0               FIFOs disabled
                                                 0x1               FIFOs enabled



      lcr
                   Formats serial data.


                        Module Instance                        Base Address                         Register Address
             uart0                                     0xFFC02000                     0xFFC0200C

             uart1                                     0xFFC03000                     0xFFC0300C


                   Offset: 0xC
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.



 UART Controller                                                                                                  Altera Corporation

         Send Feedback
<!-- p.22-24 (pdf 3093) -->
                                                                                                                                          cv_5v4
    22-24         lcr                                                                                                                  2020.02.28

                                                                     Bit Fields

            31           30     29      28       27   26     25      24       23    22       21        20   19     18         17          16

                                                                     Reserved

            15           14     13      12       11   10      9      8        7      6        5        4     3     2          1           0

                                      Reserved                              dlab   break Reser     eps      pen   stop              dls
                                                                                          ved
                                                                              RW     RW             RW       RW    RW              RW 0x0
                                                                             0x0    0x0            0x0      0x0   0x0



            lcr Fields

            Bit                      Name                                     Description                               Access        Reset
            7           dlab                          Used to enable reading and writing of the Divisor                  RW            0x0
                                                      Latch register (DLL and DLH) to set the baud rate of
                                                      the UART. This bit must be cleared after initial baud
                                                      rate setup in order to access other registers.

            6           break                         This is used to cause a break condition to be                      RW            0x0
                                                      transmitted to the receiving device. If set to one the
                                                      serial output is forced to the spacing (logic 0) state.
                                                      When not in Loopback Mode, as determined by
                                                      MCR[4], the sout line is forced low until the Break bit
                                                      is cleared. When in Loopback Mode, the break
                                                      condition is internally looped back to the receiver and
                                                      the sir_out_n line is forced low.

            4           eps                           This is used to select between even and odd parity,                RW            0x0
                                                      when parity is enabled (PEN set to one). If set to one,
                                                      an even number of logic '1's is transmitted or checked.
                                                      If set to zero, an odd number of logic '1's is
                                                      transmitted or checked.

                                                             Value                        Description
                                                      0x0                   odd parity
                                                      0x1                   even parity

            3           pen                           This bit is used to enable and disable parity                      RW            0x0
                                                      generation and detection in a transmitted and
                                                      received data character.

                                                            Value                        Description
                                                      0x0                 parity disabled
                                                      0x1                 parity enabled




Altera Corporation                                                                                                            UART Controller

                                                                                                                           Send Feedback
<!-- p.22-25 (pdf 3094) -->
cv_5v4
2020.02.28                                                                                                        mcr      22-25

             Bit                  Name                                    Description                          Access     Reset
             2       stop                        Number of stop bits. Used to select the number of               RW        0x0
                                                 stop bits per character that the peripheral will
                                                 transmit and receive.Note that regardless of the
                                                 number of stop bits selected the receiver will only
                                                 check the first stop bit.

                                                  Value                        Description
                                                 0x0       one stop bit
                                                 0x1       1.5 stop bits when DLS (LCR[1:0]) is zero

             1:0     dls                         Data Length Select.Selects the number of data bits per          RW        0x0
                                                 character that the peripheral will transmit and
                                                 receive.

                                                          Value                     Description
                                                 0x0                  5 bits
                                                 0x1                  6 bits
                                                 0x2                  7 bits
                                                 0x3                  8 bits



      mcr
                   Reports various operations of the modem signals


                        Module Instance                       Base Address                           Register Address
             uart0                                     0xFFC02000                       0xFFC02010

             uart1                                     0xFFC03000                       0xFFC03010


                   Offset: 0x10
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.




 UART Controller                                                                                                  Altera Corporation

         Send Feedback
<!-- p.22-26 (pdf 3095) -->
                                                                                                                                           cv_5v4
    22-26         mcr                                                                                                                   2020.02.28

                                                                        Bit Fields

            31          30   29      28    27        26       25       24       23     22       21     20      19     18         17       16

                                                                       Reserved

            15          14   13      12    11        10       9        8         7     6        5       4      3      2          1        0

                                          Reserved                                             afce   loopb   out2   out1     rts        dtr
                                                                                                       ack
                                                                                                RW             RW     RW       RW      RW 0x0
                                                                                               0x0      RW    0x0    0x0      0x0
                                                                                                       0x0



            mcr Fields

            Bit                   Name                                           Description                               Access      Reset
            5        afce                        When FIFOs are enabled, the Auto Flow Control                              RW          0x0
                                                 enable bits are active.

                                                      Value                          Description
                                                     0x0           Auto Flow Control Mode disabled
                                                     0x1           Auto Flow Control Mode enabled

            4        loopback                    This is used to put the UART into a diagnostic mode                        RW          0x0
                                                 for test purposes. If UART mode is NOT active, bit
                                                 [6] of the modem control register MCR is set to zero,
                                                 data on the sout line is held high, while serial data
                                                 output is looped back to the sin line, internally. In this
                                                 mode all the interrupts are fully functional. Also, in
                                                 loopback mode, the modem control inputs (uart_dsr_
                                                 n, uart_cts_n, uart_ri_n, uart_dcd_n) are
                                                 disconnected and the modem control outputs (uart_
                                                 dtr_n, uart_rts_n, uart_out1_n, uart_out2_n) are
                                                 loopedback to the inputs, internally.

            3        out2                        This is used to directly control the user-designated                       RW          0x0
                                                 uart_out2_n output. The value written to this location
                                                 is inverted and driven out on uart_out2_n Note: In
                                                 Loopback mode bit 4 of the modem control register
                                                 (MCR) is set to one, the uart_out2_n output is held
                                                 inactive high while the value of this location is
                                                 internally looped back to an input.

                                                      Value                          Description
                                                     0x0           uart_out2_n de-asserted (logic 1)
                                                     0x1           uart_out2_n asserted (logic 0)




Altera Corporation                                                                                                               UART Controller

                                                                                                                              Send Feedback
<!-- p.22-27 (pdf 3096) -->
cv_5v4
2020.02.28                                                                                    mcr     22-27

             Bit          Name                        Description                          Access    Reset
             2     out1          The value written to this location is inverted and         RW        0x0
                                 driven out on uart_out1_n pin. Note that in
                                 Loopback mode (MCR[4] set to one), the uart_out1_
                                 n output is held inactive high while the value of this
                                 location is internally looped back to an input.

                                  Value                    Description
                                 0x0      uart_out1_n de-asserted (logic 1)
                                 0x1      uart_out1_n asserted (logic 0)

             1     rts           This is used to directly control the Request to Send       RW        0x0
                                 (uart_rts_n) output. The Request to Send (uart_rts_n)
                                 output is used to inform the modem or data set that
                                 the UART is ready to exchange data. When Auto RTS
                                 Flow Control is not enabled (MCR[5] set to zero), the
                                 uart_rts_n signal is set low by programming MCR[1]
                                 (RTS) to a high. If Auto Flow Control is active
                                 (MCR[5] set to one) and FIFO's enable (FCR[0] set to
                                 one), the uart_rts_n output is controlled in the same
                                 way, but is also gated with the receiver FIFO
                                 threshold trigger (uart_rts_n is inactive high when
                                 above the threshold). The uart_rts_n signal will be de-
                                 asserted when MCR[1] is set low. Note that in
                                 Loopback mode (MCR[4] set to one), the uart_rts_n
                                 output is held inactive high while the value of this
                                 location is internally looped back to an input.

                                  Value                    Description
                                 0x0       uart_rts_n de-asserted (logic 1)
                                 0x1       uart_rts_n asserted (logic 0)

             0     dtr           This is used to directly control the Data Terminal         RW        0x0
                                 Ready output. The value written to this location is
                                 inverted and driven out on uart_dtr_n, that is: The
                                 Data Terminal Ready output is used to inform the
                                 modem or data set that the UART is ready to establish
                                 communications. Note that Loopback mode bit [4] of
                                 MCR is set to one, the uart_dtr_n output is held
                                 inactive high while the value of this location is
                                 internally looped back to an input.

                                  Value                    Description
                                 0x0       uart_dtr_n de-asserted (logic 1)
                                 0x1       uart_dtr_n asserted (logic 0)




 UART Controller                                                                             Altera Corporation

         Send Feedback
<!-- p.22-28 (pdf 3097) -->
                                                                                                                                      cv_5v4
    22-28         lsr                                                                                                              2020.02.28

      lsr
                  Reports status of transmit and receive.


                         Module Instance                          Base Address                          Register Address
            uart0                                          0xFFC02000                      0xFFC02014

            uart1                                          0xFFC03000                      0xFFC03014


                  Offset: 0x14
                  Access: RO
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                    Bit Fields

            31           30    29      28       27   26      25     24      23     22       21    20     19      18         17       16

                                                                    Reserved

            15           14    13      12       11   10      9      8        7     6        5      4      3       2         1        0

                                     Reserved                              rfe   temt      thre   bi     fe      pe       oe        dr
                                                                            RO     RO       RO     RO     RO      RO      RO      RO 0x0
                                                                           0x0    0x1      0x1    0x0    0x0     0x0     0x0



            lsr Fields

            Bit                     Name                                     Description                              Access      Reset
            7           rfe                          This bit is only relevant when FIFO's are enabled                 RO          0x0
                                                     (FCR[0] set to one). This is used to indicate if there is
                                                     at least one parity error, framing error, or break
                                                     indication in the FIFO. This bit is cleared when the
                                                     LSR is read and the character with the error is at the
                                                     top of the receiver FIFO and there are no subsequent
                                                     errors in the FIFO.

                                                          Value                    Description
                                                     0x0           no error in Rx FIFO
                                                     0x1           error in Rx FIFO




Altera Corporation                                                                                                          UART Controller

                                                                                                                         Send Feedback
<!-- p.22-29 (pdf 3098) -->
cv_5v4
2020.02.28                                                                                        lsr   22-29

             Bit          Name                         Description                          Access      Reset
             6     temt          If in FIFO mode and FIFO's enabled (FCR[0] set to           RO          0x1
                                 one), this bit is set whenever the Transmitter Shift
                                 Register and the FIFO are both empty. If FIFO's are
                                 disabled, this bit is set whenever the Transmitter
                                 Holding Register and the Transmitter Shift Register
                                 are both empty.

                                    Value                    Description
                                 0x0         Transmit Empty not set
                                 0x1         Transmit Empty set

             5     thre          If THRE mode is disabled (IER[7] set to zero) this bit      RO          0x1
                                 indicates that the THR or Tx FIFO is empty. This bit
                                 is set whenever data is transferred from the THR or
                                 Tx FIFO to the transmitter shift register and no new
                                 data has been written to the THR or Tx FIFO. This
                                 also causes a THRE Interrupt to occur, if the THRE
                                 Interrupt is enabled. If both THRE and FIFOs are
                                 enabled, both (IER[7] set to one and FCR[0] set to
                                 one respectively), the functionality will indicate the
                                 transmitter FIFO is full, and no longer controls THRE
                                 interrupts, which are then controlled by the FCR[5:4]
                                 thresholdsetting.

             4     bi            This is used to indicate the detection of a break           RO          0x0
                                 sequence on the serial input data. Set whenever the
                                 serial input, sin, is held in a logic 0 state for longer
                                 than the sum of start time + data bits + parity + stop
                                 bits. A break condition on serial input causes one and
                                 only one character, consisting of all zeros, to be
                                 received by the UART. The character associated with
                                 the break condition is carried through the FIFO and
                                 is revealed when the character is at the top of the
                                 FIFO. Reading the LSR clears the BI bit.




 UART Controller                                                                              Altera Corporation

         Send Feedback
<!-- p.22-30 (pdf 3099) -->
                                                                                                                cv_5v4
    22-30         lsr                                                                                        2020.02.28

            Bit              Name                         Description                           Access      Reset
            3           fe          This is used to indicate the occurrence of a framing         RO          0x0
                                    error in the receiver. A framing error occurs when the
                                    receiver does not detect a valid STOP bit in the
                                    received data. In the FIFO mode, since the framing
                                    error is associated with a character received, it is
                                    revealed when the character with the framing error is
                                    at the top of the FIFO. When a framing error occurs
                                    the UART will try to resynchronize. It does this by
                                    assuming that the error was due to the start bit of the
                                    next character and then continues receiving the other
                                    bit i.e. data, and/or parity and stop. It should be noted
                                    that the Framing Error (FE) bit(LSR[3]) will be set if a
                                    break interrupt has occurred, as indicated by a Break
                                    Interrupt BIT bit (LSR[4]). Reading the LSR clears the
                                    FE bit.

                                          Value                   Description
                                    0x0             no framing error
                                    0x1             framing error

            2           pe          This is used to indicate the occurrence of a parity          RO          0x0
                                    error in the receiver if the Parity Enable (PEN) bit
                                    (LCR[3]) is set. Since the parity error is associated
                                    with a character received, it is revealed when the
                                    character with the parity error arrives at the top of the
                                    FIFO. It should be noted that the Parity Error (PE) bit
                                    (LSR[2]) will be set if a break interrupt has occurred,
                                    as indicated by Break Interrupt (BI) bit (LSR[4]).
                                    Reading the LSR clears the PE bit.

                                          Value                     Description
                                    0x0              no parity error
                                    0x1              no parity error




Altera Corporation                                                                                    UART Controller

                                                                                                   Send Feedback
<!-- p.22-31 (pdf 3100) -->
cv_5v4
2020.02.28                                                                                                         msr      22-31

             Bit                  Name                                     Description                          Access     Reset
             1        oe                           This is used to indicate the occurrence of an overrun          RO         0x0
                                                   error. This occurs if a new data character was received
                                                   before the previous data was read. In the non-FIFO
                                                   mode, the OE bit is set when a new character arrives
                                                   in the receiver before the previous character was read
                                                   from the RBR. When this happens, the data in the
                                                   RBR is overwritten. In the FIFO mode, an overrun
                                                   error occurs when the FIFO is full and new character
                                                   arrives at the receiver. The data in the FIFO is
                                                   retained and the data in the receive shift register is
                                                   lost.Reading the LSR clears the OE bit.

                                                          Value                      Description
                                                    0x0               no overrun error
                                                    0x1               overrun error

             0        dr                           This is used to indicate that the receiver contains at         RO         0x0
                                                   least one character in the RBR or the receiver FIFO.
                                                   This bit is cleared when the RBR is read in the non-
                                                   FIFO mode, or when the receiver FIFO is empty, in
                                                   the FIFO mode.

                                                           Value                      Description
                                                    0x0                 no data ready
                                                    0x1                 data ready



      msr
                   It should be noted that whenever bits 0, 1, 2 or 3 are set to logic one, to indicate a change on the modem
                   control inputs, a modem status interrupt will be generated if enabled via the IER regardless of when the
                   change occurred. Since the delta bits (bits 0, 1, 3) can get set after a reset if their respective modem signals
                   are active (see individual bits for details), a read of the MSR after reset can be performed to prevent
                   unwanted interrupts.


                        Module Instance                            Base Address                       Register Address
             uart0                                        0xFFC02000                     0xFFC02018

             uart1                                        0xFFC03000                     0xFFC03018


                   Offset: 0x18
                   Access: RO
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.


 UART Controller                                                                                                   Altera Corporation

         Send Feedback
<!-- p.22-32 (pdf 3101) -->
                                                                                                                                   cv_5v4
    22-32         msr                                                                                                           2020.02.28

                                                                   Bit Fields

            31          30   29      28       27   26       25    24       23     22      21    20      19    18         17       16

                                                                  Reserved

            15          14   13      12       11   10       9      8        7     6        5     4      3     2          1        0

                                   Reserved                               dcd     ri      dsr   cts   ddcd   teri     ddsr      dcts
                                                                           RO     RO       RO    RO    RO     RO       RO      RO 0x0
                                                                          0x0    0x0      0x0   0x0   0x0    0x0      0x0



            msr Fields

            Bit                   Name                                      Description                            Access      Reset
            7        dcd                           This is used to indicate the current state of the                RO          0x0
                                                   modem control line uart_dcd_n. That is this bit is the
                                                   complement uart_dcd_n. When the Data Carrier
                                                   Detect input (uart_dcd_n) is asserted it is an
                                                   indication that the carrier has been detected by the
                                                   modem or data set. In Loopback Mode (MCR[4] set
                                                   to one), DCD is the same as MCR[3] (uart_out2).

                                                    Value                       Description
                                                   0x0       uart_dcd_n input is de-asserted (logic 1)
                                                   0x1       uart_dcd_n input is asserted (logic 0)

            6        ri                            This bit is used to indicate the current state of the            RO          0x0
                                                   modem control line uart_ri_n. That is this bit is the
                                                   complement uart_ri_n. When the Ring Indicator
                                                   input (uart_ri_n) is asserted it is an indication that a
                                                   telephone ringing signal has been received by the
                                                   modem or data set. In Loopback Mode bit [4] of
                                                   register MCR set to one, RI is the same as bit [2] uart_
                                                   out1_n of register MCR.

                                                    Value                       Description
                                                   0x0       uart_ri_n input is de-asserted (logic 1)
                                                   0x1       uart_ri_n input is asserted (logic 0)




Altera Corporation                                                                                                       UART Controller

                                                                                                                      Send Feedback
<!-- p.22-33 (pdf 3102) -->
cv_5v4
2020.02.28                                                                                    msr     22-33

             Bit          Name                         Description                         Access    Reset
             5     dsr           This is used to indicate the current state of the          RO        0x0
                                 modem control line uart_dsr_n. That is this bit is the
                                 complement f uart_dsr_n. When the Data Set Ready
                                 input (uart_dsr_n) is asserted it is an indication that
                                 the modem or data set is ready to establish communi‐
                                 cations with the uart. In Loopback Mode bit [4] of
                                 register MCR is set to one, DSR is the same as bit [0]
                                 (DTR) of register MCR.

                                  Value                    Description
                                 0x0      uart_dsr_n input is de-asserted (logic 1)
                                 0x1      uart_dsr_n input is asserted (logic 0)

             4     cts           This is used to indicate the current state of the          RO        0x0
                                 modem control line uart_cts_n. That is, this bit is the
                                 complement uart_cts_n. When the Clear to Send
                                 input (uart_cts_n) is asserted it is an indication that
                                 the modem or data set is ready to exchange data with
                                 the uart. In Loopback Mode bit [4] of register MCR is
                                 set to one, CTS is the same as bit [1] RTS of register
                                 MCR.

                                  Value                    Description
                                 0x0      uart_cts_n input is de-asserted (logic 1)
                                 0x1      uart_cts_n input is asserted (logic 0)

             3     ddcd          This is used to indicate that the modem control line       RO        0x0
                                 dcd_n has changed since the last time the MSR was
                                 read. Reading the MSR clears the DDCD bit. In
                                 Loopback Mode bit [4] of register MCR is set to one,
                                 DDCD reflects changes bit [3] uart_out2 of register
                                 MCR. Note: If the DDCD bit is not set and the uart_
                                 dcd_n signal is asserted (low) and a reset occurs
                                 (software or otherwise), then the DDCD bit will get
                                 set when the reset is removed if the uart_dcd_n signal
                                 remains asserted.

                                 Value                     Description
                                 0x0      no change on uart_dcd_n since last read of
                                          MSR
                                 0x1      change on uart_dcd_n since last read of MSR




 UART Controller                                                                             Altera Corporation

         Send Feedback
<!-- p.22-34 (pdf 3103) -->
                                                                                                             cv_5v4
    22-34         msr                                                                                     2020.02.28

            Bit             Name                        Description                          Access      Reset
            2        teri          This is used to indicate that a change on the input        RO          0x0
                                   uart_ri_n (from an active low, to an inactive high
                                   state) has occurred since the last time the MSR was
                                   read. Reading the MSR clears the TERI bit. In
                                   Loopback Mode bit [4] of register MCR is set to one,
                                   TERI reflects when bit [2] of register MCR has
                                   changed state from a high to a low.

                                   Value                    Description
                                   0x0     no change on uart_ri_n since last read of
                                           MSR
                                   0x1     change on uart_ri_n since last read of MSR

            1        ddsr          This is used to indicate that the modem control line       RO          0x0
                                   uart_dsr_n has changed since the last time the MSR
                                   was read. Reading the MSR clears the DDSR bit.In
                                   Loopback Mode (MCR[4] set to one), DDSR reflects
                                   changes on bit [0] DTR of register MCR . Note, if the
                                   DDSR bit is not set and the uart_dsr_n signal is
                                   asserted (low) and a reset occurs (software or
                                   otherwise), then the DDSR bit will get set when the
                                   reset is removed if the uart_dsr_n signal remains
                                   asserted.

                                   Value                    Description
                                   0x0     no change on uart_dsr_n since last read of
                                           MSR
                                   0x1     change on uart_dsr_n since last read of MSR

            0        dcts          This is used to indicate that the modem control line       RO          0x0
                                   uart_cts_n has changed since the last time the MSR
                                   was read. That is: Reading the MSR clears the DCTS
                                   bit. In Loopback Mode bit [4] of MCR set to one,
                                   DCTS reflects changes on bit [1] RTS of register
                                   MCR. Note: If the DCTS bit is not set and the uart_
                                   cts_n signal is asserted (low) and a reset occurs
                                   (software or otherwise), then the DCTS bit will get set
                                   when the reset is removed if the uart_cts_n signal
                                   remains asserted.

                                   Value                    Description
                                   0x0     no change on uart_cts_n since last read of
                                           MSR
                                   0x1     change on uart_cts_n since last read of MSR




Altera Corporation                                                                                 UART Controller

                                                                                                Send Feedback
<!-- p.22-35 (pdf 3104) -->
cv_5v4
2020.02.28                                                                                                              scr     22-35

      scr
                   Scratchpad Register


                        Module Instance                           Base Address                          Register Address
             uart0                                         0xFFC02000                      0xFFC0201C

             uart1                                         0xFFC03000                      0xFFC0301C


                   Offset: 0x1C
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                    Bit Fields

             31        30       29      28       27   26     25     24      23     22      21    20      19     18         17     16

                                                                    Reserved

             15        14       13      12       11   10     9      8        7     6        5    4        3     2          1      0

                                      Reserved                                                          scr
                                                                                                      RW 0x0



             scr Fields

             Bit                     Name                                    Description                             Access     Reset
             7:0     scr                              This register is for programmers to use as a temporary          RW         0x0
                                                      storage space.


      srbr
                   Used to accomadate burst accesses from the master.


                        Module Instance                           Base Address                          Register Address
             uart0                                         0xFFC02000                      0xFFC02030

             uart1                                         0xFFC03000                      0xFFC03030


                   Offset: 0x30
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.


 UART Controller                                                                                                       Altera Corporation

         Send Feedback
<!-- p.22-36 (pdf 3105) -->
                                                                                                                                       cv_5v4
    22-36         sthr                                                                                                              2020.02.28

                                                                     Bit Fields

            31           30    29      28       27   26     25      24       23     22      21    20      19      18         17       16

                                                                    Reserved

            15           14    13      12       11   10      9      8         7     6        5    4        3      2          1        0

                                     Reserved                                                          srbr
                                                                                                       RW 0x0



            srbr Fields

            Bit                     Name                                      Description                              Access      Reset
            7:0      srbr                            This is a shadow register for the RBR and has been                 RW          0x0
                                                     allocated one 32-bit location so as to accommodate
                                                     burst accesses from the master.This register contains
                                                     the data byte received on the serial input port (sin).
                                                     The data in this register is valid only if the Data Ready
                                                     (DR) bit in the Line status Register (LSR) is set. If
                                                     FIFOs are disabled, bit [0] of register FCR set to zero,
                                                     the data in the RBR must be read before the next data
                                                     arrives, otherwise it will be overwritten, resulting in
                                                     an overrun error. If FIFOs are enabled (FCR[0] set to
                                                     one), this register accesses the head of the receive
                                                     FIFO. If the receive FIFO is full and this register is not
                                                     read before the next data character arrives, then the
                                                     data already in the FIFO will be preserved but any
                                                     incoming data will be lost. An overrun error will also
                                                     occur.


      sthr
                  Used to accomadate burst accesses from the master.


                         Module Instance                         Base Address                            Register Address
            uart0                                         0xFFC02000                        0xFFC02034

            uart1                                         0xFFC03000                        0xFFC03034


                  Offset: 0x34
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.




Altera Corporation                                                                                                           UART Controller

                                                                                                                          Send Feedback
<!-- p.22-37 (pdf 3106) -->
cv_5v4
2020.02.28                                                                                                               far     22-37

                                                                     Bit Fields

             31        30       29      28       27   26     25     24       23     22      21    20      19     18         17     16

                                                                    Reserved

             15        14       13      12       11   10      9      8        7     6        5    4        3     2          1      0

                                      Reserved                                                         sthr
                                                                                                       RW 0x0



             sthr Fields

             Bit                     Name                                     Description                             Access     Reset
             7:0      sthr                            This is a shadow register for the THR and has been               RW         0x0
                                                      allocated sixteen 32-bit locations so as to accommo‐
                                                      date burst accesses from the master. This register
                                                      contains data to be transmitted on the serial output
                                                      port (sout). Data should only be written to the THR
                                                      when the THR Empty (THRE) bit (LSR[5]) is set. If
                                                      FIFO's are disabled bit [0] of register FCR set to zero
                                                      and THRE is set, writing a single character to the
                                                      THR clears the THRE. Any additional writes to the
                                                      THR before the THRE is set again causes the THR
                                                      data to be overwritten. If FIFO's are enabled bit [0] of
                                                      register FCR set to one and THRE is set, 128
                                                      characters of data may be written to the THR before
                                                      the FIFO is full. The UART FIFO depth is configured
                                                      for 128 characters. Any attempt to write data when
                                                      the FIFO is full results in the write data being lost.


      far
                   This register is used in FIFO access testing.


                        Module Instance                           Base Address                           Register Address
             uart0                                         0xFFC02000                       0xFFC02070

             uart1                                         0xFFC03000                       0xFFC03070


                   Offset: 0x70
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.




 UART Controller                                                                                                        Altera Corporation

         Send Feedback
<!-- p.22-38 (pdf 3107) -->
                                                                                                                                    cv_5v4
    22-38         tfr                                                                                                            2020.02.28

                                                                   Bit Fields

            31           30    29      28   27   26       25       24      23     22      21    20      19     18         17       16

                                                                   Reserved

            15           14    13      12   11   10       9        8        7     6        5    4        3     2          1        0

                                                              Reserved                                                           srbr_
                                                                                                                                  sthr
                                                                                                                                RW 0x0



            far Fields

            Bit                     Name                                    Description                             Access      Reset
            0           srbr_sthr                This register is used to enable a FIFO access mode for              RW          0x0
                                                 testing, so that the receive FIFO can be written by the
                                                 master and the transmit FIFO can be read by the
                                                 master when FIFO's are enabled. When FIFO's are
                                                 not enabled it allows the RBR to be written by the
                                                 master and the THR to be read by the master Note:
                                                 That when the FIFO access mode is enabled/disabled,
                                                 the control portion of the receive FIFO and transmit
                                                 FIFO is reset and the FIFO's are treated as empty.

                                                      Value                      Description
                                                 0x0            FIFO access mode disabled
                                                 0x1            FIFO access mode enabled



      tfr
                  Used in FIFO Access test mode.


                         Module Instance                        Base Address                           Register Address
            uart0                                       0xFFC02000                        0xFFC02074

            uart1                                       0xFFC03000                        0xFFC03074


                  Offset: 0x74
                  Access: RO
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.




Altera Corporation                                                                                                        UART Controller

                                                                                                                       Send Feedback
<!-- p.22-39 (pdf 3108) -->
cv_5v4
2020.02.28                                                                                                              RFW      22-39

                                                                     Bit Fields

             31        30       29      28       27   26     25      24      23     22      21    20      19     18         17     16

                                                                     Reserved

             15        14       13      12       11   10      9      8        7     6        5    4        3     2          1      0

                                      Reserved                                                           tfr
                                                                                                       RO 0x0



             tfr Fields

             Bit                     Name                                     Description                             Access     Reset
             7:0     tfr                              These bits are only valid when FIFO access mode is               RO         0x0
                                                      enabled (FAR[0] is set to one). When FIFO's are
                                                      enabled, reading this register gives the data at the top
                                                      of the transmit FIFO. Each consecutive read pops the
                                                      transmit FIFO and gives the next data value that is
                                                      currently at the top of the FIFO. When FIFO's are not
                                                      enabled, reading this register gives the data in the
                                                      THR.


      RFW
                   Used only with FIFO access test mode.


                        Module Instance                            Base Address                          Register Address
             uart0                                         0xFFC02000                       0xFFC02078

             uart1                                         0xFFC03000                       0xFFC03078


                   Offset: 0x78
                   Access: WO
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                     Bit Fields

             31        30       29      28       27   26     25      24      23     22      21    20      19     18         17     16

                                                                     Reserved

             15        14       13      12       11   10      9      8        7     6        5    4        3     2          1      0

                            Reserved                        RFFE   rfpe                                 rfwd
                                                             WO      WO                                WO 0x0
                                                            0x0     0x0




 UART Controller                                                                                                        Altera Corporation

         Send Feedback
<!-- p.22-40 (pdf 3109) -->
                                                                                                                            cv_5v4
    22-40         usr                                                                                                    2020.02.28

            RFW Fields

            Bit                  Name                                 Description                           Access      Reset
            9           RFFE                    These bits are only valid when FIFO access mode is           WO          0x0
                                                enabled (FAR[0] is set to one). When FIFO's are
                                                enabled, this bit is used to write framing error
                                                detection information to the receive FIFO. When
                                                FIFO's are not enabled, this bit is used to write
                                                framing error detection information to the RBR.

            8           rfpe                    These bits are only valid when FIFO access mode is           WO          0x0
                                                enabled (FAR[0] is set to one). When FIFO's are
                                                enabled, this bit is used to write parity error detection
                                                information to the receive FIFO. When FIFO's are not
                                                enabled, this bit is used to write parity error detection
                                                information to the RBR.

            7:0         rfwd                    These bits are only valid when FIFO access mode is           WO          0x0
                                                enabled (FAR[0] is set to one). When FIFO's are
                                                enabled, the data that is written to the RFWD is
                                                pushed into the receive FIFO. Each consecutive write
                                                pushes the new data to the next write location in the
                                                receive FIFO. When FIFO's are not enabled, the data
                                                that is written to the RFWD is pushed into the RBR.


      usr
                  Status of FIFO Operations.


                         Module Instance                    Base Address                         Register Address
            uart0                                    0xFFC02000                     0xFFC0207C

            uart1                                    0xFFC03000                     0xFFC0307C


                  Offset: 0x7C
                  Access: RO
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.




Altera Corporation                                                                                                UART Controller

                                                                                                               Send Feedback
<!-- p.22-41 (pdf 3110) -->
cv_5v4
2020.02.28                                                                                                     usr      22-41

                                                              Bit Fields

             31      30   29      28   27    26       25     24       23     22      21   20     19    18         17      16

                                                              Reserved

             15      14   13      12   11    10       9       8        7     6       5     4     3      2         1       0

                                        Reserved                                          rff   rfne   tfe     tfnf    Reserved
                                                                                           RO    RO     RO      RO
                                                                                          0x0   0x0    0x1     0x1



             usr Fields

             Bit               Name                                    Description                          Access     Reset
             4     rff                      This Bit is used to indicate that the receive FIFO is            RO          0x0
                                            completely full. This bit is cleared when the Rx FIFO
                                            is no longer full.

                                                  Value                     Description
                                             0x0            Receiive FIFO not full
                                             0x1            Transmit FIFO is full

             3     rfne                     This Bit is used to indicate that the receive FIFO               RO          0x0
                                            contains one or more entries. This bit is cleared when
                                            the Rx FIFO is empty.

                                                  Value                     Description
                                             0x0           Receiive FIFO is empty
                                             0x1           Receive FIFO is not empty

             2     tfe                      This is used to indicate that the transmit FIFO is               RO          0x1
                                            completely empty. This bit is cleared when the Tx
                                            FIFO is no longer empty.

                                                  Value                    Description
                                             0x0           Transmit FIFO is not empty
                                             0x1           Transmit FIFO is empty

             1     tfnf                     This Bit is used to indicate that the transmit FIFO in           RO          0x1
                                            not full. This bit is cleared when the Tx FIFO is full.

                                                  Value                     Description
                                             0x0           Transmit FIFO is full
                                             0x1           Transmit FIFO is not full




 UART Controller                                                                                              Altera Corporation

         Send Feedback
<!-- p.22-42 (pdf 3111) -->
                                                                                                                                  cv_5v4
    22-42         tfl                                                                                                          2020.02.28

      tfl
                  This register is used to specify the number of data entries in the Tx FIFO. Status Bits in USR register
                  monitor the FIFO state.


                         Module Instance                       Base Address                          Register Address
            uart0                                       0xFFC02000                      0xFFC02080

            uart1                                       0xFFC03000                      0xFFC03080


                  Offset: 0x80
                  Access: RO
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                 Bit Fields

            31           30    29      28   27    26      25     24      23     22      21    20      19     18         17       16

                                                                 Reserved

            15           14    13      12   11    10      9      8        7     6        5    4        3     2          1        0

                                             Reserved                                                            tfl
                                                                                                             RO 0x0



            tfl Fields

            Bit                     Name                                  Description                             Access      Reset
            4:0         tfl                      This indicates the number of data entries in the                  RO          0x0
                                                 transmit FIFO.


      rfl
                  This register is used to specify the number of data entries in the Rx FIFO. Status Bits in USR register
                  monitor the FIFO state.


                         Module Instance                               Base Address                        Register Address
            uart0                                       0xFFC02000                                    0xFFC02084

            uart1                                       0xFFC03000                                    0xFFC03084


                  Offset: 0x84
                  Access: RO




Altera Corporation                                                                                                      UART Controller

                                                                                                                       Send Feedback
<!-- p.22-43 (pdf 3112) -->
cv_5v4
2020.02.28                                                                                                               srr     22-43

                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30       29      28   27    26      25     24      23     22      21    20      19     18         17        16

                                                                  Reserved

             15        14       13      12   11    10      9      8        7     6        5    4        3     2          1         0

                                              Reserved                                                            rfl
                                                                                                              RO 0x0



             rfl Fields

             Bit                     Name                                  Description                             Access       Reset
             4:0     rfl                          This indicates the number of data entries in the                  RO           0x0
                                                  receive FIFO.


      srr
                   Provides Software Resets for Tx/Rx FIFO's and the uart.


                          Module Instance                       Base Address                          Register Address
             uart0                                       0xFFC02000                      0xFFC02088

             uart1                                       0xFFC03000                      0xFFC03088


                   Offset: 0x88
                   Access: WO
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                  Bit Fields

             31        30       29      28   27    26      25     24      23     22      21    20      19     18         17        16

                                                                  Reserved

             15        14       13      12   11    10      9      8        7     6        5    4        3     2          1         0

                                                    Reserved                                                 xfr        rfr       ur
                                                                                                              WO         WO     WO 0x0
                                                                                                             0x0        0x0




 UART Controller                                                                                                        Altera Corporation

         Send Feedback
<!-- p.22-44 (pdf 3113) -->
                                                                                                                              cv_5v4
    22-44         srts                                                                                                     2020.02.28

            srr Fields

            Bit                 Name                                    Description                           Access      Reset
            2        xfr                        This is a shadow register forthe Tx FIFO Reset bit             WO          0x0
                                                (FCR[2]). This can be used to remove the burden on
                                                software having to store previously written FCR
                                                values (which are pretty static) just to reset the
                                                transmit FIFO.This resets the control portion of the
                                                transmit FIFO and treats the FIFO as empty. This will
                                                also de-assert the DMA Tx request and single signals.

                                                       Value                      Description
                                                 0x0              No reset Tx FIFO
                                                 0x1              Reset Tx FIFO

            1        rfr                        This is a shadow register for the Rx FIFO Reset bit            WO          0x0
                                                (FCR[1]). This can be used to remove the burden on
                                                software having to store previously written FCR
                                                values (which are pretty static) just to reset the receive
                                                FIFO. This resets the control portion of the receive
                                                FIFO and treats the FIFO as empty. This will also de-
                                                assert the DMA Rx request and single signals. Note
                                                that this bit is 'self-clearing' and it is not necessary to
                                                clear this bit.

                                                       Value                      Description
                                                 0x0              No reset Rx FIFO
                                                 0x1              Reset Rx FIFO

            0        ur                         This asynchronously resets the UART and synchro‐               WO          0x0
                                                nously removes the reset assertion.

                                                        Value                      Description
                                                 0x0                 No reset Uart
                                                 0x1                 Reset Uart



      srts
                  This is a shadow register for the RTS status (MCR[1]), this can be used to remove the burden of having to
                  performing a read modify write on the MCR.


                         Module Instance                        Base Address                       Register Address
            uart0                                      0xFFC02000                     0xFFC0208C

            uart1                                      0xFFC03000                     0xFFC0308C




Altera Corporation                                                                                                  UART Controller

                                                                                                                 Send Feedback
<!-- p.22-45 (pdf 3114) -->
cv_5v4
2020.02.28                                                                                                              sbcr     22-45

                   Offset: 0x8C
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                     Bit Fields

             31        30       29      28   27    26      25        24      23     22      21     20     19     18         17     16

                                                                     Reserved

             15        14       13      12   11    10       9        8        7     6        5     4       3     2          1      0

                                                                Reserved                                                          srts
                                                                                                                                 RW 0x0



             srts Fields

             Bit                     Name                                     Description                             Access     Reset
             0        srts                        This is used to directly control the Request to Send                 RW         0x0
                                                  (uart_rts_n) output. The Request to Send (uart_rts_n)
                                                  output is used to inform the modem or data set that
                                                  the UART is read to exchange data. The uart_rts_n
                                                  signal is set low by programming MCR[1] (RTS) to a
                                                  high. In Auto Flow Control, (MCR[5] set to one) and
                                                  FIFO's are enabled (FCR[0] set to one), the uart_rts_
                                                  n output is controlled in the same way, but is also
                                                  gated with the receiver FIFO threshold trigger (uart_
                                                  rts_n is inactive high when above the threshold). Note
                                                  that in Loopback mode (MCR[4] set to one), the
                                                  uart_rts_n output is held inactive high while the value
                                                  of this location is internally looped back to an input.

                                                         Value                       Description
                                                   0x1                uart_rts_n logic0
                                                   0x0                uart_rts_n logic1



      sbcr
                   This is a shadow register for the Break bit [6] of the register LCR. This can be used to remove the burden of
                   having to performing a read modify write on the LCR.


                        Module Instance                           Base Address                           Register Address
             uart0                                       0xFFC02000                         0xFFC02090

             uart1                                       0xFFC03000                         0xFFC03090




 UART Controller                                                                                                        Altera Corporation

         Send Feedback
<!-- p.22-46 (pdf 3115) -->
                                                                                                                                    cv_5v4
    22-46         sdmam                                                                                                          2020.02.28

                  Offset: 0x90
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                   Bit Fields

            31        30       29      28   27   26       25       24      23     22      21    20      19     18         17       16

                                                                   Reserved

            15        14       13      12   11   10       9        8        7     6        5    4        3     2          1        0

                                                              Reserved                                                           sbcr
                                                                                                                                RW 0x0



            sbcr Fields

            Bit                     Name                                    Description                             Access      Reset
            0        sbcr                        This is used to cause a break condition to be                       RW          0x0
                                                 transmitted to the receiving device. If set to one the
                                                 serial output is forced to the spacing (logic 0) state.
                                                 When not in Loopback Mode, as determined by
                                                 MCR[4], the uart_txd line is forced low until the
                                                 Break bit is cleared. When in Loopback Mode, the
                                                 break condition is internally looped back to the
                                                 receiver.

                                                      Value                      Description
                                                 0x0            no break
                                                 0x1            break serial output spacing



      sdmam
                  This is a shadow register for the DMA mode bit (FCR[3]).


                       Module Instance                          Base Address                           Register Address
            uart0                                       0xFFC02000                        0xFFC02094

            uart1                                       0xFFC03000                        0xFFC03094


                  Offset: 0x94
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.


Altera Corporation                                                                                                        UART Controller

                                                                                                                       Send Feedback
<!-- p.22-47 (pdf 3116) -->
cv_5v4
2020.02.28                                                                                                                sfe     22-47

                                                                      Bit Fields

             31        30       29      28   27    26      25         24      23     22      21    20      19     18         17     16

                                                                      Reserved

             15        14       13      12   11    10        9        8        7     6        5    4        3     2          1      0

                                                                 Reserved                                                         sdmam
                                                                                                                                  RW 0x0



             sdmam Fields

             Bit                     Name                                      Description                             Access     Reset
             0        sdmam                       This can be used to remove the burden of having to                    RW         0x0
                                                  store the previously written value to the FCR in
                                                  memory and having to mask this value so that only
                                                  the DMA Mode bit gets updated.

                                                     Value                         Description
                                                   0x0            Single DMA Transfer Mode
                                                   0x1            Multiple DMA Transfer Mode



      sfe
                   This is a shadow register for the FIFO enable bit [0] of register FCR.


                        Module Instance                            Base Address                           Register Address
             uart0                                       0xFFC02000                          0xFFC02098

             uart1                                       0xFFC03000                          0xFFC03098


                   Offset: 0x98
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                      Bit Fields

             31        30       29      28   27    26      25         24      23     22      21    20      19     18         17     16

                                                                      Reserved

             15        14       13      12   11    10        9        8        7     6        5    4        3     2          1      0

                                                                 Reserved                                                          sfe
                                                                                                                                  RW 0x0




 UART Controller                                                                                                         Altera Corporation

         Send Feedback
<!-- p.22-48 (pdf 3117) -->
                                                                                                                                         cv_5v4
    22-48         srt                                                                                                                 2020.02.28

            sfe Fields

            Bit                     Name                                    Description                                Access        Reset
            0           sfe                       This can be used to remove the burden of having to                    RW            0x0
                                                  store the previously written value to the FCR in
                                                  memory and having to mask this value so that only
                                                  the FIFO enable bit gets updated. This enables/
                                                  disables the transmit (Tx) and receive (Rx ) FIFO's. If
                                                  this bit is set to zero (disabled) after being enabled
                                                  then both the Tx and Rx controller portion of FIFO's
                                                  will be reset.

                                                        Value                          Description
                                                  0x0                   Disable Rx/Tx
                                                  0x1                   Enable Rx/Tx



      srt
                  This is a shadow register for the Rx trigger bits (FCR[7:6]).


                         Module Instance                        Base Address                              Register Address
            uart0                                       0xFFC02000                        0xFFC0209C

            uart1                                       0xFFC03000                        0xFFC0309C


                  Offset: 0x9C
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                   Bit Fields

            31           30    29      28   27    26      25       24      23     22       21        20    19     18         17          16

                                                                   Reserved

            15           14    13      12   11    10      9        8        7     6         5        4      3     2          1           0

                                                        Reserved                                                                   srt
                                                                                                                                  RW 0x0




Altera Corporation                                                                                                           UART Controller

                                                                                                                          Send Feedback
<!-- p.22-49 (pdf 3118) -->
cv_5v4
2020.02.28                                                                                                              stet        22-49

             srt Fields

             Bit                     Name                                    Description                             Access        Reset
             1:0      srt                         This can be used to remove the burden of having to                  RW            0x0
                                                  store the previously written value to the FCR in
                                                  memory and having to mask this value so that only
                                                  the Rx trigger bit gets updated. This is used to select
                                                  the trigger level in the receiver FIFO at which the
                                                  Received Data Available Interrupt will be generated. It
                                                  also determines when the uart_dma_rx_req_n signal
                                                  will be asserted when DMA Mode (FCR[3]) is set to
                                                  one. The enum below shows trigger levels that are
                                                  supported.

                                                        Value                      Description
                                                   0x0           one character in fifo
                                                   0x1           FIFO 1/4 full
                                                   0x2           FIFO 1/2 full
                                                   0x3           FIFO 2 less than full



      stet
                   This is a shadow register for the Tx empty trigger bits (FCR[5:4]).


                        Module Instance                         Base Address                            Register Address
             uart0                                       0xFFC02000                        0xFFC020A0

             uart1                                       0xFFC03000                        0xFFC030A0


                   Offset: 0xA0
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                    Bit Fields

             31        30       29      28   27    26      25       24      23     22      21    20      19     18         17           16

                                                                    Reserved

             15        14       13      12   11    10      9        8        7     6        5    4        3     2          1            0

                                                         Reserved                                                                stet
                                                                                                                                RW 0x0




 UART Controller                                                                                                       Altera Corporation

         Send Feedback
<!-- p.22-50 (pdf 3119) -->
                                                                                                                                     cv_5v4
    22-50         htx                                                                                                             2020.02.28

            stet Fields

            Bit                     Name                                     Description                             Access      Reset
            1:0      stet                        This can be used to remove the burden of having to                   RW          0x0
                                                 store the previously written value to the FCR in
                                                 memory and having to mask this value so that only
                                                 the Tx empty trigger bit gets updated. This is used to
                                                 select the empty threshold level at which the THRE
                                                 Interrupts will be generated when the mode is active.
                                                 These threshold levels are also described in. The enum
                                                 trigger levels are supported.

                                                       Value                       Description
                                                  0x0             FIFO empty
                                                  0x1             Two characters in FIFO
                                                  0x2             FIFO quarter full
                                                  0x3             FIFO half full



      htx
                  Used to halt transmission for testing.


                        Module Instance                          Base Address                           Register Address
            uart0                                       0xFFC02000                         0xFFC020A4

            uart1                                       0xFFC03000                         0xFFC030A4


                  Offset: 0xA4
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                    Bit Fields

            31          30     29      28   27    26       25       24      23     22      21    20      19     18         17       16

                                                                    Reserved

            15          14     13      12   11    10       9        8        7     6        5    4        3     2          1        0

                                                               Reserved                                                            htx
                                                                                                                                 RW 0x0




Altera Corporation                                                                                                         UART Controller

                                                                                                                        Send Feedback
<!-- p.22-51 (pdf 3120) -->
cv_5v4
2020.02.28                                                                                                          dmasa      22-51

             htx Fields

             Bit                     Name                                   Description                             Access     Reset
             0       htx                          This register is use to halt transmissions for testing, so         RW         0x0
                                                  that the transmit FIFO can be filled by the master
                                                  when FIFO's are enabled. Note, if FIFO's are not
                                                  enabled, the setting of the halt Tx register will have no
                                                  effect on operation.

                                                        Value                      Description
                                                  0x0                  Halt Tx disabled
                                                  0x1                  Halt Tx enabled



      dmasa
                   DMA Operation Control


                        Module Instance                         Base Address                           Register Address
             uart0                                      0xFFC02000                        0xFFC020A8

             uart1                                      0xFFC03000                        0xFFC030A8


                   Offset: 0xA8
                   Access: WO
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                   Bit Fields

             31        30       29      28   27   26      25       24       23    22      21     20     19     18         17     16

                                                                   Reserved

             15        14       13      12   11   10      9        8        7      6       5     4       3     2          1      0

                                                              Reserved                                                         dmasa
                                                                                                                               WO 0x0




 UART Controller                                                                                                      Altera Corporation

         Send Feedback
<!-- p.22-52 (pdf 3121) -->
                                                                                                                                           cv_5v4
    22-52         cpr                                                                                                                   2020.02.28

            dmasa Fields

            Bit                     Name                                      Description                                Access        Reset
            0        dmasa                           This register is used to perform DMA software                        WO            0x0
                                                     acknowledge if a transfer needs to be terminated due
                                                     to an error condition. For example, if the DMA
                                                     disables the channel, then the uart should clear its
                                                     request. This will cause the Tx request, Tx single, Rx
                                                     request and Rx single signals to de-assert. Note that
                                                     this bit is 'self-clearing' and it is not necessary to clear
                                                     this bit.


      cpr
                  Describes various fixed hardware setups states.


                        Module Instance                           Base Address                            Register Address
            uart0                                         0xFFC02000                        0xFFC020F4

            uart1                                         0xFFC03000                        0xFFC030F4


                  Offset: 0xF4
                  Access: RO
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                     Bit Fields

            31          30     29      28       27   26      25     24       23     22      21     20      19       18         17        16

                                     Reserved                                                          fifo_mode
                                                                                                        RO 0x37

            15          14     13      12       11   10      9       8        7     6        5     4        3       2          1         0

            Reserved          dma_ uart_ shado fifo_ fifo_ addit           sir_   sir_   thre_ afce_       Reserved            apbdatawidth
                             extra add_     w   stat acces ional            lp_   mode    mode mode
                                                                                                                                    RO 0x2
                                   encod               s   _feat           mode
                                RO         RO     RO                                RO       RO    RO
                                    ed_
                               0x1        0x1    0x1   RO    RO              RO    0x0      0x1   0x1
                                   param
                                                      0x1   0x1             0x0
                                     RO
                                    0x1




Altera Corporation                                                                                                             UART Controller

                                                                                                                            Send Feedback
<!-- p.22-53 (pdf 3122) -->
cv_5v4
2020.02.28                                                                                           cpr     22-53

             cpr Fields

             Bit            Name                             Description                          Access    Reset
         23:16     fifo_mode           Receiver and Transmitter FIFO depth in bytes.               RO        0x37

                                          Value                    Description
                                       0x80         FIFO Depth 128 bytes

             13    dma_extra           Configures the peripheral to have four additional           RO        0x1
                                       DMA signals on the interface.

                                          Value                    Description
                                       0x1          DMA Extra Supported

             12    uart_add_encoded_   Configures the peripheral to have a configuration           RO        0x1
                   param               identification register.

                                           Value                    Description
                                       0x1            ID register present

             11    shadow              Configures the peripheral to have seven additional          RO        0x1
                                       registers that shadow some of the existing register bits
                                       that are regularly modified by software. These can be
                                       used to reduce the software overhead that is
                                       introduced by having to perform read-modify writes.

                                           Value                    Description
                                       0x1           Shadow Supported

             10    fifo_stat           Configures the peripheral to have three additional          RO        0x1
                                       FIFO status registers.

                                          Value                    Description
                                       0x1           FIFO Stat Supported

             9     fifo_access         Configures the peripheral to have a programmable            RO        0x1
                                       FIFO access mode. This is used for test purposes, to
                                       allow the receiver FIFO to be written and the transmit
                                       FIFO to be read when FIFOs are implemented and
                                       enabled.

                                          Value                    Description
                                       0x1         FIFO Access Supported




 UART Controller                                                                                    Altera Corporation

         Send Feedback
<!-- p.22-54 (pdf 3123) -->
                                                                                                                           cv_5v4
    22-54         ucv                                                                                                   2020.02.28

            Bit                  Name                                Description                          Access       Reset
            8        additional_feat           Configures the uart to include fifo status register,         RO          0x1
                                               shadow registers and encoded parameter register.

                                                 Value                     Description
                                                0x1        Additional Features Supported

            7        sir_lp_mode               LP Sir Mode not used in this application.                    RO          0x0

                                                 Value                     Description
                                                0x0         LP Sir Mode Not Supported

            6        sir_mode                  Sir mode not used in this application.                       RO          0x0

                                                  Value                    Description
                                                0x0          Sir Mode Not Supported

            5        thre_mode                 Programmable Transmitter Hold Register Empty                 RO          0x1
                                               interrupt

                                                Value                    Description
                                                0x1      Programmable Tx Hold Reg. Empty interrupt
                                                         present

            4        afce_mode                 Allows auto flow control.                                    RO          0x1

                                                        Value                   Description
                                                0x1                 Auto Flow

            1:0      apbdatawidth              Fixed to support an ABP data bus width of 32-bits.           RO          0x2

                                                  Value                    Description
                                                0x2         APB Data Width = 32-bits



      ucv
                  Used only with Additional Features


                        Module Instance                     Base Address                        Register Address
            uart0                                      0xFFC02000                  0xFFC020F8

            uart1                                      0xFFC03000                  0xFFC030F8


                  Offset: 0xF8


Altera Corporation                                                                                               UART Controller

                                                                                                              Send Feedback
<!-- p.22-55 (pdf 3124) -->
cv_5v4
2020.02.28                                                                                                            ctr     22-55

                   Access: RO

                                                                 Bit Fields

             31        30       29      28   27   26     25     24       23     22      21    20      19     18         17      16

                                                        uart_component_version
                                                              RO 0x3331312A

             15        14       13      12   11   10     9      8         7     6        5    4        3     2          1       0

                                                        uart_component_version
                                                              RO 0x3331312A



             ucv Fields

             Bit                     Name                                 Description                             Access      Reset
         31:0        uart_component_              ASCII value for each number in the version, followed             RO        0x33313
                     version                      by *For example 32_30_31_2A represents the version                           12A
                                                  2.01a


      ctr
                   Describes a hex value associated with the component.


                        Module Instance                       Base Address                           Register Address
             uart0                                     0xFFC02000                       0xFFC020FC

             uart1                                     0xFFC03000                       0xFFC030FC


                   Offset: 0xFC
                   Access: RO

                                                                 Bit Fields

             31        30       29      28   27   26     25     24       23     22      21    20      19     18         17      16

                                                              peripheral_id
                                                              RO 0x44570110

             15        14       13      12   11   10     9      8         7     6        5    4        3     2          1       0

                                                              peripheral_id
                                                              RO 0x44570110




 UART Controller                                                                                                    Altera Corporation

         Send Feedback
<!-- p.22-56 (pdf 3125) -->
                                                                                                                cv_5v4
    22-56         ctr                                                                                        2020.02.28

            ctr Fields

            Bit                 Name                          Description                       Access      Reset
         31:0           peripheral_id   This register contains the peripherals identification    RO        0x44570
                                        code.                                                                110




Altera Corporation                                                                                    UART Controller

                                                                                                   Send Feedback
