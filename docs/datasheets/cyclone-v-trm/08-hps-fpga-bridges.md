<!-- source: cv_5v4.pdf | pdf pages 611-667 | printed pages 9-1 to 9-57 | revision 5v4 (2020.02.28, Quartus Prime 20.1) -->
<!-- cite as: chapter file + printed page, never the PDF page -->

# 9. HPS-FPGA Bridges

<!-- no printed page (pdf 611) -->
        2020.02.28
                                                                                                                  HPS-FPGA Bridges
                                                                                                                                                                             9
       cv_5v4                       Subscribe                 Send Feedback


                This chapter describes the bridges in the hard processor system (HPS) used to communicate data between
                the FPGA fabric and HPS logic. The bridges use the Advanced Microcontroller Bus Architecture (AMBA)
                Advanced eXtensible Interface (AXI) protocol, and are based on the AMBA Network Interconnect
                (NIC-301).
                The HPS contains the following HPS-FPGA bridges:
                • FPGA-to-HPS Bridge
                • HPS-to-FPGA Bridge
                • Lightweight HPS-to-FPGA Bridge

                Related Information
                • Functional Description of the FPGA-to-HPS Bridge on page 9-4
                • HPS-to-FPGA Bridge Clocks and Resets on page 9-55
                • Lightweight HPS-to-FPGA Bridge Clocks and Resets on page 9-55


    Features of the HPS-FPGA Bridges
                The HPS-FPGA bridges allow masters in the FPGA fabric to communicate with slaves in the HPS logic
                and vice versa. For example, if you implement memories or peripherals in the FPGA fabric, HPS
                components such as the MPU can access them. Components implemented in the FPGA fabric, such as the
                Nios® II processor, can also access memories and peripherals in the HPS logic.

    Table 9-1: HPS-FPGA Bridge Features

                                                                                             FPGA-to-HPS                HPS-to-FPGA                Lightweight HPS-to-
                                           Feature
                                                                                                Bridge                    Bridge                       FPGA Bridge

          Supports the AMBA AXI3 interface protocol                                                   Y                         Y                                 Y

          Implements clock crossing and manages the                                                   Y                         Y                                 Y
          transfer of data across the clock domains in the
          HPS logic and the FPGA fabric




     Intel Corporation. All rights reserved. Intel, the Intel logo, Altera, Arria, Cyclone, Enpirion, MAX, Nios, Quartus and Stratix words and logos are trademarks of
     Intel Corporation or its subsidiaries in the U.S. and/or other countries. Intel warrants performance of its FPGA and semiconductor products to current                 ISO
     specifications in accordance with Intel's standard warranty, but reserves the right to make changes to any products and services at any time without notice.        9001:2015
     Intel assumes no responsibility or liability arising out of the application or use of any information, product, or service described herein except as expressly     Registered
     agreed to in writing by Intel. Intel customers are advised to obtain the latest version of device specifications before relying on any published information
     and before placing orders for products or services.
     *Other names and brands may be claimed as the property of others.

www.altera.com
101 Innovation Drive, San Jose, CA 95134
<!-- p.9-2 (pdf 612) -->
                                                                                                                  cv_5v4
     9-2       Features of the HPS-FPGA Bridges                                                                2020.02.28

                                                               FPGA-to-HPS     HPS-to-FPGA      Lightweight HPS-to-
                               Feature
                                                                  Bridge         Bridge             FPGA Bridge

           Performs data width conversion between the HPS           Y               Y                    Y
           logic and the FPGA fabric

           Allows configuration of FPGA interface widths at         Y               Y                    N
           instantiation time


               Each bridge consists of a master-slave pair with one interface exposed to the FPGA fabric and the other
               exposed to the HPS logic. The FPGA-to-HPS bridge exposes an AXI slave interface that you can connect
               to AXI master or Avalon-MM interfaces in the FPGA fabric. The HPS-to-FPGA and lightweight HPS-to-
               FPGA bridges expose an AXI master interface that you can connect to AXI or Avalon-MM slave interfaces
               in the FPGA fabric.
               Related Information
               AXI Bridges on page 28-7
               Information about configuring the AXI bridges




Altera Corporation                                                                                    HPS-FPGA Bridges

                                                                                                       Send Feedback
<!-- p.9-3 (pdf 613) -->
cv_5v4
2020.02.28                                                     HPS-FPGA Bridges Block Diagram and System Integration         9-3



      HPS-FPGA Bridges Block Diagram and System Integration
      Figure 9-1: HPS-FPGA Bridge Connectivity
              The following figure shows the HPS-FPGA bridges in the context of the FPGA fabric and the L3
              interconnect to the HPS. Each master (M) and slave (S) interface is shown with its data width(s). The clock
              domain for each interconnect is shown in parentheses.

                                                                  FPGA Fabric

                                    32, 64, or 128 Bits                     32 Bits                  32, 64, or 128 Bits
                                      (h2f_axi_clk)                    (h2f_lw_axi_clk)                (f2h_axi_clk)
                                                       32 Bits                  32 Bits
                                  M                 (l4_mp_clk)              (l4_mp_clk) S         S
                                  AXI         S                                                   AXI
                                             AHB                                         AHB
                                            (GPV)           M        M        M         (GPV)
                            HPS-to-FPGA                    AHB       AXI     AHB              FPGA-to-HPS
                              Bridge                                                             Bridge
                                                             Lightweight
                                   S                      HPS-to-FPGA Bridge                      M
                                  AXI                                                             AXI
                                                                      S
                                                                     AXI (GPV)
                                         64 Bits                           32 Bits                       64 Bits
                                     (l3_main_clk)                      (l4_mp_clk)                  (l3_main_clk)
                                   M                                  M                            S
                                  AXI                                AXI                          AXI
                             (L3 Main Switch)             (L3 Slave Peripheral Switch)       (L3 Main Switch)
                                                               L3 Interconnect


              The HPS-to-FPGA bridge is mastered by the level 3 (L3) main switch and the lightweight HPS-to-FPGA
              bridge is mastered by the L3 slave peripheral switch.
              The FPGA-to-HPS bridge masters the L3 main switch, allowing any master implemented in the FPGA
              fabric to access most slaves in the HPS. For example, the FPGA-to-HPS bridge can access the accelerator
              coherency port (ACP) of the Cortex-A9 MPU subsystem to perform cache-coherent accesses to the
              SDRAM subsystem.
              All three bridges contain global programmers view (GPV) registers. The GPV registers control the
              behavior of the bridge. Access to the GPV registers of all three bridges is provided through the lightweight
              HPS-to-FPGA bridge.
              Related Information
              • Clocks and Resets on page 9-54
              • Functional Description of the System Interconnect
                Detailed information about connectivity, such as which masters have access to each bridge




 HPS-FPGA Bridges                                                                                                  Altera Corporation

         Send Feedback
<!-- p.9-4 (pdf 614) -->
                                                                                                                            cv_5v4
     9-4          Functional Description of the HPS-FPGA Bridges                                                         2020.02.28



      Functional Description of the HPS-FPGA Bridges
      The Global Programmers View
                  The HPS-to-FPGA bridge includes a set of registers called the GPV. The GPV provides settings to control
                  the bridge properties and behavior. Access to the GPV registers of all three bridges is provided through the
                  lightweight HPS-to-FPGA bridge.
                  The GPV registers can only be accessed by secure masters in the HPS or the FPGA fabric.

      Functional Description of the FPGA-to-HPS Bridge

                  The FPGA-to-HPS bridge provides access to the peripherals and memory in the HPS. This access is
                  available to any master implemented in the FPGA fabric. You can configure the bridge slave, which is
                  exposed to the FPGA fabric, to support 32-, 64-, or 128-bit data. The master interface of the bridge,
                  connected to the L3 interconnect, has a data width of 64 bits.

      Table 9-2: FPGA-to-HPS Bridge Properties
                  The following table lists the properties of the FPGA-to-HPS bridge, including the configurable slave
                  interface exposed to the FPGA fabric.
                     Bridge Property                         FPGA Slave Interface                 L3 Master Interface

              Data width(20)                       32, 64, or 128 bits                  64 bits

              Clock domain                         f2h_axi_clk                          l3_main_clk


              Byte address width                   32 bits                              32 bits

              ID width                             8 bits                               8 bits

              Read acceptance                      16 transactions                      16 transactions

              Write acceptance                     16 transactions                      16 transactions

              Total acceptance                     32 transactions                      32 transactions


                  The FPGA-to-HPS bridge address map contains a GPV. The GPV registers provide settings that adjust the
                  bridge slave properties when the FPGA slave interface is configured to be 32 or 128 bits wide. The slave
                  issuing capability can be adjusted, through the fn_mod register, to allow one or multiple transactions to be
                  outstanding in the HPS. The slave bypass merge feature can also be enabled, through the bypass_merge
                  bit in the fn_mod2 register. This feature ensures that the upsizing and downsizing logic does not alter any
                  transactions when the FPGA slave interface is configured to be 32 or 128 bits wide.
                  Note: It is critical to provide the correct l4_mp_clk clock to support access to the GPV, as described in
                        "GPV Clocks".

       (20)
               The bridge slave data width is user-configurable at the time you instantiate the HPS component in your
               system.


Altera Corporation                                                                                            HPS-FPGA Bridges

                                                                                                               Send Feedback
<!-- p.9-5 (pdf 615) -->
cv_5v4
2020.02.28                                                                                  FPGA-to-HPS Access to ACP      9-5

                   Related Information
                   • The Global Programmers View on page 9-4
                   • GPV Clocks on page 9-55

      FPGA-to-HPS Access to ACP
                   When the error correction code (ECC) option is enabled in the level 2 (L2) cache controller, all accesses
                   from the FPGA-to-HPS bridge to the ACP must be 64 bits wide and aligned on 8-byte boundaries after
                   up- or downsizing takes place. Ensure that the address alignment is a multiple of 8 bytes and that (burst
                   size) × (burst length) is a multiple of 8 bytes.

      FPGA-to-HPS Bridge Slave Signals
                   The FPGA-to-HPS bridge slave address channels support user-sideband signals, routed to the ACP in the
                   MPU subsystem. All the signals have a fixed width except the data and write strobes for the read and write
                   data channels. The variable width signals depend on the data width setting of the bridge.
                   The following tables list all the signals exposed by the FPGA-to-HPS slave interface to the FPGA fabric.

      Table 9-3: FPGA-to-HPS Bridge Slave Write Address Channel Signals
                    Signal                    Width        Direction                            Description
             AWID                     8 bits            Input             Write address ID

             AWADDR                   32 bits           Input             Write address

             AWLEN                    4 bits            Input             Burst length

             AWSIZE                   3 bits            Input             Burst size

             AWBURST                  2 bits            Input             Burst type

             AWLOCK                   2 bits            Input             Lock type—Valid values are 00 (normal access)
                                                                          and 01 (exclusive access)

             AWCACHE                  4 bits            Input             Cache policy type

             AWPROT                   3 bits            Input             Protection type

             AWVALID                  1 bit             Input             Write address channel valid

             AWREADY                  1 bit             Output            Write address channel ready

             AWUSER                   5 bits            Input             User sideband signals


      Table 9-4: FPGA-to-HPS Bridge Slave Write Data Channel Signals
                    Signal                    Width        Direction                            Description
             WID                      8 bits            Input             Write ID


 HPS-FPGA Bridges                                                                                                Altera Corporation

         Send Feedback
