<!-- source: cv_5v4.pdf | pdf pages 3184-3417 | printed pages 26-1 to 26-234 | revision 5v4 (2020.02.28, Quartus Prime 20.1) -->
<!-- cite as: chapter file + printed page, never the PDF page -->

# 26. CAN Controller

<!-- no printed page (pdf 3184) -->
        2020.02.28
                                                                                                                           CAN Controller
                                                                                                                                                                         26
       cv_5v4                       Subscribe                 Send Feedback


                The hard processor system (HPS) provides two controller area network (CAN) controllers for serial
                communication with the Cortex-A9 microprocessor unit (MPU) subsystem host processor and the direct
                memory access (DMA) controller using the CAN protocol. The CAN controllers are instances of the
                Bosch D_CAN controller and compliant with ISO 11898-1.


    Features of the CAN Controller
                The CAN controllers offer the following features:
                •    Compliant with CAN Protocol Specification 2.0 parts A and B, available from the Bosch website.
                •    Programmable communication rate up to 1 Mbps
                •    Holds up to 128 messages
                •    Error correction code (ECC)
                •    11-bit standard and 29-bit extended identifiers
                •    Programmable loopback mode
                •    External direct memory access (DMA) controller for large data transfers
                •    Automatic retransmission

                Related Information
                Bosch Semiconductor




     Intel Corporation. All rights reserved. Intel, the Intel logo, Altera, Arria, Cyclone, Enpirion, MAX, Nios, Quartus and Stratix words and logos are trademarks of
     Intel Corporation or its subsidiaries in the U.S. and/or other countries. Intel warrants performance of its FPGA and semiconductor products to current                 ISO
     specifications in accordance with Intel's standard warranty, but reserves the right to make changes to any products and services at any time without notice.        9001:2015
     Intel assumes no responsibility or liability arising out of the application or use of any information, product, or service described herein except as expressly     Registered
     agreed to in writing by Intel. Intel customers are advised to obtain the latest version of device specifications before relying on any published information
     and before placing orders for products or services.
     *Other names and brands may be claimed as the property of others.

www.altera.com
101 Innovation Drive, San Jose, CA 95134
<!-- p.26-2 (pdf 3185) -->
                                                                                                                                      cv_5v4
    26-2       CAN Controller Block Diagram and System Integration                                                                 2020.02.28



      CAN Controller Block Diagram and System Integration
      Figure 26-1: CAN Controller Block Diagram


                                          CAN Controller
                 CAN Bus Interface                           CAN Core
                        CAN_TXD
                       CAN_RXD

                                                                                    Message
                            ECC Control                                             Handler
                System        Signals          Message     Message
                Manager                         RAM          RAM
                                                           Interface
                                                                                               Interrupt Request    Host Processor
                                                                                    Register                       (MPU Subsystem)
                                                                                     Block                              DMA
                                                                                                DMA Peripheral        Controller
                                                                                               Request Interface

                                                                       Slave Interface




                                                             L4 Peripheral Bus




Altera Corporation                                                                                                      CAN Controller

                                                                                                                      Send Feedback
<!-- p.26-3 (pdf 3186) -->
cv_5v4
2020.02.28                                                                Functional Description of the CAN Controller        26-3

                   The CAN controller consists of the following modules and interfaces:
                   • CAN core
                     • Connects to the CAN bus interface
                     • Handles all ISO 11898-1 protocol functions
                   • Message handler
                     • State machine that controls the data transfer between the message RAM and CAN core.
                     • Handles acceptance filtering and the interrupt generation
                   • Message RAM
                     • Storage for up to 128 messages objects
                     • Single bit error correction and double bit error detection
                   • Message RAM interface
                     • Two separate interfaces, IF1 and IF2
                   • Register block
                     • Control and status registers (CSR) for module setup and indirect message object access.
                     • All host processor accesses to the message RAM are relayed through the message RAM interface.
                   • Level 4 (L4) slave interface for CSR accesses


      Functional Description of the CAN Controller
                   The CAN controllers perform communication according to the CAN protocol version 2.0 parts A and B.
                   All communication on the CAN bus is through message objects. The CAN controller stores message
                   objects in its internal message RAM. The host processor cannot access the message RAM directly, instead
                   the IF1 and IF2 message interface register sets provide the host processor access to the messages.
                   Messages are passed between the message RAM and the CAN core by the message handler. The message
                   handler is also responsible for message level responsibilities such as acceptance filtering, interrupt
                   generation, and transmission request generation.

      Message Object
                   The message RAM can store up to 128 message objects. To avoid conflicts between host processor accesses
                   to the message RAM and CAN message reception and transmission, the host processor does not access the
                   message objects directly. Accesses are handled through the IF1 and IF2 message interface registers.
                   The following table shows the structure of a message object, where the first row contains the message
                   object control flags, the second row contains the message object masks, and the third row is the CAN
                   message.

      Table 26-1: Message Object Structure
             Msg                             NewDat MsgLst IntPnd                TxIE     RxIE     RmtEn TxRqst EoB
             Val
             UM Msk          MXtd    MDir
             ask [28:0]
                    ID       Xtd     Dir     DLC      Data 0   Data 1   Data 2   Data 3   Data 4   Data 5    Data 6      Data 7
                    [28:0]                   [3:0]    [7:0]    [7:0]    [7:0]    [7:0]    [7:0]    [7:0]     [7:0]       [7:0]

 CAN Controller                                                                                                  Altera Corporation

         Send Feedback
<!-- p.26-4 (pdf 3187) -->
                                                                                                                          cv_5v4
    26-4       Message Object Control Flags                                                                            2020.02.28

      Message Object Control Flags

               Message Valid (MsgVal) on page 26-4
               New Data (NewDat) on page 26-4
               Message Lost (MsgLst) on page 26-4
               Interrupt Pending (IntPnd) on page 26-4
               Transmit Interrupt Enable (TxIE) on page 26-5
               Receive Interrupt Enable (RxIE) on page 26-5
               Remote Enable (RmtEn) on page 26-5
               Transmit Request (TxRqst) on page 26-5
               End of Block (EoB) on page 26-5

           Message Valid (MsgVal)
               • 0= The message object is ignored by the message handler
               • 1= The message object is configured and should be considered by the message handler
               The host processor must set the MsgVal bit of all unused message objects to 0 before it resets the initializa‐
               tion bit (Init) of the CAN control register (CCTRL) to initialize the CAN controller. MsgVal must also be
               set to 0 when the message object is no longer in use.
               The MsgVal field is directly readable from the message valid registers (MOVALA, MOVALB, MOVALC, MOVALD,
               and MOVALX). However, to write to the MsgVal field for a specific message object, the host processor must
               write to the message interface registers.

           New Data (NewDat)
               • 0= No new data has been written into the data portion of this message object by the message handler
                 since last time this flag was cleared by the host processor.
               • 1= The message handler or the host processor has written new data to the data portion of this message
                 object.
               The NewDat field is directly readable from the new data registers (MONDA, MONDB, MONDC, MONDD, and MONDX).
               However, to write to the NewDat field for a specific message object, the host processor must write to the
               message interface registers.

           Message Lost (MsgLst)
               • 0= No message lost since last time this bit is was last reset by the host processor
               • 1= The message handler stored a new message into this object when the NewDat bit was still set,
                 indicating the host processor has lost a message.
               MsgLst is valid only in message objects with the message direction bit (Dir) set to receive.

           Interrupt Pending (IntPnd)
               • 0= This message object is not the source of an interrupt.
               • 1= This message object is the source of an interrupt. The interrupt identifier field in the CAN interrupt
                 register (CIR) points to this message object if there is no other interrupt source with higher priority.




Altera Corporation                                                                                              CAN Controller

                                                                                                              Send Feedback
<!-- p.26-5 (pdf 3188) -->
cv_5v4
2020.02.28                                                                         Transmit Interrupt Enable (TxIE)      26-5

                The IntPnd field is directly readable from the interrupt pending registers (MOIPA, MOIPB, MOIPC, MOIPD,
                and MOIPX). However, to write to the IntPnd field for a specific message object, the host processor must
                write to the message interface registers.

             Transmit Interrupt Enable (TxIE)
                • 0= TxIE is disabled. IntPnd is left unchanged after the successful transmission of a frame.
                • 1= TxIE is enabled. IntPnd is set after a successful transmission of a frame.

             Receive Interrupt Enable (RxIE)
                • 0= RxIE is disabled. IntPnd is left unchanged after a successful reception of a frame.
                • 1= RxIE is enabled. IntPnd is set after a successful reception of a frame.

             Remote Enable (RmtEn)
                • 0= RmtEn is disabled. At the reception of a remote frame, TxRqst is left unchanged.
                • 1= RmtEn is enabled. At the reception of a remote frame, TxRqst is set.

             Transmit Request (TxRqst)
                • 0= This message object is not waiting for transmission.
                • 1= The transmission of this message object is requested and is not complete.
                The TxRqst field is directly readable from the transmission request registers (MOTRA, MOTRB, MOTRC, MOTRD,
                and MOTRX). However, to write to the TxRqst field for a specific message object, the host processor must
                write to the message interface registers.

             End of Block (EoB)
                • 0= Message object belongs to a FIFO buffer block and is not the last message object of that FIFO buffer
                  block.
                • 1= Single message object or last message object of a FIFO buffer block.
                This bit is used to concatenate two or more message objects (up to 128) to build a FIFO buffer. For single
                message objects (not belonging to a FIFO buffer), this bit must always be set to 1.

      Message Object Mask Bits
                The message object mask bits, together with the arbitration bits, are used for acceptance filtering of
                incoming messages.

                Use Acceptance Mask (UMask) on page 26-6
                Identifier Mask (Msk[28:0]) on page 26-6
                Extended Identifier Mask (MXtd) on page 26-6
                Mask Message Direction (MDir) on page 26-6




 CAN Controller                                                                                                Altera Corporation

         Send Feedback
<!-- p.26-6 (pdf 3189) -->
                                                                                                                          cv_5v4
    26-6       Use Acceptance Mask (UMask)                                                                             2020.02.28

           Use Acceptance Mask (UMask)
               • 0= Ignore mask. Msk[28:0], MXtd, and Mdir have no effect on acceptance filtering. For an incoming
                 message to be accepted, all the following conditions must be met:
                 • The received message is a data frame with message direction set to 0 (receive) or is a remote frame
                     with message direction set to 1 (transmit).
                 • The received message identifier matches the message identifier (ID[28:0]) of the message object.
                 • The received identifier extension bit matches the identifier extension bit (Xtd) of the message object.
               • 1= Use mask (Msk[28:0], MXtd, and MDir) for acceptance filtering if the respective mask bits are set up
                 for acceptance filtering. For an incoming message to be accepted, all the following conditions must be
                 met:
                     • The received message is a data frame with message direction set to 0 (receive) or is a remote frame
                       with message direction set to 1 (transmit) with the MDir mask bit enabled.
                     • The received message identifier matches the message identifier (ID[28:0]) of the message object
                       with the Msk[28:0] mask bits enabled
                     • The received identifier extension bit matches the identifier extension bit (Xtd) of the message object,
                       with the MXtd mask bit enabled.
               Note: If the UMask bit is set to 1, the message object's mask bits have to be programmed during the initiali‐
                     zation of the message object before MsgVal is set to 1.

           Identifier Mask (Msk[28:0])
               The identifier mask filters the corresponding bits in ID[28:0].
               • 0= The corresponding identifier bit has no effect on the acceptance filter.
               • 1= The corresponding identifier bit is used for acceptance filtering.

           Extended Identifier Mask (MXtd)
               • 0= The extended frame identifier bit (Xtd) has no effect on the acceptance filtering
               • 1= The extended frame identifier bit (Xtd) is used for acceptance filtering
               When 11-bit (standard) identifiers are used for a message object, the identifiers of received data frames are
               written to bits ID28 to ID18. For acceptance filtering, only these bits, together with mask bits Msk28 to
               Msk18, are used.

           Mask Message Direction (MDir)
               • 0= The message direction bit (Dir) has no effect on the acceptance filtering.
               • 1= The message direction bit (Dir) is used for acceptance filtering.
               Important: Altera recommends always setting MDir to 1. Ignoring the message direction bit is an
                          advanced technique that must be handled with great care.

      CAN Message Bits
               The arbitration fields ID28-0, Xtd, and Dir are used to define the identifier and type of outgoing messages
               and are used (together with the mask fields Msk28-0, MXtd, and MDir) for acceptance filtering of incoming
               messages. A received message is stored to the valid message object with matching identifier when the
               direction is set to receive a data frame or transmit a remote frame. Extended frames can be stored only in
               message objects with Xtd is set to 1, standard frames in message objects with Xtd is set to 0. If a received
               message (data frame or remote frame) matches more than one valid message object, it is stored to the
               object with the lowest message number.



Altera Corporation                                                                                              CAN Controller

                                                                                                              Send Feedback
<!-- p.26-7 (pdf 3190) -->
cv_5v4
2020.02.28                                                                              Message Identifier (ID[28:0])       26-7

                 Message Identifier (ID[28:0]) on page 26-7
                 Extended Frame Identifier (Xtd) on page 26-7
                 Message Direction (Dir) on page 26-7
                 Data Length Code (DLC[3:0]) on page 26-7
                 Data Bytes 0-7 (Data 0[7:0] - Data 7[7:0]) on page 26-7

             Message Identifier (ID[28:0])
                 • ID28-ID0: 29-bit identifier (extended frame)
                 • ID28-ID18: 11-bit identifier (standard frame)

             Extended Frame Identifier (Xtd)
                 • 0= The 11-bit (standard) identifier is used for this message object.
                 • 1= The 29-bit (extended) identifier is used for this message object.

             Message Direction (Dir)
                 • 0= receive direction. When TxRqst is set to 1, a remote frame with the identifier of this message object
                   is transmitted. On reception of a data frame with matching identifier, that message is stored in this
                   message object.
                 • 1= transmit direction. When TxRqst is set to 1, the respective message object is transmitted as a data
                   frame. On reception of a remote frame with matching identifier, the TxRqst bit of this message object is
                   set to 1 (if RmtEn = 1).

             Data Length Code (DLC[3:0])
                 DLC specifies the number of data bytes in the data frame. The maximum number is eight.
                 The data length code (DLC) of a message object must be defined the same as in all the corresponding
                 objects with the same identifier in all CAN devices. When the message handler stores a data frame, it sets
                 the DLC field to the value provided in the received message.

             Data Bytes 0-7 (Data 0[7:0] - Data 7[7:0])
                 The data bytes in a CAN data frame.

      Message Interface Registers
                 There are two sets of message interface registers, IF1 and IF2, that provide a means for a host processor or
                 DMA controller to access any message object indirectly. Message objects are transferred between the
                 message RAM and the message buffer registers as a single, atomic operation maintaining data consistency
                 across the message.

      Table 26-2: Message Interface Register Set
                 This table lists the structure of each message interface register set, where x represents either set 1 or set 2.
             Register Type           Register                Name                                Description

             Command           IFxCMR                IFx command            Specifies the transfer direction and selects the
                                                     register               portions of the message object to transfer



 CAN Controller                                                                                                   Altera Corporation

         Send Feedback
<!-- p.26-8 (pdf 3191) -->
                                                                                                                         cv_5v4
    26-8       DMA Mode                                                                                               2020.02.28

           Register Type          Register               Name                               Description

                            IFxMSK                IFx mask register     Provides access to the Msk, MDir, and MXtd
                                                                        mask fields of the message object

                            IFxARB                IFx arbitration       Provides access to the ID, Dir, Xtd, and MsgVal
                                                  register              arbitration fields of the message object

                            IFxMCTR               IFx message           Provides access to the DLC, EoB, TxRqst, RmtEn,
           Message buffer                         control register      RxIE, TxIE, UMask, IntPnd, MsgLst, and
                                                                        NewDat fields of the message object

                            IFxDA                 IFx data A register Provides access to data bytes 0-3 of the
                                                                      message object

                            IFxDB                 IFx data B register   Provides access to data bytes 4-7 of the
                                                                        message object


      DMA Mode
               The CAN controller can issue DMA controller requests to transfer data between one or both of the
               message interface registers and system memory. The CAN controller has two DMA request interfaces,
               called can_if1dma and can_if2dma. The CAN peripheral request interfaces are shared with the FPGA
               DMA peripheral request interfaces. To use the DMA peripheral request interface, the host processor must
               access the CAN control register (CCTRL) in the protocol group (protogrp). The peripheral request
               interface is selected through the system manager.
               To activate the DMA support feature and initiate a transfer, write a 1 to the DMAactive bit in the
               appropriate IF command register (IFxCMR) in the message interface group (msgifgrp). After the message
               object transfer is completed, the CAN controller issues a DMA peripheral request to perform the next
               message object transfer. The request remains active until the first read or write to the message interface
               register.

               Related Information
               • System Manager on page 6-1
               • DMA Controller on page 17-1

      Automatic Retransmission
               The CAN controller provides a means for automatic retransmission of frames that have lost arbitration or
               have errors during transmission. Retransmission happens automatically without user intervention or
               notification. Normal confirmation is given when the transmission is successfully complete.

      Test Mode
               To enable test mode, set the test mode enable bit (Test) in the CCTRL register to 1. This action activates
               write access to the CAN test register (CTR).




Altera Corporation                                                                                             CAN Controller

                                                                                                             Send Feedback
<!-- p.26-9 (pdf 3192) -->
cv_5v4
2020.02.28                                                                                         Silent Mode      26-9

      Silent Mode
              The CAN controller is set in the silent mode by programming the silent mode (Silent) bit in the test
              register (CTR) to 1. In silent mode, the CAN controller is able to receive valid data frames and valid remote
              frames, but it holds the CAN_TXD pin high, sending no data to the CAN bus. The silent mode can be used to
              analyze the traffic on a CAN bus without affecting it by the transmission of dominant bits (acknowledge
              bits, error frames). In ISO 11898-1, the silent mode is called the bus monitoring mode.
      Figure 26-2: CAN Core in Silent Mode


                                                                  CAN Controller

                                                CAN_RXD                       RX
                                                CAN_TXD         Vcc           TX
                                                                       CAN Core




      Loopback Mode
              The CAN controller is set in loopback mode by programming the loopback mode (LBack) bit in the test
              register (CTR) to 1. In loopback mode, the CAN controller treats its own transmitted messages as received
              messages and stores them (if they pass acceptance filtering) to a receive buffer.
              To be independent from external stimulation, the CAN controller ignores acknowledge errors in loopback
              mode. In this mode, the CAN controller provides internal feedback from its transmit (TX) output to its
              receive (RX) input. The actual value of the input pin is disregarded by the CAN controller.
      Figure 26-3: CAN Core in Loopback Mode


                                                                  CAN Controller

                                                CAN_RXD                       RX
                                                CAN_TXD                       TX
                                                                       CAN Core




      Combined Mode
              The CAN controller is set in combined loopback and silent mode by programming the silent mode
              (Silent) and loopback mode (LBack) bits in the test register (CTR) to 1. Combined mode can be used for
              testing the CAN hardware without affecting other devices connected to the CAN bus. In this mode, the
              CAN_RXD pin is disconnected from the CAN core and the CAN_TXD pin is held high.




 CAN Controller                                                                                           Altera Corporation

         Send Feedback
<!-- p.26-10 (pdf 3193) -->
                                                                                                                       cv_5v4
    26-10      L4 Slave Interface                                                                                   2020.02.28

      Figure 26-4: CAN Core in Combined Mode


                                                                   CAN Controller

                                                 CAN_RXD                       RX
                                                 CAN_TXD         Vcc           TX
                                                                        CAN Core




      L4 Slave Interface
               The host processor accesses data, control, and status information of the CAN controller through the L4
               slave interface. The slave interface supports 32-bit accesses only.
               Note: This interface does not support error responses.

      Clocks
               The CAN controller operates on the l4_sp_clk and can_clk clock inputs. The l4_sp_clk clock is used by
               the L4 slave interface and the can_clk is used to operate the CAN core.
               The can_clk clock must be programmed to be at least eight times the CAN bus interface speed. For
               example, for a CAN bus interface operating at a 1 Mbps baud rate, the can_clk clock must be set to at
               least 8 MHz. The l4_sp_clk clock can operate at a clock frequency that is equal to or greater than the
               can_clk frequency.

               Related Information
               Clock Manager on page 3-1
               For more information about the l4_sp_clk and can_clk clocks, refer to the Clock Manager chapter.

      Software Reset
               Software initialization is done by setting the Init bit in the CAN control register (CCTRL) in the protocol
               group (protogrp) in the CAN controller register map. This bit is set through the CAN protocol when a
               bus off condition occurs on the CAN link. The bit is also set through the hardware reset input described in
               Hardware Reset.
               Due to the synchronization mechanism between the two clock domains, there might be a delay until the
               value written to the Init bit can be read back. To assure that the previous value written has been accepted,
               read the Init bit before setting it to a new value.
               The bus off recovery sequence cannot be shortened by setting or resetting the Init bit. For more informa‐
               tion about bus off, refer to the CAN Protocol Specification 2.0 parts A and B, available from the Bosch
               website.
               Related Information
               • Hardware Reset on page 26-11
               • Bosch Semiconductor




Altera Corporation                                                                                            CAN Controller

                                                                                                            Send Feedback
<!-- p.26-11 (pdf 3194) -->
cv_5v4
2020.02.28                                                                                       Hardware Reset     26-11

      Hardware Reset
              Each CAN controller has a separate reset signal. The reset manager drives the signals on a cold or warm
              reset. The reset signal is synchronized to both clock domains and applied to the appropriate logic within
              the CAN controllers.
              Related Information
              Reset Manager on page 4-1
              For more information, refer to the Reset Manager chapter.

      Taking the CAN Controller Out of Reset
              When a cold or warm reset is issued in the HPS, the reset manager resets this module and holds it in reset
              until software releases it.
              After the Cortex-A9 MPCore CPU boots, it can deassert the reset signal by clearing the appropriate bits in
              the reset manager's corresponding reset register. For details about reset registers, refer to "Module Reset
              Signals".

      Interrupts
              Each CAN controller generates two interrupt signals. One signal indicates error and status interrupts and
              the other signal indicates message object interrupts. Both interrupt signals connect to the global interrupt
              controller (GIC). Interrupts are enabled in the CAN control register (CCTRL) in the protocol group
              (protogrp). The CAN interrupt register (CIR) in the protocol group (protogrp) indicates the highest
              priority interrupt that is pending.

      Error Interrupts
              The following error conditions generate interrupts:
              • Bus off—when the transmit error count is equal to or greater than 256, the bus off (BOff) bit in the
                CAN status register (CSTS) in the protocol group (protogrp) is set to 1.
              • Error warning—when either the transmit error counter or the receive error counters reaches 96, the
                error warning status (EWarn) bit in the CAN status register (CSTS) in the protocol group (protogrp) is
                set to 1.

      Status Interrupts
              The following status conditions generate interrupts:
              • Receive OK—when the CAN controller receives a message successfully, the RxOK bit in the CAN status
                register (CSTS) in the protocol group (protogrp) is set to 1.
              • Transmit OK—when the CAN controller transmits a message successfully, the TxOK bit in the CAN
                status register (CSTS) in the protocol group (protogrp) is set to 1.
              • Last error code—when a message is received or transmitted with an error, the LEC bits in the CAN
                status register (CSTS) in the protocol group (protogrp) are set according to the error type.

      Message Object Interrupts
              The IntPnd bits from the message objects can generate interrupts when the corresponding message object
              TxIE bit or RxIE bit is set to 1. The table lists the location of message object interrupt information in the
              interrupt pending registers. The interrupt pending registers are located in the message handler group
              (msghandgrp).



 CAN Controller                                                                                            Altera Corporation

         Send Feedback
<!-- p.26-12 (pdf 3195) -->
                                                                                                                           cv_5v4
    26-12      CAN Controller Programming Model                                                                         2020.02.28

      Table 26-3: Message Object Interrupt Registers

                      Register                                  Title                              Message Objects

            MOIPA                              Interrupt pending A register            1 to 32


            MOIPB                              Interrupt pending B register            33 to 64


            MOIPC                              Interrupt pending C register            65 to 96


            MOIPD                              Interrupt pending D register            97 to 128



               The MOIPX register allows software to quickly detect which message object group has a pending interrupt.


      CAN Controller Programming Model
      Software Initialization
               The software initialization is started by setting the Init bit in the CAN control register (CCTRL) to 1. While
               the Init bit is 1, messages are not transferred to or from the CAN bus, and the CAN_TXD CAN bus output
               is held in the high state. Setting the Init bit does not change any configuration registers.
               To initialize the CAN controller, the host processor must program the CAN bit timing (CBT) register and
               message objects that will be used for CAN communication. If a message object is not needed, it is
               sufficient to set the MsgVal bit of the message object to not valid (0), which is the default after RAM initial‐
               ization. You must set up the entire message object before setting MsgVal bit to valid (1). The message
               objects are set up through either message interface register set.
               Access to the CAN bit timing (CBT) register is only enabled when the configuration change enable (CCE)
               and Init bits in the CAN control register (CCTRL) are both set to 1.
               Setting the Init bit to 0 finishes the software initialization. The CAN core synchronizes itself to the data
               transfer on the CAN bus by waiting for the bus to reach an idle state before it can take part in bus activities
               and message transfers.
               The initialization of the message objects is independent of the CAN controller initialization and can be
               done anytime, but the message objects should all be configured to particular identifiers or set to not valid
               before message transferring begins.
               On power up, the message RAM has to be initialized. To initialize RAM, set the Init bit to 1, then set the
               RAMInit bit in the CAN function register (CFR) in the protocol group (protogrp) to 1. The RAMInit bit
               returns to 0 when RAM initialization completes. During RAM initialization, all message objects are
               cleared to zero and the RAM ECC bits are initialized. Access to RAM is not allowed prior to or during
               RAM initialization.




Altera Corporation                                                                                               CAN Controller

                                                                                                               Send Feedback
<!-- p.26-13 (pdf 3196) -->
cv_5v4
2020.02.28                                                                                    CAN Message Transfer     26-13

      CAN Message Transfer
              Once the CAN controller is initialized, the CAN controller synchronizes itself to the CAN bus and starts
              transferring messages.
              Received messages are stored to their appropriate message objects, if they pass the message handler's
              acceptance filtering. The entire message, including all arbitration bits, Xtd, Dir, DLC, eight data bytes, the
              mask and control bits UMask, MXtd, MDir, EoB, MsgLst, RxIE, TxIE, and RmtEn, is stored in the message
              object. Masked arbitration bits might change in the message object when a received message is stored.
              The host processor may read or update each message at any time using the message interface registers. The
              message handler guarantees data consistency when the host processor accesses the message object at the
              same time the message is being transferred to or from RAM.
              Messages to be transmitted are updated by the host processor. If a permanent message object (arbitration
              and control bits set up during configuration are unchanged for multiple CAN transfers) exists for the
              message, only the data bytes need to be updated. If several transmit messages are assigned to the same
              message object (when the number of message objects is not sufficient), the whole message object has to be
              configured before the transmission of this message is requested.
              The transmission of any number of message objects may be requested at the same time they are
              transmitted, according to their internal priority. The message object numbers are 1 to 128, with 1 being the
              highest internal priority and 128 the lowest priority. Messages may be updated or set to invalid (MsgVal=0)
              at anytime, even when their requested transmission is still pending. The old data is discarded when a
              message is updated before its pending transmission has started.
              Depending on the configuration on the message object, the transmission of a message may be requested
              automatically by the reception of a remote frame with a matching identifier. Remote frames are frames
              used to request a particular message on the CAN network.
              Note: For ease in programming, Altera recommends using one IF message interface for all receive
                    direction activity and the other IF message interface for all transmit direction activity.

      Message Object Reconfiguration for Frame Reception
              To configure a message object to receive data frames, set the Dir field to 0.
              To configure a message object to receive remote frames, set the Dir field to 1, set UMask to 1, and set RmtEn
              to 0.
              To avoid modifying an object while it is being transmitted, you must set MsgVal to 0 before changing any
              of the following configuration and control bits:
              •   ID[28:0]
              •   Xtd
              •   DLC[3:0]
              •   RxIE
              •   TxIE
              •   RmtEn
              •   EoB
              •   UMask
              •   Msk[28:0]
              •   MXtd
              •   MDir


 CAN Controller                                                                                               Altera Corporation

         Send Feedback
<!-- p.26-14 (pdf 3197) -->
                                                                                                                         cv_5v4
    26-14      Message Object Reconfiguration for Frame Transmission                                                  2020.02.28

               The following fields of a message object can be changed without clearing MsgVal:
               •     Data0[7:0] to Data7[7:0]
               •     TxRqst
               •     NewDat
               •     MsgLst
               •     IntPnd


      Message Object Reconfiguration for Frame Transmission
               To configure a message object to transmit data frames, set the Dir field to 1, and either set UMask to 0 or
               set RmtEn to 1.
               Before changing any of the following configuration and control bits, you must set MsgVal to 0:
               •     Dir
               •     RxIE
               •     TxIE
               •     RmtEn
               •     EoB
               •     UMask
               •     Msk[28:0]
               •     MXtd
               •     MDir

               The following fields of a message object can be changed without clearing MsgVal:
               •     ID[28:0]
               •     Xtd
               •     DLC[3:0]
               •     Data0[7:0] to Data7[7:0]
               •     TxRqst
               •     NewDat
               •     MsgLst
               •     IntPnd



      CAN Controller Address Map and Register Definitions
               The address map and register definitions for the HPS-FPGA bridge consist of the following regions:
               • CAN Controller Module 0
               • CAN Controller Module 1
               Related Information
               • Introduction to the Hard Processor System on page 2-1
                 The base addresses of all modules are also listed in the Introduction to the Hard Processor System
                 chapter.
               • https://www.intel.com/content/www/us/en/programmable/hps/cyclone-v/hps.html




Altera Corporation                                                                                             CAN Controller

                                                                                                             Send Feedback
<!-- p.26-15 (pdf 3198) -->
cv_5v4
2020.02.28                                                                  CAN Controller Module Address Map      26-15

      CAN Controller Module Address Map
                Registers in the CAN Controller module NOTE: These descriptions apply only to SoC devices that support
                the CAN module.


                               Module Instance                                       Base Address
             can0                                                0xFFC00000

             can1                                                0xFFC01000


             Protocol Group

                    Register               Offset   Width Acces    Reset Value                   Description
                                                            s
             CCTRL on page 26-18             0x0     32     RW        0x1        Control Register
             CSTS on page 26-21              0x4     32     RO        0x7        Status Register
             CERC on page 26-24              0x8     32     RO        0x0        Error Counter Register
             CBT on page 26-25               0xC     32     RW       0x2301      Bit Timing / BRP Extension
                                                                                 Register
             CIR on page 26-27              0x10     32     RO        0x0        Interrupt Register
             CTR on page 26-28              0x14     32     RW        0x0        Test Register
             CFR on page 26-29              0x18     32     RW        0x0        Function Register
             CRR on page 26-31              0x20     32     RO     0x11161128    Core Release Register
             HWS on page 26-31              0x24     32     RO        0x3        Hardware Configuration Status
                                                                                 Register


             Message Handler Group

                    Register               Offset   Width Acces    Reset Value                   Description
                                                            s
             MOTRX on page 26-35            0x84     32     RO        0x0        Transmission Request X Register
             MOTRA on page 26-40            0x88     32     RO        0x0        Transmission Request A Register
             MOTRB on page 26-49            0x8C     32     RO        0x0        Transmission Request B Register
             MOTRC on page 26-58            0x90     32     RO        0x0        Transmission Request C Register
             MOTRD on page 26-66            0x94     32     RO        0x0        Transmission Request D Register
             MONDX on page 26-75            0x98     32     RO        0x0        New Data X Register
             MONDA on page 26-80            0x9C     32     RO        0x0        New Data A Register
             MONDB on page 26-91            0xA0     32     RO        0x0        New Data B Register
             MONDC on page 26-102           0xA4     32     RO        0x0        New Data C Register


 CAN Controller                                                                                           Altera Corporation

         Send Feedback
<!-- p.26-16 (pdf 3199) -->
                                                                                                                      cv_5v4
    26-16      Protocol Group Register Descriptions                                                                2020.02.28

                     Register              Offset     Width Acces   Reset Value                Description
                                                              s
            MONDD on page 26-114            0xA8       32    RO        0x0        New Data D Register
            MOIPX on page 26-125            0xAC       32    RO        0x0        Interrupt Pending X Register
            MOIPA on page 26-131            0xB0       32    RO        0x0        Interrupt Pending A Register
            MOIPB on page 26-140            0xB4       32    RO        0x0        Interrupt Pending B Register
            MOIPC on page 26-148            0xB8       32    RO        0x0        Interrupt Pending C Register
            MOIPD on page 26-157            0xBC       32    RO        0x0        Interrupt Pending D Register
            MOVALX on page 26-166           0xC0       32    RO        0x0        Message Valid X Register
            MOVALA on page 26-172           0xC4       32    RO        0x0        Message Valid A Register
            MOVALB on page 26-180           0xC8       32    RO        0x0        Message Valid B Register
            MOVALC on page 26-189           0xCC       32    RO        0x0        Message Valid C Register
            MOVALD on page 26-197           0xD0       32    RO        0x0        Message Valid D Register


            Message Interface Group

                     Register              Offset     Width Acces   Reset Value                Description
                                                              s
            IF1CMR on page 26-208          0x100       32    RW        0x1        IF1 Command Register
            IF1MSK on page 26-213          0x104       32    RW     0xFFFFFFFF    IF1 Mask Register
            IF1ARB on page 26-215          0x108       32    RW        0x0        IF1 Arbitration Register
            IF1MCTR on page 26-            0x10C       32    RW        0x0        IF1 Message Control Register
            216

            IF1DA on page 26-219           0x110       32    RW        0x0        IF1 Data A Register
            IF1DB on page 26-220           0x114       32    RW        0x0        IF1 Data B Register
            IF2CMR on page 26-221          0x120       32    RW        0x1        IF2 Command Register
            IF2MSK on page 26-225          0x124       32    RW     0xFFFFFFFF    IF2 Mask Register
            IF2ARB on page 26-227          0x128       32    RW        0x0        IF2 Arbitration Register
            IF2MCTR on page 26-            0x12C       32    RW        0x0        IF2 Message Control Register
            228

            IF2DA on page 26-231           0x130       32    RW        0x0        IF2 Data A Register
            IF2DB on page 26-232           0x134       32    RW        0x0        IF2 Data B Register


      Protocol Group Register Descriptions
               These registers are related to the CAN protocol controller in the CAN Core. They control the operating
               modes and the configuration of the CAN bit timing and provide status information.
               Offset: 0x0



Altera Corporation                                                                                           CAN Controller

                                                                                                         Send Feedback
<!-- p.26-17 (pdf 3200) -->
cv_5v4
2020.02.28                                                                  Protocol Group Register Descriptions     26-17

              CCTRL on page 26-18
              Control Register
              CSTS on page 26-21
              Status Register
              CERC on page 26-24
              Error Counter Register
              CBT on page 26-25
              This register is only writable if bits CCTRL.CCE and CCTRL.Init are set. The CAN bit time may be
              programed in the range of [4 .. 25] time quanta. The CAN time quantum may be programmed in the range
              of [1 .. 1024] CAN_CLK periods. For details see Application Note 001 "Configuration of Bit Timing". The
              actual interpretation by the hardware of this value is such that one more than the value programmed here
              is used. TSeg1 is the sum of Prop_Seg and Phase_Seg1. TSeg2 is Phase_Seg2. Therefore the length of the
              bit time is (programmed values) [TSeg1 + TSeg2 + 3] tq or (functional values) [Sync_Seg + Prop_Seg +
              Phase_Seg1 + Phase_Seg2] tq.
              CIR on page 26-27
              If several interrupts are pending, the CAN Interrupt Register will point to the pending interrupt with the
              highest priority, disregarding their chronological order. An interrupt remains pending until the CPU has
              cleared it. If IntID is different from 0x00 and CCTRL.MIL is set, the interrupt port CAN_INT_MO is
              active. The interrupt port remains active until IntID is back to value 0x00 (the cause of the interrupt is
              reset) or until CCTRL.MIL is reset. If CCTRL.ILE is set and CCTRL.MIL is reseted the Message Object
              interrupts will be routed to interrupt port CAN_INT_STATUS. The interrupt port remains active until
              IntID is back to value 0x00 (the cause of the interrupt is reset) or until CCTRL.MIL is set or CCTRL.ILE is
              reset. The Message Object's interrupt priority decreases with increasing message number. A message
              interrupt is cleared by clearing the Message Object's IntPnd bit.
              CTR on page 26-28
              The Test Mode is entered by setting bit CCTRL.Test to one. In Test Mode the bits EXL, Tx1, Tx0, LBack
              and Silent in the Test Register are writable. Bit Rx monitors the state of pin CAN_RXD and therefore is
              only readable. All Test Register functions are disabled when bit Test is reset to zero. Loop Back Mode and
              CAN_TXD Control Mode are hardware test modes, not to be used by application programs. Note: This
              register is only writable if bit CCTRL.Test is set.
              CFR on page 26-29
              The Function Register controls the features RAM_Initialisation and Power_Down also by application
              register. The CAN module can be prepared for Power_Down by setting the port CAN_CLKSTOP_REQ to
              one or writing to CFR.ClkStReq a one. The power down state is left by setting port CAN_CLKSTOP_REQ
              to zero or writing to CFR.ClkStReq a zero, acknowledged by CAN_CLKSTOP_ACK is going to zero as
              well as CFR.ClkStAck. The CCTRL.Init bit is left one and has to be written by the application to re-enable
              CAN transfers. Note: It's recommended to use either the ports CAN_CLKSTOP_REQ and
              CAN_CLKSTOP_ACK or the CCTRL.ClkStReq and CFR.ClkStAck. The application CFR.ClkStReq
              showsalso the actual status of the portCAN_CLKSTOP_REQ.
              CRR on page 26-31
              Core Release Register
              HWS on page 26-31
              Hardware Configuration Status Register




 CAN Controller                                                                                             Altera Corporation

         Send Feedback
<!-- p.26-18 (pdf 3201) -->
                                                                                                                                          cv_5v4
    26-18         CCTRL                                                                                                                2020.02.28

            CCTRL
               Control Register


                       Module Instance                                Base Address                           Register Address
            can0                                             0xFFC00000                        0xFFC00000

            can1                                             0xFFC01000                        0xFFC01000


                  Offset: 0x0
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                        Bit Fields

            31        30        29      28       27    26        25     24      23     22      21     20      19     18         17       16

                                                      Reserved                                                DE2   DE1      MIL     Reserved
                                                                                                               RW    RW       RW
                                                                                                              0x0   0x0      0x0

            15        14        13      12       11    10        9      8        7      6       5      4       3     2          1        0

                                      Reserved                                Test     CCE     DAR   Reser    EIE   SIE      ILE       Init
                                                                                                      ved
                                                                                RW      RW      RW             RW    RW       RW      RW 0x1
                                                                               0x0     0x0     0x0            0x0   0x0      0x0



            CCTRL Fields

            Bit                      Name                                        Description                              Access      Reset
            19       DE2                               DMA Enable for IF2                                                  RW          0x0

                                                       Value                         Description
                                                       0x0       Module DMA output port CAN_IF2DMA is
                                                                 always LOW.
                                                       0x1       Requesting a message object transfer from
                                                                 IF2 to Message RAM or vice versa with
                                                                 IF2CMR.DMAactive enabled the end of the
                                                                 transfer will be marked with setting port
                                                                 CAN_IF2DMA to one. The port remains one
                                                                 until first access to one of the IF2 registers.




Altera Corporation                                                                                                               CAN Controller

                                                                                                                             Send Feedback
<!-- p.26-19 (pdf 3202) -->
cv_5v4
2020.02.28                                                                                 CCTRL      26-19

             Bit          Name                         Description                         Access    Reset
             18    DE1           DMA Enable for IF1                                         RW        0x0

                                 Value                     Description
                                 0x0     Module DMA output port CAN_IF1DMA is
                                         always LOW.
                                 0x1     Requesting a message object transfer from
                                         IF1 to Message RAM or vice versa with
                                         IF1CMR.DMAactive enabled the end of the
                                         transfer will be marked with setting port
                                         CAN_IF1DMA to one. The port remains one
                                         until first access to one of the IF1 registers.

             17    MIL           Message Object Interrupt Line Enable                       RW        0x0

                                 Value                    Description
                                 0x0     Message Object Interrupt CAN_INT_MO is
                                         always LOW. If CCTRL.ILE is enabled all
                                         message object interrupts are routed to line
                                         CAN_INT_STATUS otherwise no message
                                         object interrupt will be visible.
                                 0x1     Message object interrupts will set CAN_INT_
                                         MO to one, signal remains one until all
                                         pending interrupts are processed.

             7     Test          Test Mode Enable                                           RW        0x0

                                 Value                     Description
                                 0x0     Normal Operation.
                                 0x1     Test Mode. Enables the write access to Test
                                         Register CTR.

             6     CCE           Configuration Change Enable                                RW        0x0

                                 Value                    Description
                                 0x0     The CPU has no write access to the configu‐
                                         ration registers.
                                 0x1     The CPU has write access to the Bit Timing
                                         Register CBT (while CCTRL.Init = 1).




 CAN Controller                                                                              Altera Corporation

         Send Feedback
<!-- p.26-20 (pdf 3203) -->
                                                                                                        cv_5v4
    26-20         CCTRL                                                                              2020.02.28

            Bit            Name                        Description                       Access     Reset
            5        DAR          Disable Automatic Retransmission                        RW         0x0

                                  Value                     Description
                                  0x0     Automatic Retransmission of not successful
                                          messages enabled.
                                  0x1     Automatic Retransmission disabled.

            3        EIE          Error Interrupt Enable                                  RW         0x0

                                  Value                     Description
                                  0x0     CSTS.PER, CSTS.BOff and CSTS.EWarn flags
                                          will still be updated, but without affecting
                                          interrupt line CAN_INT_STATUS and
                                          Interrupt register CIR
                                  0x1     If CSTS.PER flag is one, or CSTS.BOff or
                                          CSTS.EWarn are changed, the interrupt line
                                          CAN_INT_STATUS gets active (if ILE=1)
                                          and CIR.StatusInt is set.

            2        SIE          Status Interrupt Enable                                 RW         0x0

                                  Value                     Description
                                  0x0     CSTS.RxOk, CSTS.TxOk and CSTS.LEC will
                                          still be updated, but without affecting
                                          interrupt line CAN_INT_STATUS and
                                          Interrupt register CIR.
                                  0x1     When a message transfer is successfully
                                          completed or a CAN bus error is detected,
                                          indicated by flags CSTS.RxOk, CSTS.TxOk
                                          and CSTS.LEC, the interrupt line CAN_INT_
                                          STATUS gets active (if ILE=1) and
                                          CIR.StatusInt is set.

            1        ILE          Module Interrupt Line Enable                            RW         0x0

                                  Value                     Description
                                  0x0     Module Interrupt Line CAN_INT_STATUS
                                          is always LOW.
                                  0x1     Error and status interrupts (if CCTRL.EIE=1
                                          and CCTRL.SIE=1) will set line CAN_INT_
                                          STATUS to one, signal remains one until all
                                          pending interrupts are processed. If MIL is
                                          disabled, the message object interrupts will
                                          also affect this interrupt line.




Altera Corporation                                                                             CAN Controller

                                                                                            Send Feedback
<!-- p.26-21 (pdf 3204) -->
cv_5v4
2020.02.28                                                                                                   CSTS      26-21

             Bit                 Name                                 Description                          Access     Reset
             0        Init                       Initialization Note: Due to the synchronization             RW        0x1
                                                 mechanism between the two clock domains, there
                                                 may be a delay until the value written to CCTRL.Init
                                                 can be read back. Therefore the programmer has to
                                                 assure that the previous value written to CCTRL.Init
                                                 has been accepted by reading CCTRL.Init before
                                                 setting CCTRL.Init to a new value.\n Note: The Bus_
                                                 Off recovery sequence (see CAN Specification Rev.
                                                 2.0) cannot be shortened by setting or resetting
                                                 CCTRL.Init. If the device goes Bus_Off, it will set
                                                 CCTRL.Init of its own accord, stopping all bus
                                                 activities. Once CCTRL.Init has been cleared by the
                                                 CPU, the device will then wait for 129 occurrences of
                                                 Bus Idle (129 * 11 consecutive recessive bits) before
                                                 resuming normal operations. At the end of the Bus_
                                                 Off recovery sequence, the Error Management
                                                 Counters will be reset. During the waiting time after
                                                 the resetting of CCTRL.Init, each time a sequence of
                                                 11 recessive bits has been monitored, a Bit0Error code
                                                 is written to the Status Register, enabling the CPU to
                                                 readily check up whether the CAN bus is stuck at
                                                 dominant or continuously disturbed and to monitor
                                                 the proceeding of the us_Off recovery sequence.

                                                    Value                    Description
                                                 0x0         Normal Operation.
                                                 0x1         Initialization is started.



             CSTS
                Status Register


                        Module Instance                     Base Address                         Register Address
             can0                                      0xFFC00000                   0xFFC00004

             can1                                      0xFFC01000                   0xFFC01004


                   Offset: 0x4
                   Access: RO
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.




 CAN Controller                                                                                               Altera Corporation

         Send Feedback
<!-- p.26-22 (pdf 3205) -->
                                                                                                                                     cv_5v4
    26-22         CSTS                                                                                                            2020.02.28

                                                                 Bit Fields

            31        30     29      28   27   26       25      24       23     22      21     20     19    18         17          16

                                                                Reserved

            15        14     13      12   11   10       9        8        7      6       5     4      3     2          1           0

                              Reserved                          PER    BOff    EWarn EPASS    RxOK   TxOK                  LEC
                                                                 RO      RO      RO      RO    RO     RO            RO 0x7
                                                                0x0     0x0     0x0     0x0   0x0    0x0



            CSTS Fields

            Bit                   Name                                    Description                            Access          Reset
            8        PER                       Parity Error Detected                                              RO              0x0

                                               Value                          Description
                                               0x0      No parity error detected since last read
                                                        access.
                                               0x1      The Parity CheckMechanism has detected a
                                                        parity error in the Message RAM, this bit will
                                                        be reset if Status Register is read

            7        BOff                      Bus_Off Status                                                     RO              0x0

                                                Value                         Description
                                               0x0          The CAN module is not Bus_Off.
                                               0x1          The CAN module is in Bus_Off state.

            6        EWarn                     Warning Status                                                     RO              0x0

                                               Value                          Description
                                               0x0      Both error counters are below the error
                                                        warning limit of 96.
                                               0x1      At least one of the error counters in the EML
                                                        has reached the error warning limit of 96.




Altera Corporation                                                                                                      CAN Controller

                                                                                                                    Send Feedback
<!-- p.26-23 (pdf 3206) -->
cv_5v4
2020.02.28                                                                                      CSTS     26-23

             Bit           Name                         Description                           Access    Reset
             5     EPASS          Error Passive                                                RO        0x0

                                  Value                     Description
                                  0x0     The CAN Core is in the error active state. It
                                          normally takes part in bus communication
                                          and sends an active error flag when an error
                                          has been detected.
                                  0x1     The CAN Core is in the error passive state as
                                          defined in the CAN Specification.

             4     RxOK           Received a Message Successfully                              RO        0x0

                                  Value                     Description
                                  0x0     Since this bit was read by the CPU, no
                                          message has been successfully received. This
                                          bit is never reset by CAN internal events.
                                  0x1     Since this bit was last reset by a read access of
                                          the CPU, a message has been successfully
                                          received (independently of the result of
                                          acceptance filtering). This bit will be reset by
                                          reading the Status Register.

             3     TxOK           Transmitted a Message Successfully                           RO        0x0

                                  Value                     Description
                                  0x0     Since this bit was last read by the CPU, no
                                          message has been successfully transmitted.
                                          This bit is never reset by CAN internal events.
                                  0x1     Since this bit was last reset by a read access of
                                          the CPU, a message has been successfully
                                          (error free and acknowledged by at least one
                                          other node) transmitted. This bit will be reset
                                          by reading the Status Register.




 CAN Controller                                                                                 Altera Corporation

         Send Feedback
<!-- p.26-24 (pdf 3207) -->
                                                                                                                  cv_5v4
    26-24         CERC                                                                                         2020.02.28

            Bit            Name                               Description                          Access     Reset
            2:0      LEC                The LEC field holds a code which indicates the type of      RO         0x7
                                        the last error to occur on the CAN bus. This field will
                                        be cleared to 0 when a message has been transferred
                                        (reception or transmission) without error.

                                        Value                     Description
                                        0x0     Set together with CSTS.RxOK or
                                                CSTS.TxOK.
                                        0x1     More than 5 equal bits in a sequence have
                                                occurred in a part of a received message
                                                where this is not allowed.
                                        0x2     A fixed format part of a received frame has
                                                the wrong format.
                                        0x3     The message this CAN Core transmitted was
                                                not acknowledged by another node.
                                        0x4     During the transmission of a message (with
                                                the exception of the arbitration field), the
                                                device wanted to send a recessive level (bit of
                                                logical value 1), but the monitored bus value
                                                was dominant.
                                        0x5     During the transmission of a message (or
                                                acknowledge bit, or active error flag, or
                                                overload flag), the device wanted to send a
                                                dominant level (data or identifier bit logical
                                                value 0), but the monitored bus value was
                                                recessive. During Bus_Off recovery this status
                                                is set each time a sequence of 11 recessive bits
                                                has been monitored. This enables the CPU to
                                                monitor the proceeding of the Bus_Off
                                                recovery sequence (indicating the bus is not
                                                stuck at dominant or continuously disturbed)
                                                .
                                        0x6     The CRC checksum was incorrect in the
                                                message received, the CRC received for an
                                                incoming message does not match with the
                                                calculated CRC for the received data.
                                        0x7     Any read access to the Status Register re
                                                initializes the LEC to 7. When the LEC shows
                                                the value 7, no CAN bus event was detected
                                                since the last CPU read access to the Status
                                                Register.



            CERC
               Error Counter Register




Altera Corporation                                                                                       CAN Controller

                                                                                                      Send Feedback
<!-- p.26-25 (pdf 3208) -->
cv_5v4
2020.02.28                                                                                                                CBT     26-25

                        Module Instance                             Base Address                          Register Address
             can0                                            0xFFC00000                      0xFFC00008

             can1                                            0xFFC01000                      0xFFC01008


                   Offset: 0x8
                   Access: RO
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                      Bit Fields

             31        30        29      28     27     26      25     24      23     22      21    20      19     18         17     16

                                                                      Reserved

             15        14        13      12     11     10      9      8        7      6       5    4        3     2          1      0

             RP                                REC                                                        TEC
        RO 0x0                                RO 0x0                                                    RO 0x0



             CERC Fields

             Bit                      Name                                     Description                             Access     Reset
             15       RP                                                                                                RO         0x0
                                                       Value                       Description
                                                       0x0     The Receive Error Counter is below the error
                                                               passive level.
                                                       0x1     The Receive Error Counter has reached the
                                                               error passive level as defined in the CAN
                                                               Specification.

         14:8         REC                              Actual state of the Receive Error Counter. Values                RO         0x0
                                                       between 0 and 127.

             7:0      TEC                              Actual state of the Transmit Error Counter. Values               RO         0x0
                                                       between 0 and 255.


             CBT
                This register is only writable if bits CCTRL.CCE and CCTRL.Init are set. The CAN bit time may be
                programed in the range of [4 .. 25] time quanta. The CAN time quantum may be programmed in the range
                of [1 .. 1024] CAN_CLK periods. For details see Application Note 001 "Configuration of Bit Timing". The
                actual interpretation by the hardware of this value is such that one more than the value programmed here
                is used. TSeg1 is the sum of Prop_Seg and Phase_Seg1. TSeg2 is Phase_Seg2. Therefore the length of the



 CAN Controller                                                                                                          Altera Corporation

         Send Feedback
<!-- p.26-26 (pdf 3209) -->
                                                                                                                                         cv_5v4
    26-26         CBT                                                                                                                 2020.02.28

                  bit time is (programmed values) [TSeg1 + TSeg2 + 3] tq or (functional values) [Sync_Seg + Prop_Seg +
                  Phase_Seg1 + Phase_Seg2] tq.


                        Module Instance                           Base Address                            Register Address
            can0                                        0xFFC00000                           0xFFC0000C

            can1                                        0xFFC01000                           0xFFC0100C


                  Offset: 0xC
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                    Bit Fields

            31          30      29      28   27    26        25     24      23          22   21    20      19      18          17       16

                                                  Reserved                                                                BRPE
                                                                                                                         RW 0x0

            15          14      13      12   11    10        9      8        7          6     5    4        3      2           1        0

      Reserved               TSeg2                   TSeg1                        SJW                            BRP
                             RW 0x2                 RW 0x3                       RW 0x0                         RW 0x1



            CBT Fields

            Bit                      Name                                    Description                                Access       Reset
        19:16        BRPE                          By programming BRPE the Baud Rate Prescaler can                        RW          0x0
                                                   be extended to values up to 1023. The actual interpre‐
                                                   tation by the hardware is that one more than the value
                                                   programmed by BRPE (MSBs) and BRP (LSBs) is
                                                   used.

        14:12        TSeg2                         Valid values for TSeg2 are [0 .. 7].                                   RW          0x2

         11:8        TSeg1                         Valid values for TSeg1 are [1 .. 15].                                  RW          0x3

            7:6      SJW                           Valid programmed values are [0 .. 3]. The actual                       RW          0x0
                                                   interpretation by the hardware of this value is such
                                                   that one more than the value programmed here is
                                                   used.




Altera Corporation                                                                                                              CAN Controller

                                                                                                                           Send Feedback
<!-- p.26-27 (pdf 3210) -->
cv_5v4
2020.02.28                                                                                                                 CIR     26-27

             Bit                     Name                                       Description                             Access     Reset
             5:0      BRP                               The value by which the oscillator frequency is divided           RW         0x1
                                                        for generating the bit time quanta. The bit time is
                                                        built up from a multiple of this quanta. Valid values
                                                        for the Baud Rate Prescaler are [0 .. 63]. The actual
                                                        interpretation by the hardware of this value is such
                                                        that one more than the value programmed here is
                                                        used.


             CIR
                   If several interrupts are pending, the CAN Interrupt Register will point to the pending interrupt with the
                   highest priority, disregarding their chronological order. An interrupt remains pending until the CPU has
                   cleared it. If IntID is different from 0x00 and CCTRL.MIL is set, the interrupt port CAN_INT_MO is
                   active. The interrupt port remains active until IntID is back to value 0x00 (the cause of the interrupt is
                   reset) or until CCTRL.MIL is reset. If CCTRL.ILE is set and CCTRL.MIL is reseted the Message Object
                   interrupts will be routed to interrupt port CAN_INT_STATUS. The interrupt port remains active until
                   IntID is back to value 0x00 (the cause of the interrupt is reset) or until CCTRL.MIL is set or CCTRL.ILE is
                   reset. The Message Object's interrupt priority decreases with increasing message number. A message
                   interrupt is cleared by clearing the Message Object's IntPnd bit.


                        Module Instance                             Base Address                           Register Address
             can0                                            0xFFC00000                       0xFFC00010

             can1                                            0xFFC01000                       0xFFC01010


                   Offset: 0x10
                   Access: RO
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                       Bit Fields

             31        30       29      28      27      26     25     24       23     22      21    20      19     18         17     16

                                                                      Reserved

             15        14       13      12      11      10     9      8         7     6        5    4        3     2          1      0

       StatusIn                              Reserved                                                    IntId
           t
                                                                                                         RO 0x0
        RO 0x0




 CAN Controller                                                                                                           Altera Corporation

         Send Feedback
<!-- p.26-28 (pdf 3211) -->
                                                                                                                                       cv_5v4
    26-28         CTR                                                                                                               2020.02.28

            CIR Fields

            Bit                     Name                                     Description                               Access      Reset
            15       StatusInt                       The Status Interrupt is cleared by reading the Status              RO          0x0
                                                     Register.

            7:0      IntId                           0x00 No Message Object interrupt is pending. 0x01-                 RO          0x0
                                                     0x80 Number of Message Object which caused the
                                                     interrupt. 0x81-0xFF unused.


            CTR
               The Test Mode is entered by setting bit CCTRL.Test to one. In Test Mode the bits EXL, Tx1, Tx0, LBack
               and Silent in the Test Register are writable. Bit Rx monitors the state of pin CAN_RXD and therefore is
               only readable. All Test Register functions are disabled when bit Test is reset to zero. Loop Back Mode and
               CAN_TXD Control Mode are hardware test modes, not to be used by application programs. Note: This
               register is only writable if bit CCTRL.Test is set.


                        Module Instance                          Base Address                             Register Address
            can0                                          0xFFC00000                         0xFFC00014

            can1                                          0xFFC01000                         0xFFC01014


                  Offset: 0x14
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                    Bit Fields

            31          30     29      28       27   26     25     24       23     22        21    20      19     18         17       16

                                                                   Reserved

            15          14     13      12       11   10      9      8        7     6          5     4       3     2          1        0

                                     Reserved                               Rx          Tx        LBack Silen            Reserved
                                                                                                           t
                                                                            RO      RW 0x0          RW
                                                                           0x0                     0x0    RW
                                                                                                         0x0




Altera Corporation                                                                                                            CAN Controller

                                                                                                                          Send Feedback
<!-- p.26-29 (pdf 3212) -->
cv_5v4
2020.02.28                                                                                                 CFR      26-29

             CTR Fields

             Bit              Name                                   Description                        Access     Reset
             7      Rx                         Monitors the actual value of the CAN_RXD pin.              RO        0x0

                                                Value                   Description
                                                0x0     The CAN bus is dominant (CAN_RXD = 0).
                                                0x1     The CAN bus is recessive (CAN_RXD = 1).

             6:5    Tx                         Controls CAN_TXD pin. Setting to non-zero disturbs         RW        0x0
                                               message transfer.

                                                Value                   Description
                                                0x0     Reset value, CAN_TXD is controlled by the
                                                        CAN_Core.
                                                0x1     Sample Point can be monitored at CAN_
                                                        TXD pin.
                                                0x2     CAN_TXD pin drives a dominant (0) value.
                                                0x3     CAN_TXD pin drives a recessive (1) value.

             4      LBack                      Loop Back Mode                                             RW        0x0

                                                 Value                   Description
                                                0x0        Loop Back Mode is disabled.
                                                0x1        Loop Back Mode is enabled.

             3      Silent                     Silent Mode                                                RW        0x0

                                                  Value                   Description
                                                0x0        Normal operation.
                                                0x1        The CAN is in Silent Mode.



             CFR
                The Function Register controls the features RAM_Initialisation and Power_Down also by application
                register. The CAN module can be prepared for Power_Down by setting the port CAN_CLKSTOP_REQ to
                one or writing to CFR.ClkStReq a one. The power down state is left by setting port CAN_CLKSTOP_REQ
                to zero or writing to CFR.ClkStReq a zero, acknowledged by CAN_CLKSTOP_ACK is going to zero as
                well as CFR.ClkStAck. The CCTRL.Init bit is left one and has to be written by the application to re-enable
                CAN transfers. Note: It's recommended to use either the ports CAN_CLKSTOP_REQ and
                CAN_CLKSTOP_ACK or the CCTRL.ClkStReq and CFR.ClkStAck. The application CFR.ClkStReq
                showsalso the actual status of the portCAN_CLKSTOP_REQ.



 CAN Controller                                                                                            Altera Corporation

         Send Feedback
<!-- p.26-30 (pdf 3213) -->
                                                                                                                                    cv_5v4
    26-30         CFR                                                                                                            2020.02.28

                        Module Instance                          Base Address                          Register Address
            can0                                        0xFFC00000                        0xFFC00018

            can1                                        0xFFC01000                        0xFFC01018


                  Offset: 0x18
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                   Bit Fields

            31          30     29      28   27    26        25     24      23     22      21    20      19     18         17       16

                                                                   Reserved

            15          14     13      12   11    10        9      8        7      6       5    4        3     2          1        0

                                                 Reserved                                              RAMin Reser ClkSt       ClkStAck
                                                                                                        it    ved   Req
                                                                                                                                RO 0x0
                                                                                                         RW             RW
                                                                                                        0x0            0x0



            CFR Fields

            Bit                     Name                                    Description                             Access      Reset
            3        RAMinit                      Request for automatic RAM Initialization                           RW          0x0

                                                  Value                         Description
                                                  0x0       No automatic RAM Initialization is
                                                            requested, if once a ram initialization is
                                                            started a write of a zero will be ignored. The
                                                            Bit is cleared by hardware, after RAM Initiali‐
                                                            zation is completed.
                                                  0x1       Start automatic RAM Initialization. All
                                                            message objects will be written with zeros
                                                            and the parity bits will be set. The RAMInit
                                                            Bit will return to zero after the RAM-Initiali‐
                                                            zation process is completed. A RAM Initiali‐
                                                            zation Request is only possible if CCTRL.Init
                                                            is set. The duration of the automatic RAM
                                                            Initialization is messagebuffer-size + 4 host_
                                                            clock cycles.

            1        ClkStReq                     Clock Stop Request                                                 RW          0x0

            0        ClkStAck                     Clock Stop Acknowledgement                                         RO          0x0




Altera Corporation                                                                                                         CAN Controller

                                                                                                                       Send Feedback
<!-- p.26-31 (pdf 3214) -->
cv_5v4
2020.02.28                                                                                                                CRR      26-31

             CRR
                Core Release Register


                        Module Instance                           Base Address                             Register Address
             can0                                          0xFFC00000                         0xFFC00020

             can1                                          0xFFC01000                         0xFFC01020


                   Offset: 0x20
                   Access: RO

                                                                    Bit Fields

             31        30       29      28       27   26     25     24          23    22      21    20      19     18         17     16

                        REL                                              STEP                                            YEAR
                      RO 0x1                                        RO 0x11                                             RO 0x6

             15        14       13      12       11   10     9      8           7     6        5    4        3     2          1      0

                                        MON                                                                DAY
                                       RO 0x11                                                           RO 0x28



             CRR Fields

             Bit                     Name                                       Description                             Access     Reset
         31:28       REL                                                                                                 RO         0x1

         27:20       STEP                                                                                                RO        0x11

         19:16       YEAR                                                                                                RO         0x6

         15:8        MON                                                                                                 RO        0x11

             7:0     DAY                                                                                                 RO        0x28


             HWS
               Hardware Configuration Status Register


                        Module Instance                           Base Address                             Register Address
             can0                                          0xFFC00000                         0xFFC00024

             can1                                          0xFFC01000                         0xFFC01024


                   Offset: 0x24
                   Access: RO




 CAN Controller                                                                                                           Altera Corporation

         Send Feedback
<!-- p.26-32 (pdf 3215) -->
                                                                                                                                  cv_5v4
    26-32         Message Handler Group Register Descriptions                                                                  2020.02.28

                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                  Bit Fields

            31        30     29      28     27     26      25    24       23     22      21    20   19    18          17           16

                                                                 Reserved

            15        14     13      12     11     10      9      8        7     6       5     4    3      2          1            0

                                                    Reserved                                             paren              mb_w
                                                                                                           RO              RO 0x3
                                                                                                          0x0



            HWS Fields

            Bit                   Name                                     Description                         Access         Reset
            2        paren                        Parity Generation                                              RO            0x0

                                                   Value                       Description
                                                   0x0      Parity generation harware is not present.
                                                   0x1      Parity generation harware is present.

            1:0      mb_w                         Message Buffer Count                                           RO            0x3

                                                        Value                    Description
                                                   0x0           16 Message Objects
                                                   0x1           32 Message Objects
                                                   0x2           64 Message Objects
                                                   0x3           128 Message Objects



      Message Handler Group Register Descriptions
                  These registers are related to the operation of the Message Handler. The Message Handler is a state
                  machine that controls the data transfer between the single ported Message RAM and the CAN Core's
                  Rx/Tx Shift Register. It also handles acceptance filtering and the interrupt setting as programmed in the
                  Control and Configuration Registers.
                  Offset: 0x84

                  MOTRX on page 26-35
                  Reading this register allows the CPU to quickly detect if any of the transmission request bits in each of the
                  MOTRA, MOTRB, MOTRC, and MOTRD Transmission Request Registers are set.




Altera Corporation                                                                                                     CAN Controller

                                                                                                                  Send Feedback
<!-- p.26-33 (pdf 3216) -->
cv_5v4
2020.02.28                                                          Message Handler Group Register Descriptions     26-33

              MOTRA on page 26-40
              Transmission request bits for Message Objects 1 to 32. By reading the TxRqst bits, the CPU can check for
              which Message Object a Transmission Request is pending. The TxRqst bit of a specific Message Object can
              be set/reset by the CPU via the IFx Message Interface Registers or set by the Message Handler after
              reception of a Remote Frame or reset by the Message Handler after a successful transmission.
              MOTRB on page 26-49
              Transmission request bits for Message Objects 33 to 64. By reading the TxRqst bits, the CPU can check for
              which Message Object a Transmission Request is pending. The TxRqst bit of a specific Message Object can
              be set/reset by the CPU via the IFx Message Interface Registers or set by the Message Handler after
              reception of a Remote Frame or reset by the Message Handler after a successful transmission.
              MOTRC on page 26-58
              Transmission request bits for Message Objects 65 to 96. By reading the TxRqst bits, the CPU can check for
              which Message Object a Transmission Request is pending. The TxRqst bit of a specific Message Object can
              be set/reset by the CPU via the IFx Message Interface Registers or set by the Message Handler after
              reception of a Remote Frame or reset by the Message Handler after a successful transmission.
              MOTRD on page 26-66
              Transmission request bits for Message Objects 97 to 128. By reading the TxRqst bits, the CPU can check
              for which Message Object a Transmission Request is pending. The TxRqst bit of a specific Message Object
              can be set/reset by the CPU via the IFx Message Interface Registers or set by the Message Handler after
              reception of a Remote Frame or reset by the Message Handler after a successful transmission.
              MONDX on page 26-75
              Reading this register allows the CPU to quickly detect if any of the new data bits in each of the MONDA,
              MONDB, MONDC, and MONDD New Data Registers are set.
              MONDA on page 26-80
              New data bits for Message Objects 1 to 32. By reading the NewDat bits, the CPU can check for which
              Message Object the data portion was updated. The NewDat bit of a specific Message Object can be set/
              reset by the CPU via the IFx Message Interface Registers or set by the Message Handler after reception of a
              Data Frame or reset by the Message Handler at start of a transmission.
              MONDB on page 26-91
              New data bits for Message Objects 33 to 64. By reading the NewDat bits, the CPU can check for which
              Message Object the data portion was updated. The NewDat bit of a specific Message Object can be set/
              reset by the CPU via the IFx Message Interface Registers or set by the Message Handler after reception of a
              Data Frame or reset by the Message Handler at start of a transmission.
              MONDC on page 26-102
              New data bits for Message Objects 65 to 96. By reading the NewDat bits, the CPU can check for which
              Message Object the data portion was updated. The NewDat bit of a specific Message Object can be set/
              reset by the CPU via the IFx Message Interface Registers or set by the Message Handler after reception of a
              Data Frame or reset by the Message Handler at start of a transmission.
              MONDD on page 26-114
              New data bits for Message Objects 97 to 128. By reading the NewDat bits, the CPU can check for which
              Message Object the data portion was updated. The NewDat bit of a specific Message Object can be set/
              reset by the CPU via the IFx Message Interface Registers or set by the Message Handler after reception of a
              Data Frame or reset by the Message Handler at start of a transmission.




 CAN Controller                                                                                            Altera Corporation

         Send Feedback
<!-- p.26-34 (pdf 3217) -->
                                                                                                                           cv_5v4
    26-34      Message Handler Group Register Descriptions                                                              2020.02.28

               MOIPX on page 26-125
               Reading this register allows the CPU to quickly detect if any of the interrupt pending bits in each of the
               MOIPA, MOIPB, MOIPC, and MOIPD Interrupt Pending Registers are set.
               MOIPA on page 26-131
               Interrupt pending bits for Message Objects 1 to 32. By reading the IntPnd bits, the CPU can check for
               which Message Object an interrupt is pending. The IntPnd bit of a specific Message Object can be set/reset
               by the CPU via the IFx Message Interface Registers or set by the Message Handler after reception or after a
               successful transmission of a frame. This will also affect the valid of IntID in the Interrupt Register.
               MOIPB on page 26-140
               Interrupt pending bits for Message Objects 33 to 64. By reading the IntPnd bits, the CPU can check for
               which Message Object an interrupt is pending. The IntPnd bit of a specific Message Object can be set/reset
               by the CPU via the IFx Message Interface Registers or set by the Message Handler after reception or after a
               successful transmission of a frame. This will also affect the valid of IntID in the Interrupt Register.
               MOIPC on page 26-148
               Interrupt pending bits for Message Objects 65 to 96. By reading the IntPnd bits, the CPU can check for
               which Message Object an interrupt is pending. The IntPnd bit of a specific Message Object can be set/reset
               by the CPU via the IFx Message Interface Registers or set by the Message Handler after reception or after a
               successful transmission of a frame. This will also affect the valid of IntID in the Interrupt Register.
               MOIPD on page 26-157
               Interrupt pending bits for Message Objects 97 to 128. By reading the IntPnd bits, the CPU can check for
               which Message Object an interrupt is pending. The IntPnd bit of a specific Message Object can be set/reset
               by the CPU via the IFx Message Interface Registers or set by the Message Handler after reception or after a
               successful transmission of a frame. This will also affect the valid of IntID in the Interrupt Register.
               MOVALX on page 26-166
               Reading this register allows the CPU to quickly detect if any of the message valid bits in each of the
               MOVALA, MOVALB, MOVALC, and MOVALD Message Valid Registers are set.
               MOVALA on page 26-172
               Message valid bits for Message Objects 1 to 32. By reading the MsgVal bits, the CPU can check for which
               Message Object is valid. The MsgVal bit of a specific Message Object can be set/reset by the CPU via the
               IFx Message Interface Registers.
               MOVALB on page 26-180
               Message valid bits for Message Objects 33 to 64. By reading the MsgVal bits, the CPU can check for which
               Message Object is valid. The MsgVal bit of a specific Message Object can be set/reset by the CPU via the
               IFx Message Interface Registers.
               MOVALC on page 26-189
               Message valid bits for Message Objects 65 to 96. By reading the MsgVal bits, the CPU can check for which
               Message Object is valid. The MsgVal bit of a specific Message Object can be set/reset by the CPU via the
               IFx Message Interface Registers.
               MOVALD on page 26-197
               Message valid bits for Message Objects 97 to 128. By reading the MsgVal bits, the CPU can check for
               which Message Object is valid. The MsgVal bit of a specific Message Object can be set/reset by the CPU via
               the IFx Message Interface Registers.




Altera Corporation                                                                                             CAN Controller

                                                                                                             Send Feedback
<!-- p.26-35 (pdf 3218) -->
cv_5v4
2020.02.28                                                                                                          MOTRX       26-35

             MOTRX
               Reading this register allows the CPU to quickly detect if any of the transmission request bits in each of the
               MOTRA, MOTRB, MOTRC, and MOTRD Transmission Request Registers are set.


                        Module Instance                          Base Address                          Register Address
             can0                                        0xFFC00000                       0xFFC00084

             can1                                        0xFFC01000                       0xFFC01084


                   Offset: 0x84
                   Access: RO
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                   Bit Fields

             31        30       29      28   27    26      25      24      23     22      21    20      19     18         17      16

                                                                   Reserved

             15        14       13      12   11    10       9      8        7      6       5     4       3     2          1       0

       TxRqstD_      TxRqs TxRqs TxRqs TxRqs TxRqs TxRqs TxRqs TxRqs TxRqs TxRqs TxRqs TxRqs TxRqs TxRqs                       TxRqstA_
           3          tD_2 tD_1 tD_0 tC_3 tC_2 tC_1 tC_0 tB_3 tB_2 tB_1 tB_0 tA_3 tA_2 tA_1                                        0
        RO 0x0         RO        RO     RO    RO    RO      RO     RO      RO      RO      RO    RO      RO    RO       RO      RO 0x0
                      0x0       0x0    0x0   0x0   0x0     0x0    0x0     0x0     0x0     0x0   0x0     0x0   0x0      0x0



             MOTRX Fields

             Bit                     Name                                   Description                             Access     Reset
             15      TxRqstD_3                     Each bit in this field is a logical OR of a byte of the           RO          0x0
                                                   MOTRD register. Array index i corresponds to byte i
                                                   of the MOTRD register.

                                                   Value                        Description
                                                   0x0     The Message Objects in the corresponding
                                                           byte of MOTRD are not waiting for transmis‐
                                                           sion.
                                                   0x1     One or more of the transmission of the
                                                           Message Objects in the corresponding byte of
                                                           MOTRD are requested and are not yet done.




 CAN Controller                                                                                                       Altera Corporation

         Send Feedback
<!-- p.26-36 (pdf 3219) -->
                                                                                                             cv_5v4
    26-36         MOTRX                                                                                   2020.02.28

            Bit              Name                         Description                         Access     Reset
            14       TxRqstD_2      Each bit in this field is a logical OR of a byte of the    RO         0x0
                                    MOTRD register. Array index i corresponds to byte i
                                    of the MOTRD register.

                                    Value                    Description
                                    0x0     The Message Objects in the corresponding
                                            byte of MOTRD are not waiting for transmis‐
                                            sion.
                                    0x1     One or more of the transmission of the
                                            Message Objects in the corresponding byte of
                                            MOTRD are requested and are not yet done.

            13       TxRqstD_1      Each bit in this field is a logical OR of a byte of the    RO         0x0
                                    MOTRD register. Array index i corresponds to byte i
                                    of the MOTRD register.

                                    Value                    Description
                                    0x0     The Message Objects in the corresponding
                                            byte of MOTRD are not waiting for transmis‐
                                            sion.
                                    0x1     One or more of the transmission of the
                                            Message Objects in the corresponding byte of
                                            MOTRD are requested and are not yet done.

            12       TxRqstD_0      Each bit in this field is a logical OR of a byte of the    RO         0x0
                                    MOTRD register. Array index i corresponds to byte i
                                    of the MOTRD register.

                                    Value                    Description
                                    0x0     The Message Objects in the corresponding
                                            byte of MOTRD are not waiting for transmis‐
                                            sion.
                                    0x1     One or more of the transmission of the
                                            Message Objects in the corresponding byte of
                                            MOTRD are requested and are not yet done.




Altera Corporation                                                                                  CAN Controller

                                                                                                 Send Feedback
<!-- p.26-37 (pdf 3220) -->
cv_5v4
2020.02.28                                                                                  MOTRX      26-37

             Bit           Name                         Description                         Access    Reset
             11    TxRqstC_3      Each bit in this field is a logical OR of a byte of the    RO        0x0
                                  MOTRC register. Array index i corresponds to byte i
                                  of the MOTRC register.

                                  Value                    Description
                                  0x0     The Message Objects in the corresponding
                                          byte of MOTRC are not waiting for transmis‐
                                          sion.
                                  0x1     One or more of the transmission of the
                                          Message Objects in the corresponding byte of
                                          MOTRC are requested and are not yet done.

             10    TxRqstC_2      Each bit in this field is a logical OR of a byte of the    RO        0x0
                                  MOTRC register. Array index i corresponds to byte i
                                  of the MOTRC register.

                                  Value                    Description
                                  0x0     The Message Objects in the corresponding
                                          byte of MOTRC are not waiting for transmis‐
                                          sion.
                                  0x1     One or more of the transmission of the
                                          Message Objects in the corresponding byte of
                                          MOTRC are requested and are not yet done.

             9     TxRqstC_1      Each bit in this field is a logical OR of a byte of the    RO        0x0
                                  MOTRC register. Array index i corresponds to byte i
                                  of the MOTRC register.

                                  Value                    Description
                                  0x0     The Message Objects in the corresponding
                                          byte of MOTRC are not waiting for transmis‐
                                          sion.
                                  0x1     One or more of the transmission of the
                                          Message Objects in the corresponding byte of
                                          MOTRC are requested and are not yet done.




 CAN Controller                                                                               Altera Corporation

         Send Feedback
<!-- p.26-38 (pdf 3221) -->
                                                                                                             cv_5v4
    26-38         MOTRX                                                                                   2020.02.28

            Bit              Name                         Description                         Access     Reset
            8        TxRqstC_0      Each bit in this field is a logical OR of a byte of the    RO         0x0
                                    MOTRC register. Array index i corresponds to byte i
                                    of the MOTRC register.

                                    Value                     Description
                                    0x0     The Message Objects in the corresponding
                                            byte of MOTRC are not waiting for transmis‐
                                            sion.
                                    0x1     One or more of the transmission of the
                                            Message Objects in the corresponding byte of
                                            MOTRC are requested and are not yet done.

            7        TxRqstB_3      Each bit in this field is a logical OR of a byte of the    RO         0x0
                                    MOTRB register. Array index i corresponds to byte i
                                    of the MOTRB register.

                                    Value                     Description
                                    0x0     The Message Objects in the corresponding
                                            byte of MOTRB are not waiting for transmis‐
                                            sion.
                                    0x1     One or more of the transmission of the
                                            Message Objects in the corresponding byte of
                                            MOTRB are requested and are not yet done.

            6        TxRqstB_2      Each bit in this field is a logical OR of a byte of the    RO         0x0
                                    MOTRB register. Array index i corresponds to byte i
                                    of the MOTRB register.

                                    Value                     Description
                                    0x0     The Message Objects in the corresponding
                                            byte of MOTRB are not waiting for transmis‐
                                            sion.
                                    0x1     One or more of the transmission of the
                                            Message Objects in the corresponding byte of
                                            MOTRB are requested and are not yet done.




Altera Corporation                                                                                  CAN Controller

                                                                                                 Send Feedback
<!-- p.26-39 (pdf 3222) -->
cv_5v4
2020.02.28                                                                                  MOTRX      26-39

             Bit           Name                         Description                         Access    Reset
             5     TxRqstB_1      Each bit in this field is a logical OR of a byte of the    RO        0x0
                                  MOTRB register. Array index i corresponds to byte i
                                  of the MOTRB register.

                                  Value                     Description
                                  0x0     The Message Objects in the corresponding
                                          byte of MOTRB are not waiting for transmis‐
                                          sion.
                                  0x1     One or more of the transmission of the
                                          Message Objects in the corresponding byte of
                                          MOTRB are requested and are not yet done.

             4     TxRqstB_0      Each bit in this field is a logical OR of a byte of the    RO        0x0
                                  MOTRB register. Array index i corresponds to byte i
                                  of the MOTRB register.

                                  Value                     Description
                                  0x0     The Message Objects in the corresponding
                                          byte of MOTRB are not waiting for transmis‐
                                          sion.
                                  0x1     One or more of the transmission of the
                                          Message Objects in the corresponding byte of
                                          MOTRB are requested and are not yet done.

             3     TxRqstA_3      Each bit in this field is a logical OR of a byte of the    RO        0x0
                                  MOTRA register. Array index i corresponds to byte i
                                  of the MOTRA register.

                                  Value                     Description
                                  0x0     The Message Objects in the corresponding
                                          byte of MOTRA are not waiting for transmis‐
                                          sion.
                                  0x1     One or more of the transmission of the
                                          Message Objects in the corresponding byte of
                                          MOTRA are requested and are not yet done.




 CAN Controller                                                                               Altera Corporation

         Send Feedback
<!-- p.26-40 (pdf 3223) -->
                                                                                                                      cv_5v4
    26-40         MOTRA                                                                                            2020.02.28

            Bit              Name                                  Description                         Access     Reset
            2        TxRqstA_2               Each bit in this field is a logical OR of a byte of the    RO         0x0
                                             MOTRA register. Array index i corresponds to byte i
                                             of the MOTRA register.

                                              Value                   Description
                                              0x0     The Message Objects in the corresponding
                                                      byte of MOTRA are not waiting for transmis‐
                                                      sion.
                                              0x1     One or more of the transmission of the
                                                      Message Objects in the corresponding byte of
                                                      MOTRA are requested and are not yet done.

            1        TxRqstA_1               Each bit in this field is a logical OR of a byte of the    RO         0x0
                                             MOTRA register. Array index i corresponds to byte i
                                             of the MOTRA register.

                                              Value                   Description
                                              0x0     The Message Objects in the corresponding
                                                      byte of MOTRA are not waiting for transmis‐
                                                      sion.
                                              0x1     One or more of the transmission of the
                                                      Message Objects in the corresponding byte of
                                                      MOTRA are requested and are not yet done.

            0        TxRqstA_0               Each bit in this field is a logical OR of a byte of the    RO         0x0
                                             MOTRA register. Array index i corresponds to byte i
                                             of the MOTRA register.

                                              Value                   Description
                                              0x0     The Message Objects in the corresponding
                                                      byte of MOTRA are not waiting for transmis‐
                                                      sion.
                                              0x1     One or more of the transmission of the
                                                      Message Objects in the corresponding byte of
                                                      MOTRA are requested and are not yet done.



            MOTRA
              Transmission request bits for Message Objects 1 to 32. By reading the TxRqst bits, the CPU can check for
              which Message Object a Transmission Request is pending. The TxRqst bit of a specific Message Object can
              be set/reset by the CPU via the IFx Message Interface Registers or set by the Message Handler after
              reception of a Remote Frame or reset by the Message Handler after a successful transmission.




Altera Corporation                                                                                           CAN Controller

                                                                                                          Send Feedback
<!-- p.26-41 (pdf 3224) -->
cv_5v4
2020.02.28                                                                                                          MOTRA       26-41

                        Module Instance                          Base Address                          Register Address
             can0                                        0xFFC00000                       0xFFC00088

             can1                                        0xFFC01000                       0xFFC01088


                   Offset: 0x88
                   Access: RO

                                                                   Bit Fields

             31        30       29      28   27    26      25      24      23     22      21    20      19     18         17      16

       TxRqst_       TxRqs TxRqs TxRqs TxRqs TxRqs TxRqs TxRqs TxRqs TxRqs TxRqs TxRqs TxRqs TxRqs TxRqs                       TxRqst_
          31          t_30 t_29 t_28 t_27 t_26 t_25 t_24 t_23 t_22 t_21 t_20 t_19 t_18 t_17                                       16
        RO 0x0         RO        RO     RO    RO    RO      RO     RO      RO      RO      RO    RO      RO    RO       RO     RO 0x0
                      0x0       0x0    0x0   0x0   0x0     0x0    0x0     0x0     0x0     0x0   0x0     0x0   0x0      0x0

             15        14       13      12   11    10       9      8        7      6       5     4       3     2          1       0

       TxRqst_       TxRqs TxRqs TxRqs TxRqs TxRqs TxRqs TxRqs TxRqs TxRqs TxRqs TxRqs TxRqs TxRqs TxRqs                       TxRqst_0
          15          t_14 t_13 t_12 t_11 t_10      t_9   t_8   t_7   t_6   t_5   t_4   t_3   t_2   t_1
                                                                                                                                RO 0x0
        RO 0x0         RO        RO     RO    RO    RO      RO     RO      RO      RO      RO    RO      RO    RO       RO
                      0x0       0x0    0x0   0x0   0x0     0x0    0x0     0x0     0x0     0x0   0x0     0x0   0x0      0x0



             MOTRA Fields

             Bit                     Name                                   Description                             Access     Reset
             31      TxRqst_31                     Transmission request bits for Message Objects 1 to 32.            RO          0x0
                                                   Array index i corresponds to Message Object i+1.

                                                   Value                        Description
                                                   0x0     This Message Object is not waiting for
                                                           transmission.
                                                   0x1     The transmission of this Message Object is
                                                           requested and is not yet done.

             30      TxRqst_30                     Transmission request bits for Message Objects 1 to 32.            RO          0x0
                                                   Array index i corresponds to Message Object i+1.

                                                   Value                        Description
                                                   0x0     This Message Object is not waiting for
                                                           transmission.
                                                   0x1     The transmission of this Message Object is
                                                           requested and is not yet done.




 CAN Controller                                                                                                       Altera Corporation

         Send Feedback
<!-- p.26-42 (pdf 3225) -->
                                                                                                            cv_5v4
    26-42         MOTRA                                                                                  2020.02.28

            Bit              Name                        Description                         Access     Reset
            29       TxRqst_29      Transmission request bits for Message Objects 1 to 32.    RO         0x0
                                    Array index i corresponds to Message Object i+1.

                                    Value                    Description
                                    0x0     This Message Object is not waiting for
                                            transmission.
                                    0x1     The transmission of this Message Object is
                                            requested and is not yet done.

            28       TxRqst_28      Transmission request bits for Message Objects 1 to 32.    RO         0x0
                                    Array index i corresponds to Message Object i+1.

                                    Value                    Description
                                    0x0     This Message Object is not waiting for
                                            transmission.
                                    0x1     The transmission of this Message Object is
                                            requested and is not yet done.

            27       TxRqst_27      Transmission request bits for Message Objects 1 to 32.    RO         0x0
                                    Array index i corresponds to Message Object i+1.

                                    Value                    Description
                                    0x0     This Message Object is not waiting for
                                            transmission.
                                    0x1     The transmission of this Message Object is
                                            requested and is not yet done.

            26       TxRqst_26      Transmission request bits for Message Objects 1 to 32.    RO         0x0
                                    Array index i corresponds to Message Object i+1.

                                    Value                    Description
                                    0x0     This Message Object is not waiting for
                                            transmission.
                                    0x1     The transmission of this Message Object is
                                            requested and is not yet done.




Altera Corporation                                                                                 CAN Controller

                                                                                                Send Feedback
<!-- p.26-43 (pdf 3226) -->
cv_5v4
2020.02.28                                                                                 MOTRA      26-43

             Bit           Name                        Description                         Access    Reset
             25    TxRqst_25      Transmission request bits for Message Objects 1 to 32.    RO        0x0
                                  Array index i corresponds to Message Object i+1.

                                  Value                    Description
                                  0x0     This Message Object is not waiting for
                                          transmission.
                                  0x1     The transmission of this Message Object is
                                          requested and is not yet done.

             24    TxRqst_24      Transmission request bits for Message Objects 1 to 32.    RO        0x0
                                  Array index i corresponds to Message Object i+1.

                                  Value                    Description
                                  0x0     This Message Object is not waiting for
                                          transmission.
                                  0x1     The transmission of this Message Object is
                                          requested and is not yet done.

             23    TxRqst_23      Transmission request bits for Message Objects 1 to 32.    RO        0x0
                                  Array index i corresponds to Message Object i+1.

                                  Value                    Description
                                  0x0     This Message Object is not waiting for
                                          transmission.
                                  0x1     The transmission of this Message Object is
                                          requested and is not yet done.

             22    TxRqst_22      Transmission request bits for Message Objects 1 to 32.    RO        0x0
                                  Array index i corresponds to Message Object i+1.

                                  Value                    Description
                                  0x0     This Message Object is not waiting for
                                          transmission.
                                  0x1     The transmission of this Message Object is
                                          requested and is not yet done.




 CAN Controller                                                                              Altera Corporation

         Send Feedback
<!-- p.26-44 (pdf 3227) -->
                                                                                                            cv_5v4
    26-44         MOTRA                                                                                  2020.02.28

            Bit              Name                        Description                         Access     Reset
            21       TxRqst_21      Transmission request bits for Message Objects 1 to 32.    RO         0x0
                                    Array index i corresponds to Message Object i+1.

                                    Value                    Description
                                    0x0     This Message Object is not waiting for
                                            transmission.
                                    0x1     The transmission of this Message Object is
                                            requested and is not yet done.

            20       TxRqst_20      Transmission request bits for Message Objects 1 to 32.    RO         0x0
                                    Array index i corresponds to Message Object i+1.

                                    Value                    Description
                                    0x0     This Message Object is not waiting for
                                            transmission.
                                    0x1     The transmission of this Message Object is
                                            requested and is not yet done.

            19       TxRqst_19      Transmission request bits for Message Objects 1 to 32.    RO         0x0
                                    Array index i corresponds to Message Object i+1.

                                    Value                    Description
                                    0x0     This Message Object is not waiting for
                                            transmission.
                                    0x1     The transmission of this Message Object is
                                            requested and is not yet done.

            18       TxRqst_18      Transmission request bits for Message Objects 1 to 32.    RO         0x0
                                    Array index i corresponds to Message Object i+1.

                                    Value                    Description
                                    0x0     This Message Object is not waiting for
                                            transmission.
                                    0x1     The transmission of this Message Object is
                                            requested and is not yet done.




Altera Corporation                                                                                 CAN Controller

                                                                                                Send Feedback
<!-- p.26-45 (pdf 3228) -->
cv_5v4
2020.02.28                                                                                 MOTRA      26-45

             Bit           Name                        Description                         Access    Reset
             17    TxRqst_17      Transmission request bits for Message Objects 1 to 32.    RO        0x0
                                  Array index i corresponds to Message Object i+1.

                                  Value                    Description
                                  0x0     This Message Object is not waiting for
                                          transmission.
                                  0x1     The transmission of this Message Object is
                                          requested and is not yet done.

             16    TxRqst_16      Transmission request bits for Message Objects 1 to 32.    RO        0x0
                                  Array index i corresponds to Message Object i+1.

                                  Value                    Description
                                  0x0     This Message Object is not waiting for
                                          transmission.
                                  0x1     The transmission of this Message Object is
                                          requested and is not yet done.

             15    TxRqst_15      Transmission request bits for Message Objects 1 to 32.    RO        0x0
                                  Array index i corresponds to Message Object i+1.

                                  Value                    Description
                                  0x0     This Message Object is not waiting for
                                          transmission.
                                  0x1     The transmission of this Message Object is
                                          requested and is not yet done.

             14    TxRqst_14      Transmission request bits for Message Objects 1 to 32.    RO        0x0
                                  Array index i corresponds to Message Object i+1.

                                  Value                    Description
                                  0x0     This Message Object is not waiting for
                                          transmission.
                                  0x1     The transmission of this Message Object is
                                          requested and is not yet done.




 CAN Controller                                                                              Altera Corporation

         Send Feedback
<!-- p.26-46 (pdf 3229) -->
                                                                                                            cv_5v4
    26-46         MOTRA                                                                                  2020.02.28

            Bit              Name                        Description                         Access     Reset
            13       TxRqst_13      Transmission request bits for Message Objects 1 to 32.    RO         0x0
                                    Array index i corresponds to Message Object i+1.

                                    Value                    Description
                                    0x0     This Message Object is not waiting for
                                            transmission.
                                    0x1     The transmission of this Message Object is
                                            requested and is not yet done.

            12       TxRqst_12      Transmission request bits for Message Objects 1 to 32.    RO         0x0
                                    Array index i corresponds to Message Object i+1.

                                    Value                    Description
                                    0x0     This Message Object is not waiting for
                                            transmission.
                                    0x1     The transmission of this Message Object is
                                            requested and is not yet done.

            11       TxRqst_11      Transmission request bits for Message Objects 1 to 32.    RO         0x0
                                    Array index i corresponds to Message Object i+1.

                                    Value                    Description
                                    0x0     This Message Object is not waiting for
                                            transmission.
                                    0x1     The transmission of this Message Object is
                                            requested and is not yet done.

            10       TxRqst_10      Transmission request bits for Message Objects 1 to 32.    RO         0x0
                                    Array index i corresponds to Message Object i+1.

                                    Value                    Description
                                    0x0     This Message Object is not waiting for
                                            transmission.
                                    0x1     The transmission of this Message Object is
                                            requested and is not yet done.




Altera Corporation                                                                                 CAN Controller

                                                                                                Send Feedback
<!-- p.26-47 (pdf 3230) -->
cv_5v4
2020.02.28                                                                                    MOTRA      26-47

             Bit              Name                        Description                         Access    Reset
             9     TxRqst_9          Transmission request bits for Message Objects 1 to 32.    RO        0x0
                                     Array index i corresponds to Message Object i+1.

                                     Value                    Description
                                     0x0     This Message Object is not waiting for
                                             transmission.
                                     0x1     The transmission of this Message Object is
                                             requested and is not yet done.

             8     TxRqst_8          Transmission request bits for Message Objects 1 to 32.    RO        0x0
                                     Array index i corresponds to Message Object i+1.

                                     Value                    Description
                                     0x0     This Message Object is not waiting for
                                             transmission.
                                     0x1     The transmission of this Message Object is
                                             requested and is not yet done.

             7     TxRqst_7          Transmission request bits for Message Objects 1 to 32.    RO        0x0
                                     Array index i corresponds to Message Object i+1.

                                     Value                    Description
                                     0x0     This Message Object is not waiting for
                                             transmission.
                                     0x1     The transmission of this Message Object is
                                             requested and is not yet done.

             6     TxRqst_6          Transmission request bits for Message Objects 1 to 32.    RO        0x0
                                     Array index i corresponds to Message Object i+1.

                                     Value                    Description
                                     0x0     This Message Object is not waiting for
                                             transmission.
                                     0x1     The transmission of this Message Object is
                                             requested and is not yet done.




 CAN Controller                                                                                 Altera Corporation

         Send Feedback
<!-- p.26-48 (pdf 3231) -->
                                                                                                               cv_5v4
    26-48         MOTRA                                                                                     2020.02.28

            Bit                 Name                        Description                         Access     Reset
            5        TxRqst_5          Transmission request bits for Message Objects 1 to 32.    RO         0x0
                                       Array index i corresponds to Message Object i+1.

                                       Value                    Description
                                       0x0     This Message Object is not waiting for
                                               transmission.
                                       0x1     The transmission of this Message Object is
                                               requested and is not yet done.

            4        TxRqst_4          Transmission request bits for Message Objects 1 to 32.    RO         0x0
                                       Array index i corresponds to Message Object i+1.

                                       Value                    Description
                                       0x0     This Message Object is not waiting for
                                               transmission.
                                       0x1     The transmission of this Message Object is
                                               requested and is not yet done.

            3        TxRqst_3          Transmission request bits for Message Objects 1 to 32.    RO         0x0
                                       Array index i corresponds to Message Object i+1.

                                       Value                    Description
                                       0x0     This Message Object is not waiting for
                                               transmission.
                                       0x1     The transmission of this Message Object is
                                               requested and is not yet done.

            2        TxRqst_2          Transmission request bits for Message Objects 1 to 32.    RO         0x0
                                       Array index i corresponds to Message Object i+1.

                                       Value                    Description
                                       0x0     This Message Object is not waiting for
                                               transmission.
                                       0x1     The transmission of this Message Object is
                                               requested and is not yet done.




Altera Corporation                                                                                    CAN Controller

                                                                                                   Send Feedback
<!-- p.26-49 (pdf 3232) -->
cv_5v4
2020.02.28                                                                                                MOTRB       26-49

             Bit                  Name                              Description                           Access     Reset
             1       TxRqst_1                 Transmission request bits for Message Objects 1 to 32.        RO        0x0
                                              Array index i corresponds to Message Object i+1.

                                               Value                    Description
                                               0x0     This Message Object is not waiting for
                                                       transmission.
                                               0x1     The transmission of this Message Object is
                                                       requested and is not yet done.

             0       TxRqst_0                 Transmission request bits for Message Objects 1 to 32.        RO        0x0
                                              Array index i corresponds to Message Object i+1.

                                               Value                    Description
                                               0x0     This Message Object is not waiting for
                                                       transmission.
                                               0x1     The transmission of this Message Object is
                                                       requested and is not yet done.



             MOTRB
               Transmission request bits for Message Objects 33 to 64. By reading the TxRqst bits, the CPU can check for
               which Message Object a Transmission Request is pending. The TxRqst bit of a specific Message Object can
               be set/reset by the CPU via the IFx Message Interface Registers or set by the Message Handler after
               reception of a Remote Frame or reset by the Message Handler after a successful transmission.


                        Module Instance                    Base Address                         Register Address
             can0                                    0xFFC00000                   0xFFC0008C

             can1                                    0xFFC01000                   0xFFC0108C


                   Offset: 0x8C
                   Access: RO




 CAN Controller                                                                                              Altera Corporation

         Send Feedback
<!-- p.26-50 (pdf 3233) -->
                                                                                                                            cv_5v4
    26-50         MOTRB                                                                                                  2020.02.28

                                                              Bit Fields

            31        30    29      28   27    26      25    24       23     22      21    20    19    18         17       16

       TxRqst_       TxRqs TxRqs TxRqs TxRqs TxRqs TxRqs TxRqs TxRqs TxRqs TxRqs TxRqs TxRqs TxRqs TxRqs                TxRqst_
          31          t_30 t_29 t_28 t_27 t_26 t_25 t_24 t_23 t_22 t_21 t_20 t_19 t_18 t_17                                16
        RO 0x0        RO    RO      RO    RO    RO      RO    RO      RO      RO      RO    RO    RO    RO      RO      RO 0x0
                     0x0   0x0     0x0   0x0   0x0     0x0   0x0     0x0     0x0     0x0   0x0   0x0   0x0     0x0

            15        14    13      12   11    10       9     8        7      6       5     4     3     2         1        0

       TxRqst_       TxRqs TxRqs TxRqs TxRqs TxRqs TxRqs TxRqs TxRqs TxRqs TxRqs TxRqs TxRqs TxRqs TxRqs               TxRqst_0
          15          t_14 t_13 t_12 t_11 t_10      t_9   t_8   t_7   t_6   t_5   t_4   t_3   t_2   t_1
                                                                                                                        RO 0x0
        RO 0x0        RO    RO      RO    RO    RO      RO    RO      RO      RO      RO    RO    RO    RO      RO
                     0x0   0x0     0x0   0x0   0x0     0x0   0x0     0x0     0x0     0x0   0x0   0x0   0x0     0x0



            MOTRB Fields

            Bit                  Name                                  Description                          Access      Reset
            31       TxRqst_31                 Transmission request bits for Message Objects 33 to           RO          0x0
                                               64. Array index i corresponds to Message Object i+33.

                                               Value                       Description
                                               0x0     This Message Object is not waiting for
                                                       transmission.
                                               0x1     The transmission of this Message Object is
                                                       requested and is not yet done.

            30       TxRqst_30                 Transmission request bits for Message Objects 33 to           RO          0x0
                                               64. Array index i corresponds to Message Object i+33.

                                               Value                       Description
                                               0x0     This Message Object is not waiting for
                                                       transmission.
                                               0x1     The transmission of this Message Object is
                                                       requested and is not yet done.

            29       TxRqst_29                 Transmission request bits for Message Objects 33 to           RO          0x0
                                               64. Array index i corresponds to Message Object i+33.

                                               Value                       Description
                                               0x0     This Message Object is not waiting for
                                                       transmission.
                                               0x1     The transmission of this Message Object is
                                                       requested and is not yet done.




Altera Corporation                                                                                                 CAN Controller

                                                                                                               Send Feedback
<!-- p.26-51 (pdf 3234) -->
cv_5v4
2020.02.28                                                                                MOTRB      26-51

             Bit           Name                        Description                        Access    Reset
             28    TxRqst_28      Transmission request bits for Message Objects 33 to      RO        0x0
                                  64. Array index i corresponds to Message Object i+33.

                                  Value                    Description
                                  0x0     This Message Object is not waiting for
                                          transmission.
                                  0x1     The transmission of this Message Object is
                                          requested and is not yet done.

             27    TxRqst_27      Transmission request bits for Message Objects 33 to      RO        0x0
                                  64. Array index i corresponds to Message Object i+33.

                                  Value                    Description
                                  0x0     This Message Object is not waiting for
                                          transmission.
                                  0x1     The transmission of this Message Object is
                                          requested and is not yet done.

             26    TxRqst_26      Transmission request bits for Message Objects 33 to      RO        0x0
                                  64. Array index i corresponds to Message Object i+33.

                                  Value                    Description
                                  0x0     This Message Object is not waiting for
                                          transmission.
                                  0x1     The transmission of this Message Object is
                                          requested and is not yet done.

             25    TxRqst_25      Transmission request bits for Message Objects 33 to      RO        0x0
                                  64. Array index i corresponds to Message Object i+33.

                                  Value                    Description
                                  0x0     This Message Object is not waiting for
                                          transmission.
                                  0x1     The transmission of this Message Object is
                                          requested and is not yet done.




 CAN Controller                                                                             Altera Corporation

         Send Feedback
<!-- p.26-52 (pdf 3235) -->
                                                                                                           cv_5v4
    26-52         MOTRB                                                                                 2020.02.28

            Bit              Name                        Description                        Access     Reset
            24       TxRqst_24      Transmission request bits for Message Objects 33 to      RO         0x0
                                    64. Array index i corresponds to Message Object i+33.

                                    Value                    Description
                                    0x0     This Message Object is not waiting for
                                            transmission.
                                    0x1     The transmission of this Message Object is
                                            requested and is not yet done.

            23       TxRqst_23      Transmission request bits for Message Objects 33 to      RO         0x0
                                    64. Array index i corresponds to Message Object i+33.

                                    Value                    Description
                                    0x0     This Message Object is not waiting for
                                            transmission.
                                    0x1     The transmission of this Message Object is
                                            requested and is not yet done.

            22       TxRqst_22      Transmission request bits for Message Objects 33 to      RO         0x0
                                    64. Array index i corresponds to Message Object i+33.

                                    Value                    Description
                                    0x0     This Message Object is not waiting for
                                            transmission.
                                    0x1     The transmission of this Message Object is
                                            requested and is not yet done.

            21       TxRqst_21      Transmission request bits for Message Objects 33 to      RO         0x0
                                    64. Array index i corresponds to Message Object i+33.

                                    Value                    Description
                                    0x0     This Message Object is not waiting for
                                            transmission.
                                    0x1     The transmission of this Message Object is
                                            requested and is not yet done.




Altera Corporation                                                                                CAN Controller

                                                                                               Send Feedback
<!-- p.26-53 (pdf 3236) -->
cv_5v4
2020.02.28                                                                                MOTRB      26-53

             Bit           Name                        Description                        Access    Reset
             20    TxRqst_20      Transmission request bits for Message Objects 33 to      RO        0x0
                                  64. Array index i corresponds to Message Object i+33.

                                  Value                    Description
                                  0x0     This Message Object is not waiting for
                                          transmission.
                                  0x1     The transmission of this Message Object is
                                          requested and is not yet done.

             19    TxRqst_19      Transmission request bits for Message Objects 33 to      RO        0x0
                                  64. Array index i corresponds to Message Object i+33.

                                  Value                    Description
                                  0x0     This Message Object is not waiting for
                                          transmission.
                                  0x1     The transmission of this Message Object is
                                          requested and is not yet done.

             18    TxRqst_18      Transmission request bits for Message Objects 33 to      RO        0x0
                                  64. Array index i corresponds to Message Object i+33.

                                  Value                    Description
                                  0x0     This Message Object is not waiting for
                                          transmission.
                                  0x1     The transmission of this Message Object is
                                          requested and is not yet done.

             17    TxRqst_17      Transmission request bits for Message Objects 33 to      RO        0x0
                                  64. Array index i corresponds to Message Object i+33.

                                  Value                    Description
                                  0x0     This Message Object is not waiting for
                                          transmission.
                                  0x1     The transmission of this Message Object is
                                          requested and is not yet done.




 CAN Controller                                                                             Altera Corporation

         Send Feedback
<!-- p.26-54 (pdf 3237) -->
                                                                                                           cv_5v4
    26-54         MOTRB                                                                                 2020.02.28

            Bit              Name                        Description                        Access     Reset
            16       TxRqst_16      Transmission request bits for Message Objects 33 to      RO         0x0
                                    64. Array index i corresponds to Message Object i+33.

                                    Value                    Description
                                    0x0     This Message Object is not waiting for
                                            transmission.
                                    0x1     The transmission of this Message Object is
                                            requested and is not yet done.

            15       TxRqst_15      Transmission request bits for Message Objects 33 to      RO         0x0
                                    64. Array index i corresponds to Message Object i+33.

                                    Value                    Description
                                    0x0     This Message Object is not waiting for
                                            transmission.
                                    0x1     The transmission of this Message Object is
                                            requested and is not yet done.

            14       TxRqst_14      Transmission request bits for Message Objects 33 to      RO         0x0
                                    64. Array index i corresponds to Message Object i+33.

                                    Value                    Description
                                    0x0     This Message Object is not waiting for
                                            transmission.
                                    0x1     The transmission of this Message Object is
                                            requested and is not yet done.

            13       TxRqst_13      Transmission request bits for Message Objects 33 to      RO         0x0
                                    64. Array index i corresponds to Message Object i+33.

                                    Value                    Description
                                    0x0     This Message Object is not waiting for
                                            transmission.
                                    0x1     The transmission of this Message Object is
                                            requested and is not yet done.




Altera Corporation                                                                                CAN Controller

                                                                                               Send Feedback
<!-- p.26-55 (pdf 3238) -->
cv_5v4
2020.02.28                                                                                   MOTRB      26-55

             Bit              Name                        Description                        Access    Reset
             12    TxRqst_12         Transmission request bits for Message Objects 33 to      RO        0x0
                                     64. Array index i corresponds to Message Object i+33.

                                     Value                    Description
                                     0x0     This Message Object is not waiting for
                                             transmission.
                                     0x1     The transmission of this Message Object is
                                             requested and is not yet done.

             11    TxRqst_11         Transmission request bits for Message Objects 33 to      RO        0x0
                                     64. Array index i corresponds to Message Object i+33.

                                     Value                    Description
                                     0x0     This Message Object is not waiting for
                                             transmission.
                                     0x1     The transmission of this Message Object is
                                             requested and is not yet done.

             10    TxRqst_10         Transmission request bits for Message Objects 33 to      RO        0x0
                                     64. Array index i corresponds to Message Object i+33.

                                     Value                    Description
                                     0x0     This Message Object is not waiting for
                                             transmission.
                                     0x1     The transmission of this Message Object is
                                             requested and is not yet done.

             9     TxRqst_9          Transmission request bits for Message Objects 33 to      RO        0x0
                                     64. Array index i corresponds to Message Object i+33.

                                     Value                    Description
                                     0x0     This Message Object is not waiting for
                                             transmission.
                                     0x1     The transmission of this Message Object is
                                             requested and is not yet done.




 CAN Controller                                                                                Altera Corporation

         Send Feedback
<!-- p.26-56 (pdf 3239) -->
                                                                                                              cv_5v4
    26-56         MOTRB                                                                                    2020.02.28

            Bit                 Name                        Description                        Access     Reset
            8        TxRqst_8          Transmission request bits for Message Objects 33 to      RO         0x0
                                       64. Array index i corresponds to Message Object i+33.

                                       Value                    Description
                                       0x0     This Message Object is not waiting for
                                               transmission.
                                       0x1     The transmission of this Message Object is
                                               requested and is not yet done.

            7        TxRqst_7          Transmission request bits for Message Objects 33 to      RO         0x0
                                       64. Array index i corresponds to Message Object i+33.

                                       Value                    Description
                                       0x0     This Message Object is not waiting for
                                               transmission.
                                       0x1     The transmission of this Message Object is
                                               requested and is not yet done.

            6        TxRqst_6          Transmission request bits for Message Objects 33 to      RO         0x0
                                       64. Array index i corresponds to Message Object i+33.

                                       Value                    Description
                                       0x0     This Message Object is not waiting for
                                               transmission.
                                       0x1     The transmission of this Message Object is
                                               requested and is not yet done.

            5        TxRqst_5          Transmission request bits for Message Objects 33 to      RO         0x0
                                       64. Array index i corresponds to Message Object i+33.

                                       Value                    Description
                                       0x0     This Message Object is not waiting for
                                               transmission.
                                       0x1     The transmission of this Message Object is
                                               requested and is not yet done.




Altera Corporation                                                                                   CAN Controller

                                                                                                  Send Feedback
<!-- p.26-57 (pdf 3240) -->
cv_5v4
2020.02.28                                                                                   MOTRB      26-57

             Bit              Name                        Description                        Access    Reset
             4     TxRqst_4          Transmission request bits for Message Objects 33 to      RO        0x0
                                     64. Array index i corresponds to Message Object i+33.

                                     Value                    Description
                                     0x0     This Message Object is not waiting for
                                             transmission.
                                     0x1     The transmission of this Message Object is
                                             requested and is not yet done.

             3     TxRqst_3          Transmission request bits for Message Objects 33 to      RO        0x0
                                     64. Array index i corresponds to Message Object i+33.

                                     Value                    Description
                                     0x0     This Message Object is not waiting for
                                             transmission.
                                     0x1     The transmission of this Message Object is
                                             requested and is not yet done.

             2     TxRqst_2          Transmission request bits for Message Objects 33 to      RO        0x0
                                     64. Array index i corresponds to Message Object i+33.

                                     Value                    Description
                                     0x0     This Message Object is not waiting for
                                             transmission.
                                     0x1     The transmission of this Message Object is
                                             requested and is not yet done.

             1     TxRqst_1          Transmission request bits for Message Objects 33 to      RO        0x0
                                     64. Array index i corresponds to Message Object i+33.

                                     Value                    Description
                                     0x0     This Message Object is not waiting for
                                             transmission.
                                     0x1     The transmission of this Message Object is
                                             requested and is not yet done.




 CAN Controller                                                                                Altera Corporation

         Send Feedback
<!-- p.26-58 (pdf 3241) -->
                                                                                                                                   cv_5v4
    26-58         MOTRC                                                                                                         2020.02.28

            Bit                     Name                                   Description                             Access      Reset
            0        TxRqst_0                     Transmission request bits for Message Objects 33 to               RO          0x0
                                                  64. Array index i corresponds to Message Object i+33.

                                                  Value                        Description
                                                  0x0     This Message Object is not waiting for
                                                          transmission.
                                                  0x1     The transmission of this Message Object is
                                                          requested and is not yet done.



            MOTRC
              Transmission request bits for Message Objects 65 to 96. By reading the TxRqst bits, the CPU can check for
              which Message Object a Transmission Request is pending. The TxRqst bit of a specific Message Object can
              be set/reset by the CPU via the IFx Message Interface Registers or set by the Message Handler after
              reception of a Remote Frame or reset by the Message Handler after a successful transmission.


                       Module Instance                          Base Address                          Register Address
            can0                                        0xFFC00000                       0xFFC00090

            can1                                        0xFFC01000                       0xFFC01090


                  Offset: 0x90
                  Access: RO

                                                                  Bit Fields

            31        30       29      28   27    26      25      24      23     22      21    20      19     18         17       16

       TxRqst_       TxRqs TxRqs TxRqs TxRqs TxRqs TxRqs TxRqs TxRqs TxRqs TxRqs TxRqs TxRqs TxRqs TxRqs                       TxRqst_
          31          t_30 t_29 t_28 t_27 t_26 t_25 t_24 t_23 t_22 t_21 t_20 t_19 t_18 t_17                                       16
        RO 0x0        RO        RO     RO    RO    RO      RO     RO      RO      RO      RO    RO      RO    RO       RO      RO 0x0
                     0x0       0x0    0x0   0x0   0x0     0x0    0x0     0x0     0x0     0x0   0x0     0x0   0x0      0x0

            15        14       13      12   11    10       9      8        7      6       5     4       3     2          1        0

       TxRqst_       TxRqs TxRqs TxRqs TxRqs TxRqs TxRqs TxRqs TxRqs TxRqs TxRqs TxRqs TxRqs TxRqs TxRqs                      TxRqst_0
          15          t_14 t_13 t_12 t_11 t_10      t_9   t_8   t_7   t_6   t_5   t_4   t_3   t_2   t_1
                                                                                                                               RO 0x0
        RO 0x0        RO        RO     RO    RO    RO      RO     RO      RO      RO      RO    RO      RO    RO       RO
                     0x0       0x0    0x0   0x0   0x0     0x0    0x0     0x0     0x0     0x0   0x0     0x0   0x0      0x0




Altera Corporation                                                                                                        CAN Controller

                                                                                                                      Send Feedback
<!-- p.26-59 (pdf 3242) -->
cv_5v4
2020.02.28                                                                                 MOTRC      26-59

             MOTRC Fields

             Bit            Name                        Description                        Access    Reset
             31    TxRqst_31       Transmission request bits for Message Objects 65 to      RO        0x0
                                   96. Array index i corresponds to Message Object i+65.

                                   Value                    Description
                                   0x0     This Message Object is not waiting for
                                           transmission.
                                   0x1     The transmission of this Message Object is
                                           requested and is not yet done.

             30    TxRqst_30       Transmission request bits for Message Objects 65 to      RO        0x0
                                   96. Array index i corresponds to Message Object i+65.

                                   Value                    Description
                                   0x0     This Message Object is not waiting for
                                           transmission.
                                   0x1     The transmission of this Message Object is
                                           requested and is not yet done.

             29    TxRqst_29       Transmission request bits for Message Objects 65 to      RO        0x0
                                   96. Array index i corresponds to Message Object i+65.

                                   Value                    Description
                                   0x0     This Message Object is not waiting for
                                           transmission.
                                   0x1     The transmission of this Message Object is
                                           requested and is not yet done.

             28    TxRqst_28       Transmission request bits for Message Objects 65 to      RO        0x0
                                   96. Array index i corresponds to Message Object i+65.

                                   Value                    Description
                                   0x0     This Message Object is not waiting for
                                           transmission.
                                   0x1     The transmission of this Message Object is
                                           requested and is not yet done.




 CAN Controller                                                                              Altera Corporation

         Send Feedback
<!-- p.26-60 (pdf 3243) -->
                                                                                                           cv_5v4
    26-60         MOTRC                                                                                 2020.02.28

            Bit              Name                        Description                        Access     Reset
            27       TxRqst_27      Transmission request bits for Message Objects 65 to      RO         0x0
                                    96. Array index i corresponds to Message Object i+65.

                                    Value                    Description
                                    0x0     This Message Object is not waiting for
                                            transmission.
                                    0x1     The transmission of this Message Object is
                                            requested and is not yet done.

            26       TxRqst_26      Transmission request bits for Message Objects 65 to      RO         0x0
                                    96. Array index i corresponds to Message Object i+65.

                                    Value                    Description
                                    0x0     This Message Object is not waiting for
                                            transmission.
                                    0x1     The transmission of this Message Object is
                                            requested and is not yet done.

            25       TxRqst_25      Transmission request bits for Message Objects 65 to      RO         0x0
                                    96. Array index i corresponds to Message Object i+65.

                                    Value                    Description
                                    0x0     This Message Object is not waiting for
                                            transmission.
                                    0x1     The transmission of this Message Object is
                                            requested and is not yet done.

            24       TxRqst_24      Transmission request bits for Message Objects 65 to      RO         0x0
                                    96. Array index i corresponds to Message Object i+65.

                                    Value                    Description
                                    0x0     This Message Object is not waiting for
                                            transmission.
                                    0x1     The transmission of this Message Object is
                                            requested and is not yet done.




Altera Corporation                                                                                CAN Controller

                                                                                               Send Feedback
<!-- p.26-61 (pdf 3244) -->
cv_5v4
2020.02.28                                                                                MOTRC      26-61

             Bit           Name                        Description                        Access    Reset
             23    TxRqst_23      Transmission request bits for Message Objects 65 to      RO        0x0
                                  96. Array index i corresponds to Message Object i+65.

                                  Value                    Description
                                  0x0     This Message Object is not waiting for
                                          transmission.
                                  0x1     The transmission of this Message Object is
                                          requested and is not yet done.

             22    TxRqst_22      Transmission request bits for Message Objects 65 to      RO        0x0
                                  96. Array index i corresponds to Message Object i+65.

                                  Value                    Description
                                  0x0     This Message Object is not waiting for
                                          transmission.
                                  0x1     The transmission of this Message Object is
                                          requested and is not yet done.

             21    TxRqst_21      Transmission request bits for Message Objects 65 to      RO        0x0
                                  96. Array index i corresponds to Message Object i+65.

                                  Value                    Description
                                  0x0     This Message Object is not waiting for
                                          transmission.
                                  0x1     The transmission of this Message Object is
                                          requested and is not yet done.

             20    TxRqst_20      Transmission request bits for Message Objects 65 to      RO        0x0
                                  96. Array index i corresponds to Message Object i+65.

                                  Value                    Description
                                  0x0     This Message Object is not waiting for
                                          transmission.
                                  0x1     The transmission of this Message Object is
                                          requested and is not yet done.




 CAN Controller                                                                             Altera Corporation

         Send Feedback
<!-- p.26-62 (pdf 3245) -->
                                                                                                           cv_5v4
    26-62         MOTRC                                                                                 2020.02.28

            Bit              Name                        Description                        Access     Reset
            19       TxRqst_19      Transmission request bits for Message Objects 65 to      RO         0x0
                                    96. Array index i corresponds to Message Object i+65.

                                    Value                    Description
                                    0x0     This Message Object is not waiting for
                                            transmission.
                                    0x1     The transmission of this Message Object is
                                            requested and is not yet done.

            18       TxRqst_18      Transmission request bits for Message Objects 65 to      RO         0x0
                                    96. Array index i corresponds to Message Object i+65.

                                    Value                    Description
                                    0x0     This Message Object is not waiting for
                                            transmission.
                                    0x1     The transmission of this Message Object is
                                            requested and is not yet done.

            17       TxRqst_17      Transmission request bits for Message Objects 65 to      RO         0x0
                                    96. Array index i corresponds to Message Object i+65.

                                    Value                    Description
                                    0x0     This Message Object is not waiting for
                                            transmission.
                                    0x1     The transmission of this Message Object is
                                            requested and is not yet done.

            16       TxRqst_16      Transmission request bits for Message Objects 65 to      RO         0x0
                                    96. Array index i corresponds to Message Object i+65.

                                    Value                    Description
                                    0x0     This Message Object is not waiting for
                                            transmission.
                                    0x1     The transmission of this Message Object is
                                            requested and is not yet done.




Altera Corporation                                                                                CAN Controller

                                                                                               Send Feedback
<!-- p.26-63 (pdf 3246) -->
cv_5v4
2020.02.28                                                                                MOTRC      26-63

             Bit           Name                        Description                        Access    Reset
             15    TxRqst_15      Transmission request bits for Message Objects 65 to      RO        0x0
                                  96. Array index i corresponds to Message Object i+65.

                                  Value                    Description
                                  0x0     This Message Object is not waiting for
                                          transmission.
                                  0x1     The transmission of this Message Object is
                                          requested and is not yet done.

             14    TxRqst_14      Transmission request bits for Message Objects 65 to      RO        0x0
                                  96. Array index i corresponds to Message Object i+65.

                                  Value                    Description
                                  0x0     This Message Object is not waiting for
                                          transmission.
                                  0x1     The transmission of this Message Object is
                                          requested and is not yet done.

             13    TxRqst_13      Transmission request bits for Message Objects 65 to      RO        0x0
                                  96. Array index i corresponds to Message Object i+65.

                                  Value                    Description
                                  0x0     This Message Object is not waiting for
                                          transmission.
                                  0x1     The transmission of this Message Object is
                                          requested and is not yet done.

             12    TxRqst_12      Transmission request bits for Message Objects 65 to      RO        0x0
                                  96. Array index i corresponds to Message Object i+65.

                                  Value                    Description
                                  0x0     This Message Object is not waiting for
                                          transmission.
                                  0x1     The transmission of this Message Object is
                                          requested and is not yet done.




 CAN Controller                                                                             Altera Corporation

         Send Feedback
<!-- p.26-64 (pdf 3247) -->
                                                                                                              cv_5v4
    26-64         MOTRC                                                                                    2020.02.28

            Bit                 Name                        Description                        Access     Reset
            11       TxRqst_11         Transmission request bits for Message Objects 65 to      RO         0x0
                                       96. Array index i corresponds to Message Object i+65.

                                       Value                    Description
                                       0x0     This Message Object is not waiting for
                                               transmission.
                                       0x1     The transmission of this Message Object is
                                               requested and is not yet done.

            10       TxRqst_10         Transmission request bits for Message Objects 65 to      RO         0x0
                                       96. Array index i corresponds to Message Object i+65.

                                       Value                    Description
                                       0x0     This Message Object is not waiting for
                                               transmission.
                                       0x1     The transmission of this Message Object is
                                               requested and is not yet done.

            9        TxRqst_9          Transmission request bits for Message Objects 65 to      RO         0x0
                                       96. Array index i corresponds to Message Object i+65.

                                       Value                    Description
                                       0x0     This Message Object is not waiting for
                                               transmission.
                                       0x1     The transmission of this Message Object is
                                               requested and is not yet done.

            8        TxRqst_8          Transmission request bits for Message Objects 65 to      RO         0x0
                                       96. Array index i corresponds to Message Object i+65.

                                       Value                    Description
                                       0x0     This Message Object is not waiting for
                                               transmission.
                                       0x1     The transmission of this Message Object is
                                               requested and is not yet done.




Altera Corporation                                                                                   CAN Controller

                                                                                                  Send Feedback
<!-- p.26-65 (pdf 3248) -->
cv_5v4
2020.02.28                                                                                   MOTRC      26-65

             Bit              Name                        Description                        Access    Reset
             7     TxRqst_7          Transmission request bits for Message Objects 65 to      RO        0x0
                                     96. Array index i corresponds to Message Object i+65.

                                     Value                    Description
                                     0x0     This Message Object is not waiting for
                                             transmission.
                                     0x1     The transmission of this Message Object is
                                             requested and is not yet done.

             6     TxRqst_6          Transmission request bits for Message Objects 65 to      RO        0x0
                                     96. Array index i corresponds to Message Object i+65.

                                     Value                    Description
                                     0x0     This Message Object is not waiting for
                                             transmission.
                                     0x1     The transmission of this Message Object is
                                             requested and is not yet done.

             5     TxRqst_5          Transmission request bits for Message Objects 65 to      RO        0x0
                                     96. Array index i corresponds to Message Object i+65.

                                     Value                    Description
                                     0x0     This Message Object is not waiting for
                                             transmission.
                                     0x1     The transmission of this Message Object is
                                             requested and is not yet done.

             4     TxRqst_4          Transmission request bits for Message Objects 65 to      RO        0x0
                                     96. Array index i corresponds to Message Object i+65.

                                     Value                    Description
                                     0x0     This Message Object is not waiting for
                                             transmission.
                                     0x1     The transmission of this Message Object is
                                             requested and is not yet done.




 CAN Controller                                                                                Altera Corporation

         Send Feedback
<!-- p.26-66 (pdf 3249) -->
                                                                                                                    cv_5v4
    26-66         MOTRD                                                                                          2020.02.28

            Bit                 Name                               Description                       Access     Reset
            3        TxRqst_3                Transmission request bits for Message Objects 65 to      RO         0x0
                                             96. Array index i corresponds to Message Object i+65.

                                              Value                    Description
                                              0x0     This Message Object is not waiting for
                                                      transmission.
                                              0x1     The transmission of this Message Object is
                                                      requested and is not yet done.

            2        TxRqst_2                Transmission request bits for Message Objects 65 to      RO         0x0
                                             96. Array index i corresponds to Message Object i+65.

                                              Value                    Description
                                              0x0     This Message Object is not waiting for
                                                      transmission.
                                              0x1     The transmission of this Message Object is
                                                      requested and is not yet done.

            1        TxRqst_1                Transmission request bits for Message Objects 65 to      RO         0x0
                                             96. Array index i corresponds to Message Object i+65.

                                              Value                    Description
                                              0x0     This Message Object is not waiting for
                                                      transmission.
                                              0x1     The transmission of this Message Object is
                                                      requested and is not yet done.

            0        TxRqst_0                Transmission request bits for Message Objects 65 to      RO         0x0
                                             96. Array index i corresponds to Message Object i+65.

                                              Value                    Description
                                              0x0     This Message Object is not waiting for
                                                      transmission.
                                              0x1     The transmission of this Message Object is
                                                      requested and is not yet done.



            MOTRD
              Transmission request bits for Message Objects 97 to 128. By reading the TxRqst bits, the CPU can check
              for which Message Object a Transmission Request is pending. The TxRqst bit of a specific Message Object
              can be set/reset by the CPU via the IFx Message Interface Registers or set by the Message Handler after
              reception of a Remote Frame or reset by the Message Handler after a successful transmission.




Altera Corporation                                                                                         CAN Controller

                                                                                                        Send Feedback
<!-- p.26-67 (pdf 3250) -->
cv_5v4
2020.02.28                                                                                                          MOTRD       26-67

                        Module Instance                          Base Address                          Register Address
             can0                                        0xFFC00000                       0xFFC00094

             can1                                        0xFFC01000                       0xFFC01094


                   Offset: 0x94
                   Access: RO

                                                                   Bit Fields

             31        30       29      28   27    26      25      24      23     22      21    20      19     18         17      16

       TxRqst_       TxRqs TxRqs TxRqs TxRqs TxRqs TxRqs TxRqs TxRqs TxRqs TxRqs TxRqs TxRqs TxRqs TxRqs                       TxRqst_
          31          t_30 t_29 t_28 t_27 t_26 t_25 t_24 t_23 t_22 t_21 t_20 t_19 t_18 t_17                                       16
        RO 0x0         RO        RO     RO    RO    RO      RO     RO      RO      RO      RO    RO      RO    RO       RO     RO 0x0
                      0x0       0x0    0x0   0x0   0x0     0x0    0x0     0x0     0x0     0x0   0x0     0x0   0x0      0x0

             15        14       13      12   11    10       9      8        7      6       5     4       3     2          1       0

       TxRqst_       TxRqs TxRqs TxRqs TxRqs TxRqs TxRqs TxRqs TxRqs TxRqs TxRqs TxRqs TxRqs TxRqs TxRqs                       TxRqst_0
          15          t_14 t_13 t_12 t_11 t_10      t_9   t_8   t_7   t_6   t_5   t_4   t_3   t_2   t_1
                                                                                                                                RO 0x0
        RO 0x0         RO        RO     RO    RO    RO      RO     RO      RO      RO      RO    RO      RO    RO       RO
                      0x0       0x0    0x0   0x0   0x0     0x0    0x0     0x0     0x0     0x0   0x0     0x0   0x0      0x0



             MOTRD Fields

             Bit                     Name                                   Description                             Access     Reset
             31      TxRqst_31                     Transmission request bits for Message Objects 97 to               RO          0x0
                                                   128. Array index i corresponds to Message Object i
                                                   +97.

                                                   Value                        Description
                                                   0x0     This Message Object is not waiting for
                                                           transmission.
                                                   0x1     The transmission of this Message Object is
                                                           requested and is not yet done.

             30      TxRqst_30                     Transmission request bits for Message Objects 97 to               RO          0x0
                                                   128. Array index i corresponds to Message Object i
                                                   +97.

                                                   Value                        Description
                                                   0x0     This Message Object is not waiting for
                                                           transmission.
                                                   0x1     The transmission of this Message Object is
                                                           requested and is not yet done.




 CAN Controller                                                                                                       Altera Corporation

         Send Feedback
<!-- p.26-68 (pdf 3251) -->
                                                                                                         cv_5v4
    26-68         MOTRD                                                                               2020.02.28

            Bit              Name                        Description                      Access     Reset
            29       TxRqst_29      Transmission request bits for Message Objects 97 to    RO         0x0
                                    128. Array index i corresponds to Message Object i
                                    +97.

                                    Value                    Description
                                    0x0     This Message Object is not waiting for
                                            transmission.
                                    0x1     The transmission of this Message Object is
                                            requested and is not yet done.

            28       TxRqst_28      Transmission request bits for Message Objects 97 to    RO         0x0
                                    128. Array index i corresponds to Message Object i
                                    +97.

                                    Value                    Description
                                    0x0     This Message Object is not waiting for
                                            transmission.
                                    0x1     The transmission of this Message Object is
                                            requested and is not yet done.

            27       TxRqst_27      Transmission request bits for Message Objects 97 to    RO         0x0
                                    128. Array index i corresponds to Message Object i
                                    +97.

                                    Value                    Description
                                    0x0     This Message Object is not waiting for
                                            transmission.
                                    0x1     The transmission of this Message Object is
                                            requested and is not yet done.

            26       TxRqst_26      Transmission request bits for Message Objects 97 to    RO         0x0
                                    128. Array index i corresponds to Message Object i
                                    +97.

                                    Value                    Description
                                    0x0     This Message Object is not waiting for
                                            transmission.
                                    0x1     The transmission of this Message Object is
                                            requested and is not yet done.




Altera Corporation                                                                              CAN Controller

                                                                                             Send Feedback
<!-- p.26-69 (pdf 3252) -->
cv_5v4
2020.02.28                                                                              MOTRD      26-69

             Bit           Name                        Description                      Access    Reset
             25    TxRqst_25      Transmission request bits for Message Objects 97 to    RO        0x0
                                  128. Array index i corresponds to Message Object i
                                  +97.

                                  Value                    Description
                                  0x0     This Message Object is not waiting for
                                          transmission.
                                  0x1     The transmission of this Message Object is
                                          requested and is not yet done.

             24    TxRqst_24      Transmission request bits for Message Objects 97 to    RO        0x0
                                  128. Array index i corresponds to Message Object i
                                  +97.

                                  Value                    Description
                                  0x0     This Message Object is not waiting for
                                          transmission.
                                  0x1     The transmission of this Message Object is
                                          requested and is not yet done.

             23    TxRqst_23      Transmission request bits for Message Objects 97 to    RO        0x0
                                  128. Array index i corresponds to Message Object i
                                  +97.

                                  Value                    Description
                                  0x0     This Message Object is not waiting for
                                          transmission.
                                  0x1     The transmission of this Message Object is
                                          requested and is not yet done.

             22    TxRqst_22      Transmission request bits for Message Objects 97 to    RO        0x0
                                  128. Array index i corresponds to Message Object i
                                  +97.

                                  Value                    Description
                                  0x0     This Message Object is not waiting for
                                          transmission.
                                  0x1     The transmission of this Message Object is
                                          requested and is not yet done.




 CAN Controller                                                                           Altera Corporation

         Send Feedback
<!-- p.26-70 (pdf 3253) -->
                                                                                                         cv_5v4
    26-70         MOTRD                                                                               2020.02.28

            Bit              Name                        Description                      Access     Reset
            21       TxRqst_21      Transmission request bits for Message Objects 97 to    RO         0x0
                                    128. Array index i corresponds to Message Object i
                                    +97.

                                    Value                    Description
                                    0x0     This Message Object is not waiting for
                                            transmission.
                                    0x1     The transmission of this Message Object is
                                            requested and is not yet done.

            20       TxRqst_20      Transmission request bits for Message Objects 97 to    RO         0x0
                                    128. Array index i corresponds to Message Object i
                                    +97.

                                    Value                    Description
                                    0x0     This Message Object is not waiting for
                                            transmission.
                                    0x1     The transmission of this Message Object is
                                            requested and is not yet done.

            19       TxRqst_19      Transmission request bits for Message Objects 97 to    RO         0x0
                                    128. Array index i corresponds to Message Object i
                                    +97.

                                    Value                    Description
                                    0x0     This Message Object is not waiting for
                                            transmission.
                                    0x1     The transmission of this Message Object is
                                            requested and is not yet done.

            18       TxRqst_18      Transmission request bits for Message Objects 97 to    RO         0x0
                                    128. Array index i corresponds to Message Object i
                                    +97.

                                    Value                    Description
                                    0x0     This Message Object is not waiting for
                                            transmission.
                                    0x1     The transmission of this Message Object is
                                            requested and is not yet done.




Altera Corporation                                                                              CAN Controller

                                                                                             Send Feedback
<!-- p.26-71 (pdf 3254) -->
cv_5v4
2020.02.28                                                                              MOTRD      26-71

             Bit           Name                        Description                      Access    Reset
             17    TxRqst_17      Transmission request bits for Message Objects 97 to    RO        0x0
                                  128. Array index i corresponds to Message Object i
                                  +97.

                                  Value                    Description
                                  0x0     This Message Object is not waiting for
                                          transmission.
                                  0x1     The transmission of this Message Object is
                                          requested and is not yet done.

             16    TxRqst_16      Transmission request bits for Message Objects 97 to    RO        0x0
                                  128. Array index i corresponds to Message Object i
                                  +97.

                                  Value                    Description
                                  0x0     This Message Object is not waiting for
                                          transmission.
                                  0x1     The transmission of this Message Object is
                                          requested and is not yet done.

             15    TxRqst_15      Transmission request bits for Message Objects 97 to    RO        0x0
                                  128. Array index i corresponds to Message Object i
                                  +97.

                                  Value                    Description
                                  0x0     This Message Object is not waiting for
                                          transmission.
                                  0x1     The transmission of this Message Object is
                                          requested and is not yet done.

             14    TxRqst_14      Transmission request bits for Message Objects 97 to    RO        0x0
                                  128. Array index i corresponds to Message Object i
                                  +97.

                                  Value                    Description
                                  0x0     This Message Object is not waiting for
                                          transmission.
                                  0x1     The transmission of this Message Object is
                                          requested and is not yet done.




 CAN Controller                                                                           Altera Corporation

         Send Feedback
<!-- p.26-72 (pdf 3255) -->
                                                                                                         cv_5v4
    26-72         MOTRD                                                                               2020.02.28

            Bit              Name                        Description                      Access     Reset
            13       TxRqst_13      Transmission request bits for Message Objects 97 to    RO         0x0
                                    128. Array index i corresponds to Message Object i
                                    +97.

                                    Value                    Description
                                    0x0     This Message Object is not waiting for
                                            transmission.
                                    0x1     The transmission of this Message Object is
                                            requested and is not yet done.

            12       TxRqst_12      Transmission request bits for Message Objects 97 to    RO         0x0
                                    128. Array index i corresponds to Message Object i
                                    +97.

                                    Value                    Description
                                    0x0     This Message Object is not waiting for
                                            transmission.
                                    0x1     The transmission of this Message Object is
                                            requested and is not yet done.

            11       TxRqst_11      Transmission request bits for Message Objects 97 to    RO         0x0
                                    128. Array index i corresponds to Message Object i
                                    +97.

                                    Value                    Description
                                    0x0     This Message Object is not waiting for
                                            transmission.
                                    0x1     The transmission of this Message Object is
                                            requested and is not yet done.

            10       TxRqst_10      Transmission request bits for Message Objects 97 to    RO         0x0
                                    128. Array index i corresponds to Message Object i
                                    +97.

                                    Value                    Description
                                    0x0     This Message Object is not waiting for
                                            transmission.
                                    0x1     The transmission of this Message Object is
                                            requested and is not yet done.




Altera Corporation                                                                              CAN Controller

                                                                                             Send Feedback
<!-- p.26-73 (pdf 3256) -->
cv_5v4
2020.02.28                                                                                 MOTRD      26-73

             Bit              Name                        Description                      Access    Reset
             9     TxRqst_9          Transmission request bits for Message Objects 97 to    RO        0x0
                                     128. Array index i corresponds to Message Object i
                                     +97.

                                     Value                    Description
                                     0x0     This Message Object is not waiting for
                                             transmission.
                                     0x1     The transmission of this Message Object is
                                             requested and is not yet done.

             8     TxRqst_8          Transmission request bits for Message Objects 97 to    RO        0x0
                                     128. Array index i corresponds to Message Object i
                                     +97.

                                     Value                    Description
                                     0x0     This Message Object is not waiting for
                                             transmission.
                                     0x1     The transmission of this Message Object is
                                             requested and is not yet done.

             7     TxRqst_7          Transmission request bits for Message Objects 97 to    RO        0x0
                                     128. Array index i corresponds to Message Object i
                                     +97.

                                     Value                    Description
                                     0x0     This Message Object is not waiting for
                                             transmission.
                                     0x1     The transmission of this Message Object is
                                             requested and is not yet done.

             6     TxRqst_6          Transmission request bits for Message Objects 97 to    RO        0x0
                                     128. Array index i corresponds to Message Object i
                                     +97.

                                     Value                    Description
                                     0x0     This Message Object is not waiting for
                                             transmission.
                                     0x1     The transmission of this Message Object is
                                             requested and is not yet done.




 CAN Controller                                                                              Altera Corporation

         Send Feedback
<!-- p.26-74 (pdf 3257) -->
                                                                                                            cv_5v4
    26-74         MOTRD                                                                                  2020.02.28

            Bit                 Name                        Description                      Access     Reset
            5        TxRqst_5          Transmission request bits for Message Objects 97 to    RO         0x0
                                       128. Array index i corresponds to Message Object i
                                       +97.

                                       Value                    Description
                                       0x0     This Message Object is not waiting for
                                               transmission.
                                       0x1     The transmission of this Message Object is
                                               requested and is not yet done.

            4        TxRqst_4          Transmission request bits for Message Objects 97 to    RO         0x0
                                       128. Array index i corresponds to Message Object i
                                       +97.

                                       Value                    Description
                                       0x0     This Message Object is not waiting for
                                               transmission.
                                       0x1     The transmission of this Message Object is
                                               requested and is not yet done.

            3        TxRqst_3          Transmission request bits for Message Objects 97 to    RO         0x0
                                       128. Array index i corresponds to Message Object i
                                       +97.

                                       Value                    Description
                                       0x0     This Message Object is not waiting for
                                               transmission.
                                       0x1     The transmission of this Message Object is
                                               requested and is not yet done.

            2        TxRqst_2          Transmission request bits for Message Objects 97 to    RO         0x0
                                       128. Array index i corresponds to Message Object i
                                       +97.

                                       Value                    Description
                                       0x0     This Message Object is not waiting for
                                               transmission.
                                       0x1     The transmission of this Message Object is
                                               requested and is not yet done.




Altera Corporation                                                                                 CAN Controller

                                                                                                Send Feedback
<!-- p.26-75 (pdf 3258) -->
cv_5v4
2020.02.28                                                                                                  MONDX       26-75

             Bit                  Name                                Description                           Access     Reset
             1       TxRqst_1                    Transmission request bits for Message Objects 97 to          RO        0x0
                                                 128. Array index i corresponds to Message Object i
                                                 +97.

                                                 Value                    Description
                                                 0x0     This Message Object is not waiting for
                                                         transmission.
                                                 0x1     The transmission of this Message Object is
                                                         requested and is not yet done.

             0       TxRqst_0                    Transmission request bits for Message Objects 97 to          RO        0x0
                                                 128. Array index i corresponds to Message Object i
                                                 +97.

                                                 Value                    Description
                                                 0x0     This Message Object is not waiting for
                                                         transmission.
                                                 0x1     The transmission of this Message Object is
                                                         requested and is not yet done.



             MONDX
               Reading this register allows the CPU to quickly detect if any of the new data bits in each of the MONDA,
               MONDB, MONDC, and MONDD New Data Registers are set.


                        Module Instance                      Base Address                         Register Address
             can0                                      0xFFC00000                   0xFFC00098

             can1                                      0xFFC01000                   0xFFC01098


                   Offset: 0x98
                   Access: RO
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.




 CAN Controller                                                                                                Altera Corporation

         Send Feedback
<!-- p.26-76 (pdf 3259) -->
                                                                                                                              cv_5v4
    26-76         MONDX                                                                                                    2020.02.28

                                                              Bit Fields

            31        30    29      28   27    26      25    24       23     22      21    20    19      18         17       16

                                                             Reserved

            15        14    13      12   11    10       9     8        7      6       5     4     3       2         1        0

      NewDatD_       NewDa NewDa NewDa NewDa NewDa NewDa NewDa NewDa NewDa NewDa NewDa NewDa NewDa NewDa                 NewDatA_
          3           tD_2 tD_1 tD_0 tC_3 tC_2 tC_1 tC_0 tB_3 tB_2 tB_1 tB_0 tA_3 tA_2 tA_1                                  0
        RO 0x0        RO    RO      RO    RO    RO      RO    RO      RO      RO      RO    RO    RO      RO      RO      RO 0x0
                     0x0   0x0     0x0   0x0   0x0     0x0   0x0     0x0     0x0     0x0   0x0   0x0     0x0     0x0



            MONDX Fields

            Bit                  Name                                  Description                            Access      Reset
            15       NewDatD_3                 Each bit in this field is a logical OR of a byte of the         RO          0x0
                                               MONDD register. Array index i corresponds to byte i
                                               of the MONDD register.

                                               Value                       Description
                                               0x0     The Message Objects in the corresponding
                                                       byte of MONDD don't have new data.
                                               0x1     One or more of the Message Objects in the
                                                       corresponding byte of MONDD have new
                                                       data available.

            14       NewDatD_2                 Each bit in this field is a logical OR of a byte of the         RO          0x0
                                               MONDD register. Array index i corresponds to byte i
                                               of the MONDD register.

                                               Value                       Description
                                               0x0     The Message Objects in the corresponding
                                                       byte of MONDD don't have new data.
                                               0x1     One or more of the Message Objects in the
                                                       corresponding byte of MONDD have new
                                                       data available.

            13       NewDatD_1                 Each bit in this field is a logical OR of a byte of the         RO          0x0
                                               MONDD register. Array index i corresponds to byte i
                                               of the MONDD register.

                                               Value                       Description
                                               0x0     The Message Objects in the corresponding
                                                       byte of MONDD don't have new data.
                                               0x1     One or more of the Message Objects in the
                                                       corresponding byte of MONDD have new
                                                       data available.




Altera Corporation                                                                                                   CAN Controller

                                                                                                                 Send Feedback
<!-- p.26-77 (pdf 3260) -->
cv_5v4
2020.02.28                                                                                  MONDX      26-77

             Bit           Name                         Description                         Access    Reset
             12    NewDatD_0      Each bit in this field is a logical OR of a byte of the    RO        0x0
                                  MONDD register. Array index i corresponds to byte i
                                  of the MONDD register.

                                  Value                    Description
                                  0x0     The Message Objects in the corresponding
                                          byte of MONDD don't have new data.
                                  0x1     One or more of the Message Objects in the
                                          corresponding byte of MONDD have new
                                          data available.

             11    NewDatC_3      Each bit in this field is a logical OR of a byte of the    RO        0x0
                                  MONDC register. Array index i corresponds to byte i
                                  of the MONDC register.

                                  Value                    Description
                                  0x0     The Message Objects in the corresponding
                                          byte of MONDC don't have new data.
                                  0x1     One or more of the Message Objects in the
                                          corresponding byte of MONDC have new
                                          data available.

             10    NewDatC_2      Each bit in this field is a logical OR of a byte of the    RO        0x0
                                  MONDC register. Array index i corresponds to byte i
                                  of the MONDC register.

                                  Value                    Description
                                  0x0     The Message Objects in the corresponding
                                          byte of MONDC don't have new data.
                                  0x1     One or more of the Message Objects in the
                                          corresponding byte of MONDC have new
                                          data available.

             9     NewDatC_1      Each bit in this field is a logical OR of a byte of the    RO        0x0
                                  MONDC register. Array index i corresponds to byte i
                                  of the MONDC register.

                                  Value                    Description
                                  0x0     The Message Objects in the corresponding
                                          byte of MONDC don't have new data.
                                  0x1     One or more of the Message Objects in the
                                          corresponding byte of MONDC have new
                                          data available.




 CAN Controller                                                                               Altera Corporation

         Send Feedback
<!-- p.26-78 (pdf 3261) -->
                                                                                                             cv_5v4
    26-78         MONDX                                                                                   2020.02.28

            Bit              Name                         Description                         Access     Reset
            8        NewDatC_0      Each bit in this field is a logical OR of a byte of the    RO         0x0
                                    MONDC register. Array index i corresponds to byte i
                                    of the MONDC register.

                                    Value                    Description
                                    0x0     The Message Objects in the corresponding
                                            byte of MONDC don't have new data.
                                    0x1     One or more of the Message Objects in the
                                            corresponding byte of MONDC have new
                                            data available.

            7        NewDatB_3      Each bit in this field is a logical OR of a byte of the    RO         0x0
                                    MONDB register. Array index i corresponds to byte i
                                    of the MONDB register.

                                    Value                    Description
                                    0x0     The Message Objects in the corresponding
                                            byte of MONDB don't have new data.
                                    0x1     One or more of the Message Objects in the
                                            corresponding byte of MONDB have new
                                            data available.

            6        NewDatB_2      Each bit in this field is a logical OR of a byte of the    RO         0x0
                                    MONDB register. Array index i corresponds to byte i
                                    of the MONDB register.

                                    Value                    Description
                                    0x0     The Message Objects in the corresponding
                                            byte of MONDB don't have new data.
                                    0x1     One or more of the Message Objects in the
                                            corresponding byte of MONDB have new
                                            data available.

            5        NewDatB_1      Each bit in this field is a logical OR of a byte of the    RO         0x0
                                    MONDB register. Array index i corresponds to byte i
                                    of the MONDB register.

                                    Value                    Description
                                    0x0     The Message Objects in the corresponding
                                            byte of MONDB don't have new data.
                                    0x1     One or more of the Message Objects in the
                                            corresponding byte of MONDB have new
                                            data available.




Altera Corporation                                                                                  CAN Controller

                                                                                                 Send Feedback
<!-- p.26-79 (pdf 3262) -->
cv_5v4
2020.02.28                                                                                  MONDX      26-79

             Bit           Name                         Description                         Access    Reset
             4     NewDatB_0      Each bit in this field is a logical OR of a byte of the    RO        0x0
                                  MONDB register. Array index i corresponds to byte i
                                  of the MONDB register.

                                  Value                    Description
                                  0x0     The Message Objects in the corresponding
                                          byte of MONDB don't have new data.
                                  0x1     One or more of the Message Objects in the
                                          corresponding byte of MONDB have new
                                          data available.

             3     NewDatA_3      Each bit in this field is a logical OR of a byte of the    RO        0x0
                                  MONDA register. Array index i corresponds to byte i
                                  of the MONDA register.

                                  Value                    Description
                                  0x0     The Message Objects in the corresponding
                                          byte of MONDA don't have new data.
                                  0x1     One or more of the Message Objects in the
                                          corresponding byte of MONDA have new
                                          data available.

             2     NewDatA_2      Each bit in this field is a logical OR of a byte of the    RO        0x0
                                  MONDA register. Array index i corresponds to byte i
                                  of the MONDA register.

                                  Value                    Description
                                  0x0     The Message Objects in the corresponding
                                          byte of MONDA don't have new data.
                                  0x1     One or more of the Message Objects in the
                                          corresponding byte of MONDA have new
                                          data available.

             1     NewDatA_1      Each bit in this field is a logical OR of a byte of the    RO        0x0
                                  MONDA register. Array index i corresponds to byte i
                                  of the MONDA register.

                                  Value                    Description
                                  0x0     The Message Objects in the corresponding
                                          byte of MONDA don't have new data.
                                  0x1     One or more of the Message Objects in the
                                          corresponding byte of MONDA have new
                                          data available.




 CAN Controller                                                                               Altera Corporation

         Send Feedback
<!-- p.26-80 (pdf 3263) -->
                                                                                                                                   cv_5v4
    26-80         MONDA                                                                                                         2020.02.28

            Bit                     Name                                   Description                             Access      Reset
            0        NewDatA_0                    Each bit in this field is a logical OR of a byte of the           RO          0x0
                                                  MONDA register. Array index i corresponds to byte i
                                                  of the MONDA register.

                                                  Value                        Description
                                                  0x0     The Message Objects in the corresponding
                                                          byte of MONDA don't have new data.
                                                  0x1     One or more of the Message Objects in the
                                                          corresponding byte of MONDA have new
                                                          data available.



            MONDA
              New data bits for Message Objects 1 to 32. By reading the NewDat bits, the CPU can check for which
              Message Object the data portion was updated. The NewDat bit of a specific Message Object can be set/
              reset by the CPU via the IFx Message Interface Registers or set by the Message Handler after reception of a
              Data Frame or reset by the Message Handler at start of a transmission.


                       Module Instance                          Base Address                          Register Address
            can0                                        0xFFC00000                       0xFFC0009C

            can1                                        0xFFC01000                       0xFFC0109C


                  Offset: 0x9C
                  Access: RO

                                                                  Bit Fields

            31        30       29      28   27    26      25      24      23     22      21    20      19     18         17       16

       NewDat_       NewDa NewDa NewDa NewDa NewDa NewDa NewDa NewDa NewDa NewDa NewDa NewDa NewDa NewDa                       NewDat_
          31          t_30 t_29 t_28 t_27 t_26 t_25 t_24 t_23 t_22 t_21 t_20 t_19 t_18 t_17                                       16
        RO 0x0        RO        RO     RO    RO    RO      RO     RO      RO      RO      RO    RO      RO    RO       RO      RO 0x0
                     0x0       0x0    0x0   0x0   0x0     0x0    0x0     0x0     0x0     0x0   0x0     0x0   0x0      0x0

            15        14       13      12   11    10       9      8        7      6       5     4       3     2          1        0

       NewDat_       NewDa NewDa NewDa NewDa NewDa NewDa NewDa NewDa NewDa NewDa NewDa NewDa NewDa NewDa                      NewDat_0
          15          t_14 t_13 t_12 t_11 t_10      t_9   t_8   t_7   t_6   t_5   t_4   t_3   t_2   t_1
                                                                                                                               RO 0x0
        RO 0x0        RO        RO     RO    RO    RO      RO     RO      RO      RO      RO    RO      RO    RO       RO
                     0x0       0x0    0x0   0x0   0x0     0x0    0x0     0x0     0x0     0x0   0x0     0x0   0x0      0x0




Altera Corporation                                                                                                        CAN Controller

                                                                                                                      Send Feedback
<!-- p.26-81 (pdf 3264) -->
cv_5v4
2020.02.28                                                                                 MONDA      26-81

             MONDA Fields

             Bit            Name                        Description                        Access    Reset
             31    NewDat_31       New data bits for Message Objects 1 to 32. Array         RO        0x0
                                   index i corresponds to Message Object i+1.

                                   Value                    Description
                                   0x0     No new data has been written into the data
                                           portion of this Message Object by the
                                           Message Handler since last time this flag was
                                           cleared by the CPU.
                                   0x1     The Message Handler or the CPU has written
                                           new data into the data portion of this
                                           Message Object.

             30    NewDat_30       New data bits for Message Objects 1 to 32. Array         RO        0x0
                                   index i corresponds to Message Object i+1.

                                   Value                    Description
                                   0x0     No new data has been written into the data
                                           portion of this Message Object by the
                                           Message Handler since last time this flag was
                                           cleared by the CPU.
                                   0x1     The Message Handler or the CPU has written
                                           new data into the data portion of this
                                           Message Object.

             29    NewDat_29       New data bits for Message Objects 1 to 32. Array         RO        0x0
                                   index i corresponds to Message Object i+1.

                                   Value                    Description
                                   0x0     No new data has been written into the data
                                           portion of this Message Object by the
                                           Message Handler since last time this flag was
                                           cleared by the CPU.
                                   0x1     The Message Handler or the CPU has written
                                           new data into the data portion of this
                                           Message Object.




 CAN Controller                                                                              Altera Corporation

         Send Feedback
<!-- p.26-82 (pdf 3265) -->
                                                                                                           cv_5v4
    26-82         MONDA                                                                                 2020.02.28

            Bit              Name                        Description                        Access     Reset
            28       NewDat_28      New data bits for Message Objects 1 to 32. Array         RO         0x0
                                    index i corresponds to Message Object i+1.

                                    Value                    Description
                                    0x0     No new data has been written into the data
                                            portion of this Message Object by the
                                            Message Handler since last time this flag was
                                            cleared by the CPU.
                                    0x1     The Message Handler or the CPU has written
                                            new data into the data portion of this
                                            Message Object.

            27       NewDat_27      New data bits for Message Objects 1 to 32. Array         RO         0x0
                                    index i corresponds to Message Object i+1.

                                    Value                    Description
                                    0x0     No new data has been written into the data
                                            portion of this Message Object by the
                                            Message Handler since last time this flag was
                                            cleared by the CPU.
                                    0x1     The Message Handler or the CPU has written
                                            new data into the data portion of this
                                            Message Object.

            26       NewDat_26      New data bits for Message Objects 1 to 32. Array         RO         0x0
                                    index i corresponds to Message Object i+1.

                                    Value                    Description
                                    0x0     No new data has been written into the data
                                            portion of this Message Object by the
                                            Message Handler since last time this flag was
                                            cleared by the CPU.
                                    0x1     The Message Handler or the CPU has written
                                            new data into the data portion of this
                                            Message Object.




Altera Corporation                                                                                CAN Controller

                                                                                               Send Feedback
<!-- p.26-83 (pdf 3266) -->
cv_5v4
2020.02.28                                                                                MONDA      26-83

             Bit           Name                        Description                        Access    Reset
             25    NewDat_25      New data bits for Message Objects 1 to 32. Array         RO        0x0
                                  index i corresponds to Message Object i+1.

                                  Value                    Description
                                  0x0     No new data has been written into the data
                                          portion of this Message Object by the
                                          Message Handler since last time this flag was
                                          cleared by the CPU.
                                  0x1     The Message Handler or the CPU has written
                                          new data into the data portion of this
                                          Message Object.

             24    NewDat_24      New data bits for Message Objects 1 to 32. Array         RO        0x0
                                  index i corresponds to Message Object i+1.

                                  Value                    Description
                                  0x0     No new data has been written into the data
                                          portion of this Message Object by the
                                          Message Handler since last time this flag was
                                          cleared by the CPU.
                                  0x1     The Message Handler or the CPU has written
                                          new data into the data portion of this
                                          Message Object.

             23    NewDat_23      New data bits for Message Objects 1 to 32. Array         RO        0x0
                                  index i corresponds to Message Object i+1.

                                  Value                    Description
                                  0x0     No new data has been written into the data
                                          portion of this Message Object by the
                                          Message Handler since last time this flag was
                                          cleared by the CPU.
                                  0x1     The Message Handler or the CPU has written
                                          new data into the data portion of this
                                          Message Object.




 CAN Controller                                                                             Altera Corporation

         Send Feedback
<!-- p.26-84 (pdf 3267) -->
                                                                                                           cv_5v4
    26-84         MONDA                                                                                 2020.02.28

            Bit              Name                        Description                        Access     Reset
            22       NewDat_22      New data bits for Message Objects 1 to 32. Array         RO         0x0
                                    index i corresponds to Message Object i+1.

                                    Value                    Description
                                    0x0     No new data has been written into the data
                                            portion of this Message Object by the
                                            Message Handler since last time this flag was
                                            cleared by the CPU.
                                    0x1     The Message Handler or the CPU has written
                                            new data into the data portion of this
                                            Message Object.

            21       NewDat_21      New data bits for Message Objects 1 to 32. Array         RO         0x0
                                    index i corresponds to Message Object i+1.

                                    Value                    Description
                                    0x0     No new data has been written into the data
                                            portion of this Message Object by the
                                            Message Handler since last time this flag was
                                            cleared by the CPU.
                                    0x1     The Message Handler or the CPU has written
                                            new data into the data portion of this
                                            Message Object.

            20       NewDat_20      New data bits for Message Objects 1 to 32. Array         RO         0x0
                                    index i corresponds to Message Object i+1.

                                    Value                    Description
                                    0x0     No new data has been written into the data
                                            portion of this Message Object by the
                                            Message Handler since last time this flag was
                                            cleared by the CPU.
                                    0x1     The Message Handler or the CPU has written
                                            new data into the data portion of this
                                            Message Object.




Altera Corporation                                                                                CAN Controller

                                                                                               Send Feedback
<!-- p.26-85 (pdf 3268) -->
cv_5v4
2020.02.28                                                                                MONDA      26-85

             Bit           Name                        Description                        Access    Reset
             19    NewDat_19      New data bits for Message Objects 1 to 32. Array         RO        0x0
                                  index i corresponds to Message Object i+1.

                                  Value                    Description
                                  0x0     No new data has been written into the data
                                          portion of this Message Object by the
                                          Message Handler since last time this flag was
                                          cleared by the CPU.
                                  0x1     The Message Handler or the CPU has written
                                          new data into the data portion of this
                                          Message Object.

             18    NewDat_18      New data bits for Message Objects 1 to 32. Array         RO        0x0
                                  index i corresponds to Message Object i+1.

                                  Value                    Description
                                  0x0     No new data has been written into the data
                                          portion of this Message Object by the
                                          Message Handler since last time this flag was
                                          cleared by the CPU.
                                  0x1     The Message Handler or the CPU has written
                                          new data into the data portion of this
                                          Message Object.

             17    NewDat_17      New data bits for Message Objects 1 to 32. Array         RO        0x0
                                  index i corresponds to Message Object i+1.

                                  Value                    Description
                                  0x0     No new data has been written into the data
                                          portion of this Message Object by the
                                          Message Handler since last time this flag was
                                          cleared by the CPU.
                                  0x1     The Message Handler or the CPU has written
                                          new data into the data portion of this
                                          Message Object.




 CAN Controller                                                                             Altera Corporation

         Send Feedback
<!-- p.26-86 (pdf 3269) -->
                                                                                                           cv_5v4
    26-86         MONDA                                                                                 2020.02.28

            Bit              Name                        Description                        Access     Reset
            16       NewDat_16      New data bits for Message Objects 1 to 32. Array         RO         0x0
                                    index i corresponds to Message Object i+1.

                                    Value                    Description
                                    0x0     No new data has been written into the data
                                            portion of this Message Object by the
                                            Message Handler since last time this flag was
                                            cleared by the CPU.
                                    0x1     The Message Handler or the CPU has written
                                            new data into the data portion of this
                                            Message Object.

            15       NewDat_15      New data bits for Message Objects 1 to 32. Array         RO         0x0
                                    index i corresponds to Message Object i+1.

                                    Value                    Description
                                    0x0     No new data has been written into the data
                                            portion of this Message Object by the
                                            Message Handler since last time this flag was
                                            cleared by the CPU.
                                    0x1     The Message Handler or the CPU has written
                                            new data into the data portion of this
                                            Message Object.

            14       NewDat_14      New data bits for Message Objects 1 to 32. Array         RO         0x0
                                    index i corresponds to Message Object i+1.

                                    Value                    Description
                                    0x0     No new data has been written into the data
                                            portion of this Message Object by the
                                            Message Handler since last time this flag was
                                            cleared by the CPU.
                                    0x1     The Message Handler or the CPU has written
                                            new data into the data portion of this
                                            Message Object.




Altera Corporation                                                                                CAN Controller

                                                                                               Send Feedback
<!-- p.26-87 (pdf 3270) -->
cv_5v4
2020.02.28                                                                                MONDA      26-87

             Bit           Name                        Description                        Access    Reset
             13    NewDat_13      New data bits for Message Objects 1 to 32. Array         RO        0x0
                                  index i corresponds to Message Object i+1.

                                  Value                    Description
                                  0x0     No new data has been written into the data
                                          portion of this Message Object by the
                                          Message Handler since last time this flag was
                                          cleared by the CPU.
                                  0x1     The Message Handler or the CPU has written
                                          new data into the data portion of this
                                          Message Object.

             12    NewDat_12      New data bits for Message Objects 1 to 32. Array         RO        0x0
                                  index i corresponds to Message Object i+1.

                                  Value                    Description
                                  0x0     No new data has been written into the data
                                          portion of this Message Object by the
                                          Message Handler since last time this flag was
                                          cleared by the CPU.
                                  0x1     The Message Handler or the CPU has written
                                          new data into the data portion of this
                                          Message Object.

             11    NewDat_11      New data bits for Message Objects 1 to 32. Array         RO        0x0
                                  index i corresponds to Message Object i+1.

                                  Value                    Description
                                  0x0     No new data has been written into the data
                                          portion of this Message Object by the
                                          Message Handler since last time this flag was
                                          cleared by the CPU.
                                  0x1     The Message Handler or the CPU has written
                                          new data into the data portion of this
                                          Message Object.




 CAN Controller                                                                             Altera Corporation

         Send Feedback
<!-- p.26-88 (pdf 3271) -->
                                                                                                              cv_5v4
    26-88         MONDA                                                                                    2020.02.28

            Bit                 Name                        Description                        Access     Reset
            10       NewDat_10         New data bits for Message Objects 1 to 32. Array         RO         0x0
                                       index i corresponds to Message Object i+1.

                                       Value                    Description
                                       0x0     No new data has been written into the data
                                               portion of this Message Object by the
                                               Message Handler since last time this flag was
                                               cleared by the CPU.
                                       0x1     The Message Handler or the CPU has written
                                               new data into the data portion of this
                                               Message Object.

            9        NewDat_9          New data bits for Message Objects 1 to 32. Array         RO         0x0
                                       index i corresponds to Message Object i+1.

                                       Value                    Description
                                       0x0     No new data has been written into the data
                                               portion of this Message Object by the
                                               Message Handler since last time this flag was
                                               cleared by the CPU.
                                       0x1     The Message Handler or the CPU has written
                                               new data into the data portion of this
                                               Message Object.

            8        NewDat_8          New data bits for Message Objects 1 to 32. Array         RO         0x0
                                       index i corresponds to Message Object i+1.

                                       Value                    Description
                                       0x0     No new data has been written into the data
                                               portion of this Message Object by the
                                               Message Handler since last time this flag was
                                               cleared by the CPU.
                                       0x1     The Message Handler or the CPU has written
                                               new data into the data portion of this
                                               Message Object.




Altera Corporation                                                                                   CAN Controller

                                                                                                  Send Feedback
<!-- p.26-89 (pdf 3272) -->
cv_5v4
2020.02.28                                                                                   MONDA      26-89

             Bit              Name                        Description                        Access    Reset
             7     NewDat_7          New data bits for Message Objects 1 to 32. Array         RO        0x0
                                     index i corresponds to Message Object i+1.

                                     Value                    Description
                                     0x0     No new data has been written into the data
                                             portion of this Message Object by the
                                             Message Handler since last time this flag was
                                             cleared by the CPU.
                                     0x1     The Message Handler or the CPU has written
                                             new data into the data portion of this
                                             Message Object.

             6     NewDat_6          New data bits for Message Objects 1 to 32. Array         RO        0x0
                                     index i corresponds to Message Object i+1.

                                     Value                    Description
                                     0x0     No new data has been written into the data
                                             portion of this Message Object by the
                                             Message Handler since last time this flag was
                                             cleared by the CPU.
                                     0x1     The Message Handler or the CPU has written
                                             new data into the data portion of this
                                             Message Object.

             5     NewDat_5          New data bits for Message Objects 1 to 32. Array         RO        0x0
                                     index i corresponds to Message Object i+1.

                                     Value                    Description
                                     0x0     No new data has been written into the data
                                             portion of this Message Object by the
                                             Message Handler since last time this flag was
                                             cleared by the CPU.
                                     0x1     The Message Handler or the CPU has written
                                             new data into the data portion of this
                                             Message Object.




 CAN Controller                                                                                Altera Corporation

         Send Feedback
<!-- p.26-90 (pdf 3273) -->
                                                                                                              cv_5v4
    26-90         MONDA                                                                                    2020.02.28

            Bit                 Name                        Description                        Access     Reset
            4        NewDat_4          New data bits for Message Objects 1 to 32. Array         RO         0x0
                                       index i corresponds to Message Object i+1.

                                       Value                    Description
                                       0x0     No new data has been written into the data
                                               portion of this Message Object by the
                                               Message Handler since last time this flag was
                                               cleared by the CPU.
                                       0x1     The Message Handler or the CPU has written
                                               new data into the data portion of this
                                               Message Object.

            3        NewDat_3          New data bits for Message Objects 1 to 32. Array         RO         0x0
                                       index i corresponds to Message Object i+1.

                                       Value                    Description
                                       0x0     No new data has been written into the data
                                               portion of this Message Object by the
                                               Message Handler since last time this flag was
                                               cleared by the CPU.
                                       0x1     The Message Handler or the CPU has written
                                               new data into the data portion of this
                                               Message Object.

            2        NewDat_2          New data bits for Message Objects 1 to 32. Array         RO         0x0
                                       index i corresponds to Message Object i+1.

                                       Value                    Description
                                       0x0     No new data has been written into the data
                                               portion of this Message Object by the
                                               Message Handler since last time this flag was
                                               cleared by the CPU.
                                       0x1     The Message Handler or the CPU has written
                                               new data into the data portion of this
                                               Message Object.




Altera Corporation                                                                                   CAN Controller

                                                                                                  Send Feedback
<!-- p.26-91 (pdf 3274) -->
cv_5v4
2020.02.28                                                                                                MONDB       26-91

             Bit                  Name                               Description                          Access     Reset
             1       NewDat_1                  New data bits for Message Objects 1 to 32. Array             RO        0x0
                                               index i corresponds to Message Object i+1.

                                                Value                    Description
                                                0x0     No new data has been written into the data
                                                        portion of this Message Object by the
                                                        Message Handler since last time this flag was
                                                        cleared by the CPU.
                                                0x1     The Message Handler or the CPU has written
                                                        new data into the data portion of this
                                                        Message Object.

             0       NewDat_0                  New data bits for Message Objects 1 to 32. Array             RO        0x0
                                               index i corresponds to Message Object i+1.

                                                Value                    Description
                                                0x0     No new data has been written into the data
                                                        portion of this Message Object by the
                                                        Message Handler since last time this flag was
                                                        cleared by the CPU.
                                                0x1     The Message Handler or the CPU has written
                                                        new data into the data portion of this
                                                        Message Object.



             MONDB
               New data bits for Message Objects 33 to 64. By reading the NewDat bits, the CPU can check for which
               Message Object the data portion was updated. The NewDat bit of a specific Message Object can be set/
               reset by the CPU via the IFx Message Interface Registers or set by the Message Handler after reception of a
               Data Frame or reset by the Message Handler at start of a transmission.


                        Module Instance                     Base Address                        Register Address
             can0                                     0xFFC00000                   0xFFC000A0

             can1                                     0xFFC01000                   0xFFC010A0


                   Offset: 0xA0
                   Access: RO




 CAN Controller                                                                                              Altera Corporation

         Send Feedback
<!-- p.26-92 (pdf 3275) -->
                                                                                                                            cv_5v4
    26-92         MONDB                                                                                                  2020.02.28

                                                              Bit Fields

            31        30    29      28   27    26      25    24       23     22      21    20    19    18         17       16

       NewDat_       NewDa NewDa NewDa NewDa NewDa NewDa NewDa NewDa NewDa NewDa NewDa NewDa NewDa NewDa                NewDat_
          31          t_30 t_29 t_28 t_27 t_26 t_25 t_24 t_23 t_22 t_21 t_20 t_19 t_18 t_17                                16
        RO 0x0        RO    RO      RO    RO    RO      RO    RO      RO      RO      RO    RO    RO    RO      RO      RO 0x0
                     0x0   0x0     0x0   0x0   0x0     0x0   0x0     0x0     0x0     0x0   0x0   0x0   0x0     0x0

            15        14    13      12   11    10       9     8        7      6       5     4     3     2         1        0

       NewDat_       NewDa NewDa NewDa NewDa NewDa NewDa NewDa NewDa NewDa NewDa NewDa NewDa NewDa NewDa               NewDat_0
          15          t_14 t_13 t_12 t_11 t_10      t_9   t_8   t_7   t_6   t_5   t_4   t_3   t_2   t_1
                                                                                                                        RO 0x0
        RO 0x0        RO    RO      RO    RO    RO      RO    RO      RO      RO      RO    RO    RO    RO      RO
                     0x0   0x0     0x0   0x0   0x0     0x0   0x0     0x0     0x0     0x0   0x0   0x0   0x0     0x0



            MONDB Fields

            Bit                  Name                                  Description                          Access      Reset
            31       NewDat_31                 New data bits for Message Objects 33 to 64. Array             RO          0x0
                                               index i corresponds to Message Object i+33.

                                               Value                       Description
                                               0x0     No new data has been written into the data
                                                       portion of this Message Object by the
                                                       Message Handler since last time this flag was
                                                       cleared by the CPU.
                                               0x1     The Message Handler or the CPU has written
                                                       new data into the data portion of this
                                                       Message Object.

            30       NewDat_30                 New data bits for Message Objects 33 to 64. Array             RO          0x0
                                               index i corresponds to Message Object i+33.

                                               Value                       Description
                                               0x0     No new data has been written into the data
                                                       portion of this Message Object by the
                                                       Message Handler since last time this flag was
                                                       cleared by the CPU.
                                               0x1     The Message Handler or the CPU has written
                                                       new data into the data portion of this
                                                       Message Object.




Altera Corporation                                                                                                 CAN Controller

                                                                                                               Send Feedback
<!-- p.26-93 (pdf 3276) -->
cv_5v4
2020.02.28                                                                                MONDB      26-93

             Bit           Name                        Description                        Access    Reset
             29    NewDat_29      New data bits for Message Objects 33 to 64. Array        RO        0x0
                                  index i corresponds to Message Object i+33.

                                  Value                    Description
                                  0x0     No new data has been written into the data
                                          portion of this Message Object by the
                                          Message Handler since last time this flag was
                                          cleared by the CPU.
                                  0x1     The Message Handler or the CPU has written
                                          new data into the data portion of this
                                          Message Object.

             28    NewDat_28      New data bits for Message Objects 33 to 64. Array        RO        0x0
                                  index i corresponds to Message Object i+33.

                                  Value                    Description
                                  0x0     No new data has been written into the data
                                          portion of this Message Object by the
                                          Message Handler since last time this flag was
                                          cleared by the CPU.
                                  0x1     The Message Handler or the CPU has written
                                          new data into the data portion of this
                                          Message Object.

             27    NewDat_27      New data bits for Message Objects 33 to 64. Array        RO        0x0
                                  index i corresponds to Message Object i+33.

                                  Value                    Description
                                  0x0     No new data has been written into the data
                                          portion of this Message Object by the
                                          Message Handler since last time this flag was
                                          cleared by the CPU.
                                  0x1     The Message Handler or the CPU has written
                                          new data into the data portion of this
                                          Message Object.




 CAN Controller                                                                             Altera Corporation

         Send Feedback
<!-- p.26-94 (pdf 3277) -->
                                                                                                           cv_5v4
    26-94         MONDB                                                                                 2020.02.28

            Bit              Name                        Description                        Access     Reset
            26       NewDat_26      New data bits for Message Objects 33 to 64. Array        RO         0x0
                                    index i corresponds to Message Object i+33.

                                    Value                    Description
                                    0x0     No new data has been written into the data
                                            portion of this Message Object by the
                                            Message Handler since last time this flag was
                                            cleared by the CPU.
                                    0x1     The Message Handler or the CPU has written
                                            new data into the data portion of this
                                            Message Object.

            25       NewDat_25      New data bits for Message Objects 33 to 64. Array        RO         0x0
                                    index i corresponds to Message Object i+33.

                                    Value                    Description
                                    0x0     No new data has been written into the data
                                            portion of this Message Object by the
                                            Message Handler since last time this flag was
                                            cleared by the CPU.
                                    0x1     The Message Handler or the CPU has written
                                            new data into the data portion of this
                                            Message Object.

            24       NewDat_24      New data bits for Message Objects 33 to 64. Array        RO         0x0
                                    index i corresponds to Message Object i+33.

                                    Value                    Description
                                    0x0     No new data has been written into the data
                                            portion of this Message Object by the
                                            Message Handler since last time this flag was
                                            cleared by the CPU.
                                    0x1     The Message Handler or the CPU has written
                                            new data into the data portion of this
                                            Message Object.




Altera Corporation                                                                                CAN Controller

                                                                                               Send Feedback
<!-- p.26-95 (pdf 3278) -->
cv_5v4
2020.02.28                                                                                MONDB      26-95

             Bit           Name                        Description                        Access    Reset
             23    NewDat_23      New data bits for Message Objects 33 to 64. Array        RO        0x0
                                  index i corresponds to Message Object i+33.

                                  Value                    Description
                                  0x0     No new data has been written into the data
                                          portion of this Message Object by the
                                          Message Handler since last time this flag was
                                          cleared by the CPU.
                                  0x1     The Message Handler or the CPU has written
                                          new data into the data portion of this
                                          Message Object.

             22    NewDat_22      New data bits for Message Objects 33 to 64. Array        RO        0x0
                                  index i corresponds to Message Object i+33.

                                  Value                    Description
                                  0x0     No new data has been written into the data
                                          portion of this Message Object by the
                                          Message Handler since last time this flag was
                                          cleared by the CPU.
                                  0x1     The Message Handler or the CPU has written
                                          new data into the data portion of this
                                          Message Object.

             21    NewDat_21      New data bits for Message Objects 33 to 64. Array        RO        0x0
                                  index i corresponds to Message Object i+33.

                                  Value                    Description
                                  0x0     No new data has been written into the data
                                          portion of this Message Object by the
                                          Message Handler since last time this flag was
                                          cleared by the CPU.
                                  0x1     The Message Handler or the CPU has written
                                          new data into the data portion of this
                                          Message Object.




 CAN Controller                                                                             Altera Corporation

         Send Feedback
<!-- p.26-96 (pdf 3279) -->
                                                                                                           cv_5v4
    26-96         MONDB                                                                                 2020.02.28

            Bit              Name                        Description                        Access     Reset
            20       NewDat_20      New data bits for Message Objects 33 to 64. Array        RO         0x0
                                    index i corresponds to Message Object i+33.

                                    Value                    Description
                                    0x0     No new data has been written into the data
                                            portion of this Message Object by the
                                            Message Handler since last time this flag was
                                            cleared by the CPU.
                                    0x1     The Message Handler or the CPU has written
                                            new data into the data portion of this
                                            Message Object.

            19       NewDat_19      New data bits for Message Objects 33 to 64. Array        RO         0x0
                                    index i corresponds to Message Object i+33.

                                    Value                    Description
                                    0x0     No new data has been written into the data
                                            portion of this Message Object by the
                                            Message Handler since last time this flag was
                                            cleared by the CPU.
                                    0x1     The Message Handler or the CPU has written
                                            new data into the data portion of this
                                            Message Object.

            18       NewDat_18      New data bits for Message Objects 33 to 64. Array        RO         0x0
                                    index i corresponds to Message Object i+33.

                                    Value                    Description
                                    0x0     No new data has been written into the data
                                            portion of this Message Object by the
                                            Message Handler since last time this flag was
                                            cleared by the CPU.
                                    0x1     The Message Handler or the CPU has written
                                            new data into the data portion of this
                                            Message Object.




Altera Corporation                                                                                CAN Controller

                                                                                               Send Feedback
<!-- p.26-97 (pdf 3280) -->
cv_5v4
2020.02.28                                                                                MONDB      26-97

             Bit           Name                        Description                        Access    Reset
             17    NewDat_17      New data bits for Message Objects 33 to 64. Array        RO        0x0
                                  index i corresponds to Message Object i+33.

                                  Value                    Description
                                  0x0     No new data has been written into the data
                                          portion of this Message Object by the
                                          Message Handler since last time this flag was
                                          cleared by the CPU.
                                  0x1     The Message Handler or the CPU has written
                                          new data into the data portion of this
                                          Message Object.

             16    NewDat_16      New data bits for Message Objects 33 to 64. Array        RO        0x0
                                  index i corresponds to Message Object i+33.

                                  Value                    Description
                                  0x0     No new data has been written into the data
                                          portion of this Message Object by the
                                          Message Handler since last time this flag was
                                          cleared by the CPU.
                                  0x1     The Message Handler or the CPU has written
                                          new data into the data portion of this
                                          Message Object.

             15    NewDat_15      New data bits for Message Objects 33 to 64. Array        RO        0x0
                                  index i corresponds to Message Object i+33.

                                  Value                    Description
                                  0x0     No new data has been written into the data
                                          portion of this Message Object by the
                                          Message Handler since last time this flag was
                                          cleared by the CPU.
                                  0x1     The Message Handler or the CPU has written
                                          new data into the data portion of this
                                          Message Object.




 CAN Controller                                                                             Altera Corporation

         Send Feedback
<!-- p.26-98 (pdf 3281) -->
                                                                                                           cv_5v4
    26-98         MONDB                                                                                 2020.02.28

            Bit              Name                        Description                        Access     Reset
            14       NewDat_14      New data bits for Message Objects 33 to 64. Array        RO         0x0
                                    index i corresponds to Message Object i+33.

                                    Value                    Description
                                    0x0     No new data has been written into the data
                                            portion of this Message Object by the
                                            Message Handler since last time this flag was
                                            cleared by the CPU.
                                    0x1     The Message Handler or the CPU has written
                                            new data into the data portion of this
                                            Message Object.

            13       NewDat_13      New data bits for Message Objects 33 to 64. Array        RO         0x0
                                    index i corresponds to Message Object i+33.

                                    Value                    Description
                                    0x0     No new data has been written into the data
                                            portion of this Message Object by the
                                            Message Handler since last time this flag was
                                            cleared by the CPU.
                                    0x1     The Message Handler or the CPU has written
                                            new data into the data portion of this
                                            Message Object.

            12       NewDat_12      New data bits for Message Objects 33 to 64. Array        RO         0x0
                                    index i corresponds to Message Object i+33.

                                    Value                    Description
                                    0x0     No new data has been written into the data
                                            portion of this Message Object by the
                                            Message Handler since last time this flag was
                                            cleared by the CPU.
                                    0x1     The Message Handler or the CPU has written
                                            new data into the data portion of this
                                            Message Object.




Altera Corporation                                                                                CAN Controller

                                                                                               Send Feedback
<!-- p.26-99 (pdf 3282) -->
cv_5v4
2020.02.28                                                                                   MONDB      26-99

             Bit              Name                        Description                        Access    Reset
             11    NewDat_11         New data bits for Message Objects 33 to 64. Array        RO        0x0
                                     index i corresponds to Message Object i+33.

                                     Value                    Description
                                     0x0     No new data has been written into the data
                                             portion of this Message Object by the
                                             Message Handler since last time this flag was
                                             cleared by the CPU.
                                     0x1     The Message Handler or the CPU has written
                                             new data into the data portion of this
                                             Message Object.

             10    NewDat_10         New data bits for Message Objects 33 to 64. Array        RO        0x0
                                     index i corresponds to Message Object i+33.

                                     Value                    Description
                                     0x0     No new data has been written into the data
                                             portion of this Message Object by the
                                             Message Handler since last time this flag was
                                             cleared by the CPU.
                                     0x1     The Message Handler or the CPU has written
                                             new data into the data portion of this
                                             Message Object.

             9     NewDat_9          New data bits for Message Objects 33 to 64. Array        RO        0x0
                                     index i corresponds to Message Object i+33.

                                     Value                    Description
                                     0x0     No new data has been written into the data
                                             portion of this Message Object by the
                                             Message Handler since last time this flag was
                                             cleared by the CPU.
                                     0x1     The Message Handler or the CPU has written
                                             new data into the data portion of this
                                             Message Object.




 CAN Controller                                                                                Altera Corporation

         Send Feedback
<!-- p.26-100 (pdf 3283) -->
                                                                                                              cv_5v4
   26-100         MONDB                                                                                    2020.02.28

            Bit                 Name                        Description                        Access     Reset
            8        NewDat_8          New data bits for Message Objects 33 to 64. Array        RO         0x0
                                       index i corresponds to Message Object i+33.

                                       Value                    Description
                                       0x0     No new data has been written into the data
                                               portion of this Message Object by the
                                               Message Handler since last time this flag was
                                               cleared by the CPU.
                                       0x1     The Message Handler or the CPU has written
                                               new data into the data portion of this
                                               Message Object.

            7        NewDat_7          New data bits for Message Objects 33 to 64. Array        RO         0x0
                                       index i corresponds to Message Object i+33.

                                       Value                    Description
                                       0x0     No new data has been written into the data
                                               portion of this Message Object by the
                                               Message Handler since last time this flag was
                                               cleared by the CPU.
                                       0x1     The Message Handler or the CPU has written
                                               new data into the data portion of this
                                               Message Object.

            6        NewDat_6          New data bits for Message Objects 33 to 64. Array        RO         0x0
                                       index i corresponds to Message Object i+33.

                                       Value                    Description
                                       0x0     No new data has been written into the data
                                               portion of this Message Object by the
                                               Message Handler since last time this flag was
                                               cleared by the CPU.
                                       0x1     The Message Handler or the CPU has written
                                               new data into the data portion of this
                                               Message Object.




Altera Corporation                                                                                   CAN Controller

                                                                                                  Send Feedback
<!-- p.26-101 (pdf 3284) -->
cv_5v4
2020.02.28                                                                                   MONDB      26-101

             Bit              Name                        Description                        Access    Reset
             5     NewDat_5          New data bits for Message Objects 33 to 64. Array        RO        0x0
                                     index i corresponds to Message Object i+33.

                                     Value                    Description
                                     0x0     No new data has been written into the data
                                             portion of this Message Object by the
                                             Message Handler since last time this flag was
                                             cleared by the CPU.
                                     0x1     The Message Handler or the CPU has written
                                             new data into the data portion of this
                                             Message Object.

             4     NewDat_4          New data bits for Message Objects 33 to 64. Array        RO        0x0
                                     index i corresponds to Message Object i+33.

                                     Value                    Description
                                     0x0     No new data has been written into the data
                                             portion of this Message Object by the
                                             Message Handler since last time this flag was
                                             cleared by the CPU.
                                     0x1     The Message Handler or the CPU has written
                                             new data into the data portion of this
                                             Message Object.

             3     NewDat_3          New data bits for Message Objects 33 to 64. Array        RO        0x0
                                     index i corresponds to Message Object i+33.

                                     Value                    Description
                                     0x0     No new data has been written into the data
                                             portion of this Message Object by the
                                             Message Handler since last time this flag was
                                             cleared by the CPU.
                                     0x1     The Message Handler or the CPU has written
                                             new data into the data portion of this
                                             Message Object.




 CAN Controller                                                                                Altera Corporation

         Send Feedback
<!-- p.26-102 (pdf 3285) -->
                                                                                                                      cv_5v4
   26-102         MONDC                                                                                            2020.02.28

            Bit                 Name                                Description                        Access     Reset
            2        NewDat_2                 New data bits for Message Objects 33 to 64. Array         RO         0x0
                                              index i corresponds to Message Object i+33.

                                               Value                    Description
                                               0x0     No new data has been written into the data
                                                       portion of this Message Object by the
                                                       Message Handler since last time this flag was
                                                       cleared by the CPU.
                                               0x1     The Message Handler or the CPU has written
                                                       new data into the data portion of this
                                                       Message Object.

            1        NewDat_1                 New data bits for Message Objects 33 to 64. Array         RO         0x0
                                              index i corresponds to Message Object i+33.

                                               Value                    Description
                                               0x0     No new data has been written into the data
                                                       portion of this Message Object by the
                                                       Message Handler since last time this flag was
                                                       cleared by the CPU.
                                               0x1     The Message Handler or the CPU has written
                                                       new data into the data portion of this
                                                       Message Object.

            0        NewDat_0                 New data bits for Message Objects 33 to 64. Array         RO         0x0
                                              index i corresponds to Message Object i+33.

                                               Value                    Description
                                               0x0     No new data has been written into the data
                                                       portion of this Message Object by the
                                                       Message Handler since last time this flag was
                                                       cleared by the CPU.
                                               0x1     The Message Handler or the CPU has written
                                                       new data into the data portion of this
                                                       Message Object.



            MONDC
              New data bits for Message Objects 65 to 96. By reading the NewDat bits, the CPU can check for which
              Message Object the data portion was updated. The NewDat bit of a specific Message Object can be set/
              reset by the CPU via the IFx Message Interface Registers or set by the Message Handler after reception of a
              Data Frame or reset by the Message Handler at start of a transmission.




Altera Corporation                                                                                           CAN Controller

                                                                                                          Send Feedback
<!-- p.26-103 (pdf 3286) -->
cv_5v4
2020.02.28                                                                                                          MONDC       26-103

                        Module Instance                          Base Address                          Register Address
             can0                                        0xFFC00000                       0xFFC000A4

             can1                                        0xFFC01000                       0xFFC010A4


                   Offset: 0xA4
                   Access: RO

                                                                   Bit Fields

             31        30       29      28   27    26      25      24      23     22      21    20      19     18         17      16

       NewDat_       NewDa NewDa NewDa NewDa NewDa NewDa NewDa NewDa NewDa NewDa NewDa NewDa NewDa NewDa                       NewDat_
          31          t_30 t_29 t_28 t_27 t_26 t_25 t_24 t_23 t_22 t_21 t_20 t_19 t_18 t_17                                       16
        RO 0x0         RO        RO     RO    RO    RO      RO     RO      RO      RO      RO    RO      RO    RO       RO     RO 0x0
                      0x0       0x0    0x0   0x0   0x0     0x0    0x0     0x0     0x0     0x0   0x0     0x0   0x0      0x0

             15        14       13      12   11    10       9      8        7      6       5     4       3     2          1       0

       NewDat_       NewDa NewDa NewDa NewDa NewDa NewDa NewDa NewDa NewDa NewDa NewDa NewDa NewDa NewDa                       NewDat_0
          15          t_14 t_13 t_12 t_11 t_10      t_9   t_8   t_7   t_6   t_5   t_4   t_3   t_2   t_1
                                                                                                                                RO 0x0
        RO 0x0         RO        RO     RO    RO    RO      RO     RO      RO      RO      RO    RO      RO    RO       RO
                      0x0       0x0    0x0   0x0   0x0     0x0    0x0     0x0     0x0     0x0   0x0     0x0   0x0      0x0



             MONDC Fields

             Bit                     Name                                   Description                             Access     Reset
             31      NewDat_31                     New data bits for Message Objects 65 to 96. Array                 RO          0x0
                                                   index i corresponds to Message Object i+65.

                                                   Value                        Description
                                                   0x0     No new data has been written into the data
                                                           portion of this Message Object by the
                                                           Message Handler since last time this flag was
                                                           cleared by the CPU.
                                                   0x1     The Message Handler or the CPU has written
                                                           new data into the data portion of this
                                                           Message Object.




 CAN Controller                                                                                                       Altera Corporation

         Send Feedback
<!-- p.26-104 (pdf 3287) -->
                                                                                                           cv_5v4
   26-104         MONDC                                                                                 2020.02.28

            Bit              Name                        Description                        Access     Reset
          30         NewDat_30      New data bits for Message Objects 65 to 96. Array        RO         0x0
                                    index i corresponds to Message Object i+65.

                                    Value                    Description
                                    0x0     No new data has been written into the data
                                            portion of this Message Object by the
                                            Message Handler since last time this flag was
                                            cleared by the CPU.
                                    0x1     The Message Handler or the CPU has written
                                            new data into the data portion of this
                                            Message Object.

          29         NewDat_29      New data bits for Message Objects 65 to 96. Array        RO         0x0
                                    index i corresponds to Message Object i+65.

                                    Value                    Description
                                    0x0     No new data has been written into the data
                                            portion of this Message Object by the
                                            Message Handler since last time this flag was
                                            cleared by the CPU.
                                    0x1     The Message Handler or the CPU has written
                                            new data into the data portion of this
                                            Message Object.

          28         NewDat_28      New data bits for Message Objects 65 to 96. Array        RO         0x0
                                    index i corresponds to Message Object i+65.

                                    Value                    Description
                                    0x0     No new data has been written into the data
                                            portion of this Message Object by the
                                            Message Handler since last time this flag was
                                            cleared by the CPU.
                                    0x1     The Message Handler or the CPU has written
                                            new data into the data portion of this
                                            Message Object.




Altera Corporation                                                                                CAN Controller

                                                                                               Send Feedback
<!-- p.26-105 (pdf 3288) -->
cv_5v4
2020.02.28                                                                                MONDC      26-105

             Bit           Name                        Description                        Access    Reset
             27    NewDat_27      New data bits for Message Objects 65 to 96. Array        RO        0x0
                                  index i corresponds to Message Object i+65.

                                  Value                    Description
                                  0x0     No new data has been written into the data
                                          portion of this Message Object by the
                                          Message Handler since last time this flag was
                                          cleared by the CPU.
                                  0x1     The Message Handler or the CPU has written
                                          new data into the data portion of this
                                          Message Object.

             26    NewDat_26      New data bits for Message Objects 65 to 96. Array        RO        0x0
                                  index i corresponds to Message Object i+65.

                                  Value                    Description
                                  0x0     No new data has been written into the data
                                          portion of this Message Object by the
                                          Message Handler since last time this flag was
                                          cleared by the CPU.
                                  0x1     The Message Handler or the CPU has written
                                          new data into the data portion of this
                                          Message Object.

             25    NewDat_25      New data bits for Message Objects 65 to 96. Array        RO        0x0
                                  index i corresponds to Message Object i+65.

                                  Value                    Description
                                  0x0     No new data has been written into the data
                                          portion of this Message Object by the
                                          Message Handler since last time this flag was
                                          cleared by the CPU.
                                  0x1     The Message Handler or the CPU has written
                                          new data into the data portion of this
                                          Message Object.




 CAN Controller                                                                             Altera Corporation

         Send Feedback
<!-- p.26-106 (pdf 3289) -->
                                                                                                           cv_5v4
   26-106         MONDC                                                                                 2020.02.28

            Bit              Name                        Description                        Access     Reset
          24         NewDat_24      New data bits for Message Objects 65 to 96. Array        RO         0x0
                                    index i corresponds to Message Object i+65.

                                    Value                    Description
                                    0x0     No new data has been written into the data
                                            portion of this Message Object by the
                                            Message Handler since last time this flag was
                                            cleared by the CPU.
                                    0x1     The Message Handler or the CPU has written
                                            new data into the data portion of this
                                            Message Object.

          23         NewDat_23      New data bits for Message Objects 65 to 96. Array        RO         0x0
                                    index i corresponds to Message Object i+65.

                                    Value                    Description
                                    0x0     No new data has been written into the data
                                            portion of this Message Object by the
                                            Message Handler since last time this flag was
                                            cleared by the CPU.
                                    0x1     The Message Handler or the CPU has written
                                            new data into the data portion of this
                                            Message Object.

          22         NewDat_22      New data bits for Message Objects 65 to 96. Array        RO         0x0
                                    index i corresponds to Message Object i+65.

                                    Value                    Description
                                    0x0     No new data has been written into the data
                                            portion of this Message Object by the
                                            Message Handler since last time this flag was
                                            cleared by the CPU.
                                    0x1     The Message Handler or the CPU has written
                                            new data into the data portion of this
                                            Message Object.




Altera Corporation                                                                                CAN Controller

                                                                                               Send Feedback
<!-- p.26-107 (pdf 3290) -->
cv_5v4
2020.02.28                                                                                MONDC      26-107

             Bit           Name                        Description                        Access    Reset
             21    NewDat_21      New data bits for Message Objects 65 to 96. Array        RO        0x0
                                  index i corresponds to Message Object i+65.

                                  Value                    Description
                                  0x0     No new data has been written into the data
                                          portion of this Message Object by the
                                          Message Handler since last time this flag was
                                          cleared by the CPU.
                                  0x1     The Message Handler or the CPU has written
                                          new data into the data portion of this
                                          Message Object.

             20    NewDat_20      New data bits for Message Objects 65 to 96. Array        RO        0x0
                                  index i corresponds to Message Object i+65.

                                  Value                    Description
                                  0x0     No new data has been written into the data
                                          portion of this Message Object by the
                                          Message Handler since last time this flag was
                                          cleared by the CPU.
                                  0x1     The Message Handler or the CPU has written
                                          new data into the data portion of this
                                          Message Object.

             19    NewDat_19      New data bits for Message Objects 65 to 96. Array        RO        0x0
                                  index i corresponds to Message Object i+65.

                                  Value                    Description
                                  0x0     No new data has been written into the data
                                          portion of this Message Object by the
                                          Message Handler since last time this flag was
                                          cleared by the CPU.
                                  0x1     The Message Handler or the CPU has written
                                          new data into the data portion of this
                                          Message Object.




 CAN Controller                                                                             Altera Corporation

         Send Feedback
<!-- p.26-108 (pdf 3291) -->
                                                                                                           cv_5v4
   26-108         MONDC                                                                                 2020.02.28

            Bit              Name                        Description                        Access     Reset
          18         NewDat_18      New data bits for Message Objects 65 to 96. Array        RO         0x0
                                    index i corresponds to Message Object i+65.

                                    Value                    Description
                                    0x0     No new data has been written into the data
                                            portion of this Message Object by the
                                            Message Handler since last time this flag was
                                            cleared by the CPU.
                                    0x1     The Message Handler or the CPU has written
                                            new data into the data portion of this
                                            Message Object.

          17         NewDat_17      New data bits for Message Objects 65 to 96. Array        RO         0x0
                                    index i corresponds to Message Object i+65.

                                    Value                    Description
                                    0x0     No new data has been written into the data
                                            portion of this Message Object by the
                                            Message Handler since last time this flag was
                                            cleared by the CPU.
                                    0x1     The Message Handler or the CPU has written
                                            new data into the data portion of this
                                            Message Object.

          16         NewDat_16      New data bits for Message Objects 65 to 96. Array        RO         0x0
                                    index i corresponds to Message Object i+65.

                                    Value                    Description
                                    0x0     No new data has been written into the data
                                            portion of this Message Object by the
                                            Message Handler since last time this flag was
                                            cleared by the CPU.
                                    0x1     The Message Handler or the CPU has written
                                            new data into the data portion of this
                                            Message Object.




Altera Corporation                                                                                CAN Controller

                                                                                               Send Feedback
<!-- p.26-109 (pdf 3292) -->
cv_5v4
2020.02.28                                                                                MONDC      26-109

             Bit           Name                        Description                        Access    Reset
             15    NewDat_15      New data bits for Message Objects 65 to 96. Array        RO        0x0
                                  index i corresponds to Message Object i+65.

                                  Value                    Description
                                  0x0     No new data has been written into the data
                                          portion of this Message Object by the
                                          Message Handler since last time this flag was
                                          cleared by the CPU.
                                  0x1     The Message Handler or the CPU has written
                                          new data into the data portion of this
                                          Message Object.

             14    NewDat_14      New data bits for Message Objects 65 to 96. Array        RO        0x0
                                  index i corresponds to Message Object i+65.

                                  Value                    Description
                                  0x0     No new data has been written into the data
                                          portion of this Message Object by the
                                          Message Handler since last time this flag was
                                          cleared by the CPU.
                                  0x1     The Message Handler or the CPU has written
                                          new data into the data portion of this
                                          Message Object.

             13    NewDat_13      New data bits for Message Objects 65 to 96. Array        RO        0x0
                                  index i corresponds to Message Object i+65.

                                  Value                    Description
                                  0x0     No new data has been written into the data
                                          portion of this Message Object by the
                                          Message Handler since last time this flag was
                                          cleared by the CPU.
                                  0x1     The Message Handler or the CPU has written
                                          new data into the data portion of this
                                          Message Object.




 CAN Controller                                                                             Altera Corporation

         Send Feedback
<!-- p.26-110 (pdf 3293) -->
                                                                                                           cv_5v4
   26-110         MONDC                                                                                 2020.02.28

            Bit              Name                        Description                        Access     Reset
          12         NewDat_12      New data bits for Message Objects 65 to 96. Array        RO         0x0
                                    index i corresponds to Message Object i+65.

                                    Value                    Description
                                    0x0     No new data has been written into the data
                                            portion of this Message Object by the
                                            Message Handler since last time this flag was
                                            cleared by the CPU.
                                    0x1     The Message Handler or the CPU has written
                                            new data into the data portion of this
                                            Message Object.

          11         NewDat_11      New data bits for Message Objects 65 to 96. Array        RO         0x0
                                    index i corresponds to Message Object i+65.

                                    Value                    Description
                                    0x0     No new data has been written into the data
                                            portion of this Message Object by the
                                            Message Handler since last time this flag was
                                            cleared by the CPU.
                                    0x1     The Message Handler or the CPU has written
                                            new data into the data portion of this
                                            Message Object.

          10         NewDat_10      New data bits for Message Objects 65 to 96. Array        RO         0x0
                                    index i corresponds to Message Object i+65.

                                    Value                    Description
                                    0x0     No new data has been written into the data
                                            portion of this Message Object by the
                                            Message Handler since last time this flag was
                                            cleared by the CPU.
                                    0x1     The Message Handler or the CPU has written
                                            new data into the data portion of this
                                            Message Object.




Altera Corporation                                                                                CAN Controller

                                                                                               Send Feedback
<!-- p.26-111 (pdf 3294) -->
cv_5v4
2020.02.28                                                                                   MONDC      26-111

             Bit              Name                        Description                        Access    Reset
             9     NewDat_9          New data bits for Message Objects 65 to 96. Array        RO        0x0
                                     index i corresponds to Message Object i+65.

                                     Value                    Description
                                     0x0     No new data has been written into the data
                                             portion of this Message Object by the
                                             Message Handler since last time this flag was
                                             cleared by the CPU.
                                     0x1     The Message Handler or the CPU has written
                                             new data into the data portion of this
                                             Message Object.

             8     NewDat_8          New data bits for Message Objects 65 to 96. Array        RO        0x0
                                     index i corresponds to Message Object i+65.

                                     Value                    Description
                                     0x0     No new data has been written into the data
                                             portion of this Message Object by the
                                             Message Handler since last time this flag was
                                             cleared by the CPU.
                                     0x1     The Message Handler or the CPU has written
                                             new data into the data portion of this
                                             Message Object.

             7     NewDat_7          New data bits for Message Objects 65 to 96. Array        RO        0x0
                                     index i corresponds to Message Object i+65.

                                     Value                    Description
                                     0x0     No new data has been written into the data
                                             portion of this Message Object by the
                                             Message Handler since last time this flag was
                                             cleared by the CPU.
                                     0x1     The Message Handler or the CPU has written
                                             new data into the data portion of this
                                             Message Object.




 CAN Controller                                                                                Altera Corporation

         Send Feedback
<!-- p.26-112 (pdf 3295) -->
                                                                                                              cv_5v4
   26-112         MONDC                                                                                    2020.02.28

            Bit                 Name                        Description                        Access     Reset
            6        NewDat_6          New data bits for Message Objects 65 to 96. Array        RO         0x0
                                       index i corresponds to Message Object i+65.

                                       Value                    Description
                                       0x0     No new data has been written into the data
                                               portion of this Message Object by the
                                               Message Handler since last time this flag was
                                               cleared by the CPU.
                                       0x1     The Message Handler or the CPU has written
                                               new data into the data portion of this
                                               Message Object.

            5        NewDat_5          New data bits for Message Objects 65 to 96. Array        RO         0x0
                                       index i corresponds to Message Object i+65.

                                       Value                    Description
                                       0x0     No new data has been written into the data
                                               portion of this Message Object by the
                                               Message Handler since last time this flag was
                                               cleared by the CPU.
                                       0x1     The Message Handler or the CPU has written
                                               new data into the data portion of this
                                               Message Object.

            4        NewDat_4          New data bits for Message Objects 65 to 96. Array        RO         0x0
                                       index i corresponds to Message Object i+65.

                                       Value                    Description
                                       0x0     No new data has been written into the data
                                               portion of this Message Object by the
                                               Message Handler since last time this flag was
                                               cleared by the CPU.
                                       0x1     The Message Handler or the CPU has written
                                               new data into the data portion of this
                                               Message Object.




Altera Corporation                                                                                   CAN Controller

                                                                                                  Send Feedback
<!-- p.26-113 (pdf 3296) -->
cv_5v4
2020.02.28                                                                                   MONDC      26-113

             Bit              Name                        Description                        Access    Reset
             3     NewDat_3          New data bits for Message Objects 65 to 96. Array        RO        0x0
                                     index i corresponds to Message Object i+65.

                                     Value                    Description
                                     0x0     No new data has been written into the data
                                             portion of this Message Object by the
                                             Message Handler since last time this flag was
                                             cleared by the CPU.
                                     0x1     The Message Handler or the CPU has written
                                             new data into the data portion of this
                                             Message Object.

             2     NewDat_2          New data bits for Message Objects 65 to 96. Array        RO        0x0
                                     index i corresponds to Message Object i+65.

                                     Value                    Description
                                     0x0     No new data has been written into the data
                                             portion of this Message Object by the
                                             Message Handler since last time this flag was
                                             cleared by the CPU.
                                     0x1     The Message Handler or the CPU has written
                                             new data into the data portion of this
                                             Message Object.

             1     NewDat_1          New data bits for Message Objects 65 to 96. Array        RO        0x0
                                     index i corresponds to Message Object i+65.

                                     Value                    Description
                                     0x0     No new data has been written into the data
                                             portion of this Message Object by the
                                             Message Handler since last time this flag was
                                             cleared by the CPU.
                                     0x1     The Message Handler or the CPU has written
                                             new data into the data portion of this
                                             Message Object.




 CAN Controller                                                                                Altera Corporation

         Send Feedback
<!-- p.26-114 (pdf 3297) -->
                                                                                                                                   cv_5v4
   26-114         MONDD                                                                                                         2020.02.28

            Bit                     Name                                   Description                             Access      Reset
            0        NewDat_0                     New data bits for Message Objects 65 to 96. Array                 RO          0x0
                                                  index i corresponds to Message Object i+65.

                                                  Value                        Description
                                                  0x0     No new data has been written into the data
                                                          portion of this Message Object by the
                                                          Message Handler since last time this flag was
                                                          cleared by the CPU.
                                                  0x1     The Message Handler or the CPU has written
                                                          new data into the data portion of this
                                                          Message Object.



            MONDD
              New data bits for Message Objects 97 to 128. By reading the NewDat bits, the CPU can check for which
              Message Object the data portion was updated. The NewDat bit of a specific Message Object can be set/
              reset by the CPU via the IFx Message Interface Registers or set by the Message Handler after reception of a
              Data Frame or reset by the Message Handler at start of a transmission.


                       Module Instance                          Base Address                          Register Address
            can0                                        0xFFC00000                       0xFFC000A8

            can1                                        0xFFC01000                       0xFFC010A8


                  Offset: 0xA8
                  Access: RO

                                                                  Bit Fields

            31        30       29      28   27    26      25      24      23     22      21    20      19     18         17       16

       NewDat_       NewDa NewDa NewDa NewDa NewDa NewDa NewDa NewDa NewDa NewDa NewDa NewDa NewDa NewDa                       NewDat_
          31          t_30 t_29 t_28 t_27 t_26 t_25 t_24 t_23 t_22 t_21 t_20 t_19 t_18 t_17                                       16
        RO 0x0        RO        RO     RO    RO    RO      RO     RO      RO      RO      RO    RO      RO    RO       RO      RO 0x0
                     0x0       0x0    0x0   0x0   0x0     0x0    0x0     0x0     0x0     0x0   0x0     0x0   0x0      0x0

            15        14       13      12   11    10       9      8        7      6       5     4       3     2          1        0

       NewDat_       NewDa NewDa NewDa NewDa NewDa NewDa NewDa NewDa NewDa NewDa NewDa NewDa NewDa NewDa                      NewDat_0
          15          t_14 t_13 t_12 t_11 t_10      t_9   t_8   t_7   t_6   t_5   t_4   t_3   t_2   t_1
                                                                                                                               RO 0x0
        RO 0x0        RO        RO     RO    RO    RO      RO     RO      RO      RO      RO    RO      RO    RO       RO
                     0x0       0x0    0x0   0x0   0x0     0x0    0x0     0x0     0x0     0x0   0x0     0x0   0x0      0x0




Altera Corporation                                                                                                        CAN Controller

                                                                                                                      Send Feedback
<!-- p.26-115 (pdf 3298) -->
cv_5v4
2020.02.28                                                                                 MONDD      26-115

             MONDD Fields

             Bit            Name                        Description                        Access    Reset
             31    NewDat_31       New data bits for Message Objects 97 to 128. Array       RO        0x0
                                   index i corresponds to Message Object i+97.

                                   Value                    Description
                                   0x0     No new data has been written into the data
                                           portion of this Message Object by the
                                           Message Handler since last time this flag was
                                           cleared by the CPU.
                                   0x1     The Message Handler or the CPU has written
                                           new data into the data portion of this
                                           Message Object.

             30    NewDat_30       New data bits for Message Objects 97 to 128. Array       RO        0x0
                                   index i corresponds to Message Object i+97.

                                   Value                    Description
                                   0x0     No new data has been written into the data
                                           portion of this Message Object by the
                                           Message Handler since last time this flag was
                                           cleared by the CPU.
                                   0x1     The Message Handler or the CPU has written
                                           new data into the data portion of this
                                           Message Object.

             29    NewDat_29       New data bits for Message Objects 97 to 128. Array       RO        0x0
                                   index i corresponds to Message Object i+97.

                                   Value                    Description
                                   0x0     No new data has been written into the data
                                           portion of this Message Object by the
                                           Message Handler since last time this flag was
                                           cleared by the CPU.
                                   0x1     The Message Handler or the CPU has written
                                           new data into the data portion of this
                                           Message Object.




 CAN Controller                                                                              Altera Corporation

         Send Feedback
<!-- p.26-116 (pdf 3299) -->
                                                                                                           cv_5v4
   26-116         MONDD                                                                                 2020.02.28

            Bit              Name                        Description                        Access     Reset
          28         NewDat_28      New data bits for Message Objects 97 to 128. Array       RO         0x0
                                    index i corresponds to Message Object i+97.

                                    Value                    Description
                                    0x0     No new data has been written into the data
                                            portion of this Message Object by the
                                            Message Handler since last time this flag was
                                            cleared by the CPU.
                                    0x1     The Message Handler or the CPU has written
                                            new data into the data portion of this
                                            Message Object.

          27         NewDat_27      New data bits for Message Objects 97 to 128. Array       RO         0x0
                                    index i corresponds to Message Object i+97.

                                    Value                    Description
                                    0x0     No new data has been written into the data
                                            portion of this Message Object by the
                                            Message Handler since last time this flag was
                                            cleared by the CPU.
                                    0x1     The Message Handler or the CPU has written
                                            new data into the data portion of this
                                            Message Object.

          26         NewDat_26      New data bits for Message Objects 97 to 128. Array       RO         0x0
                                    index i corresponds to Message Object i+97.

                                    Value                    Description
                                    0x0     No new data has been written into the data
                                            portion of this Message Object by the
                                            Message Handler since last time this flag was
                                            cleared by the CPU.
                                    0x1     The Message Handler or the CPU has written
                                            new data into the data portion of this
                                            Message Object.




Altera Corporation                                                                                CAN Controller

                                                                                               Send Feedback
<!-- p.26-117 (pdf 3300) -->
cv_5v4
2020.02.28                                                                                MONDD      26-117

             Bit           Name                        Description                        Access    Reset
             25    NewDat_25      New data bits for Message Objects 97 to 128. Array       RO        0x0
                                  index i corresponds to Message Object i+97.

                                  Value                    Description
                                  0x0     No new data has been written into the data
                                          portion of this Message Object by the
                                          Message Handler since last time this flag was
                                          cleared by the CPU.
                                  0x1     The Message Handler or the CPU has written
                                          new data into the data portion of this
                                          Message Object.

             24    NewDat_24      New data bits for Message Objects 97 to 128. Array       RO        0x0
                                  index i corresponds to Message Object i+97.

                                  Value                    Description
                                  0x0     No new data has been written into the data
                                          portion of this Message Object by the
                                          Message Handler since last time this flag was
                                          cleared by the CPU.
                                  0x1     The Message Handler or the CPU has written
                                          new data into the data portion of this
                                          Message Object.

             23    NewDat_23      New data bits for Message Objects 97 to 128. Array       RO        0x0
                                  index i corresponds to Message Object i+97.

                                  Value                    Description
                                  0x0     No new data has been written into the data
                                          portion of this Message Object by the
                                          Message Handler since last time this flag was
                                          cleared by the CPU.
                                  0x1     The Message Handler or the CPU has written
                                          new data into the data portion of this
                                          Message Object.




 CAN Controller                                                                             Altera Corporation

         Send Feedback
<!-- p.26-118 (pdf 3301) -->
                                                                                                           cv_5v4
   26-118         MONDD                                                                                 2020.02.28

            Bit              Name                        Description                        Access     Reset
          22         NewDat_22      New data bits for Message Objects 97 to 128. Array       RO         0x0
                                    index i corresponds to Message Object i+97.

                                    Value                    Description
                                    0x0     No new data has been written into the data
                                            portion of this Message Object by the
                                            Message Handler since last time this flag was
                                            cleared by the CPU.
                                    0x1     The Message Handler or the CPU has written
                                            new data into the data portion of this
                                            Message Object.

          21         NewDat_21      New data bits for Message Objects 97 to 128. Array       RO         0x0
                                    index i corresponds to Message Object i+97.

                                    Value                    Description
                                    0x0     No new data has been written into the data
                                            portion of this Message Object by the
                                            Message Handler since last time this flag was
                                            cleared by the CPU.
                                    0x1     The Message Handler or the CPU has written
                                            new data into the data portion of this
                                            Message Object.

          20         NewDat_20      New data bits for Message Objects 97 to 128. Array       RO         0x0
                                    index i corresponds to Message Object i+97.

                                    Value                    Description
                                    0x0     No new data has been written into the data
                                            portion of this Message Object by the
                                            Message Handler since last time this flag was
                                            cleared by the CPU.
                                    0x1     The Message Handler or the CPU has written
                                            new data into the data portion of this
                                            Message Object.




Altera Corporation                                                                                CAN Controller

                                                                                               Send Feedback
<!-- p.26-119 (pdf 3302) -->
cv_5v4
2020.02.28                                                                                MONDD      26-119

             Bit           Name                        Description                        Access    Reset
             19    NewDat_19      New data bits for Message Objects 97 to 128. Array       RO        0x0
                                  index i corresponds to Message Object i+97.

                                  Value                    Description
                                  0x0     No new data has been written into the data
                                          portion of this Message Object by the
                                          Message Handler since last time this flag was
                                          cleared by the CPU.
                                  0x1     The Message Handler or the CPU has written
                                          new data into the data portion of this
                                          Message Object.

             18    NewDat_18      New data bits for Message Objects 97 to 128. Array       RO        0x0
                                  index i corresponds to Message Object i+97.

                                  Value                    Description
                                  0x0     No new data has been written into the data
                                          portion of this Message Object by the
                                          Message Handler since last time this flag was
                                          cleared by the CPU.
                                  0x1     The Message Handler or the CPU has written
                                          new data into the data portion of this
                                          Message Object.

             17    NewDat_17      New data bits for Message Objects 97 to 128. Array       RO        0x0
                                  index i corresponds to Message Object i+97.

                                  Value                    Description
                                  0x0     No new data has been written into the data
                                          portion of this Message Object by the
                                          Message Handler since last time this flag was
                                          cleared by the CPU.
                                  0x1     The Message Handler or the CPU has written
                                          new data into the data portion of this
                                          Message Object.




 CAN Controller                                                                             Altera Corporation

         Send Feedback
<!-- p.26-120 (pdf 3303) -->
                                                                                                           cv_5v4
   26-120         MONDD                                                                                 2020.02.28

            Bit              Name                        Description                        Access     Reset
          16         NewDat_16      New data bits for Message Objects 97 to 128. Array       RO         0x0
                                    index i corresponds to Message Object i+97.

                                    Value                    Description
                                    0x0     No new data has been written into the data
                                            portion of this Message Object by the
                                            Message Handler since last time this flag was
                                            cleared by the CPU.
                                    0x1     The Message Handler or the CPU has written
                                            new data into the data portion of this
                                            Message Object.

          15         NewDat_15      New data bits for Message Objects 97 to 128. Array       RO         0x0
                                    index i corresponds to Message Object i+97.

                                    Value                    Description
                                    0x0     No new data has been written into the data
                                            portion of this Message Object by the
                                            Message Handler since last time this flag was
                                            cleared by the CPU.
                                    0x1     The Message Handler or the CPU has written
                                            new data into the data portion of this
                                            Message Object.

          14         NewDat_14      New data bits for Message Objects 97 to 128. Array       RO         0x0
                                    index i corresponds to Message Object i+97.

                                    Value                    Description
                                    0x0     No new data has been written into the data
                                            portion of this Message Object by the
                                            Message Handler since last time this flag was
                                            cleared by the CPU.
                                    0x1     The Message Handler or the CPU has written
                                            new data into the data portion of this
                                            Message Object.




Altera Corporation                                                                                CAN Controller

                                                                                               Send Feedback
<!-- p.26-121 (pdf 3304) -->
cv_5v4
2020.02.28                                                                                MONDD      26-121

             Bit           Name                        Description                        Access    Reset
             13    NewDat_13      New data bits for Message Objects 97 to 128. Array       RO        0x0
                                  index i corresponds to Message Object i+97.

                                  Value                    Description
                                  0x0     No new data has been written into the data
                                          portion of this Message Object by the
                                          Message Handler since last time this flag was
                                          cleared by the CPU.
                                  0x1     The Message Handler or the CPU has written
                                          new data into the data portion of this
                                          Message Object.

             12    NewDat_12      New data bits for Message Objects 97 to 128. Array       RO        0x0
                                  index i corresponds to Message Object i+97.

                                  Value                    Description
                                  0x0     No new data has been written into the data
                                          portion of this Message Object by the
                                          Message Handler since last time this flag was
                                          cleared by the CPU.
                                  0x1     The Message Handler or the CPU has written
                                          new data into the data portion of this
                                          Message Object.

             11    NewDat_11      New data bits for Message Objects 97 to 128. Array       RO        0x0
                                  index i corresponds to Message Object i+97.

                                  Value                    Description
                                  0x0     No new data has been written into the data
                                          portion of this Message Object by the
                                          Message Handler since last time this flag was
                                          cleared by the CPU.
                                  0x1     The Message Handler or the CPU has written
                                          new data into the data portion of this
                                          Message Object.




 CAN Controller                                                                             Altera Corporation

         Send Feedback
<!-- p.26-122 (pdf 3305) -->
                                                                                                              cv_5v4
   26-122         MONDD                                                                                    2020.02.28

            Bit                 Name                        Description                        Access     Reset
          10         NewDat_10         New data bits for Message Objects 97 to 128. Array       RO         0x0
                                       index i corresponds to Message Object i+97.

                                       Value                    Description
                                       0x0     No new data has been written into the data
                                               portion of this Message Object by the
                                               Message Handler since last time this flag was
                                               cleared by the CPU.
                                       0x1     The Message Handler or the CPU has written
                                               new data into the data portion of this
                                               Message Object.

            9        NewDat_9          New data bits for Message Objects 97 to 128. Array       RO         0x0
                                       index i corresponds to Message Object i+97.

                                       Value                    Description
                                       0x0     No new data has been written into the data
                                               portion of this Message Object by the
                                               Message Handler since last time this flag was
                                               cleared by the CPU.
                                       0x1     The Message Handler or the CPU has written
                                               new data into the data portion of this
                                               Message Object.

            8        NewDat_8          New data bits for Message Objects 97 to 128. Array       RO         0x0
                                       index i corresponds to Message Object i+97.

                                       Value                    Description
                                       0x0     No new data has been written into the data
                                               portion of this Message Object by the
                                               Message Handler since last time this flag was
                                               cleared by the CPU.
                                       0x1     The Message Handler or the CPU has written
                                               new data into the data portion of this
                                               Message Object.




Altera Corporation                                                                                   CAN Controller

                                                                                                  Send Feedback
<!-- p.26-123 (pdf 3306) -->
cv_5v4
2020.02.28                                                                                   MONDD      26-123

             Bit              Name                        Description                        Access    Reset
             7     NewDat_7          New data bits for Message Objects 97 to 128. Array       RO        0x0
                                     index i corresponds to Message Object i+97.

                                     Value                    Description
                                     0x0     No new data has been written into the data
                                             portion of this Message Object by the
                                             Message Handler since last time this flag was
                                             cleared by the CPU.
                                     0x1     The Message Handler or the CPU has written
                                             new data into the data portion of this
                                             Message Object.

             6     NewDat_6          New data bits for Message Objects 97 to 128. Array       RO        0x0
                                     index i corresponds to Message Object i+97.

                                     Value                    Description
                                     0x0     No new data has been written into the data
                                             portion of this Message Object by the
                                             Message Handler since last time this flag was
                                             cleared by the CPU.
                                     0x1     The Message Handler or the CPU has written
                                             new data into the data portion of this
                                             Message Object.

             5     NewDat_5          New data bits for Message Objects 97 to 128. Array       RO        0x0
                                     index i corresponds to Message Object i+97.

                                     Value                    Description
                                     0x0     No new data has been written into the data
                                             portion of this Message Object by the
                                             Message Handler since last time this flag was
                                             cleared by the CPU.
                                     0x1     The Message Handler or the CPU has written
                                             new data into the data portion of this
                                             Message Object.




 CAN Controller                                                                                Altera Corporation

         Send Feedback
<!-- p.26-124 (pdf 3307) -->
                                                                                                              cv_5v4
   26-124         MONDD                                                                                    2020.02.28

            Bit                 Name                        Description                        Access     Reset
            4        NewDat_4          New data bits for Message Objects 97 to 128. Array       RO         0x0
                                       index i corresponds to Message Object i+97.

                                       Value                    Description
                                       0x0     No new data has been written into the data
                                               portion of this Message Object by the
                                               Message Handler since last time this flag was
                                               cleared by the CPU.
                                       0x1     The Message Handler or the CPU has written
                                               new data into the data portion of this
                                               Message Object.

            3        NewDat_3          New data bits for Message Objects 97 to 128. Array       RO         0x0
                                       index i corresponds to Message Object i+97.

                                       Value                    Description
                                       0x0     No new data has been written into the data
                                               portion of this Message Object by the
                                               Message Handler since last time this flag was
                                               cleared by the CPU.
                                       0x1     The Message Handler or the CPU has written
                                               new data into the data portion of this
                                               Message Object.

            2        NewDat_2          New data bits for Message Objects 97 to 128. Array       RO         0x0
                                       index i corresponds to Message Object i+97.

                                       Value                    Description
                                       0x0     No new data has been written into the data
                                               portion of this Message Object by the
                                               Message Handler since last time this flag was
                                               cleared by the CPU.
                                       0x1     The Message Handler or the CPU has written
                                               new data into the data portion of this
                                               Message Object.




Altera Corporation                                                                                   CAN Controller

                                                                                                  Send Feedback
<!-- p.26-125 (pdf 3308) -->
cv_5v4
2020.02.28                                                                                                  MOIPX      26-125

             Bit                  Name                                Description                          Access     Reset
             1       NewDat_1                    New data bits for Message Objects 97 to 128. Array          RO        0x0
                                                 index i corresponds to Message Object i+97.

                                                 Value                    Description
                                                 0x0     No new data has been written into the data
                                                         portion of this Message Object by the
                                                         Message Handler since last time this flag was
                                                         cleared by the CPU.
                                                 0x1     The Message Handler or the CPU has written
                                                         new data into the data portion of this
                                                         Message Object.

             0       NewDat_0                    New data bits for Message Objects 97 to 128. Array          RO        0x0
                                                 index i corresponds to Message Object i+97.

                                                 Value                    Description
                                                 0x0     No new data has been written into the data
                                                         portion of this Message Object by the
                                                         Message Handler since last time this flag was
                                                         cleared by the CPU.
                                                 0x1     The Message Handler or the CPU has written
                                                         new data into the data portion of this
                                                         Message Object.



             MOIPX
               Reading this register allows the CPU to quickly detect if any of the interrupt pending bits in each of the
               MOIPA, MOIPB, MOIPC, and MOIPD Interrupt Pending Registers are set.


                        Module Instance                      Base Address                        Register Address
             can0                                      0xFFC00000                   0xFFC000AC

             can1                                      0xFFC01000                   0xFFC010AC


                   Offset: 0xAC
                   Access: RO
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.




 CAN Controller                                                                                               Altera Corporation

         Send Feedback
<!-- p.26-126 (pdf 3309) -->
                                                                                                                              cv_5v4
   26-126         MOIPX                                                                                                    2020.02.28

                                                              Bit Fields

            31        30    29      28   27    26      25     24      23     22      21    20    19      18         17       16

                                                              Reserved

            15        14    13      12   11    10       9     8        7      6       5     4     3       2         1        0

      IntPndD_       IntPn IntPn IntPn IntPn IntPn IntPn IntPn IntPn IntPn IntPn IntPn IntPn IntPn IntPn                 IntPndA_
          3           dD_2 dD_1 dD_0 dC_3 dC_2 dC_1 dC_0 dB_3 dB_2 dB_1 dB_0 dA_3 dA_2 dA_1                                  0
        RO 0x0        RO    RO      RO    RO    RO      RO    RO      RO      RO      RO    RO    RO      RO      RO      RO 0x0
                     0x0   0x0     0x0   0x0   0x0     0x0   0x0     0x0     0x0     0x0   0x0   0x0     0x0     0x0



            MOIPX Fields

            Bit                  Name                                  Description                            Access      Reset
          15         IntPndD_3                 Each bit in this field is a logical OR of a byte of the         RO          0x0
                                               MOIPD register. Array index i corresponds to byte i
                                               of the MOIPD register.

                                               Value                       Description
                                               0x0     The Message Objects in the corresponding
                                                       byte of MOIPD are not the source of an
                                                       interrupt.
                                               0x1     One or more of the Message Objects in the
                                                       corresponding byte of MOIPD are the source
                                                       an interrupt.

          14         IntPndD_2                 Each bit in this field is a logical OR of a byte of the         RO          0x0
                                               MOIPD register. Array index i corresponds to byte i
                                               of the MOIPD register.

                                               Value                       Description
                                               0x0     The Message Objects in the corresponding
                                                       byte of MOIPD are not the source of an
                                                       interrupt.
                                               0x1     One or more of the Message Objects in the
                                                       corresponding byte of MOIPD are the source
                                                       an interrupt.




Altera Corporation                                                                                                   CAN Controller

                                                                                                                 Send Feedback
<!-- p.26-127 (pdf 3310) -->
cv_5v4
2020.02.28                                                                                  MOIPX      26-127

             Bit           Name                         Description                         Access    Reset
             13    IntPndD_1      Each bit in this field is a logical OR of a byte of the    RO        0x0
                                  MOIPD register. Array index i corresponds to byte i
                                  of the MOIPD register.

                                  Value                     Description
                                  0x0     The Message Objects in the corresponding
                                          byte of MOIPD are not the source of an
                                          interrupt.
                                  0x1     One or more of the Message Objects in the
                                          corresponding byte of MOIPD are the source
                                          an interrupt.

             12    IntPndD_0      Each bit in this field is a logical OR of a byte of the    RO        0x0
                                  MOIPD register. Array index i corresponds to byte i
                                  of the MOIPD register.

                                  Value                     Description
                                  0x0     The Message Objects in the corresponding
                                          byte of MOIPD are not the source of an
                                          interrupt.
                                  0x1     One or more of the Message Objects in the
                                          corresponding byte of MOIPD are the source
                                          an interrupt.

             11    IntPndC_3      Each bit in this field is a logical OR of a byte of the    RO        0x0
                                  MOIPC register. Array index i corresponds to byte i
                                  of the MOIPC register.

                                  Value                     Description
                                  0x0     The Message Objects in the corresponding
                                          byte of MOIPC are not the source of an
                                          interrupt.
                                  0x1     One or more of the Message Objects in the
                                          corresponding byte of MOIPC are the source
                                          an interrupt.




 CAN Controller                                                                               Altera Corporation

         Send Feedback
<!-- p.26-128 (pdf 3311) -->
                                                                                                             cv_5v4
   26-128         MOIPX                                                                                   2020.02.28

            Bit              Name                         Description                         Access     Reset
          10         IntPndC_2      Each bit in this field is a logical OR of a byte of the    RO         0x0
                                    MOIPC register. Array index i corresponds to byte i
                                    of the MOIPC register.

                                    Value                     Description
                                    0x0     The Message Objects in the corresponding
                                            byte of MOIPC are not the source of an
                                            interrupt.
                                    0x1     One or more of the Message Objects in the
                                            corresponding byte of MOIPC are the source
                                            an interrupt.

            9        IntPndC_1      Each bit in this field is a logical OR of a byte of the    RO         0x0
                                    MOIPC register. Array index i corresponds to byte i
                                    of the MOIPC register.

                                    Value                     Description
                                    0x0     The Message Objects in the corresponding
                                            byte of MOIPC are not the source of an
                                            interrupt.
                                    0x1     One or more of the Message Objects in the
                                            corresponding byte of MOIPC are the source
                                            an interrupt.

            8        IntPndC_0      Each bit in this field is a logical OR of a byte of the    RO         0x0
                                    MOIPC register. Array index i corresponds to byte i
                                    of the MOIPC register.

                                    Value                     Description
                                    0x0     The Message Objects in the corresponding
                                            byte of MOIPC are not the source of an
                                            interrupt.
                                    0x1     One or more of the Message Objects in the
                                            corresponding byte of MOIPC are the source
                                            an interrupt.




Altera Corporation                                                                                  CAN Controller

                                                                                                 Send Feedback
<!-- p.26-129 (pdf 3312) -->
cv_5v4
2020.02.28                                                                                  MOIPX      26-129

             Bit           Name                        Description                          Access    Reset
             7     IntPndB_3      Each bit in this field is a logical OR of a byte of the    RO        0x0
                                  MOIPB register. Array index i corresponds to byte i of
                                  the MOIPB register.

                                  Value                    Description
                                  0x0     The Message Objects in the corresponding
                                          byte of MOIPB are not the source of an
                                          interrupt.
                                  0x1     One or more of the Message Objects in the
                                          corresponding byte of MOIPB are the source
                                          an interrupt.

             6     IntPndB_2      Each bit in this field is a logical OR of a byte of the    RO        0x0
                                  MOIPB register. Array index i corresponds to byte i of
                                  the MOIPB register.

                                  Value                    Description
                                  0x0     The Message Objects in the corresponding
                                          byte of MOIPB are not the source of an
                                          interrupt.
                                  0x1     One or more of the Message Objects in the
                                          corresponding byte of MOIPB are the source
                                          an interrupt.

             5     IntPndB_1      Each bit in this field is a logical OR of a byte of the    RO        0x0
                                  MOIPB register. Array index i corresponds to byte i of
                                  the MOIPB register.

                                  Value                    Description
                                  0x0     The Message Objects in the corresponding
                                          byte of MOIPB are not the source of an
                                          interrupt.
                                  0x1     One or more of the Message Objects in the
                                          corresponding byte of MOIPB are the source
                                          an interrupt.




 CAN Controller                                                                               Altera Corporation

         Send Feedback
<!-- p.26-130 (pdf 3313) -->
                                                                                                             cv_5v4
   26-130         MOIPX                                                                                   2020.02.28

            Bit              Name                        Description                          Access     Reset
            4        IntPndB_0      Each bit in this field is a logical OR of a byte of the    RO         0x0
                                    MOIPB register. Array index i corresponds to byte i of
                                    the MOIPB register.

                                    Value                    Description
                                    0x0     The Message Objects in the corresponding
                                            byte of MOIPB are not the source of an
                                            interrupt.
                                    0x1     One or more of the Message Objects in the
                                            corresponding byte of MOIPB are the source
                                            an interrupt.

            3        IntPndA_3      Each bit in this field is a logical OR of a byte of the    RO         0x0
                                    MOIPA register. Array index i corresponds to byte i of
                                    the MOIPA register.

                                    Value                    Description
                                    0x0     The Message Objects in the corresponding
                                            byte of MOIPA are not the source of an
                                            interrupt.
                                    0x1     One or more of the Message Objects in the
                                            corresponding byte of MOIPA are the source
                                            an interrupt.

            2        IntPndA_2      Each bit in this field is a logical OR of a byte of the    RO         0x0
                                    MOIPA register. Array index i corresponds to byte i of
                                    the MOIPA register.

                                    Value                    Description
                                    0x0     The Message Objects in the corresponding
                                            byte of MOIPA are not the source of an
                                            interrupt.
                                    0x1     One or more of the Message Objects in the
                                            corresponding byte of MOIPA are the source
                                            an interrupt.




Altera Corporation                                                                                  CAN Controller

                                                                                                 Send Feedback
<!-- p.26-131 (pdf 3314) -->
cv_5v4
2020.02.28                                                                                                 MOIPA      26-131

             Bit                  Name                               Description                          Access     Reset
             1       IntPndA_1                 Each bit in this field is a logical OR of a byte of the      RO        0x0
                                               MOIPA register. Array index i corresponds to byte i of
                                               the MOIPA register.

                                                Value                   Description
                                                0x0     The Message Objects in the corresponding
                                                        byte of MOIPA are not the source of an
                                                        interrupt.
                                                0x1     One or more of the Message Objects in the
                                                        corresponding byte of MOIPA are the source
                                                        an interrupt.

             0       IntPndA_0                 Each bit in this field is a logical OR of a byte of the      RO        0x0
                                               MOIPA register. Array index i corresponds to byte i of
                                               the MOIPA register.

                                                Value                   Description
                                                0x0     The Message Objects in the corresponding
                                                        byte of MOIPA are not the source of an
                                                        interrupt.
                                                0x1     One or more of the Message Objects in the
                                                        corresponding byte of MOIPA are the source
                                                        an interrupt.



             MOIPA
               Interrupt pending bits for Message Objects 1 to 32. By reading the IntPnd bits, the CPU can check for
               which Message Object an interrupt is pending. The IntPnd bit of a specific Message Object can be set/reset
               by the CPU via the IFx Message Interface Registers or set by the Message Handler after reception or after a
               successful transmission of a frame. This will also affect the valid of IntID in the Interrupt Register.


                        Module Instance                     Base Address                        Register Address
             can0                                     0xFFC00000                   0xFFC000B0

             can1                                     0xFFC01000                   0xFFC010B0


                   Offset: 0xB0
                   Access: RO




 CAN Controller                                                                                              Altera Corporation

         Send Feedback
<!-- p.26-132 (pdf 3315) -->
                                                                                                                            cv_5v4
   26-132         MOIPA                                                                                                  2020.02.28

                                                              Bit Fields

            31        30    29      28   27    26      25    24       23     22      21    20    19    18         17       16

       IntPnd_       IntPn IntPn IntPn IntPn IntPn IntPn IntPn IntPn IntPn IntPn IntPn IntPn IntPn IntPn                IntPnd_
          31          d_30 d_29 d_28 d_27 d_26 d_25 d_24 d_23 d_22 d_21 d_20 d_19 d_18 d_17                                16
        RO 0x0        RO    RO      RO    RO    RO      RO    RO      RO      RO      RO    RO    RO    RO      RO      RO 0x0
                     0x0   0x0     0x0   0x0   0x0     0x0   0x0     0x0     0x0     0x0   0x0   0x0   0x0     0x0

            15        14    13      12   11    10       9     8        7      6       5     4     3     2         1        0

       IntPnd_       IntPn IntPn IntPn IntPn IntPn IntPn IntPn IntPn IntPn IntPn IntPn IntPn IntPn IntPn               IntPnd_0
          15          d_14 d_13 d_12 d_11 d_10      d_9   d_8   d_7   d_6   d_5   d_4   d_3   d_2   d_1
                                                                                                                        RO 0x0
        RO 0x0        RO    RO      RO    RO    RO      RO    RO      RO      RO      RO    RO    RO    RO      RO
                     0x0   0x0     0x0   0x0   0x0     0x0   0x0     0x0     0x0     0x0   0x0   0x0   0x0     0x0



            MOIPA Fields

            Bit                  Name                                  Description                          Access      Reset
          31         IntPnd_31                 Interrupt pending bits for Message Objects 1 to 32.           RO          0x0
                                               Array index i corresponds to Message Object i+1.

                                               Value                       Description
                                               0x0     The Message Object is not the source of an
                                                       interrupt.
                                               0x1     The Message Object is the source of an
                                                       interrupt.

          30         IntPnd_30                 Interrupt pending bits for Message Objects 1 to 32.           RO          0x0
                                               Array index i corresponds to Message Object i+1.

                                               Value                       Description
                                               0x0     The Message Object is not the source of an
                                                       interrupt.
                                               0x1     The Message Object is the source of an
                                                       interrupt.

          29         IntPnd_29                 Interrupt pending bits for Message Objects 1 to 32.           RO          0x0
                                               Array index i corresponds to Message Object i+1.

                                               Value                       Description
                                               0x0     The Message Object is not the source of an
                                                       interrupt.
                                               0x1     The Message Object is the source of an
                                                       interrupt.




Altera Corporation                                                                                                 CAN Controller

                                                                                                               Send Feedback
<!-- p.26-133 (pdf 3316) -->
cv_5v4
2020.02.28                                                                              MOIPA      26-133

             Bit           Name                        Description                      Access    Reset
             28    IntPnd_28      Interrupt pending bits for Message Objects 1 to 32.    RO        0x0
                                  Array index i corresponds to Message Object i+1.

                                  Value                    Description
                                  0x0     The Message Object is not the source of an
                                          interrupt.
                                  0x1     The Message Object is the source of an
                                          interrupt.

             27    IntPnd_27      Interrupt pending bits for Message Objects 1 to 32.    RO        0x0
                                  Array index i corresponds to Message Object i+1.

                                  Value                    Description
                                  0x0     The Message Object is not the source of an
                                          interrupt.
                                  0x1     The Message Object is the source of an
                                          interrupt.

             26    IntPnd_26      Interrupt pending bits for Message Objects 1 to 32.    RO        0x0
                                  Array index i corresponds to Message Object i+1.

                                  Value                    Description
                                  0x0     The Message Object is not the source of an
                                          interrupt.
                                  0x1     The Message Object is the source of an
                                          interrupt.

             25    IntPnd_25      Interrupt pending bits for Message Objects 1 to 32.    RO        0x0
                                  Array index i corresponds to Message Object i+1.

                                  Value                    Description
                                  0x0     The Message Object is not the source of an
                                          interrupt.
                                  0x1     The Message Object is the source of an
                                          interrupt.




 CAN Controller                                                                           Altera Corporation

         Send Feedback
<!-- p.26-134 (pdf 3317) -->
                                                                                                         cv_5v4
   26-134         MOIPA                                                                               2020.02.28

            Bit              Name                        Description                      Access     Reset
          24         IntPnd_24      Interrupt pending bits for Message Objects 1 to 32.    RO         0x0
                                    Array index i corresponds to Message Object i+1.

                                    Value                    Description
                                    0x0     The Message Object is not the source of an
                                            interrupt.
                                    0x1     The Message Object is the source of an
                                            interrupt.

          23         IntPnd_23      Interrupt pending bits for Message Objects 1 to 32.    RO         0x0
                                    Array index i corresponds to Message Object i+1.

                                    Value                    Description
                                    0x0     The Message Object is not the source of an
                                            interrupt.
                                    0x1     The Message Object is the source of an
                                            interrupt.

          22         IntPnd_22      Interrupt pending bits for Message Objects 1 to 32.    RO         0x0
                                    Array index i corresponds to Message Object i+1.

                                    Value                    Description
                                    0x0     The Message Object is not the source of an
                                            interrupt.
                                    0x1     The Message Object is the source of an
                                            interrupt.

          21         IntPnd_21      Interrupt pending bits for Message Objects 1 to 32.    RO         0x0
                                    Array index i corresponds to Message Object i+1.

                                    Value                    Description
                                    0x0     The Message Object is not the source of an
                                            interrupt.
                                    0x1     The Message Object is the source of an
                                            interrupt.




Altera Corporation                                                                              CAN Controller

                                                                                             Send Feedback
<!-- p.26-135 (pdf 3318) -->
cv_5v4
2020.02.28                                                                              MOIPA      26-135

             Bit           Name                        Description                      Access    Reset
             20    IntPnd_20      Interrupt pending bits for Message Objects 1 to 32.    RO        0x0
                                  Array index i corresponds to Message Object i+1.

                                  Value                    Description
                                  0x0     The Message Object is not the source of an
                                          interrupt.
                                  0x1     The Message Object is the source of an
                                          interrupt.

             19    IntPnd_19      Interrupt pending bits for Message Objects 1 to 32.    RO        0x0
                                  Array index i corresponds to Message Object i+1.

                                  Value                    Description
                                  0x0     The Message Object is not the source of an
                                          interrupt.
                                  0x1     The Message Object is the source of an
                                          interrupt.

             18    IntPnd_18      Interrupt pending bits for Message Objects 1 to 32.    RO        0x0
                                  Array index i corresponds to Message Object i+1.

                                  Value                    Description
                                  0x0     The Message Object is not the source of an
                                          interrupt.
                                  0x1     The Message Object is the source of an
                                          interrupt.

             17    IntPnd_17      Interrupt pending bits for Message Objects 1 to 32.    RO        0x0
                                  Array index i corresponds to Message Object i+1.

                                  Value                    Description
                                  0x0     The Message Object is not the source of an
                                          interrupt.
                                  0x1     The Message Object is the source of an
                                          interrupt.




 CAN Controller                                                                           Altera Corporation

         Send Feedback
<!-- p.26-136 (pdf 3319) -->
                                                                                                         cv_5v4
   26-136         MOIPA                                                                               2020.02.28

            Bit              Name                        Description                      Access     Reset
          16         IntPnd_16      Interrupt pending bits for Message Objects 1 to 32.    RO         0x0
                                    Array index i corresponds to Message Object i+1.

                                    Value                    Description
                                    0x0     The Message Object is not the source of an
                                            interrupt.
                                    0x1     The Message Object is the source of an
                                            interrupt.

          15         IntPnd_15      Interrupt pending bits for Message Objects 1 to 32.    RO         0x0
                                    Array index i corresponds to Message Object i+1.

                                    Value                    Description
                                    0x0     The Message Object is not the source of an
                                            interrupt.
                                    0x1     The Message Object is the source of an
                                            interrupt.

          14         IntPnd_14      Interrupt pending bits for Message Objects 1 to 32.    RO         0x0
                                    Array index i corresponds to Message Object i+1.

                                    Value                    Description
                                    0x0     The Message Object is not the source of an
                                            interrupt.
                                    0x1     The Message Object is the source of an
                                            interrupt.

          13         IntPnd_13      Interrupt pending bits for Message Objects 1 to 32.    RO         0x0
                                    Array index i corresponds to Message Object i+1.

                                    Value                    Description
                                    0x0     The Message Object is not the source of an
                                            interrupt.
                                    0x1     The Message Object is the source of an
                                            interrupt.




Altera Corporation                                                                              CAN Controller

                                                                                             Send Feedback
<!-- p.26-137 (pdf 3320) -->
cv_5v4
2020.02.28                                                                                 MOIPA      26-137

             Bit              Name                        Description                      Access    Reset
             12    IntPnd_12         Interrupt pending bits for Message Objects 1 to 32.    RO        0x0
                                     Array index i corresponds to Message Object i+1.

                                     Value                    Description
                                     0x0     The Message Object is not the source of an
                                             interrupt.
                                     0x1     The Message Object is the source of an
                                             interrupt.

             11    IntPnd_11         Interrupt pending bits for Message Objects 1 to 32.    RO        0x0
                                     Array index i corresponds to Message Object i+1.

                                     Value                    Description
                                     0x0     The Message Object is not the source of an
                                             interrupt.
                                     0x1     The Message Object is the source of an
                                             interrupt.

             10    IntPnd_10         Interrupt pending bits for Message Objects 1 to 32.    RO        0x0
                                     Array index i corresponds to Message Object i+1.

                                     Value                    Description
                                     0x0     The Message Object is not the source of an
                                             interrupt.
                                     0x1     The Message Object is the source of an
                                             interrupt.

             9     IntPnd_9          Interrupt pending bits for Message Objects 1 to 32.    RO        0x0
                                     Array index i corresponds to Message Object i+1.

                                     Value                    Description
                                     0x0     The Message Object is not the source of an
                                             interrupt.
                                     0x1     The Message Object is the source of an
                                             interrupt.




 CAN Controller                                                                              Altera Corporation

         Send Feedback
<!-- p.26-138 (pdf 3321) -->
                                                                                                            cv_5v4
   26-138         MOIPA                                                                                  2020.02.28

            Bit                 Name                        Description                      Access     Reset
            8        IntPnd_8          Interrupt pending bits for Message Objects 1 to 32.    RO         0x0
                                       Array index i corresponds to Message Object i+1.

                                       Value                    Description
                                       0x0     The Message Object is not the source of an
                                               interrupt.
                                       0x1     The Message Object is the source of an
                                               interrupt.

            7        IntPnd_7          Interrupt pending bits for Message Objects 1 to 32.    RO         0x0
                                       Array index i corresponds to Message Object i+1.

                                       Value                    Description
                                       0x0     The Message Object is not the source of an
                                               interrupt.
                                       0x1     The Message Object is the source of an
                                               interrupt.

            6        IntPnd_6          Interrupt pending bits for Message Objects 1 to 32.    RO         0x0
                                       Array index i corresponds to Message Object i+1.

                                       Value                    Description
                                       0x0     The Message Object is not the source of an
                                               interrupt.
                                       0x1     The Message Object is the source of an
                                               interrupt.

            5        IntPnd_5          Interrupt pending bits for Message Objects 1 to 32.    RO         0x0
                                       Array index i corresponds to Message Object i+1.

                                       Value                    Description
                                       0x0     The Message Object is not the source of an
                                               interrupt.
                                       0x1     The Message Object is the source of an
                                               interrupt.




Altera Corporation                                                                                 CAN Controller

                                                                                                Send Feedback
<!-- p.26-139 (pdf 3322) -->
cv_5v4
2020.02.28                                                                                 MOIPA      26-139

             Bit              Name                        Description                      Access    Reset
             4     IntPnd_4          Interrupt pending bits for Message Objects 1 to 32.    RO        0x0
                                     Array index i corresponds to Message Object i+1.

                                     Value                    Description
                                     0x0     The Message Object is not the source of an
                                             interrupt.
                                     0x1     The Message Object is the source of an
                                             interrupt.

             3     IntPnd_3          Interrupt pending bits for Message Objects 1 to 32.    RO        0x0
                                     Array index i corresponds to Message Object i+1.

                                     Value                    Description
                                     0x0     The Message Object is not the source of an
                                             interrupt.
                                     0x1     The Message Object is the source of an
                                             interrupt.

             2     IntPnd_2          Interrupt pending bits for Message Objects 1 to 32.    RO        0x0
                                     Array index i corresponds to Message Object i+1.

                                     Value                    Description
                                     0x0     The Message Object is not the source of an
                                             interrupt.
                                     0x1     The Message Object is the source of an
                                             interrupt.

             1     IntPnd_1          Interrupt pending bits for Message Objects 1 to 32.    RO        0x0
                                     Array index i corresponds to Message Object i+1.

                                     Value                    Description
                                     0x0     The Message Object is not the source of an
                                             interrupt.
                                     0x1     The Message Object is the source of an
                                             interrupt.




 CAN Controller                                                                              Altera Corporation

         Send Feedback
<!-- p.26-140 (pdf 3323) -->
                                                                                                                                   cv_5v4
   26-140         MOIPB                                                                                                         2020.02.28

            Bit                     Name                                   Description                             Access      Reset
            0        IntPnd_0                     Interrupt pending bits for Message Objects 1 to 32.               RO          0x0
                                                  Array index i corresponds to Message Object i+1.

                                                  Value                        Description
                                                  0x0     The Message Object is not the source of an
                                                          interrupt.
                                                  0x1     The Message Object is the source of an
                                                          interrupt.



            MOIPB
              Interrupt pending bits for Message Objects 33 to 64. By reading the IntPnd bits, the CPU can check for
              which Message Object an interrupt is pending. The IntPnd bit of a specific Message Object can be set/reset
              by the CPU via the IFx Message Interface Registers or set by the Message Handler after reception or after a
              successful transmission of a frame. This will also affect the valid of IntID in the Interrupt Register.


                       Module Instance                          Base Address                          Register Address
            can0                                        0xFFC00000                       0xFFC000B4

            can1                                        0xFFC01000                       0xFFC010B4


                  Offset: 0xB4
                  Access: RO

                                                                  Bit Fields

            31        30       29      28   27    26      25      24      23     22      21    20      19     18         17       16

       IntPnd_       IntPn IntPn IntPn IntPn IntPn IntPn IntPn IntPn IntPn IntPn IntPn IntPn IntPn IntPn                       IntPnd_
          31          d_30 d_29 d_28 d_27 d_26 d_25 d_24 d_23 d_22 d_21 d_20 d_19 d_18 d_17                                       16
        RO 0x0        RO        RO     RO    RO    RO      RO     RO      RO      RO      RO    RO      RO    RO       RO      RO 0x0
                     0x0       0x0    0x0   0x0   0x0     0x0    0x0     0x0     0x0     0x0   0x0     0x0   0x0      0x0

            15        14       13      12   11    10       9      8        7      6       5     4       3     2          1        0

       IntPnd_       IntPn IntPn IntPn IntPn IntPn IntPn IntPn IntPn IntPn IntPn IntPn IntPn IntPn IntPn                      IntPnd_0
          15          d_14 d_13 d_12 d_11 d_10      d_9   d_8   d_7   d_6   d_5   d_4   d_3   d_2   d_1
                                                                                                                               RO 0x0
        RO 0x0        RO        RO     RO    RO    RO      RO     RO      RO      RO      RO    RO      RO    RO       RO
                     0x0       0x0    0x0   0x0   0x0     0x0    0x0     0x0     0x0     0x0   0x0     0x0   0x0      0x0




Altera Corporation                                                                                                        CAN Controller

                                                                                                                      Send Feedback
<!-- p.26-141 (pdf 3324) -->
cv_5v4
2020.02.28                                                                                MOIPB      26-141

             MOIPB Fields

             Bit            Name                        Description                       Access    Reset
             31    IntPnd_31       Interrupt pending bits for Message Objects 33 to 64.    RO        0x0
                                   Array index i corresponds to Message Object i+33.

                                   Value                    Description
                                   0x0     The Message Object is not the source of an
                                           interrupt.
                                   0x1     The Message Object is the source of an
                                           interrupt.

             30    IntPnd_30       Interrupt pending bits for Message Objects 33 to 64.    RO        0x0
                                   Array index i corresponds to Message Object i+33.

                                   Value                    Description
                                   0x0     The Message Object is not the source of an
                                           interrupt.
                                   0x1     The Message Object is the source of an
                                           interrupt.

             29    IntPnd_29       Interrupt pending bits for Message Objects 33 to 64.    RO        0x0
                                   Array index i corresponds to Message Object i+33.

                                   Value                    Description
                                   0x0     The Message Object is not the source of an
                                           interrupt.
                                   0x1     The Message Object is the source of an
                                           interrupt.

             28    IntPnd_28       Interrupt pending bits for Message Objects 33 to 64.    RO        0x0
                                   Array index i corresponds to Message Object i+33.

                                   Value                    Description
                                   0x0     The Message Object is not the source of an
                                           interrupt.
                                   0x1     The Message Object is the source of an
                                           interrupt.




 CAN Controller                                                                             Altera Corporation

         Send Feedback
<!-- p.26-142 (pdf 3325) -->
                                                                                                          cv_5v4
   26-142         MOIPB                                                                                2020.02.28

            Bit              Name                        Description                       Access     Reset
          27         IntPnd_27      Interrupt pending bits for Message Objects 33 to 64.    RO         0x0
                                    Array index i corresponds to Message Object i+33.

                                    Value                    Description
                                    0x0     The Message Object is not the source of an
                                            interrupt.
                                    0x1     The Message Object is the source of an
                                            interrupt.

          26         IntPnd_26      Interrupt pending bits for Message Objects 33 to 64.    RO         0x0
                                    Array index i corresponds to Message Object i+33.

                                    Value                    Description
                                    0x0     The Message Object is not the source of an
                                            interrupt.
                                    0x1     The Message Object is the source of an
                                            interrupt.

          25         IntPnd_25      Interrupt pending bits for Message Objects 33 to 64.    RO         0x0
                                    Array index i corresponds to Message Object i+33.

                                    Value                    Description
                                    0x0     The Message Object is not the source of an
                                            interrupt.
                                    0x1     The Message Object is the source of an
                                            interrupt.

          24         IntPnd_24      Interrupt pending bits for Message Objects 33 to 64.    RO         0x0
                                    Array index i corresponds to Message Object i+33.

                                    Value                    Description
                                    0x0     The Message Object is not the source of an
                                            interrupt.
                                    0x1     The Message Object is the source of an
                                            interrupt.




Altera Corporation                                                                               CAN Controller

                                                                                              Send Feedback
<!-- p.26-143 (pdf 3326) -->
cv_5v4
2020.02.28                                                                               MOIPB      26-143

             Bit           Name                        Description                       Access    Reset
             23    IntPnd_23      Interrupt pending bits for Message Objects 33 to 64.    RO        0x0
                                  Array index i corresponds to Message Object i+33.

                                  Value                    Description
                                  0x0     The Message Object is not the source of an
                                          interrupt.
                                  0x1     The Message Object is the source of an
                                          interrupt.

             22    IntPnd_22      Interrupt pending bits for Message Objects 33 to 64.    RO        0x0
                                  Array index i corresponds to Message Object i+33.

                                  Value                    Description
                                  0x0     The Message Object is not the source of an
                                          interrupt.
                                  0x1     The Message Object is the source of an
                                          interrupt.

             21    IntPnd_21      Interrupt pending bits for Message Objects 33 to 64.    RO        0x0
                                  Array index i corresponds to Message Object i+33.

                                  Value                    Description
                                  0x0     The Message Object is not the source of an
                                          interrupt.
                                  0x1     The Message Object is the source of an
                                          interrupt.

             20    IntPnd_20      Interrupt pending bits for Message Objects 33 to 64.    RO        0x0
                                  Array index i corresponds to Message Object i+33.

                                  Value                    Description
                                  0x0     The Message Object is not the source of an
                                          interrupt.
                                  0x1     The Message Object is the source of an
                                          interrupt.




 CAN Controller                                                                            Altera Corporation

         Send Feedback
<!-- p.26-144 (pdf 3327) -->
                                                                                                          cv_5v4
   26-144         MOIPB                                                                                2020.02.28

            Bit              Name                        Description                       Access     Reset
          19         IntPnd_19      Interrupt pending bits for Message Objects 33 to 64.    RO         0x0
                                    Array index i corresponds to Message Object i+33.

                                    Value                    Description
                                    0x0     The Message Object is not the source of an
                                            interrupt.
                                    0x1     The Message Object is the source of an
                                            interrupt.

          18         IntPnd_18      Interrupt pending bits for Message Objects 33 to 64.    RO         0x0
                                    Array index i corresponds to Message Object i+33.

                                    Value                    Description
                                    0x0     The Message Object is not the source of an
                                            interrupt.
                                    0x1     The Message Object is the source of an
                                            interrupt.

          17         IntPnd_17      Interrupt pending bits for Message Objects 33 to 64.    RO         0x0
                                    Array index i corresponds to Message Object i+33.

                                    Value                    Description
                                    0x0     The Message Object is not the source of an
                                            interrupt.
                                    0x1     The Message Object is the source of an
                                            interrupt.

          16         IntPnd_16      Interrupt pending bits for Message Objects 33 to 64.    RO         0x0
                                    Array index i corresponds to Message Object i+33.

                                    Value                    Description
                                    0x0     The Message Object is not the source of an
                                            interrupt.
                                    0x1     The Message Object is the source of an
                                            interrupt.




Altera Corporation                                                                               CAN Controller

                                                                                              Send Feedback
<!-- p.26-145 (pdf 3328) -->
cv_5v4
2020.02.28                                                                               MOIPB      26-145

             Bit           Name                        Description                       Access    Reset
             15    IntPnd_15      Interrupt pending bits for Message Objects 33 to 64.    RO        0x0
                                  Array index i corresponds to Message Object i+33.

                                  Value                    Description
                                  0x0     The Message Object is not the source of an
                                          interrupt.
                                  0x1     The Message Object is the source of an
                                          interrupt.

             14    IntPnd_14      Interrupt pending bits for Message Objects 33 to 64.    RO        0x0
                                  Array index i corresponds to Message Object i+33.

                                  Value                    Description
                                  0x0     The Message Object is not the source of an
                                          interrupt.
                                  0x1     The Message Object is the source of an
                                          interrupt.

             13    IntPnd_13      Interrupt pending bits for Message Objects 33 to 64.    RO        0x0
                                  Array index i corresponds to Message Object i+33.

                                  Value                    Description
                                  0x0     The Message Object is not the source of an
                                          interrupt.
                                  0x1     The Message Object is the source of an
                                          interrupt.

             12    IntPnd_12      Interrupt pending bits for Message Objects 33 to 64.    RO        0x0
                                  Array index i corresponds to Message Object i+33.

                                  Value                    Description
                                  0x0     The Message Object is not the source of an
                                          interrupt.
                                  0x1     The Message Object is the source of an
                                          interrupt.




 CAN Controller                                                                            Altera Corporation

         Send Feedback
<!-- p.26-146 (pdf 3329) -->
                                                                                                             cv_5v4
   26-146         MOIPB                                                                                   2020.02.28

            Bit                 Name                        Description                       Access     Reset
          11         IntPnd_11         Interrupt pending bits for Message Objects 33 to 64.    RO         0x0
                                       Array index i corresponds to Message Object i+33.

                                       Value                    Description
                                       0x0     The Message Object is not the source of an
                                               interrupt.
                                       0x1     The Message Object is the source of an
                                               interrupt.

          10         IntPnd_10         Interrupt pending bits for Message Objects 33 to 64.    RO         0x0
                                       Array index i corresponds to Message Object i+33.

                                       Value                    Description
                                       0x0     The Message Object is not the source of an
                                               interrupt.
                                       0x1     The Message Object is the source of an
                                               interrupt.

            9        IntPnd_9          Interrupt pending bits for Message Objects 33 to 64.    RO         0x0
                                       Array index i corresponds to Message Object i+33.

                                       Value                    Description
                                       0x0     The Message Object is not the source of an
                                               interrupt.
                                       0x1     The Message Object is the source of an
                                               interrupt.

            8        IntPnd_8          Interrupt pending bits for Message Objects 33 to 64.    RO         0x0
                                       Array index i corresponds to Message Object i+33.

                                       Value                    Description
                                       0x0     The Message Object is not the source of an
                                               interrupt.
                                       0x1     The Message Object is the source of an
                                               interrupt.




Altera Corporation                                                                                  CAN Controller

                                                                                                 Send Feedback
<!-- p.26-147 (pdf 3330) -->
cv_5v4
2020.02.28                                                                                  MOIPB      26-147

             Bit              Name                        Description                       Access    Reset
             7     IntPnd_7          Interrupt pending bits for Message Objects 33 to 64.    RO        0x0
                                     Array index i corresponds to Message Object i+33.

                                     Value                    Description
                                     0x0     The Message Object is not the source of an
                                             interrupt.
                                     0x1     The Message Object is the source of an
                                             interrupt.

             6     IntPnd_6          Interrupt pending bits for Message Objects 33 to 64.    RO        0x0
                                     Array index i corresponds to Message Object i+33.

                                     Value                    Description
                                     0x0     The Message Object is not the source of an
                                             interrupt.
                                     0x1     The Message Object is the source of an
                                             interrupt.

             5     IntPnd_5          Interrupt pending bits for Message Objects 33 to 64.    RO        0x0
                                     Array index i corresponds to Message Object i+33.

                                     Value                    Description
                                     0x0     The Message Object is not the source of an
                                             interrupt.
                                     0x1     The Message Object is the source of an
                                             interrupt.

             4     IntPnd_4          Interrupt pending bits for Message Objects 33 to 64.    RO        0x0
                                     Array index i corresponds to Message Object i+33.

                                     Value                    Description
                                     0x0     The Message Object is not the source of an
                                             interrupt.
                                     0x1     The Message Object is the source of an
                                             interrupt.




 CAN Controller                                                                               Altera Corporation

         Send Feedback
<!-- p.26-148 (pdf 3331) -->
                                                                                                                      cv_5v4
   26-148         MOIPC                                                                                            2020.02.28

            Bit                 Name                                Description                       Access      Reset
            3        IntPnd_3                 Interrupt pending bits for Message Objects 33 to 64.      RO         0x0
                                              Array index i corresponds to Message Object i+33.

                                               Value                    Description
                                               0x0     The Message Object is not the source of an
                                                       interrupt.
                                               0x1     The Message Object is the source of an
                                                       interrupt.

            2        IntPnd_2                 Interrupt pending bits for Message Objects 33 to 64.      RO         0x0
                                              Array index i corresponds to Message Object i+33.

                                               Value                    Description
                                               0x0     The Message Object is not the source of an
                                                       interrupt.
                                               0x1     The Message Object is the source of an
                                                       interrupt.

            1        IntPnd_1                 Interrupt pending bits for Message Objects 33 to 64.      RO         0x0
                                              Array index i corresponds to Message Object i+33.

                                               Value                    Description
                                               0x0     The Message Object is not the source of an
                                                       interrupt.
                                               0x1     The Message Object is the source of an
                                                       interrupt.

            0        IntPnd_0                 Interrupt pending bits for Message Objects 33 to 64.      RO         0x0
                                              Array index i corresponds to Message Object i+33.

                                               Value                    Description
                                               0x0     The Message Object is not the source of an
                                                       interrupt.
                                               0x1     The Message Object is the source of an
                                                       interrupt.



            MOIPC
              Interrupt pending bits for Message Objects 65 to 96. By reading the IntPnd bits, the CPU can check for
              which Message Object an interrupt is pending. The IntPnd bit of a specific Message Object can be set/reset
              by the CPU via the IFx Message Interface Registers or set by the Message Handler after reception or after a
              successful transmission of a frame. This will also affect the valid of IntID in the Interrupt Register.




Altera Corporation                                                                                           CAN Controller

                                                                                                          Send Feedback
<!-- p.26-149 (pdf 3332) -->
cv_5v4
2020.02.28                                                                                                          MOIPC       26-149

                        Module Instance                          Base Address                          Register Address
             can0                                        0xFFC00000                       0xFFC000B8

             can1                                        0xFFC01000                       0xFFC010B8


                   Offset: 0xB8
                   Access: RO

                                                                   Bit Fields

             31        30       29      28   27    26      25      24      23     22      21    20      19     18         17      16

       IntPnd_       IntPn IntPn IntPn IntPn IntPn IntPn IntPn IntPn IntPn IntPn IntPn IntPn IntPn IntPn                       IntPnd_
          31          d_30 d_29 d_28 d_27 d_26 d_25 d_24 d_23 d_22 d_21 d_20 d_19 d_18 d_17                                       16
        RO 0x0         RO        RO     RO    RO    RO      RO     RO      RO      RO      RO    RO      RO    RO       RO     RO 0x0
                      0x0       0x0    0x0   0x0   0x0     0x0    0x0     0x0     0x0     0x0   0x0     0x0   0x0      0x0

             15        14       13      12   11    10       9      8        7      6       5     4       3     2          1       0

       IntPnd_       IntPn IntPn IntPn IntPn IntPn IntPn IntPn IntPn IntPn IntPn IntPn IntPn IntPn IntPn                       IntPnd_0
          15          d_14 d_13 d_12 d_11 d_10      d_9   d_8   d_7   d_6   d_5   d_4   d_3   d_2   d_1
                                                                                                                                RO 0x0
        RO 0x0         RO        RO     RO    RO    RO      RO     RO      RO      RO      RO    RO      RO    RO       RO
                      0x0       0x0    0x0   0x0   0x0     0x0    0x0     0x0     0x0     0x0   0x0     0x0   0x0      0x0



             MOIPC Fields

             Bit                     Name                                   Description                             Access     Reset
             31      IntPnd_31                     Interrupt pending bits for Message Objects 65 to 96.              RO          0x0
                                                   Array index i corresponds to Message Object i+65.

                                                   Value                        Description
                                                   0x0     The Message Object is not the source of an
                                                           interrupt.
                                                   0x1     The Message Object is the source of an
                                                           interrupt.

             30      IntPnd_30                     Interrupt pending bits for Message Objects 65 to 96.              RO          0x0
                                                   Array index i corresponds to Message Object i+65.

                                                   Value                        Description
                                                   0x0     The Message Object is not the source of an
                                                           interrupt.
                                                   0x1     The Message Object is the source of an
                                                           interrupt.




 CAN Controller                                                                                                       Altera Corporation

         Send Feedback
<!-- p.26-150 (pdf 3333) -->
                                                                                                          cv_5v4
   26-150         MOIPC                                                                                2020.02.28

            Bit              Name                        Description                       Access     Reset
          29         IntPnd_29      Interrupt pending bits for Message Objects 65 to 96.    RO         0x0
                                    Array index i corresponds to Message Object i+65.

                                    Value                    Description
                                    0x0     The Message Object is not the source of an
                                            interrupt.
                                    0x1     The Message Object is the source of an
                                            interrupt.

          28         IntPnd_28      Interrupt pending bits for Message Objects 65 to 96.    RO         0x0
                                    Array index i corresponds to Message Object i+65.

                                    Value                    Description
                                    0x0     The Message Object is not the source of an
                                            interrupt.
                                    0x1     The Message Object is the source of an
                                            interrupt.

          27         IntPnd_27      Interrupt pending bits for Message Objects 65 to 96.    RO         0x0
                                    Array index i corresponds to Message Object i+65.

                                    Value                    Description
                                    0x0     The Message Object is not the source of an
                                            interrupt.
                                    0x1     The Message Object is the source of an
                                            interrupt.

          26         IntPnd_26      Interrupt pending bits for Message Objects 65 to 96.    RO         0x0
                                    Array index i corresponds to Message Object i+65.

                                    Value                    Description
                                    0x0     The Message Object is not the source of an
                                            interrupt.
                                    0x1     The Message Object is the source of an
                                            interrupt.




Altera Corporation                                                                               CAN Controller

                                                                                              Send Feedback
<!-- p.26-151 (pdf 3334) -->
cv_5v4
2020.02.28                                                                               MOIPC      26-151

             Bit           Name                        Description                       Access    Reset
             25    IntPnd_25      Interrupt pending bits for Message Objects 65 to 96.    RO        0x0
                                  Array index i corresponds to Message Object i+65.

                                  Value                    Description
                                  0x0     The Message Object is not the source of an
                                          interrupt.
                                  0x1     The Message Object is the source of an
                                          interrupt.

             24    IntPnd_24      Interrupt pending bits for Message Objects 65 to 96.    RO        0x0
                                  Array index i corresponds to Message Object i+65.

                                  Value                    Description
                                  0x0     The Message Object is not the source of an
                                          interrupt.
                                  0x1     The Message Object is the source of an
                                          interrupt.

             23    IntPnd_23      Interrupt pending bits for Message Objects 65 to 96.    RO        0x0
                                  Array index i corresponds to Message Object i+65.

                                  Value                    Description
                                  0x0     The Message Object is not the source of an
                                          interrupt.
                                  0x1     The Message Object is the source of an
                                          interrupt.

             22    IntPnd_22      Interrupt pending bits for Message Objects 65 to 96.    RO        0x0
                                  Array index i corresponds to Message Object i+65.

                                  Value                    Description
                                  0x0     The Message Object is not the source of an
                                          interrupt.
                                  0x1     The Message Object is the source of an
                                          interrupt.




 CAN Controller                                                                            Altera Corporation

         Send Feedback
<!-- p.26-152 (pdf 3335) -->
                                                                                                          cv_5v4
   26-152         MOIPC                                                                                2020.02.28

            Bit              Name                        Description                       Access     Reset
          21         IntPnd_21      Interrupt pending bits for Message Objects 65 to 96.    RO         0x0
                                    Array index i corresponds to Message Object i+65.

                                    Value                    Description
                                    0x0     The Message Object is not the source of an
                                            interrupt.
                                    0x1     The Message Object is the source of an
                                            interrupt.

          20         IntPnd_20      Interrupt pending bits for Message Objects 65 to 96.    RO         0x0
                                    Array index i corresponds to Message Object i+65.

                                    Value                    Description
                                    0x0     The Message Object is not the source of an
                                            interrupt.
                                    0x1     The Message Object is the source of an
                                            interrupt.

          19         IntPnd_19      Interrupt pending bits for Message Objects 65 to 96.    RO         0x0
                                    Array index i corresponds to Message Object i+65.

                                    Value                    Description
                                    0x0     The Message Object is not the source of an
                                            interrupt.
                                    0x1     The Message Object is the source of an
                                            interrupt.

          18         IntPnd_18      Interrupt pending bits for Message Objects 65 to 96.    RO         0x0
                                    Array index i corresponds to Message Object i+65.

                                    Value                    Description
                                    0x0     The Message Object is not the source of an
                                            interrupt.
                                    0x1     The Message Object is the source of an
                                            interrupt.




Altera Corporation                                                                               CAN Controller

                                                                                              Send Feedback
<!-- p.26-153 (pdf 3336) -->
cv_5v4
2020.02.28                                                                               MOIPC      26-153

             Bit           Name                        Description                       Access    Reset
             17    IntPnd_17      Interrupt pending bits for Message Objects 65 to 96.    RO        0x0
                                  Array index i corresponds to Message Object i+65.

                                  Value                    Description
                                  0x0     The Message Object is not the source of an
                                          interrupt.
                                  0x1     The Message Object is the source of an
                                          interrupt.

             16    IntPnd_16      Interrupt pending bits for Message Objects 65 to 96.    RO        0x0
                                  Array index i corresponds to Message Object i+65.

                                  Value                    Description
                                  0x0     The Message Object is not the source of an
                                          interrupt.
                                  0x1     The Message Object is the source of an
                                          interrupt.

             15    IntPnd_15      Interrupt pending bits for Message Objects 65 to 96.    RO        0x0
                                  Array index i corresponds to Message Object i+65.

                                  Value                    Description
                                  0x0     The Message Object is not the source of an
                                          interrupt.
                                  0x1     The Message Object is the source of an
                                          interrupt.

             14    IntPnd_14      Interrupt pending bits for Message Objects 65 to 96.    RO        0x0
                                  Array index i corresponds to Message Object i+65.

                                  Value                    Description
                                  0x0     The Message Object is not the source of an
                                          interrupt.
                                  0x1     The Message Object is the source of an
                                          interrupt.




 CAN Controller                                                                            Altera Corporation

         Send Feedback
<!-- p.26-154 (pdf 3337) -->
                                                                                                          cv_5v4
   26-154         MOIPC                                                                                2020.02.28

            Bit              Name                        Description                       Access     Reset
          13         IntPnd_13      Interrupt pending bits for Message Objects 65 to 96.    RO         0x0
                                    Array index i corresponds to Message Object i+65.

                                    Value                    Description
                                    0x0     The Message Object is not the source of an
                                            interrupt.
                                    0x1     The Message Object is the source of an
                                            interrupt.

          12         IntPnd_12      Interrupt pending bits for Message Objects 65 to 96.    RO         0x0
                                    Array index i corresponds to Message Object i+65.

                                    Value                    Description
                                    0x0     The Message Object is not the source of an
                                            interrupt.
                                    0x1     The Message Object is the source of an
                                            interrupt.

          11         IntPnd_11      Interrupt pending bits for Message Objects 65 to 96.    RO         0x0
                                    Array index i corresponds to Message Object i+65.

                                    Value                    Description
                                    0x0     The Message Object is not the source of an
                                            interrupt.
                                    0x1     The Message Object is the source of an
                                            interrupt.

          10         IntPnd_10      Interrupt pending bits for Message Objects 65 to 96.    RO         0x0
                                    Array index i corresponds to Message Object i+65.

                                    Value                    Description
                                    0x0     The Message Object is not the source of an
                                            interrupt.
                                    0x1     The Message Object is the source of an
                                            interrupt.




Altera Corporation                                                                               CAN Controller

                                                                                              Send Feedback
<!-- p.26-155 (pdf 3338) -->
cv_5v4
2020.02.28                                                                                  MOIPC      26-155

             Bit              Name                        Description                       Access    Reset
             9     IntPnd_9          Interrupt pending bits for Message Objects 65 to 96.    RO        0x0
                                     Array index i corresponds to Message Object i+65.

                                     Value                    Description
                                     0x0     The Message Object is not the source of an
                                             interrupt.
                                     0x1     The Message Object is the source of an
                                             interrupt.

             8     IntPnd_8          Interrupt pending bits for Message Objects 65 to 96.    RO        0x0
                                     Array index i corresponds to Message Object i+65.

                                     Value                    Description
                                     0x0     The Message Object is not the source of an
                                             interrupt.
                                     0x1     The Message Object is the source of an
                                             interrupt.

             7     IntPnd_7          Interrupt pending bits for Message Objects 65 to 96.    RO        0x0
                                     Array index i corresponds to Message Object i+65.

                                     Value                    Description
                                     0x0     The Message Object is not the source of an
                                             interrupt.
                                     0x1     The Message Object is the source of an
                                             interrupt.

             6     IntPnd_6          Interrupt pending bits for Message Objects 65 to 96.    RO        0x0
                                     Array index i corresponds to Message Object i+65.

                                     Value                    Description
                                     0x0     The Message Object is not the source of an
                                             interrupt.
                                     0x1     The Message Object is the source of an
                                             interrupt.




 CAN Controller                                                                               Altera Corporation

         Send Feedback
<!-- p.26-156 (pdf 3339) -->
                                                                                                             cv_5v4
   26-156         MOIPC                                                                                   2020.02.28

            Bit                 Name                        Description                       Access     Reset
            5        IntPnd_5          Interrupt pending bits for Message Objects 65 to 96.    RO         0x0
                                       Array index i corresponds to Message Object i+65.

                                       Value                    Description
                                       0x0     The Message Object is not the source of an
                                               interrupt.
                                       0x1     The Message Object is the source of an
                                               interrupt.

            4        IntPnd_4          Interrupt pending bits for Message Objects 65 to 96.    RO         0x0
                                       Array index i corresponds to Message Object i+65.

                                       Value                    Description
                                       0x0     The Message Object is not the source of an
                                               interrupt.
                                       0x1     The Message Object is the source of an
                                               interrupt.

            3        IntPnd_3          Interrupt pending bits for Message Objects 65 to 96.    RO         0x0
                                       Array index i corresponds to Message Object i+65.

                                       Value                    Description
                                       0x0     The Message Object is not the source of an
                                               interrupt.
                                       0x1     The Message Object is the source of an
                                               interrupt.

            2        IntPnd_2          Interrupt pending bits for Message Objects 65 to 96.    RO         0x0
                                       Array index i corresponds to Message Object i+65.

                                       Value                    Description
                                       0x0     The Message Object is not the source of an
                                               interrupt.
                                       0x1     The Message Object is the source of an
                                               interrupt.




Altera Corporation                                                                                  CAN Controller

                                                                                                 Send Feedback
<!-- p.26-157 (pdf 3340) -->
cv_5v4
2020.02.28                                                                                                MOIPD       26-157

             Bit                  Name                               Description                          Access     Reset
             1       IntPnd_1                  Interrupt pending bits for Message Objects 65 to 96.         RO        0x0
                                               Array index i corresponds to Message Object i+65.

                                                Value                    Description
                                                0x0     The Message Object is not the source of an
                                                        interrupt.
                                                0x1     The Message Object is the source of an
                                                        interrupt.

             0       IntPnd_0                  Interrupt pending bits for Message Objects 65 to 96.         RO        0x0
                                               Array index i corresponds to Message Object i+65.

                                                Value                    Description
                                                0x0     The Message Object is not the source of an
                                                        interrupt.
                                                0x1     The Message Object is the source of an
                                                        interrupt.



             MOIPD
               Interrupt pending bits for Message Objects 97 to 128. By reading the IntPnd bits, the CPU can check for
               which Message Object an interrupt is pending. The IntPnd bit of a specific Message Object can be set/reset
               by the CPU via the IFx Message Interface Registers or set by the Message Handler after reception or after a
               successful transmission of a frame. This will also affect the valid of IntID in the Interrupt Register.


                        Module Instance                     Base Address                        Register Address
             can0                                     0xFFC00000                   0xFFC000BC

             can1                                     0xFFC01000                   0xFFC010BC


                   Offset: 0xBC
                   Access: RO




 CAN Controller                                                                                              Altera Corporation

         Send Feedback
<!-- p.26-158 (pdf 3341) -->
                                                                                                                            cv_5v4
   26-158         MOIPD                                                                                                  2020.02.28

                                                              Bit Fields

            31        30    29      28   27    26      25    24       23     22      21    20    19    18         17       16

       IntPnd_       IntPn IntPn IntPn IntPn IntPn IntPn IntPn IntPn IntPn IntPn IntPn IntPn IntPn IntPn                IntPnd_
          31          d_30 d_29 d_28 d_27 d_26 d_25 d_24 d_23 d_22 d_21 d_20 d_19 d_18 d_17                                16
        RO 0x0        RO    RO      RO    RO    RO      RO    RO      RO      RO      RO    RO    RO    RO      RO      RO 0x0
                     0x0   0x0     0x0   0x0   0x0     0x0   0x0     0x0     0x0     0x0   0x0   0x0   0x0     0x0

            15        14    13      12   11    10       9     8        7      6       5     4     3     2         1        0

       IntPnd_       IntPn IntPn IntPn IntPn IntPn IntPn IntPn IntPn IntPn IntPn IntPn IntPn IntPn IntPn               IntPnd_0
          15          d_14 d_13 d_12 d_11 d_10      d_9   d_8   d_7   d_6   d_5   d_4   d_3   d_2   d_1
                                                                                                                        RO 0x0
        RO 0x0        RO    RO      RO    RO    RO      RO    RO      RO      RO      RO    RO    RO    RO      RO
                     0x0   0x0     0x0   0x0   0x0     0x0   0x0     0x0     0x0     0x0   0x0   0x0   0x0     0x0



            MOIPD Fields

            Bit                  Name                                  Description                          Access      Reset
          31         IntPnd_31                 Interrupt pending bits for Message Objects 97 to 128.         RO          0x0
                                               Array index i corresponds to Message Object i+97.

                                               Value                       Description
                                               0x0     The Message Object is not the source of an
                                                       interrupt.
                                               0x1     The Message Object is the source of an
                                                       interrupt.

          30         IntPnd_30                 Interrupt pending bits for Message Objects 97 to 128.         RO          0x0
                                               Array index i corresponds to Message Object i+97.

                                               Value                       Description
                                               0x0     The Message Object is not the source of an
                                                       interrupt.
                                               0x1     The Message Object is the source of an
                                                       interrupt.

          29         IntPnd_29                 Interrupt pending bits for Message Objects 97 to 128.         RO          0x0
                                               Array index i corresponds to Message Object i+97.

                                               Value                       Description
                                               0x0     The Message Object is not the source of an
                                                       interrupt.
                                               0x1     The Message Object is the source of an
                                                       interrupt.




Altera Corporation                                                                                                 CAN Controller

                                                                                                               Send Feedback
<!-- p.26-159 (pdf 3342) -->
cv_5v4
2020.02.28                                                                                MOIPD      26-159

             Bit           Name                        Description                        Access    Reset
             28    IntPnd_28      Interrupt pending bits for Message Objects 97 to 128.    RO        0x0
                                  Array index i corresponds to Message Object i+97.

                                  Value                    Description
                                  0x0     The Message Object is not the source of an
                                          interrupt.
                                  0x1     The Message Object is the source of an
                                          interrupt.

             27    IntPnd_27      Interrupt pending bits for Message Objects 97 to 128.    RO        0x0
                                  Array index i corresponds to Message Object i+97.

                                  Value                    Description
                                  0x0     The Message Object is not the source of an
                                          interrupt.
                                  0x1     The Message Object is the source of an
                                          interrupt.

             26    IntPnd_26      Interrupt pending bits for Message Objects 97 to 128.    RO        0x0
                                  Array index i corresponds to Message Object i+97.

                                  Value                    Description
                                  0x0     The Message Object is not the source of an
                                          interrupt.
                                  0x1     The Message Object is the source of an
                                          interrupt.

             25    IntPnd_25      Interrupt pending bits for Message Objects 97 to 128.    RO        0x0
                                  Array index i corresponds to Message Object i+97.

                                  Value                    Description
                                  0x0     The Message Object is not the source of an
                                          interrupt.
                                  0x1     The Message Object is the source of an
                                          interrupt.




 CAN Controller                                                                             Altera Corporation

         Send Feedback
<!-- p.26-160 (pdf 3343) -->
                                                                                                           cv_5v4
   26-160         MOIPD                                                                                 2020.02.28

            Bit              Name                        Description                        Access     Reset
          24         IntPnd_24      Interrupt pending bits for Message Objects 97 to 128.    RO         0x0
                                    Array index i corresponds to Message Object i+97.

                                    Value                    Description
                                    0x0     The Message Object is not the source of an
                                            interrupt.
                                    0x1     The Message Object is the source of an
                                            interrupt.

          23         IntPnd_23      Interrupt pending bits for Message Objects 97 to 128.    RO         0x0
                                    Array index i corresponds to Message Object i+97.

                                    Value                    Description
                                    0x0     The Message Object is not the source of an
                                            interrupt.
                                    0x1     The Message Object is the source of an
                                            interrupt.

          22         IntPnd_22      Interrupt pending bits for Message Objects 97 to 128.    RO         0x0
                                    Array index i corresponds to Message Object i+97.

                                    Value                    Description
                                    0x0     The Message Object is not the source of an
                                            interrupt.
                                    0x1     The Message Object is the source of an
                                            interrupt.

          21         IntPnd_21      Interrupt pending bits for Message Objects 97 to 128.    RO         0x0
                                    Array index i corresponds to Message Object i+97.

                                    Value                    Description
                                    0x0     The Message Object is not the source of an
                                            interrupt.
                                    0x1     The Message Object is the source of an
                                            interrupt.




Altera Corporation                                                                                CAN Controller

                                                                                               Send Feedback
<!-- p.26-161 (pdf 3344) -->
cv_5v4
2020.02.28                                                                                MOIPD      26-161

             Bit           Name                        Description                        Access    Reset
             20    IntPnd_20      Interrupt pending bits for Message Objects 97 to 128.    RO        0x0
                                  Array index i corresponds to Message Object i+97.

                                  Value                    Description
                                  0x0     The Message Object is not the source of an
                                          interrupt.
                                  0x1     The Message Object is the source of an
                                          interrupt.

             19    IntPnd_19      Interrupt pending bits for Message Objects 97 to 128.    RO        0x0
                                  Array index i corresponds to Message Object i+97.

                                  Value                    Description
                                  0x0     The Message Object is not the source of an
                                          interrupt.
                                  0x1     The Message Object is the source of an
                                          interrupt.

             18    IntPnd_18      Interrupt pending bits for Message Objects 97 to 128.    RO        0x0
                                  Array index i corresponds to Message Object i+97.

                                  Value                    Description
                                  0x0     The Message Object is not the source of an
                                          interrupt.
                                  0x1     The Message Object is the source of an
                                          interrupt.

             17    IntPnd_17      Interrupt pending bits for Message Objects 97 to 128.    RO        0x0
                                  Array index i corresponds to Message Object i+97.

                                  Value                    Description
                                  0x0     The Message Object is not the source of an
                                          interrupt.
                                  0x1     The Message Object is the source of an
                                          interrupt.




 CAN Controller                                                                             Altera Corporation

         Send Feedback
<!-- p.26-162 (pdf 3345) -->
                                                                                                           cv_5v4
   26-162         MOIPD                                                                                 2020.02.28

            Bit              Name                        Description                        Access     Reset
          16         IntPnd_16      Interrupt pending bits for Message Objects 97 to 128.    RO         0x0
                                    Array index i corresponds to Message Object i+97.

                                    Value                    Description
                                    0x0     The Message Object is not the source of an
                                            interrupt.
                                    0x1     The Message Object is the source of an
                                            interrupt.

          15         IntPnd_15      Interrupt pending bits for Message Objects 97 to 128.    RO         0x0
                                    Array index i corresponds to Message Object i+97.

                                    Value                    Description
                                    0x0     The Message Object is not the source of an
                                            interrupt.
                                    0x1     The Message Object is the source of an
                                            interrupt.

          14         IntPnd_14      Interrupt pending bits for Message Objects 97 to 128.    RO         0x0
                                    Array index i corresponds to Message Object i+97.

                                    Value                    Description
                                    0x0     The Message Object is not the source of an
                                            interrupt.
                                    0x1     The Message Object is the source of an
                                            interrupt.

          13         IntPnd_13      Interrupt pending bits for Message Objects 97 to 128.    RO         0x0
                                    Array index i corresponds to Message Object i+97.

                                    Value                    Description
                                    0x0     The Message Object is not the source of an
                                            interrupt.
                                    0x1     The Message Object is the source of an
                                            interrupt.




Altera Corporation                                                                                CAN Controller

                                                                                               Send Feedback
<!-- p.26-163 (pdf 3346) -->
cv_5v4
2020.02.28                                                                                   MOIPD      26-163

             Bit              Name                        Description                        Access    Reset
             12    IntPnd_12         Interrupt pending bits for Message Objects 97 to 128.    RO        0x0
                                     Array index i corresponds to Message Object i+97.

                                     Value                    Description
                                     0x0     The Message Object is not the source of an
                                             interrupt.
                                     0x1     The Message Object is the source of an
                                             interrupt.

             11    IntPnd_11         Interrupt pending bits for Message Objects 97 to 128.    RO        0x0
                                     Array index i corresponds to Message Object i+97.

                                     Value                    Description
                                     0x0     The Message Object is not the source of an
                                             interrupt.
                                     0x1     The Message Object is the source of an
                                             interrupt.

             10    IntPnd_10         Interrupt pending bits for Message Objects 97 to 128.    RO        0x0
                                     Array index i corresponds to Message Object i+97.

                                     Value                    Description
                                     0x0     The Message Object is not the source of an
                                             interrupt.
                                     0x1     The Message Object is the source of an
                                             interrupt.

             9     IntPnd_9          Interrupt pending bits for Message Objects 97 to 128.    RO        0x0
                                     Array index i corresponds to Message Object i+97.

                                     Value                    Description
                                     0x0     The Message Object is not the source of an
                                             interrupt.
                                     0x1     The Message Object is the source of an
                                             interrupt.




 CAN Controller                                                                                Altera Corporation

         Send Feedback
<!-- p.26-164 (pdf 3347) -->
                                                                                                              cv_5v4
   26-164         MOIPD                                                                                    2020.02.28

            Bit                 Name                        Description                        Access     Reset
            8        IntPnd_8          Interrupt pending bits for Message Objects 97 to 128.    RO         0x0
                                       Array index i corresponds to Message Object i+97.

                                       Value                    Description
                                       0x0     The Message Object is not the source of an
                                               interrupt.
                                       0x1     The Message Object is the source of an
                                               interrupt.

            7        IntPnd_7          Interrupt pending bits for Message Objects 97 to 128.    RO         0x0
                                       Array index i corresponds to Message Object i+97.

                                       Value                    Description
                                       0x0     The Message Object is not the source of an
                                               interrupt.
                                       0x1     The Message Object is the source of an
                                               interrupt.

            6        IntPnd_6          Interrupt pending bits for Message Objects 97 to 128.    RO         0x0
                                       Array index i corresponds to Message Object i+97.

                                       Value                    Description
                                       0x0     The Message Object is not the source of an
                                               interrupt.
                                       0x1     The Message Object is the source of an
                                               interrupt.

            5        IntPnd_5          Interrupt pending bits for Message Objects 97 to 128.    RO         0x0
                                       Array index i corresponds to Message Object i+97.

                                       Value                    Description
                                       0x0     The Message Object is not the source of an
                                               interrupt.
                                       0x1     The Message Object is the source of an
                                               interrupt.




Altera Corporation                                                                                   CAN Controller

                                                                                                  Send Feedback
<!-- p.26-165 (pdf 3348) -->
cv_5v4
2020.02.28                                                                                   MOIPD      26-165

             Bit              Name                        Description                        Access    Reset
             4     IntPnd_4          Interrupt pending bits for Message Objects 97 to 128.    RO        0x0
                                     Array index i corresponds to Message Object i+97.

                                     Value                    Description
                                     0x0     The Message Object is not the source of an
                                             interrupt.
                                     0x1     The Message Object is the source of an
                                             interrupt.

             3     IntPnd_3          Interrupt pending bits for Message Objects 97 to 128.    RO        0x0
                                     Array index i corresponds to Message Object i+97.

                                     Value                    Description
                                     0x0     The Message Object is not the source of an
                                             interrupt.
                                     0x1     The Message Object is the source of an
                                             interrupt.

             2     IntPnd_2          Interrupt pending bits for Message Objects 97 to 128.    RO        0x0
                                     Array index i corresponds to Message Object i+97.

                                     Value                    Description
                                     0x0     The Message Object is not the source of an
                                             interrupt.
                                     0x1     The Message Object is the source of an
                                             interrupt.

             1     IntPnd_1          Interrupt pending bits for Message Objects 97 to 128.    RO        0x0
                                     Array index i corresponds to Message Object i+97.

                                     Value                    Description
                                     0x0     The Message Object is not the source of an
                                             interrupt.
                                     0x1     The Message Object is the source of an
                                             interrupt.




 CAN Controller                                                                                Altera Corporation

         Send Feedback
<!-- p.26-166 (pdf 3349) -->
                                                                                                                                   cv_5v4
   26-166         MOVALX                                                                                                        2020.02.28

            Bit                     Name                                   Description                             Access      Reset
            0        IntPnd_0                     Interrupt pending bits for Message Objects 97 to 128.             RO          0x0
                                                  Array index i corresponds to Message Object i+97.

                                                  Value                        Description
                                                  0x0     The Message Object is not the source of an
                                                          interrupt.
                                                  0x1     The Message Object is the source of an
                                                          interrupt.



            MOVALX
              Reading this register allows the CPU to quickly detect if any of the message valid bits in each of the
              MOVALA, MOVALB, MOVALC, and MOVALD Message Valid Registers are set.


                       Module Instance                          Base Address                          Register Address
            can0                                        0xFFC00000                       0xFFC000C0

            can1                                        0xFFC01000                       0xFFC010C0


                  Offset: 0xC0
                  Access: RO
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                  Bit Fields

            31        30       29      28   27    26      25      24      23     22      21    20      19     18         17       16

                                                                  Reserved

            15        14       13      12   11    10       9      8        7      6       5     4       3     2          1        0

      MsgValD_       MsgVa MsgVa MsgVa MsgVa MsgVa MsgVa MsgVa MsgVa MsgVa MsgVa MsgVa MsgVa MsgVa MsgVa                      MsgValA_
          3           lD_2 lD_1 lD_0 lC_3 lC_2 lC_1 lC_0 lB_3 lB_2 lB_1 lB_0 lA_3 lA_2 lA_1                                       0
        RO 0x0        RO        RO     RO    RO    RO      RO     RO      RO      RO      RO    RO      RO    RO       RO      RO 0x0
                     0x0       0x0    0x0   0x0   0x0     0x0    0x0     0x0     0x0     0x0   0x0     0x0   0x0      0x0




Altera Corporation                                                                                                        CAN Controller

                                                                                                                      Send Feedback
<!-- p.26-167 (pdf 3350) -->
cv_5v4
2020.02.28                                                                                    MOVALX      26-167

             MOVALX Fields

             Bit             Name                        Description                          Access     Reset
             15    MsgValD_3        Each bit in this field is a logical OR of a byte of the     RO        0x0
                                    MOVALD register. Array index i corresponds to byte i
                                    of the MOVALD register.

                                    Value                    Description
                                    0x0     The Message Objects in the corresponding
                                            byte of MOVALD are ignored by the Message
                                            Handler.
                                    0x1     One or more of the Message Objects in the
                                            corresponding byte of MOVALD are
                                            configured and should be considered by the
                                            Message Handler.

             14    MsgValD_2        Each bit in this field is a logical OR of a byte of the     RO        0x0
                                    MOVALD register. Array index i corresponds to byte i
                                    of the MOVALD register.

                                    Value                    Description
                                    0x0     The Message Objects in the corresponding
                                            byte of MOVALD are ignored by the Message
                                            Handler.
                                    0x1     One or more of the Message Objects in the
                                            corresponding byte of MOVALD are
                                            configured and should be considered by the
                                            Message Handler.

             13    MsgValD_1        Each bit in this field is a logical OR of a byte of the     RO        0x0
                                    MOVALD register. Array index i corresponds to byte i
                                    of the MOVALD register.

                                    Value                    Description
                                    0x0     The Message Objects in the corresponding
                                            byte of MOVALD are ignored by the Message
                                            Handler.
                                    0x1     One or more of the Message Objects in the
                                            corresponding byte of MOVALD are
                                            configured and should be considered by the
                                            Message Handler.




 CAN Controller                                                                                  Altera Corporation

         Send Feedback
<!-- p.26-168 (pdf 3351) -->
                                                                                                             cv_5v4
   26-168         MOVALX                                                                                  2020.02.28

            Bit              Name                        Description                          Access     Reset
          12         MsgValD_0      Each bit in this field is a logical OR of a byte of the    RO         0x0
                                    MOVALD register. Array index i corresponds to byte i
                                    of the MOVALD register.

                                    Value                    Description
                                    0x0     The Message Objects in the corresponding
                                            byte of MOVALD are ignored by the Message
                                            Handler.
                                    0x1     One or more of the Message Objects in the
                                            corresponding byte of MOVALD are
                                            configured and should be considered by the
                                            Message Handler.

          11         MsgValC_3      Each bit in this field is a logical OR of a byte of the    RO         0x0
                                    MOVALC register. Array index i corresponds to byte i
                                    of the MOVALC register.

                                    Value                    Description
                                    0x0     The Message Objects in the corresponding
                                            byte of MOVALC are ignored by the Message
                                            Handler.
                                    0x1     One or more of the Message Objects in the
                                            corresponding byte of MOVALC are
                                            configured and should be considered by the
                                            Message Handler.

          10         MsgValC_2      Each bit in this field is a logical OR of a byte of the    RO         0x0
                                    MOVALC register. Array index i corresponds to byte i
                                    of the MOVALC register.

                                    Value                    Description
                                    0x0     The Message Objects in the corresponding
                                            byte of MOVALC are ignored by the Message
                                            Handler.
                                    0x1     One or more of the Message Objects in the
                                            corresponding byte of MOVALC are
                                            configured and should be considered by the
                                            Message Handler.




Altera Corporation                                                                                  CAN Controller

                                                                                                 Send Feedback
<!-- p.26-169 (pdf 3352) -->
cv_5v4
2020.02.28                                                                                  MOVALX      26-169

             Bit           Name                        Description                          Access     Reset
             9     MsgValC_1      Each bit in this field is a logical OR of a byte of the     RO        0x0
                                  MOVALC register. Array index i corresponds to byte i
                                  of the MOVALC register.

                                  Value                    Description
                                  0x0     The Message Objects in the corresponding
                                          byte of MOVALC are ignored by the Message
                                          Handler.
                                  0x1     One or more of the Message Objects in the
                                          corresponding byte of MOVALC are
                                          configured and should be considered by the
                                          Message Handler.

             8     MsgValC_0      Each bit in this field is a logical OR of a byte of the     RO        0x0
                                  MOVALC register. Array index i corresponds to byte i
                                  of the MOVALC register.

                                  Value                    Description
                                  0x0     The Message Objects in the corresponding
                                          byte of MOVALC are ignored by the Message
                                          Handler.
                                  0x1     One or more of the Message Objects in the
                                          corresponding byte of MOVALC are
                                          configured and should be considered by the
                                          Message Handler.

             7     MsgValB_3      Each bit in this field is a logical OR of a byte of the     RO        0x0
                                  MOVALB register. Array index i corresponds to byte i
                                  of the MOVALB register.

                                  Value                    Description
                                  0x0     The Message Objects in the corresponding
                                          byte of MOVALB are ignored by the Message
                                          Handler.
                                  0x1     One or more of the Message Objects in the
                                          corresponding byte of MOVALB are
                                          configured and should be considered by the
                                          Message Handler.




 CAN Controller                                                                                Altera Corporation

         Send Feedback
<!-- p.26-170 (pdf 3353) -->
                                                                                                             cv_5v4
   26-170         MOVALX                                                                                  2020.02.28

            Bit              Name                        Description                          Access     Reset
            6        MsgValB_2      Each bit in this field is a logical OR of a byte of the    RO         0x0
                                    MOVALB register. Array index i corresponds to byte i
                                    of the MOVALB register.

                                    Value                    Description
                                    0x0     The Message Objects in the corresponding
                                            byte of MOVALB are ignored by the Message
                                            Handler.
                                    0x1     One or more of the Message Objects in the
                                            corresponding byte of MOVALB are
                                            configured and should be considered by the
                                            Message Handler.

            5        MsgValB_1      Each bit in this field is a logical OR of a byte of the    RO         0x0
                                    MOVALB register. Array index i corresponds to byte i
                                    of the MOVALB register.

                                    Value                    Description
                                    0x0     The Message Objects in the corresponding
                                            byte of MOVALB are ignored by the Message
                                            Handler.
                                    0x1     One or more of the Message Objects in the
                                            corresponding byte of MOVALB are
                                            configured and should be considered by the
                                            Message Handler.

            4        MsgValB_0      Each bit in this field is a logical OR of a byte of the    RO         0x0
                                    MOVALB register. Array index i corresponds to byte i
                                    of the MOVALB register.

                                    Value                    Description
                                    0x0     The Message Objects in the corresponding
                                            byte of MOVALB are ignored by the Message
                                            Handler.
                                    0x1     One or more of the Message Objects in the
                                            corresponding byte of MOVALB are
                                            configured and should be considered by the
                                            Message Handler.




Altera Corporation                                                                                  CAN Controller

                                                                                                 Send Feedback
<!-- p.26-171 (pdf 3354) -->
cv_5v4
2020.02.28                                                                                  MOVALX      26-171

             Bit           Name                        Description                          Access     Reset
             3     MsgValA_3      Each bit in this field is a logical OR of a byte of the     RO        0x0
                                  MOVALA register. Array index i corresponds to byte i
                                  of the MOVALA register.

                                  Value                    Description
                                  0x0     The Message Objects in the corresponding
                                          byte of MOVALA are ignored by the Message
                                          Handler.
                                  0x1     One or more of the Message Objects in the
                                          corresponding byte of MOVALA are
                                          configured and should be considered by the
                                          Message Handler.

             2     MsgValA_2      Each bit in this field is a logical OR of a byte of the     RO        0x0
                                  MOVALA register. Array index i corresponds to byte i
                                  of the MOVALA register.

                                  Value                    Description
                                  0x0     The Message Objects in the corresponding
                                          byte of MOVALA are ignored by the Message
                                          Handler.
                                  0x1     One or more of the Message Objects in the
                                          corresponding byte of MOVALA are
                                          configured and should be considered by the
                                          Message Handler.

             1     MsgValA_1      Each bit in this field is a logical OR of a byte of the     RO        0x0
                                  MOVALA register. Array index i corresponds to byte i
                                  of the MOVALA register.

                                  Value                    Description
                                  0x0     The Message Objects in the corresponding
                                          byte of MOVALA are ignored by the Message
                                          Handler.
                                  0x1     One or more of the Message Objects in the
                                          corresponding byte of MOVALA are
                                          configured and should be considered by the
                                          Message Handler.




 CAN Controller                                                                                Altera Corporation

         Send Feedback
<!-- p.26-172 (pdf 3355) -->
                                                                                                                                   cv_5v4
   26-172         MOVALA                                                                                                        2020.02.28

            Bit                     Name                                   Description                             Access      Reset
            0        MsgValA_0                    Each bit in this field is a logical OR of a byte of the           RO          0x0
                                                  MOVALA register. Array index i corresponds to byte i
                                                  of the MOVALA register.

                                                  Value                        Description
                                                  0x0     The Message Objects in the corresponding
                                                          byte of MOVALA are ignored by the Message
                                                          Handler.
                                                  0x1     One or more of the Message Objects in the
                                                          corresponding byte of MOVALA are
                                                          configured and should be considered by the
                                                          Message Handler.



            MOVALA
              Message valid bits for Message Objects 1 to 32. By reading the MsgVal bits, the CPU can check for which
              Message Object is valid. The MsgVal bit of a specific Message Object can be set/reset by the CPU via the
              IFx Message Interface Registers.


                       Module Instance                          Base Address                          Register Address
            can0                                        0xFFC00000                       0xFFC000C4

            can1                                        0xFFC01000                       0xFFC010C4


                  Offset: 0xC4
                  Access: RO

                                                                  Bit Fields

            31        30       29      28   27    26      25      24      23     22      21    20      19     18         17       16

       MsgVal_       MsgVa MsgVa MsgVa MsgVa MsgVa MsgVa MsgVa MsgVa MsgVa MsgVa MsgVa MsgVa MsgVa MsgVa                       MsgVal_
          31          l_30 l_29 l_28 l_27 l_26 l_25 l_24 l_23 l_22 l_21 l_20 l_19 l_18 l_17                                       16
        RO 0x0        RO        RO     RO    RO    RO      RO     RO      RO      RO      RO    RO      RO    RO       RO      RO 0x0
                     0x0       0x0    0x0   0x0   0x0     0x0    0x0     0x0     0x0     0x0   0x0     0x0   0x0      0x0

            15        14       13      12   11    10       9      8        7      6       5     4       3     2          1        0

       MsgVal_       MsgVa MsgVa MsgVa MsgVa MsgVa MsgVa MsgVa MsgVa MsgVa MsgVa MsgVa MsgVa MsgVa MsgVa                      MsgVal_0
          15          l_14 l_13 l_12 l_11 l_10      l_9   l_8   l_7   l_6   l_5   l_4   l_3   l_2   l_1
                                                                                                                               RO 0x0
        RO 0x0        RO        RO     RO    RO    RO      RO     RO      RO      RO      RO    RO      RO    RO       RO
                     0x0       0x0    0x0   0x0   0x0     0x0    0x0     0x0     0x0     0x0   0x0     0x0   0x0      0x0




Altera Corporation                                                                                                        CAN Controller

                                                                                                                      Send Feedback
<!-- p.26-173 (pdf 3356) -->
cv_5v4
2020.02.28                                                                                  MOVALA      26-173

             MOVALA Fields

             Bit             Name                        Description                        Access     Reset
             31    MsgVal_31        Message valid bits for Message Objects 1 to 32. Array     RO        0x0
                                    index i corresponds to Message Object i+1.

                                    Value                   Description
                                    0x0     The Message Object is ignored by the
                                            Message Handler.
                                    0x1     The Message Object is configured and should
                                            be considered by the Message Handler.

             30    MsgVal_30        Message valid bits for Message Objects 1 to 32. Array     RO        0x0
                                    index i corresponds to Message Object i+1.

                                    Value                   Description
                                    0x0     The Message Object is ignored by the
                                            Message Handler.
                                    0x1     The Message Object is configured and should
                                            be considered by the Message Handler.

             29    MsgVal_29        Message valid bits for Message Objects 1 to 32. Array     RO        0x0
                                    index i corresponds to Message Object i+1.

                                    Value                   Description
                                    0x0     The Message Object is ignored by the
                                            Message Handler.
                                    0x1     The Message Object is configured and should
                                            be considered by the Message Handler.

             28    MsgVal_28        Message valid bits for Message Objects 1 to 32. Array     RO        0x0
                                    index i corresponds to Message Object i+1.

                                    Value                   Description
                                    0x0     The Message Object is ignored by the
                                            Message Handler.
                                    0x1     The Message Object is configured and should
                                            be considered by the Message Handler.




 CAN Controller                                                                                Altera Corporation

         Send Feedback
<!-- p.26-174 (pdf 3357) -->
                                                                                                           cv_5v4
   26-174         MOVALA                                                                                2020.02.28

            Bit              Name                        Description                        Access     Reset
          27         MsgVal_27      Message valid bits for Message Objects 1 to 32. Array    RO         0x0
                                    index i corresponds to Message Object i+1.

                                    Value                   Description
                                    0x0     The Message Object is ignored by the
                                            Message Handler.
                                    0x1     The Message Object is configured and should
                                            be considered by the Message Handler.

          26         MsgVal_26      Message valid bits for Message Objects 1 to 32. Array    RO         0x0
                                    index i corresponds to Message Object i+1.

                                    Value                   Description
                                    0x0     The Message Object is ignored by the
                                            Message Handler.
                                    0x1     The Message Object is configured and should
                                            be considered by the Message Handler.

          25         MsgVal_25      Message valid bits for Message Objects 1 to 32. Array    RO         0x0
                                    index i corresponds to Message Object i+1.

                                    Value                   Description
                                    0x0     The Message Object is ignored by the
                                            Message Handler.
                                    0x1     The Message Object is configured and should
                                            be considered by the Message Handler.

          24         MsgVal_24      Message valid bits for Message Objects 1 to 32. Array    RO         0x0
                                    index i corresponds to Message Object i+1.

                                    Value                   Description
                                    0x0     The Message Object is ignored by the
                                            Message Handler.
                                    0x1     The Message Object is configured and should
                                            be considered by the Message Handler.




Altera Corporation                                                                                CAN Controller

                                                                                               Send Feedback
<!-- p.26-175 (pdf 3358) -->
cv_5v4
2020.02.28                                                                                MOVALA      26-175

             Bit           Name                        Description                        Access     Reset
             23    MsgVal_23      Message valid bits for Message Objects 1 to 32. Array     RO        0x0
                                  index i corresponds to Message Object i+1.

                                  Value                   Description
                                  0x0     The Message Object is ignored by the
                                          Message Handler.
                                  0x1     The Message Object is configured and should
                                          be considered by the Message Handler.

             22    MsgVal_22      Message valid bits for Message Objects 1 to 32. Array     RO        0x0
                                  index i corresponds to Message Object i+1.

                                  Value                   Description
                                  0x0     The Message Object is ignored by the
                                          Message Handler.
                                  0x1     The Message Object is configured and should
                                          be considered by the Message Handler.

             21    MsgVal_21      Message valid bits for Message Objects 1 to 32. Array     RO        0x0
                                  index i corresponds to Message Object i+1.

                                  Value                   Description
                                  0x0     The Message Object is ignored by the
                                          Message Handler.
                                  0x1     The Message Object is configured and should
                                          be considered by the Message Handler.

             20    MsgVal_20      Message valid bits for Message Objects 1 to 32. Array     RO        0x0
                                  index i corresponds to Message Object i+1.

                                  Value                   Description
                                  0x0     The Message Object is ignored by the
                                          Message Handler.
                                  0x1     The Message Object is configured and should
                                          be considered by the Message Handler.




 CAN Controller                                                                              Altera Corporation

         Send Feedback
<!-- p.26-176 (pdf 3359) -->
                                                                                                           cv_5v4
   26-176         MOVALA                                                                                2020.02.28

            Bit              Name                        Description                        Access     Reset
          19         MsgVal_19      Message valid bits for Message Objects 1 to 32. Array    RO         0x0
                                    index i corresponds to Message Object i+1.

                                    Value                   Description
                                    0x0     The Message Object is ignored by the
                                            Message Handler.
                                    0x1     The Message Object is configured and should
                                            be considered by the Message Handler.

          18         MsgVal_18      Message valid bits for Message Objects 1 to 32. Array    RO         0x0
                                    index i corresponds to Message Object i+1.

                                    Value                   Description
                                    0x0     The Message Object is ignored by the
                                            Message Handler.
                                    0x1     The Message Object is configured and should
                                            be considered by the Message Handler.

          17         MsgVal_17      Message valid bits for Message Objects 1 to 32. Array    RO         0x0
                                    index i corresponds to Message Object i+1.

                                    Value                   Description
                                    0x0     The Message Object is ignored by the
                                            Message Handler.
                                    0x1     The Message Object is configured and should
                                            be considered by the Message Handler.

          16         MsgVal_16      Message valid bits for Message Objects 1 to 32. Array    RO         0x0
                                    index i corresponds to Message Object i+1.

                                    Value                   Description
                                    0x0     The Message Object is ignored by the
                                            Message Handler.
                                    0x1     The Message Object is configured and should
                                            be considered by the Message Handler.




Altera Corporation                                                                                CAN Controller

                                                                                               Send Feedback
<!-- p.26-177 (pdf 3360) -->
cv_5v4
2020.02.28                                                                                MOVALA      26-177

             Bit           Name                        Description                        Access     Reset
             15    MsgVal_15      Message valid bits for Message Objects 1 to 32. Array     RO        0x0
                                  index i corresponds to Message Object i+1.

                                  Value                   Description
                                  0x0     The Message Object is ignored by the
                                          Message Handler.
                                  0x1     The Message Object is configured and should
                                          be considered by the Message Handler.

             14    MsgVal_14      Message valid bits for Message Objects 1 to 32. Array     RO        0x0
                                  index i corresponds to Message Object i+1.

                                  Value                   Description
                                  0x0     The Message Object is ignored by the
                                          Message Handler.
                                  0x1     The Message Object is configured and should
                                          be considered by the Message Handler.

             13    MsgVal_13      Message valid bits for Message Objects 1 to 32. Array     RO        0x0
                                  index i corresponds to Message Object i+1.

                                  Value                   Description
                                  0x0     The Message Object is ignored by the
                                          Message Handler.
                                  0x1     The Message Object is configured and should
                                          be considered by the Message Handler.

             12    MsgVal_12      Message valid bits for Message Objects 1 to 32. Array     RO        0x0
                                  index i corresponds to Message Object i+1.

                                  Value                   Description
                                  0x0     The Message Object is ignored by the
                                          Message Handler.
                                  0x1     The Message Object is configured and should
                                          be considered by the Message Handler.




 CAN Controller                                                                              Altera Corporation

         Send Feedback
<!-- p.26-178 (pdf 3361) -->
                                                                                                              cv_5v4
   26-178         MOVALA                                                                                   2020.02.28

            Bit                 Name                        Description                        Access     Reset
          11         MsgVal_11         Message valid bits for Message Objects 1 to 32. Array    RO         0x0
                                       index i corresponds to Message Object i+1.

                                       Value                   Description
                                       0x0     The Message Object is ignored by the
                                               Message Handler.
                                       0x1     The Message Object is configured and should
                                               be considered by the Message Handler.

          10         MsgVal_10         Message valid bits for Message Objects 1 to 32. Array    RO         0x0
                                       index i corresponds to Message Object i+1.

                                       Value                   Description
                                       0x0     The Message Object is ignored by the
                                               Message Handler.
                                       0x1     The Message Object is configured and should
                                               be considered by the Message Handler.

            9        MsgVal_9          Message valid bits for Message Objects 1 to 32. Array    RO         0x0
                                       index i corresponds to Message Object i+1.

                                       Value                   Description
                                       0x0     The Message Object is ignored by the
                                               Message Handler.
                                       0x1     The Message Object is configured and should
                                               be considered by the Message Handler.

            8        MsgVal_8          Message valid bits for Message Objects 1 to 32. Array    RO         0x0
                                       index i corresponds to Message Object i+1.

                                       Value                   Description
                                       0x0     The Message Object is ignored by the
                                               Message Handler.
                                       0x1     The Message Object is configured and should
                                               be considered by the Message Handler.




Altera Corporation                                                                                   CAN Controller

                                                                                                  Send Feedback
<!-- p.26-179 (pdf 3362) -->
cv_5v4
2020.02.28                                                                                   MOVALA      26-179

             Bit              Name                        Description                        Access     Reset
             7     MsgVal_7          Message valid bits for Message Objects 1 to 32. Array     RO        0x0
                                     index i corresponds to Message Object i+1.

                                     Value                   Description
                                     0x0     The Message Object is ignored by the
                                             Message Handler.
                                     0x1     The Message Object is configured and should
                                             be considered by the Message Handler.

             6     MsgVal_6          Message valid bits for Message Objects 1 to 32. Array     RO        0x0
                                     index i corresponds to Message Object i+1.

                                     Value                   Description
                                     0x0     The Message Object is ignored by the
                                             Message Handler.
                                     0x1     The Message Object is configured and should
                                             be considered by the Message Handler.

             5     MsgVal_5          Message valid bits for Message Objects 1 to 32. Array     RO        0x0
                                     index i corresponds to Message Object i+1.

                                     Value                   Description
                                     0x0     The Message Object is ignored by the
                                             Message Handler.
                                     0x1     The Message Object is configured and should
                                             be considered by the Message Handler.

             4     MsgVal_4          Message valid bits for Message Objects 1 to 32. Array     RO        0x0
                                     index i corresponds to Message Object i+1.

                                     Value                   Description
                                     0x0     The Message Object is ignored by the
                                             Message Handler.
                                     0x1     The Message Object is configured and should
                                             be considered by the Message Handler.




 CAN Controller                                                                                 Altera Corporation

         Send Feedback
<!-- p.26-180 (pdf 3363) -->
                                                                                                                    cv_5v4
   26-180         MOVALB                                                                                         2020.02.28

            Bit                 Name                               Description                       Access     Reset
            3        MsgVal_3                Message valid bits for Message Objects 1 to 32. Array    RO         0x0
                                             index i corresponds to Message Object i+1.

                                              Value                   Description
                                              0x0     The Message Object is ignored by the
                                                      Message Handler.
                                              0x1     The Message Object is configured and should
                                                      be considered by the Message Handler.

            2        MsgVal_2                Message valid bits for Message Objects 1 to 32. Array    RO         0x0
                                             index i corresponds to Message Object i+1.

                                              Value                   Description
                                              0x0     The Message Object is ignored by the
                                                      Message Handler.
                                              0x1     The Message Object is configured and should
                                                      be considered by the Message Handler.

            1        MsgVal_1                Message valid bits for Message Objects 1 to 32. Array    RO         0x0
                                             index i corresponds to Message Object i+1.

                                              Value                   Description
                                              0x0     The Message Object is ignored by the
                                                      Message Handler.
                                              0x1     The Message Object is configured and should
                                                      be considered by the Message Handler.

            0        MsgVal_0                Message valid bits for Message Objects 1 to 32. Array    RO         0x0
                                             index i corresponds to Message Object i+1.

                                              Value                   Description
                                              0x0     The Message Object is ignored by the
                                                      Message Handler.
                                              0x1     The Message Object is configured and should
                                                      be considered by the Message Handler.



            MOVALB
              Message valid bits for Message Objects 33 to 64. By reading the MsgVal bits, the CPU can check for which
              Message Object is valid. The MsgVal bit of a specific Message Object can be set/reset by the CPU via the
              IFx Message Interface Registers.




Altera Corporation                                                                                         CAN Controller

                                                                                                        Send Feedback
<!-- p.26-181 (pdf 3364) -->
cv_5v4
2020.02.28                                                                                                      MOVALB          26-181

                        Module Instance                          Base Address                          Register Address
             can0                                        0xFFC00000                       0xFFC000C8

             can1                                        0xFFC01000                       0xFFC010C8


                   Offset: 0xC8
                   Access: RO

                                                                   Bit Fields

             31        30       29      28   27    26      25      24      23     22      21    20      19     18         17      16

       MsgVal_       MsgVa MsgVa MsgVa MsgVa MsgVa MsgVa MsgVa MsgVa MsgVa MsgVa MsgVa MsgVa MsgVa MsgVa                       MsgVal_
          31          l_30 l_29 l_28 l_27 l_26 l_25 l_24 l_23 l_22 l_21 l_20 l_19 l_18 l_17                                       16
        RO 0x0         RO        RO     RO    RO    RO      RO     RO      RO      RO      RO    RO      RO    RO       RO     RO 0x0
                      0x0       0x0    0x0   0x0   0x0     0x0    0x0     0x0     0x0     0x0   0x0     0x0   0x0      0x0

             15        14       13      12   11    10       9      8        7      6       5     4       3     2          1       0

       MsgVal_       MsgVa MsgVa MsgVa MsgVa MsgVa MsgVa MsgVa MsgVa MsgVa MsgVa MsgVa MsgVa MsgVa MsgVa                       MsgVal_0
          15          l_14 l_13 l_12 l_11 l_10      l_9   l_8   l_7   l_6   l_5   l_4   l_3   l_2   l_1
                                                                                                                                RO 0x0
        RO 0x0         RO        RO     RO    RO    RO      RO     RO      RO      RO      RO    RO      RO    RO       RO
                      0x0       0x0    0x0   0x0   0x0     0x0    0x0     0x0     0x0     0x0   0x0     0x0   0x0      0x0



             MOVALB Fields

             Bit                     Name                                   Description                             Access     Reset
             31      MsgVal_31                     Message valid bits for Message Objects 33 to 64. Array            RO          0x0
                                                   index i corresponds to Message Object i+33.

                                                   Value                        Description
                                                   0x0     The Message Object is ignored by the
                                                           Message Handler.
                                                   0x1     The Message Object is configured and should
                                                           be considered by the Message Handler.

             30      MsgVal_30                     Message valid bits for Message Objects 33 to 64. Array            RO          0x0
                                                   index i corresponds to Message Object i+33.

                                                   Value                        Description
                                                   0x0     The Message Object is ignored by the
                                                           Message Handler.
                                                   0x1     The Message Object is configured and should
                                                           be considered by the Message Handler.




 CAN Controller                                                                                                       Altera Corporation

         Send Feedback
<!-- p.26-182 (pdf 3365) -->
                                                                                                            cv_5v4
   26-182         MOVALB                                                                                 2020.02.28

            Bit              Name                        Description                         Access     Reset
          29         MsgVal_29      Message valid bits for Message Objects 33 to 64. Array    RO         0x0
                                    index i corresponds to Message Object i+33.

                                    Value                   Description
                                    0x0     The Message Object is ignored by the
                                            Message Handler.
                                    0x1     The Message Object is configured and should
                                            be considered by the Message Handler.

          28         MsgVal_28      Message valid bits for Message Objects 33 to 64. Array    RO         0x0
                                    index i corresponds to Message Object i+33.

                                    Value                   Description
                                    0x0     The Message Object is ignored by the
                                            Message Handler.
                                    0x1     The Message Object is configured and should
                                            be considered by the Message Handler.

          27         MsgVal_27      Message valid bits for Message Objects 33 to 64. Array    RO         0x0
                                    index i corresponds to Message Object i+33.

                                    Value                   Description
                                    0x0     The Message Object is ignored by the
                                            Message Handler.
                                    0x1     The Message Object is configured and should
                                            be considered by the Message Handler.

          26         MsgVal_26      Message valid bits for Message Objects 33 to 64. Array    RO         0x0
                                    index i corresponds to Message Object i+33.

                                    Value                   Description
                                    0x0     The Message Object is ignored by the
                                            Message Handler.
                                    0x1     The Message Object is configured and should
                                            be considered by the Message Handler.




Altera Corporation                                                                                 CAN Controller

                                                                                                Send Feedback
<!-- p.26-183 (pdf 3366) -->
cv_5v4
2020.02.28                                                                                 MOVALB      26-183

             Bit           Name                        Description                         Access     Reset
             25    MsgVal_25      Message valid bits for Message Objects 33 to 64. Array     RO        0x0
                                  index i corresponds to Message Object i+33.

                                  Value                   Description
                                  0x0     The Message Object is ignored by the
                                          Message Handler.
                                  0x1     The Message Object is configured and should
                                          be considered by the Message Handler.

             24    MsgVal_24      Message valid bits for Message Objects 33 to 64. Array     RO        0x0
                                  index i corresponds to Message Object i+33.

                                  Value                   Description
                                  0x0     The Message Object is ignored by the
                                          Message Handler.
                                  0x1     The Message Object is configured and should
                                          be considered by the Message Handler.

             23    MsgVal_23      Message valid bits for Message Objects 33 to 64. Array     RO        0x0
                                  index i corresponds to Message Object i+33.

                                  Value                   Description
                                  0x0     The Message Object is ignored by the
                                          Message Handler.
                                  0x1     The Message Object is configured and should
                                          be considered by the Message Handler.

             22    MsgVal_22      Message valid bits for Message Objects 33 to 64. Array     RO        0x0
                                  index i corresponds to Message Object i+33.

                                  Value                   Description
                                  0x0     The Message Object is ignored by the
                                          Message Handler.
                                  0x1     The Message Object is configured and should
                                          be considered by the Message Handler.




 CAN Controller                                                                               Altera Corporation

         Send Feedback
<!-- p.26-184 (pdf 3367) -->
                                                                                                            cv_5v4
   26-184         MOVALB                                                                                 2020.02.28

            Bit              Name                        Description                         Access     Reset
          21         MsgVal_21      Message valid bits for Message Objects 33 to 64. Array    RO         0x0
                                    index i corresponds to Message Object i+33.

                                    Value                   Description
                                    0x0     The Message Object is ignored by the
                                            Message Handler.
                                    0x1     The Message Object is configured and should
                                            be considered by the Message Handler.

          20         MsgVal_20      Message valid bits for Message Objects 33 to 64. Array    RO         0x0
                                    index i corresponds to Message Object i+33.

                                    Value                   Description
                                    0x0     The Message Object is ignored by the
                                            Message Handler.
                                    0x1     The Message Object is configured and should
                                            be considered by the Message Handler.

          19         MsgVal_19      Message valid bits for Message Objects 33 to 64. Array    RO         0x0
                                    index i corresponds to Message Object i+33.

                                    Value                   Description
                                    0x0     The Message Object is ignored by the
                                            Message Handler.
                                    0x1     The Message Object is configured and should
                                            be considered by the Message Handler.

          18         MsgVal_18      Message valid bits for Message Objects 33 to 64. Array    RO         0x0
                                    index i corresponds to Message Object i+33.

                                    Value                   Description
                                    0x0     The Message Object is ignored by the
                                            Message Handler.
                                    0x1     The Message Object is configured and should
                                            be considered by the Message Handler.




Altera Corporation                                                                                 CAN Controller

                                                                                                Send Feedback
<!-- p.26-185 (pdf 3368) -->
cv_5v4
2020.02.28                                                                                 MOVALB      26-185

             Bit           Name                        Description                         Access     Reset
             17    MsgVal_17      Message valid bits for Message Objects 33 to 64. Array     RO        0x0
                                  index i corresponds to Message Object i+33.

                                  Value                   Description
                                  0x0     The Message Object is ignored by the
                                          Message Handler.
                                  0x1     The Message Object is configured and should
                                          be considered by the Message Handler.

             16    MsgVal_16      Message valid bits for Message Objects 33 to 64. Array     RO        0x0
                                  index i corresponds to Message Object i+33.

                                  Value                   Description
                                  0x0     The Message Object is ignored by the
                                          Message Handler.
                                  0x1     The Message Object is configured and should
                                          be considered by the Message Handler.

             15    MsgVal_15      Message valid bits for Message Objects 33 to 64. Array     RO        0x0
                                  index i corresponds to Message Object i+33.

                                  Value                   Description
                                  0x0     The Message Object is ignored by the
                                          Message Handler.
                                  0x1     The Message Object is configured and should
                                          be considered by the Message Handler.

             14    MsgVal_14      Message valid bits for Message Objects 33 to 64. Array     RO        0x0
                                  index i corresponds to Message Object i+33.

                                  Value                   Description
                                  0x0     The Message Object is ignored by the
                                          Message Handler.
                                  0x1     The Message Object is configured and should
                                          be considered by the Message Handler.




 CAN Controller                                                                               Altera Corporation

         Send Feedback
<!-- p.26-186 (pdf 3369) -->
                                                                                                            cv_5v4
   26-186         MOVALB                                                                                 2020.02.28

            Bit              Name                        Description                         Access     Reset
          13         MsgVal_13      Message valid bits for Message Objects 33 to 64. Array    RO         0x0
                                    index i corresponds to Message Object i+33.

                                    Value                   Description
                                    0x0     The Message Object is ignored by the
                                            Message Handler.
                                    0x1     The Message Object is configured and should
                                            be considered by the Message Handler.

          12         MsgVal_12      Message valid bits for Message Objects 33 to 64. Array    RO         0x0
                                    index i corresponds to Message Object i+33.

                                    Value                   Description
                                    0x0     The Message Object is ignored by the
                                            Message Handler.
                                    0x1     The Message Object is configured and should
                                            be considered by the Message Handler.

          11         MsgVal_11      Message valid bits for Message Objects 33 to 64. Array    RO         0x0
                                    index i corresponds to Message Object i+33.

                                    Value                   Description
                                    0x0     The Message Object is ignored by the
                                            Message Handler.
                                    0x1     The Message Object is configured and should
                                            be considered by the Message Handler.

          10         MsgVal_10      Message valid bits for Message Objects 33 to 64. Array    RO         0x0
                                    index i corresponds to Message Object i+33.

                                    Value                   Description
                                    0x0     The Message Object is ignored by the
                                            Message Handler.
                                    0x1     The Message Object is configured and should
                                            be considered by the Message Handler.




Altera Corporation                                                                                 CAN Controller

                                                                                                Send Feedback
<!-- p.26-187 (pdf 3370) -->
cv_5v4
2020.02.28                                                                                    MOVALB      26-187

             Bit              Name                        Description                         Access     Reset
             9     MsgVal_9          Message valid bits for Message Objects 33 to 64. Array     RO        0x0
                                     index i corresponds to Message Object i+33.

                                     Value                   Description
                                     0x0     The Message Object is ignored by the
                                             Message Handler.
                                     0x1     The Message Object is configured and should
                                             be considered by the Message Handler.

             8     MsgVal_8          Message valid bits for Message Objects 33 to 64. Array     RO        0x0
                                     index i corresponds to Message Object i+33.

                                     Value                   Description
                                     0x0     The Message Object is ignored by the
                                             Message Handler.
                                     0x1     The Message Object is configured and should
                                             be considered by the Message Handler.

             7     MsgVal_7          Message valid bits for Message Objects 33 to 64. Array     RO        0x0
                                     index i corresponds to Message Object i+33.

                                     Value                   Description
                                     0x0     The Message Object is ignored by the
                                             Message Handler.
                                     0x1     The Message Object is configured and should
                                             be considered by the Message Handler.

             6     MsgVal_6          Message valid bits for Message Objects 33 to 64. Array     RO        0x0
                                     index i corresponds to Message Object i+33.

                                     Value                   Description
                                     0x0     The Message Object is ignored by the
                                             Message Handler.
                                     0x1     The Message Object is configured and should
                                             be considered by the Message Handler.




 CAN Controller                                                                                  Altera Corporation

         Send Feedback
<!-- p.26-188 (pdf 3371) -->
                                                                                                               cv_5v4
   26-188         MOVALB                                                                                    2020.02.28

            Bit                 Name                        Description                         Access     Reset
            5        MsgVal_5          Message valid bits for Message Objects 33 to 64. Array    RO         0x0
                                       index i corresponds to Message Object i+33.

                                       Value                   Description
                                       0x0     The Message Object is ignored by the
                                               Message Handler.
                                       0x1     The Message Object is configured and should
                                               be considered by the Message Handler.

            4        MsgVal_4          Message valid bits for Message Objects 33 to 64. Array    RO         0x0
                                       index i corresponds to Message Object i+33.

                                       Value                   Description
                                       0x0     The Message Object is ignored by the
                                               Message Handler.
                                       0x1     The Message Object is configured and should
                                               be considered by the Message Handler.

            3        MsgVal_3          Message valid bits for Message Objects 33 to 64. Array    RO         0x0
                                       index i corresponds to Message Object i+33.

                                       Value                   Description
                                       0x0     The Message Object is ignored by the
                                               Message Handler.
                                       0x1     The Message Object is configured and should
                                               be considered by the Message Handler.

            2        MsgVal_2          Message valid bits for Message Objects 33 to 64. Array    RO         0x0
                                       index i corresponds to Message Object i+33.

                                       Value                   Description
                                       0x0     The Message Object is ignored by the
                                               Message Handler.
                                       0x1     The Message Object is configured and should
                                               be considered by the Message Handler.




Altera Corporation                                                                                    CAN Controller

                                                                                                   Send Feedback
<!-- p.26-189 (pdf 3372) -->
cv_5v4
2020.02.28                                                                                                      MOVALC          26-189

             Bit                     Name                                   Description                             Access     Reset
             1       MsgVal_1                      Message valid bits for Message Objects 33 to 64. Array            RO          0x0
                                                   index i corresponds to Message Object i+33.

                                                   Value                        Description
                                                   0x0     The Message Object is ignored by the
                                                           Message Handler.
                                                   0x1     The Message Object is configured and should
                                                           be considered by the Message Handler.

             0       MsgVal_0                      Message valid bits for Message Objects 33 to 64. Array            RO          0x0
                                                   index i corresponds to Message Object i+33.

                                                   Value                        Description
                                                   0x0     The Message Object is ignored by the
                                                           Message Handler.
                                                   0x1     The Message Object is configured and should
                                                           be considered by the Message Handler.



             MOVALC
               Message valid bits for Message Objects 65 to 96. By reading the MsgVal bits, the CPU can check for which
               Message Object is valid. The MsgVal bit of a specific Message Object can be set/reset by the CPU via the
               IFx Message Interface Registers.


                        Module Instance                          Base Address                          Register Address
             can0                                        0xFFC00000                       0xFFC000CC

             can1                                        0xFFC01000                       0xFFC010CC


                   Offset: 0xCC
                   Access: RO

                                                                   Bit Fields

             31        30       29      28   27    26      25      24      23     22      21    20      19     18         17      16

       MsgVal_       MsgVa MsgVa MsgVa MsgVa MsgVa MsgVa MsgVa MsgVa MsgVa MsgVa MsgVa MsgVa MsgVa MsgVa                       MsgVal_
          31          l_30 l_29 l_28 l_27 l_26 l_25 l_24 l_23 l_22 l_21 l_20 l_19 l_18 l_17                                       16
        RO 0x0         RO        RO     RO    RO    RO      RO     RO      RO      RO      RO    RO      RO    RO       RO     RO 0x0
                      0x0       0x0    0x0   0x0   0x0     0x0    0x0     0x0     0x0     0x0   0x0     0x0   0x0      0x0

             15        14       13      12   11    10       9      8        7      6       5     4       3     2          1       0

       MsgVal_       MsgVa MsgVa MsgVa MsgVa MsgVa MsgVa MsgVa MsgVa MsgVa MsgVa MsgVa MsgVa MsgVa MsgVa                       MsgVal_0
          15          l_14 l_13 l_12 l_11 l_10      l_9   l_8   l_7   l_6   l_5   l_4   l_3   l_2   l_1
                                                                                                                                RO 0x0
        RO 0x0         RO        RO     RO    RO    RO      RO     RO      RO      RO      RO    RO      RO    RO       RO
                      0x0       0x0    0x0   0x0   0x0     0x0    0x0     0x0     0x0     0x0   0x0     0x0   0x0      0x0




 CAN Controller                                                                                                       Altera Corporation

         Send Feedback
<!-- p.26-190 (pdf 3373) -->
                                                                                                            cv_5v4
   26-190         MOVALC                                                                                 2020.02.28

            MOVALC Fields

            Bit              Name                        Description                         Access     Reset
          31         MsgVal_31      Message valid bits for Message Objects 65 to 96. Array    RO         0x0
                                    index i corresponds to Message Object i+65.

                                    Value                   Description
                                    0x0     The Message Object is ignored by the
                                            Message Handler.
                                    0x1     The Message Object is configured and should
                                            be considered by the Message Handler.

          30         MsgVal_30      Message valid bits for Message Objects 65 to 96. Array    RO         0x0
                                    index i corresponds to Message Object i+65.

                                    Value                   Description
                                    0x0     The Message Object is ignored by the
                                            Message Handler.
                                    0x1     The Message Object is configured and should
                                            be considered by the Message Handler.

          29         MsgVal_29      Message valid bits for Message Objects 65 to 96. Array    RO         0x0
                                    index i corresponds to Message Object i+65.

                                    Value                   Description
                                    0x0     The Message Object is ignored by the
                                            Message Handler.
                                    0x1     The Message Object is configured and should
                                            be considered by the Message Handler.

          28         MsgVal_28      Message valid bits for Message Objects 65 to 96. Array    RO         0x0
                                    index i corresponds to Message Object i+65.

                                    Value                   Description
                                    0x0     The Message Object is ignored by the
                                            Message Handler.
                                    0x1     The Message Object is configured and should
                                            be considered by the Message Handler.




Altera Corporation                                                                                 CAN Controller

                                                                                                Send Feedback
<!-- p.26-191 (pdf 3374) -->
cv_5v4
2020.02.28                                                                                 MOVALC      26-191

             Bit           Name                        Description                         Access     Reset
             27    MsgVal_27      Message valid bits for Message Objects 65 to 96. Array     RO        0x0
                                  index i corresponds to Message Object i+65.

                                  Value                   Description
                                  0x0     The Message Object is ignored by the
                                          Message Handler.
                                  0x1     The Message Object is configured and should
                                          be considered by the Message Handler.

             26    MsgVal_26      Message valid bits for Message Objects 65 to 96. Array     RO        0x0
                                  index i corresponds to Message Object i+65.

                                  Value                   Description
                                  0x0     The Message Object is ignored by the
                                          Message Handler.
                                  0x1     The Message Object is configured and should
                                          be considered by the Message Handler.

             25    MsgVal_25      Message valid bits for Message Objects 65 to 96. Array     RO        0x0
                                  index i corresponds to Message Object i+65.

                                  Value                   Description
                                  0x0     The Message Object is ignored by the
                                          Message Handler.
                                  0x1     The Message Object is configured and should
                                          be considered by the Message Handler.

             24    MsgVal_24      Message valid bits for Message Objects 65 to 96. Array     RO        0x0
                                  index i corresponds to Message Object i+65.

                                  Value                   Description
                                  0x0     The Message Object is ignored by the
                                          Message Handler.
                                  0x1     The Message Object is configured and should
                                          be considered by the Message Handler.




 CAN Controller                                                                               Altera Corporation

         Send Feedback
<!-- p.26-192 (pdf 3375) -->
                                                                                                            cv_5v4
   26-192         MOVALC                                                                                 2020.02.28

            Bit              Name                        Description                         Access     Reset
          23         MsgVal_23      Message valid bits for Message Objects 65 to 96. Array    RO         0x0
                                    index i corresponds to Message Object i+65.

                                    Value                   Description
                                    0x0     The Message Object is ignored by the
                                            Message Handler.
                                    0x1     The Message Object is configured and should
                                            be considered by the Message Handler.

          22         MsgVal_22      Message valid bits for Message Objects 65 to 96. Array    RO         0x0
                                    index i corresponds to Message Object i+65.

                                    Value                   Description
                                    0x0     The Message Object is ignored by the
                                            Message Handler.
                                    0x1     The Message Object is configured and should
                                            be considered by the Message Handler.

          21         MsgVal_21      Message valid bits for Message Objects 65 to 96. Array    RO         0x0
                                    index i corresponds to Message Object i+65.

                                    Value                   Description
                                    0x0     The Message Object is ignored by the
                                            Message Handler.
                                    0x1     The Message Object is configured and should
                                            be considered by the Message Handler.

          20         MsgVal_20      Message valid bits for Message Objects 65 to 96. Array    RO         0x0
                                    index i corresponds to Message Object i+65.

                                    Value                   Description
                                    0x0     The Message Object is ignored by the
                                            Message Handler.
                                    0x1     The Message Object is configured and should
                                            be considered by the Message Handler.




Altera Corporation                                                                                 CAN Controller

                                                                                                Send Feedback
<!-- p.26-193 (pdf 3376) -->
cv_5v4
2020.02.28                                                                                 MOVALC      26-193

             Bit           Name                        Description                         Access     Reset
             19    MsgVal_19      Message valid bits for Message Objects 65 to 96. Array     RO        0x0
                                  index i corresponds to Message Object i+65.

                                  Value                   Description
                                  0x0     The Message Object is ignored by the
                                          Message Handler.
                                  0x1     The Message Object is configured and should
                                          be considered by the Message Handler.

             18    MsgVal_18      Message valid bits for Message Objects 65 to 96. Array     RO        0x0
                                  index i corresponds to Message Object i+65.

                                  Value                   Description
                                  0x0     The Message Object is ignored by the
                                          Message Handler.
                                  0x1     The Message Object is configured and should
                                          be considered by the Message Handler.

             17    MsgVal_17      Message valid bits for Message Objects 65 to 96. Array     RO        0x0
                                  index i corresponds to Message Object i+65.

                                  Value                   Description
                                  0x0     The Message Object is ignored by the
                                          Message Handler.
                                  0x1     The Message Object is configured and should
                                          be considered by the Message Handler.

             16    MsgVal_16      Message valid bits for Message Objects 65 to 96. Array     RO        0x0
                                  index i corresponds to Message Object i+65.

                                  Value                   Description
                                  0x0     The Message Object is ignored by the
                                          Message Handler.
                                  0x1     The Message Object is configured and should
                                          be considered by the Message Handler.




 CAN Controller                                                                               Altera Corporation

         Send Feedback
<!-- p.26-194 (pdf 3377) -->
                                                                                                            cv_5v4
   26-194         MOVALC                                                                                 2020.02.28

            Bit              Name                        Description                         Access     Reset
          15         MsgVal_15      Message valid bits for Message Objects 65 to 96. Array    RO         0x0
                                    index i corresponds to Message Object i+65.

                                    Value                   Description
                                    0x0     The Message Object is ignored by the
                                            Message Handler.
                                    0x1     The Message Object is configured and should
                                            be considered by the Message Handler.

          14         MsgVal_14      Message valid bits for Message Objects 65 to 96. Array    RO         0x0
                                    index i corresponds to Message Object i+65.

                                    Value                   Description
                                    0x0     The Message Object is ignored by the
                                            Message Handler.
                                    0x1     The Message Object is configured and should
                                            be considered by the Message Handler.

          13         MsgVal_13      Message valid bits for Message Objects 65 to 96. Array    RO         0x0
                                    index i corresponds to Message Object i+65.

                                    Value                   Description
                                    0x0     The Message Object is ignored by the
                                            Message Handler.
                                    0x1     The Message Object is configured and should
                                            be considered by the Message Handler.

          12         MsgVal_12      Message valid bits for Message Objects 65 to 96. Array    RO         0x0
                                    index i corresponds to Message Object i+65.

                                    Value                   Description
                                    0x0     The Message Object is ignored by the
                                            Message Handler.
                                    0x1     The Message Object is configured and should
                                            be considered by the Message Handler.




Altera Corporation                                                                                 CAN Controller

                                                                                                Send Feedback
<!-- p.26-195 (pdf 3378) -->
cv_5v4
2020.02.28                                                                                    MOVALC      26-195

             Bit              Name                        Description                         Access     Reset
             11    MsgVal_11         Message valid bits for Message Objects 65 to 96. Array     RO        0x0
                                     index i corresponds to Message Object i+65.

                                     Value                   Description
                                     0x0     The Message Object is ignored by the
                                             Message Handler.
                                     0x1     The Message Object is configured and should
                                             be considered by the Message Handler.

             10    MsgVal_10         Message valid bits for Message Objects 65 to 96. Array     RO        0x0
                                     index i corresponds to Message Object i+65.

                                     Value                   Description
                                     0x0     The Message Object is ignored by the
                                             Message Handler.
                                     0x1     The Message Object is configured and should
                                             be considered by the Message Handler.

             9     MsgVal_9          Message valid bits for Message Objects 65 to 96. Array     RO        0x0
                                     index i corresponds to Message Object i+65.

                                     Value                   Description
                                     0x0     The Message Object is ignored by the
                                             Message Handler.
                                     0x1     The Message Object is configured and should
                                             be considered by the Message Handler.

             8     MsgVal_8          Message valid bits for Message Objects 65 to 96. Array     RO        0x0
                                     index i corresponds to Message Object i+65.

                                     Value                   Description
                                     0x0     The Message Object is ignored by the
                                             Message Handler.
                                     0x1     The Message Object is configured and should
                                             be considered by the Message Handler.




 CAN Controller                                                                                  Altera Corporation

         Send Feedback
<!-- p.26-196 (pdf 3379) -->
                                                                                                               cv_5v4
   26-196         MOVALC                                                                                    2020.02.28

            Bit                 Name                        Description                         Access     Reset
            7        MsgVal_7          Message valid bits for Message Objects 65 to 96. Array    RO         0x0
                                       index i corresponds to Message Object i+65.

                                       Value                   Description
                                       0x0     The Message Object is ignored by the
                                               Message Handler.
                                       0x1     The Message Object is configured and should
                                               be considered by the Message Handler.

            6        MsgVal_6          Message valid bits for Message Objects 65 to 96. Array    RO         0x0
                                       index i corresponds to Message Object i+65.

                                       Value                   Description
                                       0x0     The Message Object is ignored by the
                                               Message Handler.
                                       0x1     The Message Object is configured and should
                                               be considered by the Message Handler.

            5        MsgVal_5          Message valid bits for Message Objects 65 to 96. Array    RO         0x0
                                       index i corresponds to Message Object i+65.

                                       Value                   Description
                                       0x0     The Message Object is ignored by the
                                               Message Handler.
                                       0x1     The Message Object is configured and should
                                               be considered by the Message Handler.

            4        MsgVal_4          Message valid bits for Message Objects 65 to 96. Array    RO         0x0
                                       index i corresponds to Message Object i+65.

                                       Value                   Description
                                       0x0     The Message Object is ignored by the
                                               Message Handler.
                                       0x1     The Message Object is configured and should
                                               be considered by the Message Handler.




Altera Corporation                                                                                    CAN Controller

                                                                                                   Send Feedback
<!-- p.26-197 (pdf 3380) -->
cv_5v4
2020.02.28                                                                                              MOVALD      26-197

             Bit              Name                                  Description                         Access     Reset
             3     MsgVal_3                    Message valid bits for Message Objects 65 to 96. Array     RO        0x0
                                               index i corresponds to Message Object i+65.

                                               Value                   Description
                                               0x0     The Message Object is ignored by the
                                                       Message Handler.
                                               0x1     The Message Object is configured and should
                                                       be considered by the Message Handler.

             2     MsgVal_2                    Message valid bits for Message Objects 65 to 96. Array     RO        0x0
                                               index i corresponds to Message Object i+65.

                                               Value                   Description
                                               0x0     The Message Object is ignored by the
                                                       Message Handler.
                                               0x1     The Message Object is configured and should
                                                       be considered by the Message Handler.

             1     MsgVal_1                    Message valid bits for Message Objects 65 to 96. Array     RO        0x0
                                               index i corresponds to Message Object i+65.

                                               Value                   Description
                                               0x0     The Message Object is ignored by the
                                                       Message Handler.
                                               0x1     The Message Object is configured and should
                                                       be considered by the Message Handler.

             0     MsgVal_0                    Message valid bits for Message Objects 65 to 96. Array     RO        0x0
                                               index i corresponds to Message Object i+65.

                                               Value                   Description
                                               0x0     The Message Object is ignored by the
                                                       Message Handler.
                                               0x1     The Message Object is configured and should
                                                       be considered by the Message Handler.



             MOVALD
               Message valid bits for Message Objects 97 to 128. By reading the MsgVal bits, the CPU can check for
               which Message Object is valid. The MsgVal bit of a specific Message Object can be set/reset by the CPU via
               the IFx Message Interface Registers.




 CAN Controller                                                                                            Altera Corporation

         Send Feedback
<!-- p.26-198 (pdf 3381) -->
                                                                                                                                   cv_5v4
   26-198         MOVALD                                                                                                        2020.02.28

                       Module Instance                          Base Address                          Register Address
            can0                                        0xFFC00000                       0xFFC000D0

            can1                                        0xFFC01000                       0xFFC010D0


                  Offset: 0xD0
                  Access: RO

                                                                  Bit Fields

            31        30       29      28   27    26      25      24      23     22      21    20      19     18         17       16

       MsgVal_       MsgVa MsgVa MsgVa MsgVa MsgVa MsgVa MsgVa MsgVa MsgVa MsgVa MsgVa MsgVa MsgVa MsgVa                       MsgVal_
          31          l_30 l_29 l_28 l_27 l_26 l_25 l_24 l_23 l_22 l_21 l_20 l_19 l_18 l_17                                       16
        RO 0x0        RO        RO     RO    RO    RO      RO     RO      RO      RO      RO    RO      RO    RO       RO      RO 0x0
                     0x0       0x0    0x0   0x0   0x0     0x0    0x0     0x0     0x0     0x0   0x0     0x0   0x0      0x0

            15        14       13      12   11    10       9      8        7      6       5     4       3     2          1        0

       MsgVal_       MsgVa MsgVa MsgVa MsgVa MsgVa MsgVa MsgVa MsgVa MsgVa MsgVa MsgVa MsgVa MsgVa MsgVa                      MsgVal_0
          15          l_14 l_13 l_12 l_11 l_10      l_9   l_8   l_7   l_6   l_5   l_4   l_3   l_2   l_1
                                                                                                                               RO 0x0
        RO 0x0        RO        RO     RO    RO    RO      RO     RO      RO      RO      RO    RO      RO    RO       RO
                     0x0       0x0    0x0   0x0   0x0     0x0    0x0     0x0     0x0     0x0   0x0     0x0   0x0      0x0



            MOVALD Fields

            Bit                     Name                                   Description                             Access      Reset
          31         MsgVal_31                    Message valid bits for Message Objects 97 to 128.                 RO          0x0
                                                  Array index i corresponds to Message Object i+97.

                                                  Value                        Description
                                                  0x0     The Message Object is ignored by the
                                                          Message Handler.
                                                  0x1     The Message Object is configured and should
                                                          be considered by the Message Handler.

          30         MsgVal_30                    Message valid bits for Message Objects 97 to 128.                 RO          0x0
                                                  Array index i corresponds to Message Object i+97.

                                                  Value                        Description
                                                  0x0     The Message Object is ignored by the
                                                          Message Handler.
                                                  0x1     The Message Object is configured and should
                                                          be considered by the Message Handler.




Altera Corporation                                                                                                        CAN Controller

                                                                                                                      Send Feedback
<!-- p.26-199 (pdf 3382) -->
cv_5v4
2020.02.28                                                                              MOVALD      26-199

             Bit           Name                        Description                      Access     Reset
             29    MsgVal_29      Message valid bits for Message Objects 97 to 128.       RO        0x0
                                  Array index i corresponds to Message Object i+97.

                                  Value                   Description
                                  0x0     The Message Object is ignored by the
                                          Message Handler.
                                  0x1     The Message Object is configured and should
                                          be considered by the Message Handler.

             28    MsgVal_28      Message valid bits for Message Objects 97 to 128.       RO        0x0
                                  Array index i corresponds to Message Object i+97.

                                  Value                   Description
                                  0x0     The Message Object is ignored by the
                                          Message Handler.
                                  0x1     The Message Object is configured and should
                                          be considered by the Message Handler.

             27    MsgVal_27      Message valid bits for Message Objects 97 to 128.       RO        0x0
                                  Array index i corresponds to Message Object i+97.

                                  Value                   Description
                                  0x0     The Message Object is ignored by the
                                          Message Handler.
                                  0x1     The Message Object is configured and should
                                          be considered by the Message Handler.

             26    MsgVal_26      Message valid bits for Message Objects 97 to 128.       RO        0x0
                                  Array index i corresponds to Message Object i+97.

                                  Value                   Description
                                  0x0     The Message Object is ignored by the
                                          Message Handler.
                                  0x1     The Message Object is configured and should
                                          be considered by the Message Handler.




 CAN Controller                                                                            Altera Corporation

         Send Feedback
<!-- p.26-200 (pdf 3383) -->
                                                                                                         cv_5v4
   26-200         MOVALD                                                                              2020.02.28

            Bit              Name                        Description                      Access     Reset
          25         MsgVal_25      Message valid bits for Message Objects 97 to 128.      RO         0x0
                                    Array index i corresponds to Message Object i+97.

                                    Value                   Description
                                    0x0     The Message Object is ignored by the
                                            Message Handler.
                                    0x1     The Message Object is configured and should
                                            be considered by the Message Handler.

          24         MsgVal_24      Message valid bits for Message Objects 97 to 128.      RO         0x0
                                    Array index i corresponds to Message Object i+97.

                                    Value                   Description
                                    0x0     The Message Object is ignored by the
                                            Message Handler.
                                    0x1     The Message Object is configured and should
                                            be considered by the Message Handler.

          23         MsgVal_23      Message valid bits for Message Objects 97 to 128.      RO         0x0
                                    Array index i corresponds to Message Object i+97.

                                    Value                   Description
                                    0x0     The Message Object is ignored by the
                                            Message Handler.
                                    0x1     The Message Object is configured and should
                                            be considered by the Message Handler.

          22         MsgVal_22      Message valid bits for Message Objects 97 to 128.      RO         0x0
                                    Array index i corresponds to Message Object i+97.

                                    Value                   Description
                                    0x0     The Message Object is ignored by the
                                            Message Handler.
                                    0x1     The Message Object is configured and should
                                            be considered by the Message Handler.




Altera Corporation                                                                              CAN Controller

                                                                                             Send Feedback
<!-- p.26-201 (pdf 3384) -->
cv_5v4
2020.02.28                                                                              MOVALD      26-201

             Bit           Name                        Description                      Access     Reset
             21    MsgVal_21      Message valid bits for Message Objects 97 to 128.       RO        0x0
                                  Array index i corresponds to Message Object i+97.

                                  Value                   Description
                                  0x0     The Message Object is ignored by the
                                          Message Handler.
                                  0x1     The Message Object is configured and should
                                          be considered by the Message Handler.

             20    MsgVal_20      Message valid bits for Message Objects 97 to 128.       RO        0x0
                                  Array index i corresponds to Message Object i+97.

                                  Value                   Description
                                  0x0     The Message Object is ignored by the
                                          Message Handler.
                                  0x1     The Message Object is configured and should
                                          be considered by the Message Handler.

             19    MsgVal_19      Message valid bits for Message Objects 97 to 128.       RO        0x0
                                  Array index i corresponds to Message Object i+97.

                                  Value                   Description
                                  0x0     The Message Object is ignored by the
                                          Message Handler.
                                  0x1     The Message Object is configured and should
                                          be considered by the Message Handler.

             18    MsgVal_18      Message valid bits for Message Objects 97 to 128.       RO        0x0
                                  Array index i corresponds to Message Object i+97.

                                  Value                   Description
                                  0x0     The Message Object is ignored by the
                                          Message Handler.
                                  0x1     The Message Object is configured and should
                                          be considered by the Message Handler.




 CAN Controller                                                                            Altera Corporation

         Send Feedback
<!-- p.26-202 (pdf 3385) -->
                                                                                                         cv_5v4
   26-202         MOVALD                                                                              2020.02.28

            Bit              Name                        Description                      Access     Reset
          17         MsgVal_17      Message valid bits for Message Objects 97 to 128.      RO         0x0
                                    Array index i corresponds to Message Object i+97.

                                    Value                   Description
                                    0x0     The Message Object is ignored by the
                                            Message Handler.
                                    0x1     The Message Object is configured and should
                                            be considered by the Message Handler.

          16         MsgVal_16      Message valid bits for Message Objects 97 to 128.      RO         0x0
                                    Array index i corresponds to Message Object i+97.

                                    Value                   Description
                                    0x0     The Message Object is ignored by the
                                            Message Handler.
                                    0x1     The Message Object is configured and should
                                            be considered by the Message Handler.

          15         MsgVal_15      Message valid bits for Message Objects 97 to 128.      RO         0x0
                                    Array index i corresponds to Message Object i+97.

                                    Value                   Description
                                    0x0     The Message Object is ignored by the
                                            Message Handler.
                                    0x1     The Message Object is configured and should
                                            be considered by the Message Handler.

          14         MsgVal_14      Message valid bits for Message Objects 97 to 128.      RO         0x0
                                    Array index i corresponds to Message Object i+97.

                                    Value                   Description
                                    0x0     The Message Object is ignored by the
                                            Message Handler.
                                    0x1     The Message Object is configured and should
                                            be considered by the Message Handler.




Altera Corporation                                                                              CAN Controller

                                                                                             Send Feedback
<!-- p.26-203 (pdf 3386) -->
cv_5v4
2020.02.28                                                                              MOVALD      26-203

             Bit           Name                        Description                      Access     Reset
             13    MsgVal_13      Message valid bits for Message Objects 97 to 128.       RO        0x0
                                  Array index i corresponds to Message Object i+97.

                                  Value                   Description
                                  0x0     The Message Object is ignored by the
                                          Message Handler.
                                  0x1     The Message Object is configured and should
                                          be considered by the Message Handler.

             12    MsgVal_12      Message valid bits for Message Objects 97 to 128.       RO        0x0
                                  Array index i corresponds to Message Object i+97.

                                  Value                   Description
                                  0x0     The Message Object is ignored by the
                                          Message Handler.
                                  0x1     The Message Object is configured and should
                                          be considered by the Message Handler.

             11    MsgVal_11      Message valid bits for Message Objects 97 to 128.       RO        0x0
                                  Array index i corresponds to Message Object i+97.

                                  Value                   Description
                                  0x0     The Message Object is ignored by the
                                          Message Handler.
                                  0x1     The Message Object is configured and should
                                          be considered by the Message Handler.

             10    MsgVal_10      Message valid bits for Message Objects 97 to 128.       RO        0x0
                                  Array index i corresponds to Message Object i+97.

                                  Value                   Description
                                  0x0     The Message Object is ignored by the
                                          Message Handler.
                                  0x1     The Message Object is configured and should
                                          be considered by the Message Handler.




 CAN Controller                                                                            Altera Corporation

         Send Feedback
<!-- p.26-204 (pdf 3387) -->
                                                                                                            cv_5v4
   26-204         MOVALD                                                                                 2020.02.28

            Bit                 Name                        Description                      Access     Reset
            9        MsgVal_9          Message valid bits for Message Objects 97 to 128.      RO         0x0
                                       Array index i corresponds to Message Object i+97.

                                       Value                   Description
                                       0x0     The Message Object is ignored by the
                                               Message Handler.
                                       0x1     The Message Object is configured and should
                                               be considered by the Message Handler.

            8        MsgVal_8          Message valid bits for Message Objects 97 to 128.      RO         0x0
                                       Array index i corresponds to Message Object i+97.

                                       Value                   Description
                                       0x0     The Message Object is ignored by the
                                               Message Handler.
                                       0x1     The Message Object is configured and should
                                               be considered by the Message Handler.

            7        MsgVal_7          Message valid bits for Message Objects 97 to 128.      RO         0x0
                                       Array index i corresponds to Message Object i+97.

                                       Value                   Description
                                       0x0     The Message Object is ignored by the
                                               Message Handler.
                                       0x1     The Message Object is configured and should
                                               be considered by the Message Handler.

            6        MsgVal_6          Message valid bits for Message Objects 97 to 128.      RO         0x0
                                       Array index i corresponds to Message Object i+97.

                                       Value                   Description
                                       0x0     The Message Object is ignored by the
                                               Message Handler.
                                       0x1     The Message Object is configured and should
                                               be considered by the Message Handler.




Altera Corporation                                                                                 CAN Controller

                                                                                                Send Feedback
<!-- p.26-205 (pdf 3388) -->
cv_5v4
2020.02.28                                                                                 MOVALD      26-205

             Bit              Name                        Description                      Access     Reset
             5     MsgVal_5          Message valid bits for Message Objects 97 to 128.       RO        0x0
                                     Array index i corresponds to Message Object i+97.

                                     Value                   Description
                                     0x0     The Message Object is ignored by the
                                             Message Handler.
                                     0x1     The Message Object is configured and should
                                             be considered by the Message Handler.

             4     MsgVal_4          Message valid bits for Message Objects 97 to 128.       RO        0x0
                                     Array index i corresponds to Message Object i+97.

                                     Value                   Description
                                     0x0     The Message Object is ignored by the
                                             Message Handler.
                                     0x1     The Message Object is configured and should
                                             be considered by the Message Handler.

             3     MsgVal_3          Message valid bits for Message Objects 97 to 128.       RO        0x0
                                     Array index i corresponds to Message Object i+97.

                                     Value                   Description
                                     0x0     The Message Object is ignored by the
                                             Message Handler.
                                     0x1     The Message Object is configured and should
                                             be considered by the Message Handler.

             2     MsgVal_2          Message valid bits for Message Objects 97 to 128.       RO        0x0
                                     Array index i corresponds to Message Object i+97.

                                     Value                   Description
                                     0x0     The Message Object is ignored by the
                                             Message Handler.
                                     0x1     The Message Object is configured and should
                                             be considered by the Message Handler.




 CAN Controller                                                                               Altera Corporation

         Send Feedback
<!-- p.26-206 (pdf 3389) -->
                                                                                                                           cv_5v4
   26-206         Message Interface Group Register Descriptions                                                         2020.02.28

            Bit                 Name                                     Description                       Access      Reset
            1        MsgVal_1                      Message valid bits for Message Objects 97 to 128.         RO         0x0
                                                   Array index i corresponds to Message Object i+97.

                                                    Value                   Description
                                                    0x0     The Message Object is ignored by the
                                                            Message Handler.
                                                    0x1     The Message Object is configured and should
                                                            be considered by the Message Handler.

            0        MsgVal_0                      Message valid bits for Message Objects 97 to 128.         RO         0x0
                                                   Array index i corresponds to Message Object i+97.

                                                    Value                   Description
                                                    0x0     The Message Object is ignored by the
                                                            Message Handler.
                                                    0x1     The Message Object is configured and should
                                                            be considered by the Message Handler.



      Message Interface Group Register Descriptions
                  These registers provide indirect read and write access for the host CPU to the Message RAM. Buffers the
                  data to be transferred to and from the RAM, avoiding conflicts between CPU accesses and CAN frame
                  reception/transmission. The function of the two Interface Register sets is identical. The second interface
                  register set is provided to serve application programming. Two groups of software drivers may defined,
                  each group is restricted to the use of one of the Interface Register sets. The software drivers of one group
                  may interrupt software drivers of the other group, but not of the same group. In a simple example, there is
                  one Read_Message task that uses IF1 to get received messages from the Message RAM and there is one
                  Write_Message task that uses IF2 to write messages to be transmitted into the Message RAM. Both tasks
                  may interrupt each other. Each set of Interface Registers consists controlled by their own Command
                  Registers. The Command Mask Register specifies the direction of the data transfer and which parts of a
                  Message Object will be transferred. The Command Request Register is used to select a Message Object in
                  the Message RAM as target or source for the transfer and to start the action specified in the Command
                  Mask Register.
                  Offset: 0x100




Altera Corporation                                                                                                CAN Controller

                                                                                                               Send Feedback
<!-- p.26-207 (pdf 3390) -->
cv_5v4
2020.02.28                                                           Message Interface Group Register Descriptions     26-207

              IF1CMR on page 26-208
              The control bits of the IF1/2 Command Register specify the transfer direction and select which portions of
              the Message Object should be transferred. A message transfer is started as soon as the CPU has written the
              message number to the low byte of the Command Request Register and IFxCMR.AutoInc is zero. With
              this write operation, the IFxCMR.Busy bit is automatically set to 1 to notify the CPU that a transfer is in
              progress. After a wait time of 2 to 8 HOST_CLK periods, the transfer between theInterface Register and
              the Message RAM has been completed and the IFxCMR.Busy bit is cleared to 0. The upper limit of the
              wait time occurs when the message transfer coincides with a CAN message transmission, acceptance
              filtering, or message storage. If the CPU writes to both Command Registers consecutively (requests a
              second transfer while another transfer is already in progress), the second transfer starts when the first one
              is completed. Note: While Busy bit of IF1/2 Command Register is one, IF1/2 Register Set is write
              protected.
              IF1MSK on page 26-213
              The Message Object Mask Bits together with the arbitration bits are used for acceptance filtering of
              incoming messages. Note: While IFxCMR.Busy bit is one, the IF1/2 Register Set is write protected.
              IF1ARB on page 26-215
              The Arbitration Registers ID28-0, Xtd, and Dir are used to define the identifier and type of outgoing
              messages and are used (together with the mask registers Msk28-0, MXtd, and MDir) for acceptance
              filtering of incoming messages. A received message is stored into the valid Message Object with matching
              identifier and Direction=receive (Data Frame) or Direction=transmit (Remote Frame). Extended frames
              can be stored only in Message Objects with Xtd = one, standard frames in Message Objects with Xtd =
              zero. If a received message (Data Frame or Remote Frame) matches with more than one valid Message
              Object, it is stored into that with the lowest message number.
              IF1MCTR on page 26-216
              The Interface 1 Message Control Register is one of two registers sets that define and provide status for CPU
              read and write accesses to the Message RAM. The IF1MCTR register displays message status and controls
              message interrupt enables and transfer configuration.
              IF1DA on page 26-219
              The data bytes of CAN messages are stored in the IF1/2 registers in the following order. In a CAN Data
              Frame, Data(0) is the first, Data(7) is the last byte to be transmitted or received. In CAN's serial bit stream,
              the MSB of each byte will be transmitted first.
              IF1DB on page 26-220
              The data bytes of CAN messages are stored in the IF1/2 registers in the following order. In a CAN Data
              Frame, Data(0) is the first, Data(7) is the last byte to be transmitted or received. In CAN's serial bit stream,
              the MSB of each byte will be transmitted first.




 CAN Controller                                                                                               Altera Corporation

         Send Feedback
<!-- p.26-208 (pdf 3391) -->
                                                                                                                            cv_5v4
   26-208       IF1CMR                                                                                                   2020.02.28

                IF2CMR on page 26-221
                The control bits of the IF1/2 Command Register specify the transfer direction and select which portions of
                the Message Object should be transferred. A message transfer is started as soon as the CPU has written the
                message number to the low byte of the Command Request Register and IFxCMR.AutoInc is zero. With
                this write operation, the IFxCMR.Busy bit is automatically set to 1 to notify the CPU that a transfer is in
                progress. After a wait time of 2 to 8 HOST_CLK periods, the transfer between theInterface Register and
                the Message RAM has been completed and the IFxCMR.Busy bit is cleared to 0. The upper limit of the
                wait time occurs when the message transfer coincides with a CAN message transmission, acceptance
                filtering, or message storage. If the CPU writes to both Command Registers consecutively (requests a
                second transfer while another transfer is already in progress), the second transfer starts when the first one
                is completed. Note: While Busy bit of IF1/2 Command Register is one, IF1/2 Register Set is write
                protected.
                IF2MSK on page 26-225
                The Message Object Mask Bits together with the arbitration bits are used for acceptance filtering of
                incoming messages. Note: While IFxCMR.Busy bit is one, the IF1/2 Register Set is write protected.
                IF2ARB on page 26-227
                The Arbitration Registers ID28-0, Xtd, and Dir are used to define the identifier and type of outgoing
                messages and are used (together with the mask registers Msk28-0, MXtd, and MDir) for acceptance
                filtering of incoming messages. A received message is stored into the valid Message Object with matching
                identifier and Direction=receive (Data Frame) or Direction=transmit (Remote Frame). Extended frames
                can be stored only in Message Objects with Xtd = one, standard frames in Message Objects with Xtd =
                zero. If a received message (Data Frame or Remote Frame) matches with more than one valid Message
                Object, it is stored into that with the lowest message number.
                IF2MCTR on page 26-228
                The Interface 2 Message Control Register is one of two registers sets that define and provide status for CPU
                read and write accesses to the Message RAM. The IF2MCTR register displays message status and controls
                message interrupt enables and transfer configuration.
                IF2DA on page 26-231
                The data bytes of CAN messages are stored in the IF1/2 registers in the following order. In a CAN Data
                Frame, Data(0) is the first, Data(7) is the last byte to be transmitted or received. In CAN's serial bit stream,
                the MSB of each byte will be transmitted first.
                IF2DB on page 26-232
                The data bytes of CAN messages are stored in the IF1/2 registers in the following order. In a CAN Data
                Frame, Data(0) is the first, Data(7) is the last byte to be transmitted or received. In CAN's serial bit stream,
                the MSB of each byte will be transmitted first.

            IF1CMR
                The control bits of the IF1/2 Command Register specify the transfer direction and select which portions of
                the Message Object should be transferred. A message transfer is started as soon as the CPU has written the
                message number to the low byte of the Command Request Register and IFxCMR.AutoInc is zero. With
                this write operation, the IFxCMR.Busy bit is automatically set to 1 to notify the CPU that a transfer is in
                progress. After a wait time of 2 to 8 HOST_CLK periods, the transfer between theInterface Register and
                the Message RAM has been completed and the IFxCMR.Busy bit is cleared to 0. The upper limit of the
                wait time occurs when the message transfer coincides with a CAN message transmission, acceptance
                filtering, or message storage. If the CPU writes to both Command Registers consecutively (requests a
                second transfer while another transfer is already in progress), the second transfer starts when the first one



Altera Corporation                                                                                                CAN Controller

                                                                                                                Send Feedback
<!-- p.26-209 (pdf 3392) -->
cv_5v4
2020.02.28                                                                                                            IF1CMR     26-209

                   is completed. Note: While Busy bit of IF1/2 Command Register is one, IF1/2 Register Set is write
                   protected.


                        Module Instance                           Base Address                          Register Address
             can0                                          0xFFC00000                      0xFFC00100

             can1                                          0xFFC01000                      0xFFC01100


                   Offset: 0x100
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                    Bit Fields

             31         30      29      28   27      26      25     24      23      22     21     20      19     18         17     16

             Reserved        ClrAu                Reserved                WR1RD    Mask    Arb   Contr ClrIn TxRqs DataA         DataB
                             toInc                                          0                      ol   tPnd tNewD
                                                                                     RW     RW                       RW          RW 0x0
                                                                                                               at
                                 RW                                         RW      0x0    0x0     RW     RW        0x0
                                0x0                                        0x0                    0x0    0x0   RW
                                                                                                              0x0

             15         14      13      12   11      10      9      8        7       6      5     4       3      2          1      0

         Busy        DMAac AutoI                  Reserved                                             MONum
                      tive   nc
        RO 0x0                                                                                         RW 0x1
                       RW        RW
                      0x0       0x0



             IF1CMR Fields

             Bit                     Name                                    Description                              Access     Reset
             29      ClrAutoInc                     Clear the AutoInc bit without starting a transfer                  RW         0x0

                                                     Value                        Description
                                                     0x0     Has no effect to the other Bits of this Register.
                                                     0x1     Clear the AutoInc bit without starting a
                                                             transfer, all other bits will be ignored.




 CAN Controller                                                                                                         Altera Corporation

         Send Feedback
<!-- p.26-210 (pdf 3393) -->
                                                                                                              cv_5v4
   26-210         IF1CMR                                                                                   2020.02.28

            Bit                Name                        Description                         Access     Reset
          23         WR1RD0           Write / Read Transfer                                     RW         0x0

                                      Value                    Description
                                      0x0     Transfer data from the Message Object
                                              addressed by IFxCMR.MONum into the
                                              selected IFx Message Buffer Registers.
                                      0x1     Transfer data from the selected IFx Message
                                              Buffer Registers to the Message Object
                                              addressed by IFxCMR.MONum.

          22         Mask             Write Direction: 0= Mask bits unchanged. 1= transfer      RW         0x0
                                      Identifier Mask + MDir + MXtd to Message Object.
                                      Read Direction: 0= Mask bits unchanged. 1= transfer
                                      Identifier Mask + MDir + MXtd to IFxMSK Register.

          21         Arb              Write Direction: 0= Arbitration bits unchanged. 1=        RW         0x0
                                      transfer Identifier + Dir + Xtd + MsgVal to Message
                                      Object. Read Direction: 0= Arbitration bits
                                      unchanged. 1= transfer Identifier + Dir + Xtd +
                                      MsgVal to IFxARB Register.

          20         Control          Write Direction: 0= Control Bits unchanged. 1=            RW         0x0
                                      transfer Control Bits to Message Object. Note: If
                                      IFxCMR.TxRqst/NewDat bit is set, bits
                                      IFxMCTR.TxRqst and IFxMCTR.NewDat will be
                                      ignored. Read Direction: 0= Control Bits unchanged.
                                      1= transfer Control Bits to IFxMCTR Register.

          19         ClrIntPnd        Write Direction: Has no influence to Message Object       RW         0x0
                                      at write transfer. Note: When writing to a Message
                                      Object, this bit is ignored and copying of IntPnd flag
                                      from IFx Control Register to Message RAM could
                                      only be controlled by IFxMTR.IntPnd bit. Read
                                      Direction: 0= IntPnd bit remains unchanged. 1= clear
                                      IntPnd bit in the Message Object.




Altera Corporation                                                                                   CAN Controller

                                                                                                  Send Feedback
<!-- p.26-211 (pdf 3394) -->
cv_5v4
2020.02.28                                                                                IF1CMR     26-211

             Bit           Name                        Description                        Access    Reset
             18    TxRqstNewDat   Write Direction: 0= TxRqst and NewDat bit will be        RW        0x0
                                  handled according IFxMCTR.NewDat bit and
                                  IFxMCTR.TxRqst bit. 1= set TxRqst and NewDat in
                                  Message Object to one Note: If a CAN transmission is
                                  requested by setting IFxCMR.TxRqst/NewDat, the
                                  TxRqst and NewDat bits in the Message Object will
                                  be set to one independently of the values in
                                  IFxMCTR. Read Direction: 0= NewDat bit remains
                                  unchanged. 1= clear NewDat bit in the Message
                                  Object. Note: A read access to a Message Object can
                                  be combined with the reset of the control bits IntPnd
                                  and NewDat. The values of these bits transferred to
                                  the IFxMCTR always reflect the status before
                                  resetting them.

             17    DataA          Write Direction: 0= Data Bytes 0-3 unchanged. 1=         RW        0x0
                                  transfer Data Bytes 0-3 to Message Object. Read
                                  Direction: 0= Data Bytes 0-3 unchanged. 1= transfer
                                  Data Bytes 0-3 to IFxDA.

             16    DataB          Write Direction: 0= Data Bytes 4-7 unchanged. 1=         RW        0x0
                                  transfer Data Bytes 4-7 to Message Object. Read
                                  Direction: 0= Data Bytes 4-7 unchanged. 1= transfer
                                  Data Bytes 4-7 to IFxDB. Note: The speed of the
                                  message transfer does not depend on how many bytes
                                  are transferred.

             15    Busy           Busy Flag                                                RO        0x0

                                  Value                    Description
                                  0x0     Set to zero when read/write action has
                                          finished.
                                  0x1     Set to one when writing to the
                                          IFxCMR.MONum. While bit is one, IFx
                                          Register Set is write protected.




 CAN Controller                                                                             Altera Corporation

         Send Feedback
<!-- p.26-212 (pdf 3395) -->
                                                                                                             cv_5v4
   26-212         IF1CMR                                                                                  2020.02.28

            Bit              Name                         Description                         Access     Reset
          14         DMAactive      Activation of DMA feature for subsequent internal          RW         0x0
                                    IFx Register Set

                                    Value                    Description
                                    0x0     DMA line leaves passive, independent of IFx
                                            activities.
                                    0x1     By writing to the Command Request Register,
                                            an internal transfer of Message Object Data
                                            between RAM and IFx will be initiated.
                                            When this transfer is complete and
                                            DMAactive bit was set, the CAN_IFxDMA
                                            line gets active. The DMAactive bit and port
                                            CAN_IFxDMA are staying active until first
                                            read or write access to one of the IFx
                                            registers. If AutoInc is set DMAactive will be
                                            left active, otherwise the bit is reset. Note:
                                            Due to auto reset feature of DMAactive bit if
                                            AutoInc is inactive, this bit has to be set for
                                            each subsequent DMA cycle separately. DMA
                                            line has to be enabled in CAN Control
                                            Register.




Altera Corporation                                                                                  CAN Controller

                                                                                                 Send Feedback
<!-- p.26-213 (pdf 3396) -->
cv_5v4
2020.02.28                                                                                                    IF1MSK     26-213

             Bit              Name                                     Description                            Access    Reset
             13     AutoInc                     Automatic Increment of Message Object Number The               RW        0x0
                                                behavior of the Message Object Number increment
                                                depends on the Transfer Direction,
                                                IFxCMR.WR1RD0. * Read: The first transfer will be
                                                initiated (Busy Bit will set) at write of
                                                IFxCMR.MONum. The Message Object Number will
                                                be incremented and the next Message Object will be
                                                transferred from Message Object RAM to Interface
                                                Registers after a read access of Data-Byte 7. * Write:
                                                The first as well as each other transfer will be started
                                                after write access to Data- Byte7. The Message Object
                                                Number will be incremented after successful transfer
                                                from the Interface Registers to the Message Object
                                                RAM. Always after successful transfer the Busy Bit
                                                will be reset. In combination with DMAactive the
                                                port CAN_IFxDMA is set, too. Note: If the direction
                                                is configured as Read a write access to Data-Byte 7
                                                will not start any transfer, as well as if the direction is
                                                configured as Write a read access to Data-Byte 7 will
                                                not start any transfer. At transfer direction Read each
                                                read of Data-Byte 7 will start a transfer until
                                                IFxCMR.AutoInc is reset. To aware of resetting a
                                                NewDat bit of the following message object, the
                                                application has to reset IFxCMR.AutoInc before
                                                reading the Data-Byte 7 of the last message object
                                                which will be read.

                                                Value                      Description
                                                0x0     AutoIncrement of Message Object Number
                                                        disabled.
                                                0x1     AutoIncrement of Message Object Number
                                                        enabled.

             7:0    MONum                       0x01-0x80 Valid Message Number, the Message                    RW        0x1
                                                Object in the Message RAM is selected for data
                                                transfer (up to 128 MsgObj). 0x00 Not a valid
                                                Message Number, interpreted as 0x80. 0x81-0xFF Not
                                                a valid Message Number, interpreted as 0x01-0x7F.
                                                Note: When an invalid Message Number is written to
                                                IFxCMR.MONum which is higher than the last
                                                Message Object number, a modulo addressing will
                                                occur.When e.g. accessing Message Object 33 in a
                                                CAN module with 32 Message Objects only, the
                                                Message Object 1 will be accessed instead.


             IF1MSK
                The Message Object Mask Bits together with the arbitration bits are used for acceptance filtering of
                incoming messages. Note: While IFxCMR.Busy bit is one, the IF1/2 Register Set is write protected.


 CAN Controller                                                                                                 Altera Corporation

         Send Feedback
<!-- p.26-214 (pdf 3397) -->
                                                                                                                                        cv_5v4
   26-214         IF1MSK                                                                                                             2020.02.28

                      Module Instance                         Base Address                                 Register Address
            can0                                       0xFFC00000                             0xFFC00104

            can1                                       0xFFC01000                             0xFFC01104


                  Offset: 0x104
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                 Bit Fields

            31        30       29      28   27   26      25     24         23      22         21    20      19     18         17       16

         MXtd        MDir   Reser                                                       Msk
                             ved
        RW 0x1        RW                                                        RW 0x1FFFFFFF
                     0x1

            15        14       13      12   11   10      9      8          7        6          5    4        3     2          1        0

                                                                     Msk
                                                              RW 0x1FFFFFFF



            IF1MSK Fields

            Bit                     Name                                   Description                                  Access      Reset
          31         MXtd                        When 11-bit (standard) Identifiers are used for a                       RW          0x1
                                                 Message Object, the identifiers of received Data
                                                 Frames are written into bits ID28 to ID18. For
                                                 acceptance filtering, only these bits together with
                                                 mask bits Msk28 to Msk18 are considered.

                                                 Value                           Description
                                                 0x0     The extended identifier bit (IDE) has no effect
                                                         on the acceptance filtering.
                                                 0x1     The extended identifier bit (IDE) is used for
                                                         acceptance filtering.

          30         MDir                                                                                                RW          0x1
                                                 Value                           Description
                                                 0x0     The message direction bit (Dir) has no effect
                                                         on the acceptance filtering. Handle with care
                                                         setting IFxMSK.MDir to zero.
                                                 0x1     The message direction bit (Dir) is used for
                                                         acceptance filtering.




Altera Corporation                                                                                                             CAN Controller

                                                                                                                           Send Feedback
<!-- p.26-215 (pdf 3398) -->
cv_5v4
2020.02.28                                                                                                          IF1ARB      26-215

             Bit                     Name                                 Description                               Access      Reset
         28:0        Msk                          0 = The corresponding bit in the identifier of the                 RW        0x1FFFF
                                                  message object cannot inhibit the match in the                                 FFF
                                                  acceptance filtering. 1 = The corresponding identifier
                                                  bit is used for acceptance filtering.


             IF1ARB
                 The Arbitration Registers ID28-0, Xtd, and Dir are used to define the identifier and type of outgoing
                 messages and are used (together with the mask registers Msk28-0, MXtd, and MDir) for acceptance
                 filtering of incoming messages. A received message is stored into the valid Message Object with matching
                 identifier and Direction=receive (Data Frame) or Direction=transmit (Remote Frame). Extended frames
                 can be stored only in Message Objects with Xtd = one, standard frames in Message Objects with Xtd =
                 zero. If a received message (Data Frame or Remote Frame) matches with more than one valid Message
                 Object, it is stored into that with the lowest message number.


                       Module Instance                        Base Address                             Register Address
             can0                                      0xFFC00000                         0xFFC00108

             can1                                      0xFFC01000                         0xFFC01108


                   Offset: 0x108
                   Access: RW

                                                                 Bit Fields

             31        30       29      28   27   26     25     24        23    22        21    20      19     18         17      16

        MsgVal        Xtd       Dir                                                  ID
        RW 0x0         RW        RW                                            RW 0x0
                      0x0       0x0

             15        14       13      12   11   10     9      8         7     6          5    4        3     2          1       0

                                                                     ID
                                                                 RW 0x0




 CAN Controller                                                                                                       Altera Corporation

         Send Feedback
<!-- p.26-216 (pdf 3399) -->
                                                                                                                        cv_5v4
   26-216         IF1MCTR                                                                                            2020.02.28

            IF1ARB Fields

            Bit               Name                                   Description                        Access      Reset
          31         MsgVal                    The CPU must reset the MsgVal bit of all unused            RW         0x0
                                               Messages Objects during the initialization before it
                                               resets bit Init in the CAN Control Register. MsgVal
                                               must also be reset if the Messages Object is no longer
                                               used in operation. For reconfiguration of Message
                                               Objects during normal operation.

                                               Value                    Description
                                               0x0     The Message Object is ignored by the
                                                       Message Handler.
                                               0x1     The Message Object is configured and should
                                                       be considered by the Message Handler.

          30         Xtd                       Extended Identifier                                        RW         0x0

                                               Value                    Description
                                               0x0     The 11-bit (standard) Identifier will be used
                                                       for this Message Object.
                                               0x1     The 29-bit (extended) Identifier will be used
                                                       for this Message Object.

          29         Dir                       Message Direction                                          RW         0x0

                                               Value                    Description
                                               0x0     On TxRqst, a Remote Frame with the
                                                       identifier of this Message Object is
                                                       transmitted. On reception of a Data Frame
                                                       with matching identifier, that message is
                                                       stored in this Message Object.
                                               0x1     On TxRqst, the respective Message Object is
                                                       transmitted as a Data Frame. On reception of
                                                       a Remote Frame with matching identifier, the
                                                       TxRqst bit of this Message Object is set (if
                                                       RmtEn = one).

         28:0        ID                        ID28 - ID0 29-bit Identifier (Extended Frame). ID28 -      RW         0x0
                                               ID18 11-bit Identifier (Standard Frame).


            IF1MCTR
               The Interface 1 Message Control Register is one of two registers sets that define and provide status for CPU
               read and write accesses to the Message RAM. The IF1MCTR register displays message status and controls
               message interrupt enables and transfer configuration.



Altera Corporation                                                                                             CAN Controller

                                                                                                           Send Feedback
<!-- p.26-217 (pdf 3400) -->
cv_5v4
2020.02.28                                                                                                       IF1MCTR        26-217

                       Module Instance                            Base Address                          Register Address
             can0                                          0xFFC00000                      0xFFC0010C

             can1                                          0xFFC01000                      0xFFC0110C


                   Offset: 0x10C
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                    Bit Fields

             31        30       29      28    27     26      25     24      23     22      21      20    19     18         17     16

                                                                    Reserved

             15        14       13      12    11     10      9      8        7      6       5      4      3     2          1      0

        NewDat       MsgLs IntPn UMask       TxIE   RxIE   RmtEn TxRqs     EoB          Reserved                       DLC
                        t     d                                     t
        RW 0x0                     RW         RW     RW      RW             RW                                       RW 0x0
                       RW    RW   0x0        0x0    0x0     0x0    RW      0x0
                      0x0   0x0                                   0x0



             IF1MCTR Fields

             Bit                     Name                                    Description                             Access     Reset
             15      NewDat                         New Data                                                          RW         0x0

                                                     Value                       Description
                                                     0x0     No new data has been written into the data
                                                             portion of this Message Object by the
                                                             Message Handler since last time this flag was
                                                             cleared by the CPU.
                                                     0x1     The Message Handler or the CPU has written
                                                             new data into the data portion of this
                                                             Message Object.

             14      MsgLst                         Message Lost                                                      RW         0x0

                                                     Value                       Description
                                                     0x0     No message lost since last time this bit was
                                                             reset by the CPU.
                                                     0x1     The Message Handler stored a new message
                                                             into this object when NewDat was still set,
                                                             the CPU has lost a message.




 CAN Controller                                                                                                        Altera Corporation

         Send Feedback
<!-- p.26-218 (pdf 3401) -->
                                                                                                              cv_5v4
   26-218         IF1MCTR                                                                                  2020.02.28

            Bit               Name                         Description                         Access     Reset
          13         IntPnd          Interrupt Pending                                          RW         0x0

                                     Value                      Description
                                     0x0     This message object is not the source of an
                                             interrupt.
                                     0x1     This message object is the source of an
                                             interrupt. The Interrupt Identifier in the
                                             Interrupt Register will point to this message
                                             object if there is no other interrupt source
                                             with higher priority.

          12         UMask           Use Acceptance Mask                                        RW         0x0

                                     Value                      Description
                                     0x0     Acceptance formula1: (RTRRx == ~DIR) &&
                                             (IDERx == IDE) && (IDRx == ID)
                                     0x1     (Msk28-0, MXtd, and MDir) for acceptance
                                             filtering, formula: ((RTRRx & MDIR) ==
                                             (~DIR & MDIR)) && ((IDERx & MXtd) ==
                                             (IDE & MXtd)) && ((IDRx & Msk) == (ID &
                                             Msk)) Note: If the UMask bit is set to one, the
                                             Message Object's mask bits have to be
                                             programmed during initialization of the
                                             Message Object before MsgVal is set to one.

          11         TxIE            Transmit Interrupt Enable                                  RW         0x0

                                     Value                      Description
                                     0x0     IntPnd will be left unchanged after the
                                             successful transmission of a frame.
                                     0x1     IntPnd will be set after a successful transmis‐
                                             sion of a frame.

          10         RxIE            Receive Interrupt Enable                                   RW         0x0

                                     Value                      Description
                                     0x0     IntPnd will be left unchanged after the
                                             successful reception of a frame.
                                     0x1     IntPnd will be set after a successful reception
                                             of a frame.




Altera Corporation                                                                                   CAN Controller

                                                                                                  Send Feedback
<!-- p.26-219 (pdf 3402) -->
cv_5v4
2020.02.28                                                                                                    IF1DA      26-219

             Bit               Name                                    Description                           Access     Reset
             9      RmtEn                        Remote Enable                                                 RW        0x0

                                                  Value                    Description
                                                  0x0     At the reception of a Remote Frame, TxRqst
                                                          is left unchanged.
                                                  0x1     At the reception of a Remote Frame, TxRqst
                                                          is set.

             8      TxRqst                       Transmit Request                                              RW        0x0

                                                  Value                    Description
                                                  0x0     This Message Object is not waiting for
                                                          transmission.
                                                  0x1     The transmission of this Message Object is
                                                          requested and is not yet done.

             7      EoB                          Note: This bit is used to concatenate two or more             RW        0x0
                                                 Message Objects (up to 128) to build a FIFO Buffer.
                                                 For single Message Objects (not belonging to a FIFO
                                                 Buffer) this bit must always be set to one.

                                                  Value                    Description
                                                  0x0     Message Object belongs to a FIFO Buffer
                                                          Block and is not the last Message Object of
                                                          that FIFO Buffer Block.
                                                  0x1     Single Message Object or last Message Object
                                                          of a FIFO Buffer Block.

             3:0    DLC                          0-8 Data Frame has 0-8 data bytes. 9-15 Data Frame            RW        0x0
                                                 has 8 data bytes. Note: The Data Length Code of a
                                                 Message Object must be defined the same as in all the
                                                 corresponding objects with the same identifier at
                                                 other nodes. When the Message Handler stores a data
                                                 frame, it will write the DLC to the value given by the
                                                 received message.


             IF1DA
                The data bytes of CAN messages are stored in the IF1/2 registers in the following order. In a CAN Data
                Frame, Data(0) is the first, Data(7) is the last byte to be transmitted or received. In CAN's serial bit stream,
                the MSB of each byte will be transmitted first.


                      Module Instance                         Base Address                         Register Address
             can0                                       0xFFC00000                   0xFFC00110



 CAN Controller                                                                                                 Altera Corporation

         Send Feedback
<!-- p.26-220 (pdf 3403) -->
                                                                                                                                   cv_5v4
   26-220         IF1DB                                                                                                         2020.02.28

                      Module Instance                           Base Address                          Register Address
            can1                                         0xFFC01000                      0xFFC01110


                  Offset: 0x110
                  Access: RW

                                                                  Bit Fields

            31        30       29      28      27   26     25     24      23     22      21    20      19     18         17       16

                                      Data3                                                         Data2
                                      RW 0x0                                                        RW 0x0

            15        14       13      12      11   10     9      8        7     6        5    4        3     2          1        0

                                      Data1                                                         Data0
                                      RW 0x0                                                        RW 0x0



            IF1DA Fields

            Bit                     Name                                   Description                             Access      Reset
        31:24        Data3                          4th data byte of a CAN Data Frame                               RW          0x0

        23:16        Data2                          3rd data byte of a CAN Data Frame                               RW          0x0

         15:8        Data1                          2nd data byte of a CAN Data Frame                               RW          0x0

          7:0        Data0                          1st data byte of a CAN Data Frame                               RW          0x0



            IF1DB
               The data bytes of CAN messages are stored in the IF1/2 registers in the following order. In a CAN Data
               Frame, Data(0) is the first, Data(7) is the last byte to be transmitted or received. In CAN's serial bit stream,
               the MSB of each byte will be transmitted first.


                      Module Instance                           Base Address                          Register Address
            can0                                         0xFFC00000                      0xFFC00114

            can1                                         0xFFC01000                      0xFFC01114


                  Offset: 0x114
                  Access: RW




Altera Corporation                                                                                                        CAN Controller

                                                                                                                      Send Feedback
<!-- p.26-221 (pdf 3404) -->
cv_5v4
2020.02.28                                                                                                          IF2CMR     26-221

                                                                   Bit Fields

             31        30       29      28      27   26     25     24      23     22      21    20      19     18         17     16

                                       Data7                                                         Data6
                                       RW 0x0                                                        RW 0x0

             15        14       13      12      11   10     9      8        7     6        5    4        3     2          1      0

                                       Data5                                                         Data4
                                       RW 0x0                                                        RW 0x0



             IF1DB Fields

             Bit                     Name                                   Description                             Access     Reset
         31:24       Data7                           8th data byte of a CAN Data Frame                               RW         0x0

         23:16       Data6                           7th data byte of a CAN Data Frame                               RW         0x0

         15:8        Data5                           6th data byte of a CAN Data Frame                               RW         0x0

             7:0     Data4                           5th data byte of a CAN Data Frame                               RW         0x0



             IF2CMR
                 The control bits of the IF1/2 Command Register specify the transfer direction and select which portions of
                 the Message Object should be transferred. A message transfer is started as soon as the CPU has written the
                 message number to the low byte of the Command Request Register and IFxCMR.AutoInc is zero. With
                 this write operation, the IFxCMR.Busy bit is automatically set to 1 to notify the CPU that a transfer is in
                 progress. After a wait time of 2 to 8 HOST_CLK periods, the transfer between theInterface Register and
                 the Message RAM has been completed and the IFxCMR.Busy bit is cleared to 0. The upper limit of the
                 wait time occurs when the message transfer coincides with a CAN message transmission, acceptance
                 filtering, or message storage. If the CPU writes to both Command Registers consecutively (requests a
                 second transfer while another transfer is already in progress), the second transfer starts when the first one
                 is completed. Note: While Busy bit of IF1/2 Command Register is one, IF1/2 Register Set is write
                 protected.


                       Module Instance                           Base Address                          Register Address
             can0                                         0xFFC00000                      0xFFC00120

             can1                                         0xFFC01000                      0xFFC01120


                   Offset: 0x120
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.



 CAN Controller                                                                                                       Altera Corporation

         Send Feedback
<!-- p.26-222 (pdf 3405) -->
                                                                                                                                    cv_5v4
   26-222         IF2CMR                                                                                                         2020.02.28

                                                                  Bit Fields

            31         30     29      28   27      26      25     24      23      22     21     20      19     18         17       16

            Reserved        ClrAu               Reserved                WR1RD    Mask    Arb   Contr ClrIn TxRqs DataA           DataB
                            toInc                                         0                      ol   tPnd tNewD
                                                                                   RW     RW                       RW           RW 0x0
                                                                                                             at
                               RW                                         RW      0x0    0x0     RW     RW        0x0
                              0x0                                        0x0                    0x0    0x0   RW
                                                                                                            0x0

            15         14     13      12   11      10      9      8        7       6      5     4       3      2          1        0

         Busy        DMAac AutoI                Reserved                                             MONum
                      tive   nc
        RO 0x0                                                                                       RW 0x1
                      RW       RW
                     0x0      0x0



            IF2CMR Fields

            Bit                    Name                                    Description                              Access      Reset
          29         ClrAutoInc                   Clear the AutoInc bit without starting a transfer                  RW          0x0

                                                   Value                        Description
                                                   0x0     Has no effect to the other Bits of this Register.
                                                   0x1     Clear the AutoInc bit without starting a
                                                           transfer, all other bits will be ignored.

          23         WR1RD0                       Write / Read Transfer                                              RW          0x0

                                                   Value                        Description
                                                   0x0     Transfer data from the Message Object
                                                           addressed by IFxCMR.MONum into the
                                                           selected IFx Message Buffer Registers.
                                                   0x1     Transfer data from the selected IFx Message
                                                           Buffer Registers to the Message Object
                                                           addressed by IFxCMR.MONum.

          22         Mask                         Write Direction: 0= Mask bits unchanged. 1= transfer               RW          0x0
                                                  Identifier Mask + MDir + MXtd to Message Object.
                                                  Read Direction: 0= Mask bits unchanged. 1= transfer
                                                  Identifier Mask + MDir + MXtd to IFxMSK Register.

          21         Arb                          Write Direction: 0= Arbitration bits unchanged. 1=                 RW          0x0
                                                  transfer Identifier + Dir + Xtd + MsgVal to Message
                                                  Object. Read Direction: 0= Arbitration bits
                                                  unchanged. 1= transfer Identifier + Dir + Xtd +
                                                  MsgVal to IFxARB Register.




Altera Corporation                                                                                                         CAN Controller

                                                                                                                       Send Feedback
<!-- p.26-223 (pdf 3406) -->
cv_5v4
2020.02.28                                                                                   IF2CMR     26-223

             Bit             Name                        Description                         Access    Reset
             20    Control          Write Direction: 0= Control Bits unchanged. 1=            RW        0x0
                                    transfer Control Bits to Message Object. Note: If
                                    IFxCMR.TxRqst/NewDat bit is set, bits
                                    IFxMCTR.TxRqst and IFxMCTR.NewDat will be
                                    ignored. Read Direction: 0= Control Bits unchanged.
                                    1= transfer Control Bits to IFxMCTR Register.

             19    ClrIntPnd        Write Direction: Has no influence to Message Object       RW        0x0
                                    at write transfer. Note: When writing to a Message
                                    Object, this bit is ignored and copying of IntPnd flag
                                    from IFx Control Register to Message RAM could
                                    only be controlled by IFxMTR.IntPnd bit. Read
                                    Direction: 0= IntPnd bit remains unchanged. 1= clear
                                    IntPnd bit in the Message Object.

             18    TxRqstNewDat     Write Direction: 0= TxRqst and NewDat bit will be         RW        0x0
                                    handled according IFxMCTR.NewDat bit and
                                    IFxMCTR.TxRqst bit. 1= set TxRqst and NewDat in
                                    Message Object to one Note: If a CAN transmission is
                                    requested by setting IFxCMR.TxRqst/NewDat, the
                                    TxRqst and NewDat bits in the Message Object will
                                    be set to one independently of the values in
                                    IFxMCTR. Read Direction: 0= NewDat bit remains
                                    unchanged. 1= clear NewDat bit in the Message
                                    Object. Note: A read access to a Message Object can
                                    be combined with the reset of the control bits IntPnd
                                    and NewDat. The values of these bits transferred to
                                    the IFxMCTR always reflect the status before
                                    resetting them.

             17    DataA            Write Direction: 0= Data Bytes 0-3 unchanged. 1=          RW        0x0
                                    transfer Data Bytes 0-3 to Message Object. Read
                                    Direction: 0= Data Bytes 0-3 unchanged. 1= transfer
                                    Data Bytes 0-3 to IFxDA.

             16    DataB            Write Direction: 0= Data Bytes 4-7 unchanged. 1=          RW        0x0
                                    transfer Data Bytes 4-7 to Message Object. Read
                                    Direction: 0= Data Bytes 4-7 unchanged. 1= transfer
                                    Data Bytes 4-7 to IFxDB. Note: The speed of the
                                    message transfer does not depend on how many bytes
                                    are transferred.




 CAN Controller                                                                                Altera Corporation

         Send Feedback
<!-- p.26-224 (pdf 3407) -->
                                                                                                             cv_5v4
   26-224         IF2CMR                                                                                  2020.02.28

            Bit              Name                         Description                         Access     Reset
          15         Busy           Busy Flag                                                  RO         0x0

                                    Value                    Description
                                    0x0     Set to zero when read/write action has
                                            finished.
                                    0x1     Set to one when writing to the
                                            IFxCMR.MONum. While bit is one, IFx
                                            Register Set is write protected.

          14         DMAactive      Activation of DMA feature for subsequent internal          RW         0x0
                                    IFx Register Set

                                    Value                    Description
                                    0x0     DMA line leaves passive, independent of IFx
                                            activities.
                                    0x1     By writing to the Command Request Register,
                                            an internal transfer of Message Object Data
                                            between RAM and IFx will be initiated.
                                            When this transfer is complete and
                                            DMAactive bit was set, the CAN_IFxDMA
                                            line gets active. The DMAactive bit and port
                                            CAN_IFxDMA are staying active until first
                                            read or write access to one of the IFx
                                            registers. If AutoInc is set DMAactive will be
                                            left active, otherwise the bit is reset. Note:
                                            Due to auto reset feature of DMAactive bit if
                                            AutoInc is inactive, this bit has to be set for
                                            each subsequent DMA cycle separately. DMA
                                            line has to be enabled in CAN Control
                                            Register.




Altera Corporation                                                                                  CAN Controller

                                                                                                 Send Feedback
<!-- p.26-225 (pdf 3408) -->
cv_5v4
2020.02.28                                                                                                    IF2MSK     26-225

             Bit              Name                                     Description                            Access    Reset
             13     AutoInc                     Automatic Increment of Message Object Number The               RW        0x0
                                                behavior of the Message Object Number increment
                                                depends on the Transfer Direction,
                                                IFxCMR.WR1RD0. * Read: The first transfer will be
                                                initiated (Busy Bit will set) at write of
                                                IFxCMR.MONum. The Message Object Number will
                                                be incremented and the next Message Object will be
                                                transferred from Message Object RAM to Interface
                                                Registers after a read access of Data-Byte 7. * Write:
                                                The first as well as each other transfer will be started
                                                after write access to Data- Byte7. The Message Object
                                                Number will be incremented after successful transfer
                                                from the Interface Registers to the Message Object
                                                RAM. Always after successful transfer the Busy Bit
                                                will be reset. In combination with DMAactive the
                                                port CAN_IFxDMA is set, too. Note: If the direction
                                                is configured as Read a write access to Data-Byte 7
                                                will not start any transfer, as well as if the direction is
                                                configured as Write a read access to Data-Byte 7 will
                                                not start any transfer. At transfer direction Read each
                                                read of Data-Byte 7 will start a transfer until
                                                IFxCMR.AutoInc is reset. To aware of resetting a
                                                NewDat bit of the following message object, the
                                                application has to reset IFxCMR.AutoInc before
                                                reading the Data-Byte 7 of the last message object
                                                which will be read.

                                                Value                      Description
                                                0x0     AutoIncrement of Message Object Number
                                                        disabled.
                                                0x1     AutoIncrement of Message Object Number
                                                        enabled.

             7:0    MONum                       0x01-0x80 Valid Message Number, the Message                    RW        0x1
                                                Object in the Message RAM is selected for data
                                                transfer (up to 128 MsgObj). 0x00 Not a valid
                                                Message Number, interpreted as 0x80. 0x81-0xFF Not
                                                a valid Message Number, interpreted as 0x01-0x7F.
                                                Note: When an invalid Message Number is written to
                                                IFxCMR.MONum which is higher than the last
                                                Message Object number, a modulo addressing will
                                                occur.When e.g. accessing Message Object 33 in a
                                                CAN module with 32 Message Objects only, the
                                                Message Object 1 will be accessed instead.


             IF2MSK
                The Message Object Mask Bits together with the arbitration bits are used for acceptance filtering of
                incoming messages. Note: While IFxCMR.Busy bit is one, the IF1/2 Register Set is write protected.


 CAN Controller                                                                                                 Altera Corporation

         Send Feedback
<!-- p.26-226 (pdf 3409) -->
                                                                                                                                        cv_5v4
   26-226         IF2MSK                                                                                                             2020.02.28

                      Module Instance                         Base Address                                 Register Address
            can0                                       0xFFC00000                             0xFFC00124

            can1                                       0xFFC01000                             0xFFC01124


                  Offset: 0x124
                  Access: RW
                  Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                             software or hardware. Any area of the memory map that is not explicitly defined as a register
                             space or accessible memory is considered reserved.

                                                                 Bit Fields

            31        30       29      28   27   26      25     24         23      22         21    20      19     18         17       16

         MXtd        MDir   Reser                                                       Msk
                             ved
        RW 0x1        RW                                                        RW 0x1FFFFFFF
                     0x1

            15        14       13      12   11   10      9      8          7        6          5    4        3     2          1        0

                                                                     Msk
                                                              RW 0x1FFFFFFF



            IF2MSK Fields

            Bit                     Name                                   Description                                  Access      Reset
          31         MXtd                        When 11-bit (standard) Identifiers are used for a                       RW          0x1
                                                 Message Object, the identifiers of received Data
                                                 Frames are written into bits ID28 to ID18. For
                                                 acceptance filtering, only these bits together with
                                                 mask bits Msk28 to Msk18 are considered.

                                                 Value                           Description
                                                 0x0     The extended identifier bit (IDE) has no effect
                                                         on the acceptance filtering.
                                                 0x1     The extended identifier bit (IDE) is used for
                                                         acceptance filtering.

          30         MDir                                                                                                RW          0x1
                                                 Value                           Description
                                                 0x0     The message direction bit (Dir) has no effect
                                                         on the acceptance filtering. Handle with care
                                                         setting IFxMSK.MDir to zero.
                                                 0x1     The message direction bit (Dir) is used for
                                                         acceptance filtering.




Altera Corporation                                                                                                             CAN Controller

                                                                                                                           Send Feedback
<!-- p.26-227 (pdf 3410) -->
cv_5v4
2020.02.28                                                                                                          IF2ARB      26-227

             Bit                     Name                                 Description                               Access      Reset
         28:0        Msk                          0 = The corresponding bit in the identifier of the                 RW        0x1FFFF
                                                  message object cannot inhibit the match in the                                 FFF
                                                  acceptance filtering. 1 = The corresponding identifier
                                                  bit is used for acceptance filtering.


             IF2ARB
                 The Arbitration Registers ID28-0, Xtd, and Dir are used to define the identifier and type of outgoing
                 messages and are used (together with the mask registers Msk28-0, MXtd, and MDir) for acceptance
                 filtering of incoming messages. A received message is stored into the valid Message Object with matching
                 identifier and Direction=receive (Data Frame) or Direction=transmit (Remote Frame). Extended frames
                 can be stored only in Message Objects with Xtd = one, standard frames in Message Objects with Xtd =
                 zero. If a received message (Data Frame or Remote Frame) matches with more than one valid Message
                 Object, it is stored into that with the lowest message number.


                       Module Instance                        Base Address                             Register Address
             can0                                      0xFFC00000                         0xFFC00128

             can1                                      0xFFC01000                         0xFFC01128


                   Offset: 0x128
                   Access: RW

                                                                 Bit Fields

             31        30       29      28   27   26     25     24        23    22        21    20      19     18         17      16

        MsgVal        Xtd       Dir                                                  ID
        RW 0x0         RW        RW                                            RW 0x0
                      0x0       0x0

             15        14       13      12   11   10     9      8         7     6          5    4        3     2          1       0

                                                                     ID
                                                                 RW 0x0




 CAN Controller                                                                                                       Altera Corporation

         Send Feedback
<!-- p.26-228 (pdf 3411) -->
                                                                                                                        cv_5v4
   26-228         IF2MCTR                                                                                            2020.02.28

            IF2ARB Fields

            Bit               Name                                   Description                        Access      Reset
          31         MsgVal                    The CPU must reset the MsgVal bit of all unused            RW         0x0
                                               Messages Objects during the initialization before it
                                               resets bit Init in the CAN Control Register. MsgVal
                                               must also be reset if the Messages Object is no longer
                                               used in operation. For reconfiguration of Message
                                               Objects during normal operation.

                                               Value                    Description
                                               0x0     The Message Object is ignored by the
                                                       Message Handler.
                                               0x1     The Message Object is configured and should
                                                       be considered by the Message Handler.

          30         Xtd                       Extended Identifier                                        RW         0x0

                                               Value                    Description
                                               0x0     The 11-bit (standard) Identifier will be used
                                                       for this Message Object.
                                               0x1     The 29-bit (extended) Identifier will be used
                                                       for this Message Object.

          29         Dir                       Message Direction                                          RW         0x0

                                               Value                    Description
                                               0x0     On TxRqst, a Remote Frame with the
                                                       identifier of this Message Object is
                                                       transmitted. On reception of a Data Frame
                                                       with matching identifier, that message is
                                                       stored in this Message Object.
                                               0x1     On TxRqst, the respective Message Object is
                                                       transmitted as a Data Frame. On reception of
                                                       a Remote Frame with matching identifier, the
                                                       TxRqst bit of this Message Object is set (if
                                                       RmtEn = one).

         28:0        ID                        ID28 - ID0 29-bit Identifier (Extended Frame). ID28 -      RW         0x0
                                               ID18 11-bit Identifier (Standard Frame).


            IF2MCTR
               The Interface 2 Message Control Register is one of two registers sets that define and provide status for CPU
               read and write accesses to the Message RAM. The IF2MCTR register displays message status and controls
               message interrupt enables and transfer configuration.



Altera Corporation                                                                                             CAN Controller

                                                                                                           Send Feedback
<!-- p.26-229 (pdf 3412) -->
cv_5v4
2020.02.28                                                                                                       IF2MCTR        26-229

                       Module Instance                            Base Address                          Register Address
             can0                                          0xFFC00000                      0xFFC0012C

             can1                                          0xFFC01000                      0xFFC0112C


                   Offset: 0x12C
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                    Bit Fields

             31        30       29      28    27     26      25     24      23     22      21      20    19     18         17     16

                                                                    Reserved

             15        14       13      12    11     10      9      8        7      6       5      4      3     2          1      0

        NewDat       MsgLs IntPn UMask       TxIE   RxIE   RmtEn TxRqs     EoB          Reserved                       DLC
                        t     d                                     t
        RW 0x0                     RW         RW     RW      RW             RW                                       RW 0x0
                       RW    RW   0x0        0x0    0x0     0x0    RW      0x0
                      0x0   0x0                                   0x0



             IF2MCTR Fields

             Bit                     Name                                    Description                             Access     Reset
             15      NewDat                         New Data                                                          RW         0x0

                                                     Value                       Description
                                                     0x0     No new data has been written into the data
                                                             portion of this Message Object by the
                                                             Message Handler since last time this flag was
                                                             cleared by the CPU.
                                                     0x1     The Message Handler or the CPU has written
                                                             new data into the data portion of this
                                                             Message Object.

             14      MsgLst                         Message Lost                                                      RW         0x0

                                                     Value                       Description
                                                     0x0     No message lost since last time this bit was
                                                             reset by the CPU.
                                                     0x1     The Message Handler stored a new message
                                                             into this object when NewDat was still set,
                                                             the CPU has lost a message.




 CAN Controller                                                                                                        Altera Corporation

         Send Feedback
<!-- p.26-230 (pdf 3413) -->
                                                                                                              cv_5v4
   26-230         IF2MCTR                                                                                  2020.02.28

            Bit               Name                         Description                         Access     Reset
          13         IntPnd          Interrupt Pending                                          RW         0x0

                                     Value                      Description
                                     0x0     This message object is not the source of an
                                             interrupt.
                                     0x1     This message object is the source of an
                                             interrupt. The Interrupt Identifier in the
                                             Interrupt Register will point to this message
                                             object if there is no other interrupt source
                                             with higher priority.

          12         UMask           Use Acceptance Mask                                        RW         0x0

                                     Value                      Description
                                     0x0     Acceptance formula1: (RTRRx == ~DIR) &&
                                             (IDERx == IDE) && (IDRx == ID)
                                     0x1     (Msk28-0, MXtd, and MDir) for acceptance
                                             filtering, formula: ((RTRRx & MDIR) ==
                                             (~DIR & MDIR)) && ((IDERx & MXtd) ==
                                             (IDE & MXtd)) && ((IDRx & Msk) == (ID &
                                             Msk)) Note: If the UMask bit is set to one, the
                                             Message Object's mask bits have to be
                                             programmed during initialization of the
                                             Message Object before MsgVal is set to one.

          11         TxIE            Transmit Interrupt Enable                                  RW         0x0

                                     Value                      Description
                                     0x0     IntPnd will be left unchanged after the
                                             successful transmission of a frame.
                                     0x1     IntPnd will be set after a successful transmis‐
                                             sion of a frame.

          10         RxIE            Receive Interrupt Enable                                   RW         0x0

                                     Value                      Description
                                     0x0     IntPnd will be left unchanged after the
                                             successful reception of a frame.
                                     0x1     IntPnd will be set after a successful reception
                                             of a frame.




Altera Corporation                                                                                   CAN Controller

                                                                                                  Send Feedback
<!-- p.26-231 (pdf 3414) -->
cv_5v4
2020.02.28                                                                                                    IF2DA      26-231

             Bit               Name                                    Description                           Access     Reset
             9      RmtEn                        Remote Enable                                                 RW        0x0

                                                  Value                    Description
                                                  0x0     At the reception of a Remote Frame, TxRqst
                                                          is left unchanged.
                                                  0x1     At the reception of a Remote Frame, TxRqst
                                                          is set.

             8      TxRqst                       Transmit Request                                              RW        0x0

                                                  Value                    Description
                                                  0x0     This Message Object is not waiting for
                                                          transmission.
                                                  0x1     The transmission of this Message Object is
                                                          requested and is not yet done.

             7      EoB                          Note: This bit is used to concatenate two or more             RW        0x0
                                                 Message Objects (up to 128) to build a FIFO Buffer.
                                                 For single Message Objects (not belonging to a FIFO
                                                 Buffer) this bit must always be set to one.

                                                  Value                    Description
                                                  0x0     Message Object belongs to a FIFO Buffer
                                                          Block and is not the last Message Object of
                                                          that FIFO Buffer Block.
                                                  0x1     Single Message Object or last Message Object
                                                          of a FIFO Buffer Block.

             3:0    DLC                          0-8 Data Frame has 0-8 data bytes. 9-15 Data Frame            RW        0x0
                                                 has 8 data bytes. Note: The Data Length Code of a
                                                 Message Object must be defined the same as in all the
                                                 corresponding objects with the same identifier at
                                                 other nodes. When the Message Handler stores a data
                                                 frame, it will write the DLC to the value given by the
                                                 received message.


             IF2DA
                The data bytes of CAN messages are stored in the IF1/2 registers in the following order. In a CAN Data
                Frame, Data(0) is the first, Data(7) is the last byte to be transmitted or received. In CAN's serial bit stream,
                the MSB of each byte will be transmitted first.


                      Module Instance                         Base Address                         Register Address
             can0                                       0xFFC00000                   0xFFC00130



 CAN Controller                                                                                                 Altera Corporation

         Send Feedback
<!-- p.26-232 (pdf 3415) -->
                                                                                                                                   cv_5v4
   26-232         IF2DB                                                                                                         2020.02.28

                      Module Instance                           Base Address                          Register Address
            can1                                         0xFFC01000                      0xFFC01130


                  Offset: 0x130
                  Access: RW

                                                                  Bit Fields

            31        30       29      28      27   26     25     24      23     22      21    20      19     18         17       16

                                      Data3                                                         Data2
                                      RW 0x0                                                        RW 0x0

            15        14       13      12      11   10     9      8        7     6        5    4        3     2          1        0

                                      Data1                                                         Data0
                                      RW 0x0                                                        RW 0x0



            IF2DA Fields

            Bit                     Name                                   Description                             Access      Reset
        31:24        Data3                          4th data byte of a CAN Data Frame                               RW          0x0

        23:16        Data2                          3rd data byte of a CAN Data Frame                               RW          0x0

         15:8        Data1                          2nd data byte of a CAN Data Frame                               RW          0x0

          7:0        Data0                          1st data byte of a CAN Data Frame                               RW          0x0



            IF2DB
               The data bytes of CAN messages are stored in the IF1/2 registers in the following order. In a CAN Data
               Frame, Data(0) is the first, Data(7) is the last byte to be transmitted or received. In CAN's serial bit stream,
               the MSB of each byte will be transmitted first.


                      Module Instance                           Base Address                          Register Address
            can0                                         0xFFC00000                      0xFFC00134

            can1                                         0xFFC01000                      0xFFC01134


                  Offset: 0x134
                  Access: RW




Altera Corporation                                                                                                        CAN Controller

                                                                                                                      Send Feedback
<!-- p.26-233 (pdf 3416) -->
cv_5v4
2020.02.28                                                                            CAN Controller Revision History      26-233

                                                              Bit Fields

             31      30     29      28      27   26    25     24      23       22    21     20      19     18         17     16

                                   Data7                                                         Data6
                                   RW 0x0                                                        RW 0x0

             15      14     13      12      11   10     9     8        7       6     5      4       3      2          1      0

                                   Data5                                                         Data4
                                   RW 0x0                                                        RW 0x0



             IF2DB Fields

             Bit                 Name                                  Description                              Access     Reset
         31:24     Data7                         8th data byte of a CAN Data Frame                               RW         0x0

         23:16     Data6                         7th data byte of a CAN Data Frame                               RW         0x0

         15:8      Data5                         6th data byte of a CAN Data Frame                               RW         0x0

             7:0   Data4                         5th data byte of a CAN Data Frame                               RW         0x0




      CAN Controller Revision History

      Table 26-4: Can Controller Revision History

         Document                                                          Changes
          Version

             2015.11.02 Updated "CAN Message Transfer" section.
             2015.05.04 Maintenance release.
             2014.12.15 • Maintenance release.
                        • Added Taking the CAN Controller Out of Reset section.

             2014.06.30 Add address map and register definitions
             2014.02.28 Maintenance release
             2013.12.30 Minor formatting updates

             1.2          • Minor updates.
                          • Expanded reset section.
                          • Expanded interrupts section.




 CAN Controller                                                                                                   Altera Corporation

         Send Feedback
<!-- p.26-234 (pdf 3417) -->
                                                                                                                       cv_5v4
   26-234         CAN Controller Revision History                                                                   2020.02.28

         Document                                                    Changes
          Version

            1.1            Added block diagram and system integration, functional description, programming model,
                           and address map and register definitions sections.

            1.0            Initial release.




Altera Corporation                                                                                         CAN Controller

                                                                                                         Send Feedback