<!-- p.9-6 (pdf 616) -->
                                                                                                                      cv_5v4
     9-6         FPGA-to-HPS Bridge Slave Signals                                                                  2020.02.28

                  Signal                     Width         Direction                        Description
           WDATA                     32, 64, or 128     Input          Write data
                                     bits

           WSTRB                     4, 8, or 16 bits   Input          Write data strobes

           WLAST                     1 bit              Input          Write last data identifier

           WVALID                    1 bit              Input          Write data channel valid

           WREADY                    1 bit              Output         Write data channel ready


      Table 9-5: FPGA-to-HPS Bridge Slave Write Response Channel Signals
                  Signal                     Width         Direction                        Description
           BID                       8 bits             Output         Write response ID

           BRESP                     2 bits             Output         Write response

           BVALID                    1 bit              Output         Write response channel valid

           BREADY                    1 bit              Input          Write response channel ready


      Table 9-6: FPGA-to-HPS Bridge Slave Read Address Channel Signals
                  Signal                     Width         Direction                        Description
           ARID                      8 bits             Input          Read address ID

           ARADDR                    32 bits            Input          Read address

           ARLEN                     4 bits             Input          Burst length

           ARSIZE                    3 bits             Input          Burst size

           ARBURST                   2 bits             Input          Burst type

           ARLOCK                    2 bits             Input          Lock type—Valid values are 00 (normal access)
                                                                       and 01 (exclusive access)

           ARCACHE                   4 bits             Input          Cache policy type

           ARPROT                    3 bits             Input          Protection type

           ARVALID                   1 bit              Input          Read address channel valid

           ARREADY                   1 bit              Output         Read address channel ready



Altera Corporation                                                                                        HPS-FPGA Bridges

                                                                                                          Send Feedback
<!-- p.9-7 (pdf 617) -->
cv_5v4
2020.02.28                                                             FPGA2HPS AXI Bridge Module Address Map       9-7

                    Signal                  Width        Direction                        Description
             ARUSER                 5 bits            Input          Read user sideband signals


      Table 9-7: FPGA-to-HPS Bridge Slave Read Data Channel Signals
                    Signal                  Width        Direction                        Description
             RID                    8 bits            Output         Read ID

             RDATA                  32, 64, or 128    Output         Read data
                                    bits

             RRESP                  2 bits            Output         Read response

             RLAST                  1 bit             Output         Read last data identifier

             RVALID                 1 bit             Output         Read data channel valid

             RREADY                 1 bit             Input          Read data channel ready


      FPGA2HPS AXI Bridge Module Address Map
                   Registers in the FPGA2HPS AXI Bridge Module.
                   Base Address: 0xFF600000

             ID Register Group

                      Register               Offset   Width Acces    Reset Value                 Description
                                                              s
             periph_id_4 on page             0x1FD0    32      RO       0x4        Peripheral ID4 Register
             9-9

             periph_id_0 on page             0x1FE0    32      RO       0x1        Peripheral ID0 Register
             9-9

             periph_id_1 on page             0x1FE4    32      RO       0xB3       Peripheral ID1 Register
             9-10

             periph_id_2 on page             0x1FE8    32      RO       0x6B       Peripheral ID2 Register
             9-11

             periph_id_3 on page             0x1FEC    32      RO       0x0        Peripheral ID3 Register
             9-11

             comp_id_0 on page 9-            0x1FF0    32      RO       0xD        Component ID0 Register
             12

             comp_id_1 on page 9-            0x1FF4    32      RO       0xF0       Component ID1 Register
             13




 HPS-FPGA Bridges                                                                                         Altera Corporation

         Send Feedback
<!-- p.9-8 (pdf 618) -->
                                                                                                                       cv_5v4
     9-8       ID Register Group Register Descriptions                                                              2020.02.28

                     Register               Offset       Width Acces   Reset Value                Description
                                                                 s
           comp_id_2 on page 9-            0x1FF8         32    RO        0x5        Component ID2 Register
           13

           comp_id_3 on page 9-            0x1FFC         32    RO        0xB1       Component ID3 Register
           14


           32-bit Slave

                     Register               Offset       Width Acces   Reset Value                Description
                                                                 s
           fn_mod2 on page 9-15           0x42024         32    RW        0x0        Functionality Modification 2
                                                                                     Register
           fn_mod on page 9-16            0x42108         32    RW        0x0        Issuing Functionality Modification
                                                                                     Register


           128-bit Slave

                     Register               Offset       Width Acces   Reset Value                Description
                                                                 s
           fn_mod2 on page 9-17           0x44024         32    RW        0x0        Functionality Modification 2
                                                                                     Register
           fn_mod on page 9-18            0x44108         32    RW        0x0        Issuing Functionality Modification
                                                                                     Register


           ID Register Group Register Descriptions
               Contains registers that identify the Arm NIC-301 IP Core.
               Offset: 0x1000

               periph_id_4 on page 9-9
               JEP106 continuation code
               periph_id_0 on page 9-9
               Peripheral ID0
               periph_id_1 on page 9-10
               Peripheral ID1
               periph_id_2 on page 9-11
               Peripheral ID2
               periph_id_3 on page 9-11
               Peripheral ID3
               comp_id_0 on page 9-12
               Component ID0



Altera Corporation                                                                                         HPS-FPGA Bridges

                                                                                                            Send Feedback
<!-- p.9-9 (pdf 619) -->
cv_5v4
2020.02.28                                                                                                     periph_id_4       9-9

                   comp_id_1 on page 9-13
                   Component ID1
                   comp_id_2 on page 9-13
                   Component ID2
                   comp_id_3 on page 9-14
                   Component ID3

             periph_id_4
                 JEP106 continuation code


                       Module Instance                            Base Address                          Register Address
             fpga2hpsregs                                  0xFF600000                      0xFF601FD0


                   Offset: 0x1FD0
                   Access: RO
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                    Bit Fields

             31        30       29      28       27   26     25     24      23     22      21    20      19     18         17     16

                                                                    Reserved

             15        14       13      12       11   10     9      8        7     6        5    4        3      2         1      0

                                      Reserved                                                   periph_id_4
                                                                                                      RO 0x4



             periph_id_4 Fields

             Bit                     Name                                    Description                             Access     Reset
             7:0     periph_id_4                      JEP106 continuation code                                        RO         0x4



             periph_id_0
                 Peripheral ID0


                       Module Instance                            Base Address                          Register Address
             fpga2hpsregs                                  0xFF600000                      0xFF601FE0


                   Offset: 0x1FE0
                   Access: RO


 HPS-FPGA Bridges                                                                                                      Altera Corporation

         Send Feedback
<!-- p.9-10 (pdf 620) -->
                                                                                                                                   cv_5v4
    9-10         periph_id_1                                                                                                    2020.02.28

                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.

                                                                   Bit Fields

           31         30       29      28       27   26     25     24      23     22      21    20      19     18         17     16

                                                                   Reserved

           15         14       13      12       11   10     9      8        7     6        5    4        3     2          1      0

                                     Reserved                                                        pn7to0
                                                                                                     RO 0x1



           periph_id_0 Fields

           Bit                      Name                                    Description                             Access     Reset
           7:0       pn7to0                          Part Number [7:0]                                               RO         0x1



           periph_id_1
               Peripheral ID1


                      Module Instance                            Base Address                          Register Address
           fpga2hpsregs                                   0xFF600000                      0xFF601FE4


                 Offset: 0x1FE4
                 Access: RO
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.

                                                                   Bit Fields

           31         30       29      28       27   26     25     24      23     22      21    20      19     18         17     16

                                                                   Reserved

           15         14       13      12       11   10     9      8        7     6        5    4        3     2          1      0

                                     Reserved                                                  jep3to0_pn11to8
                                                                                                     RO 0xB3




Altera Corporation                                                                                                    HPS-FPGA Bridges

                                                                                                                       Send Feedback
<!-- p.9-11 (pdf 621) -->
cv_5v4
2020.02.28                                                                                                        periph_id_2       9-11

             periph_id_1 Fields

             Bit                     Name                                    Description                                Access     Reset
             7:0     jep3to0_pn11to8                  JEP106[3:0], Part Number [11:8]                                    RO        0xB3



             periph_id_2
                 Peripheral ID2


                       Module Instance                            Base Address                            Register Address
             fpga2hpsregs                                  0xFF600000                      0xFF601FE8


                   Offset: 0x1FE8
                   Access: RO
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                    Bit Fields

             31        30       29      28       27   26     25     24      23     22      21      20      19      18         17     16

                                                                    Reserved

             15        14       13      12       11   10     9      8        7     6        5      4        3       2         1      0

                                      Reserved                                                  rev_jepcode_jep6to4
                                                                                                        RO 0x6B



             periph_id_2 Fields

             Bit                     Name                                    Description                                Access     Reset
             7:0     rev_jepcode_jep6to4              Revision, JEP106 code flag, JEP106[6:4]                            RO        0x6B



             periph_id_3
                 Peripheral ID3


                       Module Instance                            Base Address                            Register Address
             fpga2hpsregs                                  0xFF600000                      0xFF601FEC


                   Offset: 0x1FEC
                   Access: RO


 HPS-FPGA Bridges                                                                                                         Altera Corporation

         Send Feedback
<!-- p.9-12 (pdf 622) -->
                                                                                                                                   cv_5v4
    9-12         comp_id_0                                                                                                      2020.02.28

                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.

                                                                  Bit Fields

           31         30      29      28       27   26     25     24      23     22      21    20       19     18         17     16

                                                                  Reserved

           15         14      13      12       11   10     9      8        7     6        5    4        3      2          1      0

                                    Reserved                                     rev_and                       cust_mod_num
                                                                                  RO 0x0                            RO 0x0



           periph_id_3 Fields

           Bit                     Name                                    Description                              Access     Reset
           7:4       rev_and                        Revision                                                         RO         0x0

           3:0       cust_mod_num                   Customer Model Number                                            RO         0x0



           comp_id_0
              Component ID0


                      Module Instance                           Base Address                          Register Address
           fpga2hpsregs                                  0xFF600000                      0xFF601FF0


                 Offset: 0x1FF0
                 Access: RO
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.

                                                                  Bit Fields

           31         30      29      28       27   26     25     24      23     22      21    20       19     18         17     16

                                                                  Reserved

           15         14      13      12       11   10     9      8        7     6        5    4        3      2          1      0

                                    Reserved                                                        preamble
                                                                                                     RO 0xD




Altera Corporation                                                                                                    HPS-FPGA Bridges

                                                                                                                       Send Feedback
<!-- p.9-13 (pdf 623) -->
cv_5v4
2020.02.28                                                                                                         comp_id_1        9-13

             comp_id_0 Fields

             Bit                     Name                                    Description                                Access     Reset
             7:0     preamble                         Preamble                                                           RO         0xD



             comp_id_1
                Component ID1


                       Module Instance                            Base Address                             Register Address
             fpga2hpsregs                                  0xFF600000                      0xFF601FF4


                   Offset: 0x1FF4
                   Access: RO
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                    Bit Fields

             31        30       29      28       27   26     25     24      23     22      21       20      19     18         17     16

                                                                    Reserved

             15        14       13      12       11   10     9      8        7     6        5       4        3      2         1      0

                                      Reserved                                                  genipcompcls_preamble
                                                                                                         RO 0xF0



             comp_id_1 Fields

             Bit                     Name                                    Description                                Access     Reset
             7:0     genipcompcls_preamble            Generic IP component class, Preamble                               RO        0xF0



             comp_id_2
                Component ID2


                       Module Instance                            Base Address                             Register Address
             fpga2hpsregs                                  0xFF600000                      0xFF601FF8


                   Offset: 0x1FF8
                   Access: RO


 HPS-FPGA Bridges                                                                                                         Altera Corporation

         Send Feedback
<!-- p.9-14 (pdf 624) -->
                                                                                                                                   cv_5v4
    9-14         comp_id_3                                                                                                      2020.02.28

                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.

                                                                  Bit Fields

           31         30      29      28       27   26     25     24      23     22      21    20       19     18         17     16

                                                                  Reserved

           15         14      13      12       11   10     9      8        7     6        5    4        3      2          1      0

                                    Reserved                                                        preamble
                                                                                                     RO 0x5



           comp_id_2 Fields

           Bit                     Name                                    Description                              Access     Reset
           7:0       preamble                       Preamble                                                         RO         0x5



           comp_id_3
              Component ID3


                      Module Instance                           Base Address                          Register Address
           fpga2hpsregs                                  0xFF600000                      0xFF601FFC


                 Offset: 0x1FFC
                 Access: RO
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.

                                                                  Bit Fields

           31         30      29      28       27   26     25     24      23     22      21    20       19     18         17     16

                                                                  Reserved

           15         14      13      12       11   10     9      8        7     6        5    4        3      2          1      0

                                    Reserved                                                        preamble
                                                                                                    RO 0xB1




Altera Corporation                                                                                                    HPS-FPGA Bridges

                                                                                                                       Send Feedback
<!-- p.9-15 (pdf 625) -->
cv_5v4
2020.02.28                                                                       Slave Register Group Register Descriptions       9-15

             comp_id_3 Fields

             Bit                      Name                                   Description                              Access     Reset
             7:0      preamble                     Preamble                                                            RO         0xB1



             Slave Register Group Register Descriptions
                 Registers associated with slave interfaces.
                   Offset: 0x42000

             32-bit Slave Register Descriptions
                Registers associated with the 32-bit AXI slave interface. These registers are only active when the
                FPGA2HPS AXI Bridge is configured with a 32-bit FPGA AXI slave interface.
                   Offset: 0x0

                   fn_mod2 on page 9-15
                   Controls bypass merge of upsizing/downsizing.
                   fn_mod on page 9-16
                   Sets the block issuing capability to multiple or single outstanding transactions.

             fn_mod2
                Controls bypass merge of upsizing/downsizing.


                        Module Instance                          Base Address                           Register Address
             fpga2hpsregs                               0xFF600000                         0xFF642024


                   Offset: 0x42024
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                    Bit Fields

             31        30        29      28   27   26     25        24      23     22      21    20      19      18         17     16

                                                                    Reserved

             15        14        13      12   11   10      9        8        7     6        5     4       3      2          1       0

                                                               Reserved                                                          bypass_
                                                                                                                                  merge
                                                                                                                                 RW 0x0




 HPS-FPGA Bridges                                                                                                       Altera Corporation

         Send Feedback
<!-- p.9-16 (pdf 626) -->
                                                                                                                                 cv_5v4
    9-16         fn_mod                                                                                                       2020.02.28

           fn_mod2 Fields

           Bit                     Name                                   Description                             Access     Reset
           0         bypass_merge               Controls bypass merge of upsizing/downsizing.                      RW         0x0

                                                Value                         Description
                                                0x0     The network can alter transactions.
                                                0x1     The network does not alter any transactions
                                                        that could pass through the upsizer legally
                                                        without alteration.



           fn_mod
              Sets the block issuing capability to multiple or single outstanding transactions.


                      Module Instance                        Base Address                            Register Address
           fpga2hpsregs                               0xFF600000                        0xFF642108


                 Offset: 0x42108
                 Access: RW
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.

                                                                 Bit Fields

           31         30      29      28   27   26      25       24      23     22      21    20      19     18         17     16

                                                                 Reserved

           15         14      13      12   11   10      9        8        7      6       5    4        3     2          1      0

                                                      Reserved                                                        wr       rd
                                                                                                                      RW     RW 0x0
                                                                                                                     0x0



           fn_mod Fields

           Bit                     Name                                   Description                             Access     Reset
           1         wr                                                                                            RW         0x0
                                                Value                         Description
                                                0x0     Multiple outstanding write transactions
                                                0x1     Only a single outstanding write transaction




Altera Corporation                                                                                                  HPS-FPGA Bridges

                                                                                                                     Send Feedback
<!-- p.9-17 (pdf 627) -->
cv_5v4
2020.02.28                                                                                 128-bit Slave Register Descriptions      9-17

             Bit                     Name                                    Description                                Access     Reset
             0        rd                                                                                                 RW         0x0
                                                   Value                         Description
                                                   0x0     Multiple outstanding read transactions
                                                   0x1     Only a single outstanding read transaction



             128-bit Slave Register Descriptions
                Registers associated with the 128-bit AXI slave interface. These registers are only active when the
                FPGA2HPS AXI Bridge is configured with a 128-bit FPGA AXI slave interface.
                   Offset: 0x2000

                   fn_mod2 on page 9-17
                   Controls bypass merge of upsizing/downsizing.
                   fn_mod on page 9-18
                   Sets the block issuing capability to multiple or single outstanding transactions.

             fn_mod2
                Controls bypass merge of upsizing/downsizing.


                        Module Instance                          Base Address                             Register Address
             fpga2hpsregs                                0xFF600000                        0xFF644024


                   Offset: 0x44024
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                    Bit Fields

             31        30       29      28   27    26      25       24      23     22       21      20      19     18         17     16

                                                                    Reserved

             15        14       13      12   11    10      9        8        7     6         5      4       3       2         1       0

                                                               Reserved                                                            bypass_
                                                                                                                                    merge
                                                                                                                                   RW 0x0




 HPS-FPGA Bridges                                                                                                         Altera Corporation

         Send Feedback
<!-- p.9-18 (pdf 628) -->
                                                                                                                                 cv_5v4
    9-18         fn_mod                                                                                                       2020.02.28

           fn_mod2 Fields

           Bit                     Name                                   Description                             Access     Reset
           0         bypass_merge               Controls bypass merge of upsizing/downsizing.                      RW         0x0

                                                Value                         Description
                                                0x0     The network can alter transactions.
                                                0x1     The network does not alter any transactions
                                                        that could pass through the upsizer legally
                                                        without alteration.



           fn_mod
              Sets the block issuing capability to multiple or single outstanding transactions.


                      Module Instance                        Base Address                            Register Address
           fpga2hpsregs                               0xFF600000                        0xFF644108


                 Offset: 0x44108
                 Access: RW
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.

                                                                 Bit Fields

           31         30      29      28   27   26      25       24      23     22      21    20      19     18         17     16

                                                                 Reserved

           15         14      13      12   11   10      9        8        7      6       5    4        3     2          1      0

                                                      Reserved                                                        wr       rd
                                                                                                                      RW     RW 0x0
                                                                                                                     0x0



           fn_mod Fields

           Bit                     Name                                   Description                             Access     Reset
           1         wr                                                                                            RW         0x0
                                                Value                         Description
                                                0x0     Multiple outstanding write transactions
                                                0x1     Only a single outstanding write transaction




Altera Corporation                                                                                                  HPS-FPGA Bridges

                                                                                                                     Send Feedback
<!-- p.9-19 (pdf 629) -->
cv_5v4
2020.02.28                                                             Functional Description of the HPS-to-FPGA Bridge       9-19

             Bit                  Name                                   Description                             Access      Reset
               0      rd                                                                                          RW          0x0
                                                   Value                    Description
                                                   0x0      Multiple outstanding read transactions
                                                   0x1      Only a single outstanding read transaction



      Functional Description of the HPS-to-FPGA Bridge
                   The HPS-to-FPGA bridge provides a configurable-width, high-performance master interface to the FPGA
                   fabric. The bridge provides most masters in the HPS with access to logic, peripherals, and memory
                   implemented in the FPGA. The effective size of the address space is 0x3FFF0000, or 1 gigabyte (GB) minus
                   the 64 megabytes (MB) occupied by peripherals, lightweight HPS-to-FPGA bridge, on-chip RAM, and
                   boot ROM in the HPS. You can configure the bridge master exposed to the FPGA fabric for 32-, 64-, or
                   128-bit data. The amount of address space exposed to the MPU subsystem can also be reduced through
                   the L2 cache address filtering mechanism.
                   The slave interface of the bridge in the HPS logic has a data width of 64 bits. The bridge provides width
                   adaptation and clock crossing logic that allows the logic in the FPGA to operate in any clock domain,
                   asynchronous from the HPS.
                   Note: The HPS-to-FPGA bridge is accessed if the MPU boots from the FPGA. Before the MPU boots
                         from the FPGA, the FPGA portion of the SoC device must be configured, and the HPS-to-FPGA
                         bridge must be remapped into addressable space.

      Table 9-8: HPS-to-FPGA Bridge Properties
                   The following table lists the properties of the HPS-to-FPGA bridge, including the configurable master
                   interface exposed to the FPGA fabric.
                      Bridge Property                        L3 Slave Interface                      FPGA Master Interface

               Data width (21)                    64 bits                                  32, 64, or 128 bits

               Clock domain                       l3_main_clk                              h2f_axi_clk


               Byte address width                 32 bits                                  30 bits

               ID width                           12 bits                                  12 bits

               Read acceptance                    16 transactions                          16 transactions

               Write acceptance                   16 transactions                          16 transactions

               Total acceptance                   32 transactions                          32 transactions




        (21)
                The bridge master data width is user-configurable at the time you instantiate the HPS component in your
                system.

 HPS-FPGA Bridges                                                                                                  Altera Corporation

          Send Feedback
<!-- p.9-20 (pdf 630) -->
                                                                                                                        cv_5v4
    9-20       HPS-to-FPGA Bridge Master Signals                                                                     2020.02.28

               The HPS-to-FPGA bridge’s GPV, described in "The Global Programmers View", provides settings to adjust
               the bridge master properties. The master issuing capability can be adjusted, through the fn_mod register, to
               allow one or multiple transactions to be outstanding in the FPGA fabric. The master bypass merge feature
               can also be enabled, through the bypass_merge bit in the fn_mod2 register. This feature ensures that the
               upsizing and downsizing logic does not alter any transactions when the FPGA master interface is
               configured to be 32 or 128 bits wide.
               Note: It is critical to provide the correct l4_mp_clk clock to support access to the GPV, as described in
                     "GPV Clocks".
               Related Information
               • The Global Programmers View on page 9-4
               • GPV Clocks on page 9-55
               • Functional Description of the System Interconnect
                 Detailed information about connectivity, such as which masters have access to each bridge
               • Cortex-A9 Microprocessor Unit Subsystem on page 10-1
                 Details about L2 cache address filtering
               • AXI Bridges on page 28-7
                 Information about configuring the AXI bridges

      HPS-to-FPGA Bridge Master Signals
               All the HPS-to-FPGA bridge master signals have a fixed width except the data and write strobes for the
               read and write data channels. The variable-width signals depend on the data width setting of the bridge
               interface exposed to the FPGA logic.
               The following tables list all the signals exposed by the HPS-to-FPGA master interface to the FPGA fabric.

      Table 9-9: HPS-to-FPGA Bridge Master Write Address Channel Signals
                  Signal                  Width         Direction                          Description
           AWID                   12 bits           Output            Write address ID

           AWADDR                 30 bits           Output            Write address

           AWLEN                  4 bits            Output            Burst length

           AWSIZE                 3 bits            Output            Burst size

           AWBURST                2 bits            Output            Burst type

           AWLOCK                 2 bits            Output            Lock type—Valid values are 00 (normal access)
                                                                      and 01 (exclusive access)

           AWCACHE                4 bits            Output            Cache policy type

           AWPROT                 3 bits            Output            Protection type

           AWVALID                1 bit             Output            Write address channel valid




Altera Corporation                                                                                         HPS-FPGA Bridges

                                                                                                            Send Feedback
<!-- p.9-21 (pdf 631) -->
cv_5v4
2020.02.28                                                               HPS-to-FPGA Bridge Master Signals      9-21

                    Signal            Width         Direction                        Description
             AWREADY          1 bit              Input          Write address channel ready


      Table 9-10: HPS-to-FPGA Bridge Master Write Data Channel Signals
                    Signal            Width         Direction                        Description
             WID              12 bits            Output         Write ID

             WDATA            32, 64, or 128     Output         Write data
                              bits

             WSTRB            4, 8, or 16 bits   Output         Write data strobes

             WLAST            1 bit              Output         Write last data identifier

             WVALID           1 bit              Output         Write data channel valid

             WREADY           1 bit              Input          Write data channel ready


      Table 9-11: HPS-to-FPGA Bridge Master Write Response Channel Signals
                    Signal            Width         Direction                        Description
             BID              12 bits            Input          Write response ID

             BRESP            2 bits             Input          Write response

             BVALID           1 bit              Input          Write response channel valid

             BREADY           1 bit              Output         Write response channel ready


      Table 9-12: HPS-to-FPGA Bridge Master Read Address Channel Signals
                    Signal            Width         Direction                        Description
             ARID             12 bits            Output         Read address ID

             ARADDR           30 bits            Output         Read address

             ARLEN            4 bits             Output         Burst length

             ARSIZE           3 bits             Output         Burst size

             ARBURST          2 bits             Output         Burst type

             ARLOCK           2 bits             Output         Lock type—Valid values are 00 (normal access)
                                                                and 01 (exclusive access)


 HPS-FPGA Bridges                                                                                     Altera Corporation

         Send Feedback
<!-- p.9-22 (pdf 632) -->
                                                                                                                         cv_5v4
    9-22         HPS2FPGA AXI Bridge Module Address Map                                                               2020.02.28

                  Signal                   Width          Direction                        Description
           ARCACHE                 4 bits             Output          Cache policy type

           ARPROT                  3 bits             Output          Protection type

           ARVALID                 1 bit              Output          Read address channel valid

           ARREADY                 1 bit              Input           Read address channel ready


      Table 9-13: HPS-to-FPGA Bridge Master Read Data Channel Signals
                  Signal                   Width          Direction                        Description
           RID                     12 bits            Input           Read ID

           RDATA                   32, 64, or 128     Input           Read data
                                   bits

           RRESP                   2 bits             Input           Read response

           RLAST                   1 bit              Input           Read last data identifier

           RVALID                  1 bit              Input           Read data channel valid

           RREADY                  1 bit              Output          Read data channel ready


      HPS2FPGA AXI Bridge Module Address Map
                 Registers in the HPS2FPGA AXI Bridge Module.
                 Base Address: 0xFF500000

           ID Register Group

                     Register                Offset   Width Acces     Reset Value                 Description
                                                              s
           periph_id_4 on page               0x1FD0    32      RO        0x4        Peripheral ID4 Register
           9-24

           periph_id_0 on page               0x1FE0    32      RO        0x1        Peripheral ID0 Register
           9-24

           periph_id_1 on page               0x1FE4    32      RO        0xB3       Peripheral ID1 Register
           9-25

           periph_id_2 on page               0x1FE8    32      RO        0x6B       Peripheral ID2 Register
           9-26

           periph_id_3 on page               0x1FEC    32      RO        0x0        Peripheral ID3 Register
           9-26




Altera Corporation                                                                                        HPS-FPGA Bridges

                                                                                                              Send Feedback
<!-- p.9-23 (pdf 633) -->
cv_5v4
2020.02.28                                                                   ID Register Group Register Descriptions     9-23

                    Register                Offset   Width Acces     Reset Value                     Description
                                                             s
             comp_id_0 on page 9-         0x1FF0      32      RO         0xD          Component ID0 Register
             27

             comp_id_1 on page 9-         0x1FF4      32      RO        0xF0          Component ID1 Register
             28

             comp_id_2 on page 9-         0x1FF8      32      RO         0x5          Component ID2 Register
             28

             comp_id_3 on page 9-         0x1FFC      32      RO        0xB1          Component ID3 Register
             29


             32-bit Master

                    Register                Offset   Width Acces     Reset Value                     Description
                                                             s
             fn_mod2 on page 9-30         0x2024      32      RW         0x0          Functionality Modification 2
                                                                                      Register
             fn_mod on page 9-31          0x2108      32      RW         0x0          Issuing Functionality Modification
                                                                                      Register


             128-bit Master

                    Register                Offset   Width Acces     Reset Value                     Description
                                                             s
             fn_mod2 on page 9-32         0x4024      32      RW         0x0          Functionality Modification 2
                                                                                      Register
             fn_mod on page 9-33          0x4108      32      RW         0x0          Issuing Functionality Modification
                                                                                      Register


             ID Register Group Register Descriptions
                 Contains registers that identify the Arm NIC-301 IP Core.
                 Offset: 0x1000

                 periph_id_4 on page 9-24
                 JEP106 continuation code
                 periph_id_0 on page 9-24
                 Peripheral ID0
                 periph_id_1 on page 9-25
                 Peripheral ID1
                 periph_id_2 on page 9-26
                 Peripheral ID2


 HPS-FPGA Bridges                                                                                              Altera Corporation

         Send Feedback
<!-- p.9-24 (pdf 634) -->
                                                                                                                                   cv_5v4
    9-24         periph_id_4                                                                                                    2020.02.28

                 periph_id_3 on page 9-26
                 Peripheral ID3
                 comp_id_0 on page 9-27
                 Component ID0
                 comp_id_1 on page 9-28
                 Component ID1
                 comp_id_2 on page 9-28
                 Component ID2
                 comp_id_3 on page 9-29
                 Component ID3

           periph_id_4
               JEP106 continuation code


                      Module Instance                            Base Address                          Register Address
           hps2fpgaregs                                   0xFF500000                      0xFF501FD0


                 Offset: 0x1FD0
                 Access: RO
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.

                                                                   Bit Fields

           31         30       29      28       27   26     25     24      23     22      21    20      19     18         17     16

                                                                   Reserved

           15         14       13      12       11   10     9      8        7     6        5    4        3     2          1      0

                                     Reserved                                                   periph_id_4
                                                                                                     RO 0x4



           periph_id_4 Fields

           Bit                      Name                                    Description                             Access     Reset
           7:0       periph_id_4                     JEP106 continuation code                                        RO         0x4



           periph_id_0
               Peripheral ID0




Altera Corporation                                                                                                    HPS-FPGA Bridges

                                                                                                                       Send Feedback
<!-- p.9-25 (pdf 635) -->
cv_5v4
2020.02.28                                                                                                     periph_id_1       9-25

                       Module Instance                            Base Address                          Register Address
             hps2fpgaregs                                  0xFF500000                      0xFF501FE0


                   Offset: 0x1FE0
                   Access: RO
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                    Bit Fields

             31        30       29      28       27   26     25     24      23     22      21    20      19     18         17     16

                                                                    Reserved

             15        14       13      12       11   10     9      8        7     6        5    4        3      2         1      0

                                      Reserved                                                        pn7to0
                                                                                                      RO 0x1



             periph_id_0 Fields

             Bit                     Name                                    Description                             Access     Reset
             7:0     pn7to0                           Part Number [7:0]                                               RO         0x1



             periph_id_1
                 Peripheral ID1


                       Module Instance                            Base Address                          Register Address
             hps2fpgaregs                                  0xFF500000                      0xFF501FE4


                   Offset: 0x1FE4
                   Access: RO
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.




 HPS-FPGA Bridges                                                                                                      Altera Corporation

         Send Feedback
<!-- p.9-26 (pdf 636) -->
                                                                                                                                     cv_5v4
    9-26         periph_id_2                                                                                                      2020.02.28

                                                                   Bit Fields

           31         30       29      28       27   26     25     24      23     22      21      20      19     18         17     16

                                                                   Reserved

           15         14       13      12       11   10     9      8        7     6        5      4        3     2          1      0

                                     Reserved                                                    jep3to0_pn11to8
                                                                                                       RO 0xB3



           periph_id_1 Fields

           Bit                      Name                                    Description                               Access     Reset
           7:0       jep3to0_pn11to8                 JEP106[3:0], Part Number [11:8]                                   RO        0xB3



           periph_id_2
               Peripheral ID2


                      Module Instance                            Base Address                            Register Address
           hps2fpgaregs                                   0xFF500000                      0xFF501FE8


                 Offset: 0x1FE8
                 Access: RO
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.

                                                                   Bit Fields

           31         30       29      28       27   26     25     24      23     22      21      20      19     18         17     16

                                                                   Reserved

           15         14       13      12       11   10     9      8        7     6        5      4        3     2          1      0

                                     Reserved                                                  rev_jepcode_jep6to4
                                                                                                       RO 0x6B



           periph_id_2 Fields

           Bit                      Name                                    Description                               Access     Reset
           7:0       rev_jepcode_jep6to4             Revision, JEP106 code flag, JEP106[6:4]                           RO        0x6B



           periph_id_3
               Peripheral ID3


Altera Corporation                                                                                                      HPS-FPGA Bridges

                                                                                                                         Send Feedback
<!-- p.9-27 (pdf 637) -->
cv_5v4
2020.02.28                                                                                                     comp_id_0         9-27

                       Module Instance                            Base Address                          Register Address
             hps2fpgaregs                                  0xFF500000                      0xFF501FEC


                   Offset: 0x1FEC
                   Access: RO
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                    Bit Fields

             31        30       29      28       27   26     25     24      23     22      21    20      19     18         17     16

                                                                    Reserved

             15        14       13      12       11   10     9      8        7     6        5    4        3     2          1      0

                                      Reserved                                     rev_and                      cust_mod_num
                                                                                    RO 0x0                           RO 0x0



             periph_id_3 Fields

             Bit                     Name                                    Description                             Access     Reset
             7:4     rev_and                          Revision                                                        RO         0x0

             3:0     cust_mod_num                     Customer Model Number                                           RO         0x0



             comp_id_0
                Component ID0


                       Module Instance                            Base Address                          Register Address
             hps2fpgaregs                                  0xFF500000                      0xFF501FF0


                   Offset: 0x1FF0
                   Access: RO
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.




 HPS-FPGA Bridges                                                                                                      Altera Corporation

         Send Feedback
<!-- p.9-28 (pdf 638) -->
                                                                                                                                      cv_5v4
    9-28         comp_id_1                                                                                                         2020.02.28

                                                                  Bit Fields

           31         30      29      28       27   26     25     24      23     22      21       20       19     18         17     16

                                                                  Reserved

           15         14      13      12       11   10     9      8        7     6        5       4        3      2          1      0

                                    Reserved                                                           preamble
                                                                                                        RO 0xD



           comp_id_0 Fields

           Bit                     Name                                    Description                                 Access     Reset
           7:0       preamble                       Preamble                                                            RO         0xD



           comp_id_1
              Component ID1


                      Module Instance                           Base Address                             Register Address
           hps2fpgaregs                                  0xFF500000                      0xFF501FF4


                 Offset: 0x1FF4
                 Access: RO
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.

                                                                  Bit Fields

           31         30      29      28       27   26     25     24      23     22      21       20       19     18         17     16

                                                                  Reserved

           15         14      13      12       11   10     9      8        7     6        5       4        3      2          1      0

                                    Reserved                                                  genipcompcls_preamble
                                                                                                       RO 0xF0



           comp_id_1 Fields

           Bit                     Name                                    Description                                 Access     Reset
           7:0       genipcompcls_preamble          Generic IP component class, Preamble                                RO        0xF0



           comp_id_2
              Component ID2


Altera Corporation                                                                                                       HPS-FPGA Bridges

                                                                                                                          Send Feedback
<!-- p.9-29 (pdf 639) -->
cv_5v4
2020.02.28                                                                                                       comp_id_3        9-29

                       Module Instance                            Base Address                          Register Address
             hps2fpgaregs                                  0xFF500000                      0xFF501FF8


                   Offset: 0x1FF8
                   Access: RO
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                    Bit Fields

             31        30       29      28       27   26     25     24      23     22      21    20       19     18         17     16

                                                                    Reserved

             15        14       13      12       11   10     9      8        7     6        5    4        3       2         1      0

                                      Reserved                                                        preamble
                                                                                                       RO 0x5



             comp_id_2 Fields

             Bit                     Name                                    Description                              Access     Reset
             7:0     preamble                         Preamble                                                         RO         0x5



             comp_id_3
                Component ID3


                       Module Instance                            Base Address                          Register Address
             hps2fpgaregs                                  0xFF500000                      0xFF501FFC


                   Offset: 0x1FFC
                   Access: RO
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.




 HPS-FPGA Bridges                                                                                                       Altera Corporation

         Send Feedback
<!-- p.9-30 (pdf 640) -->
                                                                                                                                    cv_5v4
    9-30         Master Register Group Register Descriptions                                                                     2020.02.28

                                                                   Bit Fields

           31         30       29      28       27   26     25     24      23     22      21    20       19     18         17     16

                                                                   Reserved

           15         14       13      12       11   10     9      8        7     6        5    4        3      2          1      0

                                     Reserved                                                        preamble
                                                                                                     RO 0xB1



           comp_id_3 Fields

           Bit                      Name                                    Description                              Access     Reset
           7:0       preamble                        Preamble                                                         RO        0xB1



           Master Register Group Register Descriptions
              Registers associated with master interfaces.
                 Offset: 0x2000

           32-bit Master Register Descriptions
              Registers associated with the 32-bit AXI master interface. These registers are only active when the
              HPS2FPGA AXI Bridge is configured with a 32-bit FPGA AXI master interface.
                 Offset: 0x0

                 fn_mod2 on page 9-30
                 Controls bypass merge of upsizing/downsizing.
                 fn_mod on page 9-31
                 Sets the block issuing capability to multiple or single outstanding transactions.

           fn_mod2
              Controls bypass merge of upsizing/downsizing.


                      Module Instance                            Base Address                          Register Address
           hps2fpgaregs                                   0xFF500000                      0xFF502024


                 Offset: 0x2024
                 Access: RW
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.




Altera Corporation                                                                                                     HPS-FPGA Bridges

                                                                                                                        Send Feedback
<!-- p.9-31 (pdf 641) -->
cv_5v4
2020.02.28                                                                                                          fn_mod      9-31

                                                                   Bit Fields

             31        30       29      28   27   26      25       24      23     22      21    20      19     18         17     16

                                                                   Reserved

             15        14       13      12   11   10      9        8        7      6       5    4        3     2          1       0

                                                              Reserved                                                         bypass_
                                                                                                                                merge
                                                                                                                               RW 0x0



             fn_mod2 Fields

             Bit                     Name                                   Description                             Access     Reset
             0       bypass_merge                 Controls bypass merge of upsizing/downsizing.                      RW         0x0

                                                  Value                         Description
                                                  0x0     The network can alter transactions.
                                                  0x1     The network does not alter any transactions
                                                          that could pass through the upsizer legally
                                                          without alteration.



             fn_mod
                Sets the block issuing capability to multiple or single outstanding transactions.


                       Module Instance                          Base Address                           Register Address
             hps2fpgaregs                               0xFF500000                        0xFF502108


                   Offset: 0x2108
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                   Bit Fields

             31        30       29      28   27   26      25       24      23     22      21    20      19     18         17     16

                                                                   Reserved

             15        14       13      12   11   10      9        8        7      6       5    4        3     2          1       0

                                                        Reserved                                                        wr       rd
                                                                                                                        RW     RW 0x0
                                                                                                                       0x0




 HPS-FPGA Bridges                                                                                                     Altera Corporation

         Send Feedback
<!-- p.9-32 (pdf 642) -->
                                                                                                                             cv_5v4
    9-32         128-bit Master Register Descriptions                                                                     2020.02.28

           fn_mod Fields

           Bit                 Name                                      Description                          Access     Reset
           1         wr                                                                                         RW        0x0
                                                    Value                     Description
                                                    0x0     Multiple outstanding write transactions
                                                    0x1     Only a single outstanding write transaction

           0         rd                                                                                         RW        0x0
                                                    Value                     Description
                                                    0x0     Multiple outstanding read transactions
                                                    0x1     Only a single outstanding read transaction



           128-bit Master Register Descriptions
              Registers associated with the 128-bit AXI master interface. These registers are only active when the
              HPS2FPGA AXI Bridge is configured with a 128-bit FPGA AXI master interface.
                 Offset: 0x2000

                 fn_mod2 on page 9-32
                 Controls bypass merge of upsizing/downsizing.
                 fn_mod on page 9-33
                 Sets the block issuing capability to multiple or single outstanding transactions.

           fn_mod2
              Controls bypass merge of upsizing/downsizing.


                      Module Instance                          Base Address                         Register Address
           hps2fpgaregs                                   0xFF500000                   0xFF504024


                 Offset: 0x4024
                 Access: RW
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.




Altera Corporation                                                                                               HPS-FPGA Bridges

                                                                                                                  Send Feedback
<!-- p.9-33 (pdf 643) -->
cv_5v4
2020.02.28                                                                                                          fn_mod      9-33

                                                                   Bit Fields

             31        30       29      28   27   26      25       24      23     22      21    20      19     18         17     16

                                                                   Reserved

             15        14       13      12   11   10      9        8        7      6       5    4        3     2          1       0

                                                              Reserved                                                         bypass_
                                                                                                                                merge
                                                                                                                               RW 0x0



             fn_mod2 Fields

             Bit                     Name                                   Description                             Access     Reset
             0       bypass_merge                 Controls bypass merge of upsizing/downsizing.                      RW         0x0

                                                  Value                         Description
                                                  0x0     The network can alter transactions.
                                                  0x1     The network does not alter any transactions
                                                          that could pass through the upsizer legally
                                                          without alteration.



             fn_mod
                Sets the block issuing capability to multiple or single outstanding transactions.


                       Module Instance                          Base Address                           Register Address
             hps2fpgaregs                               0xFF500000                        0xFF504108


                   Offset: 0x4108
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                   Bit Fields

             31        30       29      28   27   26      25       24      23     22      21    20      19     18         17     16

                                                                   Reserved

             15        14       13      12   11   10      9        8        7      6       5    4        3     2          1       0

                                                        Reserved                                                        wr       rd
                                                                                                                        RW     RW 0x0
                                                                                                                       0x0




 HPS-FPGA Bridges                                                                                                     Altera Corporation

         Send Feedback
<!-- p.9-34 (pdf 644) -->
                                                                                                                                    cv_5v4
    9-34         Functional Description of the Lightweight HPS-to-FPGA Bridge                                                    2020.02.28

           fn_mod Fields

           Bit                 Name                                      Description                              Access        Reset
           1         wr                                                                                             RW           0x0
                                                   Value                        Description
                                                   0x0      Multiple outstanding write transactions
                                                   0x1      Only a single outstanding write transaction

           0         rd                                                                                             RW           0x0
                                                   Value                        Description
                                                   0x0      Multiple outstanding read transactions
                                                   0x1      Only a single outstanding read transaction



      Functional Description of the Lightweight HPS-to-FPGA Bridge
                 The lightweight HPS-to-FPGA bridge provides a lower-performance interface to the FPGA fabric. This
                 interface is useful for accessing the control and status registers of soft peripherals. The bridge provides a
                 2 MB address space and access to logic, peripherals, and memory implemented in the FPGA fabric. The
                 MPU subsystem, direct memory access (DMA) controller, and debug access port (DAP) can use the
                 lightweight HPS-to-FPGA bridge to access the FPGA fabric or GPV. Master interfaces in the FPGA fabric
                 can also use the lightweight HPS-to-FPGA bridge to access the GPV registers in all three bridges.
                 The bridge master exposed to the FPGA fabric has a fixed data width of 32 bits. The slave interface of the
                 bridge in the HPS logic has a fixed data width of 32 bits.
                 Use the lightweight HPS-to-FPGA bridge as a secondary, lower-performance master interface to the FPGA
                 fabric. With a fixed width and a smaller address space, the lightweight bridge is useful for low-bandwidth
                 traffic, such as memory-mapped register accesses to FPGA peripherals. This approach diverts traffic from
                 the high-performance HPS-to-FPGA bridge, and can improve both register access latency and overall
                 system performance.

      Table 9-14: Lightweight HPS-to-FPGA Bridge Properties
                 This table lists the properties of the lightweight HPS-to-FPGA bridge, including the master interface
                 exposed to the FPGA fabric.
                     Bridge Property                         L3 Slave Interface                         FPGA Master Interface

           Data width                             32 bits                                     32 bits

           Clock domain                           l4_mp_clk                                   h2f_lw_axi_clk


           Byte address width                     32 bits                                     21 bits

           ID width                               12 bits                                     12 bits

           Read acceptance                        16 transactions                             16 transactions



Altera Corporation                                                                                                   HPS-FPGA Bridges

                                                                                                                      Send Feedback
<!-- p.9-35 (pdf 645) -->
cv_5v4
2020.02.28                                                               Lightweight HPS-to-FPGA Bridge Master Signals      9-35

                     Bridge Property                         L3 Slave Interface                    FPGA Master Interface

             Write acceptance                       16 transactions                        16 transactions

             Total acceptance                       32 transactions                        32 transactions


                The lightweight HPS-to-FPGA bridge has three master interfaces. The master interface connected to the
                FPGA fabric provides a lightweight interface from the HPS to custom logic in the FPGA fabric. The two
                other master interfaces, connected to the HPS-to-FPGA and FPGA-to-HPS bridges, allow you to access
                the GPV registers for each bridge.
                The lightweight HPS-to-FPGA bridge also has a set of registers GPV to control the behavior of its four
                interfaces (one slave and three masters).
                The GPV allows you to set the bridge’s issuing capabilities to support single or multiple transactions. The
                GPV also lets you set a write tidemark through the wr_tidemark register, to control how much data is
                buffered in the bridge before data is written to slaves in the FPGA fabric.
                Note: It is critical to provide correct clock settings for the lightweight HPS-to-FPGA bridge, even if your
                      design does not use this bridge. The l4_mp_clk clock is required for GPV access on the HPS-to-
                      FPGA and FPGA-to-HPS bridges.
                Related Information
                • HPS-FPGA Bridges Block Diagram and System Integration on page 9-3
                  Figure showing the lightweight HPS-to-FPGA bridge's three master interfaces
                • The Global Programmers View on page 9-4
                  Includes a description of the lightweight HPS-to-FPGA bridge GPV
                • Functional Description of the System Interconnect
                  Detailed information about connectivity, such as which masters have access to each bridge
                • wr_tidemark on page 8-89
                  Detailed information about the wr_tidemark register
                • AXI Bridges on page 28-7
                  Information about configuring the AXI bridges

      Lightweight HPS-to-FPGA Bridge Master Signals
                All the lightweight HPS-to-FPGA bridge master signals have a fixed width.
                The following tables list all the signals exposed by the lightweight HPS-to-FPGA master interface to the
                FPGA fabric.

      Table 9-15: Lightweight HPS-to-FPGA Bridge Master Write Address Channel Signals
                    Signal                  Width            Direction                          Description
             AWID                      12 bits           Output            Write address ID

             AWADDR                    21 bits           Output            Write address

             AWLEN                     4 bits            Output            Burst length




 HPS-FPGA Bridges                                                                                                 Altera Corporation

         Send Feedback
<!-- p.9-36 (pdf 646) -->
                                                                                                                      cv_5v4
    9-36         Lightweight HPS-to-FPGA Bridge Master Signals                                                     2020.02.28

                  Signal                     Width         Direction                        Description
           AWSIZE                    3 bits            Output          Burst size

           AWBURST                   2 bits            Output          Burst type

           AWLOCK                    2 bits            Output          Lock type—Valid values are 00 (normal access)
                                                                       and 01 (exclusive access)

           AWCACHE                   4 bits            Output          Cache policy type

           AWPROT                    3 bits            Output          Protection type

           AWVALID                   1 bit             Output          Write address channel valid

           AWREADY                   1 bit             Input           Write address channel ready


      Table 9-16: Lightweight HPS-to-FPGA Bridge Master Write Data Channel Signals
                  Signal                     Width         Direction                        Description
           WID                       12 bits           Output          Write ID

           WDATA                     32 bits           Output          Write data

           WSTRB                     4 bits            Output          Write data strobes

           WLAST                     1 bit             Output          Write last data identifier

           WVALID                    1 bit             Output          Write data channel valid

           WREADY                    1 bit             Input           Write data channel ready


      Table 9-17: Lightweight HPS-to-FPGA Bridge Master Write Response Channel Signals
                  Signal                     Width         Direction                        Description
           BID                       12 bits           Input           Write response ID

           BRESP                     2 bits            Input           Write response

           BVALID                    1 bit             Input           Write response channel valid

           BREADY                    1 bit             Output          Write response channel ready




Altera Corporation                                                                                        HPS-FPGA Bridges

                                                                                                          Send Feedback
<!-- p.9-37 (pdf 647) -->
cv_5v4
2020.02.28                                                          LWHPS2FPGA AXI Bridge Module Address Map      9-37

      Table 9-18: Lightweight HPS-to-FPGA Bridge Master Read Address Channel Signals
                    Signal                  Width      Direction                         Description
             ARID                   12 bits         Output          Read address ID

             ARADDR                 21 bits         Output          Read address

             ARLEN                  4 bits          Output          Burst length

             ARSIZE                 3 bits          Output          Burst size

             ARBURST                2 bits          Output          Burst type

             ARLOCK                 2 bits          Output          Lock type—Valid values are 00 (normal access)
                                                                    and 01 (exclusive access)

             ARCACHE                4 bits          Output          Cache policy type

             ARPROT                 3 bits          Output          Protection type

             ARVALID                1 bit           Output          Read address channel valid

             ARREADY                1 bit           Input           Read address channel ready


      Table 9-19: Lightweight HPS-to-FPGA Bridge Master Read Data Channel Signals
                    Signal                  Width      Direction                         Description
             RID                    12 bits         Input           Read ID

             RDATA                  32 bits         Input           Read data

             RRESP                  2 bits          Input           Read response

             RLAST                  1 bit           Input           Read last data identifier

             RVALID                 1 bit           Input           Read data channel valid

             RREADY                 1 bit           Output          Read data channel ready


      LWHPS2FPGA AXI Bridge Module Address Map
                   Registers in the LWHPS2FPGA AXI Bridge Module.
                   Base Address: 0xFF400000




 HPS-FPGA Bridges                                                                                       Altera Corporation

         Send Feedback
<!-- p.9-38 (pdf 648) -->
                                                                                                                   cv_5v4
    9-38       LWHPS2FPGA AXI Bridge Module Address Map                                                         2020.02.28

           ID Register Group

                     Register           Offset    Width Acces   Reset Value                Description
                                                          s
           periph_id_4 on page         0x1FD0      32     RO       0x4        Peripheral ID4 Register
           9-40

           periph_id_0 on page         0x1FE0      32     RO       0x1        Peripheral ID0 Register
           9-40

           periph_id_1 on page         0x1FE4      32     RO       0xB3       Peripheral ID1 Register
           9-41

           periph_id_2 on page         0x1FE8      32     RO       0x6B       Peripheral ID2 Register
           9-41

           periph_id_3 on page         0x1FEC      32     RO       0x0        Peripheral ID3 Register
           9-42

           comp_id_0 on page 9-        0x1FF0      32     RO       0xD        Component ID0 Register
           43

           comp_id_1 on page 9-        0x1FF4      32     RO       0xF0       Component ID1 Register
           44

           comp_id_2 on page 9-        0x1FF8      32     RO       0x5        Component ID2 Register
           44

           comp_id_3 on page 9-        0x1FFC      32     RO       0xB1       Component ID3 Register
           45


           FPGA2HPS AXI Bridge Registers

                     Register           Offset    Width Acces   Reset Value                Description
                                                          s
           fn_mod_bm_iss on page       0x2008      32     RW       0x0        Bus Matrix Issuing Functionality
           9-46                                                               Modification Register
           ahb_cntl on page 9-         0x2044      32     RW       0x0        AHB Control Register
           47


           HPS2FPGA AXI Bridge Registers

                     Register           Offset    Width Acces   Reset Value                Description
                                                          s
           fn_mod_bm_iss on page       0x3008      32     RW       0x0        Bus Matrix Issuing Functionality
           9-48                                                               Modification Register
           ahb_cntl on page 9-         0x3044      32     RW       0x0        AHB Control Register
           49




Altera Corporation                                                                                   HPS-FPGA Bridges

                                                                                                        Send Feedback
<!-- p.9-39 (pdf 649) -->
cv_5v4
2020.02.28                                                                   ID Register Group Register Descriptions     9-39

             32-bit Master

                    Register                Offset   Width Acces     Reset Value                     Description
                                                             s
             fn_mod_bm_iss on page        0x5008      32      RW         0x0          Bus Matrix Issuing Functionality
             9-50                                                                     Modification Register
             wr_tidemark on page          0x5040      32      RW         0x4          Write Tidemark
             9-51

             fn_mod on page 9-52          0x5108      32      RW         0x0          Issuing Functionality Modification
                                                                                      Register


             L3 Slave Register Group

                    Register                Offset   Width Acces     Reset Value                     Description
                                                             s
             fn_mod on page 9-53         0x45108      32      RW         0x0          Issuing Functionality Modification
                                                                                      Register


             ID Register Group Register Descriptions
                 Contains registers that identify the Arm NIC-301 IP Core.
                 Offset: 0x1000

                 periph_id_4 on page 9-40
                 JEP106 continuation code
                 periph_id_0 on page 9-40
                 Peripheral ID0
                 periph_id_1 on page 9-41
                 Peripheral ID1
                 periph_id_2 on page 9-41
                 Peripheral ID2
                 periph_id_3 on page 9-42
                 Peripheral ID3
                 comp_id_0 on page 9-43
                 Component ID0
                 comp_id_1 on page 9-44
                 Component ID1
                 comp_id_2 on page 9-44
                 Component ID2
                 comp_id_3 on page 9-45
                 Component ID3



 HPS-FPGA Bridges                                                                                              Altera Corporation

         Send Feedback
<!-- p.9-40 (pdf 650) -->
                                                                                                                                   cv_5v4
    9-40         periph_id_4                                                                                                    2020.02.28

           periph_id_4
               JEP106 continuation code


                      Module Instance                            Base Address                          Register Address
           lwhps2fpgaregs                                 0xFF400000                      0xFF401FD0


                 Offset: 0x1FD0
                 Access: RO
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.

                                                                   Bit Fields

           31         30       29      28       27   26     25     24      23     22      21    20      19     18         17     16

                                                                   Reserved

           15         14       13      12       11   10     9      8        7     6        5    4        3     2          1      0

                                     Reserved                                                   periph_id_4
                                                                                                     RO 0x4



           periph_id_4 Fields

           Bit                      Name                                    Description                             Access     Reset
           7:0       periph_id_4                     JEP106 continuation code                                        RO         0x4



           periph_id_0
               Peripheral ID0


                      Module Instance                            Base Address                          Register Address
           lwhps2fpgaregs                                 0xFF400000                      0xFF401FE0


                 Offset: 0x1FE0
                 Access: RO
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.




Altera Corporation                                                                                                    HPS-FPGA Bridges

                                                                                                                       Send Feedback
<!-- p.9-41 (pdf 651) -->
cv_5v4
2020.02.28                                                                                                      periph_id_1       9-41

                                                                    Bit Fields

             31        30       29      28       27   26     25     24      23     22      21    20      19      18         17     16

                                                                    Reserved

             15        14       13      12       11   10     9      8        7     6        5    4        3       2         1      0

                                      Reserved                                                        pn7to0
                                                                                                      RO 0x1



             periph_id_0 Fields

             Bit                     Name                                    Description                              Access     Reset
             7:0     pn7to0                           Part Number [7:0]                                                RO         0x1



             periph_id_1
                 Peripheral ID1


                       Module Instance                            Base Address                          Register Address
             lwhps2fpgaregs                                0xFF400000                      0xFF401FE4


                   Offset: 0x1FE4
                   Access: RO
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                    Bit Fields

             31        30       29      28       27   26     25     24      23     22      21    20      19      18         17     16

                                                                    Reserved

             15        14       13      12       11   10     9      8        7     6        5    4        3       2         1      0

                                      Reserved                                                  jep3to0_pn11to8
                                                                                                      RO 0xB3



             periph_id_1 Fields

             Bit                     Name                                    Description                              Access     Reset
             7:0     jep3to0_pn11to8                  JEP106[3:0], Part Number [11:8]                                  RO        0xB3



             periph_id_2
                 Peripheral ID2

 HPS-FPGA Bridges                                                                                                       Altera Corporation

         Send Feedback
<!-- p.9-42 (pdf 652) -->
                                                                                                                                     cv_5v4
    9-42         periph_id_3                                                                                                      2020.02.28

                      Module Instance                            Base Address                            Register Address
           lwhps2fpgaregs                                 0xFF400000                      0xFF401FE8


                 Offset: 0x1FE8
                 Access: RO
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.

                                                                   Bit Fields

           31         30       29      28       27   26     25     24      23     22      21      20      19     18         17     16

                                                                   Reserved

           15         14       13      12       11   10     9      8        7     6        5      4        3     2          1      0

                                     Reserved                                                  rev_jepcode_jep6to4
                                                                                                       RO 0x6B



           periph_id_2 Fields

           Bit                      Name                                    Description                               Access     Reset
           7:0       rev_jepcode_jep6to4             Revision, JEP106 code flag, JEP106[6:4]                           RO        0x6B



           periph_id_3
               Peripheral ID3


                      Module Instance                            Base Address                            Register Address
           lwhps2fpgaregs                                 0xFF400000                      0xFF401FEC


                 Offset: 0x1FEC
                 Access: RO
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.




Altera Corporation                                                                                                      HPS-FPGA Bridges

                                                                                                                         Send Feedback
<!-- p.9-43 (pdf 653) -->
cv_5v4
2020.02.28                                                                                                       comp_id_0        9-43

                                                                    Bit Fields

             31        30       29      28       27   26     25     24      23     22      21    20       19     18         17     16

                                                                    Reserved

             15        14       13      12       11   10     9      8        7     6        5    4        3       2         1      0

                                      Reserved                                     rev_and                       cust_mod_num
                                                                                    RO 0x0                            RO 0x0



             periph_id_3 Fields

             Bit                     Name                                    Description                              Access     Reset
             7:4     rev_and                          Revision                                                         RO         0x0

             3:0     cust_mod_num                     Customer Model Number                                            RO         0x0



             comp_id_0
                Component ID0


                       Module Instance                            Base Address                          Register Address
             lwhps2fpgaregs                                0xFF400000                      0xFF401FF0


                   Offset: 0x1FF0
                   Access: RO
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                    Bit Fields

             31        30       29      28       27   26     25     24      23     22      21    20       19     18         17     16

                                                                    Reserved

             15        14       13      12       11   10     9      8        7     6        5    4        3       2         1      0

                                      Reserved                                                        preamble
                                                                                                       RO 0xD



             comp_id_0 Fields

             Bit                     Name                                    Description                              Access     Reset
             7:0     preamble                         Preamble                                                         RO         0xD




 HPS-FPGA Bridges                                                                                                       Altera Corporation

         Send Feedback
<!-- p.9-44 (pdf 654) -->
                                                                                                                                     cv_5v4
    9-44         comp_id_1                                                                                                        2020.02.28

           comp_id_1
              Component ID1


                      Module Instance                           Base Address                             Register Address
           lwhps2fpgaregs                                0xFF400000                      0xFF401FF4


                 Offset: 0x1FF4
                 Access: RO
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.

                                                                  Bit Fields

           31         30      29      28       27   26     25     24      23     22      21       20      19     18         17     16

                                                                  Reserved

           15         14      13      12       11   10     9      8        7     6        5       4        3     2          1      0

                                    Reserved                                                  genipcompcls_preamble
                                                                                                       RO 0xF0



           comp_id_1 Fields

           Bit                     Name                                    Description                                Access     Reset
           7:0       genipcompcls_preamble          Generic IP component class, Preamble                               RO        0xF0



           comp_id_2
              Component ID2


                      Module Instance                           Base Address                             Register Address
           lwhps2fpgaregs                                0xFF400000                      0xFF401FF8


                 Offset: 0x1FF8
                 Access: RO
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.




Altera Corporation                                                                                                      HPS-FPGA Bridges

                                                                                                                         Send Feedback
<!-- p.9-45 (pdf 655) -->
cv_5v4
2020.02.28                                                                                                       comp_id_3        9-45

                                                                    Bit Fields

             31        30       29      28       27   26     25     24      23     22      21    20       19     18         17     16

                                                                    Reserved

             15        14       13      12       11   10     9      8        7     6        5    4        3       2         1      0

                                      Reserved                                                        preamble
                                                                                                       RO 0x5



             comp_id_2 Fields

             Bit                     Name                                    Description                              Access     Reset
             7:0     preamble                         Preamble                                                         RO         0x5



             comp_id_3
                Component ID3


                       Module Instance                            Base Address                          Register Address
             lwhps2fpgaregs                                0xFF400000                      0xFF401FFC


                   Offset: 0x1FFC
                   Access: RO
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                    Bit Fields

             31        30       29      28       27   26     25     24      23     22      21    20       19     18         17     16

                                                                    Reserved

             15        14       13      12       11   10     9      8        7     6        5    4        3       2         1      0

                                      Reserved                                                        preamble
                                                                                                      RO 0xB1



             comp_id_3 Fields

             Bit                     Name                                    Description                              Access     Reset
             7:0     preamble                         Preamble                                                         RO        0xB1



             Master Register Group Register Descriptions
                Registers associated with master interfaces.

 HPS-FPGA Bridges                                                                                                       Altera Corporation

         Send Feedback
<!-- p.9-46 (pdf 656) -->
                                                                                                                                   cv_5v4
    9-46         FPGA2HPS AXI Bridge Registers Register Descriptions                                                            2020.02.28

                 Offset: 0x2000

           FPGA2HPS AXI Bridge Registers Register Descriptions
              Registers associated with the FPGA2HPS master interface. This master interface provides access to the
              registers in the FPGA2HPS AXI Bridge.
                 Offset: 0x0

                 fn_mod_bm_iss on page 9-46
                 Sets the issuing capability of the preceding switch arbitration scheme to multiple or single outstanding
                 transactions.
                 ahb_cntl on page 9-47
                 Sets the block issuing capability to one outstanding transaction.

           fn_mod_bm_iss
              Sets the issuing capability of the preceding switch arbitration scheme to multiple or single outstanding
              transactions.


                      Module Instance                           Base Address                           Register Address
           lwhps2fpgaregs                               0xFF400000                        0xFF402008


                 Offset: 0x2008
                 Access: RW
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.

                                                                   Bit Fields

           31         30       29      28   27    26       25      24      23     22      21    20      19     18         17     16

                                                                   Reserved

           15         14       13      12   11    10       9       8        7     6        5    4        3     2          1      0

                                                        Reserved                                                        wr       rd
                                                                                                                        RW     RW 0x0
                                                                                                                       0x0



           fn_mod_bm_iss Fields

           Bit                      Name                                    Description                             Access     Reset
           1         wr                                                                                              RW         0x0
                                                   Value                        Description
                                                  0x0      Multiple outstanding write transactions
                                                  0x1      Only a single outstanding write transaction




Altera Corporation                                                                                                    HPS-FPGA Bridges

                                                                                                                       Send Feedback
<!-- p.9-47 (pdf 657) -->
cv_5v4
2020.02.28                                                                                                      ahb_cntl        9-47

             Bit                     Name                                   Description                             Access     Reset
             0       rd                                                                                              RW         0x0
                                                  Value                         Description
                                                  0x0     Multiple outstanding read transactions
                                                  0x1     Only a single outstanding read transaction



             ahb_cntl
                Sets the block issuing capability to one outstanding transaction.


                       Module Instance                         Base Address                            Register Address
             lwhps2fpgaregs                             0xFF400000                        0xFF402044


                   Offset: 0x2044
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                   Bit Fields

             31        30       29      28   27   26      25       24      23     22      21    20      19     18         17     16

                                                                   Reserved

             15        14       13      12   11   10      9        8        7      6       5    4        3     2          1       0

                                                        Reserved                                                      force    decerr_
                                                                                                                      _incr       en
                                                                                                                        RW     RW 0x0
                                                                                                                       0x0



             ahb_cntl Fields

             Bit                     Name                                   Description                             Access     Reset
             1       force_incr                                                                                      RW         0x0
                                                  Value                         Description
                                                  0x0     Multiple outstanding write transactions
                                                  0x1     If a beat is received that has no write data
                                                          strobes set, that write data beat is replaced
                                                          with an IDLE beat. Also, causes all transac‐
                                                          tions that are to be output to the AHB
                                                          domain to be an undefined length INCR.




 HPS-FPGA Bridges                                                                                                     Altera Corporation

         Send Feedback
<!-- p.9-48 (pdf 658) -->
                                                                                                                                   cv_5v4
    9-48         HPS2FPGA AXI Bridge Registers Register Descriptions                                                            2020.02.28

           Bit                     Name                                     Description                             Access     Reset
           0         decerr_en                                                                                       RW         0x0
                                                  Value                         Description
                                                  0x0     No DECERR response.
                                                  0x1     If the AHB protocol conversion function
                                                          receives an unaligned address or a write data
                                                          beat without all the byte strobes set, creates a
                                                          DECERR response.



           HPS2FPGA AXI Bridge Registers Register Descriptions
              Registers associated with the HPS2FPGA master interface. This master interface provides access to the
              registers in the HPS2FPGA AXI Bridge.
                 Offset: 0x1000

                 fn_mod_bm_iss on page 9-48
                 Sets the issuing capability of the preceding switch arbitration scheme to multiple or single outstanding
                 transactions.
                 ahb_cntl on page 9-49
                 Sets the block issuing capability to one outstanding transaction.

           fn_mod_bm_iss
              Sets the issuing capability of the preceding switch arbitration scheme to multiple or single outstanding
              transactions.


                      Module Instance                          Base Address                            Register Address
           lwhps2fpgaregs                               0xFF400000                        0xFF403008


                 Offset: 0x3008
                 Access: RW
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.

                                                                   Bit Fields

           31         30      29      28   27     26      25       24      23     22      21    20      19     18         17     16

                                                                   Reserved

           15         14      13      12   11     10      9        8        7      6       5    4        3     2          1      0

                                                        Reserved                                                        wr       rd
                                                                                                                        RW     RW 0x0
                                                                                                                       0x0




Altera Corporation                                                                                                    HPS-FPGA Bridges

                                                                                                                       Send Feedback
<!-- p.9-49 (pdf 659) -->
cv_5v4
2020.02.28                                                                                                      ahb_cntl        9-49

             fn_mod_bm_iss Fields

             Bit                     Name                                   Description                             Access     Reset
             1       wr                                                                                              RW         0x0
                                                  Value                         Description
                                                  0x0     Multiple outstanding write transactions
                                                  0x1     Only a single outstanding write transaction

             0       rd                                                                                              RW         0x0
                                                  Value                         Description
                                                  0x0     Multiple outstanding read transactions
                                                  0x1     Only a single outstanding read transaction



             ahb_cntl
                Sets the block issuing capability to one outstanding transaction.


                       Module Instance                         Base Address                            Register Address
             lwhps2fpgaregs                             0xFF400000                        0xFF403044


                   Offset: 0x3044
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                   Bit Fields

             31        30       29      28   27   26      25       24      23     22      21    20      19     18         17     16

                                                                   Reserved

             15        14       13      12   11   10      9        8        7     6        5    4        3     2          1       0

                                                        Reserved                                                      force    decerr_
                                                                                                                      _incr       en
                                                                                                                        RW     RW 0x0
                                                                                                                       0x0




 HPS-FPGA Bridges                                                                                                     Altera Corporation

         Send Feedback
<!-- p.9-50 (pdf 660) -->
                                                                                                                                 cv_5v4
    9-50         32-bit Master Register Descriptions                                                                          2020.02.28

           ahb_cntl Fields

           Bit                 Name                                          Description                          Access     Reset
           1         force_incr                                                                                     RW        0x0
                                                       Value                     Description
                                                       0x0     Multiple outstanding write transactions
                                                       0x1     If a beat is received that has no write data
                                                               strobes set, that write data beat is replaced
                                                               with an IDLE beat. Also, causes all transac‐
                                                               tions that are to be output to the AHB
                                                               domain to be an undefined length INCR.

           0         decerr_en                                                                                      RW        0x0
                                                       Value                     Description
                                                       0x0     No DECERR response.
                                                       0x1     If the AHB protocol conversion function
                                                               receives an unaligned address or a write data
                                                               beat without all the byte strobes set, creates a
                                                               DECERR response.



           32-bit Master Register Descriptions
              Registers associated with the 32-bit AXI master interface. This master provides access to slaves in the
              FPGA.
                 Offset: 0x3000

                 fn_mod_bm_iss on page 9-50
                 Sets the issuing capability of the preceding switch arbitration scheme to multiple or single outstanding
                 transactions.
                 wr_tidemark on page 9-51
                 Controls the release of the transaction in the write data FIFO.
                 fn_mod on page 9-52
                 Sets the block issuing capability to multiple or single outstanding transactions.

           fn_mod_bm_iss
              Sets the issuing capability of the preceding switch arbitration scheme to multiple or single outstanding
              transactions.


                      Module Instance                              Base Address                         Register Address
           lwhps2fpgaregs                                    0xFF400000                    0xFF405008


                 Offset: 0x5008
                 Access: RW


Altera Corporation                                                                                                   HPS-FPGA Bridges

                                                                                                                      Send Feedback
<!-- p.9-51 (pdf 661) -->
cv_5v4
2020.02.28                                                                                                   wr_tidemark        9-51

                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.

                                                                   Bit Fields

             31        30       29      28   27   26      25       24      23     22      21    20      19     18         17     16

                                                                   Reserved

             15        14       13      12   11   10      9        8        7     6        5    4        3     2          1      0

                                                        Reserved                                                        wr       rd
                                                                                                                        RW     RW 0x0
                                                                                                                       0x0



             fn_mod_bm_iss Fields

             Bit                     Name                                   Description                             Access     Reset
             1       wr                                                                                              RW         0x0
                                                  Value                         Description
                                                  0x0     Multiple outstanding write transactions
                                                  0x1     Only a single outstanding write transaction

             0       rd                                                                                              RW         0x0
                                                  Value                         Description
                                                  0x0     Multiple outstanding read transactions
                                                  0x1     Only a single outstanding read transaction



             wr_tidemark
                Controls the release of the transaction in the write data FIFO.


                       Module Instance                         Base Address                            Register Address
             lwhps2fpgaregs                             0xFF400000                        0xFF405040


                   Offset: 0x5040
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.




 HPS-FPGA Bridges                                                                                                     Altera Corporation

         Send Feedback
<!-- p.9-52 (pdf 662) -->
                                                                                                                                  cv_5v4
    9-52         fn_mod                                                                                                        2020.02.28

                                                                  Bit Fields

           31         30      29      28   27    26        25     24      23     22      21    20      19     18         17     16

                                                                  Reserved

           15         14      13      12   11    10        9      8        7     6        5    4        3     2          1      0

                                                Reserved                                                            level
                                                                                                                   RW 0x4



           wr_tidemark Fields

           Bit                     Name                                    Description                             Access     Reset
           3:0       level                       Stalls the transaction in the write data FIFO until the            RW         0x4
                                                 number of occupied slots in the write data FIFO
                                                 exceeds the level. Note that the transaction is released
                                                 before this level is achieved if the network receives the
                                                 WLAST beat or the write FIFO becomes full.


           fn_mod
              Sets the block issuing capability to multiple or single outstanding transactions.


                      Module Instance                           Base Address                          Register Address
           lwhps2fpgaregs                             0xFF400000                         0xFF405108


                 Offset: 0x5108
                 Access: RW
                 Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                            software or hardware. Any area of the memory map that is not explicitly defined as a register
                            space or accessible memory is considered reserved.

                                                                  Bit Fields

           31         30      29      28   27    26        25     24      23     22      21    20      19     18         17     16

                                                                  Reserved

           15         14      13      12   11    10        9      8        7     6        5    4        3     2          1      0

                                                      Reserved                                                         wr       rd
                                                                                                                       RW     RW 0x0
                                                                                                                      0x0




Altera Corporation                                                                                                   HPS-FPGA Bridges

                                                                                                                      Send Feedback
<!-- p.9-53 (pdf 663) -->
cv_5v4
2020.02.28                                                                    Slave Register Group Register Descriptions     9-53

             fn_mod Fields

             Bit                Name                                     Description                            Access     Reset
             1        wr                                                                                          RW        0x0
                                                   Value                      Description
                                                   0x0     Multiple outstanding write transactions
                                                   0x1     Only a single outstanding write transaction

             0        rd                                                                                          RW        0x0
                                                   Value                      Description
                                                   0x0     Multiple outstanding read transactions
                                                   0x1     Only a single outstanding read transaction



             Slave Register Group Register Descriptions
                 Registers associated with slave interfaces.
                   Offset: 0x42000

             L3 Slave Register Group Register Descriptions
                 Registers associated with the 32-bit AXI slave interface. This slave connects to the L3 Interconnect.
                   Offset: 0x3000

                   fn_mod on page 9-53
                   Sets the block issuing capability to multiple or single outstanding transactions.

             fn_mod
                Sets the block issuing capability to multiple or single outstanding transactions.


                        Module Instance                        Base Address                         Register Address
             lwhps2fpgaregs                              0xFF400000                    0xFF445108


                   Offset: 0x45108
                   Access: RW
                   Important: To prevent indeterminate system behavior, reserved areas of memory must not be accessed by
                              software or hardware. Any area of the memory map that is not explicitly defined as a register
                              space or accessible memory is considered reserved.




 HPS-FPGA Bridges                                                                                                  Altera Corporation

         Send Feedback
<!-- p.9-54 (pdf 664) -->
                                                                                                                                 cv_5v4
    9-54         FPGA Slaves Accessed Via Lightweight HPS2FPGA AXI Bridge (lwfpgaslaves) Address                              2020.02.28
                 Map
                                                                   Bit Fields

           31         30    29      28     27     26      25       24      23     22      21   20      19    18         17     16

                                                                   Reserved

           15         14    13      12     11     10      9        8        7     6       5    4       3     2          1      0

                                                        Reserved                                                      wr       rd
                                                                                                                      RW     RW 0x0
                                                                                                                     0x0



           fn_mod Fields

           Bit                   Name                                       Description                           Access     Reset
           1         wr                                                                                            RW         0x0
                                                  Value                         Description
                                                  0x0     Multiple outstanding write transactions
                                                  0x1     Only a single outstanding write transaction

           0         rd                                                                                            RW         0x0
                                                  Value                         Description
                                                  0x0     Multiple outstanding read transactions
                                                  0x1     Only a single outstanding read transaction



      FPGA Slaves Accessed Via Lightweight HPS2FPGA AXI Bridge (lwfpgaslaves) Address Map
                 This address space is allocated for FPGA-configured slaves driven by the lightweight HPS-to-FPGA bridge
                 master. Address assignment within this space is user-defined. For more information about Lightweight
                 HPS-to-FPGA bridges, refer to the HPS-FPGA Bridges chapter of the Hard Processor System Technical
                 Reference Manual.

      Table 9-20: lwfpgaslaves Address Range
                 Module Instance                               Start Address                                End Address
           LWFPGASLAVES                    0xFF200000                                               0xFF3FFFFF



      Clocks and Resets
      FPGA-to-HPS Bridge Clocks and Resets
                 The master interface of the bridge in the HPS logic operates in the l3_main_clk clock domain. The slave
                 interface exposed to the FPGA fabric operates in the f2h_axi_clk clock domain provided by the user
                 logic. The bridge provides clock crossing logic that allows the logic in the FPGA to operate in any clock
                 domain, asynchronous from the HPS.
                 The FPGA-to-HPS bridge has one reset signal, fpga2hps_bridge_rst_n. The reset manager drives this
                 signal to the FPGA-to-HPS bridge on a cold or warm reset.


Altera Corporation                                                                                                  HPS-FPGA Bridges

                                                                                                                     Send Feedback
<!-- p.9-55 (pdf 665) -->
cv_5v4
2020.02.28                                                                HPS-to-FPGA Bridge Clocks and Resets      9-55

              Related Information
              • Clock Manager on page 3-1
              • HPS Component Interfaces on page 29-1
                Information about the HPS-FPGA bridge clock interfaces

      HPS-to-FPGA Bridge Clocks and Resets
              The master interface into the FPGA fabric operates in the h2f_axi_clk clock domain. The h2f_axi_clk
              clock is provided by user logic. The slave interface of the bridge in the HPS logic operates in the
              l3_main_clk clock domain. The bridge provides clock crossing logic that allows the logic in the FPGA to
              operate in any clock domain, asynchronous from the HPS.
              The HPS-to-FPGA bridge has one reset signal, hps2fpga_bridge_rst_n. The reset manager drives this
              signal to the HPS-to-FPGA bridge on a cold or warm reset.

              Related Information
              • Clock Manager on page 3-1
              • HPS Component Interfaces on page 29-1
                Information about the HPS-FPGA bridge clock interfaces

      Lightweight HPS-to-FPGA Bridge Clocks and Resets
              The master interface into the FPGA fabric operates in the h2f_lw_axi_clk clock domain. The clock is
              provided by custom logic in the FPGA fabric. The slave interface of the bridge in the HPS logic operates in
              the l4_mp_clk clock domain. The bridge provides clock crossing logic that allows the logic in the FPGA to
              operate in any clock domain, asynchronous from the HPS.
              The lightweight HPS-to-FPGA bridge has one reset signal, lwhps2fpga_bridge_rst_n. The reset manager
              drives this signal to the lightweight HPS-to-FPGA bridge on a cold or warm reset.

              Related Information
              • Clock Manager on page 3-1
              • HPS Component Interfaces on page 29-1
                Information about the HPS-FPGA bridge clock interfaces

      Taking HPS-FPGA Bridges Out of Reset
              When a cold or warm reset is issued in the HPS, the reset manager resets this module and holds it in reset
              until software releases it.
              After the Cortex-A9 MPCore CPU boots, it can deassert the reset signal by clearing the appropriate bits in
              the reset manager's corresponding reset register. For details about reset registers, refer to "Module Reset
              Signals".
              Related Information
              Modules Requiring Software Deassert on page 4-9
              Reset register names

      GPV Clocks
              The FPGA-to-HPS and HPS-to-FPGA bridges have GPV slave interfaces, mastered by the lightweight
              HPS-to-FPGA bridge. These interfaces operate in the l4_mp_clk clock domain. Even if you do not use the
              lightweight HPS-to-FPGA bridge in your FPGA design, you must ensure that a valid l4_mp_clk clock is

 HPS-FPGA Bridges                                                                                         Altera Corporation

         Send Feedback
<!-- p.9-56 (pdf 666) -->
                                                                                                                             cv_5v4
    9-56       Data Width Sizing                                                                                          2020.02.28

               being generated, so that the GPV registers in the HPS-to-FPGA and FPGA-to-HPS bridges can be
               programmed. The GPV logic in all three bridges is in the l4_mp_clk domain.

               Related Information
               The Global Programmers View on page 9-4

      Data Width Sizing
               The HPS-to-FPGA and FPGA-to-HPS bridges allow 32-, 64-, and 128-bit interfaces to be exposed to the
               FPGA fabric. For 32-bit and 128-bit interfaces, the bridge performs data width conversion to the fixed 64-
               bit interface within the HPS. This conversion is called upsizing in the case of data being converted from a
               64-bit interface to a 128-bit interface. It is called downsizing in the case of data being converted from a 64-
               bit interface to a 32-bit interface. If an exclusive access is split into multiple transactions, the transactions
               lose their exclusive access information.
               During the upsizing or downsizing process, transactions can also be resized using a data merging
               technique. For example, in the case of a 32-bit to 64-bit upsizing, if the size of each beat entering the
               bridge’s 32-bit interface is only two bytes, the bridge can merge up to four beats to form a single 64-bit
               beat. Similarly, in the case of a 128-bit to 64-bit downsizing, if the size of each beat entering the bridge’s
               128-bit interface is only four bytes, the bridge can merge two beats to form a single 64-bit beat.
               The bridges do not perform transaction merging for accesses marked as noncacheable.
               Note: You can set the bypass_merge bit in the GPV to prevent the bridge from merging data and
                     responses. If the bridge merges multiple responses into a single response, that response is the one
                     with the highest priority. The response types have the following priorities:
                        1. DECERR
                        2. SLVERR
                        3. OKAY


      HPS-FPGA Bridges Address Map and Register Definitions
               The address map and register definitions for the HPS-FPGA bridges consist of the following regions:
               •     FPGA-to-HPS Bridge Module
               •     HPS-to-FPGA Bridge Module
               •     Lightweight HPS-to-FPGA Bridge Module
               •     FPGA Slaves Accessed via Lightweight HPS-to-FPGA AXI Bridge

               Related Information
               •  FPGA2HPS AXI Bridge Module Address Map on page 9-7
               •  HPS2FPGA AXI Bridge Module Address Map on page 9-22
               •  LWHPS2FPGA AXI Bridge Module Address Map on page 9-37
               •  FPGA Slaves Accessed Via Lightweight HPS2FPGA AXI Bridge (lwfpgaslaves) Address Map on
                  page 9-54
               This address space is allocated for FPGA-configured slaves driven by the lightweight HPS-to-FPGA bridge
               master. Address assignment within this space is user-defined. For more information about Lightweight
               HPS-to-FPGA bridges, refer to the HPS-FPGA Bridges chapter of the Hard Processor System Technical
               Reference Manual.


Altera Corporation                                                                                             HPS-FPGA Bridges

                                                                                                                Send Feedback
<!-- p.9-57 (pdf 667) -->
cv_5v4
2020.02.28                                                                       HPS-FPGA Bridges Revision History      9-57

               • HPS Peripheral Region Address Map on page 2-17
                 Lists the base addresses of all modules
               • Cyclone V Address Map and Register Definitions
                 Web-based address map and register definitions


      HPS-FPGA Bridges Revision History

      Table 9-21: HPS-FPGA Bridges Revision History
         Document                                                      Changes
          Version
         2014.06.30      Added address maps and register definitions
         2014.02.28      Maintenance release

         2013.12.30      Maintenance release

             1.1         Described GPV

             1.0         Initial release




 HPS-FPGA Bridges                                                                                             Altera Corporation

         Send Feedback
